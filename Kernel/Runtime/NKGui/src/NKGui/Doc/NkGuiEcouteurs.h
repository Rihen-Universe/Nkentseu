// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once
// -----------------------------------------------------------------------------
// @File    NkGuiEcouteurs.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiEcouteurs.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La table des écouteurs : un widget qui reçoit un événement l'expose au document.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-evenements.md
 * @ingroup NKGui
 */

#ifndef __NKENTSEU_NKGUI_DOC_NKGUIECOUTEURS_H__
#define __NKENTSEU_NKGUI_DOC_NKGUIECOUTEURS_H__

#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKGui/Core/NkGuiInput.h"	   // NkGuiKey
#include "NKGui/Core/NkGuiTypes.h"	   // NkVec2, NkRect
#include "NKGui/Doc/NkGuiEvenements.h" // LE vocabulaire : NkGuiEvent

namespace nkentseu {
	namespace nkgui {

		/**
		 * @struct NkGuiEvtDetail
		 * @brief La charge d'un evenement remis a un ecouteur.
		 *
		 * ⚠️ DEUX POSITIONS, ET CE N'EST PAS UNE COMMODITE. `ecran` est en pixels de
		 *    fenetre ; `local` est relatif au coin de la zone. Un ecouteur qui n'a que
		 *    l'ecran doit soustraire le rectangle lui-meme -- donc chaque ecouteur
		 *    refait le meme calcul, et celui qui le fait mal se trompe en silence. Le
		 *    monteur connait le rectangle : il soustrait UNE FOIS.
		 *
		 * ⚠️ IL N'Y A PAS DE COORDONNEE MONDE, ET C'EST DELIBERE. Le monde appartient a
		 *    l'ECOUTEUR : sa transformation est a lui (pan, zoom -- et pour un viewport
		 *    3D une camera qui n'a rien d'affine). Le format ne peut pas la connaitre
		 *    sans se mettre a decrire des scenes, ce qu'il refuse de faire. `local` est
		 *    la frontiere juste : le dernier repere que le format possede vraiment.
		 */
		struct NkGuiEvtDetail {
				NkGuiEvent type = NkGuiEvent::NK_GuiEvent_None; ///< LE vocabulaire du 26/09
				NkString zone; ///< l'identifiant du widget qui expose -- la cle de routage
				NkVec2 screen{0.f, 0.f};
				NkVec2 local{0.f, 0.f};
				NkRect rect{0.f, 0.f, 0.f, 0.f}; ///< la zone, telle que le montage l'a posee
				/// Bouge : le deplacement depuis l'image d'avant.
				/// Wheel : (wheelH, wheel) -- l'horizontale en x, la verticale en y.
				NkVec2 delta{0.f, 0.f};
				int32 button = -1;						  ///< 0=gauche 1=droit 2=milieu ; -1 = aucun
				NkGuiKey key = NkGuiKey::NK_GuiKey_Count; ///< `Count` = aucune
				uint32 codePoint = 0;					  ///< saisie de texte, pas une touche
				bool ctrl = false;
				bool shift = false;
				bool alt = false;
				bool hovered = false; ///< le pointeur est dans la zone a cet instant
				bool focus = false;	  ///< la zone a le focus clavier

				// ═══════════════════════════════════════════════════════════
				//  AJOUTE A LA FIN — Rodolf, 27/09 : « le systeme d'evenements
				//  doit etre complet et toucher meme les custom event gamepad
				//  bref tout. »
				// ═══════════════════════════════════════════════════════════

				/**
				 * @enum Device
				 * @brief De quel appareil vient le pointeur.
				 *
				 * 🔴 C'EST CE CHAMP QUI EVITE DE TRIPLER LE VOCABULAIRE. Souris,
				 *    doigt et stylet emettent les MEMES `PointerDown/Move/Up` ; ce
				 *    qui les distingue se lit ICI, pas dans le nom de l'evenement.
				 *    Sans ca, un document devrait ecrire deux comportements pour un
				 *    seul geste -- donc en oublier un sur mobile, ou personne ne
				 *    teste. `NkPointerEvent.h` existe pour cette raison.
				 */
				enum class Device : uint8 { NK_Device_Unknown = 0, NK_Device_Mouse, NK_Device_Touch, NK_Device_Pen };
				Device pointer = Device::NK_Device_Mouse;
				/// L'identifiant du contact. ⚠️ INDISPENSABLE AU MULTI-TOUCHE : deux
				/// doigts emettent deux suites d'evenements entrelacees, et sans cet
				/// identifiant elles sont indiscernables -- un pincement ressemblerait
				/// a un doigt qui teleporte.
				int32 pointerId = 0;
				/// Pression du stylet, 0..1. Vaut 1 pour une souris (appui franc) et
				/// 0 quand l'appareil n'en rend pas -- jamais « indefini », qui
				/// obligerait chaque lecteur a inventer sa valeur de repli.
				float32 pressure = 1.f;

				/// La manette : son indice (0..n), son bouton, son axe et sa valeur.
				/// `manette` vaut -1 hors des evenements de manette.
				///
				/// ⚠️ LE BOUTON ET L'AXE RESTENT DES ENTIERS ICI, PAS LES ENUMERATIONS
				///    DE NKEvent (`NkGamepadButton`, `NkGamepadAxis`). NKGui ne depend
				///    pas de NKEvent, et l'y faire dependre pour deux enumerations
				///    aurait elargi la coupe du noyau -- la meme lecon que NKImage a
				///    donnee ce soir. L'hote convertit, et c'est une ligne chez lui.
				int32 gamepad = -1;
				int32 gamepadButton = -1;
				int32 gamepadAxis = -1;
				float32 axisValue = 0.f;

				/// Le nom d'un `Custom`.
				///
				/// 🔴 LE FORMAT ROUTE LE FAIT ET LE NOM, PAS LA CHARGE. Ce qu'un
				///    evenement custom transporte appartient a qui l'a defini :
				///    pretendre le typer ici aurait donne un tableau de valeurs
				///    positionnelles, c'est-a-dire « un indice n'est pas un nom » --
				///    la faute exacte que cette structure existe pour eviter.
				///    L'application qui emet et celle qui ecoute partagent deja leur
				///    propre canal ; le format leur dit QUAND et LEQUEL.
				NkString customName;

				/// `Resize` : la nouvelle taille. `Moved` : la nouvelle position.
				NkVec2 size{0.f, 0.f};
		};

		/**
		 * @typedef NkGuiListenerFn
		 * @brief Ce qu'un ecouteur rend : vrai = « je l'ai traite, ne le passe pas plus loin ».
		 *
		 * ⚠️ LA VALEUR DE RETOUR N'EST PAS DECORATIVE. Sans elle, une toile qui prend
		 *    la molette pour zoomer ne pourrait pas empecher le panneau qui la contient
		 *    de defiler en meme temps -- c'est le defaut « la toile defile A TRAVERS le
		 *    menu » que la molette reservee a deja du corriger une famille plus haut
		 *    (`NkGuiInput::ReserverMolette`, 05/09).
		 */
		using NkGuiListenerFn = bool (*)(const NkGuiEvtDetail &, void *);

		/**
		 * @class NkGuiListeners
		 * @brief La table `identifiant -> ecouteur`.
		 */
		class NkGuiListeners {
			public:
				static constexpr uint32 kMax = 64;

				/**
				 * @fn Connect
				 * @brief Branche un ecouteur. Remplace s'il y en avait un ; REFUSE au-dela du
				 * plafond -- et le refus se COMPTE, il ne se tait pas : une table pleine
				 * qui laisse tomber en silence fait chercher le defaut dans le document,
				 * c'est-a-dire au mauvais endroit.
				 * @param name Le nom de la zone écoutée ; nul ou vide : refusé et compté.
				 * @param fn L'écouteur ; nul : refusé et compté.
				 * @param user Donnée passée telle quelle à l'écouteur.
				 * @return Faux si le branchement est refusé (nom vide, écouteur nul, table pleine) ; le refus est
				 *         compté.
				 */
				bool Connect(const char *name, NkGuiListenerFn fn, void *user) noexcept {
					if (!name || !*name || !fn) {
						++rejected;
						return false;
					}
					for (uint32 i = 0; i < mNb; ++i) {
						if (mTable[i].name.Compare(name) == 0) {
							mTable[i].fn = fn;
							mTable[i].user = user;
							++replaced;
							return true;
						}
					}
					if (mNb >= kMax) {
						++rejected;
						lastRejected = NkString(name);
						return false;
					}
					mTable[mNb].name = NkString(name);
					mTable[mNb].fn = fn;
					mTable[mNb].user = user;
					++mNb;
					++branches;
					return true;
				}

				/**
				 * @fn Serve
				 * @brief Remet l'evenement a son destinataire. Rend ce que l'ecouteur a rendu,
				 * et FAUX quand il n'y en a pas -- en retenant le nom demande.
				 * @param e L'événement, avec la zone qui le reçoit.
				 * @return Ce que l'écouteur a rendu ; faux sans écouteur pour cette zone (le nom est retenu).
				 */
				bool Serve(const NkGuiEvtDetail &e) noexcept {
					for (uint32 i = 0; i < mNb; ++i) {
						if (mTable[i].name.Compare(e.zone) != 0)
							continue;
						++served;
						const bool taken = mTable[i].fn(e, mTable[i].user);
						if (taken)
							++handled;
						return taken;
					}
					// 🔴 LE NOM, PAS SEULEMENT LE COMPTE. « un evenement sans
					//    destinataire » ne dit pas LEQUEL ; avec le nom, ca devient
					//    « tu as ecrit toileDesing ». C'est la lecon de
					//    `missingRoots`, du meme mois, et elle a deja fait
					//    gagner une demi-heure.
					++noRecipient;
					lastWithoutRecipient = e.zone;
					return false;
				}

				/**
				 * @fn HasListeners
				 * @brief Indique si au moins un écouteur est branché.
				 * @return Vrai si la table n'est pas vide.
				 */
				bool HasListeners() const noexcept {
					return mNb > 0u;
				}

				/**
				 * @fn WasHovered
				 * @brief La zone etait-elle survolee a l'image PRECEDENTE ?
				 *
				 * 🔴 POURQUOI CET ETAT VIT ICI, ET PAS DANS LA SOURIS. Premiere version :
				 *    `Exposer` comparait la position courante a `NkGuiInput::mousePosPrec`.
				 *    Faux, et mesure le 27/09 -- `NewFrame` fait, dans cet ordre :
				 *
				 *        if (prevPosValid) { mouseDelta = mousePos - mousePosPrev; }
				 *        mousePosPrev = mousePos;          // <- prec devient COURANT
				 *
				 *    donc APRES `NewFrame`, `mousePosPrev` EST `mousePos`. Le champ
				 *    documente « la position de l'image d'avant » ne l'est plus des que
				 *    les widgets tournent : il se consomme dans `NewFrame`. Resultat,
				 *    `Entre` et `Sorti` ne partaient JAMAIS -- trois criteres rouges pour
				 *    une seule cause, et deux d'entre eux n'etaient rouges que par
				 *    ricochet.
				 *
				 *    Et le remede par `mousePos - mouseDelta` aurait encore ete faux sur
				 *    la premiere image : delta vaut zero, donc un pointeur DEJA dans la
				 *    zone n'y serait jamais « entre ».
				 *
				 *    Entrer et sortir sont des transitions de l'etat DU WIDGET, pas une
				 *    propriete de la souris. Cet etat appartient donc a ce qui persiste
				 *    d'une image a l'autre : cette table.
				 * @param name Le nom de la zone.
				 * @return Vrai si la zone était survolée à l'image précédente ; faux pour une zone inconnue.
				 */
				bool WasHovered(const NkString &name) const noexcept {
					for (uint32 i = 0; i < mNb; ++i) {
						if (mTable[i].name.Compare(name) == 0)
							return mTable[i].prevHovered;
					}
					return false;
				}

				/**
				 * @fn SetHover
				 * @brief Retient l'état de survol d'une zone pour l'image suivante (événements Entre et Sorti).
				 * @param name Le nom de la zone ; une zone inconnue est ignorée.
				 * @param inside Vrai si la souris est dans la zone à cette image.
				 */
				void SetHover(const NkString &name, bool inside) noexcept {
					for (uint32 i = 0; i < mNb; ++i) {
						if (mTable[i].name.Compare(name) == 0) {
							mTable[i].prevHovered = inside;
							return;
						}
					}
				}

				/**
				 * @fn Clear
				 * @brief Débranche tous les écouteurs.
				 */
				void Clear() noexcept {
					for (uint32 i = 0; i < mNb; ++i) {
						mTable[i] = Entry();
					}
					mNb = 0;
				}

				/**
				 * @fn ResetCounters
				 * @brief Remet à zéro les comptes servis, traités et sans destinataire, et oublie le dernier nom sans
				 * destinataire.
				 */
				void ResetCounters() noexcept {
					served = handled = noRecipient = 0;
					lastWithoutRecipient = NkString();
				}

				// ── LE RELEVE ────────────────────────────────────────────────
				uint32 branches = 0;
				uint32 replaced = 0;
				uint32 rejected = 0;
				uint32 served = 0;
				uint32 handled = 0; ///< servis dont l'ecouteur a rendu vrai
				uint32 noRecipient = 0;
				NkString lastWithoutRecipient;
				NkString lastRejected;

			private:
				struct Entry {
						NkString name;
						NkGuiListenerFn fn = nullptr;
						void *user = nullptr;
						/// L'etat de survol de l'image precedente. Voir `WasHovered` :
						/// c'est LUI qui rend `PointerEnter`/`PointerLeave` possibles,
						/// et il est ici parce que la table est ce qui survit d'une image
						/// a l'autre.
						bool prevHovered = false;
				};

				Entry mTable[kMax];
				uint32 mNb = 0;
		};

		/**
		 * @fn NkGuiListenersSet
		 * @brief La table POSEE par l'hote -- comme les actions, les zones, les jetons et les
		 * icones. Nulle tant que personne n'en pose, et alors le monteur compte ses
		 * evenements au lieu de les perdre.
		 * @return La table posée par l'hôte, ou nul.
		 */
		NkGuiListeners *NkGuiListenersSet() noexcept;
		/**
		 * @fn NkGuiSetListeners
		 * @brief Pose la table d'écouteurs de l'hôte, lue par le monteur.
		 * @param table La table, possédée par l'hôte ; nul : aucune.
		 */
		void NkGuiSetListeners(NkGuiListeners *table) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_DOC_NKGUIECOUTEURS_H__

// =============================================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
