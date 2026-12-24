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
			using Etat = NkWebSocketClientState;
			using Lu = NkWebSocketReadResult;
			using Code = NkWebSocketCloseCode;
			using Genre = NkWebSocketEventKind;

			constexpr uint32 kTampon = 16384u;
			constexpr uint32 kLectureParTour = 262144u;
			constexpr usize kReponseMax = 8192u;
			constexpr usize kEvenementsMax = 8192u;

			/// Un retour à la ligne glissé dans une valeur ajouterait des en-têtes à la demande.
			bool TientSurUneLigne(const NkString &texte) {
				for (usize i = 0u; i < texte.Length(); ++i) {
					const uint8 c = static_cast<uint8>(texte[i]);
					if (c < 0x20u || c == 0x7Fu) {
						return false;
					}
				}
				return true;
			}

			/// « 503 » dans « HTTP/1.1 503 Service Unavailable ». Vide : la réponse n'a pas cette forme.
			NkString CodeHTTP(const NkString &reponse) {
				if (!reponse.StartsWith("HTTP/1.1 ") || reponse.Length() < 12u) {
					return NkString();
				}
				for (usize i = 9u; i < 12u; ++i) {
					if (reponse[i] < '0' || reponse[i] > '9') {
						return NkString();
					}
				}
				return NkString(reponse.CStr() + 9, 3u);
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
			mErreur.Clear();
			mTlsCertificatRefuse = false; // (nkora-enligne-17)
			mEvenements.Clear();
			mPremier = 0u;
			mProtocole.Clear();
			mReponse.Clear();
			mSortie.Clear();
			mEnvoyes = 0u;
			mServeur = serveur;
			mOptions = options;
			if (!serveur.IsValid()) {
				mErreur = "adresse du serveur mal écrite";
				return false;
			}
			const bool uneLigne = TientSurUneLigne(options.path) && TientSurUneLigne(options.host) && TientSurUneLigne(options.protocol) &&
								  TientSurUneLigne(options.headerName) && TientSurUneLigne(options.headerValue);
			if (!uneLigne || !options.path.StartsWith('/') || options.path.Contains(" ") || options.headerName.Contains(":")) {
				mErreur = "option mal écrite : chemin, nom, sous-protocole ou en-tête";
				return false;
			}
			uint8 cle[16] = {};
			if (!NkNetRandomBytes(cle, sizeof(cle))) {
				mErreur = "le système ne donne pas d'aléa";
				return false;
			}
			mCle = encoding::base64::NkEncode(cle, sizeof(cle));
			if (NkSocket::PlatformInit() != NkNetResult::NK_NET_OK) {
				mErreur = "le réseau du système ne démarre pas";
				return false;
			}
			if (mPrise.OpenConnection(serveur) != NkNetResult::NK_NET_OK) {
				mErreur = "la connexion n'a pas pu partir";
				return false;
			}
			(void)mPrise.SetNoDelay(true);
			mTampon.Resize(kTampon);
			mMaintenant = 0u;
			(void)mHorloge.Reset();
			mHeurePosee = false;
			mPingEnvoye = false;
			mAdieuEnvoye = false;
			mAdieuRecu = false;
			mAnnonce = false;
			mEtat = Etat::NK_WebSocketClientState_Connecting;
			return true;
		}

		void NkWebSocketClient::DemanderOuverture() {
			NkString d = NkString("GET ") + mOptions.path + " HTTP/1.1\r\nHost: " + (mOptions.host.Empty() ? mServeur.ToString() : mOptions.host);
			d += "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: ";
			d += mCle + "\r\n";
			if (!mOptions.protocol.Empty()) {
				d += NkString("Sec-WebSocket-Protocol: ") + mOptions.protocol + "\r\n";
			}
			if (!mOptions.headerName.Empty()) {
				d += mOptions.headerName + ": " + mOptions.headerValue + "\r\n";
			}
			d += "\r\n";
			for (usize i = 0u; i < d.Length(); ++i) {
				mSortie.PushBack(static_cast<uint8>(d[i]));
			}
		}

		void NkWebSocketClient::Poll() {
			PollAt(static_cast<uint64>(mHorloge.Elapsed().ToMilliseconds()));
		}

		void NkWebSocketClient::PollAt(uint64 maintenantMs) {
			if (mEtat == Etat::NK_WebSocketClientState_Closed) {
				return;
			}
			if (!mHeurePosee) {
				// Le premier tour donne l'heure de départ : l'horloge de l'appelant ne commence pas à zéro.
				mHeurePosee = true;
				mDepuis = maintenantMs;
			}
			mMaintenant = maintenantMs > mMaintenant ? maintenantMs : mMaintenant;
			if (mEtat == Etat::NK_WebSocketClientState_Connecting) {
				NkNetResult r = NkNetResult::NK_NET_OK;
				// (nkora-enligne-17) Avant le 23/12 : `if (mPrise.ConnectionSettled(r))` seul ; la poignée de main TLS, par étapes,
				// occupe maintenant plusieurs Poll après la connexion TCP.
				if (!mTlsEnCours && mPrise.ConnectionSettled(r)) {
					if (r != NkNetResult::NK_NET_OK) {
						Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal),
							  r == NkNetResult::NK_NET_CONNECTION_REFUSED ? "aucun serveur n'écoute à cette adresse" : "le serveur est injoignable");
						return;
					}
					if (mOptions.tls) {
						mTlsEnCours = true;
					} else {
						mEtat = Etat::NK_WebSocketClientState_Opening;
						DemanderOuverture();
					}
				}
				if (mTlsEnCours) {
					// (nkora-enligne-16) wss:// : le TLS d'abord ; un refus finit ici (l'événement Closed le nomme).
					if (!OuvrirTls()) {
						return;
					}
					if (!mTlsEnCours) {
						mEtat = Etat::NK_WebSocketClientState_Opening;
						DemanderOuverture();
					}
				}
			}
			Vider();
			Lire();
			Delais();
		}

		// ── wss:// (nkora-enligne-16, 23/12/2026) ──

		bool NkWebSocketClient::OuvrirTls() {
			// La prise BLOQUANTE (Schannel et le moteur mbed-TLS l'attendent ainsi) ; elle n'est lue que prête (Select à 0 ms).
			// (nkora-enligne-17) Un pas par Poll : faux = fini (l'événement Closed dit pourquoi) ; vrai = continuer, et mTlsEnCours
			// devient faux quand la poignée de main est faite. Le temps total est borné par openingMs (Delais).
			if (!mTls.IsOpen() && mPrise.SetNonBlocking(false) != NkNetResult::NK_NET_OK) {
				Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "TLS : la prise ne passe pas en mode bloquant");
				return false;
			}
			const NkString nom = mOptions.host.Empty() ? mServeur.HostString() : mOptions.host;
			const NkVector<uint8> &epingle = mOptions.tlsPinnedDer;
			bool fini = false;
			NkNetResult r = NkNetResult::NK_NET_OK;
			if (mOptions.tlsMutationOneShot) {
				// La conduite d'avant le 23/12 (contre-épreuve des bancs) : d'un seul tenant, dans le temps qui reste à l'ouverture.
				// Contre un relais local : quelques millisecondes ; par Internet : quelques allers-retours, l'image du jeu arrêtée.
				const uint64 passe = mMaintenant - mDepuis;
				const uint32 reste = passe >= mOptions.openingMs ? 1u : static_cast<uint32>(mOptions.openingMs - passe);
				r = mTls.Handshake(mPrise, nom.CStr(), epingle.Empty() ? nullptr : epingle.Data(), epingle.Size(), reste);
				fini = r == NkNetResult::NK_NET_OK;
			} else {
				r = mTls.HandshakeStep(mPrise, nom.CStr(), epingle.Empty() ? nullptr : epingle.Data(), epingle.Size(), fini);
			}
			if (r != NkNetResult::NK_NET_OK) {
				mTlsEnCours = false;
				mTlsCertificatRefuse = mTls.CertificateRejected();
				Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), mTls.LastError());
				return false;
			}
			mTlsEnCours = !fini;
			return true;
		}

		NkNetResult NkWebSocketClient::Recevoir(uint8 *octets, uint32 taille, uint32 &lus) {
			if (!mOptions.tls) {
				return mPrise.Recv(octets, taille, lus);
			}
			lus = 0u;
			if (!mTls.IsOpen()) {
				return NkNetResult::NK_NET_NOT_CONNECTED;
			}
			// La prise est bloquante : on ne la lit que si elle a quelque chose (ou si le TLS garde déjà des octets).
			if (!mTls.Pending()) {
				NkSocket *prises[1] = {&mPrise};
				NkVector<uint32> pretes;
				if (NkSocket::Select(NkSpan<NkSocket *>(prises, 1), 0u, pretes) != NkNetResult::NK_NET_OK || pretes.Empty()) {
					return NkNetResult::NK_NET_OK;
				}
			}
			return mTls.Recv(octets, taille, lus);
		}

		void NkWebSocketClient::Lire() {
			uint32 reste = kLectureParTour;
			const auto lisible = [this]() { return mEtat != Etat::NK_WebSocketClientState_Closed && mEtat != Etat::NK_WebSocketClientState_Connecting; };
			while (reste > 0u && lisible() && mEvenements.Size() - mPremier < kEvenementsMax) {
				uint32 lus = 0u;
				// (nkora-enligne-16) avant : mPrise.Recv(...) ; Recevoir passe par le TLS en wss://, sinon c'est le même appel.
				const NkNetResult r = Recevoir(mTampon.Data(), reste < kTampon ? reste : kTampon, lus);
				if (r != NkNetResult::NK_NET_OK) {
					const bool ouverture = mEtat == Etat::NK_WebSocketClientState_Opening;
					Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal),
						  ouverture ? "le serveur a raccroché pendant l'ouverture" : "connexion perdue");
					return;
				}
				if (lus == 0u) {
					return;
				}
				reste -= lus;
				mDernierRecu = mMaintenant;
				mPingEnvoye = false;
				usize pris = 0u;
				if (mEtat == Etat::NK_WebSocketClientState_Opening) {
					pris = LireReponse(mTampon.Data(), lus);
				}
				if (pris < lus && lisible() && mEtat != Etat::NK_WebSocketClientState_Opening) {
					LireTrames(mTampon.Data() + pris, lus - pris);
				}
			}
		}

		usize NkWebSocketClient::LireReponse(const uint8 *octets, usize taille) {
			const usize avant = mReponse.Length();
			mReponse.Append(reinterpret_cast<const char *>(octets), taille);
			usize fin = 0u;
			for (usize i = avant > 3u ? avant : 3u; i < mReponse.Length() && fin == 0u; ++i) {
				const char *p = mReponse.CStr() + i - 3u;
				fin = p[0] == '\r' && p[1] == '\n' && p[2] == '\r' && p[3] == '\n' ? i + 1u : 0u;
			}
			if ((fin == 0u ? mReponse.Length() : fin) > kReponseMax) {
				Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "ce serveur ne parle pas WebSocket");
				return taille;
			}
			if (fin == 0u) {
				return taille;
			}
			const NkString reponse(mReponse.CStr(), fin);
			mReponse = NkString();
			const NkString code = CodeHTTP(reponse);
			const bool juste = code == "101" && NkHttpListContains(NkHttpHeaderValue(reponse, "Upgrade"), "websocket") &&
							   NkHttpListContains(NkHttpHeaderValue(reponse, "Connection"), "upgrade");
			// Le serveur a lu NOTRE clé : sans cette preuve, un serveur quelconque ou un cache répondrait 101.
			const bool prouve = NkHttpHeaderValue(reponse, "Sec-WebSocket-Accept") == NkWebSocketAcceptKey(mCle);
			const NkString protocole = NkHttpHeaderValue(reponse, "Sec-WebSocket-Protocol");
			if (!juste) {
				Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), RefusHTTP(code == "101" ? NkString() : code));
				return taille;
			}
			if (!prouve || (!protocole.Empty() && !(protocole == mOptions.protocol))) {
				Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "la réponse du serveur ne correspond pas à la demande");
				return taille;
			}
			mProtocole = protocole;
			mLecteur.Reset(false, mOptions.maxMessageBytes);
			mEtat = Etat::NK_WebSocketClientState_Open;
			NkWebSocketEvent e;
			e.kind = Genre::NK_WebSocketEventKind_Opened;
			Pousser(traits::NkMove(e));
			return fin - avant;
		}

		void NkWebSocketClient::LireTrames(const uint8 *octets, usize taille) {
			usize i = 0u;
			while (i < taille && mEtat != Etat::NK_WebSocketClientState_Closed) {
				Lu lu = Lu::NK_WebSocketReadResult_Need_More;
				i += mLecteur.Read(octets + i, taille - i, lu);
				const bool ouvert = mEtat == Etat::NK_WebSocketClientState_Open;
				switch (lu) {
					case Lu::NK_WebSocketReadResult_Message:
						if (ouvert) {
							NkWebSocketEvent e;
							e.kind = Genre::NK_WebSocketEventKind_Message;
							e.binary = mLecteur.Binary();
							e.data = traits::NkMove(mLecteur.Message());
							Pousser(traits::NkMove(e));
						}
						break;
					case Lu::NK_WebSocketReadResult_Ping:
						if (ouvert) {
							(void)Envoyer(NkWebSocketOpcode::NK_WebSocketOpcode_Pong, mLecteur.Control(), mLecteur.ControlSize());
						}
						break;
					case Lu::NK_WebSocketReadResult_Close: {
						const uint16 code = mLecteur.CloseCode();
						const NkString phrase = mLecteur.CloseText();
						mAdieuRecu = true;
						if (ouvert) {
							Close(code == 1005u ? static_cast<uint16>(1000u) : code);
							Finir(code, "fermé par le serveur", phrase);
						}
						return;
					}
					case Lu::NK_WebSocketReadResult_Refused:
						if (ouvert) {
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
			switch (mEtat) {
				case Etat::NK_WebSocketClientState_Connecting:
				case Etat::NK_WebSocketClientState_Opening:
					if (mMaintenant - mDepuis >= mOptions.openingMs) {
						Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "le serveur ne répond pas");
					}
					break;
				case Etat::NK_WebSocketClientState_Open:
					if (!mPingEnvoye) {
						if (mMaintenant - mDernierRecu >= mOptions.pingAfterMs) {
							mPingEnvoye = Envoyer(NkWebSocketOpcode::NK_WebSocketOpcode_Ping, nullptr, 0u);
							mPingA = mMaintenant;
						}
					} else if (mMaintenant - mPingA >= mOptions.pongWaitMs) {
						Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "le serveur ne répond plus");
					}
					break;
				case Etat::NK_WebSocketClientState_Closing:
					// C'est au serveur de raccrocher le premier (RFC 6455 § 7.1.1) ; passé le délai, on raccroche.
					if (mMaintenant >= mFinFermeture) {
						Couper();
					}
					break;
				default:
					break;
			}
		}

		// ── Écrire ──

		void NkWebSocketClient::Ajouter(NkWebSocketOpcode code, const void *octets, usize taille) {
			if (mMasquesPris + 4u > sizeof(mMasques)) {
				if (!NkNetRandomBytes(mMasques, sizeof(mMasques))) {
					// Sans aléa, pas de masque juste : mieux vaut se taire que d'envoyer un masque prévisible.
					Finir(static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal), "le système ne donne plus d'aléa");
					return;
				}
				mMasquesPris = 0u;
			}
			NkWebSocketAppendFrame(mSortie, code, octets, taille, mMasques + mMasquesPris);
			mMasquesPris += 4u;
		}

		bool NkWebSocketClient::Envoyer(NkWebSocketOpcode code, const void *octets, usize taille) {
			constexpr usize kEntete = 14u;
			if (mEtat != Etat::NK_WebSocketClientState_Open) {
				return false;
			}
			if (SendQueueBytes() + taille + kEntete > mOptions.maxSendQueueBytes) {
				mErreur = "la file d'envoi est pleine";
				return false;
			}
			Ajouter(code, octets, taille);
			Vider();
			return mEtat == Etat::NK_WebSocketClientState_Open;
		}

		bool NkWebSocketClient::SendText(const NkString &texte) {
			if (!NkWebSocketTextIsValid(texte)) {
				mErreur = "ce texte n'est pas de l'UTF-8";
				return false;
			}
			return Envoyer(NkWebSocketOpcode::NK_WebSocketOpcode_Text, texte.CStr(), texte.Length());
		}

		bool NkWebSocketClient::SendBinary(const void *octets, usize taille) {
			return (octets != nullptr || taille == 0u) && Envoyer(NkWebSocketOpcode::NK_WebSocketOpcode_Binary, octets, taille);
		}

		void NkWebSocketClient::Vider() {
			// (nkora-enligne-16) wss:// : la prise est bloquante, le TLS chiffre et envoie TOUT ; rien ne reste en file.
			if (mOptions.tls && mTls.IsOpen() && mEtat != Etat::NK_WebSocketClientState_Closed) {
				if (mEnvoyes < mSortie.Size()) {
					// Un échec n'est pas jugé ici, comme ci-dessous : le serveur est peut-être parti ; Lire() conclura.
					(void)mTls.Send(mSortie.Data() + mEnvoyes, static_cast<uint32>(mSortie.Size() - mEnvoyes));
				}
				mSortie.Clear();
				mEnvoyes = 0u;
				return;
			}
			while (mEtat != Etat::NK_WebSocketClientState_Closed && mEtat != Etat::NK_WebSocketClientState_Connecting && mEnvoyes < mSortie.Size()) {
				const usize reste = mSortie.Size() - mEnvoyes;
				uint32 partis = 0u;
				const NkNetResult r = mPrise.SendSome(mSortie.Data() + mEnvoyes, static_cast<uint32>(reste < 65536u ? reste : 65536u), partis);
				if (r == NkNetResult::NK_NET_BUFFER_FULL || (r == NkNetResult::NK_NET_OK && partis == 0u)) {
					break;
				}
				if (r != NkNetResult::NK_NET_OK) {
					// Le serveur est parti ; ce qu'il a dit avant de partir est peut-être encore à lire : Lire() conclura.
					mSortie.Clear();
					mEnvoyes = 0u;
					return;
				}
				mEnvoyes += partis;
			}
			if (mEnvoyes == mSortie.Size()) {
				mSortie.Clear();
				mEnvoyes = 0u;
			} else if (mEnvoyes > 65536u) {
				const usize reste = mSortie.Size() - mEnvoyes;
				memory::NkMove(mSortie.Data(), mSortie.Data() + mEnvoyes, reste);
				mSortie.Resize(reste);
				mEnvoyes = 0u;
			}
		}

		// ── Fermer ──

		void NkWebSocketClient::Close(uint16 code, const NkString &phrase) {
			if (mEtat == Etat::NK_WebSocketClientState_Connecting || mEtat == Etat::NK_WebSocketClientState_Opening) {
				Finir(code, "fermé par ce client");
				return;
			}
			if (mEtat != Etat::NK_WebSocketClientState_Open || mAdieuEnvoye) {
				return;
			}
			mAdieuEnvoye = true;
			const bool ecrit = code >= 1000u && code <= 4999u && code != 1004u && code != 1005u && code != 1006u;
			const uint16 juste = ecrit ? code : static_cast<uint16>(1000u);
			NkVector<uint8> charge;
			NkWebSocketClosePayload(juste, NkWebSocketTextIsValid(phrase) ? phrase : NkString(), charge);
			Ajouter(NkWebSocketOpcode::NK_WebSocketOpcode_Close, charge.Data(), charge.Size());
			Vider();
			if (mEtat != Etat::NK_WebSocketClientState_Open) {
				return;
			}
			mEtat = Etat::NK_WebSocketClientState_Closing;
			mFinFermeture = mMaintenant + mOptions.closingMs;
			if (!mAdieuRecu && mLecteur.RefusalCode() == 0u) {
				// L'application ferme : elle le sait déjà, mais l'événement arrive comme pour toute autre fin.
				NkWebSocketEvent e;
				e.kind = Genre::NK_WebSocketEventKind_Closed;
				e.code = juste;
				e.reason = "fermé par ce client";
				mAnnonce = true;
				Pousser(traits::NkMove(e));
			}
		}

		void NkWebSocketClient::Finir(uint16 code, const NkString &raison, const NkString &recu) {
			if (!mAnnonce) {
				mAnnonce = true;
				NkWebSocketEvent e;
				e.kind = Genre::NK_WebSocketEventKind_Closed;
				e.code = code;
				e.reason = raison;
				e.data = recu;
				mErreur = raison;
				Pousser(traits::NkMove(e));
			}
			// Un adieu en route attend que le serveur raccroche (Delais) ; toute autre fin coupe ici.
			if (mEtat != Etat::NK_WebSocketClientState_Closing || code == static_cast<uint16>(Code::NK_WebSocketCloseCode_Abnormal)) {
				Couper();
			}
		}

		void NkWebSocketClient::Couper() {
			mTls.Close(); // (nkora-enligne-16) wss:// : le close_notify d'abord, la prise ensuite ; sans TLS, rien
			// (nkora-enligne-18) Une poignée de main coupée en route (délai, Close) ne doit pas survivre : sinon la connexion
			// suivante sauterait l'attente de la connexion TCP et commencerait le TLS sur une prise pas encore connectée.
			mTlsEnCours = false;
			mPrise.Close();
			mSortie.Clear();
			mEnvoyes = 0u;
			mEtat = Etat::NK_WebSocketClientState_Closed;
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
