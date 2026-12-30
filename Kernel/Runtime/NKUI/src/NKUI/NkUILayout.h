/**
 * @file NkUILayout.h
 * @brief Système de layout NkUI : Row, Column, Tab, Group, Splitter, Scroll.
 * @design Le layout NkUI est implémenté en mode immédiat comme ImGui, mais avec
 *         un système de contraintes flex-like qui permet de définir des tailles
 *         relatives (pourcentage) ou absolues, avec min/max.
 *
 *         Hiérarchie de layouts :
 *           NkUILayoutStack : pile des layouts actifs (max 32 niveaux)
 *           NkUILayoutNode : un nœud de layout (row, column, group, tab, split)
 *
 *         Fonctionnement :
 *           NkUI::BeginRow(ctx) : empile un layout horizontal
 *             NkUI::SetNextWidth(ctx, 100) : taille du prochain widget
 *             NkUI::Button(ctx, "A") : widget placé à la position calculée
 *             NkUI::Button(ctx, "B") : widget suivant
 *           NkUI::EndRow(ctx) : dépile, avance le curseur du parent
 *
 *         Scroll :
 *           NkUI::BeginScrollRegion(ctx, id, rect, &scrollX, &scrollY)
 *           NkUI::EndScrollRegion(ctx)
 *           Affiche une scrollbar si le contenu dépasse le rect.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUILAYOUT_H__
#define __NKENTSEU_NKUI_NKUILAYOUT_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Layout stack/node model and layout algorithm API.
 * Main data: Row/column/grid/scroll/split node definitions and helpers.
 * Change this file when: Widget placement rules or scroll/split contracts evolve.
 */
#include "NKUI/NkUIContext.h"

namespace nkentseu {
	namespace nkui {

		// ─────────────────────────────────────────────────────────────────────────────
		//  Types de layout
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @enum NkUILayoutType
		 * @brief La façon dont une mise en page place ses widgets : libre, en ligne, en colonne, en grille, en deux
		 *        panneaux séparés, en onglets, en région qui défile, ou en groupe.
		 */
		enum class NkUILayoutType : uint8 {
			NK_UILayoutType_None = 0, ///< aucune mise en page particulière
			NK_UILayoutType_Free,	///< positionnement libre (défaut)
			NK_UILayoutType_Row,	///< horizontal gauche-droite
			NK_UILayoutType_Column, ///< vertical haut-bas
			NK_UILayoutType_Grid,	///< grille N colonnes
			NK_UILayoutType_Split,	///< deux panneaux séparés par un splitter draggable
			NK_UILayoutType_Tab,	///< barre d'onglets
			NK_UILayoutType_Scroll, ///< région scrollable
			NK_UILayoutType_Group,	///< groupe avec bordure optionnelle
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  Contrainte de taille d'un item
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUIConstraint
		 * @brief La contrainte de taille d'un widget sur un axe : automatique (taille naturelle), fixe en pixels, en
		 *        fraction du parent, ou qui prend toute la place ; bornée par minSize et maxSize.
		 */
		struct NkUIConstraint {
				/**
				 * @enum Type
				 * @brief La nature de la contrainte : NK_UIConstraint_Auto, NK_UIConstraint_Fixed (value en pixels),
				 * NK_UIConstraint_Percent (value de 0 à 1), NK_UIConstraint_Grow (value = poids).
				 */
				enum Type : uint8 {
					NK_UIConstraint_Auto = 0, ///< la taille vient du widget
					NK_UIConstraint_Fixed, ///< taille fixe en pixels
					NK_UIConstraint_Percent, ///< part de la place disponible, en pourcentage
					NK_UIConstraint_Grow ///< prend la place qui reste
				} type = NK_UIConstraint_Auto;

				float32 value = 0.f; ///< pixels ou [0,1] selon type
				float32 minSize = 0.f; ///< taille minimale, en pixels
				float32 maxSize = 1e9f; ///< taille maximale, en pixels

				/**
				 * @fn Auto_
				 * @brief Contrainte automatique : le widget garde sa taille naturelle.
				 * @return Une contrainte NK_UIConstraint_Auto.
				 */
				static NkUIConstraint Auto_() noexcept {
					return {NK_UIConstraint_Auto, 0};
				}

				/**
				 * @fn Fixed_
				 * @brief Contrainte fixe.
				 * @param px La taille en pixels.
				 * @return Une contrainte NK_UIConstraint_Fixed de px pixels.
				 */
				static NkUIConstraint Fixed_(float32 px) noexcept {
					return {NK_UIConstraint_Fixed, px};
				}

				/**
				 * @fn Percent_
				 * @brief Contrainte en fraction de la taille du parent.
				 * @param p La fraction, de 0 à 1.
				 * @return Une contrainte NK_UIConstraint_Percent de p.
				 */
				static NkUIConstraint Percent_(float32 p) noexcept {
					return {NK_UIConstraint_Percent, p};
				}

				/**
				 * @fn Grow_
				 * @brief Contrainte qui prend toute la place du parent sur l'axe.
				 * @param flex Le poids (gardé dans value ; ResolveWidth et ResolveHeight donnent toute la taille du
				 *             parent).
				 * @return Une contrainte NK_UIConstraint_Grow.
				 */
				static NkUIConstraint Grow_(float32 flex = 1) noexcept {
					return {NK_UIConstraint_Grow, flex};
				}
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  Nœud de layout (une entrée dans la pile)
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUILayoutNode
		 * @brief Une mise en page en cours : son type, sa zone, son curseur, la taille de son contenu, les contraintes
		 *        du prochain widget, et les données propres à la grille, aux deux panneaux et aux onglets.
		 */
		struct NkUILayoutNode {
				NkUILayoutType type = NkUILayoutType::NK_UILayoutType_Free; ///< genre de la mise en page
				NkRect bounds = {};		 ///< zone du layout dans le viewport
				NkVec2 cursor = {};		 ///< curseur courant dans le layout
				NkVec2 contentSize = {}; ///< taille du contenu (pour scroll)
				float32 lineH = 0.f;	 ///< hauteur de la ligne courante (row)
				float32 colW = 0.f;		 ///< largeur colonne courante (column)
				NkUIConstraint nextW;	 ///< contrainte du prochain item (largeur)
				NkUIConstraint nextH;	 ///< contrainte du prochain item (hauteur)
				float32 scrollX = 0.f; ///< défilement horizontal
				float32 scrollY = 0.f; ///< défilement vertical
				float32 *scrollXPtr = nullptr; ///< pointeur de l'appelant
				float32 *scrollYPtr = nullptr; ///< pointeur de l'appelant pour le défilement vertical
				NkUIID id = 0; ///< identifiant du nœud
				bool clipped = false; ///< clip rect actif
				int32 itemCount = 0; ///< nombre d'éléments posés
				/// @brief Grid
				int32 gridCols = 1;
				int32 gridCol = 0; ///< colonne courante de la grille
				float32 gridCellW = 0; ///< largeur d'une case de la grille
				/// @brief Split
				float32 splitRatio = 0.5f;
				float32 *splitRatioPtr = nullptr; ///< pointeur de l'appelant pour la proportion du partage
				bool splitVertical = true; ///< partage vertical
				bool splitSecondPane = false; ///< on remplit le second panneau
				NkRect splitRect = {}; ///< rectangle total du partage (bounds ne garde que le panneau courant)
				/// @brief Tab
				int32 *activeTab = nullptr;
				int32 tabCount = 0; ///< nombre d'onglets
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  NkUILayoutStack : pile des layouts actifs
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUILayoutStack
		 * @brief La pile des nœuds de mise en page ouverts (MAX_DEPTH au plus) ; Push rend nullptr quand elle est
		 *        pleine.
		 */
		struct NKUI_API NkUILayoutStack {
				/** @brief Profondeur maximale de la pile de mise en page. */
				static constexpr int32 MAX_DEPTH = 32;
				NkUILayoutNode nodes[MAX_DEPTH]; ///< les nœuds ouverts
				int32 depth = 0; ///< nombre de nœuds ouverts

				/**
				 * @fn Top
				 * @brief Le sommet de la pile.
				 * @return La mise en page la plus récente, ou nullptr si la pile est vide.
				 */
				NkUILayoutNode *Top() noexcept {
					return depth > 0 ? &nodes[depth - 1] : nullptr;
				}

				/**
				 * @fn Push
				 * @brief Empile une mise en page.
				 * @return Le nouveau nœud (à remplir), ou nullptr si MAX_DEPTH (32) niveaux sont déjà pris.
				 */
				NkUILayoutNode *Push() noexcept {
					return depth < MAX_DEPTH ? &nodes[depth++] : nullptr;
				}

				/**
				 * @fn Pop
				 * @brief Dépile la mise en page du sommet (sans effet si la pile est vide).
				 */
				void Pop() noexcept {
					if (depth > 0)
						--depth;
				}

				/**
				 * @fn Empty
				 * @brief Dit si la pile est vide.
				 * @return Vrai si aucune mise en page n'est ouverte.
				 */
				bool Empty() const noexcept {
					return depth == 0;
				}

				/**
				 * @fn Depth
				 * @brief Profondeur de la pile.
				 * @return Le nombre de mises en page ouvertes.
				 */
				int32 Depth() const noexcept {
					return depth;
				}
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  NkUILayout : logique de calcul de position et taille
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUILayout
		 * @brief Fonctions statiques de mise en page : placement du prochain widget, avance du curseur, résolution des
		 *        contraintes, barres de défilement et séparateurs.
		 */
		struct NKUI_API NkUILayout {
				/**
				 * @fn NextItemRect
				 * @brief Calcule le rectangle du prochain widget selon sa contrainte et la mise en page du sommet de
				 * pile.
				 * @param ctx    Contexte UI
				 * @param stack  Pile de layout active
				 * @param wantW  Largeur naturelle du widget (si contrainte = Auto)
				 * @param wantH  Hauteur naturelle du widget
				 * @return       Rect de placement dans l'espace viewport
				 */
				static NkRect NextItemRect(NkUIContext &ctx, NkUILayoutStack &stack, float32 wantW,
										   float32 wantH) noexcept;

				/**
				 * @fn AdvanceItem
				 * @brief Avance le curseur après un widget qui a occupé ce rectangle.
				 * @param ctx Le contexte de l'image.
				 * @param stack La pile des mises en page.
				 * @param placed Le rectangle réellement occupé par le widget.
				 */
				static void AdvanceItem(NkUIContext &ctx, NkUILayoutStack &stack, NkRect placed) noexcept;

				/**
				 * @fn ResolveWidth
				 * @brief Résout la largeur d'un widget selon sa contrainte et la mise en page parente.
				 * @param node La mise en page parente (sa largeur sert aux contraintes NK_UIConstraint_Percent et
				 * NK_UIConstraint_Grow).
				 * @param c La contrainte du widget.
				 * @param want La largeur naturelle du widget, prise pour NK_UIConstraint_Auto.
				 * @return La largeur en pixels, bornée par c.minSize et c.maxSize.
				 */
				static float32 ResolveWidth(const NkUILayoutNode &node, const NkUIConstraint &c, float32 want) noexcept;
				/**
				 * @fn ResolveHeight
				 * @brief Résout la hauteur d'un widget selon sa contrainte et la mise en page parente.
				 * @param node La mise en page parente (sa hauteur sert aux contraintes NK_UIConstraint_Percent et
				 * NK_UIConstraint_Grow).
				 * @param c La contrainte du widget.
				 * @param want La hauteur naturelle du widget, prise pour NK_UIConstraint_Auto.
				 * @return La hauteur en pixels, bornée par c.minSize et c.maxSize.
				 */
				static float32 ResolveHeight(const NkUILayoutNode &node, const NkUIConstraint &c,
											 float32 want) noexcept;

				/**
				 * @fn DrawScrollbar
				 * @brief Dessine une barre de défilement verticale ou horizontale ; rend vrai si elle est cliquée.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 * @param vertical Vrai pour une barre verticale, faux pour une horizontale.
				 * @param track Le rectangle du rail, en pixels.
				 * @param contentSize La taille du contenu sur l'axe.
				 * @param viewSize La taille visible sur l'axe ; si contentSize <= viewSize, rien n'est dessiné.
				 * @param scroll Le décalage de défilement, MODIFIÉ par le glisser du curseur et la molette, borné entre
				 *               0 et contentSize - viewSize.
				 * @param id Identifiant de la barre (stable d'une image à l'autre).
				 * @return Vrai tant que le curseur de la barre est saisi ; faux sinon, et quand le contenu tient dans
				 *         la vue.
				 */
				static bool DrawScrollbar(NkUIContext &ctx, NkUIDrawList &dl, bool vertical, NkRect track,
										  float32 contentSize, float32 viewSize, float32 &scroll, NkUIID id) noexcept;

				/**
				 * @fn DrawSplitter
				 * @brief Dessine une poignée de partage qu'on fait glisser, et met à jour ratio.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 * @param rect Le rectangle des deux panneaux, en pixels.
				 * @param vertical Vrai pour un séparateur vertical (panneaux côte à côte), faux pour un horizontal.
				 * @param ratio La position du séparateur, de 0 à 1, MODIFIÉE pendant le glisser (gardée entre 0,05 et
				 *              0,95).
				 * @param id Identifiant du séparateur (stable d'une image à l'autre).
				 * @return Vrai pendant le glisser, faux sinon.
				 */
				static bool DrawSplitter(NkUIContext &ctx, NkUIDrawList &dl, NkRect rect, bool vertical, float32 &ratio,
										 NkUIID id) noexcept;
		};
	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUILAYOUT_H__
