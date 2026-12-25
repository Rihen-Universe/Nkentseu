//
// NkColConcave.h
// =============================================================================
// Description :
//   Le test fin des formes CONCAVES par découpage. Une soupe de triangles, un
//   champ de hauteur ou une ligne brisée ne passe pas par GJK d'un bloc : on la
//   découpe en morceaux convexes (triangles, segments), testés un à un contre la
//   forme convexe adverse par GJK et EPA, après un tri par boîtes englobantes.
//
// Caractéristiques :
//   - Le contact rendu est le PLUS PROFOND des morceaux (un seul point).
//   - Convention : la forme concave est A, la convexe est B ; la normale va de la
//     concave vers la convexe. NkWorld rétablit l'ordre réel des corps.
//   - Le rayon exact contre un champ de hauteur (NkRayHeightfield3D).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkColConcave.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Formes concaves (soupe de triangles, champ de hauteur, ligne brisée) contre un convexe, et rayon contre un champ de hauteur.
 * @ingroup CollisionModule
 */

#pragma once

#ifndef __NKENTSEU_NKCOLLISION_NKCOLCONCAVE_H__
#define __NKENTSEU_NKCOLLISION_NKCOLCONCAVE_H__
#include "NKCollision/NkColGJK.h"

namespace nkentseu {
	namespace collision {

		// ── Convexe vs Triangle mesh (statique) ──────────────────────────────

		/**
		 * @fn NkConvexVsTrimesh3D
		 * @brief Test fin d'une soupe de triangles et d'une forme convexe 3D.
		 * @param mesh La soupe de triangles (A), avec sommets et indices.
		 * @param convex La forme convexe (B).
		 * @param out Reçoit le contact du triangle le plus profond, normale du triangle vers le convexe.
		 * @return true si au moins un triangle touche le convexe ; false aussi sans sommets ni indices.
		 * @note Chaque triangle dont la boîte touche celle du convexe passe par NkGJKEPA3D : le coût
		 *       croît avec le nombre de triangles (aucun arbre).
		 */
		inline bool NkConvexVsTrimesh3D(const NkShape &mesh, const NkShape &convex, NkManifold3D &out) noexcept {
			if (!mesh.verts || !mesh.indices || mesh.indexCount < 3)
				return false;
			const NkAABB3D cb = NkComputeAABB3D(convex);
			bool any = false;
			float32 bestDepth = -1.f;
			for (uint32 i = 0; i + 2 < mesh.indexCount; i += 3) {
				NkVec3f tv[3] = {mesh.verts[mesh.indices[i]], mesh.verts[mesh.indices[i + 1]],
								 mesh.verts[mesh.indices[i + 2]]};
				NkAABB3D tb;
				tb.min = tb.max = tv[0];
				tb.Expand(tv[1]);
				tb.Expand(tv[2]);
				if (!cb.Overlaps(tb))
					continue;
				NkShape tri = NkShape::Triangle3D(tv); // tv vivant le temps de l'appel
				NkManifold3D m;
				if (NkGJKEPA3D(tri, convex, m) && m.points[0].depth > bestDepth) {
					bestDepth = m.points[0].depth;
					out = m;
					any = true;
				}
			}
			return any;
		}

		// ── Convexe vs Heightfield (grille rows*cols, 2 triangles par cellule) ─

		/**
		 * @fn NkConvexVsHeightfield3D
		 * @brief Test fin d'un champ de hauteur et d'une forme convexe 3D.
		 * @param hf Le champ de hauteur (A), au moins 2 x 2 hauteurs et des pas positifs.
		 * @param convex La forme convexe (B).
		 * @param out Reçoit le contact du triangle le plus profond, normale du triangle vers le convexe.
		 * @return true si au moins un triangle des cellules sous la boîte du convexe le touche.
		 * @note Deux triangles par cellule, {P00, P10, P11} et {P00, P11, P01}. Un triangle dont le plan
		 *       laisse le point le plus bas du convexe au-dessus de lui est écarté sans GJK (axe
		 *       séparateur exact). Les hauteurs sont relues à chaque appel.
		 */
		inline bool NkConvexVsHeightfield3D(const NkShape &hf, const NkShape &convex, NkManifold3D &out) noexcept {
			if (!hf.heights || hf.rows < 2 || hf.cols < 2)
				return false;
			const float32 dx = hf.p1.x, dz = hf.p1.z;
			if (dx <= 0.f || dz <= 0.f)
				return false;
			const NkAABB3D cb = NkComputeAABB3D(convex);
			// plage de cellules couvrant l'AABB du convexe (x=colonnes, z=lignes)
			auto clampi = [](int32 v, int32 lo, int32 hi) { return v < lo ? lo : (v > hi ? hi : v); };
			int32 c0 = clampi((int32)math::NkFloor((cb.min.x - hf.p0.x) / dx), 0, (int32)hf.cols - 2);
			int32 c1 = clampi((int32)math::NkFloor((cb.max.x - hf.p0.x) / dx), 0, (int32)hf.cols - 2);
			int32 r0 = clampi((int32)math::NkFloor((cb.min.z - hf.p0.z) / dz), 0, (int32)hf.rows - 2);
			int32 r1 = clampi((int32)math::NkFloor((cb.max.z - hf.p0.z) / dz), 0, (int32)hf.rows - 2);
			bool any = false;
			float32 bestDepth = -1.f;
			for (int32 r = r0; r <= r1; ++r) {
				for (int32 c = c0; c <= c1; ++c) {
					const float32 x0 = hf.p0.x + (float32)c * dx, x1 = x0 + dx;
					const float32 z0 = hf.p0.z + (float32)r * dz, z1 = z0 + dz;
					const float32 h00 = hf.p0.y + hf.heights[(uint32)r * hf.cols + (uint32)c];
					const float32 h10 = hf.p0.y + hf.heights[(uint32)r * hf.cols + (uint32)c + 1];
					const float32 h01 = hf.p0.y + hf.heights[(uint32)(r + 1) * hf.cols + (uint32)c];
					const float32 h11 = hf.p0.y + hf.heights[(uint32)(r + 1) * hf.cols + (uint32)c + 1];
					const NkVec3f P00{x0, h00, z0}, P10{x1, h10, z0}, P01{x0, h01, z1}, P11{x1, h11, z1};
					NkVec3f tris[2][3] = {{P00, P10, P11}, {P00, P11, P01}};
					for (int32 t = 0; t < 2; ++t) {
						NkAABB3D tb;
						tb.min = tb.max = tris[t][0];
						tb.Expand(tris[t][1]);
						tb.Expand(tris[t][2]);
						if (!cb.Overlaps(tb))
							continue;
						// SÉPARÉ PAR LA NORMALE DU TRIANGLE (25/11/2026, test_relief V2) : si le point
						// le plus bas du convexe, le long de la normale montante du triangle, est
						// au-dessus de son plan, ils ne se touchent pas (axe séparateur exact).
						// Mesuré : la caisse d'une voiture, son coin le plus bas à 0,52 m au-dessus
						// du sol, recevait de GJK/EPA un contact de profondeur 0 et de normale
						// presque horizontale (0,09 0,26 −0,96) : un MUR, qui arrêtait la voiture au
						// pied d'une pente de 11 %. Un corps SOUS le plan garde le chemin d'avant.
						{
							const NkVec3f e1 = tris[t][1] - tris[t][0], e2 = tris[t][2] - tris[t][0];
							NkVec3f nt = e1.Cross(e2);
							if (nt.y < 0.f)
								nt = nt * -1.f;
							const NkVec3f lowest = NkSupport3D(convex, nt * -1.f);
							if (nt.Dot(lowest - tris[t][0]) > 0.f)
								continue;
						}
						NkShape tri = NkShape::Triangle3D(tris[t]);
						NkManifold3D m;
						if (NkGJKEPA3D(tri, convex, m) && m.points[0].depth > bestDepth) {
							bestDepth = m.points[0].depth;
							out = m;
							any = true;
						}
					}
				}
			}
			return any;
		}

		// ── Rayon vs Heightfield, EXACT (25/11/2026, monde ouvert étape 2) ─────

		/**
		 * @fn NkRayHeightfield3D
		 * @brief Rayon EXACT contre un champ de hauteur, sur la même surface que le contact.
		 * @param ray Le rayon (direction unitaire).
		 * @param hf Le champ de hauteur (NK_ShapeType_Heightfield_3D), au moins 2 x 2 hauteurs.
		 * @param hit Reçoit la distance, le point et la normale tournée vers le rayon ; `u` et `v` ne sont
		 *        pas remplis. Inchangé si le rayon rate.
		 * @return true si le rayon touche la surface entre 0 et ray.maxT.
		 * @note Deux triangles par cellule, coupés par la diagonale P00-P11 ; les cellules sont parcourues
		 *       dans l'ordre du rayon (Amanatides et Woo) et le premier contact est le plus proche. Les
		 *       hauteurs sont relues à chaque appel (aucun cache) ; double face. Le détail et l'histoire :
		 *       Docs/reference/fr/NKCollision/NkShape.md, section Heightfield3D.
		 */
		inline bool NkRayHeightfield3D(const NkRay3D &ray, const NkShape &hf, NkRayHit3D &hit) noexcept {
			if (!hf.heights || hf.rows < 2 || hf.cols < 2)
				return false;
			const float32 dx = hf.p1.x, dz = hf.p1.z;
			if (dx <= 0.f || dz <= 0.f)
				return false;
			const int32 nc = (int32)hf.cols - 1, nr = (int32)hf.rows - 1; // nombre de cellules en x, en z
			const float32 W = (float32)nc * dx, D = (float32)nr * dz;
			const float32 ox = ray.origin.x - hf.p0.x, oy = ray.origin.y - hf.p0.y, oz = ray.origin.z - hf.p0.z;
			const float32 vx = ray.dir.x, vy = ray.dir.y, vz = ray.dir.z;
			constexpr float32 kTiny = 1e-12f, kInf = 1e30f;

			// 1) découpe du rayon par le rectangle du champ, en XZ
			float32 t0 = 0.f, t1 = ray.maxT;
			const float32 o2[2] = {ox, oz}, v2[2] = {vx, vz}, hi2[2] = {W, D};
			for (int32 a = 0; a < 2; ++a) {
				if (math::NkAbs(v2[a]) < kTiny) {
					if (o2[a] < 0.f || o2[a] > hi2[a])
						return false;
					continue;
				}
				float32 ta = (0.f - o2[a]) / v2[a], tb = (hi2[a] - o2[a]) / v2[a];
				if (ta > tb) {
					const float32 tmp = ta;
					ta = tb;
					tb = tmp;
				}
				if (ta > t0)
					t0 = ta;
				if (tb < t1)
					t1 = tb;
				if (t0 > t1)
					return false;
			}

			// 2) cellule de départ, pas en x et en z
			auto clampIndex = [](int32 v, int32 lo, int32 hi) { return v < lo ? lo : (v > hi ? hi : v); };
			int32 c = clampIndex((int32)math::NkFloor((ox + vx * t0) / dx), 0, nc - 1);
			int32 r = clampIndex((int32)math::NkFloor((oz + vz * t0) / dz), 0, nr - 1);
			const int32 sx = vx > kTiny ? 1 : (vx < -kTiny ? -1 : 0);
			const int32 sz = vz > kTiny ? 1 : (vz < -kTiny ? -1 : 0);
			const float32 ivx = sx != 0 ? 1.f / vx : 0.f, ivz = sz != 0 ? 1.f / vz : 0.f;
			const float32 idx = 1.f / dx, idz = 1.f / dz;

			float32 ta = t0;
			for (;;) {
				const float32 tbx = sx > 0 ? ((float32)(c + 1) * dx - ox) * ivx
										   : (sx < 0 ? ((float32)c * dx - ox) * ivx : kInf);
				const float32 tbz = sz > 0 ? ((float32)(r + 1) * dz - oz) * ivz
										   : (sz < 0 ? ((float32)r * dz - oz) * ivz : kInf);
				float32 tb = tbx < tbz ? tbx : tbz;
				if (tb > t1)
					tb = t1;
				if (tb < ta)
					tb = ta;

				// 3) la cellule (c, r) sur [ta, tb]
				const uint32 i00 = (uint32)r * hf.cols + (uint32)c;
				const float32 h00 = hf.heights[i00], h10 = hf.heights[i00 + 1u];
				const float32 h01 = hf.heights[i00 + hf.cols], h11 = hf.heights[i00 + hf.cols + 1u];
				const float32 ya = oy + vy * ta, yb = oy + vy * tb;
				const float32 hmin = math::NkMin(math::NkMin(h00, h10), math::NkMin(h01, h11));
				const float32 hmax = math::NkMax(math::NkMax(h00, h10), math::NkMax(h01, h11));
				if (!(math::NkMax(ya, yb) < hmin || math::NkMin(ya, yb) > hmax)) {
					const float32 cx0 = ox - (float32)c * dx, cz0 = oz - (float32)r * dz; // rayon dans la cellule
					// les deux morceaux : coupure à la diagonale fx = fz
					const float32 ga = (cx0 + vx * ta) * idx - (cz0 + vz * ta) * idz;
					const float32 gb = (cx0 + vx * tb) * idx - (cz0 + vz * tb) * idz;
					float32 pieceBounds[3] = {ta, tb, tb};
					int32 pieceCount = 1;
					if ((ga > 0.f && gb < 0.f) || (ga < 0.f && gb > 0.f)) {
						pieceBounds[1] = ta + (tb - ta) * (ga / (ga - gb));
						pieceCount = 2;
					}
					for (int32 k = 0; k < pieceCount; ++k) {
						const float32 s0 = pieceBounds[k], s1 = pieceBounds[k + 1];
						const float32 sm = 0.5f * (s0 + s1);
						// le signe de fx − fz au milieu du morceau choisit le triangle (sur la
						// diagonale elle-même, les deux triangles donnent la même hauteur)
						const bool triA = (cx0 + vx * sm) * idx - (cz0 + vz * sm) * idz >= 0.f;
						// h(fx, fz) = h00 + gx * fx + gz * fz sur le triangle choisi
						const float32 gx = triA ? (h10 - h00) : (h11 - h01);
						const float32 gz = triA ? (h11 - h10) : (h01 - h00);
						const float32 f0 = (oy + vy * s0) - (h00 + gx * (cx0 + vx * s0) * idx + gz * (cz0 + vz * s0) * idz);
						const float32 f1 = (oy + vy * s1) - (h00 + gx * (cx0 + vx * s1) * idx + gz * (cz0 + vz * s1) * idz);
						float32 ts = -1.f;
						if (f0 == 0.f)
							ts = s0;
						else if (f1 == 0.f || (f0 > 0.f) != (f1 > 0.f))
							ts = s0 + (s1 - s0) * (f0 / (f0 - f1));
						if (ts < 0.f)
							continue;
						NkVec3f n{-gx * idx, 1.f, -gz * idz};
						n = n.Normalized();
						if (n.Dot(ray.dir) > 0.f)
							n = n * -1.f;
						hit.hit = true;
						hit.t = ts;
						hit.point = ray.origin + ray.dir * ts;
						hit.normal = n;
						return true;
					}
				}
				if (tb >= t1)
					return false;
				if (tbx <= tbz) {
					c += sx;
					if (c < 0 || c >= nc)
						return false;
				} else {
					r += sz;
					if (r < 0 || r >= nr)
						return false;
				}
				ta = tb;
			}
		}

		// ── Convexe vs Chain 2D (polyligne, segments consécutifs) ─────────────

		/**
		 * @fn NkConvexVsChain2D
		 * @brief Test fin d'une ligne brisée 2D et d'une forme convexe 2D.
		 * @param chain La ligne brisée (A), au moins deux sommets.
		 * @param convex La forme convexe 2D (B).
		 * @param out Reçoit le contact du segment le plus profond, normale du segment vers le convexe.
		 * @return true si au moins un segment touche le convexe.
		 */
		inline bool NkConvexVsChain2D(const NkShape &chain, const NkShape &convex, NkManifold2D &out) noexcept {
			if (!chain.verts || chain.vertCount < 2)
				return false;
			const NkAABB2D cb = NkComputeAABB2D(convex);
			bool any = false;
			float32 bestDepth = -1.f;
			for (uint32 i = 0; i + 1 < chain.vertCount; ++i) {
				const NkVec2f a{chain.verts[i].x, chain.verts[i].y}, b{chain.verts[i + 1].x, chain.verts[i + 1].y};
				NkAABB2D sb;
				sb.min = {math::NkMin(a.x, b.x), math::NkMin(a.y, b.y)};
				sb.max = {math::NkMax(a.x, b.x), math::NkMax(a.y, b.y)};
				if (!cb.Overlaps(sb))
					continue;
				NkShape seg = NkShape::Segment2D(a, b);
				NkManifold2D m;
				if (NkGJKEPA2D(seg, convex, m) && m.points[0].depth > bestDepth) {
					bestDepth = m.points[0].depth;
					out = m;
					any = true;
				}
			}
			return any;
		}

	} // namespace collision
} // namespace nkentseu

#endif // __NKENTSEU_NKCOLLISION_NKCOLCONCAVE_H__
