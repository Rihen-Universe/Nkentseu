/**
 * @file NkUIMenu.h
 * @brief MenuBar, Menu, MenuItem, ContextMenu, Popup, Modal.
 * @design Trois niveaux de menus :
 *           MenuBar : barre horizontale en haut de l'application
 *           Menu : menu déroulant vertical (depuis MenuBar ou clic droit)
 *           MenuItem : entrée de menu (label, raccourci, sous-menu, séparateur)
 *
 *         Popups :
 *           BeginPopup / EndPopup : popup non-modal (se ferme au clic extérieur)
 *           BeginModal / EndModal : dialogue modal (overlay, bloque l'UI)
 *           OpenPopup / ClosePopup : contrôle programmatique
 *
 *         Tous les menus sont rendus sur le layer LAYER_POPUPS (au-dessus de tout).
 *
 *         Usage :
 *           if (NkUIMenu::BeginMenuBar(ctx, dl, font, {0,0,1280,25})) {
 *               if (NkUIMenu::BeginMenu(ctx, dl, font, "Fichier")) {
 *                   if (NkUIMenu::MenuItem(ctx, dl, font, "Nouveau", "Ctrl+N")) { ... }
 *                   if (NkUIMenu::MenuItem(ctx, dl, font, "Ouvrir", "Ctrl+O")) { ... }
 *                   NkUIMenu::Separator(ctx, dl);
 *                   if (NkUIMenu::MenuItem(ctx, dl, font, "Quitter", "Alt+F4")) { quit=true; }
 *                   NkUIMenu::EndMenu(ctx);
 *               }
 *               NkUIMenu::EndMenuBar(ctx);
 *           }
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIMENU_H__
#define __NKENTSEU_NKUI_NKUIMENU_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Menu bar, menu, popup and modal API declarations.
 * Main data: Menu stack state and menu item contracts.
 * Change this file when: Menu APIs or menu state model must evolve.
 */
#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIFont.h"
#include "NKUI/NkUILayout.h"

namespace nkentseu {
	namespace nkui {

		// ─────────────────────────────────────────────────────────────────────────────
		//  État d'un menu déroulant
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUIMenuState
		 * @brief L'état d'un menu déroulant : identifiant, rectangle du bouton qui l'ouvre, rectangle du panneau,
		 *        ouvert ou non, animation d'ouverture, profondeur (0 = barre de menus) et nombre d'éléments.
		 */
		struct NkUIMenuState {
				NkUIID id = 0; ///< identifiant du menu
				NkRect rect = {};	   ///< rect du bouton qui a ouvert ce menu
				NkRect panelRect = {}; ///< rect du panneau déroulant
				bool open = false; ///< le menu est déroulé
				float32 openAnim = 0.f; ///< avancement de l'animation d'ouverture
				int32 depth = 0;	 ///< profondeur (0 = menubar, 1 = sous-menu, etc.)
				int32 itemCount = 0; ///< ← AJOUTER
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  NkUIMenu : API statique (immédiat-mode)
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUIMenu
		 * @brief Menus en mode immédiat : barre de menus, menus déroulants et sous-menus, éléments, menus contextuels,
		 *        fenêtres surgissantes et modale. Fonctions statiques ; l'état des menus ouverts est gardé par NKUI,
		 *        une seule barre de menus à la fois.
		 */
		struct NKUI_API NkUIMenu {
				// ── MenuBar ───────────────────────────────────────────────────────────────
				/**
				 * @fn BeginMenuBar
				 * @brief Ouvre la barre de menus dans le rectangle donné (par exemple {0, 0, largeur, 25}).
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin de la barre.
				 * @param font La police (réservée ; les libellés utilisent celle de BeginMenu).
				 * @param rect Le rectangle de la barre, en pixels.
				 * @return Toujours vrai. Échap, ou un clic hors de la barre et des panneaux, ferme tous les menus.
				 */
				static bool BeginMenuBar(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect rect) noexcept;
				/**
				 * @fn EndMenuBar
				 * @brief Ferme la barre de menus ouverte par BeginMenuBar.
				 * @param ctx Le contexte de l'image (non utilisé).
				 */
				static void EndMenuBar(NkUIContext &ctx) noexcept;

				// ── Menu déroulant ────────────────────────────────────────────────────────
				/**
				 * @fn BeginMenu
				 * @brief Ouvre un menu déroulant de la barre, ou un sous-menu quand il est appelé dans un menu ouvert.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 * @param font La police du libellé.
				 * @param label Le libellé, qui sert aussi d'identifiant.
				 * @param enabled Faux pour un menu grisé, qui ne s'ouvre pas.
				 * @return Vrai si le menu est ouvert : remplir ses éléments puis appeler EndMenu ; faux sinon (ne pas
				 *         appeler EndMenu).
				 */
				static bool BeginMenu(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const char *label,
									  bool enabled = true) noexcept;
				/**
				 * @fn EndMenu
				 * @brief Ferme le menu ouvert par un BeginMenu qui a rendu vrai.
				 * @param ctx Le contexte de l'image.
				 */
				static void EndMenu(NkUIContext &ctx) noexcept;

				// ── Items ─────────────────────────────────────────────────────────────────
				/**
				 * @fn MenuItem
				 * @brief Élément cliquable d'un menu, avec son libellé et, au choix, un raccourci affiché et une coche.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin (non utilisée : le panneau du menu est dessiné dans la couche des
				 *           surgissants).
				 * @param font La police du libellé.
				 * @param label Le libellé de l'élément.
				 * @param shortcut Le raccourci affiché à droite (« Ctrl+S »), ou nullptr. Il n'est pas écouté :
				 *                 l'application gère la touche.
				 * @param selected Case à cocher de l'élément, ou nullptr ; une coche est dessinée si *selected est
				 *                 vrai, et la valeur s'inverse au clic.
				 * @param enabled Faux pour un élément grisé, non cliquable.
				 * @return Vrai dans l'image où l'élément est cliqué (tous les menus se ferment alors) ; faux sinon, ou
				 *         hors d'un menu ouvert.
				 */
				static bool MenuItem(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const char *label,
									 const char *shortcut = nullptr, bool *selected = nullptr,
									 bool enabled = true) noexcept;

				/**
				 * @fn Separator
				 * @brief Séparateur horizontal dans un menu.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 */
				static void Separator(NkUIContext &ctx, NkUIDrawList &dl) noexcept;

				// ── Menu contextuel (clic droit) ──────────────────────────────────────────
				/**
				 * @fn OpenContextMenu
				 * @brief Ouvre un menu contextuel à la position de la souris.
				 * @param ctx Le contexte de l'image (la position de la souris est retenue).
				 * @param id Identifiant du menu, le même que pour BeginContextMenu.
				 */
				static void OpenContextMenu(NkUIContext &ctx, const char *id) noexcept;
				/**
				 * @fn BeginContextMenu
				 * @brief Ouvre le menu contextuel id au clic droit, puis le remplit s'il est ouvert ; un clic gauche
				 *        hors du panneau le ferme.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 * @param font La police des libellés.
				 * @param id Identifiant du menu contextuel.
				 * @return Vrai si ce menu est ouvert : remplir ses éléments puis appeler EndContextMenu.
				 */
				static bool BeginContextMenu(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font,
											 const char *id = "##ctx") noexcept;
				/**
				 * @fn EndContextMenu
				 * @brief Ferme le menu contextuel ouvert par un BeginContextMenu qui a rendu vrai.
				 * @param ctx Le contexte de l'image.
				 */
				static void EndContextMenu(NkUIContext &ctx) noexcept;

				// ── Popup ─────────────────────────────────────────────────────────────────
				/**
				 * @fn OpenPopup
				 * @brief Ouvre par le code une fenêtre surgissante, désignée par son identifiant.
				 * @param ctx Le contexte de l'image (la position de la souris est retenue au premier appel).
				 * @param id Identifiant de la fenêtre surgissante, le même que pour BeginPopup.
				 */
				static void OpenPopup(NkUIContext &ctx, const char *id) noexcept;
				/**
				 * @fn ClosePopup
				 * @brief Ferme la fenêtre surgissante la plus récente.
				 * @param ctx Le contexte de l'image (non utilisé).
				 */
				static void ClosePopup(NkUIContext &ctx) noexcept;
				/**
				 * @fn BeginPopup
				 * @brief Ouvre le contenu d'une fenêtre surgissante non modale, ouverte par OpenPopup ; se referme par
				 *        EndPopup.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin (non utilisée : la fenêtre est dessinée dans la couche des surgissants).
				 * @param font La police.
				 * @param id Identifiant de la fenêtre surgissante.
				 * @param size Taille en pixels ; une composante nulle prend 200 de large ou 150 de haut.
				 * @return Vrai si la fenêtre est ouverte : la remplir puis appeler EndPopup ; faux si elle est fermée,
				 *         ou fermée dans l'image par Échap ou un clic au-dehors.
				 */
				static bool BeginPopup(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const char *id,
									   NkVec2 size = {200, 0}) noexcept;
				/**
				 * @fn EndPopup
				 * @brief Termine la fenêtre surgissante ouverte par un BeginPopup qui a rendu vrai.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin (non utilisée).
				 */
				static void EndPopup(NkUIContext &ctx, NkUIDrawList &dl) noexcept;

				// ── Modal ─────────────────────────────────────────────────────────────────
				/**
				 * @fn OpenModal
				 * @brief Ouvre la modale (une seule à la fois dans NKUI).
				 * @param ctx Le contexte de l'image (non utilisé).
				 * @param title Titre de la modale, copié (63 caractères au plus).
				 */
				static void OpenModal(NkUIContext &ctx, const char *title) noexcept;
				/**
				 * @fn BeginModal
				 * @brief Dessine la modale centrée sur un voile qui bloque l'interface dessous ; Échap ou le bouton de
				 *        fermeture de sa barre de titre la ferme.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin (non utilisée : la modale va dans la couche du dessus).
				 * @param font La police du titre.
				 * @param title Titre affiché.
				 * @param open Drapeau d'ouverture tenu par l'appelant, ou nullptr ; vrai l'ouvre, et il passe à faux
				 *             à la fermeture.
				 * @param size Taille de la modale en pixels.
				 * @return Vrai si la modale est ouverte : la remplir puis appeler EndModal ; faux sinon.
				 */
				static bool BeginModal(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const char *title,
									   bool *open = nullptr, NkVec2 size = {400, 200}) noexcept;
				/**
				 * @fn EndModal
				 * @brief Termine la modale ouverte par un BeginModal qui a rendu vrai.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin (non utilisée).
				 */
				static void EndModal(NkUIContext &ctx, NkUIDrawList &dl) noexcept;

				// ── État interne ──────────────────────────────────────────────────────────
				/**
				 * @fn CloseAllMenus
				 * @brief Ferme tous les menus déroulants ouverts.
				 * @param ctx Le contexte de l'image.
				 */
				static void CloseAllMenus(NkUIContext &ctx) noexcept;
				/**
				 * @fn IsAnyMenuOpen
				 * @brief Dit si un menu déroulant est ouvert.
				 * @param ctx Le contexte de l'image (non utilisé).
				 * @return Vrai si au moins un menu déroulant est ouvert.
				 */
				static bool IsAnyMenuOpen(NkUIContext &ctx) noexcept;

			private:
				static constexpr int32 MAX_MENUS = 16;
				static constexpr int32 MAX_POPUPS = 8;
				static constexpr float32 ITEM_H = 26.f;
				static constexpr float32 PANEL_W = 200.f;

				static NkUIMenuState mMenus[MAX_MENUS];
				// Pile runtime des menus actuellement "BeginMenu ouverts" cette frame.
				// Séparée de mMenus (état persistant par ID) pour éviter la corruption d'état.
				static NkUIMenuState *mMenuStack[MAX_MENUS];
				static int32 mMenuDepth;
				// Un seul menu top-level (menubar) peut être ouvert à la fois.
				static NkUIID mOpenTopLevelMenuId;
				static NkRect mMenuBarRect;
				static float32 mMenuBarCursorX;
				static bool mInMenuBar;

				// Stack des popups ouverts
				struct PopupEntry {
						NkUIID id;
						NkVec2 pos;
						NkVec2 size;
						bool open;
				};

				static PopupEntry mPopups[MAX_POPUPS];
				static int32 mPopupDepth;

				static NkRect DrawMenuPanel(NkUIContext &ctx, NkUIDrawList &dl, const NkUIMenuState &ms) noexcept;
				static bool DrawMenuButton(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const char *label,
										   NkRect r, bool open, bool enabled) noexcept;
				static NkRect CalcPanelRect(NkRect trigger, int32 depth, int32 itemCount) noexcept;
		};
	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIMENU_H__
