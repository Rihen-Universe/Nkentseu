/**
 * @file NkWebSocketHost.h
 * @brief Un serveur WebSocket (RFC 6455) à plusieurs clients.
 * @details Un serveur WebSocket (RFC 6455) à PLUSIEURS clients, pour un jeu, un outil
 *            ou toute application : Unkeny, Noge, ou un simple programme console.
 *
 *              NkWebSocketHost serveur;
 *              if (!serveur.Start(7777)) { ... serveur.LastError() ... }
 *              while (tourne) {
 *                  serveur.Poll();                              // à chaque tour de boucle
 *                  NkWebSocketEvent e;
 *                  while (serveur.NextEvent(e)) {
 *                      if (e.kind == NkWebSocketEventKind::NK_WebSocketEventKind_Message) {
 *                          serveur.SendText(e.client, "reçu");
 *                      }
 *                  }
 *              }
 *              serveur.Stop();                                  // prévient les clients
 *
 *          Caractéristiques :
 *            - UN SEUL FIL, sans attente : Poll() lit et écrit ce qui est prêt, et rend la
 *              main. Aucun verrou, aucun rappel : le programme vide les événements quand
 *              il veut. Toutes les méthodes s'appellent du même fil.
 *            - CETTE MACHINE SEULEMENT par défaut : Start(port) écoute 127.0.0.1. Écouter
 *              le réseau se demande, avec une NkAddress écrite par l'appelant.
 *            - SÛR PAR DÉFAUT. Chaque borne de NkWebSocketLimits est posée sans rien
 *              demander ; chaque refus est compté (Refusals) et écrit au journal avec sa
 *              raison, JAMAIS avec ce que le client a envoyé.
 *            - Une page web ne peut pas s'y connecter sans permission : un navigateur
 *              écrit son adresse dans « Origin », et toute origine est refusée tant
 *              qu'AllowOrigin ne l'admet pas. Sinon, n'importe quel site ouvert dans un
 *              navigateur parlerait aux serveurs de cette machine.
 *            - PAS DE CHIFFREMENT ici (ws://, pas wss://). Le journal le dit quand
 *              l'écoute sort de cette machine.
 *
 *          À côté : NkWebSocketServer, plus ancien, ne tient qu'UN client ; c'est le pont
 *          de NKCode avec les outils de cette machine. Le client : NkWebSocketClient.
 * @ingroup NKNetwork
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NETWORK_NKWEBSOCKETHOST_H__
#define __NKENTSEU_NETWORK_NKWEBSOCKETHOST_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKNetwork/NkNetworkApi.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKNetwork/Transport/NkWebSocketProtocol.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace net {

		/**
		 * @struct NkWebSocketLimits
		 * @brief Les bornes du serveur. Aucune ne vaut « sans limite » : Start refuse un zéro, et dit lequel.
		 */
		struct NkWebSocketLimits {
				/// @brief Les clients connectés au plus. Le suivant reçoit « 503 » et s'en va.
				uint32 maxClients = 64u;
				/// @brief Les connexions dont l'ouverture n'est pas finie, au plus ; les autres attendent leur tour dans le
				/// système.
				uint32 maxOpening = 32u;
				/// @brief Le temps donné pour finir l'ouverture, en millisecondes.
				uint32 openingMs = 5000u;
				/// @brief Le plus long message admis, tous ses morceaux réunis. Au-delà : coupé dès l'annonce de la longueur.
				uint32 maxMessageBytes = 65536u;
				/// @brief Les messages (et les pings) qu'un client peut envoyer par seconde. Au-delà, ils sont refusés ; s'il
				/// insiste, il est coupé.
				uint32 messagesPerSecond = 60u;
				/// @brief Les octets qu'un client peut envoyer par seconde. Au-delà, le serveur ne les LIT pas encore : rien
				/// n'est perdu, c'est l'envoi du client qui ralentit.
				uint32 bytesPerSecond = 65536u;
				/// @brief Ce qui attend d'être envoyé à un client, au plus. Un client trop lent est coupé : il ne remplit pas
				/// la mémoire.
				uint32 maxSendQueueBytes = 1048576u;
				/// @brief Sans aucune nouvelle d'un client pendant ce temps, le serveur lui envoie un ping...
				uint32 pingAfterMs = 15000u;
				/// @brief ... et le coupe si rien ne revient dans ce délai.
				uint32 pongWaitMs = 15000u;
				/// @brief Le temps laissé à un client pour répondre à une fermeture.
				uint32 closingMs = 2000u;
		};

		/**
		 * @enum NkWebSocketRefusal
		 * @brief Pourquoi le serveur a refusé quelque chose.
		 */
		enum class NkWebSocketRefusal : uint8 {
			NK_WebSocketRefusal_Bad_Opening = 0,   ///< ce n'est pas une ouverture WebSocket
			NK_WebSocketRefusal_Slow_Opening,	   ///< l'ouverture n'a pas fini à temps
			NK_WebSocketRefusal_Header,			   ///< l'en-tête exigé (RequireHeader) manque ou est faux
			NK_WebSocketRefusal_Origin,			   ///< une page web que personne n'a admise (AllowOrigin)
			NK_WebSocketRefusal_Full,			   ///< le serveur est complet
			NK_WebSocketRefusal_Bad_Frame,		   ///< trame non masquée ou mal formée
			NK_WebSocketRefusal_Message_Too_Long,  ///< message plus long que maxMessageBytes
			NK_WebSocketRefusal_Invalid_Text,	   ///< texte qui n'est pas de l'UTF-8
			NK_WebSocketRefusal_Too_Many_Messages, ///< message au-delà de messagesPerSecond (le client reste)
			NK_WebSocketRefusal_Flood,			   ///< client coupé : il envoyait beaucoup trop de messages
			NK_WebSocketRefusal_Slow_Client,	   ///< client coupé : il ne lit pas ce qu'on lui envoie
			NK_WebSocketRefusal_Silent_Client,	   ///< client coupé : muet, même au ping
			NK_WebSocketRefusal_Protocol,		   ///< le client demande des sous-protocoles, aucun n'est le nôtre
			NK_WebSocketRefusal_Count			   ///< le nombre de raisons (borne des tableaux, pas une raison)
		};

		/**
		 * @class NkWebSocketHost
		 * @brief Serveur WebSocket multi-clients pilote par Poll : accepte, lit, diffuse et ferme.
		 */
		class NKENTSEU_NETWORK_CLASS_EXPORT NkWebSocketHost {
			public:
				/// @brief Construit un serveur arrêté ; Start() ouvre l'écoute.
				NkWebSocketHost() = default;
				/// @brief Détruit le serveur ; appelle Stop(0) (ferme l'écoute et coupe les clients).
				~NkWebSocketHost() noexcept;
				/// @brief Copie supprimée : le serveur possède ses sockets et ses clients.
				NkWebSocketHost(const NkWebSocketHost &) = delete;
				/// @brief Affectation par copie supprimée, pour la même raison.
				NkWebSocketHost &operator=(const NkWebSocketHost &) = delete;

				// ── Avant Start ──

				/**
				 * @fn AcceptProtocol
				 * @brief Accepte ce sous-protocole (« Sec-WebSocket-Protocol ») quand un client le demande. Un client
				 * qui en demande d'autres, et pas celui-ci, est refusé (« 400 ») ; un client qui n'en demande aucun
				 * reste admis.
				 * @param name le nom de l'en-tete, du protocole ou de l'interface
				 */
				void AcceptProtocol(const char *name);
				/**
				 * @fn RequireHeader
				 * @brief Exige cet en-tête, à cette valeur exacte, dans l'ouverture (un jeton). Sinon « 401 ». Un nom
				 * vide retire l'exigence.
				 * @param name le nom de l'en-tete, du protocole ou de l'interface
				 * @param value la valeur exigee
				 */
				void RequireHeader(const char *name, const NkString &value);
				/**
				 * @fn AllowOrigin
				 * @brief Admet les pages web de cette origine (« https://exemple.com »). « * » : toutes, un choix à
				 * peser.
				 * @param origin l'origine acceptee
				 */
				void AllowOrigin(const char *origin);

				// ── Écouter ──

				/**
				 * @fn Start
				 * @brief Écoute 127.0.0.1 (cette machine seulement). Port 0 : le système en choisit un, Port() le rend.
				 * @param port le port ; 0 laisse le systeme choisir
				 * @param bornes les limites de la connexion
				 * @return vrai si l'ecoute est ouverte
				 */
				bool Start(uint16 port, const NkWebSocketLimits &bornes = NkWebSocketLimits());
				/**
				 * @fn Start
				 * @brief Écoute `adresse`. 0.0.0.0 ouvre le serveur à tout le réseau, sans chiffrement : le journal
				 * prévient.
				 * @return false : LastError() dit pourquoi (port déjà pris, adresse absente de cette machine, borne à
				 * zéro).
				 * @param adresse l'adresse d'ecoute
				 * @param bornes les limites de la connexion
				 */
				bool Start(const NkAddress &adresse, const NkWebSocketLimits &bornes = NkWebSocketLimits());
				/**
				 * @fn Stop
				 * @brief Prévient chaque client (code 1001), attend leur réponse `waitMs` au plus, puis ferme tout.
				 * Les événements déjà arrivés, et une fermeture par client, restent à lire par NextEvent.
				 * @param waitMs le delai laisse aux clients pour repondre, en millisecondes
				 */
				void Stop(uint32 waitMs = 1000u);

				/**
				 * @fn IsRunning
				 * @brief Dit si le serveur ecoute.
				 * @return vrai si l'ecoute est active
				 */
				bool IsRunning() const noexcept {
					return mRunning;
				}

				/**
				 * @fn Address
				 * @brief L'adresse réellement écoutée, port attribué compris.
				 * @return l'adresse d'ecoute
				 */
				const NkAddress &Address() const noexcept {
					return mAddress;
				}

				/**
				 * @fn Port
				 * @brief Rend le port d'ecoute reel.
				 * @return le port, 0 si l'ecoute est fermee
				 */
				uint16 Port() const noexcept {
					return mRunning ? mAddress.Port() : static_cast<uint16>(0u);
				}

				/**
				 * @fn LastError
				 * @brief Rend le texte de la derniere erreur, vide s'il n'y en a pas.
				 * @return le texte de l'erreur, vide si aucune; valable jusqu'au prochain appel
				 */
				const NkString &LastError() const noexcept {
					return mError;
				}

				// ── À chaque tour de boucle ──

				/**
				 * @fn Poll
				 * @brief Accepte, lit, écrit ce qui est prêt, et rend la main.
				 */
				void Poll();
				/**
				 * @fn PollAt
				 * @brief La même chose, avec l'heure de l'appelant, en millisecondes : elle ne recule jamais. Pour un
				 * banc, ou un programme qui a son horloge. Ne pas mélanger les deux.
				 * @param nowMs l'heure courante, en millisecondes
				 */
				void PollAt(uint64 nowMs);
				/**
				 * @fn NextEvent
				 * @brief Prend l'événement suivant. Le serveur cesse de lire ses clients si personne ne les prend.
				 * @param event recoit l'evenement
				 * @return vrai si un evenement a ete rendu dans le parametre
				 */
				bool NextEvent(NkWebSocketEvent &event);

				// ── Parler aux clients ──

				/**
				 * @fn SendText
				 * @brief @return false : ce client n'est plus là, le texte n'est pas de l'UTF-8, ou le client, trop
				 * lent, vient d'être coupé.
				 * @param client l'identifiant du client
				 * @param text le texte du message
				 */
				bool SendText(uint32 client, const NkString &text);
				/**
				 * @fn SendBinary
				 * @brief Met un message binaire en file d'envoi.
				 * @param client l'identifiant du client
				 * @param bytes les octets
				 * @param size le nombre d'octets
				 * @return vrai si le message est mis en file
				 */
				bool SendBinary(uint32 client, const void *bytes, usize size);
				/**
				 * @fn BroadcastText
				 * @brief @return Le nombre de clients servis. @param sauf Un client à passer (0 : aucun).
				 * @param text le texte du message
				 */
				uint32 BroadcastText(const NkString &text, uint32 sauf = 0u);
				/**
				 * @fn Disconnect
				 * @brief Ferme proprement. Plus aucun message de ce client ; son événement Closed vient au prochain
				 * NextEvent.
				 * @param client l'identifiant du client
				 * @param code le code (RFC 6455)
				 * @param phrase la phrase de fermeture
				 */
				void Disconnect(uint32 client, uint16 code = 1000u, const NkString &phrase = NkString());

				// ── Regarder ──

				/**
				 * @fn ClientCount
				 * @brief Rend le nombre de clients connectes.
				 * @return le nombre de clients
				 */
				uint32 ClientCount() const noexcept {
					return mOpen;
				}

				/**
				 * @fn IsConnected
				 * @brief Dit si le client donne est connecte.
				 * @param client l'identifiant du client
				 * @return vrai si le client est connecte
				 */
				bool IsConnected(uint32 client) const noexcept;
				/**
				 * @fn ClientAddress
				 * @brief Rend l'adresse du client donne, vide s'il est parti.
				 * @param client l'identifiant du client
				 * @return l'adresse du client
				 */
				NkAddress ClientAddress(uint32 client) const noexcept;
				/**
				 * @fn SendQueueBytes
				 * @brief Les octets qui attendent d'être envoyés à ce client.
				 * @param client l'identifiant du client
				 * @return le nombre d'octets en attente
				 */
				usize SendQueueBytes(uint32 client) const noexcept;

				/**
				 * @fn Limits
				 * @brief Rend les bornes en vigueur.
				 * @return les bornes
				 */
				const NkWebSocketLimits &Limits() const noexcept {
					return mBounds;
				}

				/**
				 * @fn Refusals
				 * @brief Les refus depuis Start, par raison.
				 * @param reason la cause du refus
				 * @return le nombre de refus pour cette cause
				 */
				uint64 Refusals(NkWebSocketRefusal reason) const noexcept;
				/**
				 * @fn RefusalCount
				 * @brief Rend le nombre total de clients refuses depuis Start.
				 * @return le nombre de refus
				 */
				uint64 RefusalCount() const noexcept;
				/**
				 * @fn RefusalText
				 * @brief La raison en clair (« trop de clients »).
				 * @param reason la cause du refus
				 * @return la phrase du refus
				 */
				static const char *RefusalText(NkWebSocketRefusal reason) noexcept;

			private:
				struct NkLink;

				void Accept();
				void Serve(NkLink &link);
				void Read(NkLink &link);
				void ReadOpening(NkLink &link, const uint8 *bytes, usize size);
				void ReadFrames(NkLink &link, const uint8 *bytes, usize size);
				void Open(NkLink &link, const NkString &request);
				void ReceiveMessage(NkLink &link);
				bool MessageToken(NkLink &link);
				void Reload(NkLink &link);
				void Delays(NkLink &link);
				bool Send(NkLink &link, NkWebSocketOpcode code, const void *bytes, usize size);
				void Drain(NkLink &link);
				void RefuseOpening(NkLink &link, NkWebSocketRefusal reason, const char *response);
				void RefuseClient(NkLink &link, NkWebSocketRefusal reason, uint16 code, const char *detail);
				void Count(const NkLink &link, NkWebSocketRefusal reason, const char *detail);
				void Close(NkLink &link, uint16 code, const NkString &phrase, const NkString &reason);
				void Announce(NkLink &link, uint16 code, const NkString &reason, const NkString &received);
				void Cut(NkLink &link, const char *reason);
				void Sweep();
				NkLink *Find(uint32 client) const noexcept;
				NkLink *FindOpen(uint32 client) const noexcept;
				void Push(NkWebSocketEvent &&event);

				usize PendingEvents() const noexcept {
					return mEvents.Size() - mFirst;
				}

				NkSocket mListen;
				NkAddress mAddress;
				NkWebSocketLimits mBounds;
				NkString mError;
				bool mRunning = false;
				bool mStop = false;

				NkString mProtocol;
				NkString mHeader;
				NkString mHeaderValue;
				NkVector<NkString> mOrigins;

				NkChrono mClock;
				uint64 mNow = 0u;

				/// Rangés par numéro croissant : un numéro se retrouve par moitiés.
				NkVector<NkLink *> mLinks;
				uint32 mLastNumber = 0u;
				uint32 mOpenings = 0u; ///< ouvertures pas finies
				uint32 mSlots = 0u;	   ///< clients ouverts, et ceux dont la fermeture n'est pas finie
				uint32 mOpen = 0u;

				NkVector<uint8> mBuffer;
				NkVector<NkWebSocketEvent> mEvents;
				usize mFirst = 0u;
				usize mPendingBytes = 0u;

				uint64 mRefusal[static_cast<usize>(NkWebSocketRefusal::NK_WebSocketRefusal_Count)] = {};
				uint64 mLogWindow = 0u;
				uint32 mLogLines = 0u;
				uint32 mSuppressedLines = 0u;
		};

	} // namespace net
} // namespace nkentseu

#endif // __NKENTSEU_NETWORK_NKWEBSOCKETHOST_H__
