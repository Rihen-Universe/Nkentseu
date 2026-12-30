/**
 * @file NkWebSocketHost.cpp
 * @brief Le serveur WebSocket à plusieurs clients (voir l'en-tête).
 * @details Caractéristiques :
 *          - Chaque borne tient en UN endroit, nommé par un commentaire « BORNE ». Les
 *            contre-épreuves (tests/tools/websocket_counter_checks.py) les retirent
 *            une par une dans une COPIE de ce fichier : chaque témoin du banc doit
 *            rougir. Aucun interrupteur de banc ne vit donc dans le produit.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "pch.h"
#include "NKNetwork/Transport/NkWebSocketHost.h"

#include "NKContainers/String/Encoding/NkBase64.h"
#include "NKMemory/NKMemory.h"
#include "NKMemory/NkFunction.h"
#include "NKNetwork/Core/NkNetDefines.h"

namespace nkentseu {
	namespace net {

		namespace {
			using ReadResult = NkWebSocketReadResult;
			using Refusal = NkWebSocketRefusal;
			using Code = NkWebSocketCloseCode;
			using Kind = NkWebSocketEventKind;

			constexpr uint32 kBuffer = 16384u;
			/// Ce qu'un tour de boucle lit d'UN client, au plus : un client bavard ne retarde pas les autres.
			constexpr uint32 kReadsPerTurn = 65536u;
			/// La requête d'ouverture la plus longue. Celle d'un navigateur fait moins de 1 Ko.
			constexpr usize kOpeningMax = 8192u;
			/// Les événements que le programme n'a pas encore pris : au-delà, le serveur ne lit plus.
			constexpr usize kEventsMax = 8192u;
			constexpr usize kMaxPendingBytes = 16u * 1024u * 1024u;
			/// Les refus écrits au journal par seconde : un client malveillant ne remplit pas le disque de l'hôte.
			constexpr uint32 kLinesPerSecond = 10u;
			/// Un tampon d'envoi vidé rend sa mémoire au-delà de cette taille.
			constexpr usize kKeptOutput = 65536u;

			constexpr const char *kBadOpening =
				"HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			// clang-format off
			constexpr const char *kBadVersion =
				"HTTP/1.1 426 Upgrade Required\r\nSec-WebSocket-Version: 13\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			constexpr const char *kNoToken = "HTTP/1.1 401 Unauthorized\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			// clang-format on
			constexpr const char *kOriginRefused =
				"HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			/// Aucun des sous-protocoles demandés n'est celui du serveur.
			constexpr const char *kProtocolRefused =
				"HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			constexpr const char *kTooSlow =
				"HTTP/1.1 408 Request Timeout\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			constexpr const char *kTooLong =
				"HTTP/1.1 431 Request Header Fields Too Large\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			constexpr const char *kFull =
				"HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";

			enum class NkLinkState : uint8 {
				NK_LinkState_Opening,
				NK_LinkState_Open,
				NK_LinkState_Closing,
				NK_LinkState_Dead
			};

			/// Compare sans s'arrêter à la première différence : le temps de réponse n'apprend rien sur le jeton.
			bool SameSecret(const NkString &a, const NkString &b) {
				uint32 gap = a.Length() == b.Length() ? 0u : 1u;
				for (usize i = 0u; i < a.Length(); ++i) {
					const char other = i < b.Length() ? b[i] : '\0';
					gap |= static_cast<uint32>(static_cast<uint8>(a[i]) ^ static_cast<uint8>(other));
				}
				return gap == 0u;
			}

			/// Une seule clé, et elle porte 16 octets : RFC 6455 § 4.1.
			bool IsKeyValid(const NkString &request, NkString &key) {
				uint32 howMany = 0u;
				key = NkHttpHeaderValue(request, "Sec-WebSocket-Key", &howMany);
				if (howMany != 1u || key.Length() != 24u) {
					return false;
				}
				uint8 bytes[32] = {};
				usize size = sizeof(bytes);
				return encoding::base64::NkDecode(NkStringView(key.CStr(), key.Length()), bytes, &size) && size == 16u;
			}

			/// « GET /chemin HTTP/1.1 », les en-têtes obligatoires, et rien d'ambigu.
			bool IsOpeningRequest(const NkString &request) {
				usize end = 0u;
				while (end < request.Length() && request[end] != '\r' && request[end] != '\n') {
					++end;
				}
				const NkStringView line(request.CStr(), end);
				uint32 hosts = 0u;
				(void)NkHttpHeaderValue(request, "Host", &hosts);
				return line.StartsWith("GET /") && line.EndsWith(" HTTP/1.1") && hosts == 1u &&
					   NkHttpListContains(NkHttpHeaderValue(request, "Upgrade"), "websocket") &&
					   NkHttpListContains(NkHttpHeaderValue(request, "Connection"), "upgrade");
			}

			const char *EmptyBound(const NkWebSocketLimits &b) {
				const struct {
						uint32 value;
						const char *name;
				} bounds[] = {{b.maxClients, "maxClients"},
							  {b.maxOpening, "maxOpening"},
							  {b.openingMs, "openingMs"},
							  {b.maxMessageBytes, "maxMessageBytes"},
							  {b.messagesPerSecond, "messagesPerSecond"},
							  {b.bytesPerSecond, "bytesPerSecond"},
							  {b.maxSendQueueBytes, "maxSendQueueBytes"},
							  {b.pingAfterMs, "pingAfterMs"},
							  {b.pongWaitMs, "pongWaitMs"},
							  {b.closingMs, "closingMs"}};

				for (const auto &bound : bounds) {
					if (bound.value == 0u) {
						return bound.name;
					}
				}
				return nullptr;
			}

			/// Pourquoi une écoute a échoué, en clair.
			NkString ListenFailure(const NkAddress &address, int32 code) {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				const bool taken = code == WSAEADDRINUSE || code == WSAEACCES;
				const bool absent = code == WSAEADDRNOTAVAIL;
#elif defined(NKENTSEU_PLATFORM_POSIX)
				const bool taken = code == EADDRINUSE;
				const bool absent = code == EADDRNOTAVAIL;
#else
				const bool taken = false;
				const bool absent = false;
#endif
				if (taken) {
					return NkString::Format("le port %u est déjà pris par un autre programme",
											static_cast<unsigned>(address.Port()));
				}
				if (absent) {
					return NkString("l'adresse ") + address.HostString() + " n'est pas une adresse de cette machine";
				}
				return NkString("l'écoute de ") + address.ToString() +
					   NkString::Format(" est refusée par le système (code %d)", static_cast<int>(code));
			}
		} // namespace

		/// Une connexion : son état, ses tampons, ses débits. Rien n'est partagé entre deux clients.
		struct NkWebSocketHost::NkLink {
				uint32 number = 0u;
				NkLinkState state = NkLinkState::NK_LinkState_Opening;
				NkSocket socket;
				NkAddress address;

				uint64 since = 0u;
				uint64 lastReceived = 0u;
				uint64 pingA = 0u;
				uint64 closeEnd = 0u;
				bool pingSent = false;
				bool closeReceived = false;
				bool closeSent = false;
				bool deaf = false; ///< on lit encore, pour que l'autre bout reçoive notre adieu, mais on jette
				bool slot = false; ///< il occupe une des places (maxClients)

				NkString request;
				NkWebSocketReader reader;
				NkVector<uint8> output;
				usize sent = 0u;

				uint64 refillAt = 0u;
				float64 tokensMessages = 0.0;
				float64 tokensBytes = 0.0;
				float64 patience = 0.0;
				uint64 lastExcess = 0u;
				bool excess = false;

				bool SendFinished() const {
					return sent == output.Size();
				}
		};

		NkWebSocketHost::~NkWebSocketHost() noexcept {
			Stop(0u);
		}

		void NkWebSocketHost::AcceptProtocol(const char *name) {
			mProtocol = NkString(name != nullptr ? name : "");
		}

		void NkWebSocketHost::RequireHeader(const char *name, const NkString &value) {
			mHeader = NkString(name != nullptr ? name : "");
			mHeaderValue = value;
		}

		void NkWebSocketHost::AllowOrigin(const char *origin) {
			if (origin != nullptr && *origin != '\0') {
				mOrigins.PushBack(NkString(origin));
			}
		}

		// ── Écouter ──

		bool NkWebSocketHost::Start(uint16 port, const NkWebSocketLimits &bounds) {
			return Start(NkAddress::Loopback(port), bounds);
		}

		bool NkWebSocketHost::Start(const NkAddress &address, const NkWebSocketLimits &bounds) {
			Stop(0u);
			mError.Clear();
			const char *empty = EmptyBound(bounds);
			if (empty != nullptr) {
				mError = NkString("la borne ") + empty + " ne peut pas être nulle";
				return false;
			}
			if (!address.HasHost()) {
				mError = "adresse d'écoute mal écrite";
				return false;
			}
			if (NkSocket::PlatformInit() != NkNetResult::NK_NetResult_OK) {
				mError = "le réseau du système ne démarre pas";
				return false;
			}
			if (mListen.OpenListener(address, 128u) != NkNetResult::NK_NetResult_OK) {
				mError = ListenFailure(address, mListen.GetLastError());
				return false;
			}
			mAddress = mListen.GetLocalAddr();
			mBounds = bounds;
			mEvents.Clear();
			mFirst = 0u;
			mPendingBytes = 0u;
			for (uint64 &refusal : mRefusal) {
				refusal = 0u;
			}
			mLogWindow = 0u;
			mLogLines = 0u;
			mSuppressedLines = 0u;
			mNow = 0u;
			(void)mClock.Reset();
			mBuffer.Resize(kBuffer);
			mRunning = true;
			NK_NET_LOG_INFO("serveur WebSocket : écoute {0}, {1} clients au plus", mAddress.ToString(),
							mBounds.maxClients);
			if (!mAddress.IsLoopback()) {
				// clang-format off
				NK_NET_LOG_WARN("serveur WebSocket OUVERT AU RÉSEAU et SANS CHIFFREMENT : ce que les clients envoient se lit en chemin");
				// clang-format on
			}
			return true;
		}

		void NkWebSocketHost::Stop(uint32 waitMs) {
			if (!mRunning) {
				return;
			}
			mStop = true;
			mListen.Close();
			for (usize i = 0u; i < mLinks.Size(); ++i) {
				NkLink &link = *mLinks[i];
				if (link.state == NkLinkState::NK_LinkState_Opening) {
					Cut(link, "arrêt du serveur");
				}
				Close(link, static_cast<uint16>(Code::NK_WebSocketCloseCode_Going_Away), "serveur arrêté",
					  "arrêt du serveur");
			}
			Sweep();
			const uint64 start = mNow;
			const NkChrono waitClock;
			uint64 elapsed = 0u;
			while (!mLinks.Empty() && elapsed < waitMs) {
				PollAt(start + elapsed);
				NkChrono::SleepMilliseconds(1);
				elapsed = static_cast<uint64>(waitClock.Elapsed().ToMilliseconds());
			}
			for (usize i = 0u; i < mLinks.Size(); ++i) {
				Cut(*mLinks[i], "arrêt du serveur");
			}
			Sweep();
			if (mSuppressedLines > 0u) {
				NK_NET_LOG_WARN("{0} autre(s) refus, non détaillés", mSuppressedLines);
				mSuppressedLines = 0u;
			}
			mStop = false;
			mRunning = false;
			NK_NET_LOG_INFO("serveur WebSocket arrêté, {0} refus en tout", RefusalCount());
		}

		// ── À chaque tour de boucle ──

		void NkWebSocketHost::Poll() {
			PollAt(static_cast<uint64>(mClock.Elapsed().ToMilliseconds()));
		}

		void NkWebSocketHost::PollAt(uint64 nowMs) {
			if (!mRunning) {
				return;
			}
			mNow = nowMs > mNow ? nowMs : mNow;
			if (mSuppressedLines > 0u && mNow - mLogWindow >= 1000u) {
				NK_NET_LOG_WARN("{0} autre(s) refus, non détaillés", mSuppressedLines);
				mSuppressedLines = 0u;
			}
			Accept();
			for (usize i = 0u; i < mLinks.Size(); ++i) {
				Serve(*mLinks[i]);
			}
			Sweep();
		}

		void NkWebSocketHost::Accept() {
			// BORNE maxOpening : au-delà, les connexions attendent dans la file du système, aucune n'est refusée.
			while (!mStop && mOpenings < mBounds.maxOpening && PendingEvents() < kEventsMax) {
				NkSocket socket;
				NkAddress address;
				const NkNetResult r = mListen.Accept(socket, address);
				if (r != NkNetResult::NK_NetResult_OK || !socket.IsValid()) {
					return;
				}
				// Linux ne fait pas hériter ce mode de la prise d'écoute.
				if (socket.SetNonBlocking(true) != NkNetResult::NK_NetResult_OK) {
					continue;
				}
				(void)socket.SetNoDelay(true);
				NkLink *link = memory::NkGetDefaultAllocator().New<NkLink>();
				if (link == nullptr) {
					return;
				}
				link->number = ++mLastNumber;
				link->socket = traits::NkMove(socket);
				link->address = address;
				link->since = mNow;
				link->lastReceived = mNow;
				link->refillAt = mNow;
				link->tokensMessages = static_cast<float64>(mBounds.messagesPerSecond);
				link->tokensBytes = static_cast<float64>(mBounds.bytesPerSecond);
				link->patience = 4.0 * static_cast<float64>(mBounds.messagesPerSecond);
				mLinks.PushBack(link);
				++mOpenings;
			}
		}

		void NkWebSocketHost::Serve(NkLink &link) {
			Reload(link);
			// Lire AVANT de juger les délais : après un long arrêt du programme, la réponse d'un client est déjà là.
			Read(link);
			Drain(link);
			Delays(link);
		}

		void NkWebSocketHost::Reload(NkLink &link) {
			const float64 seconds = static_cast<float64>(mNow - link.refillAt) * 0.001;
			link.refillAt = mNow;
			const float64 messages = static_cast<float64>(mBounds.messagesPerSecond);
			const float64 bytes = static_cast<float64>(mBounds.bytesPerSecond);
			const auto fill = [](float64 &bucket, float64 addition, float64 full) {
				bucket = bucket + addition < full ? bucket + addition : full;
			};
			fill(link.tokensMessages, seconds * messages, messages);
			fill(link.tokensBytes, seconds * bytes, bytes);
			// Un client qui dépasse d'un peu garde sa place ; celui qui envoie plus d'une fois et demie son débit, sans
			// s'arrêter, épuise cette réserve.
			fill(link.patience, seconds * messages * 0.5, 4.0 * messages);
		}

		void NkWebSocketHost::Read(NkLink &link) {
			uint32 rest = kReadsPerTurn;
			while (rest > 0u && link.state != NkLinkState::NK_LinkState_Dead) {
				uint32 wanted = rest < kBuffer ? rest : kBuffer;
				if (link.state == NkLinkState::NK_LinkState_Open) {
					// BORNE bytesPerSecond : ce qui dépasse n'est pas LU ; TCP fait ralentir le client.
					wanted = link.tokensBytes < static_cast<float64>(wanted) ? static_cast<uint32>(link.tokensBytes)
																			 : wanted;
					if (wanted == 0u || PendingEvents() >= kEventsMax || mPendingBytes >= kMaxPendingBytes) {
						return;
					}
				}
				uint32 read = 0u;
				const NkNetResult r = link.socket.Recv(mBuffer.Data(), wanted, read);
				if (r != NkNetResult::NK_NetResult_OK) {
					Cut(link, r == NkNetResult::NK_NetResult_Not_Connected ? "parti sans adieu" : "connexion perdue");
					return;
				}
				if (read == 0u) {
					return;
				}
				rest -= read;
				link.lastReceived = mNow;
				link.pingSent = false;
				if (link.state == NkLinkState::NK_LinkState_Opening) {
					ReadOpening(link, mBuffer.Data(), read);
				} else {
					link.tokensBytes -= static_cast<float64>(read);
					ReadFrames(link, mBuffer.Data(), read);
				}
			}
		}

		void NkWebSocketHost::ReadOpening(NkLink &link, const uint8 *bytes, usize size) {
			// La fin des en-têtes peut tomber entre deux morceaux : on reprend trois octets plus tôt.
			const usize before = link.request.Length();
			link.request.Append(reinterpret_cast<const char *>(bytes), size);
			usize end = 0u;
			for (usize i = before > 3u ? before : 3u; i < link.request.Length() && end == 0u; ++i) {
				const char *p = link.request.CStr() + i - 3u;
				end = p[0] == '\r' && p[1] == '\n' && p[2] == '\r' && p[3] == '\n' ? i + 1u : 0u;
			}
			// BORNE de la requête d'ouverture.
			if ((end == 0u ? link.request.Length() : end) > kOpeningMax) {
				RefuseOpening(link, Refusal::NK_WebSocketRefusal_Bad_Opening, kTooLong);
				return;
			}
			if (end == 0u) {
				return;
			}
			const NkString request(link.request.CStr(), end);
			link.request = NkString();
			Open(link, request);
			if (link.state == NkLinkState::NK_LinkState_Open && end - before < size) {
				ReadFrames(link, bytes + (end - before), size - (end - before));
			}
		}

		void NkWebSocketHost::Open(NkLink &link, const NkString &request) {
			NkString key;
			if (!IsOpeningRequest(request) || !IsKeyValid(request, key)) {
				RefuseOpening(link, Refusal::NK_WebSocketRefusal_Bad_Opening, kBadOpening);
				return;
			}
			if (!(NkHttpHeaderValue(request, "Sec-WebSocket-Version") == "13")) {
				RefuseOpening(link, Refusal::NK_WebSocketRefusal_Bad_Opening, kBadVersion);
				return;
			}
			uint32 origins = 0u;
			const NkString origin = NkHttpHeaderValue(request, "Origin", &origins);
			bool allowed = origins == 0u;
			for (usize i = 0u; i < mOrigins.Size() && !allowed; ++i) {
				const NkString &accepted = mOrigins[i];
				allowed = accepted == "*" || NkStringView(origin.CStr(), origin.Length())
												 .EqualsIgnoreCase(NkStringView(accepted.CStr(), accepted.Length()));
			}
			// BORNE de l'origine : une page web que personne n'a admise.
			if (!allowed) {
				RefuseOpening(link, Refusal::NK_WebSocketRefusal_Origin, kOriginRefused);
				return;
			}
			if (!mHeader.Empty() && !SameSecret(NkHttpHeaderValue(request, mHeader.CStr()), mHeaderValue)) {
				RefuseOpening(link, Refusal::NK_WebSocketRefusal_Header, kNoToken);
				return;
			}
			// BORNE du sous-protocole : un client qui DEMANDE des sous-protocoles dont aucun n'est le nôtre parle une
			// autre langue ; lui ouvrir sans en choisir un le laisserait croire le contraire. Un client qui n'en
			// demande aucun reste admis (RFC 6455, § 4.2.2 : le serveur n'est pas tenu d'en choisir un).
			uint32 askedProtocols = 0u;
			const NkString asked = NkHttpHeaderValue(request, "Sec-WebSocket-Protocol", &askedProtocols);
			if (!mProtocol.Empty() && askedProtocols > 0u && !NkHttpListContains(asked, mProtocol.CStr())) {
				RefuseOpening(link, Refusal::NK_WebSocketRefusal_Protocol, kProtocolRefused);
				return;
			}
			// BORNE maxClients. Un client dont la fermeture n'est pas finie tient encore sa place.
			if (mSlots >= mBounds.maxClients) {
				RefuseOpening(link, Refusal::NK_WebSocketRefusal_Full, kFull);
				return;
			}
			// clang-format off
			NkString response("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ");
			// clang-format on
			response += NkWebSocketAcceptKey(key);
			response += "\r\n";
			if (!mProtocol.Empty() &&
				NkHttpListContains(NkHttpHeaderValue(request, "Sec-WebSocket-Protocol"), mProtocol.CStr())) {
				response += NkString("Sec-WebSocket-Protocol: ") + mProtocol + "\r\n";
			}
			response += "\r\n";
			for (usize i = 0u; i < response.Length(); ++i) {
				link.output.PushBack(static_cast<uint8>(response[i]));
			}
			--mOpenings;
			++mSlots;
			++mOpen;
			link.slot = true;
			link.state = NkLinkState::NK_LinkState_Open;
			link.reader.Reset(true, mBounds.maxMessageBytes);
			NkWebSocketEvent e;
			e.kind = Kind::NK_WebSocketEventKind_Opened;
			e.client = link.number;
			Push(traits::NkMove(e));
			Drain(link);
		}

		void NkWebSocketHost::ReadFrames(NkLink &link, const uint8 *bytes, usize size) {
			usize i = 0u;
			while (i < size && !link.deaf && link.state != NkLinkState::NK_LinkState_Dead) {
				ReadResult read = ReadResult::NK_WebSocketReadResult_Need_More;
				i += link.reader.Read(bytes + i, size - i, read);
				const bool opened = link.state == NkLinkState::NK_LinkState_Open;
				switch (read) {
					case ReadResult::NK_WebSocketReadResult_Message:
						if (opened) {
							ReceiveMessage(link);
						}
						break;
					case ReadResult::NK_WebSocketReadResult_Ping:
						if (opened && MessageToken(link)) {
							(void)Send(link, NkWebSocketOpcode::NK_WebSocketOpcode_Pong, link.reader.Control(),
									   link.reader.ControlSize());
						}
						break;
					case ReadResult::NK_WebSocketReadResult_Close: {
						link.closeReceived = true;
						const uint16 code = link.reader.CloseCode();
						const NkString received = link.reader.CloseText();
						if (opened) {
							// On répond par le même code (1000 si le client n'en a pas donné), puis on ferme.
							Announce(link, code, "parti", received);
							Close(link, code == 1005u ? static_cast<uint16>(1000u) : code, NkString(), NkString());
						}
						link.deaf = true;
						break;
					}
					case ReadResult::NK_WebSocketReadResult_Refused: {
						const uint16 code = link.reader.RefusalCode();
						Refusal reason = Refusal::NK_WebSocketRefusal_Bad_Frame;
						const char *detail = "";
						if (code == static_cast<uint16>(Code::NK_WebSocketCloseCode_Too_Big)) {
							reason = Refusal::NK_WebSocketRefusal_Message_Too_Long;
						} else if (code == static_cast<uint16>(Code::NK_WebSocketCloseCode_Invalid_Text)) {
							reason = Refusal::NK_WebSocketRefusal_Invalid_Text;
						} else {
							detail = link.reader.RefusalText();
						}
						if (opened) {
							RefuseClient(link, reason, code, detail);
						}
						link.deaf = true;
						break;
					}
					default:
						break;
				}
			}
		}

		bool NkWebSocketHost::MessageToken(NkLink &link) {
			// BORNE messagesPerSecond.
			if (link.tokensMessages >= 1.0) {
				link.tokensMessages -= 1.0;
				return true;
			}
			// BORNE de l'inondation : la réserve de patience est vide.
			if (link.patience < 1.0) {
				RefuseClient(link, Refusal::NK_WebSocketRefusal_Flood,
							 static_cast<uint16>(Code::NK_WebSocketCloseCode_Policy), "");
				return false;
			}
			link.patience -= 1.0;
			// Compté à chaque fois, mais écrit une fois par seconde et par client.
			if (!link.excess || mNow - link.lastExcess >= 1000u) {
				Count(link, Refusal::NK_WebSocketRefusal_Too_Many_Messages, "");
				link.lastExcess = mNow;
				link.excess = true;
			} else {
				++mRefusal[static_cast<usize>(Refusal::NK_WebSocketRefusal_Too_Many_Messages)];
			}
			return false;
		}

		void NkWebSocketHost::ReceiveMessage(NkLink &link) {
			if (!MessageToken(link)) {
				return;
			}
			NkWebSocketEvent e;
			e.kind = Kind::NK_WebSocketEventKind_Message;
			e.client = link.number;
			e.binary = link.reader.Binary();
			e.data = traits::NkMove(link.reader.Message());
			Push(traits::NkMove(e));
		}

		void NkWebSocketHost::Delays(NkLink &link) {
			switch (link.state) {
				case NkLinkState::NK_LinkState_Opening:
					// BORNE openingMs : le temps compte depuis l'ARRIVÉE, pas depuis le dernier octet.
					if (mNow - link.since >= mBounds.openingMs) {
						RefuseOpening(link, Refusal::NK_WebSocketRefusal_Slow_Opening, kTooSlow);
					}
					break;
				case NkLinkState::NK_LinkState_Open:
					if (!link.pingSent) {
						if (mNow - link.lastReceived >= mBounds.pingAfterMs) {
							link.pingSent = Send(link, NkWebSocketOpcode::NK_WebSocketOpcode_Ping, nullptr, 0u);
							link.pingA = mNow;
						}
					} else if (mNow - link.pingA >= mBounds.pongWaitMs) {
						// BORNE pongWaitMs.
						RefuseClient(link, Refusal::NK_WebSocketRefusal_Silent_Client,
									 static_cast<uint16>(Code::NK_WebSocketCloseCode_Policy), "");
						Cut(link, "muet");
					}
					break;
				case NkLinkState::NK_LinkState_Closing:
					// BORNE closingMs.
					if ((link.closeReceived && link.SendFinished()) || mNow >= link.closeEnd) {
						Cut(link, "fermé");
					}
					break;
				default:
					break;
			}
		}

		// ── Écrire ──

		bool NkWebSocketHost::Send(NkLink &link, NkWebSocketOpcode code, const void *bytes, usize size) {
			constexpr usize kHeader = 10u;
			if (link.state != NkLinkState::NK_LinkState_Open) {
				return false;
			}
			if (size + kHeader > mBounds.maxSendQueueBytes) {
				mError = "message plus long que maxSendQueueBytes : il n'est pas envoyé";
				return false;
			}
			// BORNE maxSendQueueBytes.
			if (link.output.Size() - link.sent + size + kHeader > mBounds.maxSendQueueBytes) {
				RefuseClient(link, Refusal::NK_WebSocketRefusal_Slow_Client,
							 static_cast<uint16>(Code::NK_WebSocketCloseCode_Policy), "");
				Cut(link, "trop lent");
				return false;
			}
			NkWebSocketAppendFrame(link.output, code, bytes, size, nullptr);
			Drain(link);
			return link.state == NkLinkState::NK_LinkState_Open;
		}

		void NkWebSocketHost::Drain(NkLink &link) {
			while (link.state != NkLinkState::NK_LinkState_Dead && !link.SendFinished()) {
				const usize rest = link.output.Size() - link.sent;
				uint32 gone = 0u;
				const NkNetResult r =
					link.socket.SendSome(link.output.Data() + link.sent,
										 static_cast<uint32>(rest < kReadsPerTurn ? rest : kReadsPerTurn), gone);
				if (r == NkNetResult::NK_NetResult_Buffer_Full || (r == NkNetResult::NK_NetResult_OK && gone == 0u)) {
					break;
				}
				if (r != NkNetResult::NK_NetResult_OK) {
					Cut(link, "connexion perdue");
					return;
				}
				link.sent += gone;
			}
			if (link.SendFinished()) {
				if (link.output.Capacity() > kKeptOutput) {
					link.output = NkVector<uint8>();
				} else {
					link.output.Clear();
				}
				link.sent = 0u;
			} else if (link.sent > kKeptOutput) {
				const usize rest = link.output.Size() - link.sent;
				memory::NkMove(link.output.Data(), link.output.Data() + link.sent, rest);
				link.output.Resize(rest);
				link.sent = 0u;
			}
		}

		bool NkWebSocketHost::SendText(uint32 client, const NkString &text) {
			NkLink *link = FindOpen(client);
			return link != nullptr && NkWebSocketTextIsValid(text) &&
				   Send(*link, NkWebSocketOpcode::NK_WebSocketOpcode_Text, text.CStr(), text.Length());
		}

		bool NkWebSocketHost::SendBinary(uint32 client, const void *bytes, usize size) {
			NkLink *link = FindOpen(client);
			return link != nullptr && (bytes != nullptr || size == 0u) &&
				   Send(*link, NkWebSocketOpcode::NK_WebSocketOpcode_Binary, bytes, size);
		}

		uint32 NkWebSocketHost::BroadcastText(const NkString &text, uint32 exceptClient) {
			if (!NkWebSocketTextIsValid(text)) {
				return 0u;
			}
			uint32 served = 0u;
			for (usize i = 0u; i < mLinks.Size(); ++i) {
				if (mLinks[i]->number != exceptClient &&
					Send(*mLinks[i], NkWebSocketOpcode::NK_WebSocketOpcode_Text, text.CStr(), text.Length())) {
					++served;
				}
			}
			return served;
		}

		void NkWebSocketHost::Disconnect(uint32 client, uint16 code, const NkString &phrase) {
			NkLink *link = FindOpen(client);
			if (link != nullptr) {
				// 1005 et 1006 ne s'écrivent jamais dans une trame.
				const bool written = code >= 1000u && code <= 4999u && code != 1004u && code != 1005u && code != 1006u;
				Close(*link, written ? code : static_cast<uint16>(1000u),
					  NkWebSocketTextIsValid(phrase) ? phrase : NkString(), "fermé par ce serveur");
			}
		}

		// ── Refuser et fermer ──

		const char *NkWebSocketHost::RefusalText(NkWebSocketRefusal reason) noexcept {
			switch (reason) {
				case Refusal::NK_WebSocketRefusal_Bad_Opening:
					return "ce n'est pas une ouverture WebSocket";
				case Refusal::NK_WebSocketRefusal_Slow_Opening:
					return "ouverture trop lente";
				case Refusal::NK_WebSocketRefusal_Header:
					return "jeton absent ou faux";
				case Refusal::NK_WebSocketRefusal_Origin:
					return "page web non admise";
				case Refusal::NK_WebSocketRefusal_Full:
					return "trop de clients";
				case Refusal::NK_WebSocketRefusal_Bad_Frame:
					return "trame mal formée";
				case Refusal::NK_WebSocketRefusal_Message_Too_Long:
					return "message trop long";
				case Refusal::NK_WebSocketRefusal_Invalid_Text:
					return "texte invalide";
				case Refusal::NK_WebSocketRefusal_Too_Many_Messages:
					return "messages au-delà du débit, refusés";
				case Refusal::NK_WebSocketRefusal_Flood:
					return "inondation, client coupé";
				case Refusal::NK_WebSocketRefusal_Slow_Client:
					return "client trop lent, coupé";
				case Refusal::NK_WebSocketRefusal_Silent_Client:
					return "client muet, coupé";
				case Refusal::NK_WebSocketRefusal_Protocol:
					return "sous-protocole demandé inconnu";
				default:
					return "";
			}
		}

		void NkWebSocketHost::Count(const NkLink &link, NkWebSocketRefusal reason, const char *detail) {
			++mRefusal[static_cast<usize>(reason)];
			if (mNow - mLogWindow >= 1000u) {
				mLogWindow = mNow;
				mLogLines = 0u;
			}
			if (mLogLines >= kLinesPerSecond) {
				++mSuppressedLines;
				return;
			}
			++mLogLines;
			// Le détail est une phrase à NOUS : rien de ce que le client envoie n'entre dans cette ligne.
			const bool precise = detail[0] != '\0';
			NK_NET_LOG_WARN("client {0} ({1}) : {2}{3}{4}", link.number, link.address.ToString(), RefusalText(reason),
							precise ? " : " : "", detail);
		}

		void NkWebSocketHost::RefuseOpening(NkLink &link, NkWebSocketRefusal reason, const char *response) {
			Count(link, reason, "");
			uint32 gone = 0u;
			// Une réponse tient toujours dans le tampon d'une connexion neuve ; si elle ne part pas, tant pis pour
			// elle.
			(void)link.socket.SendSome(response, static_cast<uint32>(NkStringView(response).Length()), gone);
			Cut(link, RefusalText(reason));
		}

		void NkWebSocketHost::RefuseClient(NkLink &link, NkWebSocketRefusal reason, uint16 code, const char *detail) {
			Count(link, reason, detail);
			Close(link, code, RefusalText(reason), RefusalText(reason));
		}

		void NkWebSocketHost::Announce(NkLink &link, uint16 code, const NkString &reason, const NkString &received) {
			if (link.state != NkLinkState::NK_LinkState_Open) {
				return;
			}
			--mOpen;
			link.state = NkLinkState::NK_LinkState_Closing;
			link.closeEnd = mNow + mBounds.closingMs;
			NkWebSocketEvent e;
			e.kind = Kind::NK_WebSocketEventKind_Closed;
			e.client = link.number;
			e.code = code;
			e.reason = reason;
			e.data = received;
			Push(traits::NkMove(e));
		}

		void NkWebSocketHost::Close(NkLink &link, uint16 code, const NkString &phrase, const NkString &reason) {
			if (link.state == NkLinkState::NK_LinkState_Opening || link.state == NkLinkState::NK_LinkState_Dead ||
				link.closeSent) {
				return;
			}
			link.closeSent = true;
			Announce(link, code, reason, NkString());
			NkVector<uint8> charge;
			NkWebSocketClosePayload(code, phrase, charge);
			NkWebSocketAppendFrame(link.output, NkWebSocketOpcode::NK_WebSocketOpcode_Close, charge.Data(),
								   charge.Size(), nullptr);
			Drain(link);
		}

		void NkWebSocketHost::Cut(NkLink &link, const char *reason) {
			if (link.state == NkLinkState::NK_LinkState_Dead) {
				return;
			}
			if (link.state == NkLinkState::NK_LinkState_Opening) {
				--mOpenings;
			}
			Announce(link, static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), reason, NkString());
			if (link.slot) {
				--mSlots;
				link.slot = false;
			}
			link.socket.Close();
			link.output = NkVector<uint8>();
			link.sent = 0u;
			link.state = NkLinkState::NK_LinkState_Dead;
		}

		void NkWebSocketHost::Sweep() {
			usize kept = 0u;
			for (usize i = 0u; i < mLinks.Size(); ++i) {
				if (mLinks[i]->state == NkLinkState::NK_LinkState_Dead) {
					memory::NkGetDefaultAllocator().Delete(mLinks[i]);
				} else {
					mLinks[kept++] = mLinks[i];
				}
			}
			mLinks.Resize(kept);
		}

		// ── Retrouver, regarder ──

		NkWebSocketHost::NkLink *NkWebSocketHost::Find(uint32 client) const noexcept {
			usize low = 0u;
			usize high = mLinks.Size();
			while (low < high) {
				const usize middle = low + (high - low) / 2u;
				if (mLinks[middle]->number < client) {
					low = middle + 1u;
				} else {
					high = middle;
				}
			}
			return low < mLinks.Size() && mLinks[low]->number == client ? mLinks[low] : nullptr;
		}

		NkWebSocketHost::NkLink *NkWebSocketHost::FindOpen(uint32 client) const noexcept {
			NkLink *link = Find(client);
			return link != nullptr && link->state == NkLinkState::NK_LinkState_Open ? link : nullptr;
		}

		bool NkWebSocketHost::IsConnected(uint32 client) const noexcept {
			return FindOpen(client) != nullptr;
		}

		NkAddress NkWebSocketHost::ClientAddress(uint32 client) const noexcept {
			const NkLink *link = Find(client);
			return link != nullptr ? link->address : NkAddress();
		}

		usize NkWebSocketHost::SendQueueBytes(uint32 client) const noexcept {
			const NkLink *link = Find(client);
			return link != nullptr ? link->output.Size() - link->sent : 0u;
		}

		uint64 NkWebSocketHost::Refusals(NkWebSocketRefusal reason) const noexcept {
			return reason < Refusal::NK_WebSocketRefusal_Count ? mRefusal[static_cast<usize>(reason)] : 0u;
		}

		uint64 NkWebSocketHost::RefusalCount() const noexcept {
			uint64 total = 0u;
			for (const uint64 refusal : mRefusal) {
				total += refusal;
			}
			return total;
		}

		void NkWebSocketHost::Push(NkWebSocketEvent &&event) {
			mPendingBytes += event.data.Length();
			mEvents.PushBack(traits::NkMove(event));
		}

		bool NkWebSocketHost::NextEvent(NkWebSocketEvent &event) {
			if (mFirst >= mEvents.Size()) {
				return false;
			}
			event = traits::NkMove(mEvents[mFirst++]);
			mPendingBytes -= event.data.Length();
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
