/**
 * @file NkWebSocketProtocol.h
 * @brief Ce que le serveur (NkWebSocketHost) et le client (NkWebSocketClient) ont en
 *        commun : les événements qu'un programme reçoit, et la RFC 6455 elle-même.
 * @details Caractéristiques :
 *          - UN SEUL MODÈLE des deux côtés : on appelle Poll(), puis on vide
 *            NextEvent() : ouvert, message, fermé.
 *          - Lecture STRICTE et sans attente : les octets arrivent en morceaux de
 *            n'importe quelle taille, une trame trop longue est refusée dès son en-tête,
 *            avant que sa charge n'entre en mémoire.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NETWORK_NKWEBSOCKETPROTOCOL_H__
#define __NKENTSEU_NETWORK_NKWEBSOCKETPROTOCOL_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKNetwork/NkNetworkApi.h"

namespace nkentseu {
	namespace net {

		// ── Ce qu'un programme reçoit ──

		/**
		 * @enum NkWebSocketEventKind
		 * @brief Genre d'evenement remonte par un client ou un hote WebSocket.
		 */
		enum class NkWebSocketEventKind : uint8 {
			NK_WebSocketEventKind_Opened = 0, ///< la connexion est prête : on peut envoyer
			NK_WebSocketEventKind_Message,	  ///< un message entier, dans `data`
			NK_WebSocketEventKind_Closed	  ///< c'est fini pour cette connexion ; plus aucun événement d'elle
		};

		/**
		 * @struct NkWebSocketEvent
		 * @brief Un evenement WebSocket : genre, client concerne, message ou code de fermeture.
		 */
		struct NkWebSocketEvent {
				/// @brief Le genre de l'événement (voir NkWebSocketEventKind).
				NkWebSocketEventKind kind = NkWebSocketEventKind::NK_WebSocketEventKind_Message;
				/// @brief Chez le serveur : le numéro du client (jamais 0, jamais réutilisé). Chez le client : 0.
				uint32 client = 0u;
				/// @brief Message : vrai si l'autre bout l'a envoyé en binaire. Faux : du texte, UTF-8 vérifié.
				bool binary = false;
				/// @brief Message : les octets reçus. Closed : la phrase que l'autre bout a jointe à sa fermeture, souvent
				/// vide. Dans les deux cas, du contenu REÇU : à ne pas croire, à ne pas recopier dans un journal.
				NkString data;
				/// @brief Closed : le code de la RFC 6455 (1000 normal, 1001 le serveur s'arrête, 1006 coupé sans adieu...).
				uint16 code = 0u;
				/// @brief Closed : la raison, dite par NOTRE bout, en clair. Elle peut aller dans un journal.
				NkString reason;
		};

		/**
		 * @enum NkWebSocketCloseCode
		 * @brief Les codes de fermeture de la RFC 6455, § 7.4.1.
		 */
		enum class NkWebSocketCloseCode : uint16 {
			/// @brief Fermeture normale : le but de la connexion est atteint.
			NK_WebSocketCloseCode_Normal = 1000,
			/// @brief Un bout s'en va (serveur qui s'arrête, page quittée).
			NK_WebSocketCloseCode_Going_Away = 1001,
			/// @brief Erreur de protocole de l'autre bout.
			NK_WebSocketCloseCode_Protocol_Error = 1002,
			/// @brief Aucun code reçu dans la trame de fermeture ; ne s'envoie jamais.
			NK_WebSocketCloseCode_No_Status = 1005,
			/// @brief Connexion coupée sans trame de fermeture ; ne s'envoie jamais.
			NK_WebSocketCloseCode_Abnormal = 1006,
			/// @brief Données incohérentes avec le type du message (texte qui n'est pas de l'UTF-8).
			NK_WebSocketCloseCode_Invalid_Text = 1007,
			/// @brief Message contraire à la politique du bout qui ferme.
			NK_WebSocketCloseCode_Policy = 1008,
			/// @brief Message trop grand pour être traité.
			NK_WebSocketCloseCode_Too_Big = 1009
		};

		// ── Les trames : pour NKNetwork et ses bancs ──

		/**
		 * @enum NkWebSocketOpcode
		 * @brief Code d'operation d'une trame WebSocket (RFC 6455, section 5.2).
		 */
		enum class NkWebSocketOpcode : uint8 {
			/// @brief Suite d'un message découpé en plusieurs trames.
			NK_WebSocketOpcode_Continuation = 0x0,
			/// @brief Trame de texte (UTF-8).
			NK_WebSocketOpcode_Text = 0x1,
			/// @brief Trame binaire.
			NK_WebSocketOpcode_Binary = 0x2,
			/// @brief Trame de fermeture (code, puis phrase).
			NK_WebSocketOpcode_Close = 0x8,
			/// @brief Ping : l'autre bout doit répondre par un pong.
			NK_WebSocketOpcode_Ping = 0x9,
			/// @brief Pong : la réponse à un ping.
			NK_WebSocketOpcode_Pong = 0xA
		};

		/**
		 * @fn NkWebSocketAppendFrame
		 * @brief Ajoute une trame entière à `output`.
		 * @param mask Quatre octets tirés au hasard (un client doit masquer), ou nullptr (un serveur ne masque
		 * jamais).
		 * @param output recoit les octets ajoutes
		 * @param code le code (RFC 6455)
		 * @param data les octets a envoyer
		 * @param size le nombre d'octets
		 */
		NKENTSEU_NETWORK_API void NkWebSocketAppendFrame(NkVector<uint8> &output, NkWebSocketOpcode code,
														 const void *data, usize size, const uint8 *mask);

		/**
		 * @fn NkWebSocketClosePayload
		 * @brief La charge d'une trame de fermeture : le code, puis la phrase, coupée à 123 octets sans trancher un
		 * caractère.
		 * @param code le code (RFC 6455)
		 * @param phrase la phrase de fermeture
		 * @param output recoit les octets ajoutes
		 */
		NKENTSEU_NETWORK_API void NkWebSocketClosePayload(uint16 code, const NkString &phrase, NkVector<uint8> &output);

		/**
		 * @fn NkWebSocketTextIsValid
		 * @brief Vrai si ce texte est de l'UTF-8 juste (ni suite tronquée, ni forme trop longue, ni demi-caractère
		 * UTF-16).
		 * @param text le texte du message
		 * @return vrai si le texte est de l'UTF-8 valide
		 */
		NKENTSEU_NETWORK_API bool NkWebSocketTextIsValid(const NkString &text);

		/**
		 * @fn NkWebSocketAcceptKey
		 * @brief La réponse attendue à une clé d'ouverture : base64(SHA-1(clé + GUID)), RFC 6455 § 4.2.2.
		 * @param key la cle Sec-WebSocket-Key du client
		 * @return la valeur de Sec-WebSocket-Accept
		 */
		NKENTSEU_NETWORK_API NkString NkWebSocketAcceptKey(const NkString &key);

		/**
		 * @fn NkHttpHeaderValue
		 * @brief La valeur d'un en-tête HTTP, sans tenir compte de la casse du nom. Vide s'il est absent.
		 * @param howMany Reçoit, s'il est donné, le nombre de fois où l'en-tête est écrit.
		 * @param request le texte de la requete HTTP
		 * @param name le nom de l'en-tete, du protocole ou de l'interface
		 * @return la valeur de l'en-tete, vide s'il est absent
		 */
		NKENTSEU_NETWORK_API NkString NkHttpHeaderValue(const NkString &request, const char *name,
														uint32 *howMany = nullptr);

		/**
		 * @fn NkHttpListContains
		 * @brief Vrai si `mot` est dans cette liste séparée par des virgules, sans tenir compte de la casse.
		 * @param liste la liste separee par des virgules
		 * @param mot le mot cherche
		 * @return vrai si le mot est dans la liste, sans tenir compte de la casse
		 */
		NKENTSEU_NETWORK_API bool NkHttpListContains(const NkString &liste, const char *mot);

		/**
		 * @enum NkWebSocketReadResult
		 * @brief Resultat d'un appel a NkWebSocketReader::Read.
		 */
		enum class NkWebSocketReadResult : uint8 {
			NK_WebSocketReadResult_Need_More = 0, ///< tout est lu, rien n'est encore complet
			NK_WebSocketReadResult_Message,		  ///< un message entier : Message(), Binary()
			NK_WebSocketReadResult_Ping,		  ///< Control() est à renvoyer dans un pong
			NK_WebSocketReadResult_Pong,		  ///< un pong est reçu, réponse à un ping
			NK_WebSocketReadResult_Close,  ///< CloseCode(), CloseText()
			NK_WebSocketReadResult_Refused ///< faute de l'autre bout : RefusalCode(), RefusalText(). Ne plus rien lire.
		};

		/**
		 * @class NkWebSocketReader
		 * @brief Lit un flux de trames, octet par octet s'il le faut. N'a jamais en mémoire plus qu'un message admis.
		 */
		class NKENTSEU_NETWORK_CLASS_EXPORT NkWebSocketReader {
			public:
				/**
				 * @fn Reset
				 * @brief @param masked_frames Vrai chez le serveur, faux chez le client (RFC 6455 § 5.1).
				 * @param bytesMax Le plus long message admis, tous ses morceaux réunis.
				 */
				void Reset(bool masked_frames, uint32 bytesMax);

				/**
				 * @fn Read
				 * @brief Lit jusqu'au premier événement. @return Le nombre d'octets pris ; rappeler avec le reste.
				 * @param bytes les octets
				 * @param size le nombre d'octets
				 * @param result recoit le resultat de la lecture
				 */
				usize Read(const uint8 *bytes, usize size, NkWebSocketReadResult &result);

				/**
				 * @fn Binary
				 * @brief Dit si le dernier message complet etait binaire.
				 * @return vrai pour un message binaire
				 */
				bool Binary() const noexcept {
					return mMessageCode == static_cast<uint8>(NkWebSocketOpcode::NK_WebSocketOpcode_Binary);
				}

				/**
				 * @fn Message
				 * @brief Le message lu. L'appelant peut le prendre (NkMove) : la lecture suivante en commence un neuf.
				 * @return le message complet, a vider apres lecture
				 */
				NkString &Message() noexcept {
					return mMessage;
				}

				/**
				 * @fn Control
				 * @brief Rend les octets de la derniere trame de controle.
				 * @return le pointeur sur les octets, valable jusqu'au prochain Read
				 */
				const uint8 *Control() const noexcept {
					return mControl;
				}

				/**
				 * @fn ControlSize
				 * @brief Rend la taille de la derniere trame de controle.
				 * @return la taille en octets
				 */
				uint32 ControlSize() const noexcept {
					return mControlSize;
				}

				/**
				 * @fn CloseCode
				 * @brief Rend le code de fermeture recu.
				 * @return le code, 1005 s'il n'y en avait pas
				 */
				uint16 CloseCode() const noexcept {
					return mCloseCode;
				}

				/**
				 * @fn CloseText
				 * @brief Rend la phrase de fermeture recue.
				 * @return la phrase de fermeture
				 */
				const NkString &CloseText() const noexcept {
					return mCloseText;
				}

				/**
				 * @fn RefusalCode
				 * @brief Rend le code de refus a repondre au pair.
				 * @return le code HTTP du refus
				 */
				uint16 RefusalCode() const noexcept {
					return mRefusalCode;
				}

				/**
				 * @fn RefusalText
				 * @brief Rend la phrase du refus.
				 * @return la phrase du refus
				 */
				const char *RefusalText() const noexcept {
					return mRefusalText;
				}

			private:
				bool ReadHeader();
				NkWebSocketReadResult FinishFrame();
				NkWebSocketReadResult FinishClose();
				bool Refuse(NkWebSocketCloseCode code, const char *phrase);

				bool mMasked = true;
				uint32 mMaxBytes = 0u;

				// La trame en cours.
				uint8 mHeader[14] = {};
				uint32 mHeaderSize = 0u;
				uint32 mHeaderNeeded = 2u;
				bool mInPayload = false;
				uint8 mCode = 0u;
				bool mFinal = false;
				uint8 mMask[4] = {};
				uint64 mPayloadSize = 0u;
				uint64 mPayloadRead = 0u;

				// Le message en cours : 0 = aucun, sinon le code de sa première trame.
				uint8 mMessageCode = 0u;
				bool mMessageOpen = false;
				NkString mMessage;

				uint8 mControl[125] = {};
				uint32 mControlSize = 0u;

				uint16 mCloseCode = 0u;
				NkString mCloseText;
				uint16 mRefusalCode = 0u;
				const char *mRefusalText = "";
		};

	} // namespace net
} // namespace nkentseu

#endif // __NKENTSEU_NETWORK_NKWEBSOCKETPROTOCOL_H__
