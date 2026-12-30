/**
 * @file NkWebSocketServer.h
 * @brief Serveur WebSocket (RFC 6455) minimal et sans dependance externe.
 * @details NKNetwork savait deja faire du TCP serveur (NkSocket : Listen/Accept) et
 *          mentionnait WebSocket dans sa feuille de route, sans l'implementer — hors
 *          WebAssembly, ou c'est le NAVIGATEUR qui le fournit (emscripten/websocket.h).
 *          Cette brique comble ce manque cote natif.
 *
 *          Perimetre VOLONTAIREMENT restreint a ce qu'un IDE local echange :
 *            - poignee de main HTTP « Upgrade » (Sec-WebSocket-Key -> Accept) ;
 *            - trames TEXTE, ping/pong, close ;
 *            - un seul client a la fois, en boucle non bloquante.
 *          (16/12/2026) Plusieurs clients, des bornes et un client natif : NkWebSocketHost.h et NkWebSocketClient.h, a cote.
 *          Pas de TLS, pas de compression, pas de multiplexage : sur une boucle locale,
 *          ils n'apportent rien et chacun serait une source de bugs supplementaire.
 *
 *          La poignee de main REUTILISE la cryptographie du moteur (NkHashSHA1 et
 *          NkBase64) : il n'y a aucune raison de reecrire SHA-1, et une deuxieme
 *          implementation serait une deuxieme chose a maintenir juste.
 *
 *          Usage :
 *              NkWebSocketServer ws;
 *              ws.Start(0);                       // 0 = port libre choisi par l'OS
 *              ws.Poll();                         // a appeler regulierement
 *              if (ws.HasClient()) ws.SendText("{...}");
 *              NkString msg;
 *              while (ws.PopMessage(msg)) { ... } // messages recus depuis le dernier Poll
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKNETWORK_NKWEBSOCKETSERVER_H__
#define __NKENTSEU_NKNETWORK_NKWEBSOCKETSERVER_H__
#include "NKNetwork/Transport/NkSocket.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace net {

		using namespace nkentseu;

		/**
		 * @class NkWebSocketServer
		 * @brief Serveur WebSocket a un seul client, pour un pont local entre deux programmes.
		 */
		class NKENTSEU_NETWORK_CLASS_EXPORT NkWebSocketServer {
			public:
				/// @brief Construit un serveur arrêté ; Start() ouvre l'écoute.
				NkWebSocketServer() noexcept = default;
				/// @brief Détruit le serveur ; appelle Stop() (ferme l'écoute et le client).
				~NkWebSocketServer() noexcept;

				/// @brief Copie supprimée : le serveur possède ses sockets.
				NkWebSocketServer(const NkWebSocketServer &) = delete;
				/// @brief Affectation par copie supprimée, pour la même raison.
				NkWebSocketServer &operator=(const NkWebSocketServer &) = delete;

				// Ecoute sur 127.0.0.1:port. `port` = 0 -> l'OS en choisit un libre,
				// recuperable par Port(). Volontairement LOOPBACK : ce canal expose
				// l'etat de l'editeur, il n'a rien a faire sur le reseau.
				/**
				 * @fn Start
				 * @brief Ouvre l'ecoute.
				 * @param port le port ; 0 laisse le systeme choisir
				 * @return vrai si l'ecoute est ouverte
				 */
				bool Start(uint16 port = 0) noexcept;
				/**
				 * @fn Stop
				 * @brief Ferme l'ecoute et le client.
				 */
				void Stop() noexcept;

				/**
				 * @fn IsRunning
				 * @brief Dit si le serveur ecoute.
				 * @return vrai si l'ecoute est active
				 */
				bool IsRunning() const noexcept {
					return mRunning;
				}

				// Port REELLEMENT attribue (utile quand on a demande 0).
				/**
				 * @fn Port
				 * @brief Rend le port d'ecoute reel.
				 * @return le port, 0 si l'ecoute est fermee
				 */
				uint16 Port() const noexcept {
					return mPort;
				}

				/**
				 * @fn HasClient
				 * @brief Dit si un client est connecte.
				 * @return vrai si un client est connecte
				 */
				bool HasClient() const noexcept {
					return mHasClient && mHandshakeDone;
				}

				// Avance l'etat : accepte un client, lit ce qui est disponible, repond
				// aux ping. Ne bloque jamais. A appeler a chaque frame.
				/**
				 * @fn Poll
				 * @brief Fait avancer l'accept, les lectures et les ecritures ; a appeler souvent, sans attendre.
				 */
				void Poll() noexcept;

				// Envoie une trame TEXTE. false si aucun client connecte.
				/**
				 * @fn SendText
				 * @brief Envoie un message texte au client.
				 * @param payload le texte du message
				 * @return vrai si le message est mis en file
				 */
				bool SendText(const NkString &payload) noexcept;

				// Depile un message recu. false quand il n'y en a plus.
				/**
				 * @fn PopMessage
				 * @brief Retire le plus ancien message recu.
				 * @param out recoit le resultat
				 * @return vrai si un message a ete rendu
				 */
				bool PopMessage(NkString &out) noexcept;

				// Chemin d'un en-tete HTTP de la requete d'ouverture (ex. « Authorization »).
				// Vide si absent. Sert a verifier un jeton d'authentification.
				/**
				 * @fn RequestHeader
				 * @brief Rend la valeur d'un en-tete de la requete d'ouverture.
				 * @param name le nom de l'en-tete, du protocole ou de l'interface
				 * @return la valeur de l'en-tete, vide s'il est absent
				 */
				NkString RequestHeader(const char *name) const noexcept;

				// (22/10) EXIGER un en-tete de la requete d'ouverture, a cette valeur EXACTE (le nom ne
				// tient pas compte de la casse, comme en HTTP). FACULTATIF : tant que personne ne l'appelle,
				// rien ne change. Un client qui ne le porte pas, ou pas a la bonne valeur, recoit
				// « HTTP/1.1 401 Unauthorized » puis la fermeture, et ne devient jamais LE client : la place
				// reste libre pour celui qui a le jeton. Usage : le pont IDE de NKCode, jeton de Claude Code
				// (en-tete « x-claude-code-ide-authorization »). Un nom vide retire l'exigence.
				/**
				 * @fn RequireHeader
				 * @brief Exige un en-tete de la requete d'ouverture ; sinon le client est refuse (401).
				 * @param name le nom de l'en-tete, du protocole ou de l'interface
				 * @param value la valeur exigee
				 */
				void RequireHeader(const char *name, const NkString &value) noexcept;

				// Combien de clients ont ete refuses par RequireHeader depuis Start (bancs, journal).
				/**
				 * @fn AuthenticationRefusal
				 * @brief Rend le nombre de clients refuses faute de l'en-tete exige.
				 * @return le nombre de refus
				 */
				uint32 AuthenticationRefusal() const noexcept {
					return mAuthRefusal;
				}

				// (22/10) ACCEPTER UN SOUS-PROTOCOLE (RFC 6455 §4.2.2) : quand le client en demande une liste
				// (« Sec-WebSocket-Protocol: mcp »), le serveur doit en RENVOYER un, sinon le client refuse la
				// connexion. Le CLI de Claude Code ouvre son pont IDE avec `protocols:["mcp"]` : sans cette reponse,
				// « Failed to connect to NKCode » (retour de Rodolf, 22/10, claude 2.1.306). FACULTATIF : tant que
				// personne ne l'appelle, la poignee de main reste celle d'avant. Un nom vide retire l'acceptation.
				/**
				 * @fn AcceptSubprotocol
				 * @brief Accepte un sous-protocole que le client peut demander.
				 * @param name le nom de l'en-tete, du protocole ou de l'interface
				 */
				void AcceptSubprotocol(const char *name) noexcept;

				// Le sous-protocole retenu pour le client courant (vide : aucun).
				/**
				 * @fn Subprotocol
				 * @brief Rend le sous-protocole retenu pour le client courant.
				 * @return le nom retenu, vide si aucun
				 */
				const NkString &Subprotocol() const noexcept {
					return mProtocolKept;
				}

			private:
				bool AcceptPending() noexcept;
				bool TryHandshake() noexcept; // consomme mRxRaw jusqu'a la fin des en-tetes
				void DecodeFrames() noexcept; // consomme mRxRaw -> mMessages
				bool SendFrame(uint8 opcode, const uint8 *data, usize len) noexcept;

				NkSocket mListen;
				NkSocket mClient;
				bool mRunning = false;
				bool mHasClient = false;
				bool mHandshakeDone = false;
				uint16 mPort = 0;

				NkVector<uint8> mRxRaw;		  // octets bruts recus, pas encore interpretes
				NkVector<uint8> mFragment;	  // message en cours (trames fragmentees)
				NkVector<NkString> mMessages; // messages complets, prets a etre depiles
				NkString mHandshakeRequest;	  // requete HTTP d'ouverture (pour RequestHeader)
				NkString mRequiredHeader;	  // (22/10) vide : aucune exigence (le comportement d'avant)
				NkString mRequiredValue;
				uint32 mAuthRefusal = 0;
				NkString mProtocolAccepted; // (22/10) vide : aucun sous-protocole renvoye (le comportement d'avant)
				NkString mProtocolKept;
		};

	} // namespace net
} // namespace nkentseu

#endif // __NKENTSEU_NKNETWORK_NKWEBSOCKETSERVER_H__
