/**
 * @file NkUIDock.h
 * @brief Systeme de docking NkUI v2 : zones, drag & drop, tabs conditionnels,
 *        split, detach, child docking, surbrillance directionnelle.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIDOCK_H__
#define __NKENTSEU_NKUI_NKUIDOCK_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Docking data structures and docking API.
 * Main data: Dock nodes, split model, tabs conditionnel, child docking, edge highlight.
 * Change this file when: Docking behavior or node model needs extension.
 */
#include "NKUI/NkUIWindow.h"

namespace nkentseu {
	namespace nkui {

		/**
		 * @enum NkUIDockNodeType
		 * @brief La nature d'un nœud d'arrimage : racine, feuille (porte des fenêtres en onglets), ou partage
		 *        horizontal ou vertical en deux enfants.
		 */
		enum class NkUIDockNodeType : uint8 {
			NK_UIDockNodeType_Root = 0, ///< nœud racine de l'arbre
			NK_UIDockNodeType_Leaf, ///< feuille : porte des fenêtres en onglets
			NK_UIDockNodeType_Split_H, ///< partage horizontal en deux enfants
			NK_UIDockNodeType_Split_V ///< partage vertical en deux enfants
		};

		/**
		 * @enum NkUIDockDrop
		 * @brief Où déposer une fenêtre glissée sur un nœud : nulle part, sur un bord (gauche, droite, haut, bas), au
		 *        centre ou en onglet.
		 */
		enum class NkUIDockDrop : uint8 {
			NK_UIDockDrop_None = 0, ///< aucun dépôt
			NK_UIDockDrop_Left, ///< dépôt sur le bord gauche
			NK_UIDockDrop_Right, ///< dépôt sur le bord droit
			NK_UIDockDrop_Top, ///< dépôt sur le bord haut
			NK_UIDockDrop_Bottom, ///< dépôt sur le bord bas
			NK_UIDockDrop_Center, ///< dépôt au centre
			NK_UIDockDrop_Tab ///< dépôt en onglet
		};

		/**
		 * @struct NkUIDockNode
		 * @brief Un nœud de l'arbre d'arrimage : nature, rectangle, part du partage, parent et enfants (indices, -1
		 *        pour aucun), fenêtres en onglets (MAX_WINDOWS, 16, au plus), onglet actif, défilement, et fenêtre
		 *        parente pour un arrimage enfant.
		 */
		struct NKUI_API NkUIDockNode {
				/** @brief Nombre maximal de fenêtres (onglets) dans un nœud. */
				static constexpr int32 MAX_WINDOWS = 16;
				NkUIDockNodeType type = NkUIDockNodeType::NK_UIDockNodeType_Leaf; ///< nature du nœud
				NkRect rect = {}; ///< rectangle occupé à l'écran
				float32 splitRatio = 0.5f; ///< part du partage donnée au premier enfant
				int32 parent = -1; ///< indice du parent ; -1 : aucun
				int32 children[2] = {-1, -1}; ///< indices des deux enfants ; -1 : aucun
				NkUIID windows[MAX_WINDOWS] = {}; ///< fenêtres rangées en onglets
				int32 numWindows = 0; ///< nombre de fenêtres
				int32 activeTab = 0; ///< indice de l'onglet actif
				float32 scrollY = 0.f; ///< défilement vertical
				// v2
				NkUIID parentWindowId = NKUI_ID_NONE; ///< pour child docking
		};

		// ── Décorations de la barre d'onglets du dock (globales) ─────────────────
		// Callback appelé pour chaque décoration, de droite à gauche.
		// Signature : float32 fn(NkUIContext&, NkUIDrawList&, NkUIFont&,
		//                        int32 nodeIdx, NkRect decoRect, void* userData)
		// Retour : largeur effectivement consommée (ignoré pour l'instant,
		//          on utilise la largeur déclarée à l'enregistrement).
		/**
		 * @typedef NkTabDecoFn
		 * @brief Fonction de décoration de la barre d'onglets : (contexte, liste de dessin, police, indice du nœud,
		 *        rectangle réservé, userData) ; elle dessine et rend la largeur prise (non utilisée pour l'instant).
		 */
		using NkTabDecoFn = float32 (*)(NkUIContext &, NkUIDrawList &, NkUIFont &, int32 nodeIdx, NkRect decoRect,
										void *userData);

		/**
		 * @struct NkTabDecoration
		 * @brief Une décoration de la barre d'onglets : sa fonction, son userData, sa largeur réservée en pixels,
		 *        active ou non, et son identifiant.
		 */
		struct NkTabDecoration {
				NkTabDecoFn fn = nullptr; ///< fonction qui dessine la décoration
				void *userData = nullptr; ///< donnée de l'appelant rendue à la fonction
				float32 width = 24.f; ///< largeur réservée, en pixels
				bool enabled = true; ///< la décoration est active
				NkUIID id = 0; ///< identifiant de la décoration
		};

		/**
		 * @struct NkUIDockManager
		 * @brief L'arrimage des fenêtres : un arbre de nœuds (MAX_NODES, 128, au plus) qui partage l'écran en zones et
		 *        range les fenêtres en onglets, avec le glisser-déposer des fenêtres et des décorations de barre
		 *        d'onglets.
		 */
		struct NKUI_API NkUIDockManager {
				/** @brief Nombre maximal de nœuds de l'arbre d'ancrage. */
				static constexpr int32 MAX_NODES = 128;
				NkUIDockNode nodes[MAX_NODES] = {}; ///< les nœuds de l'arbre
				int32 numNodes = 0; ///< nombre de nœuds employés
				int32 rootIdx = -1; ///< indice du nœud racine ; -1 : aucun
				/// @brief Drag state
				bool isDragging = false;
				bool isDraggingTab = false; ///< on glisse un onglet
				NkUIID dragWindowId = NKUI_ID_NONE; ///< fenêtre glissée
				int32 dragTargetNode = -1; ///< nœud visé par le glisser ; -1 : aucun
				// v2 : child docking
				NkUIID childWindowId = NKUI_ID_NONE; ///< fenetre parente courante (si child dock actif)

				int32 dragSourceNode = -1; ///< node source du drag (pour éviter les highlights sur le node source)

				/**
				 * @fn Init
				 * @brief Vide l'arbre et crée la racine.
				 * @param viewport Le rectangle de la racine, en pixels.
				 */
				void Init(NkRect viewport) noexcept;
				/**
				 * @fn Destroy
				 * @brief Vide l'arbre (aucune mémoire n'est allouée : rien n'est libéré).
				 */
				void Destroy() noexcept;
				/**
				 * @fn SetViewport
				 * @brief Change le rectangle de la racine et recalcule tout l'arbre.
				 * @param r Le nouveau rectangle, en pixels.
				 * @param wm Les fenêtres à recaler aussitôt sur leurs nœuds, ou nullptr.
				 */
				void SetViewport(NkRect r, NkUIWindowManager *wm) noexcept;

				/**
				 * @fn AllocNode
				 * @brief Prend un nœud libre, remis à zéro (feuille sans parent ni enfants, partage à 0,5).
				 * @return L'indice du nœud, ou -1 si les MAX_NODES nœuds sont pris.
				 */
				int32 AllocNode() noexcept;
				/**
				 * @fn RecalcRects
				 * @brief Recalcule les rectangles des enfants d'un nœud de partage, et ainsi de suite vers le bas.
				 * @param idx Indice du nœud ; hors bornes, l'appel est ignoré.
				 */
				void RecalcRects(int32 idx) noexcept;
				/**
				 * @fn RecalcRectsAll
				 * @brief Recalcule les rectangles de tout l'arbre depuis la racine.
				 */
				void RecalcRectsAll() noexcept;

				/**
				 * @fn DockWindow
				 * @brief Arrime une fenêtre à un nœud, en onglet au centre ou sur un bord qui partage le nœud.
				 *
				 * Si les onglets sont interdits (NK_UIWindowFlags_No_Tabs), un dépôt au centre ou en onglet devient un
				 * dépôt en bas ; une fenêtre qui porte NK_UIWindowFlags_No_Dock est refusée.
				 * @param wm Les fenêtres (la fenêtre doit y exister).
				 * @param windowId Identifiant de la fenêtre.
				 * @param nodeIdx Indice du nœud cible.
				 * @param drop Où la déposer ; un bord partage le nœud en deux.
				 * @return Vrai si la fenêtre est arrimée ; faux si la fenêtre ou le nœud n'existe pas, si la fenêtre
				 *         porte NK_UIWindowFlags_No_Dock, si le nœud a déjà MAX_WINDOWS onglets ou s'il ne reste aucun
				 * nœud libre.
				 */
				bool DockWindow(NkUIWindowManager &wm, NkUIID windowId, int32 nodeIdx, NkUIDockDrop drop) noexcept;
				/**
				 * @fn UndockWindow
				 * @brief Détache une fenêtre de l'arrimage ; elle redevient flottante.
				 * @param wm Les fenêtres.
				 * @param windowId Identifiant de la fenêtre ; sans effet si elle n'est pas arrimée.
				 */
				void UndockWindow(NkUIWindowManager &wm, NkUIID windowId) noexcept;

				/**
				 * @fn NodeAllowsTabs
				 * @brief Dit si un nœud accepte les onglets : ni ses fenêtres ni la fenêtre glissée ne portent
				 *        NK_UIWindowFlags_No_Tabs.
				 * @param wm Les fenêtres (pour lire leurs drapeaux).
				 * @param nodeIdx Indice du nœud.
				 * @param draggedWindowId Fenêtre en cours de glisser, ou NKUI_ID_NONE.
				 * @return Vrai si aucune de ces fenêtres ne porte NK_UIWindowFlags_No_Tabs ; faux aussi pour un indice
				 * hors bornes.
				 */
				bool NodeAllowsTabs(const NkUIWindowManager &wm, int32 nodeIdx,
									NkUIID draggedWindowId = NKUI_ID_NONE) const noexcept;

				/**
				 * @fn DrawDirectionalHighlight
				 * @brief Surligne le bord visé d'un nœud pendant qu'une fenêtre est glissée.
				 * @param dl La liste de dessin.
				 * @param nodeIdx Indice du nœud cible.
				 * @param drop Le bord à surligner.
				 * @param color Couleur du trait.
				 */
				void DrawDirectionalHighlight(NkUIDrawList &dl, int32 nodeIdx, NkUIDockDrop drop,
											  NkColor color = {100, 180, 255, 220}) const noexcept;

				/**
				 * @fn FindNodeAt
				 * @brief Trouve la feuille de l'arbre qui contient un point.
				 * @param pos Le point, en pixels.
				 * @return L'indice de la feuille qui le contient, sinon la racine si elle le contient, sinon -1.
				 */
				int32 FindNodeAt(NkVec2 pos) const noexcept;

				/**
				 * @fn Root
				 * @brief Rend le nœud racine de l'arbre d'arrimage.
				 * @return Le nœud racine, ou nullptr avant Init.
				 */
				NkUIDockNode *Root() noexcept {
					return rootIdx >= 0 ? &nodes[rootIdx] : nullptr;
				}

				/**
				 * @fn DrawDropZones
				 * @brief Dessine les zones de dépôt d'un nœud et rend celle que survole la souris.
				 *
				 * La zone du centre est refusée quand le nœud ou la fenêtre glissée interdit les onglets.
				 * @param ctx Le contexte de l'image (souris).
				 * @param dl La liste de dessin.
				 * @param nodeIdx Indice du nœud survolé.
				 * @return La zone de dépôt sous la souris, ou NK_UIDockDrop_None.
				 */
				NkUIDockDrop DrawDropZones(NkUIContext &ctx, NkUIDrawList &dl, int32 nodeIdx) noexcept;

				/**
				 * @fn BeginFrame
				 * @brief Suit le glisser d'une fenêtre vers l'arrimage et applique les dépôts hors des barres
				 *        d'onglets ; à appeler à chaque image, avant les fenêtres.
				 * @param ctx Le contexte de l'image.
				 * @param wm Les fenêtres.
				 * @param dl La liste de dessin.
				 * @param font La police.
				 */
				void BeginFrame(NkUIContext &ctx, NkUIWindowManager &wm, NkUIDrawList &dl, NkUIFont &font) noexcept;

				/**
				 * @fn Render
				 * @brief Dessine tout l'arbre d'arrimage (séparateurs déplaçables, barres d'onglets) et traite les
				 *        dépôts sur les barres d'onglets.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 * @param font La police des onglets.
				 * @param wm Les fenêtres.
				 * @param ls La pile des mises en page.
				 * @param rootOverride Indice du nœud à dessiner à la place de la racine, ou -1 pour la racine.
				 */
				void Render(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIWindowManager &wm,
							NkUILayoutStack &ls, int32 rootOverride = -1) noexcept;

				/**
				 * @fn BeginDocked
				 * @brief Ouvre la zone cliente d'une fenêtre arrimée pour y dessiner son contenu.
				 * @param ctx Le contexte de l'image (son curseur est placé dans la zone cliente).
				 * @param wm Les fenêtres.
				 * @param dl La liste de dessin (une découpe y est poussée).
				 * @param name Nom de la fenêtre arrimée.
				 * @return Vrai si la fenêtre est ouverte, arrimée et sur l'onglet actif : remplir son contenu puis
				 *         appeler EndDocked ; faux sinon (ne pas appeler EndDocked).
				 */
				bool BeginDocked(NkUIContext &ctx, NkUIWindowManager &wm, NkUIDrawList &dl, const char *name) noexcept;
				/**
				 * @fn EndDocked
				 * @brief Termine le contenu ouvert par un BeginDocked qui a rendu vrai (retire la découpe).
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 */
				void EndDocked(NkUIContext &ctx, NkUIDrawList &dl) noexcept;

				/**
				 * @fn BeginChildDock
				 * @brief Ouvre un sous-arbre d'arrimage dans la zone cliente d'une fenêtre qui porte
				 *        NK_UIWindowFlags_Allow_Dock_Child.
				 * @param ctx Le contexte de l'image.
				 * @param wm Les fenêtres.
				 * @param dl La liste de dessin.
				 * @param font La police.
				 * @param ls La pile des mises en page.
				 * @param parentWindowId Identifiant de la fenêtre parente.
				 * @param childViewport Le rectangle du sous-arbre, en pixels.
				 * @return Vrai si le sous-arbre est ouvert : le remplir puis appeler EndChildDock ; faux si la fenêtre
				 *         parente n'existe pas ou n'a pas NK_UIWindowFlags_Allow_Dock_Child.
				 */
				bool BeginChildDock(NkUIContext &ctx, NkUIWindowManager &wm, NkUIDrawList &dl, NkUIFont &font,
									NkUILayoutStack &ls, NkUIID parentWindowId, NkRect childViewport) noexcept;
				/**
				 * @fn EndChildDock
				 * @brief Termine le sous-arbre ouvert par un BeginChildDock qui a rendu vrai.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 */
				void EndChildDock(NkUIContext &ctx, NkUIDrawList &dl) noexcept;

				/**
				 * @fn SaveLayout
				 * @brief Écrit l'arbre d'arrimage dans un fichier JSON, relu par LoadLayout.
				 * @param path Chemin du fichier JSON de l'arbre (nœuds, rectangles, partages, fenêtres), écrasé s'il
				 *             existe ; un échec d'ouverture est muet.
				 */
				void SaveLayout(const char *path) const noexcept;
				/**
				 * @fn LoadLayout
				 * @brief Relit un arbre écrit par SaveLayout (64 Kio au plus).
				 * @param path Chemin du fichier.
				 * @return Vrai si l'en-tête est lu et l'arbre rechargé ; faux si le fichier manque ou ne commence pas
				 *         par numNodes et rootIdx.
				 */
				bool LoadLayout(const char *path) noexcept;

				// ── Décorations de la barre d'onglets ────────────────────────────────────
				// Callback appelé pour chaque décoration, de droite à gauche.
				// Le callback dessine dans dl et retourne la largeur consommée.
				// Si le callback retourne < 0, la décoration est ignorée (désactivée).
				/**
				 * @typedef TabDecoFn
				 * @brief Double de NkTabDecoFn dans la structure, même signature ; NKUI ne s'en sert pas
				 *        (AddTabDecoration prend un NkTabDecoFn).
				 */
				using TabDecoFn = float32 (*)(NkUIContext &, NkUIDrawList &, NkUIFont &,
											  int32 nodeIdx,   // index du nœud dock
											  NkRect decoRect, // rect alloué pour cette déco
											  void *userData);

				/**
				 * @struct TabDecoration
				 * @brief Double de NkTabDecoration dans la structure ; NKUI ne s'en sert pas (tabDecos est un tableau
				 *        de NkTabDecoration).
				 */
				struct TabDecoration {
						TabDecoFn fn = nullptr; ///< fonction qui dessine la décoration
						void *userData = nullptr; ///< donnée de l'appelant rendue à la fonction
						float32 width = 24.f; ///< largeur réservée (peut être dynamique)
						bool enabled = true; ///< la décoration est active
						NkUIID id = 0; ///< identifiant de la décoration
				};

				// ── Docking ─────────────────────────────────────────────────────────────
				/** @brief Nombre maximal de décorations d'onglet enregistrées. */
				static constexpr int32 MAX_TAB_DECOS = 8;
				NkTabDecoration tabDecos[MAX_TAB_DECOS] = {}; ///< les décorations de barre d'onglets enregistrées
				int32 numTabDecos = 0; ///< nombre de décorations enregistrées
				bool dockOverflowButton = true; ///< bouton ▶ par défaut

				// ── API Docking ─────────────────────────────────────────────────────────────
				/**
				 * @fn AddTabDecoration
				 * @brief Ajoute une décoration à la barre d'onglets (de droite à gauche).
				 * @param fn La fonction qui dessine la décoration ; nullptr fait échouer.
				 * @param userData Donnée passée telle quelle à fn.
				 * @param width Largeur réservée en pixels.
				 * @param id Identifiant choisi, ou 0 pour en tirer un de l'adresse de fn.
				 * @return Vrai si elle est ajoutée ; faux sans fonction ou si les MAX_TAB_DECOS (8) places sont prises.
				 */
				bool AddTabDecoration(NkTabDecoFn fn, void *userData, float32 width, NkUIID id = 0) noexcept;
				/**
				 * @fn RemoveTabDecoration
				 * @brief Retire une décoration ; les suivantes remontent.
				 * @param id Son identifiant ; inconnu, l'appel est ignoré.
				 */
				void RemoveTabDecoration(NkUIID id) noexcept;
				/**
				 * @fn EnableTabDecoration
				 * @brief Active ou désactive une décoration sans la retirer.
				 * @param id Son identifiant.
				 * @param enabled Vrai pour l'activer.
				 */
				void EnableTabDecoration(NkUIID id, bool enabled) noexcept;
				/**
				 * @fn SetDockOverflowButton
				 * @brief Montre ou cache le bouton de débordement des onglets.
				 * @param show Vrai pour le montrer (défaut).
				 */
				void SetDockOverflowButton(bool show) noexcept;

				/**
				 * @fn SyncDockedWindowRects
				 * @brief Recale le rectangle de chaque fenêtre arrimée sur celui de son nœud.
				 * @param wm Les fenêtres à recaler.
				 */
				void SyncDockedWindowRects(NkUIWindowManager &wm) noexcept;

			private:
				void RenderNode(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIWindowManager &wm, int32 idx,
								NkUILayoutStack &ls) noexcept;
		};

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIDOCK_H__
