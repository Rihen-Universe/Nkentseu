//
// NkColSAT.h
// =============================================================================
// Description :
//   Les boîtes 2D ORIENTÉES par le théorème des axes séparateurs : boîte contre
//   boîte et boîte contre cercle. Complète NkColTests.h, dont les boîtes sont
//   alignées sur les axes.
//
// Caractéristiques :
//   - Le manifold porte la normale de A vers B (l'axe de plus faible pénétration),
//     la profondeur et un seul point.
//   - La boîte 3D orientée passe par NkColClip.h (NkCollideBoxBox3D).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkColSAT.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Boîtes 2D orientées par les axes séparateurs : boîte contre boîte, boîte contre cercle.
 * @ingroup CollisionModule
 */

#pragma once

#ifndef __NKENTSEU_NKCOLLISION_NKCOLSAT_H__
#define __NKENTSEU_NKCOLLISION_NKCOLSAT_H__
#include "NKCollision/NkColTests.h"

namespace nkentseu {
	namespace collision {

		/**
		 * @fn NkOBB2DAxes
		 * @brief Les deux axes d'une boîte 2D orientée.
		 * @param rot La rotation de la boîte, en radians.
		 * @param u Reçoit l'axe local x tourné : (cos rot, sin rot).
		 * @param v Reçoit l'axe local y tourné, perpendiculaire à u : (-sin rot, cos rot).
		 */
		NK_FORCE_INLINE void NkOBB2DAxes(float32 rot, NkVec2f &u, NkVec2f &v) noexcept {
			const float32 c = math::NkCos(rot), s = math::NkSin(rot);
			u = {c, s};
			v = {-s, c};
		}

		/**
		 * @fn NkOBB2DProjRadius
		 * @brief La demi-longueur de l'ombre d'une boîte 2D orientée sur un axe.
		 * @param h Les demi-côtés de la boîte.
		 * @param u Le premier axe de la boîte (NkOBB2DAxes).
		 * @param v Le second axe de la boîte.
		 * @param axis L'axe de projection, unitaire.
		 * @return h.x |u · axis| + h.y |v · axis|.
		 */
		NK_FORCE_INLINE float32 NkOBB2DProjRadius(const NkVec2f &h, const NkVec2f &u, const NkVec2f &v,
												  const NkVec2f &axis) noexcept {
			return h.x * math::NkAbs(u.Dot(axis)) + h.y * math::NkAbs(v.Dot(axis));
		}

		/**
		 * @fn NkOBB2DvsOBB2D
		 * @brief Test fin de deux boîtes 2D orientées, sur leurs quatre axes.
		 * @param c0 Le centre de la boîte A.
		 * @param h0 Les demi-côtés de la boîte A.
		 * @param r0 La rotation de la boîte A, en radians.
		 * @param c1 Le centre de la boîte B.
		 * @param h1 Les demi-côtés de la boîte B.
		 * @param r1 La rotation de la boîte B, en radians.
		 * @param m Reçoit le contact : la normale de A vers B sur l'axe de plus faible pénétration, la
		 *        profondeur et un point (le bord de A sur cet axe). Inchangé s'il n'y a pas de contact.
		 * @return true si les boîtes se chevauchent strictement.
		 * @note Un seul point : pour un empilement stable, NkCollidePolygons2D en rend deux.
		 */
		inline bool NkOBB2DvsOBB2D(const NkVec2f &c0, const NkVec2f &h0, float32 r0, const NkVec2f &c1,
								   const NkVec2f &h1, float32 r1, NkManifold2D &m) noexcept {
			NkVec2f u0, v0, u1, v1;
			NkOBB2DAxes(r0, u0, v0);
			NkOBB2DAxes(r1, u1, v1);
			const NkVec2f d = c1 - c0;
			const NkVec2f axes[4] = {u0, v0, u1, v1};
			float32 minOverlap = 1e30f;
			NkVec2f minAxis{1.f, 0.f};
			for (int32 i = 0; i < 4; ++i) {
				const NkVec2f ax = axes[i];
				float32 ra = NkOBB2DProjRadius(h0, u0, v0, ax);
				float32 rb = NkOBB2DProjRadius(h1, u1, v1, ax);
				float32 dist = math::NkAbs(d.Dot(ax));
				float32 overlap = (ra + rb) - dist;
				if (overlap <= 0.f)
					return false; // axe séparateur trouvé
				if (overlap < minOverlap) {
					minOverlap = overlap;
					minAxis = ax;
				}
			}
			// Oriente la normale de A vers B.
			if (d.Dot(minAxis) < 0.f)
				minAxis = minAxis * -1.f;
			m.normal = minAxis;
			m.points[0].depth = minOverlap;
			m.points[0].point = c0 + minAxis * (NkOBB2DProjRadius(h0, u0, v0, minAxis));
			m.count = 1;
			return true;
		}

		/**
		 * @fn NkOBB2DvsCircle
		 * @brief Test fin d'une boîte 2D orientée et d'un cercle.
		 * @param bc Le centre de la boîte (A).
		 * @param bh Les demi-côtés de la boîte.
		 * @param brot La rotation de la boîte, en radians.
		 * @param sc Le centre du cercle (B).
		 * @param sr Le rayon du cercle.
		 * @param m Reçoit le contact : normale de la boîte vers le cercle, le point de la boîte le plus
		 *        proche, la profondeur. Inchangé s'il n'y a pas de contact.
		 * @return true si le cercle touche la boîte.
		 * @note Le cercle passe dans le repère de la boîte, où le test est celui d'une boîte alignée.
		 *       Centre du cercle dans la boîte : la normale vaut l'axe v de la boîte et la profondeur
		 *       vaut le rayon.
		 */
		inline bool NkOBB2DvsCircle(const NkVec2f &bc, const NkVec2f &bh, float32 brot, const NkVec2f &sc, float32 sr,
									NkManifold2D &m) noexcept {
			NkVec2f u, v;
			NkOBB2DAxes(brot, u, v);
			NkVec2f rel = sc - bc;
			NkVec2f local{rel.Dot(u), rel.Dot(v)}; // cercle en repère boîte
			NkVec2f closest{math::NkClamp(local.x, -bh.x, bh.x), math::NkClamp(local.y, -bh.y, bh.y)};
			NkVec2f diff = local - closest;
			float32 dist2 = diff.Dot(diff);
			if (dist2 > sr * sr)
				return false;
			float32 dist = math::NkSqrt(dist2);
			NkVec2f nLocal = (dist > 1e-6f) ? diff * (1.f / dist) : NkVec2f{0.f, 1.f};
			// Normale boîte->cercle en monde : nLocal.x*u + nLocal.y*v.
			m.normal = u * nLocal.x + v * nLocal.y;
			m.points[0].depth = sr - dist;
			NkVec2f cpLocal = closest;
			m.points[0].point = bc + u * cpLocal.x + v * cpLocal.y;
			m.count = 1;
			return true;
		}

	} // namespace collision
} // namespace nkentseu

#endif // __NKENTSEU_NKCOLLISION_NKCOLSAT_H__
