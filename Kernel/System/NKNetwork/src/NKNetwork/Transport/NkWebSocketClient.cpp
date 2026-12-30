// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkWebSocketClient.cpp
// =============================================================================
// Description :
//   Le client WebSocket natif (voir l'en-tête).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "pch.h"
#include "NKNetwork/Transport/NkWebSocketClient.h"

#include "NKContainers/String/Encoding/NkBase64.h"
#include "NKMemory/NkFunction.h"
#include "NKNetwork/Core/NkNetRandom.h"

namespace nkentseu {
	namespace net {

		namespace {
			using State = NkWebSocketClientState;
			using ReadResult = NkWebSocketReadResult;
			using Code = NkWebSocketCloseCode;
			using Kind = NkWebSocketEventKind;

			constexpr uint32 kBuffer = 16384u;
			constexpr uint32 kReadsPerTurn = 262144u;
			constexpr usize kResponseMax = 8192u;
			constexpr usize kEventsMax = 8192u;

			/// Un retour à la ligne glissé dans une valeur ajouterait des en-têtes à la demande.
			bool FitsOnOneLine(const NkString &text) {
				for (usize i = 0u; i < text.Length(); ++i) {
					const uint8 c = static_cast<uint8>(text[i]);
					if (c < 0x20u || c == 0x7Fu) {
						return false;
					}
				}
				return true;
			}

			/// « 503 » dans « HTTP/1.1 503 Service Unavailable ». Vide : la réponse n'a pas cette forme.
			NkString CodeHTTP(const NkString &response) {
				if (!response.StartsWith("HTTP/1.1 ") || response.Length() < 12u) {
					return NkString();
				}
				for (usize i = 9u; i < 12u; ++i) {
					if (response[i] < '0' || response[i] > '9') {
						return NkString();
					}
				}
				return NkString(response.CStr() + 9, 3u);
			}

			NkString HTTPRefusal(const NkString &code) {
				const struct {
						const char *code;
						const char *phrase;
				} known[] = {{"401", "le serveur refuse : jeton absent ou faux"},
							 {"403", "le serveur refuse cette origine"},
							 {"408", "le serveur refuse : ouverture trop lente"},
							 {"503", "le serveur est complet"}};

				for (const auto &known : known) {
					if (code == known.code) {
						return NkString(known.phrase);
					}
				}
				return code.Empty() ? NkString("ce serveur ne parle pas WebSocket")
									: NkString("le serveur refuse l'ouverture (HTTP ") + code + ")";
			}
		} // namespace

		NkWebSocketClient::~NkWebSocketClient() noexcept {
			Cut();
		}

		bool NkWebSocketClient::Connect(const NkAddress &server, const NkWebSocketClientOptions &options) {
			Cut();
			mError.Clear();
			mTlsCertificateRefused = false; //
			mEvents.Clear();
			mFirst = 0u;
			mProtocol.Clear();
			mResponse.Clear();
			mOutput.Clear();
			mSent = 0u;
			mServer = server;
			mOptions = options;
			if (!server.IsValid()) {
				mError = "adresse du serveur mal écrite";
				return false;
			}
			const bool oneLine = FitsOnOneLine(options.path) && FitsOnOneLine(options.host) &&
								 FitsOnOneLine(options.protocol) && FitsOnOneLine(options.headerName) &&
								 FitsOnOneLine(options.headerValue);
			if (!oneLine || !options.path.StartsWith('/') || options.path.Contains(" ") ||
				options.headerName.Contains(":")) {
				mError = "option mal écrite : chemin, nom, sous-protocole ou en-tête";
				return false;
			}
			uint8 key[16] = {};
			if (!NkNetRandomBytes(key, sizeof(key))) {
				mError = "le système ne donne pas d'aléa";
				return false;
			}
			mKey = encoding::base64::NkEncode(key, sizeof(key));
			if (NkSocket::PlatformInit() != NkNetResult::NK_NetResult_OK) {
				mError = "le réseau du système ne démarre pas";
				return false;
			}
			if (mSocket.OpenConnection(server) != NkNetResult::NK_NetResult_OK) {
				mError = "la connexion n'a pas pu partir";
				return false;
			}
			(void)mSocket.SetNoDelay(true);
			mBuffer.Resize(kBuffer);
			mNow = 0u;
			(void)mClock.Reset();
			mTimeSet = false;
			mPingSent = false;
			mGoodbyeSent = false;
			mGoodbyeReceived = false;
			mAnnouncement = false;
			mState = State::NK_WebSocketClientState_Connecting;
			return true;
		}

		void NkWebSocketClient::RequestOpening() {
			NkString d = NkString("GET ") + mOptions.path +
						 " HTTP/1.1\r\nHost: " + (mOptions.host.Empty() ? mServer.ToString() : mOptions.host);
			d += "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: ";
			d += mKey + "\r\n";
			if (!mOptions.protocol.Empty()) {
				d += NkString("Sec-WebSocket-Protocol: ") + mOptions.protocol + "\r\n";
			}
			if (!mOptions.headerName.Empty()) {
				d += mOptions.headerName + ": " + mOptions.headerValue + "\r\n";
			}
			d += "\r\n";
			for (usize i = 0u; i < d.Length(); ++i) {
				mOutput.PushBack(static_cast<uint8>(d[i]));
			}
		}

		void NkWebSocketClient::Poll() {
			PollAt(static_cast<uint64>(mClock.Elapsed().ToMilliseconds()));
		}

		void NkWebSocketClient::PollAt(uint64 nowMs) {
			if (mState == State::NK_WebSocketClientState_Closed) {
				return;
			}
			if (!mTimeSet) {
				// Le premier tour donne l'heure de départ : l'horloge de l'appelant ne commence pas à zéro.
				mTimeSet = true;
				mSince = nowMs;
			}
			mNow = nowMs > mNow ? nowMs : mNow;
			if (mState == State::NK_WebSocketClientState_Connecting) {
				NkNetResult r = NkNetResult::NK_NetResult_OK;
				// Avant le 23/12 : `if (mSocket.ConnectionSettled(r))` seul ; la poignée de main TLS, par étapes,
				// occupe maintenant plusieurs Poll après la connexion TCP.
				if (!mTlsInProgress && mSocket.ConnectionSettled(r)) {
					if (r != NkNetResult::NK_NetResult_OK) {
						Finish(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal),
							   r == NkNetResult::NK_NetResult_Connection_Refused
								   ? "aucun serveur n'écoute à cette adresse"
								   : "le serveur est injoignable");
						return;
					}
					if (mOptions.tls) {
						mTlsInProgress = true;
					} else {
						mState = State::NK_WebSocketClientState_Opening;
						RequestOpening();
					}
				}
				if (mTlsInProgress) {
					// wss:// : le TLS d'abord ; un refus finit ici (l'événement Closed le nomme).
					if (!OpenTls()) {
						return;
					}
					if (!mTlsInProgress) {
						mState = State::NK_WebSocketClientState_Opening;
						RequestOpening();
					}
				}
			}
			Drain();
			Read();
			Delays();
		}

		// ── wss:// (23/12/2026) ──

		bool NkWebSocketClient::OpenTls() {
			// La prise BLOQUANTE (Schannel et le moteur mbed-TLS l'attendent ainsi) ; elle n'est lue que prête (Select
			// à 0 ms). Un pas par Poll : faux = fini (l'événement Closed dit pourquoi) ; vrai = continuer, et
			// mTlsInProgress devient faux quand la poignée de main est faite. Le temps total est borné par openingMs
			// (Delais).
			if (!mTls.IsOpen() && mSocket.SetNonBlocking(false) != NkNetResult::NK_NetResult_OK) {
				Finish(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal),
					   "TLS : la prise ne passe pas en mode bloquant");
				return false;
			}
			const NkString name = mOptions.host.Empty() ? mServer.HostString() : mOptions.host;
			const NkVector<uint8> &pin = mOptions.tlsPinnedDer;
			bool finished = false;
			NkNetResult r = NkNetResult::NK_NetResult_OK;
			if (mOptions.tlsMutationOneShot) {
				// La conduite d'avant le 23/12 (contre-épreuve des bancs) : d'un seul tenant, dans le temps qui reste à
				// l'ouverture. Contre un relais local : quelques millisecondes ; par Internet : quelques
				// allers-retours, l'image du jeu arrêtée.
				const uint64 elapsed = mNow - mSince;
				const uint32 rest =
					elapsed >= mOptions.openingMs ? 1u : static_cast<uint32>(mOptions.openingMs - elapsed);
				r = mTls.Handshake(mSocket, name.CStr(), pin.Empty() ? nullptr : pin.Data(), pin.Size(), rest);
				finished = r == NkNetResult::NK_NetResult_OK;
			} else {
				r = mTls.HandshakeStep(mSocket, name.CStr(), pin.Empty() ? nullptr : pin.Data(), pin.Size(), finished);
			}
			if (r != NkNetResult::NK_NetResult_OK) {
				mTlsInProgress = false;
				mTlsCertificateRefused = mTls.CertificateRejected();
				Finish(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), mTls.LastError());
				return false;
			}
			mTlsInProgress = !finished;
			return true;
		}

		NkNetResult NkWebSocketClient::Receive(uint8 *bytes, uint32 size, uint32 &read) {
			if (!mOptions.tls) {
				return mSocket.Recv(bytes, size, read);
			}
			read = 0u;
			if (!mTls.IsOpen()) {
				return NkNetResult::NK_NetResult_Not_Connected;
			}
			// La prise est bloquante : on ne la lit que si elle a quelque chose (ou si le TLS garde déjà des octets).
			if (!mTls.Pending()) {
				NkSocket *sockets[1] = {&mSocket};
				NkVector<uint32> ready;
				if (NkSocket::Select(NkSpan<NkSocket *>(sockets, 1), 0u, ready) != NkNetResult::NK_NetResult_OK ||
					ready.Empty()) {
					return NkNetResult::NK_NetResult_OK;
				}
			}
			return mTls.Recv(bytes, size, read);
		}

		void NkWebSocketClient::Read() {
			uint32 rest = kReadsPerTurn;
			const auto readable = [this]() {
				return mState != State::NK_WebSocketClientState_Closed &&
					   mState != State::NK_WebSocketClientState_Connecting;
			};
			while (rest > 0u && readable() && mEvents.Size() - mFirst < kEventsMax) {
				uint32 read = 0u;
				// avant : mSocket.Recv(...) ; Recevoir passe par le TLS en wss://, sinon c'est le même appel.
				const NkNetResult r = Receive(mBuffer.Data(), rest < kBuffer ? rest : kBuffer, read);
				if (r != NkNetResult::NK_NetResult_OK) {
					const bool opening = mState == State::NK_WebSocketClientState_Opening;
					Finish(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal),
						   opening ? "le serveur a raccroché pendant l'ouverture" : "connexion perdue");
					return;
				}
				if (read == 0u) {
					return;
				}
				rest -= read;
				mLastReceived = mNow;
				mPingSent = false;
				usize taken = 0u;
				if (mState == State::NK_WebSocketClientState_Opening) {
					taken = ReadResponse(mBuffer.Data(), read);
				}
				if (taken < read && readable() && mState != State::NK_WebSocketClientState_Opening) {
					ReadFrames(mBuffer.Data() + taken, read - taken);
				}
			}
		}

		usize NkWebSocketClient::ReadResponse(const uint8 *bytes, usize size) {
			const usize before = mResponse.Length();
			mResponse.Append(reinterpret_cast<const char *>(bytes), size);
			usize end = 0u;
			for (usize i = before > 3u ? before : 3u; i < mResponse.Length() && end == 0u; ++i) {
				const char *p = mResponse.CStr() + i - 3u;
				end = p[0] == '\r' && p[1] == '\n' && p[2] == '\r' && p[3] == '\n' ? i + 1u : 0u;
			}
			if ((end == 0u ? mResponse.Length() : end) > kResponseMax) {
				Finish(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "ce serveur ne parle pas WebSocket");
				return size;
			}
			if (end == 0u) {
				return size;
			}
			const NkString response(mResponse.CStr(), end);
			mResponse = NkString();
			const NkString code = CodeHTTP(response);
			const bool correct = code == "101" &&
								 NkHttpListContains(NkHttpHeaderValue(response, "Upgrade"), "websocket") &&
								 NkHttpListContains(NkHttpHeaderValue(response, "Connection"), "upgrade");
			// Le serveur a lu NOTRE clé : sans cette preuve, un serveur quelconque ou un cache répondrait 101.
			const bool proved = NkHttpHeaderValue(response, "Sec-WebSocket-Accept") == NkWebSocketAcceptKey(mKey);
			const NkString protocole = NkHttpHeaderValue(response, "Sec-WebSocket-Protocol");
			if (!correct) {
				Finish(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal),
					   HTTPRefusal(code == "101" ? NkString() : code));
				return size;
			}
			if (!proved || (!protocole.Empty() && !(protocole == mOptions.protocol))) {
				Finish(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal),
					   "la réponse du serveur ne correspond pas à la demande");
				return size;
			}
			mProtocol = protocole;
			mReader.Reset(false, mOptions.maxMessageBytes);
			mState = State::NK_WebSocketClientState_Open;
			NkWebSocketEvent e;
			e.kind = Kind::NK_WebSocketEventKind_Opened;
			Push(traits::NkMove(e));
			return end - before;
		}

		void NkWebSocketClient::ReadFrames(const uint8 *bytes, usize size) {
			usize i = 0u;
			while (i < size && mState != State::NK_WebSocketClientState_Closed) {
				ReadResult read = ReadResult::NK_WebSocketReadResult_Need_More;
				i += mReader.Read(bytes + i, size - i, read);
				const bool opened = mState == State::NK_WebSocketClientState_Open;
				switch (read) {
					case ReadResult::NK_WebSocketReadResult_Message:
						if (opened) {
							NkWebSocketEvent e;
							e.kind = Kind::NK_WebSocketEventKind_Message;
							e.binary = mReader.Binary();
							e.data = traits::NkMove(mReader.Message());
							Push(traits::NkMove(e));
						}
						break;
					case ReadResult::NK_WebSocketReadResult_Ping:
						if (opened) {
							(void)Send(NkWebSocketOpcode::NK_WebSocketOpcode_Pong, mReader.Control(),
									   mReader.ControlSize());
						}
						break;
					case ReadResult::NK_WebSocketReadResult_Close: {
						const uint16 code = mReader.CloseCode();
						const NkString phrase = mReader.CloseText();
						mGoodbyeReceived = true;
						if (opened) {
							Close(code == 1005u ? static_cast<uint16>(1000u) : code);
							Finish(code, "fermé par le serveur", phrase);
						}
						return;
					}
					case ReadResult::NK_WebSocketReadResult_Refused:
						if (opened) {
							Close(mReader.RefusalCode(), mReader.RefusalText());
							Finish(mReader.RefusalCode(),
								   NkString("le serveur envoie une trame refusée : ") + mReader.RefusalText());
						}
						return;
					default:
						break;
				}
			}
		}

		void NkWebSocketClient::Delays() {
			switch (mState) {
				case State::NK_WebSocketClientState_Connecting:
				case State::NK_WebSocketClientState_Opening:
					if (mNow - mSince >= mOptions.openingMs) {
						Finish(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "le serveur ne répond pas");
					}
					break;
				case State::NK_WebSocketClientState_Open:
					if (!mPingSent) {
						if (mNow - mLastReceived >= mOptions.pingAfterMs) {
							mPingSent = Send(NkWebSocketOpcode::NK_WebSocketOpcode_Ping, nullptr, 0u);
							mPingA = mNow;
						}
					} else if (mNow - mPingA >= mOptions.pongWaitMs) {
						Finish(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "le serveur ne répond plus");
					}
					break;
				case State::NK_WebSocketClientState_Closing:
					// C'est au serveur de raccrocher le premier (RFC 6455 § 7.1.1) ; passé le délai, on raccroche.
					if (mNow >= mCloseEnd) {
						Cut();
					}
					break;
				default:
					break;
			}
		}

		// ── Écrire ──

		void NkWebSocketClient::Append(NkWebSocketOpcode code, const void *bytes, usize size) {
			if (mMasksTaken + 4u > sizeof(mMasks)) {
				if (!NkNetRandomBytes(mMasks, sizeof(mMasks))) {
					// Sans aléa, pas de masque juste : mieux vaut se taire que d'envoyer un masque prévisible.
					Finish(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal),
						   "le système ne donne plus d'aléa");
					return;
				}
				mMasksTaken = 0u;
			}
			NkWebSocketAppendFrame(mOutput, code, bytes, size, mMasks + mMasksTaken);
			mMasksTaken += 4u;
		}

		bool NkWebSocketClient::Send(NkWebSocketOpcode code, const void *bytes, usize size) {
			constexpr usize kHeader = 14u;
			if (mState != State::NK_WebSocketClientState_Open) {
				return false;
			}
			if (SendQueueBytes() + size + kHeader > mOptions.maxSendQueueBytes) {
				mError = "la file d'envoi est pleine";
				return false;
			}
			Append(code, bytes, size);
			Drain();
			return mState == State::NK_WebSocketClientState_Open;
		}

		bool NkWebSocketClient::SendText(const NkString &text) {
			if (!NkWebSocketTextIsValid(text)) {
				mError = "ce texte n'est pas de l'UTF-8";
				return false;
			}
			return Send(NkWebSocketOpcode::NK_WebSocketOpcode_Text, text.CStr(), text.Length());
		}

		bool NkWebSocketClient::SendBinary(const void *bytes, usize size) {
			return (bytes != nullptr || size == 0u) && Send(NkWebSocketOpcode::NK_WebSocketOpcode_Binary, bytes, size);
		}

		void NkWebSocketClient::Drain() {
			// wss:// : la prise est bloquante, le TLS chiffre et envoie TOUT ; rien ne reste en file.
			if (mOptions.tls && mTls.IsOpen() && mState != State::NK_WebSocketClientState_Closed) {
				if (mSent < mOutput.Size()) {
					// Un échec n'est pas jugé ici, comme ci-dessous : le serveur est peut-être parti ; Lire() conclura.
					(void)mTls.Send(mOutput.Data() + mSent, static_cast<uint32>(mOutput.Size() - mSent));
				}
				mOutput.Clear();
				mSent = 0u;
				return;
			}
			while (mState != State::NK_WebSocketClientState_Closed &&
				   mState != State::NK_WebSocketClientState_Connecting && mSent < mOutput.Size()) {
				const usize rest = mOutput.Size() - mSent;
				uint32 gone = 0u;
				const NkNetResult r =
					mSocket.SendSome(mOutput.Data() + mSent, static_cast<uint32>(rest < 65536u ? rest : 65536u), gone);
				if (r == NkNetResult::NK_NetResult_Buffer_Full || (r == NkNetResult::NK_NetResult_OK && gone == 0u)) {
					break;
				}
				if (r != NkNetResult::NK_NetResult_OK) {
					// Le serveur est parti ; ce qu'il a dit avant de partir est peut-être encore à lire : Lire()
					// conclura.
					mOutput.Clear();
					mSent = 0u;
					return;
				}
				mSent += gone;
			}
			if (mSent == mOutput.Size()) {
				mOutput.Clear();
				mSent = 0u;
			} else if (mSent > 65536u) {
				const usize rest = mOutput.Size() - mSent;
				memory::NkMove(mOutput.Data(), mOutput.Data() + mSent, rest);
				mOutput.Resize(rest);
				mSent = 0u;
			}
		}

		// ── Fermer ──

		void NkWebSocketClient::Close(uint16 code, const NkString &phrase) {
			if (mState == State::NK_WebSocketClientState_Connecting ||
				mState == State::NK_WebSocketClientState_Opening) {
				Finish(code, "fermé par ce client");
				return;
			}
			if (mState != State::NK_WebSocketClientState_Open || mGoodbyeSent) {
				return;
			}
			mGoodbyeSent = true;
			const bool written = code >= 1000u && code <= 4999u && code != 1004u && code != 1005u && code != 1006u;
			const uint16 correct = written ? code : static_cast<uint16>(1000u);
			NkVector<uint8> charge;
			NkWebSocketClosePayload(correct, NkWebSocketTextIsValid(phrase) ? phrase : NkString(), charge);
			Append(NkWebSocketOpcode::NK_WebSocketOpcode_Close, charge.Data(), charge.Size());
			Drain();
			if (mState != State::NK_WebSocketClientState_Open) {
				return;
			}
			mState = State::NK_WebSocketClientState_Closing;
			mCloseEnd = mNow + mOptions.closingMs;
			if (!mGoodbyeReceived && mReader.RefusalCode() == 0u) {
				// L'application ferme : elle le sait déjà, mais l'événement arrive comme pour toute autre fin.
				NkWebSocketEvent e;
				e.kind = Kind::NK_WebSocketEventKind_Closed;
				e.code = correct;
				e.reason = "fermé par ce client";
				mAnnouncement = true;
				Push(traits::NkMove(e));
			}
		}

		void NkWebSocketClient::Finish(uint16 code, const NkString &reason, const NkString &received) {
			if (!mAnnouncement) {
				mAnnouncement = true;
				NkWebSocketEvent e;
				e.kind = Kind::NK_WebSocketEventKind_Closed;
				e.code = code;
				e.reason = reason;
				e.data = received;
				mError = reason;
				Push(traits::NkMove(e));
			}
			// Un adieu en route attend que le serveur raccroche (Delais) ; toute autre fin coupe ici.
			if (mState != State::NK_WebSocketClientState_Closing ||
				code == static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal)) {
				Cut();
			}
		}

		void NkWebSocketClient::Cut() {
			mTls.Close(); // wss:// : le close_notify d'abord, la prise ensuite ; sans TLS, rien
			// Une poignée de main coupée en route (délai, Close) ne doit pas survivre : sinon la connexion
			// suivante sauterait l'attente de la connexion TCP et commencerait le TLS sur une prise pas encore
			// connectée.
			mTlsInProgress = false;
			mSocket.Close();
			mOutput.Clear();
			mSent = 0u;
			mState = State::NK_WebSocketClientState_Closed;
		}

		void NkWebSocketClient::Push(NkWebSocketEvent &&event) {
			mEvents.PushBack(traits::NkMove(event));
		}

		bool NkWebSocketClient::NextEvent(NkWebSocketEvent &event) {
			if (mFirst >= mEvents.Size()) {
				return false;
			}
			event = traits::NkMove(mEvents[mFirst++]);
			if (mFirst == mEvents.Size()) {
				mEvents.Clear();
				mFirst = 0u;
			} else if (mFirst >= 1024u) {
				mEvents.Erase(mEvents.Begin(), mEvents.Begin() + static_cast<isize>(mFirst));
				mFirst = 0u;
			}
			return true;
		}

	} // namespace net
} // namespace nkentseu
