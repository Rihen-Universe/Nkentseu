//
// NkColShapes.h
// =============================================================================
// Description :
//   Les formes de collision 2D et 3D (NkShape), leurs fabriques, et le calcul de
//   leur boîte englobante alignée pour la phase large.
//
// Caractéristiques :
//   - Une seule structure pour toutes les formes : ses champs se lisent selon le
//     type (tableau dans Docs/reference/fr/NKCollision/NkShape.md).
//   - Les tableaux pointés (sommets, indices, hauteurs, enfants) ne sont pas
//     possédés : l'appelant les garde vivants.
//   - Aucune std::, aucune allocation.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkColShapes.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les formes de collision (NkShape), leurs fabriques et leur boîte englobante.
 * @ingroup CollisionModule
 */

#pragma once

#ifndef __NKENTSEU_NKCOLLISION_NKCOLSHAPES_H__
#define __NKENTSEU_NKCOLLISION_NKCOLSHAPES_H__
#include "NKCollision/NkColTypes.h"

namespace nkentseu {
	namespace collision {

		/**
		 * @struct NkShape
		 * @brief Une forme de collision 2D ou 3D, compacte et copiable sans coût.
		 * @note Les champs p0, p1, radius et height changent de sens selon le type, pour éviter
		 *       une union : passe par les fabriques (Sphere, Box3D, Capsule2D...). Les tableaux
		 *       pointés (verts, indices, heights, children) n'appartiennent pas à la forme :
		 *       l'appelant les garde vivants tant qu'elle sert. Le tableau des champs par type :
		 *       Docs/reference/fr/NKCollision/NkShape.md.
		 * @ingroup CollisionModule
		 */
		struct NkShape {
				NkShapeType type = NkShapeType::NK_ShapeType_Sphere; ///< Le type, qui dit comment lire les autres champs.
				NkVec3f p0{};			///< Centre ; point A (capsule, segment) ; centre de la base (cône) ; point du plan.
				NkVec3f p1{};			///< Demi-côtés ; point B (capsule, segment) ; axe unitaire (cylindre, cône) ; normale (plan).
				float32 radius = 0.5f;	///< Rayon : cercle, sphère, capsule, cylindre, base du cône.
				float32 rotation = 0.f; ///< Rotation de la boîte 2D, en radians.
				float32 height = 0.f;	///< Demi-hauteur (cylindre) ; hauteur de la base à la pointe (cône).
				nkentseu::math::NkQuatf orientation{}; ///< Orientation de la boîte 3D (identité : boîte alignée).
				const NkVec3f *verts =
					nullptr; ///< Sommets (triangle, polygone, enveloppe, soupe de triangles, ligne brisée) ; z = 0 en 2D.
				uint32 vertCount = 0; ///< Le nombre de sommets de `verts`.
				// ── Concaves / composite (non-ownants) ───────────────────────────
				const uint32 *indices = nullptr;   ///< Soupe de triangles : trois indices de sommet par triangle.
				uint32 indexCount = 0;			   ///< Le nombre d'indices (trois fois le nombre de triangles).
				const float32 *heights = nullptr;  ///< Champ de hauteur : rows * cols hauteurs (Y), ligne par ligne.
				uint32 rows = 0, cols = 0;		   ///< Champ de hauteur : lignes (le long de Z) et colonnes (le long de X).
				const NkShape *children = nullptr; ///< Forme composée : les sous-formes.
				uint32 childCount = 0;			   ///< Forme composée : le nombre de sous-formes.

				// ── Fabriques 2D (z ignoré) ──────────────────────────────────────

				/**
				 * @fn Point2D
				 * @brief Un point 2D (sans surface).
				 * @param p Le point.
				 * @return La forme, de rayon nul.
				 */
				static NkShape Point2D(const NkVec2f &p) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Point_2D;
					s.p0 = {p.x, p.y, 0.f};
					s.radius = 0.f;
					return s;
				}

				/**
				 * @fn Segment2D
				 * @brief Un segment 2D d'épaisseur nulle.
				 * @param a La première extrémité.
				 * @param b La seconde extrémité.
				 * @return La forme.
				 */
				static NkShape Segment2D(const NkVec2f &a, const NkVec2f &b) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Segment_2D;
					s.p0 = {a.x, a.y, 0.f};
					s.p1 = {b.x, b.y, 0.f};
					s.radius = 0.f;
					return s;
				}

				/**
				 * @fn Circle2D
				 * @brief Un cercle.
				 * @param c Le centre.
				 * @param r Le rayon.
				 * @return La forme.
				 */
				static NkShape Circle2D(const NkVec2f &c, float32 r) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Circle_2D;
					s.p0 = {c.x, c.y, 0.f};
					s.radius = r;
					return s;
				}

				/**
				 * @fn Box2D
				 * @brief Une boîte 2D, orientée par un angle.
				 * @param center Le centre.
				 * @param halfExtents Les demi-côtés (demi-largeur, demi-hauteur).
				 * @param rot La rotation, en radians (0 : boîte alignée).
				 * @return La forme.
				 */
				static NkShape Box2D(const NkVec2f &center, const NkVec2f &halfExtents, float32 rot = 0.f) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Box_2D;
					s.p0 = {center.x, center.y, 0.f};
					s.p1 = {halfExtents.x, halfExtents.y, 0.f};
					s.rotation = rot;
					return s;
				}

				/**
				 * @fn Capsule2D
				 * @brief Une capsule 2D : le segment [a, b] gonflé d'un rayon.
				 * @param a La première extrémité du segment.
				 * @param b La seconde extrémité du segment.
				 * @param r Le rayon.
				 * @return La forme.
				 */
				static NkShape Capsule2D(const NkVec2f &a, const NkVec2f &b, float32 r) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Capsule_2D;
					s.p0 = {a.x, a.y, 0.f};
					s.p1 = {b.x, b.y, 0.f};
					s.radius = r;
					return s;
				}

				/**
				 * @fn Triangle2D
				 * @brief Un triangle 2D.
				 * @param verts3 Trois sommets (z ignoré), gardés vivants par l'appelant.
				 * @return La forme, qui pointe vers verts3.
				 */
				static NkShape Triangle2D(const NkVec3f *verts3) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Triangle_2D;
					s.verts = verts3;
					s.vertCount = 3;
					s.radius = 0.f;
					return s;
				}

				/**
				 * @fn Polygon2D
				 * @brief Un polygone convexe 2D.
				 * @param verts Les sommets dans le sens trigonométrique (z ignoré), gardés vivants par l'appelant.
				 * @param n Le nombre de sommets.
				 * @return La forme, qui pointe vers verts.
				 * @note Le test polygone contre polygone (NkCollidePolygons2D) ne lit que les 8 premiers sommets.
				 */
				static NkShape Polygon2D(const NkVec3f *verts, uint32 n) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Polygon_2D;
					s.verts = verts;
					s.vertCount = n;
					s.radius = 0.f;
					return s;
				}

				// ── Fabriques 3D ─────────────────────────────────────────────────

				/**
				 * @fn Sphere
				 * @brief Une sphère.
				 * @param c Le centre.
				 * @param r Le rayon.
				 * @return La forme.
				 */
				static NkShape Sphere(const NkVec3f &c, float32 r) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Sphere;
					s.p0 = c;
					s.radius = r;
					return s;
				}

				/**
				 * @fn Box3D
				 * @brief Une boîte 3D alignée sur les axes.
				 * @param center Le centre.
				 * @param halfExtents Les demi-côtés.
				 * @return La forme, d'orientation identité.
				 */
				static NkShape Box3D(const NkVec3f &center, const NkVec3f &halfExtents) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Box_3D;
					s.p0 = center;
					s.p1 = halfExtents;
					return s;
				}

				/**
				 * @fn OBB3D
				 * @brief Une boîte 3D orientée.
				 * @param center Le centre.
				 * @param halfExtents Les demi-côtés, dans le repère de la boîte.
				 * @param orient L'orientation de la boîte.
				 * @return La forme.
				 */
				static NkShape OBB3D(const NkVec3f &center, const NkVec3f &halfExtents,
									 const nkentseu::math::NkQuatf &orient) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Box_3D;
					s.p0 = center;
					s.p1 = halfExtents;
					s.orientation = orient;
					return s;
				}

				/**
				 * @fn Capsule3D
				 * @brief Une capsule 3D : le segment [a, b] gonflé d'un rayon.
				 * @param a La première extrémité du segment.
				 * @param b La seconde extrémité du segment.
				 * @param r Le rayon.
				 * @return La forme.
				 */
				static NkShape Capsule3D(const NkVec3f &a, const NkVec3f &b, float32 r) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Capsule_3D;
					s.p0 = a;
					s.p1 = b;
					s.radius = r;
					return s;
				}

				/**
				 * @fn Cylinder3D
				 * @brief Un cylindre.
				 * @param center Le centre.
				 * @param axisUnit L'axe, unitaire.
				 * @param halfHeight La demi-hauteur, le long de l'axe.
				 * @param r Le rayon.
				 * @return La forme.
				 */
				static NkShape Cylinder3D(const NkVec3f &center, const NkVec3f &axisUnit, float32 halfHeight,
										  float32 r) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Cylinder_3D;
					s.p0 = center;
					s.p1 = axisUnit;
					s.height = halfHeight;
					s.radius = r;
					return s;
				}

				/**
				 * @fn Cone3D
				 * @brief Un cône.
				 * @param baseCenter Le centre du disque de base.
				 * @param axisUnit L'axe, unitaire, de la base vers la pointe.
				 * @param fullHeight La hauteur, de la base à la pointe.
				 * @param baseRadius Le rayon de la base.
				 * @return La forme.
				 */
				static NkShape Cone3D(const NkVec3f &baseCenter, const NkVec3f &axisUnit, float32 fullHeight,
									  float32 baseRadius) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Cone_3D;
					s.p0 = baseCenter;
					s.p1 = axisUnit;
					s.height = fullHeight;
					s.radius = baseRadius;
					return s;
				}

				/**
				 * @fn Triangle3D
				 * @brief Un triangle 3D.
				 * @param verts3 Trois sommets, gardés vivants par l'appelant.
				 * @return La forme, qui pointe vers verts3.
				 */
				static NkShape Triangle3D(const NkVec3f *verts3) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Triangle_3D;
					s.verts = verts3;
					s.vertCount = 3;
					s.radius = 0.f;
					return s;
				}

				/**
				 * @fn Convex3D
				 * @brief Une enveloppe convexe, donnée par ses sommets.
				 * @param verts Les sommets, gardés vivants par l'appelant.
				 * @param n Le nombre de sommets.
				 * @return La forme, qui pointe vers verts.
				 */
				static NkShape Convex3D(const NkVec3f *verts, uint32 n) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Convex_3D;
					s.verts = verts;
					s.vertCount = n;
					s.radius = 0.f;
					return s;
				}

				/**
				 * @fn Plane3D
				 * @brief Un demi-espace infini, borné par un plan.
				 * @param point Un point du plan.
				 * @param normalUnit La normale, unitaire, tournée vers l'extérieur.
				 * @return La forme ; le solide est du côté opposé à la normale : dot(n, x - point) <= 0.
				 */
				static NkShape Plane3D(const NkVec3f &point, const NkVec3f &normalUnit) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Plane_3D;
					s.p0 = point;
					s.p1 = normalUnit;
					s.radius = 0.f;
					return s;
				}

				// ── Concaves / composite (statiques sauf compound) ───────────────

				/**
				 * @fn Trimesh3D
				 * @brief Une soupe de triangles (statique).
				 * @param verts Les sommets, gardés vivants par l'appelant.
				 * @param vertN Le nombre de sommets.
				 * @param indices Trois indices de sommet par triangle, gardés vivants par l'appelant.
				 * @param indexN Le nombre d'indices (trois fois le nombre de triangles).
				 * @return La forme, qui pointe vers verts et indices.
				 */
				static NkShape Trimesh3D(const NkVec3f *verts, uint32 vertN, const uint32 *indices,
										 uint32 indexN) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Trimesh_3D;
					s.verts = verts;
					s.vertCount = vertN;
					s.indices = indices;
					s.indexCount = indexN;
					s.radius = 0.f;
					return s;
				}

				/**
				 * @fn Heightfield3D
				 * @brief Un champ de hauteur : une grille régulière de hauteurs Y.
				 * @param origin Le coin de la grille aux plus petits x et z ; origin.y s'ajoute à chaque hauteur.
				 * @param cellX Le pas de la grille le long de X.
				 * @param cellZ Le pas de la grille le long de Z.
				 * @param heights Les rows * cols hauteurs, ligne par ligne (indice r * cols + c), gardées vivantes
				 *        par l'appelant et relues à chaque test.
				 * @param rows Le nombre de lignes, le long de Z.
				 * @param cols Le nombre de colonnes, le long de X.
				 * @return La forme, qui pointe vers heights.
				 */
				static NkShape Heightfield3D(const NkVec3f &origin, float32 cellX, float32 cellZ,
											 const float32 *heights, uint32 rows, uint32 cols) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Heightfield_3D;
					s.p0 = origin;
					s.p1 = {cellX, 0.f, cellZ};
					s.heights = heights;
					s.rows = rows;
					s.cols = cols;
					s.radius = 0.f;
					return s;
				}

				/**
				 * @fn Chain2D
				 * @brief Une ligne brisée 2D (sol, terrain) : un segment entre deux sommets consécutifs.
				 * @param verts Les sommets (z ignoré), gardés vivants par l'appelant.
				 * @param n Le nombre de sommets.
				 * @return La forme, qui pointe vers verts.
				 */
				static NkShape Chain2D(const NkVec3f *verts, uint32 n) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Chain_2D;
					s.verts = verts;
					s.vertCount = n;
					s.radius = 0.f;
					return s;
				}

				/**
				 * @fn Compound
				 * @brief Une forme composée de sous-formes.
				 * @param children Les sous-formes, gardées vivantes par l'appelant.
				 * @param n Le nombre de sous-formes.
				 * @param offset Le décalage ajouté à toutes les sous-formes (rangé dans p0).
				 * @return La forme, qui pointe vers children.
				 */
				static NkShape Compound(const NkShape *children, uint32 n, const NkVec3f &offset = {}) noexcept {
					NkShape s;
					s.type = NkShapeType::NK_ShapeType_Compound;
					s.children = children;
					s.childCount = n;
					s.p0 = offset;
					s.radius = 0.f;
					return s;
				}
		};

		/**
		 * @fn NkBoxAligned
		 * @brief Dit si une boîte 3D est alignée sur les axes, donc éligible aux tests rapides de boîtes.
		 * @param s La forme (son orientation seule est lue).
		 * @return true si les parties x, y et z du quaternion valent moins de 1e-5 en valeur absolue ;
		 *         sinon la boîte est orientée et passe par GJK et EPA.
		 */
		NK_FORCE_INLINE bool NkBoxAligned(const NkShape &s) noexcept {
			const nkentseu::math::NkQuatf &q = s.orientation;
			return math::NkAbs(q.x) < 1e-5f && math::NkAbs(q.y) < 1e-5f && math::NkAbs(q.z) < 1e-5f;
		}

		/**
		 * @fn NkComputeAABB3D
		 * @brief La boîte englobante alignée d'une forme 3D, pour la phase large.
		 * @param s La forme.
		 * @return La boîte qui contient la forme. Le plan rend une boîte immense (±1e18) ; un type
		 *         2D, ou une forme sans sommets, rend la boîte réduite au point p0.
		 * @note Le champ de hauteur parcourt toutes ses hauteurs à chaque appel (coût rows * cols).
		 */
		NK_FORCE_INLINE NkAABB3D NkComputeAABB3D(const NkShape &s) noexcept {
			NkAABB3D box;
			switch (s.type) {
				case NkShapeType::NK_ShapeType_Sphere: {
					NkVec3f r{s.radius, s.radius, s.radius};
					box.min = s.p0 - r;
					box.max = s.p0 + r;
					break;
				}
				case NkShapeType::NK_ShapeType_Box_3D: {
					// OBB : enveloppe alignée = somme des |axes monde * demi-extents| (identité = AABB).
					NkVec3f ex = s.orientation * NkVec3f{s.p1.x, 0.f, 0.f};
					NkVec3f ey = s.orientation * NkVec3f{0.f, s.p1.y, 0.f};
					NkVec3f ez = s.orientation * NkVec3f{0.f, 0.f, s.p1.z};
					NkVec3f e{math::NkAbs(ex.x) + math::NkAbs(ey.x) + math::NkAbs(ez.x),
							  math::NkAbs(ex.y) + math::NkAbs(ey.y) + math::NkAbs(ez.y),
							  math::NkAbs(ex.z) + math::NkAbs(ey.z) + math::NkAbs(ez.z)};
					box.min = s.p0 - e;
					box.max = s.p0 + e;
					break;
				}
				case NkShapeType::NK_ShapeType_Capsule_3D: {
					NkVec3f r{s.radius, s.radius, s.radius};
					NkVec3f mn{math::NkMin(s.p0.x, s.p1.x), math::NkMin(s.p0.y, s.p1.y), math::NkMin(s.p0.z, s.p1.z)};
					NkVec3f mx{math::NkMax(s.p0.x, s.p1.x), math::NkMax(s.p0.y, s.p1.y), math::NkMax(s.p0.z, s.p1.z)};
					box.min = mn - r;
					box.max = mx + r;
					break;
				}
				case NkShapeType::NK_ShapeType_Cylinder_3D: {
					// ext_i = demiHauteur*|axe_i| + rayon*sqrt(1 - axe_i^2)  (enveloppe exacte du cylindre)
					const NkVec3f &a = s.p1;
					NkVec3f e{s.height * math::NkAbs(a.x) + s.radius * math::NkSqrt(math::NkMax(0.f, 1.f - a.x * a.x)),
							  s.height * math::NkAbs(a.y) + s.radius * math::NkSqrt(math::NkMax(0.f, 1.f - a.y * a.y)),
							  s.height * math::NkAbs(a.z) + s.radius * math::NkSqrt(math::NkMax(0.f, 1.f - a.z * a.z))};
					box.min = s.p0 - e;
					box.max = s.p0 + e;
					break;
				}
				case NkShapeType::NK_ShapeType_Cone_3D: {
					// disque de base (centre p0, rayon) etendu par l'apex.
					const NkVec3f &a = s.p1;
					NkVec3f er{s.radius * math::NkSqrt(math::NkMax(0.f, 1.f - a.x * a.x)),
							   s.radius * math::NkSqrt(math::NkMax(0.f, 1.f - a.y * a.y)),
							   s.radius * math::NkSqrt(math::NkMax(0.f, 1.f - a.z * a.z))};
					NkVec3f apex = s.p0 + a * s.height;
					box.min = {math::NkMin(s.p0.x - er.x, apex.x), math::NkMin(s.p0.y - er.y, apex.y),
							   math::NkMin(s.p0.z - er.z, apex.z)};
					box.max = {math::NkMax(s.p0.x + er.x, apex.x), math::NkMax(s.p0.y + er.y, apex.y),
							   math::NkMax(s.p0.z + er.z, apex.z)};
					break;
				}
				case NkShapeType::NK_ShapeType_Triangle_3D:
				case NkShapeType::NK_ShapeType_Convex_3D: {
					if (s.verts && s.vertCount) {
						box.min = box.max = s.verts[0];
						for (uint32 i = 1; i < s.vertCount; ++i)
							box.Expand(s.verts[i]);
					} else {
						box.min = s.p0;
						box.max = s.p0;
					}
					break;
				}
				case NkShapeType::NK_ShapeType_Plane_3D: {
					const float32 big = 1e18f;
					box.min = {-big, -big, -big};
					box.max = {big, big, big};
					break;
				}
				case NkShapeType::NK_ShapeType_Trimesh_3D: {
					if (s.verts && s.vertCount) {
						box.min = box.max = s.verts[0];
						for (uint32 i = 1; i < s.vertCount; ++i)
							box.Expand(s.verts[i]);
					} else {
						box.min = s.p0;
						box.max = s.p0;
					}
					break;
				}
				case NkShapeType::NK_ShapeType_Heightfield_3D: {
					const float32 w = (s.cols > 0 ? (float32)(s.cols - 1) : 0.f) * s.p1.x;
					const float32 d = (s.rows > 0 ? (float32)(s.rows - 1) : 0.f) * s.p1.z;
					float32 ymin = 0.f, ymax = 0.f;
					if (s.heights && s.rows * s.cols) {
						ymin = ymax = s.heights[0];
						for (uint32 i = 1; i < s.rows * s.cols; ++i) {
							ymin = math::NkMin(ymin, s.heights[i]);
							ymax = math::NkMax(ymax, s.heights[i]);
						}
					}
					box.min = {s.p0.x, s.p0.y + ymin, s.p0.z};
					box.max = {s.p0.x + w, s.p0.y + ymax, s.p0.z + d};
					break;
				}
				case NkShapeType::NK_ShapeType_Compound: {
					if (s.children && s.childCount) {
						NkAABB3D c0 = NkComputeAABB3D(s.children[0]);
						box.min = c0.min + s.p0;
						box.max = c0.max + s.p0;
						for (uint32 i = 1; i < s.childCount; ++i) {
							NkAABB3D ci = NkComputeAABB3D(s.children[i]);
							box.Expand(ci.min + s.p0);
							box.Expand(ci.max + s.p0);
						}
					} else {
						box.min = s.p0;
						box.max = s.p0;
					}
					break;
				}
				default: {
					box.min = s.p0;
					box.max = s.p0;
					break;
				}
			}
			return box;
		}

		/**
		 * @fn NkComputeAABB2D
		 * @brief La boîte englobante alignée d'une forme 2D, pour la phase large.
		 * @param s La forme.
		 * @return La boîte qui contient la forme (la boîte 2D tient compte de sa rotation). Le
		 *         point, un type 3D, ou une forme sans sommets rend la boîte réduite au point (p0.x, p0.y).
		 */
		NK_FORCE_INLINE NkAABB2D NkComputeAABB2D(const NkShape &s) noexcept {
			NkAABB2D box;
			const NkVec2f c{s.p0.x, s.p0.y};
			switch (s.type) {
				case NkShapeType::NK_ShapeType_Circle_2D: {
					NkVec2f r{s.radius, s.radius};
					box.min = c - r;
					box.max = c + r;
					break;
				}
				case NkShapeType::NK_ShapeType_Box_2D: {
					// demi-extents étendus par la rotation (enveloppe alignée de l'OBB)
					const float32 ca = math::NkAbs(math::NkCos(s.rotation));
					const float32 sa = math::NkAbs(math::NkSin(s.rotation));
					NkVec2f e{s.p1.x * ca + s.p1.y * sa, s.p1.x * sa + s.p1.y * ca};
					box.min = c - e;
					box.max = c + e;
					break;
				}
				case NkShapeType::NK_ShapeType_Capsule_2D:
				case NkShapeType::NK_ShapeType_Segment_2D: {
					NkVec2f a{s.p0.x, s.p0.y}, b{s.p1.x, s.p1.y}, r{s.radius, s.radius};
					NkVec2f mn{math::NkMin(a.x, b.x), math::NkMin(a.y, b.y)};
					NkVec2f mx{math::NkMax(a.x, b.x), math::NkMax(a.y, b.y)};
					box.min = mn - r;
					box.max = mx + r;
					break;
				}
				case NkShapeType::NK_ShapeType_Triangle_2D:
				case NkShapeType::NK_ShapeType_Polygon_2D:
				case NkShapeType::NK_ShapeType_Chain_2D: {
					if (s.verts && s.vertCount) {
						NkVec2f v0{s.verts[0].x, s.verts[0].y};
						box.min = box.max = v0;
						for (uint32 i = 1; i < s.vertCount; ++i)
							box.Expand({s.verts[i].x, s.verts[i].y});
					} else {
						box.min = c;
						box.max = c;
					}
					break;
				}
				default: {
					box.min = c;
					box.max = c;
					break;
				}
			}
			return box;
		}

	} // namespace collision
} // namespace nkentseu

#endif // __NKENTSEU_NKCOLLISION_NKCOLSHAPES_H__
