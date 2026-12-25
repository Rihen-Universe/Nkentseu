//
// NkColTests.h
// =============================================================================
// Description :
//   Les tests fins analytiques (sans GJK) et les rayons contre les formes simples,
//   en 2D et en 3D. Chaque test remplit un manifold : une normale et la
//   profondeur de pénétration.
//
// Caractéristiques :
//   - 3D : sphère/sphère, sphère/boîte, boîte/boîte, sphère/capsule, capsule/capsule.
//   - 2D : cercle/cercle, cercle/boîte, boîte/boîte.
//   - Rayons : sphère, cercle, boîte alignée, boîte orientée, plan, triangle.
//   - Les boîtes de ces tests sont alignées sur les axes ; les boîtes orientées
//     passent par NkColSAT.h (2D), NkColClip.h et NkColGJK.h (3D).
//
// Algorithmes implémentés :
//   - Segment contre segment : Ericson, « Real-Time Collision Detection ».
//   - Rayon contre boîte : plaques (« slabs »).
//   - Rayon contre triangle : Möller et Trumbore.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkColTests.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Tests fins analytiques (sphères, boîtes alignées, capsules) et rayons contre les formes simples.
 * @ingroup CollisionModule
 */

#pragma once

#ifndef __NKENTSEU_NKCOLLISION_NKCOLTESTS_H__
#define __NKENTSEU_NKCOLLISION_NKCOLTESTS_H__
#include "NKCollision/NkColShapes.h"

namespace nkentseu {
	namespace collision {

		// ── Helpers ──────────────────────────────────────────────────────────

		/**
		 * @fn NkLenSq
		 * @brief Le carré de la longueur d'un vecteur 3D.
		 * @param v Le vecteur.
		 * @return v · v.
		 */
		NK_FORCE_INLINE float32 NkLenSq(const NkVec3f &v) noexcept {
			return v.Dot(v);
		}

		/**
		 * @fn NkLen
		 * @brief La longueur d'un vecteur 3D.
		 * @param v Le vecteur.
		 * @return La racine de v · v.
		 */
		NK_FORCE_INLINE float32 NkLen(const NkVec3f &v) noexcept {
			return math::NkSqrt(v.Dot(v));
		}

		/**
		 * @fn NkLenSq
		 * @brief Le carré de la longueur d'un vecteur 2D.
		 * @param v Le vecteur.
		 * @return v · v.
		 */
		NK_FORCE_INLINE float32 NkLenSq(const NkVec2f &v) noexcept {
			return v.Dot(v);
		}

		/**
		 * @fn NkLen
		 * @brief La longueur d'un vecteur 2D.
		 * @param v Le vecteur.
		 * @return La racine de v · v.
		 */
		NK_FORCE_INLINE float32 NkLen(const NkVec2f &v) noexcept {
			return math::NkSqrt(v.Dot(v));
		}

		/**
		 * @fn NkClosestOnSegment
		 * @brief Le point du segment [a, b] le plus proche d'un point.
		 * @param p Le point.
		 * @param a La première extrémité du segment.
		 * @param b La seconde extrémité du segment.
		 * @return Le point a + t (b - a), avec t ramené dans [0, 1] ; a si le segment est réduit à un point.
		 */
		NK_FORCE_INLINE NkVec3f NkClosestOnSegment(const NkVec3f &p, const NkVec3f &a, const NkVec3f &b) noexcept {
			NkVec3f ab = b - a;
			float32 denom = ab.Dot(ab);
			if (denom < 1e-12f)
				return a;
			float32 t = math::NkClamp((p - a).Dot(ab) / denom, 0.f, 1.f);
			return a + ab * t;
		}

		/**
		 * @fn NkClosestSegmentSegment
		 * @brief Les deux points les plus proches de deux segments 3D (Ericson).
		 * @param p1 La première extrémité du premier segment.
		 * @param q1 La seconde extrémité du premier segment.
		 * @param p2 La première extrémité du second segment.
		 * @param q2 La seconde extrémité du second segment.
		 * @param c1 Reçoit le point du premier segment.
		 * @param c2 Reçoit le point du second segment.
		 * @note Un segment réduit à un point est traité comme ce point.
		 */
		inline void NkClosestSegmentSegment(const NkVec3f &p1, const NkVec3f &q1, const NkVec3f &p2, const NkVec3f &q2,
											NkVec3f &c1, NkVec3f &c2) noexcept {
			NkVec3f d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
			float32 a = d1.Dot(d1), e = d2.Dot(d2), f = d2.Dot(r);
			float32 s, t;
			if (a < 1e-12f && e < 1e-12f) {
				c1 = p1;
				c2 = p2;
				return;
			}
			if (a < 1e-12f) {
				s = 0.f;
				t = math::NkClamp(f / e, 0.f, 1.f);
			} else {
				float32 c = d1.Dot(r);
				if (e < 1e-12f) {
					t = 0.f;
					s = math::NkClamp(-c / a, 0.f, 1.f);
				} else {
					float32 b = d1.Dot(d2), denom = a * e - b * b;
					s = (denom > 1e-12f) ? math::NkClamp((b * f - c * e) / denom, 0.f, 1.f) : 0.f;
					t = (b * s + f) / e;
					if (t < 0.f) {
						t = 0.f;
						s = math::NkClamp(-c / a, 0.f, 1.f);
					} else if (t > 1.f) {
						t = 1.f;
						s = math::NkClamp((b - c) / a, 0.f, 1.f);
					}
				}
			}
			c1 = p1 + d1 * s;
			c2 = p2 + d2 * t;
		}

		// ── 3D ───────────────────────────────────────────────────────────────

		/**
		 * @fn NkSphereSphere
		 * @brief Test fin de deux sphères.
		 * @param c0 Le centre de la sphère A.
		 * @param r0 Le rayon de la sphère A.
		 * @param c1 Le centre de la sphère B.
		 * @param r1 Le rayon de la sphère B.
		 * @param m Reçoit le contact : normale de A vers B, un point sur la surface de A, la profondeur.
		 *        Inchangé s'il n'y a pas de contact.
		 * @return true si les sphères se touchent ou se chevauchent.
		 * @note Centres confondus : la normale vaut +Y.
		 */
		inline bool NkSphereSphere(const NkVec3f &c0, float32 r0, const NkVec3f &c1, float32 r1,
								   NkManifold3D &m) noexcept {
			NkVec3f d = c1 - c0;
			float32 dist2 = d.Dot(d), rs = r0 + r1;
			if (dist2 > rs * rs)
				return false;
			float32 dist = math::NkSqrt(dist2);
			m.normal = (dist > 1e-6f) ? d * (1.f / dist) : NkVec3f{0.f, 1.f, 0.f};
			m.points[0].point = c0 + m.normal * r0;
			m.points[0].depth = rs - dist;
			m.count = 1;
			return true;
		}

		/**
		 * @fn NkSphereBox
		 * @brief Test fin d'une sphère et d'une boîte alignée sur les axes.
		 * @param sc Le centre de la sphère.
		 * @param sr Le rayon de la sphère.
		 * @param bc Le centre de la boîte.
		 * @param bh Les demi-côtés de la boîte.
		 * @param m Reçoit le contact : normale de la BOÎTE vers la sphère, le point de la boîte le plus
		 *        proche, la profondeur. Inchangé s'il n'y a pas de contact.
		 * @return true si la sphère touche la boîte.
		 * @note Centre de la sphère dans la boîte : la normale vaut +Y et la profondeur vaut le rayon.
		 */
		inline bool NkSphereBox(const NkVec3f &sc, float32 sr, const NkVec3f &bc, const NkVec3f &bh,
								NkManifold3D &m) noexcept {
			NkVec3f d = sc - bc;
			NkVec3f closest{math::NkClamp(d.x, -bh.x, bh.x), math::NkClamp(d.y, -bh.y, bh.y),
							math::NkClamp(d.z, -bh.z, bh.z)};
			NkVec3f cp = bc + closest;
			NkVec3f diff = sc - cp;
			float32 dist2 = diff.Dot(diff);
			if (dist2 > sr * sr)
				return false;
			float32 dist = math::NkSqrt(dist2);
			m.normal = (dist > 1e-6f) ? diff * (1.f / dist) : NkVec3f{0.f, 1.f, 0.f};
			m.points[0].point = cp;
			m.points[0].depth = sr - dist;
			m.count = 1;
			return true;
		}

		/**
		 * @fn NkBoxBox3D
		 * @brief Test fin de deux boîtes alignées sur les axes.
		 * @param c0 Le centre de la boîte A.
		 * @param h0 Les demi-côtés de la boîte A.
		 * @param c1 Le centre de la boîte B.
		 * @param h1 Les demi-côtés de la boîte B.
		 * @param m Reçoit le contact : la normale sur l'axe de plus faible pénétration, de A vers B, un
		 *        seul point (le milieu des centres) et la profondeur. Inchangé s'il n'y a pas de contact.
		 * @return true si les boîtes se chevauchent strictement (des faces qui se touchent ne comptent pas).
		 */
		inline bool NkBoxBox3D(const NkVec3f &c0, const NkVec3f &h0, const NkVec3f &c1, const NkVec3f &h1,
							   NkManifold3D &m) noexcept {
			NkVec3f d = c1 - c0;
			float32 ox = (h0.x + h1.x) - math::NkAbs(d.x);
			if (ox <= 0.f)
				return false;
			float32 oy = (h0.y + h1.y) - math::NkAbs(d.y);
			if (oy <= 0.f)
				return false;
			float32 oz = (h0.z + h1.z) - math::NkAbs(d.z);
			if (oz <= 0.f)
				return false;
			if (ox < oy && ox < oz)
				m.normal = {d.x < 0.f ? -1.f : 1.f, 0.f, 0.f}, m.points[0].depth = ox;
			else if (oy < oz)
				m.normal = {0.f, d.y < 0.f ? -1.f : 1.f, 0.f}, m.points[0].depth = oy;
			else
				m.normal = {0.f, 0.f, d.z < 0.f ? -1.f : 1.f}, m.points[0].depth = oz;
			m.points[0].point = c0 + d * 0.5f;
			m.count = 1;
			return true;
		}

		/**
		 * @fn NkSphereCapsule
		 * @brief Test fin d'une sphère et d'une capsule.
		 * @param sc Le centre de la sphère.
		 * @param sr Le rayon de la sphère.
		 * @param ca La première extrémité du segment de la capsule.
		 * @param cb La seconde extrémité du segment de la capsule.
		 * @param cr Le rayon de la capsule.
		 * @param m Reçoit le contact : normale de la sphère vers la capsule, un point sur la surface de la
		 *        capsule, la profondeur. Inchangé s'il n'y a pas de contact.
		 * @return true si la sphère touche la capsule.
		 */
		inline bool NkSphereCapsule(const NkVec3f &sc, float32 sr, const NkVec3f &ca, const NkVec3f &cb, float32 cr,
									NkManifold3D &m) noexcept {
			NkVec3f cp = NkClosestOnSegment(sc, ca, cb);
			return NkSphereSphere(cp, cr, sc, sr, m) ? (m.normal = m.normal * -1.f, true) : false;
		}

		/**
		 * @fn NkCapsuleCapsule
		 * @brief Test fin de deux capsules.
		 * @param a0 La première extrémité du segment de la capsule A.
		 * @param b0 La seconde extrémité du segment de la capsule A.
		 * @param r0 Le rayon de la capsule A.
		 * @param a1 La première extrémité du segment de la capsule B.
		 * @param b1 La seconde extrémité du segment de la capsule B.
		 * @param r1 Le rayon de la capsule B.
		 * @param m Reçoit le contact : normale de A vers B entre les points les plus proches des deux
		 *        segments, un point sur la surface de A, la profondeur. Inchangé s'il n'y a pas de contact.
		 * @return true si les capsules se touchent ou se chevauchent.
		 */
		inline bool NkCapsuleCapsule(const NkVec3f &a0, const NkVec3f &b0, float32 r0, const NkVec3f &a1,
									 const NkVec3f &b1, float32 r1, NkManifold3D &m) noexcept {
			NkVec3f c0, c1;
			NkClosestSegmentSegment(a0, b0, a1, b1, c0, c1);
			return NkSphereSphere(c0, r0, c1, r1, m);
		}

		// ── 2D ───────────────────────────────────────────────────────────────

		/**
		 * @fn NkCircleCircle
		 * @brief Test fin de deux cercles.
		 * @param c0 Le centre du cercle A.
		 * @param r0 Le rayon du cercle A.
		 * @param c1 Le centre du cercle B.
		 * @param r1 Le rayon du cercle B.
		 * @param m Reçoit le contact : normale de A vers B, un point sur le bord de A, la profondeur.
		 *        Inchangé s'il n'y a pas de contact.
		 * @return true si les cercles se touchent ou se chevauchent.
		 * @note Centres confondus : la normale vaut +Y.
		 */
		inline bool NkCircleCircle(const NkVec2f &c0, float32 r0, const NkVec2f &c1, float32 r1,
								   NkManifold2D &m) noexcept {
			NkVec2f d = c1 - c0;
			float32 dist2 = d.Dot(d), rs = r0 + r1;
			if (dist2 > rs * rs)
				return false;
			float32 dist = math::NkSqrt(dist2);
			m.normal = (dist > 1e-6f) ? d * (1.f / dist) : NkVec2f{0.f, 1.f};
			m.points[0].point = c0 + m.normal * r0;
			m.points[0].depth = rs - dist;
			m.count = 1;
			return true;
		}

		/**
		 * @fn NkCircleBox2D
		 * @brief Test fin d'un cercle et d'une boîte 2D alignée sur les axes.
		 * @param sc Le centre du cercle.
		 * @param sr Le rayon du cercle.
		 * @param bc Le centre de la boîte.
		 * @param bh Les demi-côtés de la boîte.
		 * @param m Reçoit le contact : normale de la BOÎTE vers le cercle, le point de la boîte le plus
		 *        proche, la profondeur. Inchangé s'il n'y a pas de contact.
		 * @return true si le cercle touche la boîte.
		 * @note Centre du cercle dans la boîte : la normale vaut +Y et la profondeur vaut le rayon.
		 */
		inline bool NkCircleBox2D(const NkVec2f &sc, float32 sr, const NkVec2f &bc, const NkVec2f &bh,
								  NkManifold2D &m) noexcept {
			NkVec2f d = sc - bc;
			NkVec2f closest{math::NkClamp(d.x, -bh.x, bh.x), math::NkClamp(d.y, -bh.y, bh.y)};
			NkVec2f cp = bc + closest;
			NkVec2f diff = sc - cp;
			float32 dist2 = diff.Dot(diff);
			if (dist2 > sr * sr)
				return false;
			float32 dist = math::NkSqrt(dist2);
			m.normal = (dist > 1e-6f) ? diff * (1.f / dist) : NkVec2f{0.f, 1.f};
			m.points[0].point = cp;
			m.points[0].depth = sr - dist;
			m.count = 1;
			return true;
		}

		/**
		 * @fn NkBoxBox2D
		 * @brief Test fin de deux boîtes 2D alignées sur les axes.
		 * @param c0 Le centre de la boîte A.
		 * @param h0 Les demi-côtés de la boîte A.
		 * @param c1 Le centre de la boîte B.
		 * @param h1 Les demi-côtés de la boîte B.
		 * @param m Reçoit le contact : la normale sur l'axe de plus faible pénétration, de A vers B, un
		 *        seul point (le milieu des centres) et la profondeur. Inchangé s'il n'y a pas de contact.
		 * @return true si les boîtes se chevauchent strictement.
		 */
		inline bool NkBoxBox2D(const NkVec2f &c0, const NkVec2f &h0, const NkVec2f &c1, const NkVec2f &h1,
							   NkManifold2D &m) noexcept {
			NkVec2f d = c1 - c0;
			float32 ox = (h0.x + h1.x) - math::NkAbs(d.x);
			if (ox <= 0.f)
				return false;
			float32 oy = (h0.y + h1.y) - math::NkAbs(d.y);
			if (oy <= 0.f)
				return false;
			if (ox < oy)
				m.normal = {d.x < 0.f ? -1.f : 1.f, 0.f}, m.points[0].depth = ox;
			else
				m.normal = {0.f, d.y < 0.f ? -1.f : 1.f}, m.points[0].depth = oy;
			m.points[0].point = c0 + d * 0.5f;
			m.count = 1;
			return true;
		}

		// ── Raycast ──────────────────────────────────────────────────────────

		/**
		 * @fn NkRaySphere
		 * @brief Rayon contre une sphère.
		 * @param ray Le rayon (direction unitaire).
		 * @param c Le centre de la sphère.
		 * @param r Le rayon de la sphère.
		 * @param hit Reçoit la distance, le point et la normale sortante ; inchangé si le rayon rate.
		 * @return true si le rayon touche la sphère entre 0 et ray.maxT.
		 * @note Un rayon qui part DANS la sphère rend le point de SORTIE.
		 */
		inline bool NkRaySphere(const NkRay3D &ray, const NkVec3f &c, float32 r, NkRayHit3D &hit) noexcept {
			NkVec3f oc = ray.origin - c;
			float32 b = oc.Dot(ray.dir), cc = oc.Dot(oc) - r * r;
			float32 disc = b * b - cc;
			if (disc < 0.f)
				return false;
			float32 t = -b - math::NkSqrt(disc);
			if (t < 0.f)
				t = -b + math::NkSqrt(disc);
			if (t < 0.f || t > ray.maxT)
				return false;
			hit.hit = true;
			hit.t = t;
			hit.point = ray.origin + ray.dir * t;
			hit.normal = (hit.point - c).Normalized();
			return true;
		}

		/**
		 * @fn NkRayAABB3D
		 * @brief Rayon contre une boîte alignée sur les axes (méthode des plaques).
		 * @param ray Le rayon (direction unitaire).
		 * @param mn Le coin des plus petites coordonnées.
		 * @param mx Le coin des plus grandes coordonnées.
		 * @param hit Reçoit la distance d'entrée, le point et la normale de la face d'entrée ; inchangé
		 *        si le rayon rate.
		 * @return true si le rayon traverse la boîte entre 0 et ray.maxT.
		 * @note Un rayon qui part DANS la boîte la touche à t = 0, avec une normale nulle.
		 */
		inline bool NkRayAABB3D(const NkRay3D &ray, const NkVec3f &mn, const NkVec3f &mx, NkRayHit3D &hit) noexcept {
			float32 tmin = 0.f, tmax = ray.maxT;
			NkVec3f n{};
			for (int32 i = 0; i < 3; ++i) {
				float32 o = ray.origin[(size_t)i], dv = ray.dir[(size_t)i];
				float32 lo = mn[(size_t)i], hi = mx[(size_t)i];
				if (math::NkAbs(dv) < 1e-8f) {
					if (o < lo || o > hi)
						return false;
					continue;
				}
				float32 inv = 1.f / dv, t1 = (lo - o) * inv, t2 = (hi - o) * inv;
				float32 sign = -1.f;
				if (t1 > t2) {
					float32 tmp = t1;
					t1 = t2;
					t2 = tmp;
					sign = 1.f;
				}
				if (t1 > tmin) {
					tmin = t1;
					n = {};
					n[(size_t)i] = sign;
				}
				if (t2 < tmax)
					tmax = t2;
				if (tmin > tmax)
					return false;
			}
			hit.hit = true;
			hit.t = tmin;
			hit.point = ray.origin + ray.dir * tmin;
			hit.normal = n;
			return true;
		}

		/**
		 * @fn NkRayCircle2D
		 * @brief Rayon 2D contre un cercle.
		 * @param ray Le rayon (direction unitaire).
		 * @param c Le centre du cercle.
		 * @param r Le rayon du cercle.
		 * @param hit Reçoit la distance, le point et la normale sortante ; inchangé si le rayon rate.
		 * @return true si le rayon touche le cercle entre 0 et ray.maxT.
		 * @note Un rayon qui part DANS le cercle rend le point de SORTIE (les autres formes 2D de
		 *       NkColRay2D.h rendent t = 0) ; ce comportement est gardé tel quel.
		 */
		inline bool NkRayCircle2D(const NkRay2D &ray, const NkVec2f &c, float32 r, NkRayHit2D &hit) noexcept {
			NkVec2f oc = ray.origin - c;
			float32 b = oc.Dot(ray.dir), cc = oc.Dot(oc) - r * r;
			float32 disc = b * b - cc;
			if (disc < 0.f)
				return false;
			float32 t = -b - math::NkSqrt(disc);
			if (t < 0.f)
				t = -b + math::NkSqrt(disc);
			if (t < 0.f || t > ray.maxT)
				return false;
			hit.hit = true;
			hit.t = t;
			hit.point = ray.origin + ray.dir * t;
			hit.normal = (hit.point - c).Normalized();
			return true;
		}

		/**
		 * @fn NkRayOBB3D
		 * @brief Rayon contre une boîte orientée : le rayon passe dans le repère de la boîte, puis NkRayAABB3D.
		 * @param ray Le rayon (direction unitaire).
		 * @param c Le centre de la boîte.
		 * @param h Les demi-côtés de la boîte, dans son repère.
		 * @param q L'orientation de la boîte.
		 * @param hit Reçoit la distance, le point et la normale de la face d'entrée, dans le repère du
		 *        monde ; inchangé si le rayon rate.
		 * @return true si le rayon traverse la boîte entre 0 et ray.maxT.
		 */
		inline bool NkRayOBB3D(const NkRay3D &ray, const NkVec3f &c, const NkVec3f &h, const nkentseu::math::NkQuatf &q,
							   NkRayHit3D &hit) noexcept {
			const NkVec3f lo = q.Conjugate() * (ray.origin - c);
			const NkVec3f ld = q.Conjugate() * ray.dir;
			NkRay3D lr{lo, ld, ray.maxT};
			NkRayHit3D lh;
			if (!NkRayAABB3D(lr, h * -1.f, h, lh))
				return false;
			hit.hit = true;
			hit.t = lh.t;
			hit.point = ray.origin + ray.dir * lh.t;
			hit.normal = q * lh.normal;
			return true;
		}

		/**
		 * @fn NkRayPlane3D
		 * @brief Rayon contre un plan infini.
		 * @param ray Le rayon (direction unitaire).
		 * @param p Un point du plan.
		 * @param n La normale du plan.
		 * @param hit Reçoit la distance, le point et la normale tournée vers l'origine du rayon ;
		 *        inchangé si le rayon rate.
		 * @return true si le rayon coupe le plan entre 0 et ray.maxT ; false s'il lui est parallèle.
		 * @note Le plan est traité comme une surface à deux faces, pas comme le demi-espace plein de
		 *       NkShape::Plane3D.
		 */
		inline bool NkRayPlane3D(const NkRay3D &ray, const NkVec3f &p, const NkVec3f &n, NkRayHit3D &hit) noexcept {
			const float32 denom = n.Dot(ray.dir);
			if (math::NkAbs(denom) < 1e-8f)
				return false;
			const float32 t = n.Dot(p - ray.origin) / denom;
			if (t < 0.f || t > ray.maxT)
				return false;
			hit.hit = true;
			hit.t = t;
			hit.point = ray.origin + ray.dir * t;
			hit.normal = (denom < 0.f) ? n : n * -1.f;
			return true;
		}

		/**
		 * @fn NkRayTriangle3D
		 * @brief Rayon contre un triangle (Möller et Trumbore), à deux faces.
		 * @param ray Le rayon (direction unitaire).
		 * @param v0 Le premier sommet.
		 * @param v1 Le deuxième sommet.
		 * @param v2 Le troisième sommet.
		 * @param hit Reçoit la distance, le point, la normale tournée vers le rayon et les barycentriques
		 *        u (de v1) et v (de v2) ; inchangé si le rayon rate.
		 * @return true si le rayon touche le triangle entre 0 et ray.maxT ; false pour un triangle
		 *         dégénéré ou parallèle au rayon.
		 */
		inline bool NkRayTriangle3D(const NkRay3D &ray, const NkVec3f &v0, const NkVec3f &v1, const NkVec3f &v2,
									NkRayHit3D &hit) noexcept {
			const NkVec3f e1 = v1 - v0, e2 = v2 - v0, p = ray.dir.Cross(e2);
			const float32 det = e1.Dot(p);
			if (math::NkAbs(det) < 1e-8f)
				return false;
			const float32 inv = 1.f / det;
			const NkVec3f tv = ray.origin - v0;
			const float32 u = tv.Dot(p) * inv;
			if (u < 0.f || u > 1.f)
				return false;
			const NkVec3f qv = tv.Cross(e1);
			const float32 v = ray.dir.Dot(qv) * inv;
			if (v < 0.f || u + v > 1.f)
				return false;
			const float32 t = e2.Dot(qv) * inv;
			if (t < 0.f || t > ray.maxT)
				return false;
			hit.hit = true;
			hit.t = t;
			hit.point = ray.origin + ray.dir * t;
			// Les barycentriques, calculees plus haut pour rejeter les rayons
			// hors du triangle, sont maintenant RENDUES au lieu d'etre jetees.
			// Elles permettent d'interpoler n'importe quel attribut de sommet
			// au point touche, coordonnees de texture en tete :
			//     uv = (1 - u - v) * uv0 + u * uv1 + v * uv2
			hit.u = u;
			hit.v = v;
			NkVec3f nrm = e1.Cross(e2).Normalized();
			hit.normal = (nrm.Dot(ray.dir) < 0.f) ? nrm : nrm * -1.f;
			return true;
		}

	} // namespace collision
} // namespace nkentseu

#endif // __NKENTSEU_NKCOLLISION_NKCOLTESTS_H__
