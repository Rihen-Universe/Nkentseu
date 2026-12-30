// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once
// =============================================================================
// NkNavTypes.h : les types de base de NKNavigation (obstacle, triangle, statut).
// Aucune dépendance à la bibliothèque standard : les vecteurs viennent de NKMath,
// les types primitifs de NKCore.
// =============================================================================

/**
 * @file NkNavTypes.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Types de base de NKNavigation : obstacle au sol, triangle du NavMesh, statut d'une recherche de chemin.
 * @ingroup NKNavigation
 */

#include "NKMath/NKMath.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace nav {

		using nkentseu::float32;
		using nkentseu::int32;
		using nkentseu::uint32;
		using nkentseu::uint8;
		using nkentseu::math::NkVec3f;

		/**
		 * @brief Obstacle posé au sol : une boîte alignée sur les axes, en coordonnées du monde.
		 * @note Seule l'empreinte au sol (plan XZ) compte : la hauteur n'est pas testée. Un pont ou une arche
		 *       bloque donc aussi le passage en dessous.
		 * @ingroup NKNavigation
		 */
		struct NkNavObstacle {
				/** @brief Coin minimal de la boîte (x, y, z), en unités du monde. */
				NkVec3f min{};
				/** @brief Coin maximal de la boîte (x, y, z), en unités du monde. */
				NkVec3f max{};
		};

		/**
		 * @brief Un triangle du NavMesh : trois sommets, son centre, sa normale et ses trois voisins.
		 * @ingroup NKNavigation
		 */
		struct NkNavTriangle {
				/** @brief Indices des trois sommets, à lire avec NkNavMesh::Vertex(). */
				uint32 v0 = 0, v1 = 0, v2 = 0;
				/** @brief Centre du triangle (moyenne des trois sommets). */
				NkVec3f centroid{};
				/** @brief Normale unitaire, tournée vers le haut (y positif). */
				NkVec3f normal{0.f, 1.f, 0.f};
				/**
				 * @brief Voisin par arête : neighbors[k] partage l'arête (v_k, v_k+1), ou vaut -1.
				 * @note -1 veut dire bord du NavMesh, obstacle, trou ou pente trop forte de l'autre côté.
				 */
				int32 neighbors[3] = {-1, -1, -1};
		};

		/**
		 * @brief Résultat de NkNavMesh::FindPath() : le chemin est trouvé, ou la raison de l'échec.
		 * @ingroup NKNavigation
		 */
		enum class NkPathStatus : uint8 {
			/** @brief Chemin trouvé : les points de passage sont remplis. */
			NK_PathStatus_Success = 0,
			/** @brief NavMesh vide : Build() n'a pas été appelé, ou n'a produit aucun triangle praticable. */
			NK_PathStatus_Empty_Mesh,
			/**
			 * @brief Aucun triangle pour le point de départ.
			 * @note Réservé : FindTriangle() se replie sur le triangle le plus proche, donc FindPath() ne rend pas
			 *       cette valeur aujourd'hui.
			 */
			NK_PathStatus_Start_Out_Of_Mesh,
			/**
			 * @brief Aucun triangle pour le point d'arrivée.
			 * @note Réservé, pour la même raison que NK_PathStatus_Start_Out_Of_Mesh.
			 */
			NK_PathStatus_Goal_Out_Of_Mesh,
			/** @brief Départ et arrivée existent, mais aucun chemin ne les relie (îlots séparés par des obstacles). */
			NK_PathStatus_Unreachable
		};

	} // namespace nav
} // namespace nkentseu
