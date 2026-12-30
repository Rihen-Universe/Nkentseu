/**
 * @file NkColCast.h
 * @brief Lancer d'une forme convexe contre une autre (temps d'impact) et rayon contre un convexe.
 * @details Le lancer d'une forme convexe A le long d'une direction, jusqu'au premier
 *            instant où elle touche une forme convexe B (temps d'impact).
 *
 *          Caractéristiques :
 *            - Ne lit que les fonctions de support (modèle cœur et marge de NkColGJK.h) :
 *              toute forme convexe est couverte.
 *            - Le rayon contre un convexe est le lancer d'un point (sphère de rayon nul).
 *
 *          Algorithmes implémentés :
 *            - Avance conservatrice : à chaque pas, la distance GJK entre A (décalée de
 *              dir * t) et B donne la séparation et l'axe ; t avance juste assez pour
 *              combler la séparation projetée sur dir.
 * @ingroup CollisionModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCOLLISION_NKCOLCAST_H__
#define __NKENTSEU_NKCOLLISION_NKCOLCAST_H__
#include "NKCollision/NkColGJK.h"

namespace nkentseu {
	namespace collision {

		namespace detail {
			// Support Minkowski (cœurs) avec A décalée d'un offset constant.
			/// @brief Support de la différence de Minkowski des cœurs, la forme A étant décalée d'un vecteur constant.
			/// @param A Première forme.
			/// @param offA Décalage appliqué à A.
			/// @param B Seconde forme.
			/// @param d Direction du support.
			/// @return Le point de support et son témoin sur A (décalage compris).
			NK_FORCE_INLINE NkSV3 NkMinkOff3D(const NkShape &A, const NkVec3f &offA, const NkShape &B,
											  const NkVec3f &d) noexcept {
				NkVec3f sa = NkSupportCore3D(A, d) + offA;
				NkVec3f sb = NkSupportCore3D(B, d * -1.f);
				return {sa - sb, sa};
			}

			// GJK-distance entre (A + offA) et B (cœurs). Renseigne dist/closest/witnessA/intersect.
			/// @brief Distance GJK entre (A + offA) et B, sur les cœurs.
			/// @param A Première forme.
			/// @param offA Décalage appliqué à A.
			/// @param B Seconde forme.
			/// @param dist Reçoit la distance entre les cœurs.
			/// @param closest Reçoit le point de la différence de Minkowski le plus proche de l'origine.
			/// @param witnessA Reçoit le point de A le plus proche de B.
			/// @param intersect Reçoit true si les cœurs se touchent ou se pénètrent.
			inline void NkGJKDistOff3D(const NkShape &A, const NkVec3f &offA, const NkShape &B, float32 &dist,
									   NkVec3f &closest, NkVec3f &witnessA, bool &intersect) noexcept {
				intersect = false;
				NkVec3f dir = (NkShapeCenter3D(B) - (NkShapeCenter3D(A) + offA)) * -1.f; // vers l'origine
				if (dir.Dot(dir) < 1e-12f)
					dir = NkVec3f{1.f, 0.f, 0.f};
				NkSV3 s[4];
				int32 n = 0;
				s[0] = NkMinkOff3D(A, offA, B, dir);
				n = 1;
				NkVec3f c = s[0].v;
				witnessA = s[0].a;
				for (int32 iter = 0; iter < 64; ++iter) {
					if (c.Dot(c) < 1e-10f) {
						intersect = true;
						break;
					}
					dir = c * -1.f;
					NkSV3 w = NkMinkOff3D(A, offA, B, dir);
					if (c.Dot(c) - c.Dot(w.v) <= 1e-8f * c.Dot(c))
						break;
					s[n++] = w;
					bool inter = false;
					NkVec3f wA;
					c = NkClosestSimplex3D(s, n, wA, inter);
					witnessA = wA;
					if (inter) {
						intersect = true;
						break;
					}
				}
				dist = math::NkSqrt(c.Dot(c));
				closest = c;
			}
		} // namespace detail

		/**
		 * @fn NkConvexCast3D
		 * @brief Lance une forme convexe A le long d'une direction jusqu'à toucher une forme convexe B.
		 * @param A La forme lancée.
		 * @param dir La direction du lancer (unitaire conseillée : t est alors une distance).
		 * @param maxDist Le t au-delà duquel le lancer rate.
		 * @param B La forme visée, immobile.
		 * @param tOut Reçoit le t du contact, dans [0, maxDist].
		 * @param normalOut Reçoit la normale de la surface de B, de B vers A.
		 * @param pointOut Reçoit un point proche du contact, sur A.
		 * @return true si A touche B avant maxDist ; false si A s'éloigne, rate, ou après 32 pas.
		 * @note Quand les cœurs se pénètrent (formes déjà imbriquées), la normale rendue vaut -dir
		 *       normalisée, et le point est un point de support de A.
		 */
		inline bool NkConvexCast3D(const NkShape &A, const NkVec3f &dir, float32 maxDist, const NkShape &B,
								   float32 &tOut, NkVec3f &normalOut, NkVec3f &pointOut) noexcept {
			using namespace detail;
			const float32 tot = NkShapeMargin(A) + NkShapeMargin(B);
			float32 t = 0.f;
			for (int32 iter = 0; iter < 32; ++iter) {
				float32 dist;
				NkVec3f closest, witnessA;
				bool intersect;
				NkGJKDistOff3D(A, dir * t, B, dist, closest, witnessA, intersect);
				if (intersect) {
					tOut = t;
					normalOut = (dir.Dot(dir) > 0.f) ? dir.Normalized() * -1.f : NkVec3f{0, 1, 0};
					pointOut = witnessA;
					return true;
				}
				const float32 sep = dist - tot;
				const NkVec3f n = (dist > 1e-6f) ? closest * (1.f / dist) : NkVec3f{0, 1, 0}; // de B vers A
				if (sep <= 1e-4f) {
					tOut = t;
					normalOut = n;
					pointOut = witnessA - n * NkShapeMargin(A);
					return true;
				}
				const float32 denom = -dir.Dot(n); // progression de A vers B le long de dir
				if (denom <= 1e-6f)
					return false; // ne s'approche pas -> rate
				t += sep / denom;
				if (t > maxDist)
					return false;
			}
			return false;
		}

		/**
		 * @fn NkRayConvex3D
		 * @brief Rayon contre n'importe quelle forme convexe 3D : un point lancé par NkConvexCast3D.
		 * @param ray Le rayon (direction unitaire).
		 * @param shape La forme convexe.
		 * @param hit Reçoit la distance, le point sur le rayon et la normale de la surface ; inchangé si
		 *        le rayon rate.
		 * @return true si le rayon touche la forme entre 0 et ray.maxT.
		 */
		inline bool NkRayConvex3D(const NkRay3D &ray, const NkShape &shape, NkRayHit3D &hit) noexcept {
			NkShape pt = NkShape::Sphere(ray.origin, 0.f); // caster un point
			float32 t;
			NkVec3f nrm, p;
			if (!NkConvexCast3D(pt, ray.dir, ray.maxT, shape, t, nrm, p))
				return false;
			hit.hit = true;
			hit.t = t;
			hit.point = ray.origin + ray.dir * t;
			hit.normal = nrm;
			return true;
		}

	} // namespace collision
} // namespace nkentseu

#endif // __NKENTSEU_NKCOLLISION_NKCOLCAST_H__
