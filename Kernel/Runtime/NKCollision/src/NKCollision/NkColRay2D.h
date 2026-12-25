//
// NkColRay2D.h
// =============================================================================
// Description :
//   Lancer de rayon EXACT contre chaque forme 2D (boite orientee, capsule,
//   segment, triangle, polygone convexe, chaine). Avant ce fichier, le seul
//   rayon 2D exact etait celui du cercle : toute autre forme etait touchee sur
//   sa boite ENGLOBANTE (NkWorld::Raycast2D, garde sous le nom Raycast2DBoxes).
//
// Caracteristiques :
//   - Fonctions libres, en-tete seul, zero STL, zero allocation.
//   - Convention de toutes les fonctions : `hit.t` est la distance le long de
//     `ray.dir` (supposee UNITAIRE), `hit.normal` la normale SORTANTE de la
//     forme au point touche, `hit.point` le point. Rend false au-dela de maxT.
//   - Un rayon qui PART dans un polygone (boite, triangle, polygone) le touche a
//     t = 0, normale opposee au rayon : c'est ce qu'attend un test « suis-je
//     dans un mur ». ⚠️ Le cercle existant (NkRayCircle2D) rend, lui, le point
//     de SORTIE : son comportement est garde tel quel.
//
// Algorithmes implementes :
//   - Cyrus-Beck (1978) pour les polygones convexes, orientation detectee
//   - Plaques (« slabs ») dans le repere local pour la boite orientee
//   - Capsule = rectangle du segment + deux cercles, plus petit t retenu
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkColRay2D.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Rayons 2D exacts contre chaque forme 2D (boîte orientée, capsule, segment, triangle, polygone, ligne brisée).
 * @ingroup CollisionModule
 */

#pragma once

#ifndef __NKENTSEU_NKCOLLISION_NKCOLRAY2D_H__
#define __NKENTSEU_NKCOLLISION_NKCOLRAY2D_H__

#include "NKCollision/NkColTests.h"

namespace nkentseu {
	namespace collision {

		/**
		 * @fn NkRayPolygon2D
		 * @brief Rayon 2D contre un polygone convexe donné par ses sommets (Cyrus et Beck).
		 * @param ray Le rayon (direction unitaire).
		 * @param v Les sommets, dans n'importe quel sens de parcours (z ignoré).
		 * @param n Le nombre de sommets, 3 au moins.
		 * @param hit Reçoit la distance, le point et la normale sortante de l'arête d'entrée ;
		 *        inchangé si le rayon rate.
		 * @return true si le rayon touche le polygone entre 0 et ray.maxT ; false si v est nul ou n < 3.
		 * @note Un rayon qui part DANS le polygone le touche à t = 0, normale opposée au rayon.
		 */
		inline bool NkRayPolygon2D(const NkRay2D &ray, const NkVec2f *v, uint32 n, NkRayHit2D &hit) noexcept {
			if (v == nullptr || n < 3u) {
				return false;
			}
			float32 signedArea = 0.f;
			for (uint32 i = 0; i < n; ++i) {
				const NkVec2f &a = v[i];
				const NkVec2f &b = v[(i + 1u) % n];
				signedArea += a.x * b.y - a.y * b.x;
			}
			// Sens horaire : la normale sortante est de l'autre cote de l'arete.
			const float32 winding = signedArea < 0.f ? -1.f : 1.f;
			float32 tEnter = 0.f;
			float32 tExit = ray.maxT;
			NkVec2f enterNormal(-ray.dir.x, -ray.dir.y);
			for (uint32 i = 0; i < n; ++i) {
				const NkVec2f &a = v[i];
				const NkVec2f &b = v[(i + 1u) % n];
				const NkVec2f e = b - a;
				NkVec2f nrm(e.y * winding, -e.x * winding);
				const float32 l = NkLen(nrm);
				if (l < 1.0e-12f) {
					continue; // arete degeneree
				}
				nrm = nrm * (1.f / l);
				// Demi-plan interieur : dot(nrm, x - a) <= 0.
				const float32 num = nrm.Dot(a - ray.origin);
				const float32 den = nrm.Dot(ray.dir);
				if (den > -1.0e-12f && den < 1.0e-12f) {
					if (num < 0.f) {
						return false; // parallele et DEHORS de cette arete
					}
					continue;
				}
				const float32 t = num / den;
				if (den < 0.f) {
					if (t > tEnter) {
						tEnter = t;
						enterNormal = nrm;
					}
				} else if (t < tExit) {
					tExit = t;
				}
				if (tEnter > tExit) {
					return false;
				}
			}
			if (tEnter > ray.maxT) {
				return false;
			}
			hit.hit = true;
			hit.t = tEnter;
			hit.point = ray.origin + ray.dir * tEnter;
			hit.normal = enterNormal;
			return true;
		}

		/**
		 * @fn NkRayOBB2D
		 * @brief Rayon 2D contre une boîte orientée (plaques dans le repère de la boîte).
		 * @param ray Le rayon (direction unitaire).
		 * @param c Le centre de la boîte.
		 * @param h Les demi-côtés de la boîte.
		 * @param angle La rotation de la boîte, en radians.
		 * @param hit Reçoit la distance, le point et la normale sortante de la face d'entrée ;
		 *        inchangé si le rayon rate.
		 * @return true si le rayon touche la boîte entre 0 et ray.maxT.
		 * @note Un rayon qui part DANS la boîte la touche à t = 0, normale opposée au rayon.
		 */
		inline bool NkRayOBB2D(const NkRay2D &ray, const NkVec2f &c, const NkVec2f &h, float32 angle, NkRayHit2D &hit) noexcept {
			const float32 co = math::NkCos(angle);
			const float32 si = math::NkSin(angle);
			const NkVec2f d0 = ray.origin - c;
			// Repere local : rotation de -angle.
			const NkVec2f o(d0.x * co + d0.y * si, -d0.x * si + d0.y * co);
			const NkVec2f dir(ray.dir.x * co + ray.dir.y * si, -ray.dir.x * si + ray.dir.y * co);
			float32 tmin = 0.f;
			float32 tmax = ray.maxT;
			NkVec2f nl(-dir.x, -dir.y); // depart dedans : oppose au rayon
			for (int32 i = 0; i < 2; ++i) {
				const float32 oi = i == 0 ? o.x : o.y;
				const float32 di = i == 0 ? dir.x : dir.y;
				const float32 hi = i == 0 ? h.x : h.y;
				if (di > -1.0e-12f && di < 1.0e-12f) {
					if (oi < -hi || oi > hi) {
						return false;
					}
					continue;
				}
				const float32 inv = 1.f / di;
				float32 t1 = (-hi - oi) * inv;
				float32 t2 = (hi - oi) * inv;
				float32 faceSign = -1.f; // on entre par la face NEGATIVE
				if (t1 > t2) {
					const float32 t = t1;
					t1 = t2;
					t2 = t;
					faceSign = 1.f;
				}
				if (t1 > tmin) {
					tmin = t1;
					nl = i == 0 ? NkVec2f(faceSign, 0.f) : NkVec2f(0.f, faceSign);
				}
				if (t2 < tmax) {
					tmax = t2;
				}
				if (tmin > tmax) {
					return false;
				}
			}
			hit.hit = true;
			hit.t = tmin;
			hit.point = ray.origin + ray.dir * tmin;
			hit.normal = NkVec2f(nl.x * co - nl.y * si, nl.x * si + nl.y * co);
			return true;
		}

		/**
		 * @fn NkRaySegment2D
		 * @brief Rayon 2D contre un segment d'épaisseur nulle.
		 * @param ray Le rayon (direction unitaire).
		 * @param a La première extrémité du segment.
		 * @param b La seconde extrémité du segment.
		 * @param hit Reçoit la distance, le point et la normale tournée vers l'origine du rayon ;
		 *        inchangé si le rayon rate.
		 * @return true si le rayon coupe le segment entre 0 et ray.maxT ; false s'il lui est parallèle.
		 */
		inline bool NkRaySegment2D(const NkRay2D &ray, const NkVec2f &a, const NkVec2f &b, NkRayHit2D &hit) noexcept {
			const NkVec2f s = b - a;
			const float32 den = ray.dir.x * s.y - ray.dir.y * s.x;
			if (den > -1.0e-12f && den < 1.0e-12f) {
				return false; // parallele : un segment n'a pas d'epaisseur a toucher
			}
			const NkVec2f q = a - ray.origin;
			const float32 t = (q.x * s.y - q.y * s.x) / den;
			const float32 u = (q.x * ray.dir.y - q.y * ray.dir.x) / den;
			if (t < 0.f || t > ray.maxT || u < 0.f || u > 1.f) {
				return false;
			}
			NkVec2f n(-s.y, s.x);
			const float32 l = NkLen(n);
			n = l > 1.0e-12f ? n * (1.f / l) : NkVec2f(0.f, 1.f);
			if (n.Dot(ray.dir) > 0.f) {
				n = n * -1.f;
			}
			hit.hit = true;
			hit.t = t;
			hit.point = ray.origin + ray.dir * t;
			hit.normal = n;
			return true;
		}

		/**
		 * @fn NkRayCapsule2D
		 * @brief Rayon 2D contre une capsule : le rectangle du segment et deux cercles, le plus petit t.
		 * @param ray Le rayon (direction unitaire).
		 * @param a La première extrémité du segment.
		 * @param b La seconde extrémité du segment.
		 * @param r Le rayon de la capsule.
		 * @param hit Reçoit la distance, le point et la normale sortante ; inchangé si le rayon rate.
		 * @return true si le rayon touche la capsule entre 0 et ray.maxT.
		 * @note Un rayon qui part dans un des deux arrondis la touche à t = 0, normale opposée au rayon.
		 */
		inline bool NkRayCapsule2D(const NkRay2D &ray, const NkVec2f &a, const NkVec2f &b, float32 r, NkRayHit2D &hit) noexcept {
			bool found = false;
			NkRayHit2D best;
			best.t = ray.maxT;
			const NkVec2f ab = b - a;
			const float32 l = NkLen(ab);
			if (l > 1.0e-9f) {
				const float32 angle = math::NkAtan2(ab.y, ab.x);
				NkRayHit2D h;
				if (NkRayOBB2D(ray, (a + b) * 0.5f, NkVec2f(l * 0.5f, r), angle, h) && h.t <= best.t) {
					// Le rectangle ne compte que par ses FLANCS : un coin du rectangle
					// est dans l'arrondi, que les cercles traitent exactement.
					const float32 u = (h.point - a).Dot(ab) / (l * l);
					if (u >= 0.f && u <= 1.f) {
						best = h;
						found = true;
					}
				}
			}
			const NkVec2f ends[2] = {a, b};
			for (int32 k = 0; k < 2; ++k) {
				NkRayHit2D h;
				// Depart DANS le cercle : NkRayCircle2D rend la sortie, pas le choc.
				const NkVec2f d = ray.origin - ends[k];
				if (d.Dot(d) <= r * r) {
					h.hit = true;
					h.t = 0.f;
					h.point = ray.origin;
					h.normal = NkVec2f(-ray.dir.x, -ray.dir.y);
					best = h;
					found = true;
					continue;
				}
				if (NkRayCircle2D(ray, ends[k], r, h) && h.t < best.t) {
					best = h;
					found = true;
				}
			}
			if (found) {
				hit = best;
			}
			return found;
		}

		/**
		 * @fn NkRayShape2D
		 * @brief Rayon 2D contre UNE forme 2D quelconque, selon son type.
		 * @param ray Le rayon (direction unitaire).
		 * @param s La forme : cercle, boîte, segment, capsule, triangle, polygone ou ligne brisée.
		 * @param hit Reçoit la distance, le point et la normale ; inchangé si le rayon rate.
		 * @return true si le rayon touche la forme entre 0 et ray.maxT. Le point, la forme composée et
		 *         les types 3D rendent false : l'appelant décide.
		 * @note Les polygones de plus de 16 sommets sont lus sur leurs 16 premiers.
		 */
		inline bool NkRayShape2D(const NkRay2D &ray, const NkShape &s, NkRayHit2D &hit) noexcept {
			switch (s.type) {
				case NkShapeType::NK_ShapeType_Circle_2D:
					return NkRayCircle2D(ray, NkVec2f(s.p0.x, s.p0.y), s.radius, hit);
				case NkShapeType::NK_ShapeType_Box_2D:
					return NkRayOBB2D(ray, NkVec2f(s.p0.x, s.p0.y), NkVec2f(s.p1.x, s.p1.y), s.rotation, hit);
				case NkShapeType::NK_ShapeType_Segment_2D:
					return NkRaySegment2D(ray, NkVec2f(s.p0.x, s.p0.y), NkVec2f(s.p1.x, s.p1.y), hit);
				case NkShapeType::NK_ShapeType_Capsule_2D:
					return NkRayCapsule2D(ray, NkVec2f(s.p0.x, s.p0.y), NkVec2f(s.p1.x, s.p1.y), s.radius, hit);
				case NkShapeType::NK_ShapeType_Triangle_2D:
				case NkShapeType::NK_ShapeType_Polygon_2D: {
					if (s.verts == nullptr || s.vertCount < 3u) {
						return false;
					}
					// 16 sommets suffisent : NkColClip n'en lit deja que 8.
					NkVec2f v[16];
					const uint32 n = s.vertCount < 16u ? s.vertCount : 16u;
					for (uint32 i = 0; i < n; ++i) {
						v[i] = NkVec2f(s.verts[i].x, s.verts[i].y);
					}
					return NkRayPolygon2D(ray, v, n, hit);
				}
				case NkShapeType::NK_ShapeType_Chain_2D: {
					bool found = false;
					NkRayHit2D best;
					best.t = ray.maxT;
					for (uint32 i = 0; s.verts != nullptr && i + 1u < s.vertCount; ++i) {
						NkRayHit2D h;
						if (NkRaySegment2D(ray, NkVec2f(s.verts[i].x, s.verts[i].y), NkVec2f(s.verts[i + 1u].x, s.verts[i + 1u].y), h) &&
							h.t < best.t) {
							best = h;
							found = true;
						}
					}
					if (found) {
						hit = best;
					}
					return found;
				}
				default:
					return false;
			}
		}

	} // namespace collision
} // namespace nkentseu

#endif // __NKENTSEU_NKCOLLISION_NKCOLRAY2D_H__
