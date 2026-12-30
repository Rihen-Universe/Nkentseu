/**
 * @file NkWebSocketClient.h
 * @brief Un client WebSocket (RFC 6455) natif, pour un jeu ou un outil.
 * @details Un client WebSocket (RFC 6455) NATIF : un jeu ou un outil, pas une page web.
 *            Il parle à NkWebSocketHost comme à tout serveur WebSocket.
 *
 *              NkWebSocketClient client;
 *              client.Connect(NkAddress::Loopback(7777));
 *              while (tourne) {
 *                  client.Poll();                               // à chaque tour de boucle
 *                  NkWebSocketEvent e;
 *                  while (client.NextEvent(e)) {
 *                      // Opened : on peut envoyer. Message : e.data. Closed : e.code, e.reason.
 *                  }
 *              }
 *              client.Close();
 *
 *          Caractéristiques :
 *            - JAMAIS D'ATTENTE : Connect part et rend la main ; la suite vient par les
 *              événements. Un serveur absent donne un événement Closed, avec sa raison.
 *            - Les mêmes événements que le serveur (NkWebSocketProtocol.h), `client` à 0.
 *            - Un seul fil, comme le serveur.
 *            - Avant le 23/12/2026 : « PAS DE CHIFFREMENT ici (ws://, pas wss://). »
 *              wss:// avec `options.tls` : NkTlsClient (Schannel sous Windows, mbed-TLS ailleurs si
 *              NKNetwork est construit avec NK_ENABLE_TLS=1). Avant le 23/12 : « La poignée de main TLS se fait d'UN SEUL
 *              TENANT, dans le Poll où la connexion TCP aboutit ». Elle se fait PAR ÉTAPES : chaque Poll
 *              l'avance avec ce qui est arrivé et rend la main (NkTlsClient::HandshakeStep) ; le tout reste borné par
 *              openingMs. La prise est bloquante dès la connexion TCP faite, et la lecture n'a lieu que si elle est prête
 *              (Select à 0 ms) : Poll n'attend pas le serveur.
 *            - Dans un navigateur (WebAssembly), c'est le navigateur qui ouvre les
 *              WebSocket : ce client-ci n'y sert pas.
 * @ingroup NKNetwork
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NETWORK_NKWEBSOCKETCLIENT_H__
#define __NKENTSEU_NETWORK_NKWEBSOCKETCLIENT_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKNetwork/NkNetworkApi.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKNetwork/Transport/NkTlsClient.h" // wss://
#include "NKNetwork/Transport/NkWebSocketProtocol.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace net {

		/**
		 * @struct NkWebSocketClientOptions
		 * @brief Reglages d'une connexion WebSocket cliente : chemin, en-tetes, sous-protocole, limites.
		 */
		struct NkWebSocketClientOptions {
				/// @brief Le chemin demandé (« /salon »).
				NkString path = "/";
				/// @brief Le nom du serveur écrit dans la demande ; vide : son adresse.
				NkString host;
				/// @brief Le sous-protocole demandé ; vide : aucun.
				NkString protocol;
				/// @brief Un en-tête de plus (un jeton) : son nom. Vide : aucun.
				NkString headerName;
				/// @brief La valeur de l'en-tête de plus nommé par headerName.
				NkString headerValue;
				/// @brief Le temps donné au serveur pour répondre à l'ouverture, en millisecondes.
				uint32 openingMs = 5000u;
				/// @brief Le plus long message admis du serveur.
				uint32 maxMessageBytes = 1048576u;
				/// @brief Ce qui attend d'être envoyé, au plus. Au-delà, SendText rend false et rien n'est ajouté.
				uint32 maxSendQueueBytes = 1048576u;
				/// @brief Sans nouvelle du serveur pendant ce temps : un ping ; sans réponse ensuite dans `pongWaitMs` :
				/// fermé.
				uint32 pingAfterMs = 20000u;
				/// @brief Le délai de réponse au ping, en millisecondes ; passé ce délai, la connexion est fermée.
				uint32 pongWaitMs = 15000u;
				/// @brief Le temps laissé au serveur pour répondre à une fermeture, en millisecondes.
				uint32 closingMs = 2000u;
				/// @brief (23/12/2026) wss:// : le TLS sur la connexion. `host` est alors aussi le nom attendu
				/// dans le certificat (et le SNI) ; vide : l'adresse. Faux (défaut) : ws://, comme avant.
				bool tls = false;
				/// @brief L'ÉPINGLE (les bancs : un certificat fait sur place, jamais mis dans un magasin de confiance) : les
				/// octets DER exacts du certificat du serveur. Vide : les autorités du système.
				NkVector<uint8> tlsPinnedDer;
				/// @brief (23/12/2026) Contre-épreuve des bancs SEULEMENT : la poignée de main TLS d'un seul tenant,
				/// comme avant le 23/12 (Poll attend le serveur). Faux : par étapes, Poll ne l'attend jamais.
				bool tlsMutationOneShot = false;
		};

		/**
		 * @enum NkWebSocketClientState
		 * @brief Etat d'un client WebSocket, de la connexion a la fermeture.
		 */
		enum class NkWebSocketClientState : uint8 {
			NK_WebSocketClientState_Closed = 0, ///< aucune connexion
			NK_WebSocketClientState_Connecting, ///< la connexion TCP est en route
			NK_WebSocketClientState_Opening,	///< l'ouverture WebSocket est demandée
			NK_WebSocketClientState_Open,		///< ouvert : les messages passent
			NK_WebSocketClientState_Closing		///< la fermeture est demandée, la réponse attendue
		};

		/**
		 * @class NkWebSocketClient
		 * @brief Client WebSocket (RFC 6455) pilote par Poll : se connecte, echange des messages, se ferme.
		 */
		class NKENTSEU_NETWORK_CLASS_EXPORT NkWebSocketClient {
			public:
				/// @brief Construit un client fermé.
				NkWebSocketClient() = default;
				/// @brief Détruit le client ; coupe la connexion s'il y en a une.
				~NkWebSocketClient() noexcept;
				/// @brief Copie supprimée : le client possède sa connexion.
				NkWebSocketClient(const NkWebSocketClient &) = delete;
				/// @brief Affectation par copie supprimée, pour la même raison.
				NkWebSocketClient &operator=(const NkWebSocketClient &) = delete;

				/**
				 * @fn Connect
				 * @brief Part se connecter. Une connexion en cours est coupée d'abord.
				 * @param serveur Son adresse. Un nom se cherche avant, par NkAddress::Resolve, qui peut faire attendre.
				 * @return false : rien n'est parti (adresse ou option mal écrite) ; LastError() dit pourquoi.
				 * @param options les reglages de la connexion
				 */
				bool Connect(const NkAddress &serveur,
							 const NkWebSocketClientOptions &options = NkWebSocketClientOptions());

				/**
				 * @fn Poll
				 * @brief Reçoit, envoie ce qui est prêt, et rend la main.
				 */
				void Poll();
				/**
				 * @fn PollAt
				 * @brief La même chose, avec l'heure de l'appelant en millisecondes (bancs). Ne pas mélanger les deux.
				 * @param nowMs l'heure courante, en millisecondes
				 */
				void PollAt(uint64 nowMs);
				/**
				 * @fn NextEvent
				 * @brief Retire l'evenement le plus ancien de la file.
				 * @param event recoit l'evenement
				 * @return vrai si un evenement a ete rendu dans le parametre
				 */
				bool NextEvent(NkWebSocketEvent &event);

				/**
				 * @fn SendText
				 * @brief @return false : pas connecté, texte qui n'est pas de l'UTF-8, ou file d'envoi pleine (à
				 * renvoyer plus tard).
				 * @param text le texte du message
				 */
				bool SendText(const NkString &text);
				/**
				 * @fn SendBinary
				 * @brief Met un message binaire en file d'envoi.
				 * @param bytes les octets
				 * @param size le nombre d'octets
				 * @return vrai si le message est mis en file
				 */
				bool SendBinary(const void *bytes, usize size);

				/**
				 * @fn Close
				 * @brief Ferme proprement : l'adieu part, la réponse du serveur est attendue par Poll.
				 * @param code le code (RFC 6455)
				 * @param phrase la phrase de fermeture
				 */
				void Close(uint16 code = 1000u, const NkString &phrase = NkString());

				/**
				 * @fn State
				 * @brief Rend l'etat courant de la connexion.
				 * @return l'etat courant
				 */
				NkWebSocketClientState State() const noexcept {
					return mState;
				}

				/**
				 * @fn IsOpen
				 * @brief Dit si le lien est etabli et utilisable.
				 * @return vrai si le lien est ouvert
				 */
				bool IsOpen() const noexcept {
					return mState == NkWebSocketClientState::NK_WebSocketClientState_Open;
				}

				/**
				 * @fn Protocol
				 * @brief Le sous-protocole retenu par le serveur ; vide : aucun.
				 * @return le sous-protocole choisi par le serveur, vide si aucun
				 */
				const NkString &Protocol() const noexcept {
					return mProtocol;
				}

				/**
				 * @fn SendQueueBytes
				 * @brief Rend le nombre d'octets en file d'envoi, pas encore partis.
				 * @return le nombre d'octets en attente
				 */
				usize SendQueueBytes() const noexcept {
					return mOutput.Size() - mSent;
				}

				/**
				 * @fn LastError
				 * @brief Rend le texte de la derniere erreur, vide s'il n'y en a pas.
				 * @return le texte de l'erreur, vide si aucune; valable jusqu'au prochain appel
				 */
				const NkString &LastError() const noexcept {
					return mError;
				}

				/**
				 * @fn TlsCertificateRejected
				 * @brief wss:// : la dernière connexion a fini parce que le CERTIFICAT du serveur est refusé
				 * (autorité inconnue, autre nom, épingle) ; revenir à la charge n'y changerait rien. Remis à faux par
				 * Connect.
				 * @return vrai si le certificat du serveur a ete refuse
				 */
				bool TlsCertificateRejected() const noexcept {
					return mTlsCertificateRefused;
				}

			private:
				void RequestOpening();
				void Read();
				usize ReadResponse(const uint8 *bytes, usize size);
				void ReadFrames(const uint8 *bytes, usize size);
				bool Send(NkWebSocketOpcode code, const void *bytes, usize size);
				void Append(NkWebSocketOpcode code, const void *bytes, usize size);
				void Drain();
				void Delays();
				void Finish(uint16 code, const NkString &reason, const NkString &received = NkString());
				void Cut();
				void Push(NkWebSocketEvent &&event);
				/// wss:// : la poignée de main TLS (faux : fini, l'événement Closed dit pourquoi), et
				/// la lecture qui passe par le TLS quand il y en a un.
				bool OpenTls();
				NkNetResult Receive(uint8 *bytes, uint32 size, uint32 &read);

				NkSocket mSocket;
				NkTlsClient mTls;					 ///< wss:// seulement
				bool mTlsInProgress = false;		 ///< la poignée de main TLS avance, un pas par Poll
				bool mTlsCertificateRefused = false; ///< voir TlsCertificateRejected
				NkAddress mServer;
				NkWebSocketClientOptions mOptions;
				NkWebSocketClientState mState = NkWebSocketClientState::NK_WebSocketClientState_Closed;
				NkString mError;
				NkString mKey;
				NkString mProtocol;
				NkString mResponse;
				NkWebSocketReader mReader;
				NkVector<uint8> mOutput;
				usize mSent = 0u;
				NkVector<uint8> mBuffer;
				NkVector<NkWebSocketEvent> mEvents;
				usize mFirst = 0u;

				/// Des masques tirés d'avance : un appel au système pour 64 trames, pas pour chacune.
				uint8 mMasks[256] = {};
				usize mMasksTaken = sizeof(mMasks);

				NkChrono mClock;
				uint64 mNow = 0u;
				uint64 mSince = 0u;
				uint64 mLastReceived = 0u;
				uint64 mPingA = 0u;
				uint64 mCloseEnd = 0u;
				bool mTimeSet = false;
				bool mPingSent = false;
				bool mGoodbyeSent = false;
				bool mGoodbyeReceived = false;
				bool mAnnouncement = true;
		};

	} // namespace net
} // namespace nkentseu

#endif // __NKENTSEU_NETWORK_NKWEBSOCKETCLIENT_H__
