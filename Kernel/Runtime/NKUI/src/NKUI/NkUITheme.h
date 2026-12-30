/**
 * @file NkUITheme.h
 * @brief Thème NkUI : couleurs, mesures, polices, animations.
 * @details @Design
 *          NkUITheme contient TOUTES les valeurs visuelles de l'interface.
 *          Il peut être :
 *            - Construit manuellement (valeurs C++)
 *            - Chargé depuis un fichier JSON (via NkUIThemeJSON)
 *            - Hot-reloadé en runtime (NkUITheme::LoadJSON retourne un nouveau thème)
 *
 *          NkUIStyle est le style calculé d'un widget spécifique.
 *          Il hérite du thème mais peut être surchargé localement via NkUI::PushStyle().
 *
 *          ShapeOverride : l'utilisateur peut enregistrer un callback pour dessiner
 *          n'importe quel widget d'une façon entièrement personnalisée, sans toucher
 *          au reste du système.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUITHEME_H__
#define __NKENTSEU_NKUI_NKUITHEME_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Theme, palette, metrics and animation tuning structures.
 * Main data: Colors, spacing, radii, typography and style knobs.
 * Change this file when: You add style options or theme presets.
 */

#include "NKUI/NkUIExport.h"

namespace nkentseu {
	namespace nkui {
		// ============================================================
		// Palette de couleurs sémantiques
		// ============================================================

		/**
		 * @struct NkUIColorPalette
		 * @brief Les couleurs d'un thème : fonds, textes, accent, bordures et couleurs de chaque famille de widgets ;
		 *       les valeurs par défaut forment le thème clair.
		 */
		struct NKUI_API NkUIColorPalette {
				/// @brief Fond
				NkColor bgPrimary = NkColor::GrayValue(245);
				NkColor bgSecondary = NkColor::GrayValue(235); ///< fond secondaire
				NkColor bgTertiary = NkColor::GrayValue(220); ///< fond tertiaire
				NkColor bgWindow = NkColor::GrayValue(250); ///< fond des fenêtres
				NkColor bgPopup = NkColor::GrayValue(252); ///< fond des popups
				NkColor bgHeader = NkColor::GrayValue(60); ///< fond des en-têtes

				/// @brief Bordures
				NkColor border = NkColor::GrayValue(200);
				NkColor borderFocus = {0, 120, 255, 255}; ///< bordure de l'élément qui a le focus
				NkColor borderHover = NkColor::GrayValue(170); ///< bordure au survol

				/// @brief Texte
				NkColor textPrimary = NkColor::GrayValue(20);
				NkColor textSecondary = NkColor::GrayValue(100); ///< texte secondaire
				NkColor textDisabled = NkColor::GrayValue(180); ///< texte désactivé
				NkColor textOnAccent = NkColor::White; ///< texte posé sur la couleur d'accent

				/// @brief Accents
				NkColor accent = {0, 120, 255, 255};
				NkColor accentHover = {0, 100, 230, 255}; ///< accent au survol
				NkColor accentActive = {0, 80, 200, 255}; ///< accent à l'appui
				NkColor accentDisabled = NkColor::GrayValue(180); ///< accent désactivé

				/// @brief Widgets
				NkColor buttonBg = NkColor::GrayValue(230);
				NkColor buttonHover = NkColor::GrayValue(215); ///< bouton au survol
				NkColor buttonActive = NkColor::GrayValue(195); ///< bouton appuyé
				NkColor buttonText = NkColor::GrayValue(20); ///< texte des boutons
				NkColor checkBg = NkColor::White; ///< fond des cases à cocher
				NkColor checkMark = {0, 120, 255, 255}; ///< coche
				NkColor sliderTrack = NkColor::GrayValue(210); ///< rail du curseur
				NkColor sliderThumb = {0, 120, 255, 255}; ///< bouton du curseur
				NkColor inputBg = NkColor::White; ///< fond des champs de saisie
				NkColor inputText = NkColor::GrayValue(20); ///< texte des champs de saisie
				NkColor inputPlaceholder = NkColor::GrayValue(160); ///< texte d'invite d'un champ vide
				NkColor inputCursor = {0, 120, 255, 255}; ///< curseur de saisie
				NkColor inputSelection = {0, 120, 255, 80}; ///< fond du texte sélectionné
				NkColor scrollBg = NkColor::GrayValue(230); ///< fond des barres de défilement
				NkColor scrollThumb = NkColor::GrayValue(180); ///< poignée de défilement
				NkColor scrollThumbHov = NkColor::GrayValue(150); ///< poignée de défilement au survol

				/// @brief Fenêtres / Dock
				NkColor titleBarBg = NkColor::GrayValue(55);
				NkColor titleBarActive = NkColor::GrayValue(40); ///< barre de titre de la fenêtre active
				NkColor titleBarText = NkColor::White; ///< texte de la barre de titre
				NkColor titleBarBtn = NkColor::GrayValue(120); ///< boutons de la barre de titre
				NkColor titleBarBtnHov = NkColor::GrayValue(160); ///< bouton de la barre de titre au survol
				NkColor separator = NkColor::GrayValue(200); ///< séparateurs
				NkColor dockZone = {0, 120, 255, 60}; ///< zone de dépôt d'un arrimage
				NkColor dockZoneBorder = {0, 120, 255, 200}; ///< bordure de la zone de dépôt
				NkColor tabBg = NkColor::GrayValue(225); ///< fond d'un onglet
				NkColor tabActive = NkColor::GrayValue(250); ///< fond de l'onglet actif
				NkColor tabText = NkColor::GrayValue(60); ///< texte d'un onglet
				NkColor tabActiveText = NkColor::GrayValue(20); ///< texte de l'onglet actif

				/// @brief États spéciaux
				NkColor success = {40, 180, 40, 255};
				NkColor warning = {220, 160, 0, 255}; ///< avertissement
				NkColor danger = {220, 50, 50, 255}; ///< danger
				NkColor info = {0, 120, 255, 255}; ///< information
				NkColor tooltip = NkColor::GrayValue(50); ///< fond des infobulles
				NkColor tooltipText = NkColor::White; ///< texte des infobulles
				NkColor overlay = NkColor::GrayValue(0, 160); ///< voile posé derrière une fenêtre modale
		};

		// ============================================================
		// Mesures (espacements, tailles, coins)
		// ============================================================

		/**
		 * @struct NkUIMetrics
		 * @brief Les mesures d'un thème, en pixels : marges intérieures, espacements, rayons des coins, épaisseurs,
		 *       hauteurs des widgets.
		 */
		struct NKUI_API NkUIMetrics {
				/// @brief Padding intérieur des widgets
				float32 paddingX = 10.f;
				float32 paddingY = 6.f; ///< marge intérieure verticale

				/// @brief Espacement entre widgets dans un layout
				float32 spacingX = 8.f;
				float32 spacingY = 6.f; ///< espacement vertical entre widgets
				float32 itemSpacing = 6.f; ///< espacement entre éléments
				float32 sectionSpacing = 14.f; ///< espacement entre sections

				/// @brief Coins arrondis
				float32 cornerRadius = 5.f;
				float32 cornerRadiusLg = 9.f; ///< rayon des grands coins
				float32 cornerRadiusSm = 3.f; ///< rayon des petits coins

				/// @brief Bordures
				float32 borderWidth = 1.f;
				float32 borderWidthFocus = 2.f; ///< épaisseur de la bordure de focus

				/// @brief Hauteurs standard
				float32 itemHeight = 28.f;
				float32 itemHeightSm = 22.f; ///< hauteur d'un petit élément
				float32 itemHeightLg = 36.f; ///< hauteur d'un grand élément

				/// @brief Fenêtres
				float32 titleBarHeight = 32.f;
				float32 titleBarPadX = 12.f; ///< marge horizontale de la barre de titre
				float32 scrollbarWidth = 12.f; ///< largeur des barres de défilement
				float32 scrollbarMinLen = 20.f; ///< longueur minimale de la poignée de défilement
				float32 resizeBorder = 6.f; ///< largeur de la bande de redimensionnement
				float32 windowPadX = 12.f; ///< marge horizontale des fenêtres
				float32 windowPadY = 8.f; ///< marge verticale des fenêtres
				float32 windowMinW = 100.f; ///< largeur minimale d'une fenêtre
				float32 windowMinH = 60.f; ///< hauteur minimale d'une fenêtre

				// Dock
				float32 dockZoneSize = 60.f; ///< zone de dépôt
				float32 dockTabHeight = 28.f; ///< hauteur des onglets d'arrimage
				float32 dockSplitW = 4.f; ///< largeur de la séparation entre deux zones arrimées

				/// @brief Widgets spécifiques
				float32 checkboxSize = 16.f;
				float32 radioSize = 16.f; ///< diamètre d'un bouton radio
				float32 sliderThumbW = 14.f; ///< largeur du bouton d'un curseur
				float32 sliderTrackH = 4.f; ///< hauteur du rail d'un curseur
				float32 colorPickerW = 200.f; ///< largeur du sélecteur de couleur
				float32 comboArrowW = 22.f; ///< largeur de la flèche d'une liste déroulante
				float32 treeIndent = 18.f; ///< retrait d'un niveau d'arbre
				float32 tooltipDelay = 0.5f; ///< secondes
				float32 tooltipPadX = 8.f; ///< marge horizontale d'une infobulle
				float32 tooltipPadY = 5.f; ///< marge verticale d'une infobulle
		};

		// ============================================================
		// Polices (références : résolues par NkUIFont)
		// ============================================================

		/**
		 * @struct NkUIFontDef
		 * @brief Une police du thème : famille (nom ou chemin), taille en pixels, gras, italique, interligne (facteur)
		 *       et espacement des lettres.
		 */
		struct NKUI_API NkUIFontDef {
				/// @brief nom de la famille ou chemin du fichier
				char family[64] = "sans-serif"; // nom ou chemin
				float32 size = 14.f; ///< taille en pixels
				bool bold = false; ///< gras
				bool italic = false; ///< italique
				float32 lineHeight = 1.3f; ///< interligne, en facteur de la taille
				float32 letterSpacing = 0.f; ///< espacement ajouté entre les lettres
		};

		/**
		 * @struct NkUIFonts
		 * @brief Les polices nommées d'un thème : corps (14 px), petite (11 px), grande (17 px), titre (16 px gras),
		 *       chasse fixe (13 px) et icônes.
		 */
		struct NKUI_API NkUIFonts {
				NkUIFontDef body; ///< police du corps
				NkUIFontDef small = {.size = 11.f}; ///< petite police
				NkUIFontDef large = {.size = 17.f}; ///< grande police
				NkUIFontDef heading = {.size = 16.f, .bold = true}; ///< police des titres
				NkUIFontDef mono = {.family = "monospace", .size = 13.f}; ///< police à chasse fixe
				NkUIFontDef icon = {}; ///< police d'icônes (optionnel)
		};

		// ============================================================
		// Animations
		// ============================================================

		/**
		 * @struct NkUIAnimDef
		 * @brief Les durées (en secondes) et courbes des animations des widgets ; la courbe vaut 0 linéaire, 1
		 *       accélérée, 2 ralentie, 3 les deux.
		 */
		struct NKUI_API NkUIAnimDef {
				float32 hoverDuration = 0.12f; ///< durée de la transition au survol, en secondes
				float32 pressDuration = 0.08f; ///< durée de la transition à l'appui, en secondes
				float32 openDuration = 0.18f; ///< durée d'ouverture, en secondes
				float32 closeDuration = 0.14f; ///< durée de fermeture, en secondes
				float32 scrollDuration = 0.25f; ///< durée du défilement animé, en secondes

				/// @brief Easing : 0=linear, 1=ease-in, 2=ease-out, 3=ease-in-out
				uint8 hoverEasing = 2;
				uint8 openEasing = 3; ///< courbe d'ouverture (0 linéaire, 1 départ lent, 2 arrivée lente, 3 les deux)
				bool enabled = true; ///< les animations sont actives
		};

		// ============================================================
		// NkUITheme : thème complet
		// ============================================================

		/**
		 * @struct NkUITheme
		 * @brief Un thème complet : nom, mode sombre, couleurs, mesures, polices et animations. Il se passe
		 *       à NkUIContext::SetTheme.
		 */
		struct NKUI_API NkUITheme {
				char name[64] = "NkDefault"; ///< nom du thème
				bool darkMode = false; ///< le thème est sombre
				NkUIColorPalette colors; ///< les couleurs
				NkUIMetrics metrics; ///< les mesures
				NkUIFonts fonts; ///< les polices
				NkUIAnimDef anim; ///< les animations

				// Thèmes prédéfinis
				/**
				 * @fn Default
				 * @brief Le thème clair par défaut, nommé « NkDefault ».
				 * @return Une copie du thème, avec les valeurs par défaut de chaque structure.
				 */
				static NkUITheme Default() noexcept;
				/**
				 * @fn Dark
				 * @brief Le thème sombre, nommé « NkDark » (darkMode vrai, fonds sombres et textes clairs).
				 * @return Une copie du thème sombre.
				 */
				static NkUITheme Dark() noexcept;
				/**
				 * @fn Minimal
				 * @brief Le thème « NkMinimal » : le thème clair avec des coins de 2 px, des bordures de 1 px et des
				 *       boutons blancs.
				 * @return Une copie du thème minimal.
				 */
				static NkUITheme Minimal() noexcept;
				/**
				 * @fn HighContrast
				 * @brief Le thème « NkHighContrast » : fonds blancs, textes et bordures noirs, accent bleu foncé,
				 *       bordures de 2 px, coins droits.
				 * @return Une copie du thème à fort contraste.
				 */
				static NkUITheme HighContrast() noexcept;
		};

		// ============================================================
		// NkUIWidgetType : liste de tous les types de widgets
		// ============================================================

		/**
		 * @enum NkUIWidgetType
		 * @brief Les familles de widgets que le thème sait habiller (bouton, case, curseur, champ, menu...) ;
		 * NK_UIWidgetType_Count donne leur nombre.
		 */
		enum class NkUIWidgetType : uint8 {
			NK_UIWidgetType_None = 0, ///< aucun widget
			NK_UIWidgetType_Button, ///< bouton
			NK_UIWidgetType_Button_Small, ///< petit bouton
			NK_UIWidgetType_Button_Large, ///< grand bouton
			NK_UIWidgetType_Checkbox, ///< case à cocher
			NK_UIWidgetType_Radio, ///< bouton radio
			NK_UIWidgetType_Toggle, ///< interrupteur
			NK_UIWidgetType_Slider_Float, ///< curseur à nombre décimal
			NK_UIWidgetType_Slider_Int, ///< curseur à nombre entier
			NK_UIWidgetType_Slider_Float2, ///< curseur à deux nombres décimaux
			NK_UIWidgetType_Input_Text, ///< saisie de texte
			NK_UIWidgetType_Input_Int, ///< saisie d'un entier
			NK_UIWidgetType_Input_Float, ///< saisie d'un nombre décimal
			NK_UIWidgetType_Input_Multiline, ///< saisie sur plusieurs lignes
			NK_UIWidgetType_Combo, ///< liste déroulante
			NK_UIWidgetType_Combo_Multi, ///< liste déroulante à choix multiples
			NK_UIWidgetType_List_Box, ///< liste
			NK_UIWidgetType_Tree_Node, ///< nœud d'arbre
			NK_UIWidgetType_Tree_Leaf, ///< feuille d'arbre
			NK_UIWidgetType_Table, ///< tableau
			NK_UIWidgetType_Table_Row, ///< ligne de tableau
			NK_UIWidgetType_Table_Cell, ///< cellule de tableau
			NK_UIWidgetType_Progress_Bar, ///< barre de progression
			NK_UIWidgetType_Progress_Circle, ///< cercle de progression
			NK_UIWidgetType_Separator, ///< séparateur
			NK_UIWidgetType_Spacer, ///< espace vide
			NK_UIWidgetType_Label, ///< étiquette
			NK_UIWidgetType_Label_Small, ///< petite étiquette
			NK_UIWidgetType_Label_Large, ///< grande étiquette
			NK_UIWidgetType_Image, ///< image
			NK_UIWidgetType_Canvas, ///< surface de dessin
			NK_UIWidgetType_Color_Picker, ///< sélecteur de couleur
			NK_UIWidgetType_Color_Button, ///< bouton de couleur
			NK_UIWidgetType_Scrollbar, ///< barre de défilement
			NK_UIWidgetType_Title_Bar, ///< barre de titre
			NK_UIWidgetType_Close_Button, ///< bouton de fermeture
			NK_UIWidgetType_Min_Button, ///< bouton de réduction
			NK_UIWidgetType_Max_Button, ///< bouton d'agrandissement
			NK_UIWidgetType_Tab, ///< onglet
			NK_UIWidgetType_Tab_Bar, ///< barre d'onglets
			NK_UIWidgetType_Menu_Bar, ///< barre de menus
			NK_UIWidgetType_Menu_Item, ///< élément de menu
			NK_UIWidgetType_Menu, ///< menu
			NK_UIWidgetType_Tooltip, ///< infobulle
			NK_UIWidgetType_Modal, ///< fenêtre modale
			NK_UIWidgetType_Custom, ///< widget de l'application
			NK_UIWidgetType_Count ///< nombre de genres (pas un genre)
		};

		// ============================================================
		// NkUIWidgetState : état combiné d'un widget
		// ============================================================

		/**
		 * @enum NkUIWidgetState
		 * @brief L'état d'un widget, en drapeaux combinables par operator| : survolé, actif, focalisé, désactivé,
		 *       sélectionné, coché.
		 */
		enum class NkUIWidgetState : uint8 {
			NK_UIWidgetState_Normal = 0, ///< état ordinaire
			NK_UIWidgetState_Hovered = 1 << 0, ///< survolé
			NK_UIWidgetState_Active = 1 << 1, ///< appuyé
			NK_UIWidgetState_Focused = 1 << 2, ///< a le focus clavier
			NK_UIWidgetState_Disabled = 1 << 3, ///< désactivé
			NK_UIWidgetState_Selected = 1 << 4, ///< sélectionné
			NK_UIWidgetState_Checked = 1 << 5, ///< coché
		};

		// Opérateur OU binaire pour NkUIWidgetState
		/**
		 * @fn operator|
		 * @brief Réunit deux ensembles de drapeaux d'état.
		 * @param a Premier ensemble.
		 * @param b Second ensemble.
		 * @return Les drapeaux de a et de b.
		 */
		NKUI_INLINE NkUIWidgetState operator|(NkUIWidgetState a, NkUIWidgetState b) noexcept {
			return static_cast<NkUIWidgetState>(static_cast<uint8>(a) | static_cast<uint8>(b));
		}

		// Vérifie si un état contient un drapeau donné
		/**
		 * @fn HasState
		 * @brief Dit si un état porte un drapeau.
		 * @param s L'état à tester.
		 * @param flag Le drapeau (ou les drapeaux) cherché.
		 * @return Vrai si au moins un bit de flag est présent dans s.
		 */
		NKUI_INLINE bool HasState(NkUIWidgetState s, NkUIWidgetState flag) noexcept {
			return (static_cast<uint8>(s) & static_cast<uint8>(flag)) != 0;
		}

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUITHEME_H__
