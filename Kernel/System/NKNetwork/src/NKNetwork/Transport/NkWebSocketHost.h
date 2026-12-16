// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// NkWebSocketHost.h
// =============================================================================
// Description :
//   Un serveur WebSocket (RFC 6455) à PLUSIEURS clients, pour un jeu, un outil
//   ou toute application : Unkeny, Noge, ou un simple programme console.
//
//     NkWebSocketHost serveur;
//     if (!serveur.Start(7777)) { ... serveur.LastError() ... }
//     while (tourne) {
//         serveur.Poll();                              // à chaque tour de boucle
//         NkWebSocketEvent e;
//         while (serveur.NextEvent(e)) {
//             if (e.kind == NkWebSocketEventKind::NK_WebSocketEventKind_Message) {
//                 serveur.SendText(e.client, "reçu");
//             }
//         }
//     }
//     serveur.Stop();                                  // prévient les clients
//
// Caractéristiques :
//   - UN SEUL FIL, sans attente : Poll() lit et écrit ce qui est prêt, et rend la
//     main. Aucun verrou, aucun rappel : le programme vide les événements quand
//     il veut. Toutes les méthodes s'appellent du même fil.
//   - CETTE MACHINE SEULEMENT par défaut : Start(port) écoute 127.0.0.1. Écouter
//     le réseau se demande, avec une NkAddress écrite par l'appelant.
//   - SÛR PAR DÉFAUT. Chaque borne de NkWebSocketLimits est posée sans rien
//     demander ; chaque refus est compté (Refusals) et écrit au journal avec sa
//     raison, JAMAIS avec ce que le client a envoyé.
//   - Une page web ne peut pas s'y connecter sans permission : un navigateur
//     écrit son adresse dans « Origin », et toute origine est refusée tant
//     qu'AllowOrigin ne l'admet pas. Sinon, n'importe quel site ouvert dans un
//     navigateur parlerait aux serveurs de cette machine.
//   - PAS DE CHIFFREMENT ici (ws://, pas wss://). Le journal le dit quand
//     l'écoute sort de cette machine.
//
// À côté : NkWebSocketServer, plus ancien, ne tient qu'UN client ; c'est le pont
// de NKCode avec les outils de cette machine. Le client : NkWebSocketClient.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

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

		/// Les bornes du serveur. Aucune ne vaut « sans limite » : Start refuse un zéro, et dit lequel.
		struct NkWebSocketLimits {
				/// Les clients connectés au plus. Le suivant reçoit « 503 » et s'en va.
				uint32 maxClients = 64u;
				/// Les connexions dont l'ouverture n'est pas finie, au plus ; les autres attendent leur tour dans le système.
				uint32 maxOpening = 32u;
				/// Le temps donné pour finir l'ouverture, en millisecondes.
				uint32 openingMs = 5000u;
				/// Le plus long message admis, tous ses morceaux réunis. Au-delà : coupé dès l'annonce de la longueur.
				uint32 maxMessageBytes = 65536u;
				/// Les messages (et les pings) qu'un client peut envoyer par seconde. Au-delà, ils sont refusés ; s'il insiste,
				/// il est coupé.
				uint32 messagesPerSecond = 60u;
				/// Les octets qu'un client peut envoyer par seconde. Au-delà, le serveur ne les LIT pas encore : rien n'est perdu,
				/// c'est l'envoi du client qui ralentit.
				uint32 bytesPerSecond = 65536u;
				/// Ce qui attend d'être envoyé à un client, au plus. Un client trop lent est coupé : il ne remplit pas la mémoire.
				uint32 maxSendQueueBytes = 1048576u;
				/// Sans aucune nouvelle d'un client pendant ce temps, le serveur lui envoie un ping...
				uint32 pingAfterMs = 15000u;
				/// ... et le coupe si rien ne revient dans ce délai.
				uint32 pongWaitMs = 15000u;
				/// Le temps laissé à un client pour répondre à une fermeture.
				uint32 closingMs = 2000u;
		};

		/// Pourquoi le serveur a refusé quelque chose.
		enum class NkWebSocketRefusal : uint8 {
			NK_WebSocketRefusal_Bad_Opening = 0,  ///< ce n'est pas une ouverture WebSocket
			NK_WebSocketRefusal_Slow_Opening,	  ///< l'ouverture n'a pas fini à temps
			NK_WebSocketRefusal_Header,			  ///< l'en-tête exigé (RequireHeader) manque ou est faux
			NK_WebSocketRefusal_Origin,			  ///< une page web que personne n'a admise (AllowOrigin)
			NK_WebSocketRefusal_Full,			  ///< le serveur est complet
			NK_WebSocketRefusal_Bad_Frame,		  ///< trame non masquée ou mal formée
			NK_WebSocketRefusal_Message_Too_Long, ///< message plus long que maxMessageBytes
			NK_WebSocketRefusal_Invalid_Text,	  ///< texte qui n'est pas de l'UTF-8
			NK_WebSocketRefusal_Too_Many_Messages, ///< message au-delà de messagesPerSecond (le client reste)
			NK_WebSocketRefusal_Flood,			  ///< client coupé : il envoyait beaucoup trop de messages
			NK_WebSocketRefusal_Slow_Client,	  ///< client coupé : il ne lit pas ce qu'on lui envoie
			NK_WebSocketRefusal_Silent_Client,	  ///< client coupé : muet, même au ping
			NK_WebSocketRefusal_Count
		};

		class NKENTSEU_NETWORK_CLASS_EXPORT NkWebSocketHost {
			public:
				NkWebSocketHost() = default;
				~NkWebSocketHost() noexcept;
				NkWebSocketHost(const NkWebSocketHost &) = delete;
				NkWebSocketHost &operator=(const NkWebSocketHost &) = delete;

				// ── Avant Start ──

				/// Accepte ce sous-protocole (« Sec-WebSocket-Protocol ») quand un client le demande.
				void AcceptProtocol(const char *nom);
				/// Exige cet en-tête, à cette valeur exacte, dans l'ouverture (un jeton). Sinon « 401 ». Un nom vide retire l'exigence.
				void RequireHeader(const char *nom, const NkString &valeur);
				/// Admet les pages web de cette origine (« https://exemple.com »). « * » : toutes, un choix à peser.
				void AllowOrigin(const char *origine);

				// ── Écouter ──

				/// Écoute 127.0.0.1 (cette machine seulement). Port 0 : le système en choisit un, Port() le rend.
				bool Start(uint16 port, const NkWebSocketLimits &bornes = NkWebSocketLimits());
				/// @brief Écoute `adresse`. 0.0.0.0 ouvre le serveur à tout le réseau, sans chiffrement : le journal prévient.
				/// @return false : LastError() dit pourquoi (port déjà pris, adresse absente de cette machine, borne à zéro).
				bool Start(const NkAddress &adresse, const NkWebSocketLimits &bornes = NkWebSocketLimits());
				/// @brief Prévient chaque client (code 1001), attend leur réponse `attenteMs` au plus, puis ferme tout.
				/// Les événements déjà arrivés, et une fermeture par client, restent à lire par NextEvent.
				void Stop(uint32 attenteMs = 1000u);

				bool IsRunning() const noexcept {
					return mEnMarche;
				}
				/// L'adresse réellement écoutée, port attribué compris.
				const NkAddress &Address() const noexcept {
					return mAdresse;
				}
				uint16 Port() const noexcept {
					return mEnMarche ? mAdresse.Port() : static_cast<uint16>(0u);
				}
				const NkString &LastError() const noexcept {
					return mErreur;
				}

				// ── À chaque tour de boucle ──

				/// Accepte, lit, écrit ce qui est prêt, et rend la main.
				void Poll();
				/// La même chose, avec l'heure de l'appelant, en millisecondes : elle ne recule jamais. Pour un banc, ou un programme
				/// qui a son horloge. Ne pas mélanger les deux.
				void PollAt(uint64 maintenantMs);
				/// @brief Prend l'événement suivant. Le serveur cesse de lire ses clients si personne ne les prend.
				bool NextEvent(NkWebSocketEvent &evenement);

				// ── Parler aux clients ──

				/// @return false : ce client n'est plus là, le texte n'est pas de l'UTF-8, ou le client, trop lent, vient d'être coupé.
				bool SendText(uint32 client, const NkString &texte);
				bool SendBinary(uint32 client, const void *octets, usize taille);
				/// @return Le nombre de clients servis. @param sauf Un client à passer (0 : aucun).
				uint32 BroadcastText(const NkString &texte, uint32 sauf = 0u);
				/// Ferme proprement. Plus aucun message de ce client ; son événement Closed vient au prochain NextEvent.
				void Disconnect(uint32 client, uint16 code = 1000u, const NkString &phrase = NkString());

				// ── Regarder ──

				uint32 ClientCount() const noexcept {
					return mOuverts;
				}
				bool IsConnected(uint32 client) const noexcept;
				NkAddress ClientAddress(uint32 client) const noexcept;
				/// Les octets qui attendent d'être envoyés à ce client.
				usize SendQueueBytes(uint32 client) const noexcept;
				const NkWebSocketLimits &Limits() const noexcept {
					return mBornes;
				}
				/// Les refus depuis Start, par raison.
				uint64 Refusals(NkWebSocketRefusal raison) const noexcept;
				uint64 RefusalCount() const noexcept;
				/// La raison en clair (« trop de clients »).
				static const char *RefusalText(NkWebSocketRefusal raison) noexcept;

			private:
				struct NkLien;

				void Accepter();
				void Servir(NkLien &lien);
				void Lire(NkLien &lien);
				void LireOuverture(NkLien &lien, const uint8 *octets, usize taille);
				void LireTrames(NkLien &lien, const uint8 *octets, usize taille);
				void Ouvrir(NkLien &lien, const NkString &requete);
				void RecevoirMessage(NkLien &lien);
				bool JetonDeMessage(NkLien &lien);
				void Recharger(NkLien &lien);
				void Delais(NkLien &lien);
				bool Envoyer(NkLien &lien, NkWebSocketOpcode code, const void *octets, usize taille);
				void Vider(NkLien &lien);
				void RefuserOuverture(NkLien &lien, NkWebSocketRefusal raison, const char *reponse);
				void RefuserClient(NkLien &lien, NkWebSocketRefusal raison, uint16 code, const char *detail);
				void Compter(const NkLien &lien, NkWebSocketRefusal raison, const char *detail);
				void Fermer(NkLien &lien, uint16 code, const NkString &phrase, const NkString &raison);
				void Annoncer(NkLien &lien, uint16 code, const NkString &raison, const NkString &recu);
				void Couper(NkLien &lien, const char *raison);
				void Balayer();
				NkLien *Trouver(uint32 client) const noexcept;
				NkLien *TrouverOuvert(uint32 client) const noexcept;
				void Pousser(NkWebSocketEvent &&evenement);
				usize EnAttente() const noexcept {
					return mEvenements.Size() - mPremier;
				}

				NkSocket mEcoute;
				NkAddress mAdresse;
				NkWebSocketLimits mBornes;
				NkString mErreur;
				bool mEnMarche = false;
				bool mArret = false;

				NkString mProtocole;
				NkString mEnTete;
				NkString mValeurEnTete;
				NkVector<NkString> mOrigines;

				NkChrono mHorloge;
				uint64 mMaintenant = 0u;

				/// Rangés par numéro croissant : un numéro se retrouve par moitiés.
				NkVector<NkLien *> mLiens;
				uint32 mDernierNumero = 0u;
				uint32 mOuvertures = 0u; ///< ouvertures pas finies
				uint32 mPlaces = 0u;	 ///< clients ouverts, et ceux dont la fermeture n'est pas finie
				uint32 mOuverts = 0u;

				NkVector<uint8> mTampon;
				NkVector<NkWebSocketEvent> mEvenements;
				usize mPremier = 0u;
				usize mOctetsEnAttente = 0u;

				uint64 mRefus[static_cast<usize>(NkWebSocketRefusal::NK_WebSocketRefusal_Count)] = {};
				uint64 mFenetreJournal = 0u;
				uint32 mLignesJournal = 0u;
				uint32 mLignesTues = 0u;
		};

	} // namespace net
} // namespace nkentseu

#endif // __NKENTSEU_NETWORK_NKWEBSOCKETHOST_H__
