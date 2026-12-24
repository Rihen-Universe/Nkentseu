// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// NkWebSocketClient.cpp
// =============================================================================
// Description :
//   Le client WebSocket natif (voir l'en-tête).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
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
			using Lu = NkWebSocketReadResult;
			using Code = NkWebSocketCloseCode;
			using Genre = NkWebSocketEventKind;

			constexpr uint32 kBuffer = 16384u;
			constexpr uint32 kReadsPerTurn = 262144u;
			constexpr usize kResponseMax = 8192u;
			constexpr usize kEvenementsMax = 8192u;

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

			NkString RefusHTTP(const NkString &code) {
				const struct {
						const char *code;
						const char *phrase;
				} connus[] = {{"401", "le serveur refuse : jeton absent ou faux"},
							  {"403", "le serveur refuse cette origine"},
							  {"408", "le serveur refuse : ouverture trop lente"},
							  {"503", "le serveur est complet"}};
				for (const auto &connu : connus) {
					if (code == connu.code) {
						return NkString(connu.phrase);
					}
				}
				return code.Empty() ? NkString("ce serveur ne parle pas WebSocket") : NkString("le serveur refuse l'ouverture (HTTP ") + code + ")";
			}
		} // namespace

		NkWebSocketClient::~NkWebSocketClient() noexcept {
			Couper();
		}

		bool NkWebSocketClient::Connect(const NkAddress &serveur, const NkWebSocketClientOptions &options) {
			Couper();
			mError.Clear();
			mTlsCertificatRefuse = false; // (nkora-enligne-17)
			mEvenements.Clear();
			mPremier = 0u;
			mProtocole.Clear();
			mResponse.Clear();
			mOutput.Clear();
			mEnvoyes = 0u;
			mServeur = serveur;
			mOptions = options;
			if (!serveur.IsValid()) {
				mError = "adresse du serveur mal écrite";
				return false;
			}
			const bool oneLine = FitsOnOneLine(options.path) && FitsOnOneLine(options.host) && FitsOnOneLine(options.protocol) &&
								  FitsOnOneLine(options.headerName) && FitsOnOneLine(options.headerValue);
			if (!oneLine || !options.path.StartsWith('/') || options.path.Contains(" ") || options.headerName.Contains(":")) {
				mError = "option mal écrite : chemin, nom, sous-protocole ou en-tête";
				return false;
			}
			uint8 key[16] = {};
			if (!NkNetRandomBytes(key, sizeof(key))) {
				mError = "le système ne donne pas d'aléa";
				return false;
			}
			mKey = encoding::base64::NkEncode(key, sizeof(key));
			if (NkSocket::PlatformInit() != NkNetResult::NK_NET_OK) {
				mError = "le réseau du système ne démarre pas";
				return false;
			}
			if (mSocket.OpenConnection(serveur) != NkNetResult::NK_NET_OK) {
				mError = "la connexion n'a pas pu partir";
				return false;
			}
			(void)mSocket.SetNoDelay(true);
			mBuffer.Resize(kBuffer);
			mMaintenant = 0u;
			(void)mHorloge.Reset();
			mHeurePosee = false;
			mPingEnvoye = false;
			mAdieuEnvoye = false;
			mGoodbyeReceived = false;
			mAnnonce = false;
			mState = State::NK_WebSocketClientState_Connecting;
			return true;
		}

		void NkWebSocketClient::RequestOpening() {
			NkString d = NkString("GET ") + mOptions.path + " HTTP/1.1\r\nHost: " + (mOptions.host.Empty() ? mServeur.ToString() : mOptions.host);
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
			PollAt(static_cast<uint64>(mHorloge.Elapsed().ToMilliseconds()));
		}

		void NkWebSocketClient::PollAt(uint64 maintenantMs) {
			if (mState == State::NK_WebSocketClientState_Closed) {
				return;
			}
			if (!mHeurePosee) {
				// Le premier tour donne l'heure de départ : l'horloge de l'appelant ne commence pas à zéro.
				mHeurePosee = true;
				mSince = maintenantMs;
			}
			mMaintenant = maintenantMs > mMaintenant ? maintenantMs : mMaintenant;
			if (mState == State::NK_WebSocketClientState_Connecting) {
				NkNetResult r = NkNetResult::NK_NET_OK;
				// (nkora-enligne-17) Avant le 23/12 : `if (mSocket.ConnectionSettled(r))` seul ; la poignée de main TLS, par étapes,
				// occupe maintenant plusieurs Poll après la connexion TCP.
				if (!mTlsEnCours && mSocket.ConnectionSettled(r)) {
					if (r != NkNetResult::NK_NET_OK) {
						Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal),
							  r == NkNetResult::NK_NET_CONNECTION_REFUSED ? "aucun serveur n'écoute à cette adresse" : "le serveur est injoignable");
						return;
					}
					if (mOptions.tls) {
						mTlsEnCours = true;
					} else {
						mState = State::NK_WebSocketClientState_Opening;
						RequestOpening();
					}
				}
				if (mTlsEnCours) {
					// (nkora-enligne-16) wss:// : le TLS d'abord ; un refus finit ici (l'événement Closed le nomme).
					if (!OuvrirTls()) {
						return;
					}
					if (!mTlsEnCours) {
						mState = State::NK_WebSocketClientState_Opening;
						RequestOpening();
					}
				}
			}
			Drain();
			Read();
			Delais();
		}

		// ── wss:// (nkora-enligne-16, 23/12/2026) ──

		bool NkWebSocketClient::OuvrirTls() {
			// La prise BLOQUANTE (Schannel et le moteur mbed-TLS l'attendent ainsi) ; elle n'est lue que prête (Select à 0 ms).
			// (nkora-enligne-17) Un pas par Poll : faux = fini (l'événement Closed dit pourquoi) ; vrai = continuer, et mTlsEnCours
			// devient faux quand la poignée de main est faite. Le temps total est borné par openingMs (Delais).
			if (!mTls.IsOpen() && mSocket.SetNonBlocking(false) != NkNetResult::NK_NET_OK) {
				Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "TLS : la prise ne passe pas en mode bloquant");
				return false;
			}
			const NkString name = mOptions.host.Empty() ? mServeur.HostString() : mOptions.host;
			const NkVector<uint8> &pin = mOptions.tlsPinnedDer;
			bool finished = false;
			NkNetResult r = NkNetResult::NK_NET_OK;
			if (mOptions.tlsMutationOneShot) {
				// La conduite d'avant le 23/12 (contre-épreuve des bancs) : d'un seul tenant, dans le temps qui reste à l'ouverture.
				// Contre un relais local : quelques millisecondes ; par Internet : quelques allers-retours, l'image du jeu arrêtée.
				const uint64 passe = mMaintenant - mSince;
				const uint32 rest = passe >= mOptions.openingMs ? 1u : static_cast<uint32>(mOptions.openingMs - passe);
				r = mTls.Handshake(mSocket, name.CStr(), pin.Empty() ? nullptr : pin.Data(), pin.Size(), rest);
				finished = r == NkNetResult::NK_NET_OK;
			} else {
				r = mTls.HandshakeStep(mSocket, name.CStr(), pin.Empty() ? nullptr : pin.Data(), pin.Size(), finished);
			}
			if (r != NkNetResult::NK_NET_OK) {
				mTlsEnCours = false;
				mTlsCertificatRefuse = mTls.CertificateRejected();
				Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), mTls.LastError());
				return false;
			}
			mTlsEnCours = !finished;
			return true;
		}

		NkNetResult NkWebSocketClient::Recevoir(uint8 *octets, uint32 size, uint32 &lus) {
			if (!mOptions.tls) {
				return mSocket.Recv(octets, size, lus);
			}
			lus = 0u;
			if (!mTls.IsOpen()) {
				return NkNetResult::NK_NET_NOT_CONNECTED;
			}
			// La prise est bloquante : on ne la lit que si elle a quelque chose (ou si le TLS garde déjà des octets).
			if (!mTls.Pending()) {
				NkSocket *prises[1] = {&mSocket};
				NkVector<uint32> pretes;
				if (NkSocket::Select(NkSpan<NkSocket *>(prises, 1), 0u, pretes) != NkNetResult::NK_NET_OK || pretes.Empty()) {
					return NkNetResult::NK_NET_OK;
				}
			}
			return mTls.Recv(octets, size, lus);
		}

		void NkWebSocketClient::Read() {
			uint32 rest = kReadsPerTurn;
			const auto lisible = [this]() { return mState != State::NK_WebSocketClientState_Closed && mState != State::NK_WebSocketClientState_Connecting; };
			while (rest > 0u && lisible() && mEvenements.Size() - mPremier < kEvenementsMax) {
				uint32 lus = 0u;
				// (nkora-enligne-16) avant : mSocket.Recv(...) ; Recevoir passe par le TLS en wss://, sinon c'est le même appel.
				const NkNetResult r = Recevoir(mBuffer.Data(), rest < kBuffer ? rest : kBuffer, lus);
				if (r != NkNetResult::NK_NET_OK) {
					const bool opening = mState == State::NK_WebSocketClientState_Opening;
					Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal),
						  opening ? "le serveur a raccroché pendant l'ouverture" : "connexion perdue");
					return;
				}
				if (lus == 0u) {
					return;
				}
				rest -= lus;
				mLastReceived = mMaintenant;
				mPingEnvoye = false;
				usize pris = 0u;
				if (mState == State::NK_WebSocketClientState_Opening) {
					pris = ReadResponse(mBuffer.Data(), lus);
				}
				if (pris < lus && lisible() && mState != State::NK_WebSocketClientState_Opening) {
					ReadFrames(mBuffer.Data() + pris, lus - pris);
				}
			}
		}

		usize NkWebSocketClient::ReadResponse(const uint8 *octets, usize size) {
			const usize before = mResponse.Length();
			mResponse.Append(reinterpret_cast<const char *>(octets), size);
			usize end = 0u;
			for (usize i = before > 3u ? before : 3u; i < mResponse.Length() && end == 0u; ++i) {
				const char *p = mResponse.CStr() + i - 3u;
				end = p[0] == '\r' && p[1] == '\n' && p[2] == '\r' && p[3] == '\n' ? i + 1u : 0u;
			}
			if ((end == 0u ? mResponse.Length() : end) > kResponseMax) {
				Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "ce serveur ne parle pas WebSocket");
				return size;
			}
			if (end == 0u) {
				return size;
			}
			const NkString response(mResponse.CStr(), end);
			mResponse = NkString();
			const NkString code = CodeHTTP(response);
			const bool correct = code == "101" && NkHttpListContains(NkHttpHeaderValue(response, "Upgrade"), "websocket") &&
							   NkHttpListContains(NkHttpHeaderValue(response, "Connection"), "upgrade");
			// Le serveur a lu NOTRE clé : sans cette preuve, un serveur quelconque ou un cache répondrait 101.
			const bool prouve = NkHttpHeaderValue(response, "Sec-WebSocket-Accept") == NkWebSocketAcceptKey(mKey);
			const NkString protocole = NkHttpHeaderValue(response, "Sec-WebSocket-Protocol");
			if (!correct) {
				Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), RefusHTTP(code == "101" ? NkString() : code));
				return size;
			}
			if (!prouve || (!protocole.Empty() && !(protocole == mOptions.protocol))) {
				Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "la réponse du serveur ne correspond pas à la demande");
				return size;
			}
			mProtocole = protocole;
			mLecteur.Reset(false, mOptions.maxMessageBytes);
			mState = State::NK_WebSocketClientState_Open;
			NkWebSocketEvent e;
			e.kind = Genre::NK_WebSocketEventKind_Opened;
			Pousser(traits::NkMove(e));
			return end - before;
		}

		void NkWebSocketClient::ReadFrames(const uint8 *octets, usize size) {
			usize i = 0u;
			while (i < size && mState != State::NK_WebSocketClientState_Closed) {
				Lu lu = Lu::NK_WebSocketReadResult_Need_More;
				i += mLecteur.Read(octets + i, size - i, lu);
				const bool opened = mState == State::NK_WebSocketClientState_Open;
				switch (lu) {
					case Lu::NK_WebSocketReadResult_Message:
						if (opened) {
							NkWebSocketEvent e;
							e.kind = Genre::NK_WebSocketEventKind_Message;
							e.binary = mLecteur.Binary();
							e.data = traits::NkMove(mLecteur.Message());
							Pousser(traits::NkMove(e));
						}
						break;
					case Lu::NK_WebSocketReadResult_Ping:
						if (opened) {
							(void)Send(NkWebSocketOpcode::NK_WebSocketOpcode_Pong, mLecteur.Control(), mLecteur.ControlSize());
						}
						break;
					case Lu::NK_WebSocketReadResult_Close: {
						const uint16 code = mLecteur.CloseCode();
						const NkString phrase = mLecteur.CloseText();
						mGoodbyeReceived = true;
						if (opened) {
							Close(code == 1005u ? static_cast<uint16>(1000u) : code);
							Finir(code, "fermé par le serveur", phrase);
						}
						return;
					}
					case Lu::NK_WebSocketReadResult_Refused:
						if (opened) {
							Close(mLecteur.RefusalCode(), mLecteur.RefusalText());
							Finir(mLecteur.RefusalCode(), NkString("le serveur envoie une trame refusée : ") + mLecteur.RefusalText());
						}
						return;
					default:
						break;
				}
			}
		}

		void NkWebSocketClient::Delais() {
			switch (mState) {
				case State::NK_WebSocketClientState_Connecting:
				case State::NK_WebSocketClientState_Opening:
					if (mMaintenant - mSince >= mOptions.openingMs) {
						Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "le serveur ne répond pas");
					}
					break;
				case State::NK_WebSocketClientState_Open:
					if (!mPingEnvoye) {
						if (mMaintenant - mLastReceived >= mOptions.pingAfterMs) {
							mPingEnvoye = Send(NkWebSocketOpcode::NK_WebSocketOpcode_Ping, nullptr, 0u);
							mPingA = mMaintenant;
						}
					} else if (mMaintenant - mPingA >= mOptions.pongWaitMs) {
						Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "le serveur ne répond plus");
					}
					break;
				case State::NK_WebSocketClientState_Closing:
					// C'est au serveur de raccrocher le premier (RFC 6455 § 7.1.1) ; passé le délai, on raccroche.
					if (mMaintenant >= mCloseEnd) {
						Couper();
					}
					break;
				default:
					break;
			}
		}

		// ── Écrire ──

		void NkWebSocketClient::Append(NkWebSocketOpcode code, const void *octets, usize size) {
			if (mMasquesPris + 4u > sizeof(mMasques)) {
				if (!NkNetRandomBytes(mMasques, sizeof(mMasques))) {
					// Sans aléa, pas de masque juste : mieux vaut se taire que d'envoyer un masque prévisible.
					Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "le système ne donne plus d'aléa");
					return;
				}
				mMasquesPris = 0u;
			}
			NkWebSocketAppendFrame(mOutput, code, octets, size, mMasques + mMasquesPris);
			mMasquesPris += 4u;
		}

		bool NkWebSocketClient::Send(NkWebSocketOpcode code, const void *octets, usize size) {
			constexpr usize kHeader = 14u;
			if (mState != State::NK_WebSocketClientState_Open) {
				return false;
			}
			if (SendQueueBytes() + size + kHeader > mOptions.maxSendQueueBytes) {
				mError = "la file d'envoi est pleine";
				return false;
			}
			Append(code, octets, size);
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

		bool NkWebSocketClient::SendBinary(const void *octets, usize size) {
			return (octets != nullptr || size == 0u) && Send(NkWebSocketOpcode::NK_WebSocketOpcode_Binary, octets, size);
		}

		void NkWebSocketClient::Drain() {
			// (nkora-enligne-16) wss:// : la prise est bloquante, le TLS chiffre et envoie TOUT ; rien ne reste en file.
			if (mOptions.tls && mTls.IsOpen() && mState != State::NK_WebSocketClientState_Closed) {
				if (mEnvoyes < mOutput.Size()) {
					// Un échec n'est pas jugé ici, comme ci-dessous : le serveur est peut-être parti ; Lire() conclura.
					(void)mTls.Send(mOutput.Data() + mEnvoyes, static_cast<uint32>(mOutput.Size() - mEnvoyes));
				}
				mOutput.Clear();
				mEnvoyes = 0u;
				return;
			}
			while (mState != State::NK_WebSocketClientState_Closed && mState != State::NK_WebSocketClientState_Connecting && mEnvoyes < mOutput.Size()) {
				const usize rest = mOutput.Size() - mEnvoyes;
				uint32 partis = 0u;
				const NkNetResult r = mSocket.SendSome(mOutput.Data() + mEnvoyes, static_cast<uint32>(rest < 65536u ? rest : 65536u), partis);
				if (r == NkNetResult::NK_NET_BUFFER_FULL || (r == NkNetResult::NK_NET_OK && partis == 0u)) {
					break;
				}
				if (r != NkNetResult::NK_NET_OK) {
					// Le serveur est parti ; ce qu'il a dit avant de partir est peut-être encore à lire : Lire() conclura.
					mOutput.Clear();
					mEnvoyes = 0u;
					return;
				}
				mEnvoyes += partis;
			}
			if (mEnvoyes == mOutput.Size()) {
				mOutput.Clear();
				mEnvoyes = 0u;
			} else if (mEnvoyes > 65536u) {
				const usize rest = mOutput.Size() - mEnvoyes;
				memory::NkMove(mOutput.Data(), mOutput.Data() + mEnvoyes, rest);
				mOutput.Resize(rest);
				mEnvoyes = 0u;
			}
		}

		// ── Fermer ──

		void NkWebSocketClient::Close(uint16 code, const NkString &phrase) {
			if (mState == State::NK_WebSocketClientState_Connecting || mState == State::NK_WebSocketClientState_Opening) {
				Finir(code, "fermé par ce client");
				return;
			}
			if (mState != State::NK_WebSocketClientState_Open || mAdieuEnvoye) {
				return;
			}
			mAdieuEnvoye = true;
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
			mCloseEnd = mMaintenant + mOptions.closingMs;
			if (!mGoodbyeReceived && mLecteur.RefusalCode() == 0u) {
				// L'application ferme : elle le sait déjà, mais l'événement arrive comme pour toute autre fin.
				NkWebSocketEvent e;
				e.kind = Genre::NK_WebSocketEventKind_Closed;
				e.code = correct;
				e.reason = "fermé par ce client";
				mAnnonce = true;
				Pousser(traits::NkMove(e));
			}
		}

		void NkWebSocketClient::Finir(uint16 code, const NkString &raison, const NkString &received) {
			if (!mAnnonce) {
				mAnnonce = true;
				NkWebSocketEvent e;
				e.kind = Genre::NK_WebSocketEventKind_Closed;
				e.code = code;
				e.reason = raison;
				e.data = received;
				mError = raison;
				Pousser(traits::NkMove(e));
			}
			// Un adieu en route attend que le serveur raccroche (Delais) ; toute autre fin coupe ici.
			if (mState != State::NK_WebSocketClientState_Closing || code == static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal)) {
				Couper();
			}
		}

		void NkWebSocketClient::Couper() {
			mTls.Close(); // (nkora-enligne-16) wss:// : le close_notify d'abord, la prise ensuite ; sans TLS, rien
			// (nkora-enligne-18) Une poignée de main coupée en route (délai, Close) ne doit pas survivre : sinon la connexion
			// suivante sauterait l'attente de la connexion TCP et commencerait le TLS sur une prise pas encore connectée.
			mTlsEnCours = false;
			mSocket.Close();
			mOutput.Clear();
			mEnvoyes = 0u;
			mState = State::NK_WebSocketClientState_Closed;
		}

		void NkWebSocketClient::Pousser(NkWebSocketEvent &&evenement) {
			mEvenements.PushBack(traits::NkMove(evenement));
		}

		bool NkWebSocketClient::NextEvent(NkWebSocketEvent &evenement) {
			if (mPremier >= mEvenements.Size()) {
				return false;
			}
			evenement = traits::NkMove(mEvenements[mPremier++]);
			if (mPremier == mEvenements.Size()) {
				mEvenements.Clear();
				mPremier = 0u;
			} else if (mPremier >= 1024u) {
				mEvenements.Erase(mEvenements.Begin(), mEvenements.Begin() + static_cast<isize>(mPremier));
				mPremier = 0u;
			}
			return true;
		}

	} // namespace net
} // namespace nkentseu
