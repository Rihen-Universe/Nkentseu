// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NkUITheme.h
// @Brief   Thème NkUI — couleurs, mesures, polices, animations.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// @Design
//  NkUITheme contient TOUTES les valeurs visuelles de l'interface.
//  Il peut être :
//    - Construit manuellement (valeurs C++)
//    - Chargé depuis un fichier JSON (via NkUIThemeJSON)
//    - Hot-reloadé en runtime (NkUITheme::LoadJSON retourne un nouveau thème)
//
//  NkUIStyle est le style calculé d'un widget spécifique.
//  Il hérite du thème mais peut être surchargé localement via NkUI::PushStyle().
//
//  ShapeOverride : l'utilisateur peut enregistrer un callback pour dessiner
//  n'importe quel widget d'une façon entièrement personnalisée, sans toucher
//  au reste du système.
// -----------------------------------------------------------------------------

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
				// Fond
				NkColor bgPrimary = NkColor::GrayValue(245);
				NkColor bgSecondary = NkColor::GrayValue(235);
				NkColor bgTertiary = NkColor::GrayValue(220);
				NkColor bgWindow = NkColor::GrayValue(250);
				NkColor bgPopup = NkColor::GrayValue(252);
				NkColor bgHeader = NkColor::GrayValue(60);

				// Bordures
				NkColor border = NkColor::GrayValue(200);
				NkColor borderFocus = {0, 120, 255, 255};
				NkColor borderHover = NkColor::GrayValue(170);

				// Texte
				NkColor textPrimary = NkColor::GrayValue(20);
				NkColor textSecondary = NkColor::GrayValue(100);
				NkColor textDisabled = NkColor::GrayValue(180);
				NkColor textOnAccent = NkColor::White;

				// Accents
				NkColor accent = {0, 120, 255, 255};
				NkColor accentHover = {0, 100, 230, 255};
				NkColor accentActive = {0, 80, 200, 255};
				NkColor accentDisabled = NkColor::GrayValue(180);

				// Widgets
				NkColor buttonBg = NkColor::GrayValue(230);
				NkColor buttonHover = NkColor::GrayValue(215);
				NkColor buttonActive = NkColor::GrayValue(195);
				NkColor buttonText = NkColor::GrayValue(20);
				NkColor checkBg = NkColor::White;
				NkColor checkMark = {0, 120, 255, 255};
				NkColor sliderTrack = NkColor::GrayValue(210);
				NkColor sliderThumb = {0, 120, 255, 255};
				NkColor inputBg = NkColor::White;
				NkColor inputText = NkColor::GrayValue(20);
				NkColor inputPlaceholder = NkColor::GrayValue(160);
				NkColor inputCursor = {0, 120, 255, 255};
				NkColor inputSelection = {0, 120, 255, 80};
				NkColor scrollBg = NkColor::GrayValue(230);
				NkColor scrollThumb = NkColor::GrayValue(180);
				NkColor scrollThumbHov = NkColor::GrayValue(150);

				// Fenêtres / Dock
				NkColor titleBarBg = NkColor::GrayValue(55);
				NkColor titleBarActive = NkColor::GrayValue(40);
				NkColor titleBarText = NkColor::White;
				NkColor titleBarBtn = NkColor::GrayValue(120);
				NkColor titleBarBtnHov = NkColor::GrayValue(160);
				NkColor separator = NkColor::GrayValue(200);
				NkColor dockZone = {0, 120, 255, 60};
				NkColor dockZoneBorder = {0, 120, 255, 200};
				NkColor tabBg = NkColor::GrayValue(225);
				NkColor tabActive = NkColor::GrayValue(250);
				NkColor tabText = NkColor::GrayValue(60);
				NkColor tabActiveText = NkColor::GrayValue(20);

				// États spéciaux
				NkColor success = {40, 180, 40, 255};
				NkColor warning = {220, 160, 0, 255};
				NkColor danger = {220, 50, 50, 255};
				NkColor info = {0, 120, 255, 255};
				NkColor tooltip = NkColor::GrayValue(50);
				NkColor tooltipText = NkColor::White;
				NkColor overlay = NkColor::GrayValue(0, 160);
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
				// Padding intérieur des widgets
				float32 paddingX = 10.f;
				float32 paddingY = 6.f;

				// Espacement entre widgets dans un layout
				float32 spacingX = 8.f;
				float32 spacingY = 6.f;
				float32 itemSpacing = 6.f;
				float32 sectionSpacing = 14.f;

				// Coins arrondis
				float32 cornerRadius = 5.f;
				float32 cornerRadiusLg = 9.f;
				float32 cornerRadiusSm = 3.f;

				// Bordures
				float32 borderWidth = 1.f;
				float32 borderWidthFocus = 2.f;

				// Hauteurs standard
				float32 itemHeight = 28.f;
				float32 itemHeightSm = 22.f;
				float32 itemHeightLg = 36.f;

				// Fenêtres
				float32 titleBarHeight = 32.f;
				float32 titleBarPadX = 12.f;
				float32 scrollbarWidth = 12.f;
				float32 scrollbarMinLen = 20.f;
				float32 resizeBorder = 6.f;
				float32 windowPadX = 12.f;
				float32 windowPadY = 8.f;
				float32 windowMinW = 100.f;
				float32 windowMinH = 60.f;

				// Dock
				float32 dockZoneSize = 60.f; // zone de dépôt
				float32 dockTabHeight = 28.f;
				float32 dockSplitW = 4.f;

				// Widgets spécifiques
				float32 checkboxSize = 16.f;
				float32 radioSize = 16.f;
				float32 sliderThumbW = 14.f;
				float32 sliderTrackH = 4.f;
				float32 colorPickerW = 200.f;
				float32 comboArrowW = 22.f;
				float32 treeIndent = 18.f;
				float32 tooltipDelay = 0.5f; // secondes
				float32 tooltipPadX = 8.f;
				float32 tooltipPadY = 5.f;
		};

		// ============================================================
		// Polices (références — résolues par NkUIFont)
		// ============================================================

		/**
		 * @struct NkUIFontDef
		 * @brief Une police du thème : famille (nom ou chemin), taille en pixels, gras, italique, interligne (facteur)
		 *       et espacement des lettres.
		 */
		struct NKUI_API NkUIFontDef {
				char family[64] = "sans-serif"; // nom ou chemin
				float32 size = 14.f;
				bool bold = false;
				bool italic = false;
				float32 lineHeight = 1.3f;
				float32 letterSpacing = 0.f;
		};

		/**
		 * @struct NkUIFonts
		 * @brief Les polices nommées d'un thème : corps (14 px), petite (11 px), grande (17 px), titre (16 px gras),
		 *       chasse fixe (13 px) et icônes.
		 */
		struct NKUI_API NkUIFonts {
				NkUIFontDef body;
				NkUIFontDef small = {.size = 11.f};
				NkUIFontDef large = {.size = 17.f};
				NkUIFontDef heading = {.size = 16.f, .bold = true};
				NkUIFontDef mono = {.family = "monospace", .size = 13.f};
				NkUIFontDef icon = {}; // police d'icônes (optionnel)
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
				float32 hoverDuration = 0.12f;
				float32 pressDuration = 0.08f;
				float32 openDuration = 0.18f;
				float32 closeDuration = 0.14f;
				float32 scrollDuration = 0.25f;

				// Easing : 0=linear, 1=ease-in, 2=ease-out, 3=ease-in-out
				uint8 hoverEasing = 2;
				uint8 openEasing = 3;
				bool enabled = true;
		};

		// ============================================================
		// NkUITheme — thème complet
		// ============================================================

		/**
		 * @struct NkUITheme
		 * @brief Un thème complet : nom, mode sombre, couleurs, mesures, polices et animations. Il se passe
		 *       à NkUIContext::SetTheme.
		 */
		struct NKUI_API NkUITheme {
				char name[64] = "NkDefault";
				bool darkMode = false;
				NkUIColorPalette colors;
				NkUIMetrics metrics;
				NkUIFonts fonts;
				NkUIAnimDef anim;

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
		// NkUIWidgetType — liste de tous les types de widgets
		// ============================================================

		/**
		 * @enum NkUIWidgetType
		 * @brief Les familles de widgets que le thème sait habiller (bouton, case, curseur, champ, menu...) ;
		 * NK_UIWidgetType_Count donne leur nombre.
		 */
		enum class NkUIWidgetType : uint8 {
			NK_UIWidgetType_None = 0,
			NK_UIWidgetType_Button,
			NK_UIWidgetType_Button_Small,
			NK_UIWidgetType_Button_Large,
			NK_UIWidgetType_Checkbox,
			NK_UIWidgetType_Radio,
			NK_UIWidgetType_Toggle,
			NK_UIWidgetType_Slider_Float,
			NK_UIWidgetType_Slider_Int,
			NK_UIWidgetType_Slider_Float2,
			NK_UIWidgetType_Input_Text,
			NK_UIWidgetType_Input_Int,
			NK_UIWidgetType_Input_Float,
			NK_UIWidgetType_Input_Multiline,
			NK_UIWidgetType_Combo,
			NK_UIWidgetType_Combo_Multi,
			NK_UIWidgetType_List_Box,
			NK_UIWidgetType_Tree_Node,
			NK_UIWidgetType_Tree_Leaf,
			NK_UIWidgetType_Table,
			NK_UIWidgetType_Table_Row,
			NK_UIWidgetType_Table_Cell,
			NK_UIWidgetType_Progress_Bar,
			NK_UIWidgetType_Progress_Circle,
			NK_UIWidgetType_Separator,
			NK_UIWidgetType_Spacer,
			NK_UIWidgetType_Label,
			NK_UIWidgetType_Label_Small,
			NK_UIWidgetType_Label_Large,
			NK_UIWidgetType_Image,
			NK_UIWidgetType_Canvas,
			NK_UIWidgetType_Color_Picker,
			NK_UIWidgetType_Color_Button,
			NK_UIWidgetType_Scrollbar,
			NK_UIWidgetType_Title_Bar,
			NK_UIWidgetType_Close_Button,
			NK_UIWidgetType_Min_Button,
			NK_UIWidgetType_Max_Button,
			NK_UIWidgetType_Tab,
			NK_UIWidgetType_Tab_Bar,
			NK_UIWidgetType_Menu_Bar,
			NK_UIWidgetType_Menu_Item,
			NK_UIWidgetType_Menu,
			NK_UIWidgetType_Tooltip,
			NK_UIWidgetType_Modal,
			NK_UIWidgetType_Custom,
			NK_UIWidgetType_Count
		};

		// ============================================================
		// NkUIWidgetState — état combiné d'un widget
		// ============================================================

		/**
		 * @enum NkUIWidgetState
		 * @brief L'état d'un widget, en drapeaux combinables par operator| : survolé, actif, focalisé, désactivé,
		 *       sélectionné, coché.
		 */
		enum class NkUIWidgetState : uint8 {
			NK_UIWidgetState_Normal = 0,
			NK_UIWidgetState_Hovered = 1 << 0,
			NK_UIWidgetState_Active = 1 << 1,
			NK_UIWidgetState_Focused = 1 << 2,
			NK_UIWidgetState_Disabled = 1 << 3,
			NK_UIWidgetState_Selected = 1 << 4,
			NK_UIWidgetState_Checked = 1 << 5,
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
