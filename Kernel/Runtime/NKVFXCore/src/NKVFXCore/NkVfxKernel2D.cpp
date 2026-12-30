// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxKernel2D.cpp : les trois calculs purs des effets, sans hôte (voir NkVfxKernel2D.h pour le pourquoi) :
// le regroupement des émissions en lumières, le champ de distorsion de chaleur, le ruban.

#include "NKVFXCore/NkVfxKernel2D.h"

namespace nkentseu {
	namespace vfx {

		namespace {

			/// Un tour complet, en radians.
			constexpr float32 kTwoPi = 6.28318531f;

			/// `x` borné à [a, b].
			float32 Clamp(float32 x, float32 a, float32 b) noexcept {
				return x < a ? a : (x > b ? b : x);
			}

			/// smoothstep de 0 à 1 sur [0, 1] : 0 EXACTEMENT en 0 (le bord de la zone), 1 au-delà de 1.
			float32 SmoothStep01(float32 x) noexcept {
				const float32 u = Clamp(x, 0.f, 1.f);
				return u * u * (3.f - 2.f * u);
			}

			/// Un groupe en cours : les SOMMES pondérées (le barycentre ne se calcule qu'à la fin, une fois).
			struct NkVfxAccumulator {
					float32 sx = 0.f;
					float32 sy = 0.f;
					float32 r = 0.f;
					float32 g = 0.f;
					float32 b = 0.f;
					float32 weight = 0.f;
					uint32 count = 0u;
					int32 cx = 0;
					int32 cy = 0;
			};

			/// Verse les sommes de `from` dans `into` (la cellule de `into` ne change pas).
			void MergeInto(NkVfxAccumulator &into, const NkVfxAccumulator &from) noexcept {
				into.sx += from.sx;
				into.sy += from.sy;
				into.r += from.r;
				into.g += from.g;
				into.b += from.b;
				into.weight += from.weight;
				into.count += from.count;
			}

			/// Le groupe (parmi `list[0..n)`, indices dans `accumulators`) dont le barycentre est le plus proche de (x,
			/// y) ; à égalité, le premier de la liste (l'ordre de la liste est déterministe).
			uint32 Nearest(const NkVfxAccumulator *accumulators, const uint32 *list, uint32 n, float32 x,
						   float32 y) noexcept {
				uint32 best = list[0];
				float32 d2min = 3.4e38f;
				for (uint32 k = 0; k < n; ++k) {
					const NkVfxAccumulator &c = accumulators[list[k]];
					const float32 px = c.weight > 0.f ? c.sx / c.weight : 0.f;
					const float32 py = c.weight > 0.f ? c.sy / c.weight : 0.f;
					const float32 d2 = (px - x) * (px - x) + (py - y) * (py - y);
					if (d2 < d2min) {
						d2min = d2;
						best = list[k];
					}
				}
				return best;
			}

			/// L'ordre de sortie : par cellule, ligne (cy) puis colonne (cx). Jamais l'ordre d'arrivée des braises.
			bool LessByCell(const NkVfxAccumulator &a, const NkVfxAccumulator &b) noexcept {
				return a.cy != b.cy ? a.cy < b.cy : a.cx < b.cx;
			}

			/// L'ordre du plafond : le plus lourd d'abord ; à égalité, l'ordre des cellules.
			bool LessByWeight(const NkVfxAccumulator &a, const NkVfxAccumulator &b) noexcept {
				return a.weight != b.weight ? a.weight > b.weight : LessByCell(a, b);
			}

			/// `v` de longueur 1, ou le vecteur nul si `v` est (presque) nul : jamais de division par zéro.
			math::NkVec2f SafeNormalize(const math::NkVec2f &v) noexcept {
				const float32 l = math::NkSqrt(v.x * v.x + v.y * v.y);
				return l > 1e-12f ? math::NkVec2f(v.x / l, v.y / l) : math::NkVec2f(0.f, 0.f);
			}

		} // namespace

		// =====================================================================
		// La lumière émise : des braises regroupées par cellules, une lumière par groupe.
		// =====================================================================

		uint32 NkVfxGroupEmissions(const NkVfxEmission *pts, uint32 n, float32 cell, NkVfxLightGroup *output,
								   uint32 max, NkVfxGroupingStats *stats, bool conserve) noexcept {
			NkVfxGroupingStats b;
			NkVfxAccumulator accumulators[NK_VFX_WORKING_GROUPS];
			uint32 all[NK_VFX_WORKING_GROUPS];
			uint32 nc = 0u;
			const float32 c = cell > 1e-6f ? cell : 1e-6f;

			// Chaque braise qui émet rejoint le groupe de sa cellule, créé à sa première braise.
			for (uint32 i = 0; i < n && pts != nullptr; ++i) {
				const NkVfxEmission &e = pts[i];
				const float32 w = e.r + e.g + e.b;
				// « w > 0 » écarte aussi un NaN : une braise malade n'empoisonne pas tout son groupe.
				if (!(w > 0.f)) {
					continue;
				}
				++b.points;
				const int32 cx = static_cast<int32>(math::NkFloor(e.x / c));
				const int32 cy = static_cast<int32>(math::NkFloor(e.y / c));
				uint32 j = 0u;
				while (j < nc && (accumulators[j].cx != cx || accumulators[j].cy != cy)) {
					++j;
				}
				if (j == nc) {
					if (nc < NK_VFX_WORKING_GROUPS) {
						accumulators[nc] = NkVfxAccumulator();
						accumulators[nc].cx = cx;
						accumulators[nc].cy = cy;
						all[nc] = nc;
						++nc;
					} else {
						// Le travail est plein : la braise rejoint le groupe le plus proche, et c'est compté.
						j = Nearest(accumulators, all, nc, e.x, e.y);
						++b.overflowed;
					}
				}
				NkVfxAccumulator &g = accumulators[j];
				g.sx += e.x * w;
				g.sy += e.y * w;
				g.r += e.r;
				g.g += e.g;
				g.b += e.b;
				g.weight += w;
				++g.count;
			}

			// Le plafond : les plus lourds restent ; chaque écarté est versé dans le gardé le plus proche (l'énergie
			// est conservée, la lumière ne baisse pas parce qu'un compteur est plein).
			uint32 order[NK_VFX_WORKING_GROUPS];
			for (uint32 k = 0; k < nc; ++k) {
				order[k] = k;
			}
			for (uint32 k = 1; k < nc; ++k) {
				const uint32 v = order[k];
				uint32 j = k;
				while (j > 0u && LessByWeight(accumulators[v], accumulators[order[j - 1u]])) {
					order[j] = order[j - 1u];
					--j;
				}
				order[j] = v;
			}

			// Les groupes au-delà du plafond rejoignent le gardé le plus proche, si l'énergie doit être conservée.
			const uint32 kept = max < nc ? max : nc;
			for (uint32 k = kept; k < nc && kept > 0u; ++k) {
				++b.merged;
				if (conserve) {
					const NkVfxAccumulator &d = accumulators[order[k]];
					const uint32 target = Nearest(accumulators, order, kept, d.weight > 0.f ? d.sx / d.weight : 0.f,
												  d.weight > 0.f ? d.sy / d.weight : 0.f);
					MergeInto(accumulators[target], d);
				}
			}
			if (kept == 0u) {
				b.merged += nc;
			}

			// La sortie, rangée par cellule.
			for (uint32 k = 1; k < kept; ++k) {
				const uint32 v = order[k];
				uint32 j = k;
				while (j > 0u && LessByCell(accumulators[v], accumulators[order[j - 1u]])) {
					order[j] = order[j - 1u];
					--j;
				}
				order[j] = v;
			}

			// Chaque groupe gardé devient une lumière, au barycentre de son énergie.
			for (uint32 k = 0; k < kept && output != nullptr; ++k) {
				const NkVfxAccumulator &g = accumulators[order[k]];
				NkVfxLightGroup &s = output[k];
				s.x = g.sx / g.weight;
				s.y = g.sy / g.weight;
				s.r = g.r;
				s.g = g.g;
				s.b = g.b;
				s.weight = g.weight;
				s.count = g.count;
				s.cx = g.cx;
				s.cy = g.cy;
			}
			b.groups = output != nullptr ? kept : 0u;
			if (stats != nullptr) {
				*stats = b;
			}
			return b.groups;
		}

		// =====================================================================
		// La distorsion de chaleur : un champ de déplacement borné, nul sur le bord de sa zone.
		// =====================================================================

		float32 NkVfxSeedPhase(uint32 seed) noexcept {
			// Un hachage entier (pas de sinus) : la même graine donne la même phase sur toute machine.
			uint32 h = seed * 0x9E3779B1u;
			h ^= h >> 16;
			h *= 0x85EBCA6Bu;
			h ^= h >> 13;
			return static_cast<float32>(h & 0xFFFFFFu) / 16777216.f * kTwoPi;
		}

		// Le rectangle est fermé : ses bords en font partie.
		bool NkVfxInZone(const NkVfxDistortionZone &z, float32 x, float32 y) noexcept {
			return x >= z.x0 && x <= z.x1 && y >= z.y0 && y <= z.y1;
		}

		// Le déplacement : une ondulation qui monte, multipliée par un fondu nul sur le bord.
		math::NkVec2f NkVfxDistortionOffset(const NkVfxDistortionZone &z, float32 x, float32 y) noexcept {
			const float32 l = z.x1 - z.x0;
			const float32 h = z.y1 - z.y0;
			if (z.strength == 0.f || !(l > 0.f) || !(h > 0.f) || !NkVfxInZone(z, x, y)) {
				return math::NkVec2f(0.f, 0.f);
			}
			const float32 u = (x - z.x0) / l; // 0 à gauche, 1 à droite
			const float32 w = (z.y1 - y) / h; // 0 au PIED (y1, le bas de l'écran), 1 en haut
			const float32 b = Clamp(z.edge, 0.02f, 1.f);
			const float32 v = u < 1.f - u ? u : 1.f - u;
			// Le fondu : sur les côtés, au pied (court : la chaleur part du feu) et en haut (long : elle se dissipe).
			// Il vaut 0 EXACTEMENT sur le bord : c'est ce qui recolle sans fissure la géométrie coupée le long du
			// rectangle.
			const float32 fx = SmoothStep01(v / (0.5f * b));
			const float32 fy = SmoothStep01(w / (0.25f * b)) * SmoothStep01((1.f - w) / b);
			// L'air chaud ondule davantage en montant.
			const float32 f = fx * fy * (0.45f + 0.55f * w);
			if (!(f > 0.f)) {
				return math::NkVec2f(0.f, 0.f);
			}
			const float32 k = kTwoPi / (z.length > 1e-3f ? z.length : 1e-3f);
			const float32 t = z.time;
			// La phase suit (y + v t) : à phase fixe, y = c - v t, l'ondulation MONTE (y vers le bas à l'écran).
			const float32 ph = k * (y + z.speed * t) + z.phase;
			const float32 dx = math::NkSin(ph + 1.3f * math::NkSin(k * 0.6f * x + 0.9f * t + z.phase));
			const float32 dy = 0.35f * math::NkSin(k * 0.8f * x + 1.7f * t + 0.5f * ph);
			return math::NkVec2f(z.strength * f * dx, z.strength * f * dy);
		}

		// =====================================================================
		// Le ruban : les deux bords d'une polyligne, onglets bornés.
		// =====================================================================

		uint32 NkVfxBuildRibbon(const math::NkVec2f *pts, const float32 *halfWidths, uint32 n, float32 maxMiter,
								math::NkVec2f *left, math::NkVec2f *right, uint32 *source) noexcept {
			if (pts == nullptr || halfWidths == nullptr || left == nullptr || right == nullptr) {
				return 0u;
			}
			n = n < NK_VFX_RIBBON_POINTS_MAX ? n : NK_VFX_RIBBON_POINTS_MAX;

			// Les points confondus avec le dernier gardé sont sautés : aucune direction nulle, aucun NaN.
			uint32 kept[NK_VFX_RIBBON_POINTS_MAX];
			uint32 m = 0u;
			for (uint32 i = 0; i < n; ++i) {
				if (m > 0u) {
					const math::NkVec2f &q = pts[kept[m - 1u]];
					const float32 dx = pts[i].x - q.x;
					const float32 dy = pts[i].y - q.y;
					// « > » écarte aussi un NaN.
					if (!(dx * dx + dy * dy > 1e-12f)) {
						continue;
					}
				}
				kept[m++] = i;
			}
			if (m < 2u) {
				return 0u;
			}
			// Pour chaque point gardé : la tangente moyenne des deux segments, sa normale, puis l'onglet borné.
			const float32 miterLimit = maxMiter >= 1.f ? maxMiter : 1.f;
			for (uint32 k = 0; k < m; ++k) {
				const math::NkVec2f p = pts[kept[k]];
				const bool before = k > 0u;
				const bool after = k + 1u < m;
				math::NkVec2f dBefore(0.f, 0.f);
				math::NkVec2f dAfter(0.f, 0.f);
				if (before) {
					const math::NkVec2f &q = pts[kept[k - 1u]];
					dBefore = SafeNormalize(math::NkVec2f(p.x - q.x, p.y - q.y));
				}
				if (after) {
					const math::NkVec2f &q = pts[kept[k + 1u]];
					dAfter = SafeNormalize(math::NkVec2f(q.x - p.x, q.y - p.y));
				}
				math::NkVec2f t = before && after ? math::NkVec2f(dBefore.x + dAfter.x, dBefore.y + dAfter.y)
												  : (before ? dBefore : dAfter);
				const math::NkVec2f tn = SafeNormalize(t);
				// Une épingle (demi-tour exact) annule la somme : on garde la direction d'arrivée.
				t = (tn.x != 0.f || tn.y != 0.f) ? tn : (before ? dBefore : dAfter);
				const math::NkVec2f nrm(-t.y, t.x);
				float32 s = 1.f;
				if (before && after) {
					// L'onglet : la largeur se mesure perpendiculairement au SEGMENT, pas à la bissectrice.
					const float32 c = nrm.x * -dAfter.y + nrm.y * dAfter.x;
					s = c > 1.f / miterLimit ? 1.f / c : miterLimit;
				}
				const float32 d = halfWidths[kept[k]];
				const float32 w = (d > 0.f ? d : 0.f) * s;
				left[k] = math::NkVec2f(p.x + nrm.x * w, p.y + nrm.y * w);
				right[k] = math::NkVec2f(p.x - nrm.x * w, p.y - nrm.y * w);
				if (source != nullptr) {
					source[k] = kept[k];
				}
			}
			return m;
		}

	} // namespace vfx
} // namespace nkentseu
