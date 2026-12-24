// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// NkWebSocketHost.cpp
// =============================================================================
// Description :
//   Le serveur WebSocket à plusieurs clients (voir l'en-tête).
//
// Caractéristiques :
//   - Chaque borne tient en UN endroit, nommé par un commentaire « BORNE ». Les
//     contre-épreuves (tests/outils/contre_epreuves_websocket.py) les retirent
//     une par une dans une COPIE de ce fichier : chaque témoin du banc doit
//     rougir. Aucun interrupteur de banc ne vit donc dans le produit.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "pch.h"
#include "NKNetwork/Transport/NkWebSocketHost.h"

#include "NKContainers/String/Encoding/NkBase64.h"
#include "NKMemory/NKMemory.h"
#include "NKMemory/NkFunction.h"
#include "NKNetwork/Core/NkNetDefines.h"

namespace nkentseu {
	namespace net {

		namespace {
			using Lu = NkWebSocketReadResult;
			using Refus = NkWebSocketRefusal;
			using Code = NkWebSocketCloseCode;
			using Genre = NkWebSocketEventKind;

			constexpr uint32 kBuffer = 16384u;
			/// Ce qu'un tour de boucle lit d'UN client, au plus : un client bavard ne retarde pas les autres.
			constexpr uint32 kReadsPerTurn = 65536u;
			/// La requête d'ouverture la plus longue. Celle d'un navigateur fait moins de 1 Ko.
			constexpr usize kOpeningMax = 8192u;
			/// Les événements que le programme n'a pas encore pris : au-delà, le serveur ne lit plus.
			constexpr usize kEvenementsMax = 8192u;
			constexpr usize kOctetsEnAttenteMax = 16u * 1024u * 1024u;
			/// Les refus écrits au journal par seconde : un client malveillant ne remplit pas le disque de l'hôte.
			constexpr uint32 kLinesPerSecond = 10u;
			/// Un tampon d'envoi vidé rend sa mémoire au-delà de cette taille.
			constexpr usize kKeptOutput = 65536u;

			constexpr const char *kBadOpening = "HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			constexpr const char *kMauvaiseVersion =
				"HTTP/1.1 426 Upgrade Required\r\nSec-WebSocket-Version: 13\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			constexpr const char *kNoToken = "HTTP/1.1 401 Unauthorized\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			constexpr const char *kOriginRefused = "HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			constexpr const char *kTooSlow = "HTTP/1.1 408 Request Timeout\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			constexpr const char *kTooLong = "HTTP/1.1 431 Request Header Fields Too Large\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			constexpr const char *kFull = "HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";

			enum class State : uint8 { NK_State_Opening, NK_State_Open, NK_State_Closing, NK_State_Dead };

			/// Compare sans s'arrêter à la première différence : le temps de réponse n'apprend rien sur le jeton.
			bool MemeSecret(const NkString &a, const NkString &b) {
				uint32 ecart = a.Length() == b.Length() ? 0u : 1u;
				for (usize i = 0u; i < a.Length(); ++i) {
					const char other = i < b.Length() ? b[i] : '\0';
					ecart |= static_cast<uint32>(static_cast<uint8>(a[i]) ^ static_cast<uint8>(other));
				}
				return ecart == 0u;
			}

			/// Une seule clé, et elle porte 16 octets : RFC 6455 § 4.1.
			bool IsKeyValid(const NkString &requete, NkString &key) {
				uint32 combien = 0u;
				key = NkHttpHeaderValue(requete, "Sec-WebSocket-Key", &combien);
				if (combien != 1u || key.Length() != 24u) {
					return false;
				}
				uint8 octets[32] = {};
				usize size = sizeof(octets);
				return encoding::base64::NkDecode(NkStringView(key.CStr(), key.Length()), octets, &size) && size == 16u;
			}

			/// « GET /chemin HTTP/1.1 », les en-têtes obligatoires, et rien d'ambigu.
			bool IsOpeningRequest(const NkString &requete) {
				usize end = 0u;
				while (end < requete.Length() && requete[end] != '\r' && requete[end] != '\n') {
					++end;
				}
				const NkStringView line(requete.CStr(), end);
				uint32 hotes = 0u;
				(void)NkHttpHeaderValue(requete, "Host", &hotes);
				return line.StartsWith("GET /") && line.EndsWith(" HTTP/1.1") && hotes == 1u &&
					   NkHttpListContains(NkHttpHeaderValue(requete, "Upgrade"), "websocket") &&
					   NkHttpListContains(NkHttpHeaderValue(requete, "Connection"), "upgrade");
			}

			const char *BorneVide(const NkWebSocketLimits &b) {
				const struct {
						uint32 value;
						const char *name;
				} bornes[] = {{b.maxClients, "maxClients"},
							  {b.maxOpening, "maxOpening"},
							  {b.openingMs, "openingMs"},
							  {b.maxMessageBytes, "maxMessageBytes"},
							  {b.messagesPerSecond, "messagesPerSecond"},
							  {b.bytesPerSecond, "bytesPerSecond"},
							  {b.maxSendQueueBytes, "maxSendQueueBytes"},
							  {b.pingAfterMs, "pingAfterMs"},
							  {b.pongWaitMs, "pongWaitMs"},
							  {b.closingMs, "closingMs"}};
				for (const auto &borne : bornes) {
					if (borne.value == 0u) {
						return borne.name;
					}
				}
				return nullptr;
			}

			/// Pourquoi une écoute a échoué, en clair.
			NkString EchecEcoute(const NkAddress &adresse, int32 code) {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				const bool pris = code == WSAEADDRINUSE || code == WSAEACCES;
				const bool absente = code == WSAEADDRNOTAVAIL;
#elif defined(NKENTSEU_PLATFORM_POSIX)
				const bool pris = code == EADDRINUSE;
				const bool absente = code == EADDRNOTAVAIL;
#else
				const bool pris = false;
				const bool absente = false;
#endif
				if (pris) {
					return NkString::Format("le port %u est déjà pris par un autre programme", static_cast<unsigned>(adresse.Port()));
				}
				if (absente) {
					return NkString("l'adresse ") + adresse.HostString() + " n'est pas une adresse de cette machine";
				}
				return NkString("l'écoute de ") + adresse.ToString() + NkString::Format(" est refusée par le système (code %d)", static_cast<int>(code));
			}
		} // namespace

		/// Une connexion : son état, ses tampons, ses débits. Rien n'est partagé entre deux clients.
		struct NkWebSocketHost::NkLien {
				uint32 numero = 0u;
				State state = State::NK_State_Opening;
				NkSocket socket;
				NkAddress adresse;

				uint64 since = 0u;
				uint64 lastReceived = 0u;
				uint64 pingA = 0u;
				uint64 closeEnd = 0u;
				bool pingEnvoye = false;
				bool closeReceived = false;
				bool closeSent = false;
				bool sourd = false; ///< on lit encore, pour que l'autre bout reçoive notre adieu, mais on jette
				bool place = false; ///< il occupe une des places (maxClients)

				NkString requete;
				NkWebSocketReader lecteur;
				NkVector<uint8> output;
				usize envoyes = 0u;

				uint64 rechargeA = 0u;
				float64 jetonsMessages = 0.0;
				float64 jetonsOctets = 0.0;
				float64 patience = 0.0;
				uint64 lastExcess = 0u;
				bool excess = false;

				bool SendFinished() const {
					return envoyes == output.Size();
				}
		};

		NkWebSocketHost::~NkWebSocketHost() noexcept {
			Stop(0u);
		}

		void NkWebSocketHost::AcceptProtocol(const char *name) {
			mProtocole = NkString(name != nullptr ? name : "");
		}

		void NkWebSocketHost::RequireHeader(const char *name, const NkString &value) {
			mEnTete = NkString(name != nullptr ? name : "");
			mHeaderValue = value;
		}

		void NkWebSocketHost::AllowOrigin(const char *origin) {
			if (origin != nullptr && *origin != '\0') {
				mOrigines.PushBack(NkString(origin));
			}
		}

		// ── Écouter ──

		bool NkWebSocketHost::Start(uint16 port, const NkWebSocketLimits &bornes) {
			return Start(NkAddress::Loopback(port), bornes);
		}

		bool NkWebSocketHost::Start(const NkAddress &adresse, const NkWebSocketLimits &bornes) {
			Stop(0u);
			mError.Clear();
			const char *vide = BorneVide(bornes);
			if (vide != nullptr) {
				mError = NkString("la borne ") + vide + " ne peut pas être nulle";
				return false;
			}
			if (!adresse.HasHost()) {
				mError = "adresse d'écoute mal écrite";
				return false;
			}
			if (NkSocket::PlatformInit() != NkNetResult::NK_NET_OK) {
				mError = "le réseau du système ne démarre pas";
				return false;
			}
			if (mEcoute.OpenListener(adresse, 128u) != NkNetResult::NK_NET_OK) {
				mError = EchecEcoute(adresse, mEcoute.GetLastError());
				return false;
			}
			mAdresse = mEcoute.GetLocalAddr();
			mBornes = bornes;
			mEvenements.Clear();
			mPremier = 0u;
			mOctetsEnAttente = 0u;
			for (uint64 &refus : mRefus) {
				refus = 0u;
			}
			mLogWindow = 0u;
			mLogLines = 0u;
			mSuppressedLines = 0u;
			mMaintenant = 0u;
			(void)mHorloge.Reset();
			mBuffer.Resize(kBuffer);
			mEnMarche = true;
			NK_NET_LOG_INFO("serveur WebSocket : écoute {0}, {1} clients au plus", mAdresse.ToString(), mBornes.maxClients);
			if (!mAdresse.IsLoopback()) {
				NK_NET_LOG_WARN("serveur WebSocket OUVERT AU RÉSEAU et SANS CHIFFREMENT : ce que les clients envoient se lit en chemin");
			}
			return true;
		}

		void NkWebSocketHost::Stop(uint32 attenteMs) {
			if (!mEnMarche) {
				return;
			}
			mArret = true;
			mEcoute.Close();
			for (usize i = 0u; i < mLiens.Size(); ++i) {
				NkLien &lien = *mLiens[i];
				if (lien.state == State::NK_State_Opening) {
					Couper(lien, "arrêt du serveur");
				}
				Fermer(lien, static_cast<uint16>(Code::NK_WebSocketCloseCode_Going_Away), "serveur arrêté", "arrêt du serveur");
			}
			Balayer();
			const uint64 depart = mMaintenant;
			const NkChrono attente;
			uint64 ecoule = 0u;
			while (!mLiens.Empty() && ecoule < attenteMs) {
				PollAt(depart + ecoule);
				NkChrono::SleepMilliseconds(1);
				ecoule = static_cast<uint64>(attente.Elapsed().ToMilliseconds());
			}
			for (usize i = 0u; i < mLiens.Size(); ++i) {
				Couper(*mLiens[i], "arrêt du serveur");
			}
			Balayer();
			if (mSuppressedLines > 0u) {
				NK_NET_LOG_WARN("{0} autre(s) refus, non détaillés", mSuppressedLines);
				mSuppressedLines = 0u;
			}
			mArret = false;
			mEnMarche = false;
			NK_NET_LOG_INFO("serveur WebSocket arrêté, {0} refus en tout", RefusalCount());
		}

		// ── À chaque tour de boucle ──

		void NkWebSocketHost::Poll() {
			PollAt(static_cast<uint64>(mHorloge.Elapsed().ToMilliseconds()));
		}

		void NkWebSocketHost::PollAt(uint64 maintenantMs) {
			if (!mEnMarche) {
				return;
			}
			mMaintenant = maintenantMs > mMaintenant ? maintenantMs : mMaintenant;
			if (mSuppressedLines > 0u && mMaintenant - mLogWindow >= 1000u) {
				NK_NET_LOG_WARN("{0} autre(s) refus, non détaillés", mSuppressedLines);
				mSuppressedLines = 0u;
			}
			Accepter();
			for (usize i = 0u; i < mLiens.Size(); ++i) {
				Servir(*mLiens[i]);
			}
			Balayer();
		}

		void NkWebSocketHost::Accepter() {
			// BORNE maxOpening : au-delà, les connexions attendent dans la file du système, aucune n'est refusée.
			while (!mArret && mOuvertures < mBornes.maxOpening && EnAttente() < kEvenementsMax) {
				NkSocket socket;
				NkAddress adresse;
				const NkNetResult r = mEcoute.Accept(socket, adresse);
				if (r != NkNetResult::NK_NET_OK || !socket.IsValid()) {
					return;
				}
				// Linux ne fait pas hériter ce mode de la prise d'écoute.
				if (socket.SetNonBlocking(true) != NkNetResult::NK_NET_OK) {
					continue;
				}
				(void)socket.SetNoDelay(true);
				NkLien *lien = memory::NkGetDefaultAllocator().New<NkLien>();
				if (lien == nullptr) {
					return;
				}
				lien->numero = ++mLastNumber;
				lien->socket = traits::NkMove(socket);
				lien->adresse = adresse;
				lien->since = mMaintenant;
				lien->lastReceived = mMaintenant;
				lien->rechargeA = mMaintenant;
				lien->jetonsMessages = static_cast<float64>(mBornes.messagesPerSecond);
				lien->jetonsOctets = static_cast<float64>(mBornes.bytesPerSecond);
				lien->patience = 4.0 * static_cast<float64>(mBornes.messagesPerSecond);
				mLiens.PushBack(lien);
				++mOuvertures;
			}
		}

		void NkWebSocketHost::Servir(NkLien &lien) {
			Recharger(lien);
			// Lire AVANT de juger les délais : après un long arrêt du programme, la réponse d'un client est déjà là.
			Read(lien);
			Drain(lien);
			Delais(lien);
		}

		void NkWebSocketHost::Recharger(NkLien &lien) {
			const float64 secondes = static_cast<float64>(mMaintenant - lien.rechargeA) * 0.001;
			lien.rechargeA = mMaintenant;
			const float64 messages = static_cast<float64>(mBornes.messagesPerSecond);
			const float64 octets = static_cast<float64>(mBornes.bytesPerSecond);
			const auto fill = [](float64 &seau, float64 ajout, float64 plein) { seau = seau + ajout < plein ? seau + ajout : plein; };
			fill(lien.jetonsMessages, secondes * messages, messages);
			fill(lien.jetonsOctets, secondes * octets, octets);
			// Un client qui dépasse d'un peu garde sa place ; celui qui envoie plus d'une fois et demie son débit, sans
			// s'arrêter, épuise cette réserve.
			fill(lien.patience, secondes * messages * 0.5, 4.0 * messages);
		}

		void NkWebSocketHost::Read(NkLien &lien) {
			uint32 rest = kReadsPerTurn;
			while (rest > 0u && lien.state != State::NK_State_Dead) {
				uint32 voulu = rest < kBuffer ? rest : kBuffer;
				if (lien.state == State::NK_State_Open) {
					// BORNE bytesPerSecond : ce qui dépasse n'est pas LU ; TCP fait ralentir le client.
					voulu = lien.jetonsOctets < static_cast<float64>(voulu) ? static_cast<uint32>(lien.jetonsOctets) : voulu;
					if (voulu == 0u || EnAttente() >= kEvenementsMax || mOctetsEnAttente >= kOctetsEnAttenteMax) {
						return;
					}
				}
				uint32 lus = 0u;
				const NkNetResult r = lien.socket.Recv(mBuffer.Data(), voulu, lus);
				if (r != NkNetResult::NK_NET_OK) {
					Couper(lien, r == NkNetResult::NK_NET_NOT_CONNECTED ? "parti sans adieu" : "connexion perdue");
					return;
				}
				if (lus == 0u) {
					return;
				}
				rest -= lus;
				lien.lastReceived = mMaintenant;
				lien.pingEnvoye = false;
				if (lien.state == State::NK_State_Opening) {
					ReadOpening(lien, mBuffer.Data(), lus);
				} else {
					lien.jetonsOctets -= static_cast<float64>(lus);
					ReadFrames(lien, mBuffer.Data(), lus);
				}
			}
		}

		void NkWebSocketHost::ReadOpening(NkLien &lien, const uint8 *octets, usize size) {
			// La fin des en-têtes peut tomber entre deux morceaux : on reprend trois octets plus tôt.
			const usize before = lien.requete.Length();
			lien.requete.Append(reinterpret_cast<const char *>(octets), size);
			usize end = 0u;
			for (usize i = before > 3u ? before : 3u; i < lien.requete.Length() && end == 0u; ++i) {
				const char *p = lien.requete.CStr() + i - 3u;
				end = p[0] == '\r' && p[1] == '\n' && p[2] == '\r' && p[3] == '\n' ? i + 1u : 0u;
			}
			// BORNE de la requête d'ouverture.
			if ((end == 0u ? lien.requete.Length() : end) > kOpeningMax) {
				RefuseOpening(lien, Refus::NK_WebSocketRefusal_Bad_Opening, kTooLong);
				return;
			}
			if (end == 0u) {
				return;
			}
			const NkString requete(lien.requete.CStr(), end);
			lien.requete = NkString();
			Ouvrir(lien, requete);
			if (lien.state == State::NK_State_Open && end - before < size) {
				ReadFrames(lien, octets + (end - before), size - (end - before));
			}
		}

		void NkWebSocketHost::Ouvrir(NkLien &lien, const NkString &requete) {
			NkString key;
			if (!IsOpeningRequest(requete) || !IsKeyValid(requete, key)) {
				RefuseOpening(lien, Refus::NK_WebSocketRefusal_Bad_Opening, kBadOpening);
				return;
			}
			if (!(NkHttpHeaderValue(requete, "Sec-WebSocket-Version") == "13")) {
				RefuseOpening(lien, Refus::NK_WebSocketRefusal_Bad_Opening, kMauvaiseVersion);
				return;
			}
			uint32 origines = 0u;
			const NkString origin = NkHttpHeaderValue(requete, "Origin", &origines);
			bool admise = origines == 0u;
			for (usize i = 0u; i < mOrigines.Size() && !admise; ++i) {
				const NkString &permise = mOrigines[i];
				admise = permise == "*" || NkStringView(origin.CStr(), origin.Length()).EqualsIgnoreCase(NkStringView(permise.CStr(), permise.Length()));
			}
			// BORNE de l'origine : une page web que personne n'a admise.
			if (!admise) {
				RefuseOpening(lien, Refus::NK_WebSocketRefusal_Origin, kOriginRefused);
				return;
			}
			if (!mEnTete.Empty() && !MemeSecret(NkHttpHeaderValue(requete, mEnTete.CStr()), mHeaderValue)) {
				RefuseOpening(lien, Refus::NK_WebSocketRefusal_Header, kNoToken);
				return;
			}
			// BORNE maxClients. Un client dont la fermeture n'est pas finie tient encore sa place.
			if (mPlaces >= mBornes.maxClients) {
				RefuseOpening(lien, Refus::NK_WebSocketRefusal_Full, kFull);
				return;
			}
			NkString response("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ");
			response += NkWebSocketAcceptKey(key);
			response += "\r\n";
			if (!mProtocole.Empty() && NkHttpListContains(NkHttpHeaderValue(requete, "Sec-WebSocket-Protocol"), mProtocole.CStr())) {
				response += NkString("Sec-WebSocket-Protocol: ") + mProtocole + "\r\n";
			}
			response += "\r\n";
			for (usize i = 0u; i < response.Length(); ++i) {
				lien.output.PushBack(static_cast<uint8>(response[i]));
			}
			--mOuvertures;
			++mPlaces;
			++mOuverts;
			lien.place = true;
			lien.state = State::NK_State_Open;
			lien.lecteur.Reset(true, mBornes.maxMessageBytes);
			NkWebSocketEvent e;
			e.kind = Genre::NK_WebSocketEventKind_Opened;
			e.client = lien.numero;
			Pousser(traits::NkMove(e));
			Drain(lien);
		}

		void NkWebSocketHost::ReadFrames(NkLien &lien, const uint8 *octets, usize size) {
			usize i = 0u;
			while (i < size && !lien.sourd && lien.state != State::NK_State_Dead) {
				Lu lu = Lu::NK_WebSocketReadResult_Need_More;
				i += lien.lecteur.Read(octets + i, size - i, lu);
				const bool opened = lien.state == State::NK_State_Open;
				switch (lu) {
					case Lu::NK_WebSocketReadResult_Message:
						if (opened) {
							ReceiveMessage(lien);
						}
						break;
					case Lu::NK_WebSocketReadResult_Ping:
						if (opened && MessageToken(lien)) {
							(void)Send(lien, NkWebSocketOpcode::NK_WebSocketOpcode_Pong, lien.lecteur.Control(), lien.lecteur.ControlSize());
						}
						break;
					case Lu::NK_WebSocketReadResult_Close: {
						lien.closeReceived = true;
						const uint16 code = lien.lecteur.CloseCode();
						const NkString received = lien.lecteur.CloseText();
						if (opened) {
							// On répond par le même code (1000 si le client n'en a pas donné), puis on ferme.
							Annoncer(lien, code, "parti", received);
							Fermer(lien, code == 1005u ? static_cast<uint16>(1000u) : code, NkString(), NkString());
						}
						lien.sourd = true;
						break;
					}
					case Lu::NK_WebSocketReadResult_Refused: {
						const uint16 code = lien.lecteur.RefusalCode();
						Refus raison = Refus::NK_WebSocketRefusal_Bad_Frame;
						const char *detail = "";
						if (code == static_cast<uint16>(Code::NK_WebSocketCloseCode_Too_Big)) {
							raison = Refus::NK_WebSocketRefusal_Message_Too_Long;
						} else if (code == static_cast<uint16>(Code::NK_WebSocketCloseCode_Invalid_Text)) {
							raison = Refus::NK_WebSocketRefusal_Invalid_Text;
						} else {
							detail = lien.lecteur.RefusalText();
						}
						if (opened) {
							RefuserClient(lien, raison, code, detail);
						}
						lien.sourd = true;
						break;
					}
					default:
						break;
				}
			}
		}

		bool NkWebSocketHost::MessageToken(NkLien &lien) {
			// BORNE messagesPerSecond.
			if (lien.jetonsMessages >= 1.0) {
				lien.jetonsMessages -= 1.0;
				return true;
			}
			// BORNE de l'inondation : la réserve de patience est vide.
			if (lien.patience < 1.0) {
				RefuserClient(lien, Refus::NK_WebSocketRefusal_Flood, static_cast<uint16>(Code::NK_WebSocketCloseCode_Policy), "");
				return false;
			}
			lien.patience -= 1.0;
			// Compté à chaque fois, mais écrit une fois par seconde et par client.
			if (!lien.excess || mMaintenant - lien.lastExcess >= 1000u) {
				Compter(lien, Refus::NK_WebSocketRefusal_Too_Many_Messages, "");
				lien.lastExcess = mMaintenant;
				lien.excess = true;
			} else {
				++mRefus[static_cast<usize>(Refus::NK_WebSocketRefusal_Too_Many_Messages)];
			}
			return false;
		}

		void NkWebSocketHost::ReceiveMessage(NkLien &lien) {
			if (!MessageToken(lien)) {
				return;
			}
			NkWebSocketEvent e;
			e.kind = Genre::NK_WebSocketEventKind_Message;
			e.client = lien.numero;
			e.binary = lien.lecteur.Binary();
			e.data = traits::NkMove(lien.lecteur.Message());
			Pousser(traits::NkMove(e));
		}

		void NkWebSocketHost::Delais(NkLien &lien) {
			switch (lien.state) {
				case State::NK_State_Opening:
					// BORNE openingMs : le temps compte depuis l'ARRIVÉE, pas depuis le dernier octet.
					if (mMaintenant - lien.since >= mBornes.openingMs) {
						RefuseOpening(lien, Refus::NK_WebSocketRefusal_Slow_Opening, kTooSlow);
					}
					break;
				case State::NK_State_Open:
					if (!lien.pingEnvoye) {
						if (mMaintenant - lien.lastReceived >= mBornes.pingAfterMs) {
							lien.pingEnvoye = Send(lien, NkWebSocketOpcode::NK_WebSocketOpcode_Ping, nullptr, 0u);
							lien.pingA = mMaintenant;
						}
					} else if (mMaintenant - lien.pingA >= mBornes.pongWaitMs) {
						// BORNE pongWaitMs.
						RefuserClient(lien, Refus::NK_WebSocketRefusal_Silent_Client, static_cast<uint16>(Code::NK_WebSocketCloseCode_Policy), "");
						Couper(lien, "muet");
					}
					break;
				case State::NK_State_Closing:
					// BORNE closingMs.
					if ((lien.closeReceived && lien.SendFinished()) || mMaintenant >= lien.closeEnd) {
						Couper(lien, "fermé");
					}
					break;
				default:
					break;
			}
		}

		// ── Écrire ──

		bool NkWebSocketHost::Send(NkLien &lien, NkWebSocketOpcode code, const void *octets, usize size) {
			constexpr usize kHeader = 10u;
			if (lien.state != State::NK_State_Open) {
				return false;
			}
			if (size + kHeader > mBornes.maxSendQueueBytes) {
				mError = "message plus long que maxSendQueueBytes : il n'est pas envoyé";
				return false;
			}
			// BORNE maxSendQueueBytes.
			if (lien.output.Size() - lien.envoyes + size + kHeader > mBornes.maxSendQueueBytes) {
				RefuserClient(lien, Refus::NK_WebSocketRefusal_Slow_Client, static_cast<uint16>(Code::NK_WebSocketCloseCode_Policy), "");
				Couper(lien, "trop lent");
				return false;
			}
			NkWebSocketAppendFrame(lien.output, code, octets, size, nullptr);
			Drain(lien);
			return lien.state == State::NK_State_Open;
		}

		void NkWebSocketHost::Drain(NkLien &lien) {
			while (lien.state != State::NK_State_Dead && !lien.SendFinished()) {
				const usize rest = lien.output.Size() - lien.envoyes;
				uint32 partis = 0u;
				const NkNetResult r = lien.socket.SendSome(lien.output.Data() + lien.envoyes, static_cast<uint32>(rest < kReadsPerTurn ? rest : kReadsPerTurn), partis);
				if (r == NkNetResult::NK_NET_BUFFER_FULL || (r == NkNetResult::NK_NET_OK && partis == 0u)) {
					break;
				}
				if (r != NkNetResult::NK_NET_OK) {
					Couper(lien, "connexion perdue");
					return;
				}
				lien.envoyes += partis;
			}
			if (lien.SendFinished()) {
				if (lien.output.Capacity() > kKeptOutput) {
					lien.output = NkVector<uint8>();
				} else {
					lien.output.Clear();
				}
				lien.envoyes = 0u;
			} else if (lien.envoyes > kKeptOutput) {
				const usize rest = lien.output.Size() - lien.envoyes;
				memory::NkMove(lien.output.Data(), lien.output.Data() + lien.envoyes, rest);
				lien.output.Resize(rest);
				lien.envoyes = 0u;
			}
		}

		bool NkWebSocketHost::SendText(uint32 client, const NkString &text) {
			NkLien *lien = FindOpen(client);
			return lien != nullptr && NkWebSocketTextIsValid(text) &&
				   Send(*lien, NkWebSocketOpcode::NK_WebSocketOpcode_Text, text.CStr(), text.Length());
		}

		bool NkWebSocketHost::SendBinary(uint32 client, const void *octets, usize size) {
			NkLien *lien = FindOpen(client);
			return lien != nullptr && (octets != nullptr || size == 0u) &&
				   Send(*lien, NkWebSocketOpcode::NK_WebSocketOpcode_Binary, octets, size);
		}

		uint32 NkWebSocketHost::BroadcastText(const NkString &text, uint32 sauf) {
			if (!NkWebSocketTextIsValid(text)) {
				return 0u;
			}
			uint32 servis = 0u;
			for (usize i = 0u; i < mLiens.Size(); ++i) {
				if (mLiens[i]->numero != sauf && Send(*mLiens[i], NkWebSocketOpcode::NK_WebSocketOpcode_Text, text.CStr(), text.Length())) {
					++servis;
				}
			}
			return servis;
		}

		void NkWebSocketHost::Disconnect(uint32 client, uint16 code, const NkString &phrase) {
			NkLien *lien = FindOpen(client);
			if (lien != nullptr) {
				// 1005 et 1006 ne s'écrivent jamais dans une trame.
				const bool written = code >= 1000u && code <= 4999u && code != 1004u && code != 1005u && code != 1006u;
				Fermer(*lien, written ? code : static_cast<uint16>(1000u), NkWebSocketTextIsValid(phrase) ? phrase : NkString(), "fermé par ce serveur");
			}
		}

		// ── Refuser et fermer ──

		const char *NkWebSocketHost::RefusalText(NkWebSocketRefusal raison) noexcept {
			switch (raison) {
				case Refus::NK_WebSocketRefusal_Bad_Opening: return "ce n'est pas une ouverture WebSocket";
				case Refus::NK_WebSocketRefusal_Slow_Opening: return "ouverture trop lente";
				case Refus::NK_WebSocketRefusal_Header: return "jeton absent ou faux";
				case Refus::NK_WebSocketRefusal_Origin: return "page web non admise";
				case Refus::NK_WebSocketRefusal_Full: return "trop de clients";
				case Refus::NK_WebSocketRefusal_Bad_Frame: return "trame mal formée";
				case Refus::NK_WebSocketRefusal_Message_Too_Long: return "message trop long";
				case Refus::NK_WebSocketRefusal_Invalid_Text: return "texte invalide";
				case Refus::NK_WebSocketRefusal_Too_Many_Messages: return "messages au-delà du débit, refusés";
				case Refus::NK_WebSocketRefusal_Flood: return "inondation, client coupé";
				case Refus::NK_WebSocketRefusal_Slow_Client: return "client trop lent, coupé";
				case Refus::NK_WebSocketRefusal_Silent_Client: return "client muet, coupé";
				default: return "";
			}
		}

		void NkWebSocketHost::Compter(const NkLien &lien, NkWebSocketRefusal raison, const char *detail) {
			++mRefus[static_cast<usize>(raison)];
			if (mMaintenant - mLogWindow >= 1000u) {
				mLogWindow = mMaintenant;
				mLogLines = 0u;
			}
			if (mLogLines >= kLinesPerSecond) {
				++mSuppressedLines;
				return;
			}
			++mLogLines;
			// Le détail est une phrase à NOUS : rien de ce que le client envoie n'entre dans cette ligne.
			const bool precise = detail[0] != '\0';
			NK_NET_LOG_WARN("client {0} ({1}) : {2}{3}{4}", lien.numero, lien.adresse.ToString(), RefusalText(raison), precise ? " : " : "", detail);
		}

		void NkWebSocketHost::RefuseOpening(NkLien &lien, NkWebSocketRefusal raison, const char *response) {
			Compter(lien, raison, "");
			uint32 partis = 0u;
			// Une réponse tient toujours dans le tampon d'une connexion neuve ; si elle ne part pas, tant pis pour elle.
			(void)lien.socket.SendSome(response, static_cast<uint32>(NkStringView(response).Length()), partis);
			Couper(lien, RefusalText(raison));
		}

		void NkWebSocketHost::RefuserClient(NkLien &lien, NkWebSocketRefusal raison, uint16 code, const char *detail) {
			Compter(lien, raison, detail);
			Fermer(lien, code, RefusalText(raison), RefusalText(raison));
		}

		void NkWebSocketHost::Annoncer(NkLien &lien, uint16 code, const NkString &raison, const NkString &received) {
			if (lien.state != State::NK_State_Open) {
				return;
			}
			--mOuverts;
			lien.state = State::NK_State_Closing;
			lien.closeEnd = mMaintenant + mBornes.closingMs;
			NkWebSocketEvent e;
			e.kind = Genre::NK_WebSocketEventKind_Closed;
			e.client = lien.numero;
			e.code = code;
			e.reason = raison;
			e.data = received;
			Pousser(traits::NkMove(e));
		}

		void NkWebSocketHost::Fermer(NkLien &lien, uint16 code, const NkString &phrase, const NkString &raison) {
			if (lien.state == State::NK_State_Opening || lien.state == State::NK_State_Dead || lien.closeSent) {
				return;
			}
			lien.closeSent = true;
			Annoncer(lien, code, raison, NkString());
			NkVector<uint8> charge;
			NkWebSocketClosePayload(code, phrase, charge);
			NkWebSocketAppendFrame(lien.output, NkWebSocketOpcode::NK_WebSocketOpcode_Close, charge.Data(), charge.Size(), nullptr);
			Drain(lien);
		}

		void NkWebSocketHost::Couper(NkLien &lien, const char *raison) {
			if (lien.state == State::NK_State_Dead) {
				return;
			}
			if (lien.state == State::NK_State_Opening) {
				--mOuvertures;
			}
			Annoncer(lien, static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), raison, NkString());
			if (lien.place) {
				--mPlaces;
				lien.place = false;
			}
			lien.socket.Close();
			lien.output = NkVector<uint8>();
			lien.envoyes = 0u;
			lien.state = State::NK_State_Dead;
		}

		void NkWebSocketHost::Balayer() {
			usize kept = 0u;
			for (usize i = 0u; i < mLiens.Size(); ++i) {
				if (mLiens[i]->state == State::NK_State_Dead) {
					memory::NkGetDefaultAllocator().Delete(mLiens[i]);
				} else {
					mLiens[kept++] = mLiens[i];
				}
			}
			mLiens.Resize(kept);
		}

		// ── Retrouver, regarder ──

		NkWebSocketHost::NkLien *NkWebSocketHost::Trouver(uint32 client) const noexcept {
			usize bas = 0u;
			usize haut = mLiens.Size();
			while (bas < haut) {
				const usize milieu = bas + (haut - bas) / 2u;
				if (mLiens[milieu]->numero < client) {
					bas = milieu + 1u;
				} else {
					haut = milieu;
				}
			}
			return bas < mLiens.Size() && mLiens[bas]->numero == client ? mLiens[bas] : nullptr;
		}

		NkWebSocketHost::NkLien *NkWebSocketHost::FindOpen(uint32 client) const noexcept {
			NkLien *lien = Trouver(client);
			return lien != nullptr && lien->state == State::NK_State_Open ? lien : nullptr;
		}

		bool NkWebSocketHost::IsConnected(uint32 client) const noexcept {
			return FindOpen(client) != nullptr;
		}

		NkAddress NkWebSocketHost::ClientAddress(uint32 client) const noexcept {
			const NkLien *lien = Trouver(client);
			return lien != nullptr ? lien->adresse : NkAddress();
		}

		usize NkWebSocketHost::SendQueueBytes(uint32 client) const noexcept {
			const NkLien *lien = Trouver(client);
			return lien != nullptr ? lien->output.Size() - lien->envoyes : 0u;
		}

		uint64 NkWebSocketHost::Refusals(NkWebSocketRefusal raison) const noexcept {
			return raison < Refus::NK_WebSocketRefusal_Count ? mRefus[static_cast<usize>(raison)] : 0u;
		}

		uint64 NkWebSocketHost::RefusalCount() const noexcept {
			uint64 total = 0u;
			for (const uint64 refus : mRefus) {
				total += refus;
			}
			return total;
		}

		void NkWebSocketHost::Pousser(NkWebSocketEvent &&evenement) {
			mOctetsEnAttente += evenement.data.Length();
			mEvenements.PushBack(traits::NkMove(evenement));
		}

		bool NkWebSocketHost::NextEvent(NkWebSocketEvent &evenement) {
			if (mPremier >= mEvenements.Size()) {
				return false;
			}
			evenement = traits::NkMove(mEvenements[mPremier++]);
			mOctetsEnAttente -= evenement.data.Length();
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
