/**
 * @file NkGuiTypes.h
 * @brief Les types de base de NKGui : identifiants, alias géométriques de NKMath, énumérations.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUITYPES_H__
#define __NKENTSEU_NKGUI_NKGUITYPES_H__

#include "NKGui/NkGuiExport.h"
#include "NKMath/NkVec.h"
#include "NKMath/NkColor.h"
#include "NKMath/NkRectangle.h"

namespace nkentseu {
	namespace nkgui {

		// ── Alias géométriques (NKMath) ───────────────────────────────────────
		/**
		 * @typedef NkVec2
		 * @brief Vecteur 2D de NKMath (positions et tailles en pixels).
		 */
		using NkVec2 = math::NkVec2;
		/**
		 * @typedef NkVec4
		 * @brief Vecteur 4D de NKMath.
		 */
		using NkVec4 = math::NkVec4;
		/**
		 * @typedef NkColor
		 * @brief Couleur RGBA de NKMath, 8 bits par canal.
		 */
		using NkColor = math::NkColor;
		/**
		 * @typedef NkRect
		 * @brief Rectangle flottant de NKMath : x, y (coin haut gauche), w, h, en pixels.
		 */
		using NkRect = math::NkFloatRect;

		// ── Identifiant de widget (hash FNV-1a 32 bits) ───────────────────────
		/**
		 * @typedef NkGuiId
		 * @brief Identifiant de widget : hachage FNV-1a 32 bits de son nom et de la pile d'id ; NKGUI_ID_NONE (0) =
		 * aucun.
		 */
		using NkGuiId = uint32;
		static constexpr NkGuiId NKGUI_ID_NONE = 0; ///< Identifiant nul : aucun widget.

		/**
		 * @fn NkGuiHashStr
		 * @brief Hache une chaîne en FNV-1a 32 bits.
		 * @param s La chaîne, terminée par zéro ; nulle : la graine est rendue telle quelle.
		 * @param seed La graine (défaut : la base FNV-1a), pour enchaîner sur la pile d'id.
		 * @return Le hachage.
		 */
		NKENTSEU_NKGUI_API_INLINE NkGuiId NkGuiHashStr(const char *s, NkGuiId seed = 2166136261u) noexcept {
			NkGuiId h = seed;
			while (s && *s) {
				h ^= static_cast<uint8>(*s++);
				h *= 16777619u;
			}
			return h ? h : 1u;
		}

		/**
		 * @fn NkGuiHashPtr
		 * @brief Hache l'adresse d'un pointeur en FNV-1a 32 bits (ses 8 octets).
		 * @param p Le pointeur ; seule son adresse compte.
		 * @param seed La graine (défaut : la base FNV-1a).
		 * @return Le hachage.
		 */
		NKENTSEU_NKGUI_API_INLINE NkGuiId NkGuiHashPtr(const void *p, NkGuiId seed = 2166136261u) noexcept {
			NkGuiId h = seed;
			usize v = reinterpret_cast<usize>(p);
			for (int i = 0; i < 8; ++i) {
				h ^= static_cast<uint8>(v >> (i * 8));
				h *= 16777619u;
			}
			return h ? h : 1u;
		}

		// ── Machine à états d'interaction (⭐ le cœur du fix UX) ───────────────
		// À chaque frame, UN SEUL mode actif et explicite. Zones de préhension
		// disjointes et priorisées (resize > move > contenu), chacune avec son
		// curseur et son affordance. Voir ARCHITECTURE.md §4.
		/**
		 * @enum NkGuiInteract
		 * @brief Le mode d'interaction actif de l'image : un seul à la fois (survol, édition, déplacement,
		 * redimensionnement...).
		 * @note Les zones de préhension sont disjointes et priorisées : redimensionner, puis déplacer, puis le
		 *       contenu.
		 */
		enum class NkGuiInteract : uint8 {
			NK_GuiInteract_None = 0, ///< Aucune interaction.
			NK_GuiInteract_Hover_Widget,  ///< survol d'un widget
			NK_GuiInteract_Edit_Widget,	  ///< édition active (slider/input…)
			NK_GuiInteract_Move_Window,	  ///< déplacement d'une fenêtre (barre de titre / onglet)
			NK_GuiInteract_Resize_Window, ///< redimensionnement (bord/coin : cf. edge)
			NK_GuiInteract_Drag_Splitter, ///< glissement d'un séparateur de dock
			NK_GuiInteract_Drag_Tab,	  ///< glissement d'un onglet (réordre / détache)
			NK_GuiInteract_Dock_Target	  ///< visée d'une cible de dock (boussole)
		};

		// Bord/coin concerné lors d'un ResizeWindow (bitmask).
		/**
		 * @enum NkGuiEdge
		 * @brief Bords et coins concernés par un redimensionnement de fenêtre, en masque de bits.
		 */
		enum class NkGuiEdge : uint8 {
			NK_GuiEdge_None = 0, ///< Aucun bord.
			NK_GuiEdge_Left = 1 << 0, ///< Bord gauche.
			NK_GuiEdge_Right = 1 << 1, ///< Bord droit.
			NK_GuiEdge_Top = 1 << 2, ///< Bord haut.
			NK_GuiEdge_Bottom = 1 << 3 ///< Bord bas.
		};

		/**
		 * @fn operator|
		 * @brief Réunit deux masques de bords.
		 * @param a Premier masque.
		 * @param b Second masque.
		 * @return Le OU des deux masques.
		 */
		NKENTSEU_NKGUI_API_INLINE NkGuiEdge operator|(NkGuiEdge a, NkGuiEdge b) noexcept {
			return static_cast<NkGuiEdge>(static_cast<uint8>(a) | static_cast<uint8>(b));
		}

		/**
		 * @fn NkGuiHasEdge
		 * @brief Indique si un masque contient un bord.
		 * @param set Le masque.
		 * @param e Le bord cherché.
		 * @return Vrai si un bit de `e` est posé dans `set`.
		 */
		NKENTSEU_NKGUI_API_INLINE bool NkGuiHasEdge(NkGuiEdge set, NkGuiEdge e) noexcept {
			return (static_cast<uint8>(set) & static_cast<uint8>(e)) != 0;
		}

		// ── Touches d'édition suivies par NKGui (pour la répétition au maintien) ─
		/**
		 * @enum NkGuiKey
		 * @brief Les touches d'édition suivies par NKGui (pour la répétition au maintien et les raccourcis).
		 */
		enum class NkGuiKey : uint8 {
			NK_GuiKey_Left = 0, ///< Flèche gauche.
			NK_GuiKey_Right, ///< Flèche droite.
			NK_GuiKey_Up, ///< Flèche haut.
			NK_GuiKey_Down, ///< Flèche bas.
			NK_GuiKey_Home, ///< Touche Origine.
			NK_GuiKey_End, ///< Touche Fin.
			NK_GuiKey_Backspace, ///< Retour arrière.
			NK_GuiKey_Delete, ///< Touche Suppr.
			NK_GuiKey_Enter, ///< Touche Entrée.
			NK_GuiKey_Escape, ///< Touche Échap.
			/// @brief Touches additionnelles pour les raccourcis (Ctrl+lettre, F2/F5, Tab, chiffres).
			NK_GuiKey_Tab,
			NK_GuiKey_F2, ///< Touche F2.
			NK_GuiKey_F5, ///< Touche F5.
			NK_GuiKey_C, ///< Lettre C.
			NK_GuiKey_D, ///< Lettre D.
			NK_GuiKey_H, ///< Lettre H.
			NK_GuiKey_L, ///< Lettre L.
			NK_GuiKey_N, ///< Lettre N.
			NK_GuiKey_Num_0, ///< Chiffre 0.
			NK_GuiKey_Num_1, ///< Chiffre 1.
			NK_GuiKey_Num_2, ///< Chiffre 2.
			/// @brief Raccourcis éditeur (Phase 4) : G, K, /, [, ], Z/Y (undo/redo).
			NK_GuiKey_G,
			NK_GuiKey_K, ///< Lettre K.
			NK_GuiKey_Slash, ///< Barre oblique.
			NK_GuiKey_L_Bracket, ///< Crochet ouvrant.
			NK_GuiKey_R_Bracket, ///< Crochet fermant.
			NK_GuiKey_Z, ///< Lettre Z.
			NK_GuiKey_Y, ///< Lettre Y.
			/// @brief Zoom éditeur (Ctrl+-/Ctrl+=) : touches - et =.
			NK_GuiKey_Minus,
			NK_GuiKey_Equal, ///< Signe égal.
			/// @brief Recherche/remplacement : F (Ctrl+F). H existe déjà (Ctrl+H).
			NK_GuiKey_F,
			/// @brief Autocompletion manuelle (Ctrl+Espace).
			NK_GuiKey_Space,
			/// @brief QoL editeur : F8 erreurs, F12 references, chords Ctrl+K (J/I/0), onglets (W/T),
			/// Ctrl+Maj+O structure, Ctrl+Maj+\ minimap.
			NK_GuiKey_F8,
			NK_GuiKey_F12, ///< Touche F12.
			NK_GuiKey_J, ///< Lettre J.
			NK_GuiKey_W, ///< Lettre W.
			NK_GuiKey_T, ///< Lettre T.
			/// @brief Raccourcis de scene du modeleur : X supprime, P parente.
			NK_GuiKey_X,
			NK_GuiKey_P, ///< Lettre P.
			NK_GuiKey_V, ///< Lettre V.
			NK_GuiKey_I, ///< Lettre I.
			NK_GuiKey_O, ///< Lettre O.
			NK_GuiKey_Backslash, ///< Barre oblique inversée.
			NK_GuiKey_Period, ///< Ctrl+. : quick fix
			/// @brief Navigation du launcher (Ctrl+3..6) et Parametres (Ctrl+,).
			/// Ces touches MANQUAIENT : l'ecran Parametres annoncait pourtant
			/// Ctrl+1..6 et Ctrl+, : des raccourcis qu'aucun code ne pouvait
			/// recevoir, faute de code de touche. Signale en beta (issue #12).
			NK_GuiKey_Num_3,
			NK_GuiKey_Num_4, ///< Chiffre 4.
			NK_GuiKey_Num_5, ///< Chiffre 5.
			NK_GuiKey_Num_6, ///< Chiffre 6.
			NK_GuiKey_Comma, ///< Virgule.
			// ── LE MEME MANQUE, RELEVE UNE SECONDE FOIS (NkUIDesign, 2026-09-01) ──
			// 📌 A ET R MANQUENT ENCORE, et le symptome est exactement celui
			//    raconte juste au-dessus : NkUIDesign a branche six raccourcis
			//    (Ctrl+C/X/V/D/G, Ctrl+Maj+G) mais NE PEUT PAS brancher Ctrl+A
			//    (tout selectionner) ni R (outil rectangle) -- ses menus les
			//    annoncent, aucun code ne peut les recevoir.
			//    *Un manque qui se represente est un manque qui coute plus que sa
			//    correction.* A grouper avec les autres lettres le jour ou on
			//    ouvrira l enum : ce n est pas un chantier, c est une ligne par
			//    touche, mais il vaut mieux les poser toutes d un coup que d y
			//    revenir a chaque application.
			//
			// ═══════════════════════════════════════════════════════════════════
			// ✅ LA BOUCLE EST REFERMEE (2026-09-02, accord de Rodolf)
			// ═══════════════════════════════════════════════════════════════════
			/// @brief Les deux signalements ci-dessus DISAIENT le manque sans l'executer.
			/// Le troisieme chantier a buter dessus le FAIT, et l'ecrit ici pour
			/// que personne n'ait a le redecouvrir une quatrieme fois.
			///
			/// **L'ALPHABET EST DESORMAIS COMPLET** : A..Z sont tous presents. Le
			/// choix est delibere -- poser seulement `A` et `R`, dont NkUIDesign
			/// avait besoin ce jour-la, aurait garanti la quatrieme occurrence a la
			/// premiere application qui voudrait `S`, `E` ou `M`. *Un chantier
			/// groupe qui se rouvre n'a pas ete fait.*
			///
			/// ⚠️ ADDITIF, EN FIN D'ENUMERATION, ET C'EST UNE REGLE PAS UN STYLE :
			///    une valeur d'enumeration est un CONTRAT. Inserer au milieu
			///    decalerait toutes les suivantes, et les tables de raccourcis des
			///    autres applications changeraient de sens EN SILENCE. Verifie
			///    avant d'ecrire, pas suppose : `NkGuiKey` n'est **serialisee nulle
			///    part**, n'est **jamais convertie en un nombre stocke**, et sa
			///    seule lecture numerique est
			///    `NkGuiInput::KeyCount = (int32)NkGuiKey::NK_GuiKey_Count`, qui dimensionne
			///    un tableau EN MEMOIRE. Ajouter avant `Count` ne fait donc que
			///    l'agrandir.
			///
			/// 🔴 ET LE VRAI DEFAUT ETAIT AILLEURS : LES DEUX NOTES CI-DESSUS
			///    ACCUSAIENT LE MAUVAIS COUPABLE. `Num3`..`Num6` et `Comma`
			///    ETAIENT DEJA DANS CETTE ENUMERATION -- ajoutees justement pour le
			///    launcher et l'ecran Parametres -- et `Ctrl+1..6` / `Ctrl+,` ne
			///    marchaient toujours pas. La cause : **`NkEditorShell` ne les
			///    emettait pas**, son `switch` de traduction s'arretant a
			///    `NK_NUM2`. *Une valeur d'enumeration que personne n'emet est
			///    aussi morte qu'une valeur absente -- et elle est PIRE, parce
			///    qu'elle a l'air presente : on la lit dans l'enum, on conclut que
			///    le socle sait la recevoir, et on cherche le defaut ailleurs.*
			///    Corrige dans le meme lot. C'est la que la boucle se referme.
			NK_GuiKey_A,
			NK_GuiKey_B, ///< Lettre B.
			NK_GuiKey_E, ///< Lettre E.
			NK_GuiKey_M, ///< Lettre M.
			NK_GuiKey_Q, ///< Lettre Q.
			NK_GuiKey_R, ///< Lettre R.
			NK_GuiKey_S, ///< Lettre S.
			NK_GuiKey_U, ///< Lettre U.
			/// @brief (05/10) Le PAVE NUMERIQUE, distinct des chiffres du haut : les vues 3D
			/// de la famille (NKCraft : 1 face, 3 droite, 7 dessus, 5 ortho, . cadrer).
			NK_GuiKey_Kp_0,
			NK_GuiKey_Kp_1, ///< Touche 1 du pavé numérique.
			NK_GuiKey_Kp_2, ///< Touche 2 du pavé numérique.
			NK_GuiKey_Kp_3, ///< Touche 3 du pavé numérique.
			NK_GuiKey_Kp_4, ///< Touche 4 du pavé numérique.
			NK_GuiKey_Kp_5, ///< Touche 5 du pavé numérique.
			NK_GuiKey_Kp_6, ///< Touche 6 du pavé numérique.
			NK_GuiKey_Kp_7, ///< Touche 7 du pavé numérique.
			NK_GuiKey_Kp_8, ///< Touche 8 du pavé numérique.
			NK_GuiKey_Kp_9, ///< Touche 9 du pavé numérique.
			NK_GuiKey_Kp_Point, ///< Point du pavé numérique.
			/// @brief (07/10) Page haut / Page bas : une liste longue (l'explorateur de NKCode) s'y
			/// parcourt par pages, comme VS Code. AJOUTEES AVANT `Count` (cf. plus haut).
			NK_GuiKey_Page_Up,
			NK_GuiKey_Page_Down, ///< Page suivante.
			NK_GuiKey_Count ///< Nombre de touches.
		};

		// ── Flags de Table ────────────────────────────────────────────────────
		/**
		 * @enum NkGuiTableFlags
		 * @brief Options d'une table (bordures, zébrures, tri...), en masque de bits.
		 */
		enum class NkGuiTableFlags : uint32 {
			NK_GuiTableFlags_None = 0, ///< Aucune option de tableau.
			NK_GuiTableFlags_Borders = 1 << 0,		   ///< traits entre colonnes/lignes + contour
			NK_GuiTableFlags_Row_Bg = 1 << 1,		   ///< fond alterné des lignes (zébrures)
			NK_GuiTableFlags_Resizable = 1 << 2,	   ///< séparateurs INTERNES (redistribue, largeur globale stable)
			NK_GuiTableFlags_Header = 1 << 3,		   ///< (info) une ligne d'en-tête est dessinée
			NK_GuiTableFlags_Resizable_Outer = 1 << 4, ///< poignée au BORD DROIT → change la largeur GLOBALE (opt-in)
			NK_GuiTableFlags_Sortable = 1 << 5 ///< en-têtes cliquables (cycle asc/desc) + flèche de tri (opt-in)
		};

		/**
		 * @fn operator|
		 * @brief Réunit deux masques d'options de table.
		 * @param a Premier masque.
		 * @param b Second masque.
		 * @return Le OU des deux masques.
		 */
		NKENTSEU_NKGUI_API_INLINE NkGuiTableFlags operator|(NkGuiTableFlags a, NkGuiTableFlags b) noexcept {
			return static_cast<NkGuiTableFlags>(static_cast<uint32>(a) | static_cast<uint32>(b));
		}

		/**
		 * @fn NkGuiHasTableFlag
		 * @brief Indique si un masque d'options de table contient une option.
		 * @param s Le masque.
		 * @param f L'option cherchée.
		 * @return Vrai si un bit de `f` est posé dans `s`.
		 */
		NKENTSEU_NKGUI_API_INLINE bool NkGuiHasTableFlag(NkGuiTableFlags s, NkGuiTableFlags f) noexcept {
			return (static_cast<uint32>(s) & static_cast<uint32>(f)) != 0;
		}

		// ── Flags d'édition de couleur (ColorEdit/ColorPicker/ColorButton) ────
		/**
		 * @enum NkGuiColorFlags
		 * @brief Options d'édition de couleur (ColorEdit, ColorPicker, ColorButton), en masque de bits.
		 */
		enum class NkGuiColorFlags : uint32 {
			NK_GuiColorFlags_None = 0, ///< Aucune option de couleur.
			NK_GuiColorFlags_No_Alpha = 1 << 0,	 ///< ignore le canal alpha (3 composantes au lieu de 4)
			NK_GuiColorFlags_Wheel = 1 << 1,	 ///< roue de teinte + triangle SV
			NK_GuiColorFlags_No_Inputs = 1 << 2, ///< masque les champs numériques HSV/RGB sous le picker
			NK_GuiColorFlags_Disc = 1 << 3,		 ///< disque plein (teinte=angle, saturation=rayon) + barre valeur
			NK_GuiColorFlags_Hexagon = 1 << 4,	 ///< hexagone dégradé continu (6 teintes + centre blanc) + barre valeur
			NK_GuiColorFlags_Honeycomb = 1 << 5	 ///< palette en nid d'abeille (pastilles hexagonales discrètes)
		};

		/**
		 * @fn operator|
		 * @brief Réunit deux masques d'options de couleur.
		 * @param a Premier masque.
		 * @param b Second masque.
		 * @return Le OU des deux masques.
		 */
		NKENTSEU_NKGUI_API_INLINE NkGuiColorFlags operator|(NkGuiColorFlags a, NkGuiColorFlags b) noexcept {
			return static_cast<NkGuiColorFlags>(static_cast<uint32>(a) | static_cast<uint32>(b));
		}

		/**
		 * @fn NkGuiHasColorFlag
		 * @brief Indique si un masque d'options de couleur contient une option.
		 * @param s Le masque.
		 * @param f L'option cherchée.
		 * @return Vrai si un bit de `f` est posé dans `s`.
		 */
		NKENTSEU_NKGUI_API_INLINE bool NkGuiHasColorFlag(NkGuiColorFlags s, NkGuiColorFlags f) noexcept {
			return (static_cast<uint32>(s) & static_cast<uint32>(f)) != 0;
		}

		// ── Curseur souhaité par un widget (l'app le mappe vers NkWindow::SetCursor,
		//    donc render-agnostique et OPTIONNEL : l'app applique si elle veut). ───
		/**
		 * @enum NkGuiCursor
		 * @brief Curseur souhaité par un widget ; l'application le traduit vers sa fenêtre si elle le veut.
		 */
		enum class NkGuiCursor : uint8 {
			NK_GuiCursor_Arrow = 0, ///< flèche standard
			NK_GuiCursor_Text,		///< I-beam (champ texte)
			NK_GuiCursor_Hand,		///< main (cliquable)
			NK_GuiCursor_Resize_Ew, ///< redimensionnement horizontal ↔ (DragFloat/splitter)
			NK_GuiCursor_Resize_Ns, ///< redimensionnement vertical ↕
			// (17/12/2026, W2) les COINS d'une fenetre : sans elles, les coins montraient la fleche horizontale.
			// AJOUTEES A LA FIN : les valeurs d'avant ne bougent pas.
			NK_GuiCursor_Resize_Nwse, ///< diagonale ↘↖ (coins haut-gauche et bas-droit)
			NK_GuiCursor_Resize_Nesw  ///< diagonale ↗↙ (coins haut-droit et bas-gauche)
		};

		// ── Direction de glissement d'un DragFloat/DragInt (au choix de l'app) ────
		/**
		 * @enum NkGuiDragDir
		 * @brief Direction de glissement d'un DragFloat ou d'un DragInt.
		 */
		enum class NkGuiDragDir : uint8 {
			NK_GuiDragDir_Horizontal = 0, ///< glisser ←→ (défaut)
			NK_GuiDragDir_Vertical,		  ///< glisser ↑↓ (haut = augmente)
			NK_GuiDragDir_Both			  ///< les deux axes combinés
		};

		// ── Modificateur clavier (combinaison configurable, ex. scroll horizontal) ─
		/**
		 * @enum NkGuiKeyMod
		 * @brief Modificateur clavier exigé par un geste configurable (ex. défilement horizontal).
		 */
		enum class NkGuiKeyMod : uint8 {
			NK_GuiKeyMod_None = 0, ///< aucune touche requise (toujours actif)
			NK_GuiKeyMod_Shift = 1, ///< Touche Maj.
			NK_GuiKeyMod_Ctrl = 2, ///< Touche Ctrl.
			NK_GuiKeyMod_Alt = 3 ///< Touche Alt.
		};

		// ── État d'une case à cocher (tri-état) ───────────────────────────────
		/**
		 * @enum NkGuiCheck
		 * @brief État d'une case à cocher à trois états : décochée, cochée, indéterminée.
		 */
		enum class NkGuiCheck : uint8 {
			NK_GuiCheck_Off = 0,  ///< décoché
			NK_GuiCheck_On = 1,	  ///< coché
			NK_GuiCheck_Mixed = 2 ///< indéterminé (ex. « tout sélectionner » partiel)
		};

		// ── Flags de liste sélectionnable ─────────────────────────────────────
		/**
		 * @enum NkGuiSelectFlags
		 * @brief Options d'une liste sélectionnable, en masque de bits.
		 */
		enum class NkGuiSelectFlags : uint32 {
			NK_GuiSelectFlags_None = 0, ///< Aucune option de sélection.
			NK_GuiSelectFlags_Multi_Select = 1 << 0 ///< Ctrl+clic = toggle, Shift+clic = plage
		};

		/**
		 * @fn NkGuiHasSelectFlag
		 * @brief Indique si un masque d'options de sélection contient une option.
		 * @param s Le masque.
		 * @param f L'option cherchée.
		 * @return Vrai si un bit de `f` est posé dans `s`.
		 */
		NKENTSEU_NKGUI_API_INLINE bool NkGuiHasSelectFlag(NkGuiSelectFlags s, NkGuiSelectFlags f) noexcept {
			return (static_cast<uint32>(s) & static_cast<uint32>(f)) != 0;
		}

		// ── Flags de champ de saisie (InputText) ──────────────────────────────
		/**
		 * @enum NkGuiInputFlags
		 * @brief Options d'un champ de saisie (InputText), en masque de bits.
		 */
		enum class NkGuiInputFlags : uint32 {
			NK_GuiInputFlags_None = 0, ///< Aucune option de saisie.
			NK_GuiInputFlags_Password = 1 << 0,		 ///< affiche des points (masque la saisie)
			NK_GuiInputFlags_Chars_Decimal = 1 << 1, ///< n'accepte que 0-9 . + -
			NK_GuiInputFlags_Chars_Hex = 1 << 2,	 ///< n'accepte que 0-9 a-f A-F
			NK_GuiInputFlags_Uppercase = 1 << 3,	 ///< force les minuscules ASCII en majuscules
			NK_GuiInputFlags_No_Blank = 1 << 4,		 ///< interdit les espaces
			NK_GuiInputFlags_Read_Only = 1 << 5		 ///< affiché mais non éditable (caret de lecture ok)
		};

		/**
		 * @fn operator|
		 * @brief Réunit deux masques d'options de saisie.
		 * @param a Premier masque.
		 * @param b Second masque.
		 * @return Le OU des deux masques.
		 */
		NKENTSEU_NKGUI_API_INLINE NkGuiInputFlags operator|(NkGuiInputFlags a, NkGuiInputFlags b) noexcept {
			return static_cast<NkGuiInputFlags>(static_cast<uint32>(a) | static_cast<uint32>(b));
		}

		/**
		 * @fn NkGuiHasInputFlag
		 * @brief Indique si un masque d'options de saisie contient une option.
		 * @param s Le masque.
		 * @param f L'option cherchée.
		 * @return Vrai si un bit de `f` est posé dans `s`.
		 */
		NKENTSEU_NKGUI_API_INLINE bool NkGuiHasInputFlag(NkGuiInputFlags s, NkGuiInputFlags f) noexcept {
			return (static_cast<uint32>(s) & static_cast<uint32>(f)) != 0;
		}

		// ── Flags de bouton ───────────────────────────────────────────────────
		/**
		 * @enum NkGuiButtonFlags
		 * @brief Options d'un bouton, en masque de bits.
		 */
		enum class NkGuiButtonFlags : uint32 {
			NK_GuiButtonFlags_None = 0, ///< Aucune option de bouton.
			NK_GuiButtonFlags_Repeat = 1 << 0 ///< rafale : déclenche en continu tant que maintenu
		};

		/**
		 * @fn operator|
		 * @brief Réunit deux masques d'options de bouton.
		 * @param a Premier masque.
		 * @param b Second masque.
		 * @return Le OU des deux masques.
		 */
		NKENTSEU_NKGUI_API_INLINE NkGuiButtonFlags operator|(NkGuiButtonFlags a, NkGuiButtonFlags b) noexcept {
			return static_cast<NkGuiButtonFlags>(static_cast<uint32>(a) | static_cast<uint32>(b));
		}

		/**
		 * @fn NkGuiHasFlag
		 * @brief Indique si un masque d'options de bouton contient une option.
		 * @param set Le masque.
		 * @param f L'option cherchée.
		 * @return Vrai si un bit de `f` est posé dans `set`.
		 */
		NKENTSEU_NKGUI_API_INLINE bool NkGuiHasFlag(NkGuiButtonFlags set, NkGuiButtonFlags f) noexcept {
			return (static_cast<uint32>(set) & static_cast<uint32>(f)) != 0;
		}

		// ── Fenêtres flottantes (Begin/End) : multi-fenêtres dans la fenêtre OS ─
		/**
		 * @enum NkGuiWindowFlags
		 * @brief Options d'une fenêtre flottante (Begin/End), en masque de bits.
		 */
		enum class NkGuiWindowFlags : uint32 {
			NK_GuiWindowFlags_None = 0, ///< Aucune option de fenêtre.
			NK_GuiWindowFlags_No_Resize = 1 << 0,	 ///< pas de redimensionnement
			NK_GuiWindowFlags_No_Move = 1 << 1,		 ///< pas de déplacement (barre de titre figée)
			NK_GuiWindowFlags_No_Collapse = 1 << 2,	 ///< pas de bouton repli
			NK_GuiWindowFlags_No_Title_Bar = 1 << 3, ///< pas de barre de titre
			NK_GuiWindowFlags_No_Close = 1 << 4,	 ///< pas de bouton fermer (même si `open` fourni)
			NK_GuiWindowFlags_No_Scrollbar = 1 << 5	 ///< pas de barre de défilement externe (molette conservée)
		};

		/**
		 * @fn operator|
		 * @brief Réunit deux masques d'options de fenêtre.
		 * @param a Premier masque.
		 * @param b Second masque.
		 * @return Le OU des deux masques.
		 */
		NKENTSEU_NKGUI_API_INLINE NkGuiWindowFlags operator|(NkGuiWindowFlags a, NkGuiWindowFlags b) noexcept {
			return static_cast<NkGuiWindowFlags>(static_cast<uint32>(a) | static_cast<uint32>(b));
		}

		/**
		 * @fn NkGuiHasWinFlag
		 * @brief Indique si un masque d'options de fenêtre contient une option.
		 * @param s Le masque.
		 * @param f L'option cherchée.
		 * @return Vrai si un bit de `f` est posé dans `s`.
		 */
		NKENTSEU_NKGUI_API_INLINE bool NkGuiHasWinFlag(NkGuiWindowFlags s, NkGuiWindowFlags f) noexcept {
			return (static_cast<uint32>(s) & static_cast<uint32>(f)) != 0;
		}

		// État PERSISTANT d'une fenêtre (position/taille/repli/z-order), gardé par id.
		/**
		 * @struct NkGuiWindowMeta
		 * @brief État persistant d'une fenêtre flottante (position, taille, repli, ordre, ancrage), gardé par son id.
		 */
		struct NkGuiWindowMeta {
				NkGuiId id = NKGUI_ID_NONE; ///< Identifiant de la fenêtre.
				NkRect rect = {60.f, 60.f, 320.f, 220.f}; ///< Position et taille de la fenêtre.
				bool collapsed = false; ///< Vrai si la fenêtre est repliée.
				bool init = false; ///< rect déjà initialisé (1re apparition)
				int32 zOrder = 0; ///< Rang d'empilement, le plus grand au-dessus.
				// ── Docking ──
				int32 dockNode = -1;					///< feuille de dock où la fenêtre est ancrée (-1 = flottante)
				NkRect dockRect = {0.f, 0.f, 0.f, 0.f}; ///< zone de contenu quand dockée (posée par DockSpace)
				bool dockActiveTab = false;				///< est l'onglet ACTIF de sa feuille ?
				bool hideSingleTab = false; ///< seule dans sa feuille : masque la barre (panneau central uniquement)
				bool closableTab = false;	///< (08/11) l'onglet porte une croix (OPT-IN de l'app :
											///< DockWindowClosableTab) ; un clic la rend dans ctx.dockTabCloseWin
				NkRect tabCloseRect = {0.f, 0.f, 0.f,
									   0.f}; ///< (08/11) la croix telle que dessinee (bancs : DockWindowTabCloseRect)
				bool tabCloseSeen = false;	 ///< (08/11) la croix a ete dessinee depuis la derniere lecture
				NkRect floatRect = {60.f, 60.f, 320.f, 220.f}; ///< taille mémorisée pour le désancrage
				char title[48] = {}; ///< titre copié (les onglets de dock en ont besoin avant Begin)
				int32 hostRoot = -1; ///< #3 : si >=0, cette fenêtre est un HÔTE de dock flottant (rend l'arbre)
				NkRect hostRect = {80.f, 80.f, 360.f, 240.f}; ///< rect flottant de l'hôte
				NkGuiId dockHost =
					NKGUI_ID_NONE;		   ///< #3 : hôte flottant où cette fenêtre est ancrée (NONE = central/aucun)
				bool hostRendered = false; ///< #3 : chrome+arbre de l'hôte déjà dessinés cette frame ?
				int32 frameDL = -1;		   ///< #3 : slot winDL de l'hôte cette frame (-1 = pas encore alloué)
				int32 dockDL = -1; ///< draw-list où DockRenderNode a peint le FOND de cet onglet (-1 = central/dl) : le
								   ///< contenu DOIT s'y dessiner
		};

		// Nœud de l'arbre de DOCK : SPLIT (2 enfants, axe + ratio + splitter) ou
		// FEUILLE (fenêtres ancrées en onglets). Rects recalculés chaque frame.
		/**
		 * @struct NkGuiDockNode
		 * @brief Nœud de l'arbre d'ancrage : séparation en deux enfants (axe, proportion) ou feuille (fenêtres en
		 * onglets).
		 * @note Les rectangles sont recalculés à chaque image.
		 */
		struct NkGuiDockNode {
				uint8 kind = 0;		   ///< 0 = vide, 1 = split, 2 = feuille
				bool vertical = false; ///< split : true = gauche|droite, false = haut|bas
				float32 ratio = 0.5f;  ///< fraction du 1er enfant
				int32 child0 = -1; ///< Indice du premier noeud fils, -1 si aucun.
				int32 child1 = -1; ///< Indice du second noeud fils, -1 si aucun.
				int32 parent = -1; ///< Indice du noeud parent, -1 pour la racine.
				NkGuiId windows[8] = {}; ///< feuille : fenêtres ancrées (onglets)
				int32 winCount = 0; ///< Nombre de fenêtres ancrées dans le noeud.
				int32 activeTab = 0; ///< Indice de l'onglet actif.
				NkRect rect = {0.f, 0.f, 0.f, 0.f}; ///< Rectangle du noeud.
		};

		// ── Hook de style : override de DESSIN par widget ─────────────────────
		// L'app enregistre `ctx.styleFn` ; pour chaque élément visuel, NKGui l'appelle
		// AVANT le rendu par défaut. Si le callback retourne true, il a dessiné lui-même
		// (le défaut est sauté) → re-skin TOTAL sans toucher la logique du widget.
		/**
		 * @enum NkGuiStyleKind
		 * @brief L'élément visuel proposé au crochet de style (`ctx.styleFn`) avant son rendu par défaut.
		 */
		enum class NkGuiStyleKind : uint8 {
			NK_GuiStyleKind_Button = 0,	 ///< cadre + libellé d'un bouton
			NK_GuiStyleKind_Frame_Bg,	 ///< fond d'un champ/cadre (input, slider track…)
			NK_GuiStyleKind_Check_Mark,	 ///< case à cocher (boîte + coche)
			NK_GuiStyleKind_Header,		 ///< bandeau (TreeNode, en-tête de panneau)
			NK_GuiStyleKind_Selectable,	 ///< ligne sélectionnable (liste/arbre)
			NK_GuiStyleKind_Dock_Target, ///< pastille/ligne de cible d'ancrage (docking) : `value` = direction
			NK_GuiStyleKind_Count ///< Nombre de genres d'éléments stylables.
		};

		/**
		 * @struct NkGuiStyleItem
		 * @brief Ce que le crochet de style reçoit pour un élément : sa nature, son rectangle, son id, son libellé et
		 * ses états.
		 * @note Si le crochet rend vrai, il a dessiné lui-même et le rendu par défaut est sauté.
		 */
		struct NkGuiStyleItem {
				NkGuiStyleKind kind = NkGuiStyleKind::NK_GuiStyleKind_Button; ///< Genre de l'élément à peindre.
				NkRect rect = {0.f, 0.f, 0.f, 0.f}; ///< Rectangle de l'élément.
				NkGuiId id = NKGUI_ID_NONE; ///< Identifiant du widget.
				const char *label = nullptr; ///< Libellé, ou nul.
				bool hovered = false; ///< Vrai si l'élément est survolé.
				bool active = false; ///< pressé / en cours d'édition / cible visée
				bool selected = false; ///< Vrai si l'élément est sélectionné.
				bool disabled = false; ///< Vrai si l'élément est désactivé.
				int32 value = 0; ///< donnée par type (DockTarget : 0=onglet,1=G,2=D,3=H,4=B,5=bord)
		};

		// ── Helpers géométriques de base ──────────────────────────────────────
		/**
		 * @fn NkGuiRectContains
		 * @brief Indique si un point est dans un rectangle (bords gauche et haut inclus, droit et bas exclus).
		 * @param r Le rectangle.
		 * @param p Le point.
		 * @return Vrai si le point est dedans.
		 */
		NKENTSEU_NKGUI_API_INLINE bool NkGuiRectContains(const NkRect &r, const NkVec2 &p) noexcept {
			return p.x >= r.x && p.x < r.x + r.w && p.y >= r.y && p.y < r.y + r.h;
		}

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUITYPES_H__
