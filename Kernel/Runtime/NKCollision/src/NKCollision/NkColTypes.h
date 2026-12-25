//
// NkColTypes.h
// =============================================================================
// Description :
//   Les types de base de NKCollision, en 2D et en 3D : le type d'une forme, les
//   boîtes englobantes alignées, les contacts et les rayons.
//
// Caractéristiques :
//   - Repose sur NKMath (vecteurs) et NKCore (types primitifs), aucune std::.
//   - Les conteneurs viennent de NKContainers, la mémoire de NKMemory.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkColTypes.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Types de base de NKCollision : type de forme, boîtes englobantes, contacts et rayons.
 * @ingroup CollisionModule
 */

#pragma once

#ifndef __NKENTSEU_NKCOLLISION_NKCOLTYPES_H__
#define __NKENTSEU_NKCOLLISION_NKCOLTYPES_H__
#include "NKMath/NKMath.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace collision {

		using nkentseu::float32;
		using nkentseu::int32;
		using nkentseu::uint32;
		using nkentseu::uint8;
		using nkentseu::math::NkVec2f;
		using nkentseu::math::NkVec3f;

		/**
		 * @enum NkShapeType
		 * @brief Le type d'une forme de collision, 2D ou 3D.
		 * @note Trois familles, selon le test fin qui les traite : les convexes passent par
		 *       une fonction de support (GJK et EPA) ; le plan a son test à lui ; les concaves
		 *       et les composées se découpent en morceaux convexes. Les types 2D viennent
		 *       d'abord, puis les 3D : NkShapeIs2D, NkShapeIsConvex et NkShapeIsConcave
		 *       s'appuient sur cet ordre.
		 * @ingroup CollisionModule
		 */
		enum class NkShapeType : uint8 {
			// ── 2D convexes ──────────────────────────────────────────────────
			NK_ShapeType_Point_2D = 0, ///< Un point (sans surface, utile pour les requêtes).
			NK_ShapeType_Segment_2D,   ///< Un segment de a à b, d'épaisseur nulle.
			NK_ShapeType_Circle_2D,	   ///< Un cercle : centre et rayon.
			NK_ShapeType_Capsule_2D,   ///< Un segment de a à b gonflé d'un rayon.
			NK_ShapeType_Triangle_2D,  ///< Un triangle : trois sommets (verts).
			NK_ShapeType_Box_2D,	   ///< Une boîte orientée : centre, demi-côtés, rotation en radians.
			NK_ShapeType_Polygon_2D,   ///< Un polygone convexe, sommets dans le sens trigonométrique (verts).
			// ── 2D concave / statique ────────────────────────────────────────
			NK_ShapeType_Chain_2D, ///< Une ligne brisée concave (sol, terrain 2D), statique.
			// ── 3D convexes ──────────────────────────────────────────────────
			NK_ShapeType_Sphere,	  ///< Une sphère : centre et rayon.
			NK_ShapeType_Capsule_3D,  ///< Un segment de a à b gonflé d'un rayon.
			NK_ShapeType_Triangle_3D, ///< Un triangle : trois sommets (verts).
			NK_ShapeType_Box_3D,	  ///< Une boîte : centre, demi-côtés, orientation (identité : alignée).
			NK_ShapeType_Cylinder_3D, ///< Un cylindre : centre, axe unitaire (p1), demi-hauteur, rayon.
			NK_ShapeType_Cone_3D,	  ///< Un cône : centre de la base (p0), axe unitaire (p1), hauteur, rayon de base.
			NK_ShapeType_Convex_3D,	  ///< Une enveloppe convexe donnée par ses sommets (verts).
			// ── 3D analytique special ────────────────────────────────────────
			NK_ShapeType_Plane_3D, ///< Un demi-espace infini : un point (p0) et une normale (p1).
			// ── 3D concave / composite (statique) ────────────────────────────
			NK_ShapeType_Heightfield_3D, ///< Un champ de hauteur : une grille régulière de hauteurs.
			NK_ShapeType_Trimesh_3D,	 ///< Une soupe de triangles (sommets et indices), statique.
			NK_ShapeType_Compound,		 ///< Plusieurs sous-formes, décalées d'un même vecteur (2D ou 3D).
			NK_ShapeType_Count ///< Le nombre de types (pas un type).
		};

		/**
		 * @fn NkShapeIs2D
		 * @brief Dit si un type de forme est 2D.
		 * @param t Le type à classer.
		 * @return true pour les types de NK_ShapeType_Point_2D à NK_ShapeType_Chain_2D, false sinon.
		 * @note NK_ShapeType_Compound compte comme 3D, même quand ses enfants sont 2D.
		 */
		NK_FORCE_INLINE bool NkShapeIs2D(NkShapeType t) noexcept {
			return (uint8)t <= (uint8)NkShapeType::NK_ShapeType_Chain_2D;
		}

		/**
		 * @fn NkShapeIsConvex
		 * @brief Dit si un type de forme est convexe, donc traité par GJK et EPA.
		 * @param t Le type à classer.
		 * @return true pour les sept convexes 2D (point, segment, cercle, capsule, triangle,
		 *         boîte, polygone) et les sept convexes 3D (sphère, capsule, triangle, boîte,
		 *         cylindre, cône, enveloppe) ; false pour le plan, les concaves et la composée.
		 */
		NK_FORCE_INLINE bool NkShapeIsConvex(NkShapeType t) noexcept {
			switch (t) {
				case NkShapeType::NK_ShapeType_Point_2D:
				case NkShapeType::NK_ShapeType_Segment_2D:
				case NkShapeType::NK_ShapeType_Circle_2D:
				case NkShapeType::NK_ShapeType_Capsule_2D:
				case NkShapeType::NK_ShapeType_Triangle_2D:
				case NkShapeType::NK_ShapeType_Box_2D:
				case NkShapeType::NK_ShapeType_Polygon_2D:
				case NkShapeType::NK_ShapeType_Sphere:
				case NkShapeType::NK_ShapeType_Capsule_3D:
				case NkShapeType::NK_ShapeType_Triangle_3D:
				case NkShapeType::NK_ShapeType_Box_3D:
				case NkShapeType::NK_ShapeType_Cylinder_3D:
				case NkShapeType::NK_ShapeType_Cone_3D:
				case NkShapeType::NK_ShapeType_Convex_3D:
					return true;
				default:
					return false;
			}
		}

		/**
		 * @fn NkShapeIsConcave
		 * @brief Dit si un type de forme est concave ou composé, donc découpé en morceaux convexes.
		 * @param t Le type à classer.
		 * @return true pour la ligne brisée 2D, le champ de hauteur, la soupe de triangles et la
		 *         forme composée ; false sinon.
		 */
		NK_FORCE_INLINE bool NkShapeIsConcave(NkShapeType t) noexcept {
			return t == NkShapeType::NK_ShapeType_Chain_2D || t == NkShapeType::NK_ShapeType_Heightfield_3D ||
				   t == NkShapeType::NK_ShapeType_Trimesh_3D || t == NkShapeType::NK_ShapeType_Compound;
		}

		/**
		 * @struct NkAABB2D
		 * @brief Boîte englobante alignée sur les axes, en 2D (phase large).
		 * @note Les comparaisons comptent les bords : deux boîtes qui se touchent se chevauchent.
		 * @ingroup CollisionModule
		 */
		struct NkAABB2D {
				NkVec2f min{0.f, 0.f}; ///< Le coin bas gauche.
				NkVec2f max{0.f, 0.f}; ///< Le coin haut droit.

				/**
				 * @fn Center
				 * @brief Le centre de la boîte.
				 * @return (min + max) / 2.
				 */
				NK_FORCE_INLINE NkVec2f Center() const noexcept {
					return (min + max) * 0.5f;
				}

				/**
				 * @fn Extents
				 * @brief Les demi-côtés de la boîte.
				 * @return (max - min) / 2.
				 */
				NK_FORCE_INLINE NkVec2f Extents() const noexcept {
					return (max - min) * 0.5f;
				}

				/**
				 * @fn Overlaps
				 * @brief Dit si cette boîte et une autre se chevauchent.
				 * @param o L'autre boîte.
				 * @return true si elles se chevauchent ou se touchent.
				 */
				NK_FORCE_INLINE bool Overlaps(const NkAABB2D &o) const noexcept {
					return min.x <= o.max.x && max.x >= o.min.x && min.y <= o.max.y && max.y >= o.min.y;
				}

				/**
				 * @fn Contains
				 * @brief Dit si un point est dans la boîte.
				 * @param p Le point.
				 * @return true si p est dedans ou sur un bord.
				 */
				NK_FORCE_INLINE bool Contains(const NkVec2f &p) const noexcept {
					return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y;
				}

				/**
				 * @fn Expand
				 * @brief Agrandit la boîte juste assez pour contenir un point.
				 * @param p Le point à contenir.
				 */
				NK_FORCE_INLINE void Expand(const NkVec2f &p) noexcept {
					if (p.x < min.x)
						min.x = p.x;
					if (p.y < min.y)
						min.y = p.y;
					if (p.x > max.x)
						max.x = p.x;
					if (p.y > max.y)
						max.y = p.y;
				}

				/**
				 * @fn Merged
				 * @brief La plus petite boîte qui contient cette boîte et une autre.
				 * @param o L'autre boîte.
				 * @return La boîte réunie ; cette boîte ne change pas.
				 */
				NK_FORCE_INLINE NkAABB2D Merged(const NkAABB2D &o) const noexcept {
					NkAABB2D r;
					r.min = {math::NkMin(min.x, o.min.x), math::NkMin(min.y, o.min.y)};
					r.max = {math::NkMax(max.x, o.max.x), math::NkMax(max.y, o.max.y)};
					return r;
				}

				/**
				 * @fn Grow
				 * @brief Écarte chaque côté de la boîte d'une marge.
				 * @param margin La marge, dans l'unité du monde ; négative, elle rétrécit la boîte.
				 */
				NK_FORCE_INLINE void Grow(float32 margin) noexcept {
					min.x -= margin;
					min.y -= margin;
					max.x += margin;
					max.y += margin;
				}
		};

		/**
		 * @struct NkAABB3D
		 * @brief Boîte englobante alignée sur les axes, en 3D (phase large, arbre NkDbvh).
		 * @note Les comparaisons comptent les bords : deux boîtes qui se touchent se chevauchent.
		 * @ingroup CollisionModule
		 */
		struct NkAABB3D {
				NkVec3f min{0.f, 0.f, 0.f}; ///< Le coin des plus petites coordonnées.
				NkVec3f max{0.f, 0.f, 0.f}; ///< Le coin des plus grandes coordonnées.

				/**
				 * @fn Center
				 * @brief Le centre de la boîte.
				 * @return (min + max) / 2.
				 */
				NK_FORCE_INLINE NkVec3f Center() const noexcept {
					return (min + max) * 0.5f;
				}

				/**
				 * @fn Extents
				 * @brief Les demi-côtés de la boîte.
				 * @return (max - min) / 2.
				 */
				NK_FORCE_INLINE NkVec3f Extents() const noexcept {
					return (max - min) * 0.5f;
				}

				/**
				 * @fn Overlaps
				 * @brief Dit si cette boîte et une autre se chevauchent.
				 * @param o L'autre boîte.
				 * @return true si elles se chevauchent ou se touchent.
				 */
				NK_FORCE_INLINE bool Overlaps(const NkAABB3D &o) const noexcept {
					return min.x <= o.max.x && max.x >= o.min.x && min.y <= o.max.y && max.y >= o.min.y &&
						   min.z <= o.max.z && max.z >= o.min.z;
				}

				/**
				 * @fn Contains
				 * @brief Dit si un point est dans la boîte.
				 * @param p Le point.
				 * @return true si p est dedans ou sur une face.
				 */
				NK_FORCE_INLINE bool Contains(const NkVec3f &p) const noexcept {
					return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y && p.z >= min.z && p.z <= max.z;
				}

				/**
				 * @fn Expand
				 * @brief Agrandit la boîte juste assez pour contenir un point.
				 * @param p Le point à contenir.
				 */
				NK_FORCE_INLINE void Expand(const NkVec3f &p) noexcept {
					if (p.x < min.x)
						min.x = p.x;
					if (p.y < min.y)
						min.y = p.y;
					if (p.z < min.z)
						min.z = p.z;
					if (p.x > max.x)
						max.x = p.x;
					if (p.y > max.y)
						max.y = p.y;
					if (p.z > max.z)
						max.z = p.z;
				}

				/**
				 * @fn Merged
				 * @brief La plus petite boîte qui contient cette boîte et une autre.
				 * @param o L'autre boîte.
				 * @return La boîte réunie ; cette boîte ne change pas.
				 */
				NK_FORCE_INLINE NkAABB3D Merged(const NkAABB3D &o) const noexcept {
					NkAABB3D r;
					r.min = {math::NkMin(min.x, o.min.x), math::NkMin(min.y, o.min.y), math::NkMin(min.z, o.min.z)};
					r.max = {math::NkMax(max.x, o.max.x), math::NkMax(max.y, o.max.y), math::NkMax(max.z, o.max.z)};
					return r;
				}

				/**
				 * @fn Grow
				 * @brief Écarte chaque face de la boîte d'une marge.
				 * @param m La marge, dans l'unité du monde ; négative, elle rétrécit la boîte.
				 */
				NK_FORCE_INLINE void Grow(float32 m) noexcept {
					min.x -= m;
					min.y -= m;
					min.z -= m;
					max.x += m;
					max.y += m;
					max.z += m;
				}
		};

		/**
		 * @struct NkContactPoint2D
		 * @brief Un point de contact 2D, produit par le test fin.
		 * @ingroup CollisionModule
		 */
		struct NkContactPoint2D {
				NkVec2f point{};	 ///< Le point de contact, dans le repère du monde.
				float32 depth = 0.f; ///< La profondeur de pénétration (positive quand les formes se chevauchent).
				uint32 id = 0;		 ///< L'élément source (arête, sommet), stable d'une image à l'autre si le test le pose.
		};

		/**
		 * @struct NkManifold2D
		 * @brief Le résultat d'un test fin 2D : une normale et jusqu'à deux points de contact.
		 * @note La normale va de la forme A vers la forme B, unitaire, sauf mention contraire
		 *       du test qui la remplit (NkCircleBox2D).
		 * @ingroup CollisionModule
		 */
		struct NkManifold2D {
				NkVec2f normal{};			 ///< La normale du contact, de A vers B, unitaire.
				NkContactPoint2D points[2]; ///< Les points de contact ; seuls les `count` premiers comptent.
				int32 count = 0;			 ///< Le nombre de points ; 0 : pas de contact.

				/**
				 * @fn Hit
				 * @brief Dit s'il y a contact.
				 * @return true si count est positif.
				 */
				NK_FORCE_INLINE bool Hit() const noexcept {
					return count > 0;
				}
		};

		/**
		 * @struct NkContactPoint3D
		 * @brief Un point de contact 3D, produit par le test fin.
		 * @ingroup CollisionModule
		 */
		struct NkContactPoint3D {
				NkVec3f point{};	 ///< Le point de contact, dans le repère du monde.
				float32 depth = 0.f; ///< La profondeur de pénétration (positive quand les formes se chevauchent).
				uint32 id = 0;		 ///< L'élément source, stable d'une image à l'autre si le test le pose (amorce du solveur).
		};

		/**
		 * @struct NkManifold3D
		 * @brief Le résultat d'un test fin 3D : une normale et jusqu'à quatre points de contact.
		 * @note La normale va de la forme A vers la forme B, unitaire, sauf mention contraire
		 *       du test qui la remplit (NkSphereBox). Quatre points : le contact d'une face de boîte.
		 * @ingroup CollisionModule
		 */
		struct NkManifold3D {
				NkVec3f normal{};			 ///< La normale du contact, de A vers B, unitaire.
				NkContactPoint3D points[4]; ///< Les points de contact ; seuls les `count` premiers comptent.
				int32 count = 0;			 ///< Le nombre de points ; 0 : pas de contact.

				/**
				 * @fn Hit
				 * @brief Dit s'il y a contact.
				 * @return true si count est positif.
				 */
				NK_FORCE_INLINE bool Hit() const noexcept {
					return count > 0;
				}
		};

		/**
		 * @struct NkRay2D
		 * @brief Un rayon 2D : une origine, une direction et une distance maximale.
		 * @note Les tests de rayon 2D lisent `t` comme une distance : la direction doit être unitaire.
		 * @ingroup CollisionModule
		 */
		struct NkRay2D {
				NkVec2f origin{};		///< Le point de départ.
				NkVec2f dir{1.f, 0.f}; ///< La direction, unitaire.
				float32 maxT = 1e30f;	///< La distance au-delà de laquelle un contact est ignoré.
		};

		/**
		 * @struct NkRay3D
		 * @brief Un rayon 3D : une origine, une direction et une distance maximale.
		 * @note Les tests lisent `t` comme une distance le long de `dir` : la direction doit être unitaire.
		 * @ingroup CollisionModule
		 */
		struct NkRay3D {
				NkVec3f origin{};			///< Le point de départ.
				NkVec3f dir{0.f, 0.f, 1.f}; ///< La direction, unitaire.
				float32 maxT = 1e30f;		///< La distance au-delà de laquelle un contact est ignoré.
		};

		/**
		 * @struct NkRayHit2D
		 * @brief Ce qu'un rayon 2D a touché.
		 * @ingroup CollisionModule
		 */
		struct NkRayHit2D {
				bool hit = false;	 ///< true si le rayon a touché quelque chose.
				float32 t = 0.f;	 ///< La distance le long du rayon jusqu'au point touché.
				NkVec2f point{};	 ///< Le point touché.
				NkVec2f normal{};	 ///< La normale de la surface au point touché.
				uint32 bodyId = 0; ///< Le corps touché ; rempli par NkWorld::Raycast2D, 0 ailleurs.
		};

		/**
		 * @struct NkRayHit3D
		 * @brief Ce qu'un rayon 3D a touché, avec les coordonnées barycentriques sur un triangle.
		 * @note `u` et `v` servent à interpoler un attribut de sommet au point touché, par exemple
		 *       uv = (1 - u - v) * uv0 + u * uv1 + v * uv2. Le détail :
		 *       Docs/reference/fr/NKCollision/NkRayHit3D.md.
		 * @ingroup CollisionModule
		 */
		struct NkRayHit3D {
				bool hit = false;	 ///< true si le rayon a touché quelque chose.
				float32 t = 0.f;	 ///< La distance le long du rayon jusqu'au point touché.
				NkVec3f point{};	 ///< Le point touché.
				NkVec3f normal{};	 ///< La normale de la surface au point touché.
				uint32 bodyId = 0; ///< Le corps touché ; rempli par NkWorld::Raycast3D, 0 ailleurs.

				float32 u = 0.f; ///< Barycentrique du deuxième sommet ; remplie par NkRayTriangle3D, 0 ailleurs.
				float32 v = 0.f; ///< Barycentrique du troisième sommet ; remplie par NkRayTriangle3D, 0 ailleurs.

				/** @brief La valeur de triangleIndex tant que personne ne l'a posée. */
				static const uint32 kNoTriangle = 0xFFFFFFFFu;
				uint32 triangleIndex = kNoTriangle; ///< Le triangle touché, posé par l'appelant qui parcourt un maillage.
		};

	} // namespace collision
} // namespace nkentseu

#endif // __NKENTSEU_NKCOLLISION_NKCOLTYPES_H__
