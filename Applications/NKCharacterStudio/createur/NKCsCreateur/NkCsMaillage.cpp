// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsMaillage.cpp
 * @brief Le corps vu par le createur (voir NkCsMaillage.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCsCreateur/NkCsMaillage.h"

#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKGeometry/NkGeoText.h"

namespace nkentseu {
	namespace studio {

		namespace {

			/// L'indice de sommet d'un coin de face OBJ (« 12 », « 12/5 », « 12//3 ») ; faux si illisible.
			bool IndiceCoin(const char *s, uint32 &out) {
				out = 0u;
				bool vu = false;
				while (*s >= '0' && *s <= '9') {
					out = out * 10u + (uint32)(*s - '0');
					++s;
					vu = true;
				}
				return vu && out > 0u && (*s == 0 || *s == '/');
			}

			int32 Borne(int32 v, int32 lo, int32 hi) {
				return v < lo ? lo : (v > hi ? hi : v);
			}

		} // namespace

		bool NkCsMaillage::Charger(const char *chemin) {
			NkFile fe(chemin, NkFileMode::NK_FileMode_Read_Binary);
			if (!fe.IsOpen()) {
				NkPrintfOutput("[maillage] ECHEC : %s illisible\n", chemin);
				return false;
			}
			NkString t = fe.ReadAll();
			fe.Close();
			p.Clear();
			tri.Clear();
			geometry::text::NkLines L(t.Data(), t.Length());
			char j[geometry::text::kTokens][geometry::text::kTokenSize];
			uint32 nj = 0u;
			while (L.Next(j, nj)) {
				if (nj == 0u)
					continue;
				if (geometry::text::Equal(j[0], "v")) {
					float64 x = 0.0, y = 0.0, z = 0.0;
					if (nj < 4u || !geometry::text::Real(j[1], x) || !geometry::text::Real(j[2], y) ||
						!geometry::text::Real(j[3], z)) {
						NkPrintfOutput("[maillage] ECHEC : %s ligne %u : sommet illisible\n", chemin, L.number);
						return false;
					}
					p.PushBack(NkCsV3((float32)x, (float32)y, (float32)z));
				} else if (geometry::text::Equal(j[0], "f")) {
					if (nj < 4u || nj > geometry::text::kTokens) {
						NkPrintfOutput("[maillage] ECHEC : %s ligne %u : face de %u coins\n", chemin, L.number,
									   nj > 0u ? nj - 1u : 0u);
						return false;
					}
					uint32 c[geometry::text::kTokens] = {};
					for (uint32 k = 1u; k < nj; ++k) {
						if (!IndiceCoin(j[k], c[k - 1u]) || c[k - 1u] > (uint32)p.Size()) {
							NkPrintfOutput("[maillage] ECHEC : %s ligne %u : coin illisible (%s)\n", chemin, L.number,
										   j[k]);
							return false;
						}
					}
					// l'eventail : (0, k, k + 1), indices OBJ a partir de 1
					for (uint32 k = 1u; k + 1u < nj - 1u; ++k) {
						tri.PushBack(c[0] - 1u);
						tri.PushBack(c[k] - 1u);
						tri.PushBack(c[k + 1u] - 1u);
					}
				}
			}
			if (p.Size() == 0u || tri.Size() == 0u) {
				NkPrintfOutput("[maillage] ECHEC : %s sans sommet ou sans face\n", chemin);
				return false;
			}
			Finaliser();
			return true;
		}

		void NkCsMaillage::Finaliser() {
			if (p.Size() == 0u)
				return;
			bmin = bmax = p[0];
			for (usize i = 1u; i < p.Size(); ++i) {
				const NkCsV3 &q = p[i];
				bmin = NkCsV3(q.x < bmin.x ? q.x : bmin.x, q.y < bmin.y ? q.y : bmin.y, q.z < bmin.z ? q.z : bmin.z);
				bmax = NkCsV3(q.x > bmax.x ? q.x : bmax.x, q.y > bmax.y ? q.y : bmax.y, q.z > bmax.z ? q.z : bmax.z);
			}
			Normales();
		}

		void NkCsMaillage::Normales() {
			n.Clear();
			n.Resize(p.Size(), NkCsV3(0.f, 0.f, 0.f));
			for (usize t = 0u; t + 2u < tri.Size(); t += 3u) {
				const uint32 a = tri[t], b = tri[t + 1u], c = tri[t + 2u];
				// le produit vectoriel non norme : sa longueur vaut deux fois l'aire (la ponderation par l'aire)
				const NkCsV3 f = NkCsCross(p[b] - p[a], p[c] - p[a]);
				n[a] += f;
				n[b] += f;
				n[c] += f;
			}
			for (usize i = 0u; i < n.Size(); ++i)
				n[i] = NkCsNorme(n[i]);
		}

		float32 NkCsMaillage::Aire(uint32 t) const {
			const NkCsV3 &a = p[tri[3u * t]], &b = p[tri[3u * t + 1u]], &c = p[tri[3u * t + 2u]];
			return 0.5f * NkCsLong(NkCsCross(b - a, c - a));
		}

		void NkCsMaillage::Grille(float32 cellule, float32 yMin) {
			gcell = cellule;
			const uint32 nt = (uint32)(tri.Size() / 3u);
			// la boite des triangles retenus
			bool premier = true;
			NkCsV3 lo, hi;
			for (uint32 t = 0u; t < nt; ++t) {
				const NkCsV3 &a = p[tri[3u * t]], &b = p[tri[3u * t + 1u]], &c = p[tri[3u * t + 2u]];
				if (a.y < yMin && b.y < yMin && c.y < yMin)
					continue;
				const NkCsV3 s[3] = {a, b, c};
				for (const NkCsV3 &q : s) {
					if (premier) {
						lo = hi = q;
						premier = false;
					}
					lo = NkCsV3(q.x < lo.x ? q.x : lo.x, q.y < lo.y ? q.y : lo.y, q.z < lo.z ? q.z : lo.z);
					hi = NkCsV3(q.x > hi.x ? q.x : hi.x, q.y > hi.y ? q.y : hi.y, q.z > hi.z ? q.z : hi.z);
				}
			}
			const float32 marge = cellule;
			gmin = lo - NkCsV3(marge, marge, marge);
			gnx = (int32)((hi.x - lo.x + 2.f * marge) / cellule) + 1;
			gny = (int32)((hi.y - lo.y + 2.f * marge) / cellule) + 1;
			gnz = (int32)((hi.z - lo.z + 2.f * marge) / cellule) + 1;
			const uint32 nc = (uint32)(gnx * gny * gnz);
			NkVector<uint32> compte;
			compte.Resize(nc + 1u, 0u);
			// deux passes : compter, puis ranger (chaque triangle dans les cellules de sa boite)
			for (int32 passe = 0; passe < 2; ++passe) {
				if (passe == 1) {
					cellDebut.Clear();
					cellDebut.Resize(nc + 1u, 0u);
					for (uint32 c = 0u; c < nc; ++c)
						cellDebut[c + 1u] = cellDebut[c] + compte[c];
					cellTri.Clear();
					cellTri.Resize(cellDebut[nc], 0u);
					for (uint32 c = 0u; c < nc; ++c)
						compte[c] = 0u;
				}
				for (uint32 t = 0u; t < nt; ++t) {
					const NkCsV3 &a = p[tri[3u * t]], &b = p[tri[3u * t + 1u]], &c = p[tri[3u * t + 2u]];
					if (a.y < yMin && b.y < yMin && c.y < yMin)
						continue;
					const float32 x0 = a.x < b.x ? (a.x < c.x ? a.x : c.x) : (b.x < c.x ? b.x : c.x);
					const float32 y0 = a.y < b.y ? (a.y < c.y ? a.y : c.y) : (b.y < c.y ? b.y : c.y);
					const float32 z0 = a.z < b.z ? (a.z < c.z ? a.z : c.z) : (b.z < c.z ? b.z : c.z);
					const float32 x1 = a.x > b.x ? (a.x > c.x ? a.x : c.x) : (b.x > c.x ? b.x : c.x);
					const float32 y1 = a.y > b.y ? (a.y > c.y ? a.y : c.y) : (b.y > c.y ? b.y : c.y);
					const float32 z1 = a.z > b.z ? (a.z > c.z ? a.z : c.z) : (b.z > c.z ? b.z : c.z);
					const int32 i0 = Borne((int32)((x0 - gmin.x) / cellule), 0, gnx - 1);
					const int32 j0 = Borne((int32)((y0 - gmin.y) / cellule), 0, gny - 1);
					const int32 k0 = Borne((int32)((z0 - gmin.z) / cellule), 0, gnz - 1);
					const int32 i1 = Borne((int32)((x1 - gmin.x) / cellule), 0, gnx - 1);
					const int32 j1 = Borne((int32)((y1 - gmin.y) / cellule), 0, gny - 1);
					const int32 k1 = Borne((int32)((z1 - gmin.z) / cellule), 0, gnz - 1);
					for (int32 k = k0; k <= k1; ++k)
						for (int32 jj = j0; jj <= j1; ++jj)
							for (int32 i = i0; i <= i1; ++i) {
								const uint32 c = (uint32)((k * gny + jj) * gnx + i);
								if (passe == 1)
									cellTri[cellDebut[c] + compte[c]] = t;
								++compte[c];
							}
				}
			}
			tampon.Clear();
			tampon.Resize(nt, 0u);
			requete = 0u;
		}

		NkCsV3 NkCsPointTriangle(const NkCsV3 &q, const NkCsV3 &a, const NkCsV3 &b, const NkCsV3 &c, float32 &u,
								 float32 &v, float32 &w) {
			// Ericson 2005, § 5.1.5 : les regions de Voronoi des sommets, des aretes, puis l'interieur
			const NkCsV3 ab = b - a, ac = c - a, ap = q - a;
			const float32 d1 = NkCsDot(ab, ap), d2 = NkCsDot(ac, ap);
			if (d1 <= 0.f && d2 <= 0.f) {
				u = 1.f;
				v = 0.f;
				w = 0.f;
				return a;
			}
			const NkCsV3 bp = q - b;
			const float32 d3 = NkCsDot(ab, bp), d4 = NkCsDot(ac, bp);
			if (d3 >= 0.f && d4 <= d3) {
				u = 0.f;
				v = 1.f;
				w = 0.f;
				return b;
			}
			const float32 vc = d1 * d4 - d3 * d2;
			if (vc <= 0.f && d1 >= 0.f && d3 <= 0.f) {
				const float32 s = d1 / (d1 - d3);
				u = 1.f - s;
				v = s;
				w = 0.f;
				return a + ab * s;
			}
			const NkCsV3 cp = q - c;
			const float32 d5 = NkCsDot(ab, cp), d6 = NkCsDot(ac, cp);
			if (d6 >= 0.f && d5 <= d6) {
				u = 0.f;
				v = 0.f;
				w = 1.f;
				return c;
			}
			const float32 vb = d5 * d2 - d1 * d6;
			if (vb <= 0.f && d2 >= 0.f && d6 <= 0.f) {
				const float32 s = d2 / (d2 - d6);
				u = 1.f - s;
				v = 0.f;
				w = s;
				return a + ac * s;
			}
			const float32 va = d3 * d6 - d5 * d4;
			if (va <= 0.f && (d4 - d3) >= 0.f && (d5 - d6) >= 0.f) {
				const float32 s = (d4 - d3) / ((d4 - d3) + (d5 - d6));
				u = 0.f;
				v = 1.f - s;
				w = s;
				return b + (c - b) * s;
			}
			const float32 den = 1.f / (va + vb + vc);
			v = vb * den;
			w = vc * den;
			u = 1.f - v - w;
			return a + ab * v + ac * w;
		}

		NkCsProche NkCsMaillage::PlusProche(const NkCsV3 &q, float32 rayon) const {
			NkCsProche r;
			if (gcell <= 0.f)
				return r;
			const int32 i0 = (int32)((q.x - rayon - gmin.x) / gcell), i1 = (int32)((q.x + rayon - gmin.x) / gcell);
			const int32 j0 = (int32)((q.y - rayon - gmin.y) / gcell), j1 = (int32)((q.y + rayon - gmin.y) / gcell);
			const int32 k0 = (int32)((q.z - rayon - gmin.z) / gcell), k1 = (int32)((q.z + rayon - gmin.z) / gcell);
			if (i1 < 0 || j1 < 0 || k1 < 0 || i0 >= gnx || j0 >= gny || k0 >= gnz)
				return r;
			++requete;
			if (requete == 0u) { // le compteur a fait le tour : on remet le tampon a zero
				for (usize t = 0u; t < tampon.Size(); ++t)
					tampon[t] = 0u;
				requete = 1u;
			}
			float32 meilleur = rayon * rayon;
			float32 bu = 0.f, bv = 0.f, bw = 0.f;
			for (int32 k = Borne(k0, 0, gnz - 1); k <= Borne(k1, 0, gnz - 1); ++k)
				for (int32 j = Borne(j0, 0, gny - 1); j <= Borne(j1, 0, gny - 1); ++j)
					for (int32 i = Borne(i0, 0, gnx - 1); i <= Borne(i1, 0, gnx - 1); ++i) {
						const uint32 c = (uint32)((k * gny + j) * gnx + i);
						for (uint32 e = cellDebut[c]; e < cellDebut[c + 1u]; ++e) {
							const uint32 t = cellTri[e];
							if (tampon[t] == requete)
								continue;
							tampon[t] = requete;
							float32 u = 0.f, v = 0.f, w = 0.f;
							const NkCsV3 x =
								NkCsPointTriangle(q, p[tri[3u * t]], p[tri[3u * t + 1u]], p[tri[3u * t + 2u]], u, v, w);
							const NkCsV3 d = q - x;
							const float32 d2 = NkCsDot(d, d);
							if (d2 < meilleur) {
								meilleur = d2;
								r.trouve = true;
								r.point = x;
								r.triangle = t;
								bu = u;
								bv = v;
								bw = w;
							}
						}
					}
			if (!r.trouve)
				return r;
			const uint32 t = r.triangle;
			r.normale = NkCsNorme(n[tri[3u * t]] * bu + n[tri[3u * t + 1u]] * bv + n[tri[3u * t + 2u]] * bw);
			r.distance = math::NkSqrt(meilleur);
			r.signe = NkCsDot(q - r.point, r.normale) >= 0.f ? 1.f : -1.f;
			return r;
		}

	} // namespace studio
} // namespace nkentseu
