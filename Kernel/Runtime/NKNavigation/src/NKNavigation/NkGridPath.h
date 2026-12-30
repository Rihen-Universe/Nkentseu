// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once
// =============================================================================
// NkGridPath.h : le plus court chemin sur une grille de cases, sans bibliothèque standard.
// Deux étapes : un parcours en largeur (BFS), puis un lissage par ligne de vue (Bresenham).
// L'explication complète est dans Docs/reference/fr/NKNavigation/NkGridPath.md.
// =============================================================================

/**
 * @file NkGridPath.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Plus court chemin sur une grille de cases libres ou bloquées (BFS, puis lissage par ligne de vue).
 * @note Exemple compilé : Docs/exemples/Runtime/NKNavigation/grille.cpp
 * @ingroup NKNavigation
 */

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace nav {

		/**
		 * @brief Une case de la grille : sa colonne x et sa ligne y, à partir de 0.
		 * @ingroup NKNavigation
		 */
		struct NkGridCell {
				/** @brief Colonne, de 0 à Width() - 1. */
				int32 x = 0;
				/** @brief Ligne, de 0 à Height() - 1. */
				int32 y = 0;
		};

		/**
		 * @brief Grille de cases libres ou bloquées, et recherche du plus court chemin entre deux cases.
		 * @note L'objet possède sa grille (un octet par case). FindPath() est const et alloue ses tableaux de
		 *       travail à chaque appel : plusieurs fils peuvent chercher en même temps tant que personne ne
		 *       modifie la grille.
		 * @note Explications (parcours en largeur, Bresenham, lissage) : Docs/reference/fr/NKNavigation/NkGridPath.md
		 * @ingroup NKNavigation
		 */
		class NkGridPath {
			public:
				/**
				 * @brief Crée une grille de width x height cases, toutes libres.
				 * @param width Nombre de colonnes ; une valeur négative compte pour 0.
				 * @param height Nombre de lignes ; une valeur négative compte pour 0.
				 * @note Un nouvel appel efface la grille précédente.
				 */
				void Init(int32 width, int32 height);

				/**
				 * @brief Largeur de la grille.
				 * @return Le nombre de colonnes (0 avant Init()).
				 */
				int32 Width() const noexcept {
					return mW;
				}

				/**
				 * @brief Hauteur de la grille.
				 * @return Le nombre de lignes (0 avant Init()).
				 */
				int32 Height() const noexcept {
					return mH;
				}

				/**
				 * @brief Bloque ou libère une case.
				 * @param x Colonne de la case.
				 * @param y Ligne de la case.
				 * @param blocked Vrai pour bloquer la case, faux pour la libérer.
				 * @note Une case hors de la grille est ignorée sans erreur.
				 */
				void SetBlocked(int32 x, int32 y, bool blocked);
				/**
				 * @brief Dit si une case est infranchissable.
				 * @param x Colonne de la case.
				 * @param y Ligne de la case.
				 * @return Vrai si la case est bloquée ou hors de la grille.
				 */
				bool IsBlocked(int32 x, int32 y) const noexcept;

				/**
				 * @brief Plus court chemin d'une case à une autre, en pas vers les 4 voisins.
				 * @param startX Colonne de la case de départ.
				 * @param startY Ligne de la case de départ.
				 * @param goalX Colonne de la case d'arrivée.
				 * @param goalY Ligne de la case d'arrivée.
				 * @param outPath Reçoit le départ, les étapes puis l'arrivée ; vidé en cas d'échec.
				 * @param smooth Vrai pour lisser le chemin par ligne de vue (ne garder que les virages utiles).
				 * @return Vrai si un chemin existe ; faux si le départ ou l'arrivée est bloqué, hors de la grille, ou
				 *         sans chemin possible.
				 * @note Si le départ est l'arrivée, outPath contient cette seule case. Lissé, deux points qui se
				 *       suivent peuvent être éloignés : la ligne de vue entre eux est dégagée (voir LineOfSight()).
				 */
				bool FindPath(int32 startX, int32 startY, int32 goalX, int32 goalY, NkVector<NkGridCell> &outPath,
							  bool smooth = true) const;

				/**
				 * @brief Ligne de vue entre deux cases : le segment de centre à centre ne traverse aucune case bloquée.
				 * @param ax Colonne de la première case.
				 * @param ay Ligne de la première case.
				 * @param bx Colonne de la seconde case.
				 * @param by Ligne de la seconde case.
				 * @return Vrai si toutes les cases traversées (tracé de Bresenham) sont libres, y compris les deux
				 *         bouts ; faux sinon.
				 * @note Un pas en diagonale demande que les deux cases de l'angle soient libres.
				 */
				bool LineOfSight(int32 ax, int32 ay, int32 bx, int32 by) const noexcept;

			private:
				int32 mW = 0;
				int32 mH = 0;
				NkVector<uint8> mBlocked;
		};

	} // namespace nav
} // namespace nkentseu
