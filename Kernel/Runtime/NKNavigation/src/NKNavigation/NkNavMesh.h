// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once
// =============================================================================
// NkNavMesh.h : le NavMesh en triangles (génération et requêtes) et la recherche de chemin A*.
// Le fonctionnement détaillé (sonde verticale, filtres de pente et d'obstacles, graphe des
// voisins, A*, limites de cette version) est dans Docs/reference/fr/NKNavigation/NkNavMesh.md.
// =============================================================================

/**
 * @file NkNavMesh.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NavMesh tiré d'un sol en triangles, et recherche de chemin A* d'un point à un autre.
 * @note Exemple compilé : Docs/exemples/Runtime/NKNavigation/navmesh.cpp
 * @ingroup NKNavigation
 */

#include "NKNavigation/NkNavTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace nav {

		/**
		 * @brief Les réglages d'une génération de NavMesh : la zone, le sol source, la pente, les obstacles.
		 * @note Les pointeurs ne sont pas possédés : l'appelant garde les tableaux en vie pendant Build(), et
		 *       peut les libérer juste après.
		 * @ingroup NKNavigation
		 */
		struct NkNavMeshBuildDesc {
				/** @brief Coin minimal de la zone couverte : x et z bornent la zone, y le bas de la sonde. */
				NkVec3f areaMin{-10.f, -1.f, -10.f};
				/** @brief Coin maximal de la zone couverte : x et z bornent la zone, y le haut de la sonde. */
				NkVec3f areaMax{10.f, 1.f, 10.f};
				/** @brief Pas de la grille de sondage, en unités du monde ; doit être positif. */
				float32 cellSize = 1.f;

				/** @brief Sommets du sol source (une soupe de triangles), non possédés. */
				const NkVec3f *groundVerts = nullptr;
				/** @brief Nombre de sommets dans groundVerts. */
				uint32 groundVertCount = 0;
				/** @brief Indices du sol source, trois par triangle, non possédés. */
				const uint32 *groundIndices = nullptr;
				/** @brief Nombre d'indices dans groundIndices (trois par triangle). */
				uint32 groundIndexCount = 0;

				/** @brief Pente maximale praticable, en degrés, mesurée entre la normale et l'axe +Y. */
				float32 maxSlopeDeg = 45.f;

				/** @brief Obstacles à exclure (empreinte au sol), non possédés ; peut être nul. */
				const NkNavObstacle *obstacles = nullptr;
				/** @brief Nombre d'obstacles dans obstacles. */
				uint32 obstacleCount = 0;
				/** @brief Rayon de l'agent : chaque obstacle est élargi de ce rayon en x et en z. */
				float32 agentRadius = 0.f;

				/**
				 * @brief Marge de la sonde verticale, au-dessus de areaMax.y et au-dessous de areaMin.y.
				 * @note La sonde part de areaMax.y + probeHeight et descend jusqu'à areaMin.y - probeHeight : elle
				 *       doit couvrir tout le sol source.
				 */
				float32 probeHeight = 50.f;
		};

		/**
		 * @brief NavMesh en triangles : se génère depuis un sol, puis répond aux recherches de chemin.
		 * @note L'objet possède ses sommets et ses triangles. Les requêtes (FindTriangle(), FindPath()) sont
		 *       const : plusieurs fils peuvent chercher en même temps tant que personne n'appelle Build() ou
		 *       Clear().
		 * @note Explications (génération, A*, limites) : Docs/reference/fr/NKNavigation/NkNavMesh.md
		 * @ingroup NKNavigation
		 */
		class NkNavMesh {
			public:
				/**
				 * @brief Génère le NavMesh à partir du sol décrit par desc (l'ancien contenu est effacé).
				 * @param desc La zone, le sol source, la pente maximale et les obstacles.
				 * @return Vrai si au moins un triangle praticable existe ; faux si desc est invalide (cellSize <= 0,
				 *         sol absent, zone vide) ou si aucun triangle ne passe les filtres.
				 * @note desc n'est pas gardé après l'appel. Les sommets de la grille sont gardés même sous un trou :
				 *       VertexCount() peut dépasser le nombre de sommets utilisés.
				 */
				bool Build(const NkNavMeshBuildDesc &desc) noexcept;

				/** @brief Vide le NavMesh : plus aucun sommet ni triangle. */
				void Clear() noexcept;

				/**
				 * @brief Nombre de triangles praticables.
				 * @return Le nombre de triangles (0 si le NavMesh est vide).
				 */
				[[nodiscard]] uint32 TriangleCount() const noexcept {
					return static_cast<uint32>(mTriangles.Size());
				}

				/**
				 * @brief Nombre de sommets de la grille de sondage.
				 * @return Le nombre de sommets, utilisés ou non par un triangle.
				 */
				[[nodiscard]] uint32 VertexCount() const noexcept {
					return static_cast<uint32>(mVertices.Size());
				}

				/**
				 * @brief Un triangle du NavMesh.
				 * @param i Indice du triangle, de 0 à TriangleCount() - 1 (non vérifié).
				 * @return Une référence vers le triangle, valable jusqu'au prochain Build() ou Clear().
				 */
				[[nodiscard]] const NkNavTriangle &Triangle(uint32 i) const noexcept {
					return mTriangles[i];
				}

				/**
				 * @brief Un sommet du NavMesh.
				 * @param i Indice du sommet, de 0 à VertexCount() - 1 (non vérifié).
				 * @return Une référence vers la position du sommet, valable jusqu'au prochain Build() ou Clear().
				 */
				[[nodiscard]] const NkVec3f &Vertex(uint32 i) const noexcept {
					return mVertices[i];
				}

				/**
				 * @brief Dit si le NavMesh n'a aucun triangle.
				 * @return Vrai si TriangleCount() vaut 0.
				 */
				[[nodiscard]] bool IsEmpty() const noexcept {
					return mTriangles.IsEmpty();
				}

				/**
				 * @brief Triangle qui contient un point, vu de dessus (plan XZ).
				 * @param p Le point, en coordonnées du monde ; sa hauteur y est ignorée.
				 * @return L'indice du premier triangle qui contient p ; à défaut, celui dont le centre est le plus
				 *         proche de p en XZ ; -1 seulement si le NavMesh est vide.
				 * @note Le repli sur le plus proche accepte un point légèrement hors du NavMesh, mais aussi un point
				 *       très loin : la fonction ne dit pas que le point est hors du NavMesh.
				 */
				[[nodiscard]] int32 FindTriangle(const NkVec3f &p) const noexcept;

				/**
				 * @brief Cherche un chemin de start à goal (A* sur les triangles voisins).
				 * @param start Point de départ, en coordonnées du monde.
				 * @param goal Point d'arrivée, en coordonnées du monde.
				 * @param outWaypoints Vidé, puis rempli en cas de succès : start, le milieu de chaque arête
				 *        franchie, puis goal.
				 * @return NkPathStatus::NK_PathStatus_Success, ou la raison de l'échec (NK_PathStatus_Empty_Mesh,
				 *         NK_PathStatus_Unreachable).
				 * @note Le chemin n'est pas lissé : il passe par le milieu des arêtes et peut zigzaguer dans un
				 *       couloir large. Si start et goal sont dans le même triangle, il ne contient qu'eux deux.
				 */
				[[nodiscard]] NkPathStatus FindPath(const NkVec3f &start, const NkVec3f &goal,
													NkVector<NkVec3f> &outWaypoints) const noexcept;

			private:
				NkVector<NkVec3f> mVertices;
				NkVector<NkNavTriangle> mTriangles;

				// Point dans le triangle, vu de dessus (plan XZ) ; vrai aussi sur les bords.
				[[nodiscard]] bool ContainsXZ(const NkNavTriangle &tri, const NkVec3f &p) const noexcept;

				// Milieu de l'arête partagée entre le triangle triIndex et son voisin neighborTri
				// (retrouve la bonne arête par neighbors[]) ; le centre du triangle si ce n'est pas un voisin.
				[[nodiscard]] NkVec3f PortalMidpoint(uint32 triIndex, int32 neighborTri) const noexcept;
		};

	} // namespace nav
} // namespace nkentseu
