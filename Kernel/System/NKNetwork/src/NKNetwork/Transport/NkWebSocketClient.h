// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// NkWebSocketClient.h
// =============================================================================
// Description :
//   Un client WebSocket (RFC 6455) NATIF : un jeu ou un outil, pas une page web.
//   Il parle à NkWebSocketHost comme à tout serveur WebSocket.
//
//     NkWebSocketClient client;
//     client.Connect(NkAddress::Loopback(7777));
//     while (tourne) {
//         client.Poll();                               // à chaque tour de boucle
//         NkWebSocketEvent e;
//         while (client.NextEvent(e)) {
//             // Opened : on peut envoyer. Message : e.data. Closed : e.code, e.reason.
//         }
//     }
//     client.Close();
//
// Caractéristiques :
//   - JAMAIS D'ATTENTE : Connect part et rend la main ; la suite vient par les
//     événements. Un serveur absent donne un événement Closed, avec sa raison.
//   - Les mêmes événements que le serveur (NkWebSocketProtocol.h), `client` à 0.
//   - Un seul fil, comme le serveur.
//   - Avant le 23/12/2026 : « PAS DE CHIFFREMENT ici (ws://, pas wss://). »
//     (nkora-enligne-16) wss:// avec `options.tls` : NkTlsClient (Schannel sous Windows, mbed-TLS ailleurs si
//     NKNetwork est construit avec NK_ENABLE_TLS=1). Avant le 23/12 : « La poignée de main TLS se fait d'UN SEUL
//     TENANT, dans le Poll où la connexion TCP aboutit ». (nkora-enligne-17) Elle se fait PAR ÉTAPES : chaque Poll
//     l'avance avec ce qui est arrivé et rend la main (NkTlsClient::HandshakeStep) ; le tout reste borné par
//     openingMs. La prise est bloquante dès la connexion TCP faite, et la lecture n'a lieu que si elle est prête
//     (Select à 0 ms) : Poll n'attend pas le serveur.
//   - Dans un navigateur (WebAssembly), c'est le navigateur qui ouvre les
//     WebSocket : ce client-ci n'y sert pas.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NETWORK_NKWEBSOCKETCLIENT_H__
#define __NKENTSEU_NETWORK_NKWEBSOCKETCLIENT_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKNetwork/NkNetworkApi.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKNetwork/Transport/NkTlsClient.h" // (nkora-enligne-16) wss://
#include "NKNetwork/Transport/NkWebSocketProtocol.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace net {

		struct NkWebSocketClientOptions {
				/// Le chemin demandé (« /salon »).
				NkString path = "/";
				/// Le nom du serveur écrit dans la demande ; vide : son adresse.
				NkString host;
				/// Le sous-protocole demandé ; vide : aucun.
				NkString protocol;
				/// Un en-tête de plus (un jeton) : son nom, sa valeur. Vide : aucun.
				NkString headerName;
				NkString headerValue;
				/// Le temps donné au serveur pour répondre à l'ouverture, en millisecondes.
				uint32 openingMs = 5000u;
				/// Le plus long message admis du serveur.
				uint32 maxMessageBytes = 1048576u;
				/// Ce qui attend d'être envoyé, au plus. Au-delà, SendText rend false et rien n'est ajouté.
				uint32 maxSendQueueBytes = 1048576u;
				/// Sans nouvelle du serveur pendant ce temps : un ping ; sans réponse ensuite dans `pongWaitMs` : fermé.
				uint32 pingAfterMs = 20000u;
				uint32 pongWaitMs = 15000u;
				uint32 closingMs = 2000u;
				/// (nkora-enligne-16, 23/12/2026) wss:// : le TLS sur la connexion. `host` est alors aussi le nom attendu
				/// dans le certificat (et le SNI) ; vide : l'adresse. Faux (défaut) : ws://, comme avant.
				bool tls = false;
				/// L'ÉPINGLE (les bancs : un certificat fait sur place, jamais mis dans un magasin de confiance) : les
				/// octets DER exacts du certificat du serveur. Vide : les autorités du système.
				NkVector<uint8> tlsPinnedDer;
				/// (nkora-enligne-17, 23/12/2026) Contre-épreuve des bancs SEULEMENT : la poignée de main TLS d'un seul tenant,
				/// comme avant le 23/12 (Poll attend le serveur). Faux : par étapes, Poll ne l'attend jamais.
				bool tlsMutationOneShot = false;
		};

		enum class NkWebSocketClientState : uint8 {
			NK_WebSocketClientState_Closed = 0,
			NK_WebSocketClientState_Connecting, ///< la connexion TCP est en route
			NK_WebSocketClientState_Opening,	///< l'ouverture WebSocket est demandée
			NK_WebSocketClientState_Open,
			NK_WebSocketClientState_Closing
		};

		class NKENTSEU_NETWORK_CLASS_EXPORT NkWebSocketClient {
			public:
				NkWebSocketClient() = default;
				~NkWebSocketClient() noexcept;
				NkWebSocketClient(const NkWebSocketClient &) = delete;
				NkWebSocketClient &operator=(const NkWebSocketClient &) = delete;

				/// @brief Part se connecter. Une connexion en cours est coupée d'abord.
				/// @param serveur Son adresse. Un nom se cherche avant, par NkAddress::Resolve, qui peut faire attendre.
				/// @return false : rien n'est parti (adresse ou option mal écrite) ; LastError() dit pourquoi.
				bool Connect(const NkAddress &serveur, const NkWebSocketClientOptions &options = NkWebSocketClientOptions());

				/// Reçoit, envoie ce qui est prêt, et rend la main.
				void Poll();
				/// La même chose, avec l'heure de l'appelant en millisecondes (bancs). Ne pas mélanger les deux.
				void PollAt(uint64 maintenantMs);
				bool NextEvent(NkWebSocketEvent &evenement);

				/// @return false : pas connecté, texte qui n'est pas de l'UTF-8, ou file d'envoi pleine (à renvoyer plus tard).
				bool SendText(const NkString &texte);
				bool SendBinary(const void *octets, usize taille);

				/// Ferme proprement : l'adieu part, la réponse du serveur est attendue par Poll.
				void Close(uint16 code = 1000u, const NkString &phrase = NkString());

				NkWebSocketClientState State() const noexcept {
					return mEtat;
				}
				bool IsOpen() const noexcept {
					return mEtat == NkWebSocketClientState::NK_WebSocketClientState_Open;
				}
				/// Le sous-protocole retenu par le serveur ; vide : aucun.
				const NkString &Protocol() const noexcept {
					return mProtocole;
				}
				usize SendQueueBytes() const noexcept {
					return mSortie.Size() - mEnvoyes;
				}
				const NkString &LastError() const noexcept {
					return mErreur;
				}
				/// (nkora-enligne-17) wss:// : la dernière connexion a fini parce que le CERTIFICAT du serveur est refusé
				/// (autorité inconnue, autre nom, épingle) ; revenir à la charge n'y changerait rien. Remis à faux par Connect.
				bool TlsCertificateRejected() const noexcept {
					return mTlsCertificatRefuse;
				}

			private:
				void DemanderOuverture();
				void Lire();
				usize LireReponse(const uint8 *octets, usize taille);
				void LireTrames(const uint8 *octets, usize taille);
				bool Envoyer(NkWebSocketOpcode code, const void *octets, usize taille);
				void Ajouter(NkWebSocketOpcode code, const void *octets, usize taille);
				void Vider();
				void Delais();
				void Finir(uint16 code, const NkString &raison, const NkString &recu = NkString());
				void Couper();
				void Pousser(NkWebSocketEvent &&evenement);
				/// (nkora-enligne-16) wss:// : la poignée de main TLS (faux : fini, l'événement Closed dit pourquoi), et
				/// la lecture qui passe par le TLS quand il y en a un.
				bool OuvrirTls();
				NkNetResult Recevoir(uint8 *octets, uint32 taille, uint32 &lus);

				NkSocket mPrise;
				NkTlsClient mTls; ///< (nkora-enligne-16) wss:// seulement
				bool mTlsEnCours = false;		  ///< (nkora-enligne-17) la poignée de main TLS avance, un pas par Poll
				bool mTlsCertificatRefuse = false; ///< (nkora-enligne-17) voir TlsCertificateRejected
				NkAddress mServeur;
				NkWebSocketClientOptions mOptions;
				NkWebSocketClientState mEtat = NkWebSocketClientState::NK_WebSocketClientState_Closed;
				NkString mErreur;
				NkString mCle;
				NkString mProtocole;
				NkString mReponse;
				NkWebSocketReader mLecteur;
				NkVector<uint8> mSortie;
				usize mEnvoyes = 0u;
				NkVector<uint8> mTampon;
				NkVector<NkWebSocketEvent> mEvenements;
				usize mPremier = 0u;

				/// Des masques tirés d'avance : un appel au système pour 64 trames, pas pour chacune.
				uint8 mMasques[256] = {};
				usize mMasquesPris = sizeof(mMasques);

				NkChrono mHorloge;
				uint64 mMaintenant = 0u;
				uint64 mDepuis = 0u;
				uint64 mDernierRecu = 0u;
				uint64 mPingA = 0u;
				uint64 mFinFermeture = 0u;
				bool mHeurePosee = false;
				bool mPingEnvoye = false;
				bool mAdieuEnvoye = false;
				bool mAdieuRecu = false;
				bool mAnnonce = true;
		};

	} // namespace net
} // namespace nkentseu

#endif // __NKENTSEU_NETWORK_NKWEBSOCKETCLIENT_H__
