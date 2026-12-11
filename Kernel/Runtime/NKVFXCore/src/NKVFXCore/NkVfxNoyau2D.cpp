// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxNoyau2D.cpp
// =============================================================================
// Le noyau sans hôte des effets visuels : regroupement des émissions, champ de distorsion, ruban.
// Voir NkVfxNoyau2D.h (le pourquoi).
// =============================================================================

#include "NKVFXCore/NkVfxNoyau2D.h"

namespace nkentseu {
	namespace vfx {

		namespace {
			constexpr float32 kDeuxPi = 6.28318531f;

			float32 Borne(float32 x, float32 a, float32 b) noexcept {
				return x < a ? a : (x > b ? b : x);
			}

			/// smoothstep de 0 à 1 sur [0, 1] : 0 EXACTEMENT en 0 (le bord de la zone), 1 au-delà de 1.
			float32 Lisse01(float32 x) noexcept {
				const float32 u = Borne(x, 0.f, 1.f);
				return u * u * (3.f - 2.f * u);
			}

			/// Un groupe en cours : les SOMMES pondérées (le barycentre ne se calcule qu'à la fin, une fois).
			struct Cumul {
					float32 sx = 0.f;
					float32 sy = 0.f;
					float32 r = 0.f;
					float32 g = 0.f;
					float32 b = 0.f;
					float32 poids = 0.f;
					uint32 nb = 0u;
					int32 cx = 0;
					int32 cy = 0;
			};

			void Verser(Cumul &dans, const Cumul &de) noexcept {
				dans.sx += de.sx;
				dans.sy += de.sy;
				dans.r += de.r;
				dans.g += de.g;
				dans.b += de.b;
				dans.poids += de.poids;
				dans.nb += de.nb;
			}

			/// Le groupe (parmi `liste[0..n)`, indices dans `cumuls`) dont le barycentre est le plus proche de (x, y) ; à
			/// égalité, le premier de la liste (l'ordre de la liste est déterministe).
			uint32 PlusProche(const Cumul *cumuls, const uint32 *liste, uint32 n, float32 x, float32 y) noexcept {
				uint32 meilleur = liste[0];
				float32 d2min = 3.4e38f;
				for (uint32 k = 0; k < n; ++k) {
					const Cumul &c = cumuls[liste[k]];
					const float32 px = c.poids > 0.f ? c.sx / c.poids : 0.f;
					const float32 py = c.poids > 0.f ? c.sy / c.poids : 0.f;
					const float32 d2 = (px - x) * (px - x) + (py - y) * (py - y);
					if (d2 < d2min) {
						d2min = d2;
						meilleur = liste[k];
					}
				}
				return meilleur;
			}

			/// L'ordre de sortie : par cellule, ligne (cy) puis colonne (cx). Jamais l'ordre d'arrivée des braises.
			bool AvantCellule(const Cumul &a, const Cumul &b) noexcept {
				return a.cy != b.cy ? a.cy < b.cy : a.cx < b.cx;
			}

			/// L'ordre du plafond : le plus lourd d'abord ; à égalité, l'ordre des cellules.
			bool AvantPoids(const Cumul &a, const Cumul &b) noexcept {
				return a.poids != b.poids ? a.poids > b.poids : AvantCellule(a, b);
			}

			math::NkVec2f Normer(const math::NkVec2f &v) noexcept {
				const float32 l = math::NkSqrt(v.x * v.x + v.y * v.y);
				return l > 1e-12f ? math::NkVec2f(v.x / l, v.y / l) : math::NkVec2f(0.f, 0.f);
			}
		} // namespace

		// =====================================================================
		uint32 NkVfxRegrouperEmissions(const NkVfxEmission *pts, uint32 n, float32 cellule, NkVfxGroupeLumiere *sortie,
									   uint32 max, NkVfxBilanGroupes *bilan, bool conserver) noexcept {
			NkVfxBilanGroupes b;
			Cumul cumuls[NK_VFX_GROUPES_TRAVAIL];
			uint32 tous[NK_VFX_GROUPES_TRAVAIL];
			uint32 nc = 0u;
			const float32 c = cellule > 1e-6f ? cellule : 1e-6f;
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
				while (j < nc && (cumuls[j].cx != cx || cumuls[j].cy != cy)) {
					++j;
				}
				if (j == nc) {
					if (nc < NK_VFX_GROUPES_TRAVAIL) {
						cumuls[nc] = Cumul();
						cumuls[nc].cx = cx;
						cumuls[nc].cy = cy;
						tous[nc] = nc;
						++nc;
					} else {
						// Le travail est plein : la braise rejoint le groupe le plus proche, et c'est compté.
						j = PlusProche(cumuls, tous, nc, e.x, e.y);
						++b.debordes;
					}
				}
				Cumul &g = cumuls[j];
				g.sx += e.x * w;
				g.sy += e.y * w;
				g.r += e.r;
				g.g += e.g;
				g.b += e.b;
				g.poids += w;
				++g.nb;
			}

			// Le plafond : les plus lourds restent ; chaque écarté est versé dans le gardé le plus proche (l'énergie est
			// conservée, la lumière ne baisse pas parce qu'un compteur est plein).
			uint32 ordre[NK_VFX_GROUPES_TRAVAIL];
			for (uint32 k = 0; k < nc; ++k) {
				ordre[k] = k;
			}
			for (uint32 k = 1; k < nc; ++k) {
				const uint32 v = ordre[k];
				uint32 j = k;
				while (j > 0u && AvantPoids(cumuls[v], cumuls[ordre[j - 1u]])) {
					ordre[j] = ordre[j - 1u];
					--j;
				}
				ordre[j] = v;
			}
			const uint32 garde = max < nc ? max : nc;
			for (uint32 k = garde; k < nc && garde > 0u; ++k) {
				++b.fusionnes;
				if (conserver) {
					const Cumul &d = cumuls[ordre[k]];
					const uint32 cible = PlusProche(cumuls, ordre, garde, d.poids > 0.f ? d.sx / d.poids : 0.f,
													d.poids > 0.f ? d.sy / d.poids : 0.f);
					Verser(cumuls[cible], d);
				}
			}
			if (garde == 0u) {
				b.fusionnes += nc;
			}

			// La sortie, rangée par cellule.
			for (uint32 k = 1; k < garde; ++k) {
				const uint32 v = ordre[k];
				uint32 j = k;
				while (j > 0u && AvantCellule(cumuls[v], cumuls[ordre[j - 1u]])) {
					ordre[j] = ordre[j - 1u];
					--j;
				}
				ordre[j] = v;
			}
			for (uint32 k = 0; k < garde && sortie != nullptr; ++k) {
				const Cumul &g = cumuls[ordre[k]];
				NkVfxGroupeLumiere &s = sortie[k];
				s.x = g.sx / g.poids;
				s.y = g.sy / g.poids;
				s.r = g.r;
				s.g = g.g;
				s.b = g.b;
				s.poids = g.poids;
				s.nb = g.nb;
				s.cx = g.cx;
				s.cy = g.cy;
			}
			b.groupes = sortie != nullptr ? garde : 0u;
			if (bilan != nullptr) {
				*bilan = b;
			}
			return b.groupes;
		}

		// =====================================================================
		float32 NkVfxPhaseDeGraine(uint32 graine) noexcept {
			// Un hachage entier (pas de sinus) : la même graine donne la même phase sur toute machine.
			uint32 h = graine * 0x9E3779B1u;
			h ^= h >> 16;
			h *= 0x85EBCA6Bu;
			h ^= h >> 13;
			return static_cast<float32>(h & 0xFFFFFFu) / 16777216.f * kDeuxPi;
		}

		bool NkVfxDansZone(const NkVfxZoneDistorsion &z, float32 x, float32 y) noexcept {
			return x >= z.x0 && x <= z.x1 && y >= z.y0 && y <= z.y1;
		}

		math::NkVec2f NkVfxDecalageDistorsion(const NkVfxZoneDistorsion &z, float32 x, float32 y) noexcept {
			const float32 l = z.x1 - z.x0;
			const float32 h = z.y1 - z.y0;
			if (z.force == 0.f || !(l > 0.f) || !(h > 0.f) || !NkVfxDansZone(z, x, y)) {
				return math::NkVec2f(0.f, 0.f);
			}
			const float32 u = (x - z.x0) / l; // 0 à gauche, 1 à droite
			const float32 w = (z.y1 - y) / h; // 0 au PIED (y1, le bas de l'écran), 1 en haut
			const float32 b = Borne(z.bord, 0.02f, 1.f);
			const float32 v = u < 1.f - u ? u : 1.f - u;
			// Le fondu : sur les côtés, au pied (court : la chaleur part du feu) et en haut (long : elle se dissipe). Il
			// vaut 0 EXACTEMENT sur le bord : c'est ce qui recolle sans fissure la géométrie coupée le long du rectangle.
			const float32 fx = Lisse01(v / (0.5f * b));
			const float32 fy = Lisse01(w / (0.25f * b)) * Lisse01((1.f - w) / b);
			// L'air chaud ondule davantage en montant.
			const float32 f = fx * fy * (0.45f + 0.55f * w);
			if (!(f > 0.f)) {
				return math::NkVec2f(0.f, 0.f);
			}
			const float32 k = kDeuxPi / (z.longueur > 1e-3f ? z.longueur : 1e-3f);
			const float32 t = z.temps;
			// La phase suit (y + v t) : à phase fixe, y = c - v t, l'ondulation MONTE (y vers le bas à l'écran).
			const float32 ph = k * (y + z.vitesse * t) + z.phase;
			const float32 dx = math::NkSin(ph + 1.3f * math::NkSin(k * 0.6f * x + 0.9f * t + z.phase));
			const float32 dy = 0.35f * math::NkSin(k * 0.8f * x + 1.7f * t + 0.5f * ph);
			return math::NkVec2f(z.force * f * dx, z.force * f * dy);
		}

		// =====================================================================
		uint32 NkVfxConstruireRuban(const math::NkVec2f *pts, const float32 *demiLargeurs, uint32 n, float32 ongletMax,
									math::NkVec2f *gauche, math::NkVec2f *droite, uint32 *source) noexcept {
			if (pts == nullptr || demiLargeurs == nullptr || gauche == nullptr || droite == nullptr) {
				return 0u;
			}
			n = n < NK_VFX_RUBAN_POINTS_MAX ? n : NK_VFX_RUBAN_POINTS_MAX;
			uint32 garde[NK_VFX_RUBAN_POINTS_MAX];
			uint32 m = 0u;
			for (uint32 i = 0; i < n; ++i) {
				if (m > 0u) {
					const math::NkVec2f &q = pts[garde[m - 1u]];
					const float32 dx = pts[i].x - q.x;
					const float32 dy = pts[i].y - q.y;
					// « > » écarte aussi un NaN.
					if (!(dx * dx + dy * dy > 1e-12f)) {
						continue;
					}
				}
				garde[m++] = i;
			}
			if (m < 2u) {
				return 0u;
			}
			const float32 om = ongletMax >= 1.f ? ongletMax : 1.f;
			for (uint32 k = 0; k < m; ++k) {
				const math::NkVec2f p = pts[garde[k]];
				const bool avant = k > 0u;
				const bool apres = k + 1u < m;
				math::NkVec2f dAvant(0.f, 0.f);
				math::NkVec2f dApres(0.f, 0.f);
				if (avant) {
					const math::NkVec2f &q = pts[garde[k - 1u]];
					dAvant = Normer(math::NkVec2f(p.x - q.x, p.y - q.y));
				}
				if (apres) {
					const math::NkVec2f &q = pts[garde[k + 1u]];
					dApres = Normer(math::NkVec2f(q.x - p.x, q.y - p.y));
				}
				math::NkVec2f t = avant && apres ? math::NkVec2f(dAvant.x + dApres.x, dAvant.y + dApres.y) : (avant ? dAvant : dApres);
				const math::NkVec2f tn = Normer(t);
				// Une épingle (demi-tour exact) annule la somme : on garde la direction d'arrivée.
				t = (tn.x != 0.f || tn.y != 0.f) ? tn : (avant ? dAvant : dApres);
				const math::NkVec2f nrm(-t.y, t.x);
				float32 s = 1.f;
				if (avant && apres) {
					// L'onglet : la largeur se mesure perpendiculairement au SEGMENT, pas à la bissectrice.
					const float32 c = nrm.x * -dApres.y + nrm.y * dApres.x;
					s = c > 1.f / om ? 1.f / c : om;
				}
				const float32 d = demiLargeurs[garde[k]];
				const float32 w = (d > 0.f ? d : 0.f) * s;
				gauche[k] = math::NkVec2f(p.x + nrm.x * w, p.y + nrm.y * w);
				droite[k] = math::NkVec2f(p.x - nrm.x * w, p.y - nrm.y * w);
				if (source != nullptr) {
					source[k] = garde[k];
				}
			}
			return m;
		}

	} // namespace vfx
} // namespace nkentseu
