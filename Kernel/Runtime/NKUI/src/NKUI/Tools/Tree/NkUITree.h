/**
 * @file NkUITree.h
 * @brief Widget arbre générique NkUI : architecture callback-first.
 *        Supporte multi-select, renommage inline, DnD reparent, connecteurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUITREE_H__
#define __NKENTSEU_NKUI_NKUITREE_H__
/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Generic tree widget : callback-first provider.
 * Main data: TreeCallbacks, TreeState, TreeConfig, DnD reparent.
 * Change this file when: Tree provider contract or interaction model evolves.
 */
#include "NKUI/NkUILayout.h"
#include "NKUI/NkUIFont.h"

namespace nkentseu {
	namespace nkui {

		// =========================================================================
		//  Identifiant de noeud opaque
		// =========================================================================

		/**
		 * @typedef NkUITreeNodeID
		 * @brief Identifiant d'un nœud de l'arbre, choisi par l'application (un indice, une adresse...) ; 0
		 *        (NKUI_TREE_NODE_NONE) pour « aucun ».
		 */
		using NkUITreeNodeID = uint64;
		/** @brief L'identifiant nul d'un nœud d'arbre : aucun nœud. */
		static constexpr NkUITreeNodeID NKUI_TREE_NODE_NONE = 0;

		// =========================================================================
		//  Callbacks provider (C function pointers : ABI stable)
		// =========================================================================

		/**
		 * @typedef NkUITreeGetChildCountFn
		 * @brief Rend le nombre d'enfants directs d'un nœud : (nœud, userData) ; 0 pour une feuille.
		 */
		using NkUITreeGetChildCountFn = int32 (*)(NkUITreeNodeID node, void *userData);

		/**
		 * @typedef NkUITreeGetChildFn
		 * @brief Rend un enfant d'un nœud : (nœud, rang de l'enfant à partir de 0, userData).
		 */
		using NkUITreeGetChildFn = NkUITreeNodeID (*)(NkUITreeNodeID node, int32 childIndex, void *userData);

		/**
		 * @typedef NkUITreeGetLabelFn
		 * @brief Écrit le libellé d'un nœud dans outLabel, en maxLen octets au plus.
		 */
		using NkUITreeGetLabelFn = void (*)(NkUITreeNodeID node, char *outLabel, int32 maxLen, void *userData);

		/**
		 * @typedef NkUITreeGetIconFn
		 * @brief Écrit l'icône d'un nœud dans outIcon, un court texte (« D » pour un dossier, « F » pour un
		 *        fichier) ; un texte vide pour aucune icône.
		 */
		using NkUITreeGetIconFn = void (*)(NkUITreeNodeID node, char *outIcon, int32 maxLen, void *userData);

		/**
		 * @typedef NkUITreeCanDragFn
		 * @brief Dit si un nœud peut être glissé.
		 */
		using NkUITreeCanDragFn = bool (*)(NkUITreeNodeID node, void *userData);

		/**
		 * @typedef NkUITreeCanDropFn
		 * @brief Dit si le nœud glissé (dragged) peut devenir un enfant de la cible (target).
		 */
		using NkUITreeCanDropFn = bool (*)(NkUITreeNodeID dragged, NkUITreeNodeID target, void *userData);

		/**
		 * @typedef NkUITreeOnRenameFn
		 * @brief Appelée quand l'utilisateur valide un renommage : (nœud, nouveau nom, userData).
		 */
		using NkUITreeOnRenameFn = void (*)(NkUITreeNodeID node, const char *newName, void *userData);

		/**
		 * @typedef NkUITreeOnMoveFn
		 * @brief Appelée quand un nœud est déposé sur un autre, qui devient son parent.
		 */
		using NkUITreeOnMoveFn = void (*)(NkUITreeNodeID dragged, NkUITreeNodeID newParent, void *userData);

		/**
		 * @typedef NkUITreeOnSelectFn
		 * @brief Appelée quand la sélection change : (tableau des nœuds sélectionnés, leur nombre, userData).
		 */
		using NkUITreeOnSelectFn = void (*)(const NkUITreeNodeID *ids, int32 count, void *userData);

		/**
		 * @struct NkUITreeCallbacks
		 * @brief Les fonctions par lesquelles l'arbre interroge les données de l'application : enfants et libellé
		 *        (obligatoires), icône, glisser-déposer, renommage, sélection (facultatifs), et le userData passé
		 *        à chacune.
		 */
		struct NKUI_API NkUITreeCallbacks {
				NkUITreeGetChildCountFn getChildCount = nullptr; ///< rend le nombre d'enfants d'un nœud
				NkUITreeGetChildFn getChild = nullptr; ///< rend un enfant d'un nœud par son rang
				NkUITreeGetLabelFn getLabel = nullptr; ///< rend le libellé d'un nœud
				NkUITreeGetIconFn getIcon = nullptr;   ///< optionnel
				NkUITreeCanDragFn canDrag = nullptr;   ///< optionnel
				NkUITreeCanDropFn canDrop = nullptr;   ///< optionnel
				NkUITreeOnRenameFn onRename = nullptr; ///< optionnel
				NkUITreeOnMoveFn onMove = nullptr;	   ///< optionnel
				NkUITreeOnSelectFn onSelect = nullptr; ///< optionnel
				void *userData = nullptr; ///< donnée de l'appelant rendue à chaque fonction
		};

		// =========================================================================
		//  Evénements retournés par Draw()
		// =========================================================================

		/**
		 * @enum NkUITreeEvent
		 * @brief L'événement rendu par NkUITree::Draw : rien, nœud sélectionné (clic), activé (double clic), renommé,
		 *        déplacé par glisser-déposer, ou ouvert ou fermé.
		 */
		enum class NkUITreeEvent : uint8 {
			NK_UITreeEvent_None = 0, ///< rien ne s'est passé
			NK_UITreeEvent_Node_Selected,  ///< clic simple
			NK_UITreeEvent_Node_Activated, ///< double-clic
			NK_UITreeEvent_Node_Renamed,   ///< renommage validé
			NK_UITreeEvent_Node_Moved,	   ///< DnD reparent terminé
			NK_UITreeEvent_Expand_Changed, ///< noeud expand/collapse
		};

		/**
		 * @struct NkUITreeResult
		 * @brief Ce que rend NkUITree::Draw : l'événement de l'image, le nœud concerné, le nouveau parent après un
		 *        glisser-déposer, et l'état ouvert après NK_UITreeEvent_Expand_Changed.
		 */
		struct NKUI_API NkUITreeResult {
				NkUITreeEvent event = NkUITreeEvent::NK_UITreeEvent_None; ///< événement de l'image
				NkUITreeNodeID node = NKUI_TREE_NODE_NONE; ///< nœud concerné
				NkUITreeNodeID newParent = NKUI_TREE_NODE_NONE; ///< DnD
				bool expanded = false;							///< EXPAND_CHANGED
		};

		// =========================================================================
		//  Configuration visuelle
		// =========================================================================

		/**
		 * @struct NkUITreeConfig
		 * @brief L'apparence et les permissions de l'arbre : retrait par niveau, hauteur de ligne et colonne d'icône en
		 *        pixels, lignes de connexion, sélection multiple, renommage, glisser-déposer, couleurs.
		 */
		struct NKUI_API NkUITreeConfig {
				float32 indentPx = 16.f; ///< retrait par niveau
				float32 rowHeightPx = 20.f; ///< hauteur d'une ligne, en pixels
				float32 iconColWidthPx = 18.f; ///< largeur de la colonne des icônes, en pixels
				bool showConnectors = true; ///< lignes verticales de connexion
				bool allowMultiSelect = false; ///< plusieurs nœuds peuvent être sélectionnés
				bool allowRename = true; ///< le renommage est permis
				bool allowDnD = true; ///< le glisser-déposer est permis
				NkColor connectorColor = {100, 100, 120, 160}; ///< couleur des lignes de connexion
				NkColor selectedBg = {60, 110, 200, 180}; ///< fond d'un nœud sélectionné
				NkColor hoveredBg = {70, 70, 90, 100}; ///< fond d'un nœud survolé
				NkColor dndTargetBg = {60, 180, 80, 120}; ///< fond de la cible d'un glisser-déposer
		};

		// =========================================================================
		//  Etat runtime (tout sur la stack : pas de heap)
		// =========================================================================

		/**
		 * @struct NkUITreeState
		 * @brief L'état d'un arbre d'une image à l'autre, sans allocation : nœuds ouverts (MAX_OPEN, 256, au plus),
		 *        sélection (MAX_SELECTED, 64, au plus), renommage en cours, glisser-déposer, défilement et survol. Il
		 *        appartient à l'appelant.
		 */
		struct NKUI_API NkUITreeState {
				/** @brief Nombre maximal de nœuds ouverts. */
				static constexpr int32 MAX_OPEN = 256;
				/** @brief Nombre maximal de nœuds choisis. */
				static constexpr int32 MAX_SELECTED = 64;

				/// @brief Noeuds ouverts (expand)
				NkUITreeNodeID openNodes[MAX_OPEN] = {};
				int32 numOpen = 0; ///< nombre de nœuds ouverts

				/// @brief Sélection courante
				NkUITreeNodeID selected[MAX_SELECTED] = {};
				int32 numSelected = 0; ///< nombre de nœuds sélectionnés

				/// @brief Renommage inline
				bool renaming = false;
				NkUITreeNodeID renamingNode = NKUI_TREE_NODE_NONE; ///< nœud en cours de renommage
				char renameBuffer[256] = {}; ///< texte en cours de saisie

				/// @brief DnD
				bool dndActive = false;
				NkUITreeNodeID dndSource = NKUI_TREE_NODE_NONE; ///< nœud glissé
				NkUITreeNodeID dndTarget = NKUI_TREE_NODE_NONE; ///< nœud visé par le glisser

				/// @brief Scroll
				float32 scrollY = 0.f;
				float32 contentHeight = 0.f; ///< hauteur totale du contenu, en pixels

				/// @brief Hovered
				NkUITreeNodeID hoveredNode = NKUI_TREE_NODE_NONE;

				// ── Helpers ──────────────────────────────────────────────────────────
				/**
				 * @fn IsOpen
				 * @brief Dit si un nœud est ouvert.
				 * @param id Le nœud.
				 * @return Vrai si id est dans la liste des nœuds ouverts.
				 */
				bool IsOpen(NkUITreeNodeID id) const noexcept;
				/**
				 * @fn SetOpen
				 * @brief Ouvre ou ferme un nœud.
				 * @param id Le nœud.
				 * @param open Vrai pour l'ouvrir (ignoré si MAX_OPEN nœuds sont déjà ouverts), faux pour le fermer.
				 */
				void SetOpen(NkUITreeNodeID id, bool open) noexcept;
				/**
				 * @fn IsSelected
				 * @brief Dit si un nœud est sélectionné.
				 * @param id Le nœud.
				 * @return Vrai si id est dans la sélection.
				 */
				bool IsSelected(NkUITreeNodeID id) const noexcept;
				/**
				 * @fn SetSelected
				 * @brief Ajoute un nœud à la sélection, ou l'en retire.
				 * @param id Le nœud.
				 * @param sel Vrai pour le sélectionner (ignoré au-delà de MAX_SELECTED), faux pour le retirer.
				 * @param clearOthers Vrai pour vider d'abord la sélection (sélection simple).
				 */
				void SetSelected(NkUITreeNodeID id, bool sel, bool clearOthers = true) noexcept;
				/**
				 * @fn ClearSelection
				 * @brief Vide la sélection.
				 */
				void ClearSelection() noexcept;
		};

		// =========================================================================
		//  Widget principal
		// =========================================================================

		/**
		 * @struct NkUITree
		 * @brief L'arbre en mode immédiat : il parcourt les nœuds par les fonctions de NkUITreeCallbacks, dessine les
		 *        lignes visibles et gère ouverture, sélection, renommage et glisser-déposer. L'état vit dans
		 *        NkUITreeState.
		 */
		struct NKUI_API NkUITree {
				/**
				 * @fn Draw
				 * @brief Dessine l'arbre depuis une seule racine.
				 * @return événement de cette frame
				 * @param ctx Le contexte de l'image (entrées).
				 * @param dl La liste de dessin.
				 * @param font La police des libellés.
				 * @param id Identifiant du widget (stable d'une image à l'autre).
				 * @param rect Le rectangle occupé, en pixels (le contenu défile dedans).
				 * @param root Le nœud racine.
				 * @param cb Les fonctions d'accès aux données de l'application.
				 * @param cfg L'apparence et les permissions.
				 * @param state L'état de l'arbre, mis à jour.
				 */
				static NkUITreeResult Draw(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIID id, NkRect rect,
										   NkUITreeNodeID root, const NkUITreeCallbacks &cb, const NkUITreeConfig &cfg,
										   NkUITreeState &state) noexcept;

				/**
				 * @fn DrawMultiRoot
				 * @brief Dessine un arbre qui a plusieurs racines, l'une sous l'autre.
				 * @param ctx Le contexte de l'image (entrées).
				 * @param dl La liste de dessin.
				 * @param font La police des libellés.
				 * @param id Identifiant du widget (stable d'une image à l'autre).
				 * @param rect Le rectangle occupé, en pixels.
				 * @param roots Tableau des racines, dessinées dans l'ordre.
				 * @param rootCount Nombre d'éléments de roots.
				 * @param cb Les fonctions d'accès aux données de l'application.
				 * @param cfg L'apparence et les permissions.
				 * @param state L'état de l'arbre, mis à jour.
				 * @return L'événement de cette image, ou NK_UITreeEvent_None.
				 */
				static NkUITreeResult DrawMultiRoot(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIID id,
													NkRect rect, const NkUITreeNodeID *roots, int32 rootCount,
													const NkUITreeCallbacks &cb, const NkUITreeConfig &cfg,
													NkUITreeState &state) noexcept;

				/**
				 * @fn ExpandToNode
				 * @brief Ouvre tous les nœuds du chemin qui mène à target, pour le rendre visible.
				 * @param root Le nœud d'où chercher.
				 * @param target Le nœud à rendre visible.
				 * @param cb Les fonctions d'accès (getChildCount et getChild sont parcourus en profondeur).
				 * @param state L'état dont les ancêtres de target sont ouverts.
				 * @return Vrai si target est trouvé sous root (ses ancêtres sont alors ouverts), faux sinon.
				 */
				static bool ExpandToNode(NkUITreeNodeID root, NkUITreeNodeID target, const NkUITreeCallbacks &cb,
										 NkUITreeState &state) noexcept;

			private:
				/// Contexte de rendu passé récursivement.
				struct DrawCtx {
						NkUIContext *ctx;
						NkUIDrawList *dl;
						NkUIFont *font;
						const NkUITreeCallbacks *cb;
						const NkUITreeConfig *cfg;
						NkUITreeState *state;
						NkRect clipRect;
						float32 curY; // curseur Y courant (screen)
						NkUITreeResult *result;
				};

				static void DrawNodeRecursive(DrawCtx &dc, NkUITreeNodeID node, int32 depth, bool isLastChild) noexcept;

				static void DrawNodeRow(DrawCtx &dc, NkUITreeNodeID node, int32 depth, bool isLastChild,
										bool hasChildren) noexcept;

				static bool ExpandToNodeRec(NkUITreeNodeID cur, NkUITreeNodeID target, const NkUITreeCallbacks &cb,
											NkUITreeState &state) noexcept;
		};

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUITREE_H__
