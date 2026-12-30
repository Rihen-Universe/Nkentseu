/**
 * @file NkGuiInput.h
 * @brief L'état des entrées d'une image (souris, clavier, texte, molette), rempli par le dorsal d'événements.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIINPUT_H__
#define __NKENTSEU_NKGUI_NKGUIINPUT_H__

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"

namespace nkentseu {
	namespace nkgui {

		// Nombre de déclenchements « typematic » (rafale) franchis cette frame,
		// entre les durées d'appui t0 (frame précédente) et t1 (actuelle), pour un
		// délai initial `delay` puis une cadence `rate`. (Façon ImGui.)
		/**
		 * @fn NkGuiCalcTypematic
		 * @brief Compte les déclenchements en rafale (répétition au maintien) franchis pendant cette image.
		 * @param t0 Durée d'appui à l'image précédente, en secondes.
		 * @param t1 Durée d'appui à l'image actuelle, en secondes ; 0 à l'image de l'appui.
		 * @param delay Délai avant la première répétition, en secondes.
		 * @param rate Intervalle entre deux répétitions, en secondes.
		 * @return Le nombre de répétitions franchies entre t0 et t1 ; 0 à l'image de l'appui (traitée par le clic).
		 */
		NKENTSEU_NKGUI_API_INLINE int32 NkGuiCalcTypematic(float32 t0, float32 t1, float32 delay,
														   float32 rate) noexcept {
			if (t1 == 0.f)
				return 0; // frame d'appui : géré par le clic/init
			if (t0 >= t1)
				return 0;
			if (rate <= 0.f)
				return (t0 < delay && t1 >= delay) ? 1 : 0;
			const int32 c0 = (t0 - delay) < 0.f ? -1 : static_cast<int32>((t0 - delay) / rate);
			const int32 c1 = (t1 - delay) < 0.f ? -1 : static_cast<int32>((t1 - delay) / rate);
			return c1 - c0;
		}

		/**
		 * @struct NkGuiInput
		 * @brief L'état d'entrée d'une image (souris, molette, touches, texte, composition), posé par l'application
		 * puis lu par les widgets.
		 * @note L'application écrit l'état brut avant NkGuiContext::BeginFrame, qui appelle NkGuiInput::NewFrame.
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiInput {
				/// @brief Nombre de touches suivies.
				static constexpr int32 KeyCount = static_cast<int32>(NkGuiKey::NK_GuiKey_Count);

				NkVec2 mousePos{0.f, 0.f}; ///< Position de la souris, en pixels.
				/// @brief Le deplacement depuis l'image precedente. DERIVE par `NewFrame`,
				/// jamais pose par l'application : cf. le bloc qui le calcule.
				NkVec2 mouseDelta{0.f, 0.f};
				NkVec2 mousePosPrev{0.f, 0.f}; ///< la position de l'image d'avant
				bool prevPosValid = false;	   ///< faux tant qu'il n'y a pas eu d'image
				bool mouseDown[3] = {};		   ///< 0=gauche 1=droit 2=milieu (brut, posé par l'app)
				bool mousePrev[3] = {}; ///< État des boutons à l'image précédente.
				bool mouseClicked[3] = {}; ///< Boutons pressés à cette image.
				bool mouseReleased[3] = {}; ///< Boutons relâchés à cette image.
				bool mouseDoubleClicked[3] = {}; ///< Boutons double-cliqués à cette image.
				bool dblClickPending[3] = {}; ///< double-clic OS injecté par l'app (consommé en NewFrame)
				/// @brief Durée d'appui de chaque bouton, négative s'il est levé.
				float32 mouseDownDur[3] = {-1.f, -1.f, -1.f};

				// ── LES TRANSITIONS DE BOUTON, EN FILE (12/10/2026) ──────────────
				// 🔴 LE DEFAUT, dans les mots d'un utilisateur (portable, pave tactile) : « les
				//    touches qui sont dans la fenetre ne donnent pas », « c'est apres plusieurs
				//    clics que... ». `mouseClicked` se DEDUIT de l'etat (`mouseDown && !mousePrev`),
				//    une fois par image. Or l'hote vide toute la file du systeme avant chaque
				//    image : un appui ET son relachement recus entre les deux memes images -- une
				//    tape de pave tactile (les deux partent ensemble, au lever du doigt), ou un clic
				//    ordinaire pendant une image lente -- remettent l'etat ou il etait. Aucun clic
				//    n'est vu : ni les boutons, ni les modales, ni la barre de titre (mesure :
				//    NKCode, tools/banc_clic_bref.sh).
				// LA REGLE : l'hote ne pose plus l'etat, il DIT ce qui est arrive
				//    (`AddMouseButtonEvent`) ; `NewFrame` applique AU PLUS UNE transition par bouton
				//    et par image. L'appui est vu pendant une image entiere, le relachement a la
				//    suivante : aucun appui ne se perd, quelle que soit la cadence.
				// ⚠️ CHAQUE TRANSITION PORTE SA POSITION : c'est LA que le clic a eu lieu, meme si
				//    la souris a file depuis. Elle vaut pour l'image de la transition ; la position
				//    reelle revient a la suivante.
				// ⚠️ ECRIRE `mouseDown[i]` DIRECTEMENT RESTE PERMIS (les applications qui ont leur
				//    propre boucle, les bancs, la coquille qui consomme un geste en cours d'image) :
				//    la file ne change rien pour qui ne s'en sert pas.
				/**
				 * @struct NkGuiButtonEv
				 * @brief Une transition de bouton de souris en attente dans la file, avec la position où elle a eu
				 * lieu.
				 */
				struct NkGuiButtonEv {
						uint8 button = 0; ///< Bouton de l'évènement.
						bool bottom = false; ///< Vrai si le bouton vient d'être pressé.
						bool expected = false; ///< elle a deja attendu une image (comptee une fois)
						NkVec2 pos{0.f, 0.f}; ///< Position de la souris à l'évènement.
				};

				static constexpr int32 kFileButtons = 24; ///< Nombre maximal d'évènements de bouton gardés.
				NkGuiButtonEv fileButtons[kFileButtons] = {}; ///< File des évènements de bouton de l'image.
				int32 fileButtonsN = 0; ///< Nombre d'évènements dans la file.
				bool posForced = false;		 ///< `mousePos` porte, cette image, la position d'une transition
				NkVec2 posForcedA{0.f, 0.f}; ///< ... celle-ci
				NkVec2 posRaw{0.f, 0.f};	 ///< ... et voici la position reelle, a rendre a l'image suivante
				uint32 compressedClicks = 0; ///< transitions qui ont du attendre l'image suivante (journal de session)

				/**
				 * @fn AddMouseButtonEvent
				 * @brief Un bouton de souris vient de changer (0 gauche, 1 droit, 2 milieu), a la position
				 * courante. A appeler par l'hote pendant le pompage, A LA PLACE de `mouseDown[i] = ...`.
				 * @param button Le bouton : 0 gauche, 1 droit, 2 milieu ; toute autre valeur est ignorée.
				 * @param bottom Vrai à l'appui, faux au relâchement.
				 */
				void AddMouseButtonEvent(int32 button, bool bottom) noexcept {
					if (button < 0 || button >= 3)
						return;
					if (fileButtonsN >= kFileButtons) { // file pleine (jamais vu) : l'etat final reste juste
						mouseDown[button] = bottom;
						int32 guard = 0;
						for (int32 k = 0; k < fileButtonsN; ++k)
							if (fileButtons[k].button != static_cast<uint8>(button))
								fileButtons[guard++] = fileButtons[k];
						fileButtonsN = guard;
						return;
					}
					NkGuiButtonEv &e = fileButtons[fileButtonsN++];
					e.button = static_cast<uint8>(button);
					e.bottom = bottom;
					e.expected = false;
					e.pos = mousePos;
				}

				/**
				 * @fn ClearMouseButtonEvents
				 * @brief Vide la file (la porte d'inertie des sondes : une entree qui ne doit pas agir).
				 */
				void ClearMouseButtonEvents() noexcept {
					fileButtonsN = 0;
				}

				/**
				 * @fn ReleaseButtons
				 * @brief (12/12) LE RELACHEMENT QUI NE VIENDRA PAS. La fenetre perd le clavier, ou le systeme
				 * prend la souris (deplacement, redimensionnement natifs) : c'est lui qui recoit le
				 * relachement, pas nous. Sans ceci `mouseDown` restait vrai jusqu'au clic suivant, et
				 * l'application croyait tenir un geste sans fin.
				 * ⚠️ LA POSITION SORT DE LA FENETRE : un bouton valide au relachement ne doit pas
				 *    prendre cet abandon pour un clic. Le prochain mouvement la ramene.
				 * Rend le nombre de boutons qui etaient tenus.
				 * @return Le nombre de boutons qui étaient tenus.
				 */
				int32 ReleaseButtons() noexcept {
					int32 held = 0;
					fileButtonsN = 0;
					for (int32 i = 0; i < 3; ++i)
						if (mouseDown[i]) {
							mouseDown[i] = false;
							++held;
						}
					if (held > 0) {
						mousePos = {-100000.f, -100000.f};
						posForced = false;
					}
					return held;
				}

				float32 clickTime[3] = {-1.f, -1.f, -1.f}; ///< temps depuis le dernier clic (détection interne)
				NkVec2 clickPos[3] = {};				   ///< POSITION du dernier clic : cf. kDblMaxDist
				/// @brief Écart maximal, en pixels, entre deux clics pour qu'ils forment un
				/// DOUBLE-CLIC. Sans ce rayon, la détection interne était purement
				/// TEMPORELLE : deux clics distants de moins de 0,40 s n'importe où sur
				/// l'écran passaient pour un double-clic, et chaque consommateur
				/// l'attribuait à la zone survolée à cet instant : donc à un widget que
				/// l'utilisateur n'avait jamais cliqué deux fois.
				static constexpr float32 kDblMaxDist = 6.f;
				float32 wheel = 0.f; ///< Molette verticale de l'image.
				float32 wheelH = 0.f; ///< Molette horizontale de l'image.
				float32 wheelPending = 0.f; ///< molette differee (AddWheelDeferred), fusionnee au NewFrame
				// ── LA MOLETTE RESERVEE (2026-09-05) ──────────────────────────────
				/// @brief Un menu contextuel ou un popup OUVERT possede la molette : quand il
				/// s'est declare (`ReserveWheel`, re-arme a chaque image tant qu'il est
				/// ouvert), NewFrame met la molette DE COTE (`wheelReserve`) et tout ce qui
				/// lit `wheel` voit zero -- la toile derriere ne defile plus « a travers »
				/// le menu, meme quand le pointeur est hors du menu (Lunacy fait pareil).
				/// Le menu / popup lit `wheelReserve`. Une image de retard a l'ouverture.
				bool wheelIsReserved = false;
				float32 wheelReserve = 0.f; ///< Molette verticale mise en réserve.
				float32 wheelHReserve = 0.f; ///< Molette horizontale mise en réserve.

				/**
				 * @fn ReserveWheel
				 * @brief Déclare, pour cette image, que le menu ou le popup ouvert possède la molette : les autres
				 * lecteurs de `wheel` voient zéro.
				 * @note À re-armer à chaque image tant que le menu est ouvert ; une image de retard à l'ouverture. Le
				 *       menu lit `wheelReserve`.
				 */
				void ReserveWheel() noexcept {
					wheelIsReserved = true;
				}

				// ── LA SAISIE RESERVEE PAR UNE MODALE (2026-09-05) ────────────────
				// 🔴 LE DEFAUT QU'ELLE FERME, dans les mots de Rodolf : « les dialogues laissent
				//    traverser les evenements ». Un selecteur de fichier dessine par l'APPLICATION
				//    dans le crochet d'overlay arrive APRES les panneaux : quand il se dessine,
				//    la toile a deja vu le clic, la molette et la touche de la meme image. Elle
				//    deselectionnait, zoomait, supprimait -- sous un dialogue ouvert.
				// C'est le patron de la molette, une famille plus haut : celui qui est ouvert se
				// DECLARE a chaque image ; `NewFrame` reporte la declaration de l'image
				// precedente dans `inputReservedPrev`, que l'HOTE lit AVANT de dessiner ses
				// panneaux -- il neutralise alors souris, molette, caracteres et TOUCHES pour eux,
				// et rend l'entree reelle a l'overlay ou vit la modale.
				// ⚠️ UNE IMAGE DE RETARD A L'OUVERTURE, comme la molette : l'image ou la modale
				//    s'ouvre a deja ete vue par les panneaux. C'est le clic qui OUVRE, et il
				//    appartient de toute facon a ce qui l'a declenche.
				bool inputReserved = false;		///< declaree CETTE image (a re-armer tant qu'on est ouvert)
				bool inputReservedPrev = false; ///< ce que l'image precedente a declare -- ce que l'hote lit

				/**
				 * @fn ReserveInput
				 * @brief Déclare, pour cette image, qu'une modale ouverte possède la saisie : l'hôte neutralise
				 * souris, molette, caractères et touches pour ses panneaux.
				 * @note À re-armer à chaque image tant que la modale est ouverte ; l'hôte lit `inputReservedPrev`
				 *       (une image de retard).
				 */
				void ReserveInput() noexcept {
					inputReserved = true;
				}

				float32 dt = 0.f; ///< Durée de l'image, en secondes.

				/// @brief Modificateurs (état enfoncé) : posés par l'app pour clic Ctrl/Shift/Alt.
				bool ctrlDown = false;
				bool shiftDown = false; ///< Vrai si la touche Maj est tenue.
				bool altDown = false; ///< modificateur de cascade (arbre à cases)

				// ── Saisie texte (codepoints tapés cette frame) ───────────────────
				uint32 chars[32] = {}; ///< Caractères saisis à cette image, en points de code.
				int32 charCount = 0; ///< Nombre de caractères saisis.

				// ── Touches d'édition : état ENFONCÉ (posé par l'app) + répétition ──
				bool keyDown[KeyCount] = {};   ///< enfoncée (down) : posée par l'app
				bool keyPrev[KeyCount] = {};   ///< état frame précédente (interne)
				bool keyInit[KeyCount] = {};   ///< vient d'être enfoncée cette frame
				float32 keyDur[KeyCount] = {}; ///< durée d'appui (s ; -1 = relâchée)

				/// @brief Raccourcis d'edition demandes cette frame (poses par l'app sur Ctrl+C/X/V/A).
				bool wantCopy = false;
				bool wantCut = false; ///< Vrai si une coupe est demandée.
				bool wantPaste = false; ///< Vrai si un collage est demandé.
				bool wantSelectAll = false; ///< Vrai si la sélection de tout est demandée.

				/**
				 * @fn PushChar
				 * @brief Ajoute un caractère tapé à la file de l'image.
				 * @param cp Le point de code Unicode ; ignoré au-delà de 32 caractères par image.
				 */
				void PushChar(uint32 cp) noexcept {
					if (charCount < 32)
						chars[charCount++] = cp;
				}

				/**
				 * @fn SetKey
				 * @brief Pose l'état d'une touche.
				 * @param k La touche.
				 * @param down Vrai si elle est enfoncée.
				 */
				void SetKey(NkGuiKey k, bool down) noexcept {
					keyDown[static_cast<int32>(k)] = down;
				}

				// Double-clic détecté par l'OS (NKEvent émet un événement dédié) : à
				// appeler par l'app pendant le pompage d'events. NewFrame le fusionne
				// avec la détection interne (certaines plateformes n'envoient pas un
				// 2e mouseDown : d'où l'injection explicite).
				/**
				 * @fn SetDoubleClick
				 * @brief Signale un double-clic venu de la plateforme, en plus de la détection interne.
				 * @param button Le bouton : 0 gauche, 1 droit, 2 milieu ; toute autre valeur est ignorée.
				 */
				void SetDoubleClick(int32 button) noexcept {
					if (button >= 0 && button < 3)
						dblClickPending[button] = true;
				}

				// Molette injectée APRÈS les widgets (overlay, sonde pilotée) : la
				// molette brute est consommée par EndFrame (`wheel = 0`) : une
				// écriture directe en fin de frame serait donc effacée avant
				// d'être lue. Même patron que SetDoubleClick : différée, fusionnée
				// au NewFrame suivant. (Mesuré 2026-08-17 : sonde --dragdrop-test,
				// défilement jamais appliqué depuis l'overlay.)
				/**
				 * @fn AddWheelDeferred
				 * @brief Ajoute un défilement de molette appliqué à la prochaine image (NkGuiInput::NewFrame).
				 * @param delta Le défilement vertical, dans l'unité de `wheel`, ajouté tel quel.
				 */
				void AddWheelDeferred(float32 delta) noexcept {
					wheelPending += delta;
				}

				// ── LA COMPOSITION IME EN COURS (29/09) ──────────────────────────
				/// @brief Posee par l'application depuis NkTextCompositionEvent, effacee a
				/// sa FIN. Elle n'est PAS videe a chaque image : l'IME ne la renvoie
				/// que quand elle change. Le champ focalise la dessine SOULIGNEE a
				/// son curseur ; le texte VALIDE, lui, arrive toujours par PushChar.
				/// Vide (le defaut) : aucun effet, comme avant ce jour.
				static constexpr int32 CompositionCapacity = 256;
				char composition[CompositionCapacity] = {}; ///< Texte en cours de composition par la méthode de saisie.
				int32 compositionCursor = 0; ///< en CODE POINTS depuis le debut de la composition

				/**
				 * @fn SetComposition
				 * @brief Pose le texte de composition de l'IME en cours ; le champ focalisé le dessine souligné.
				 * @param utf8 Le texte UTF-8, tronqué à CompositionCapacity - 1 octets ; nul vaut une composition
				 *        vide.
				 * @param cursor Position du curseur dans la composition, en points de code.
				 */
				void SetComposition(const char *utf8, int32 cursor) noexcept {
					int32 n = 0;
					if (utf8 != nullptr) {
						while (utf8[n] != '\0' && n < CompositionCapacity - 1) {
							composition[n] = utf8[n];
							++n;
						}
					}
					composition[n] = '\0';
					compositionCursor = cursor < 0 ? 0 : cursor;
				}

				/**
				 * @fn ClearComposition
				 * @brief Efface la composition de l'IME (à sa fin).
				 */
				void ClearComposition() noexcept {
					composition[0] = '\0';
					compositionCursor = 0;
				}

				/**
				 * @fn HasComposition
				 * @brief Indique si une composition de l'IME est en cours.
				 * @return Vrai si la composition n'est pas vide.
				 */
				bool HasComposition() const noexcept {
					return composition[0] != '\0';
				}

				// Vrai à l'appui PUIS en répétition au maintien (flèches, backspace…).
				/**
				 * @fn KeyPressedRepeat
				 * @brief Vrai à l'appui d'une touche, puis en répétition tant qu'elle est maintenue (flèches, retour
				 * arrière).
				 * @param k La touche.
				 * @param delay Délai avant la première répétition, en secondes.
				 * @param rate Intervalle entre deux répétitions, en secondes.
				 * @return Vrai à l'image de l'appui et à chaque répétition franchie.
				 */
				bool KeyPressedRepeat(NkGuiKey k, float32 delay = 0.30f, float32 rate = 0.04f) const noexcept {
					const int32 i = static_cast<int32>(k);
					if (keyInit[i])
						return true;
					if (keyDown[i] && keyDur[i] >= 0.f)
						return NkGuiCalcTypematic(keyDur[i] - dt, keyDur[i], delay, rate) > 0;
					return false;
				}

				// Vrai uniquement à l'appui (one-shot).
				/**
				 * @fn KeyPressed
				 * @brief Vrai seulement à l'image de l'appui d'une touche.
				 * @param k La touche.
				 * @return Vrai si la touche vient d'être enfoncée.
				 */
				bool KeyPressed(NkGuiKey k) const noexcept {
					return keyInit[static_cast<int32>(k)];
				}

				// Transitions souris + durées d'appui (souris + touches). Appelé par
				// NkGuiContext::BeginFrame APRÈS que l'app ait posé l'état brut.
				/**
				 * @fn NewFrame
				 * @brief Calcule les transitions de la souris et les durées d'appui ; applique la molette différée et
				 * les réservations.
				 * @note Appelé par NkGuiContext::BeginFrame, APRÈS que l'application a posé l'état brut.
				 */
				void NewFrame() noexcept {
					wheel += wheelPending; // injection differee (cf. AddWheelDeferred)
					wheelPending = 0.f;
					if (wheelIsReserved) { // la molette appartient au menu / popup ouvert
						wheelReserve = wheel;
						wheelHReserve = wheelH;
						wheel = 0.f;
						wheelH = 0.f;
					} else {
						wheelReserve = 0.f;
						wheelHReserve = 0.f;
					}
					wheelIsReserved = false;		   // a re-armer par celui qui reste ouvert
					inputReservedPrev = inputReserved; // la modale de l'image d'avant possede celle-ci
					inputReserved = false;			   // a re-armer par celle qui reste ouverte
					// ── (12/10) LA FILE DES BOUTONS : une transition par bouton et par image ──
					// (avant le deplacement et les fronts : ils se derivent de ce qui est applique ici)
					if (posForced) { // la position reelle revient (sauf si l'application en a ecrit une autre)
						if (mousePos.x == posForcedA.x && mousePos.y == posForcedA.y)
							mousePos = posRaw;
						posForced = false;
					}
					if (fileButtonsN > 0) {
						bool taken[3] = {false, false, false};
						bool force = false;
						NkVec2 pf{0.f, 0.f};
						int32 guard = 0;
						for (int32 k = 0; k < fileButtonsN; ++k) {
							NkGuiButtonEv e = fileButtons[k];
							if (taken[e.button]) { // ce bouton a deja change a cette image : la suite attend
								if (!e.expected) {
									e.expected = true;
									++compressedClicks;
								}
								fileButtons[guard++] = e;
								continue;
							}
							if (mouseDown[e.button] == e.bottom)
								continue; // sans effet (deja dans cet etat) : elle tombe
							mouseDown[e.button] = e.bottom;
							taken[e.button] = true;
							if (!force) {
								force = true;
								pf = e.pos;
							}
						}
						fileButtonsN = guard;
						if (force && (pf.x != mousePos.x || pf.y != mousePos.y)) {
							posRaw = mousePos;
							mousePos = pf;
							posForced = true;
							posForcedA = pf;
						}
					}
					// ── LE DEPLACEMENT DU POINTEUR (26/09) ────────────────────────
					//  🔴 `mouseDelta` ETAIT DECLARE, LU PAR TROIS CONSOMMATEURS, ET
					//     ECRIT PAR PERSONNE. Recense le 26/09 : `Splitter` (la variante
					//     a poignee, NkGuiWidgets.cpp l. 1798) et le glissement du dock
					//     (`NkUIDock.cpp`, deux sites) derivent leur geste d'un champ qui
					//     valait **toujours zero**, et aucune application ne l'ecrivait
					//     non plus. *Une valeur que tout le monde lit et que personne
					//     n'ecrit est un geste qui ne se produit jamais* -- et ca ne se
					//     voit pas a la lecture : chaque site a l'air correct.
					//
					//  ⚠️ IL SE DERIVE ICI, avec `mouseClicked` et `mouseReleased`. Ce
					//     fichier pose deja la regle : l'application ecrit le BRUT
					//     (`mousePos`), `NewFrame` derive le reste. Le faire poser par
					//     les applications aurait donne autant de verites que
					//     d'applications.
					//
					//  ⚠️ ET LA PREMIERE IMAGE VAUT ZERO, PAS LA POSITION. Sans
					//     `prevPosValid`, la premiere image rendrait un deplacement egal
					//     a la position ABSOLUE du curseur -- ce qui ferait sauter a
					//     l'origine tout ce qui suit ce deplacement.
					if (prevPosValid) {
						mouseDelta.x = mousePos.x - mousePosPrev.x;
						mouseDelta.y = mousePos.y - mousePosPrev.y;
					} else {
						mouseDelta.x = 0.f;
						mouseDelta.y = 0.f;
						prevPosValid = true;
					}
					mousePosPrev = mousePos;
					for (int32 i = 0; i < 3; ++i) {
						mouseClicked[i] = mouseDown[i] && !mousePrev[i];
						mouseReleased[i] = !mouseDown[i] && mousePrev[i];
						if (mouseDown[i])
							mouseDownDur[i] = (mousePrev[i] ? mouseDownDur[i] + dt : 0.f);
						else
							mouseDownDur[i] = -1.f;
						// Double-clic : (a) détection interne (2e clic < 0.40 s ET à
						// moins de kDblMaxDist du premier) OU (b) injection OS via
						// SetDoubleClick (consommée puis remise à 0).
						//
						// ⚠️ LE RAYON MANQUAIT, et il a coûté un défaut d'interface
						// (rapporté par Rodolf le 18/08/2026, NKCraft). La condition
						// était TEMPORELLE PURE : deux clics à moins de 0,40 s d'écart
						// formaient un double-clic *où qu'ils soient sur l'écran*. Or
						// personne ne consomme `mouseDoubleClicked` seul : tous le
						// croisent avec la zone survolée MAINTENANT
						// (`hov && mouseDoubleClicked[0]`, une vingtaine de sites). Deux
						// clics rapides sur DEUX widgets voisins produisaient donc un
						// « double-clic » attribué au second, qui n'avait été cliqué
						// qu'une fois. En sélection multiple (Ctrl+clic de carte en
						// carte) le cas n'est pas rare : c'est le geste normal, et il
						// ouvrait un éditeur sous les doigts de l'utilisateur.
						//
						// Mesure sur le journal de Rodolf : deux Ctrl+clics sur des
						// cartes différentes à **388 ms** d'écart : sous le seuil de
						// 400 ms, donc double-clic déclaré.
						if (mouseClicked[i]) {
							const float32 ddx = mousePos.x - clickPos[i].x;
							const float32 ddy = mousePos.y - clickPos[i].y;
							const bool samePlace = (ddx * ddx + ddy * ddy) <= (kDblMaxDist * kDblMaxDist);
							mouseDoubleClicked[i] = (clickTime[i] >= 0.f && clickTime[i] < 0.40f && samePlace);
							clickTime[i] = 0.f;
							clickPos[i] = mousePos;
						} else {
							mouseDoubleClicked[i] = false;
							if (clickTime[i] >= 0.f)
								clickTime[i] += dt;
						}
						if (dblClickPending[i]) {
							mouseDoubleClicked[i] = true;
							dblClickPending[i] = false;
						}
						mousePrev[i] = mouseDown[i];
					}
					for (int32 i = 0; i < KeyCount; ++i) {
						keyInit[i] = keyDown[i] && !keyPrev[i];
						if (keyDown[i])
							keyDur[i] = (keyPrev[i] ? keyDur[i] + dt : 0.f);
						else
							keyDur[i] = -1.f;
						keyPrev[i] = keyDown[i];
					}
				}

				// Texte consommé chaque frame (les touches restent en état down/up).
				/**
				 * @fn ClearPerFrameText
				 * @brief Vide le texte de l'image (caractères tapés et demandes copier, couper, coller, tout
				 * sélectionner) ; les touches gardent leur état.
				 */
				void ClearPerFrameText() noexcept {
					charCount = 0;
					wantCopy = wantCut = wantPaste = wantSelectAll = false;
				}
		};

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUIINPUT_H__
