// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsModeleDetail.cpp
 * @brief Le detail des cheveux modelises (lot 4) : nattes en tubes et atlas des meches. La methode est dans l'en-tete.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCsCreateur/NkCsModeleDetail.h"

#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkFile.h"
#include "NKGeometry/NkGeoText.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace studio {

		namespace {

			constexpr float32 kPiD = 3.14159265358979f;
			constexpr uint32 kBacs = 24u; ///< bacs de distance d'une section (histogramme du rayon)

			bool EgalD(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// Le jeton suivant (blancs sautes) ; faux a la fin du texte.
			bool Jeton(const char *s, usize n, usize &i, char *tok, usize cap) {
				while (i < n && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n'))
					++i;
				if (i >= n)
					return false;
				usize k = 0u;
				while (i < n && s[i] != ' ' && s[i] != '\t' && s[i] != '\r' && s[i] != '\n') {
					if (k + 1u < cap)
						tok[k++] = s[i];
					++i;
				}
				tok[k] = 0;
				return true;
			}

			float32 LongueurLigne(const NkCsLignesNattes &ln, uint32 g) {
				float32 L = 0.f;
				for (uint32 k = ln.debut[g] + 1u; k < ln.debut[g + 1u]; ++k)
					L += NkCsLong(ln.p[k] - ln.p[k - 1u]);
				return L;
			}

			uint32 Sections(float32 L) {
				return (uint32)(L / kCsPasTube) + 2u;
			}

			/// Le point de la ligne g a l'abscisse s (metres), et la tangente du segment.
			NkCsV3 SurLigne(const NkCsLignesNattes &ln, uint32 g, float32 s, NkCsV3 &t) {
				const uint32 a = ln.debut[g], b = ln.debut[g + 1u];
				t = NkCsV3(0.f, -1.f, 0.f);
				if (b < a + 2u)
					return ln.p[a];
				float32 acc = 0.f;
				for (uint32 k = a + 1u; k < b; ++k) {
					const NkCsV3 d = ln.p[k] - ln.p[k - 1u];
					const float32 l = NkCsLong(d);
					if (acc + l >= s || k + 1u == b) {
						t = NkCsNorme(d, t);
						const float32 u = l > 0.f ? (s - acc) / l : 0.f;
						return ln.p[k - 1u] + d * (u < 0.f ? 0.f : (u > 1.f ? 1.f : u));
					}
					acc += l;
				}
				return ln.p[b - 1u];
			}

			NkCsV3 MinV(const NkCsV3 &a, const NkCsV3 &b) {
				return NkCsV3(a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z);
			}

			NkCsV3 MaxV(const NkCsV3 &a, const NkCsV3 &b) {
				return NkCsV3(a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z);
			}

			/// Une grille de cases (cote c) et ses listes compactes d'indices.
			struct Grille {
					NkCsV3 o;
					float32 c = 0.01f;
					int32 nx = 0, ny = 0, nz = 0;
					NkVector<uint32> debut, liste;

					usize Case(int32 i, int32 j, int32 k) const {
						return ((usize)k * ny + j) * nx + i;
					}

					bool Indices(const NkCsV3 &q, int32 &i, int32 &j, int32 &k) const {
						const NkCsV3 r = (q - o) * (1.f / c);
						i = (int32)math::NkFloor(r.x);
						j = (int32)math::NkFloor(r.y);
						k = (int32)math::NkFloor(r.z);
						return i >= 0 && j >= 0 && k >= 0 && i < nx && j < ny && k < nz;
					}
			};

			/// Les sommets dans une grille de 1 cm.
			void GrilleSommets(const NkVector<NkCsV3> &v, Grille &g) {
				NkCsV3 bmin(3.4e38f, 3.4e38f, 3.4e38f), bmax(-3.4e38f, -3.4e38f, -3.4e38f);
				for (usize i = 0u; i < v.Size(); ++i) {
					bmin = MinV(bmin, v[i]);
					bmax = MaxV(bmax, v[i]);
				}
				g.c = 0.01f;
				g.o = bmin - NkCsV3(g.c, g.c, g.c);
				g.nx = (int32)((bmax.x - g.o.x) / g.c) + 2;
				g.ny = (int32)((bmax.y - g.o.y) / g.c) + 2;
				g.nz = (int32)((bmax.z - g.o.z) / g.c) + 2;
				g.debut.Clear();
				g.debut.Resize((usize)g.nx * g.ny * g.nz + 1u, 0u);
				int32 i, j, k;
				for (usize s = 0u; s < v.Size(); ++s)
					if (g.Indices(v[s], i, j, k))
						g.debut[g.Case(i, j, k) + 1u]++;
				for (usize c = 1u; c < g.debut.Size(); ++c)
					g.debut[c] += g.debut[c - 1u];
				g.liste.Clear();
				g.liste.Resize(g.debut[g.debut.Size() - 1u], 0u);
				NkVector<uint32> pos = g.debut;
				for (usize s = 0u; s < v.Size(); ++s)
					if (g.Indices(v[s], i, j, k))
						g.liste[pos[g.Case(i, j, k)]++] = (uint32)s;
			}

			/// Le point du triangle (a, b, c) le plus proche de q (en barycentriques bornees).
			void PlusProcheTriangle(const NkCsV3 &q, const NkCsV3 &a, const NkCsV3 &b, const NkCsV3 &c, float32 w[3]) {
				const NkCsV3 ab = b - a, ac = c - a, aq = q - a;
				const float32 d00 = NkCsDot(ab, ab), d01 = NkCsDot(ab, ac), d11 = NkCsDot(ac, ac);
				const float32 d20 = NkCsDot(aq, ab), d21 = NkCsDot(aq, ac);
				const float32 den = d00 * d11 - d01 * d01;
				float32 v = 0.f, u = 0.f;
				if (den > 1e-20f) {
					v = (d11 * d20 - d01 * d21) / den;
					u = (d00 * d21 - d01 * d20) / den;
				}
				v = v < 0.f ? 0.f : v;
				u = u < 0.f ? 0.f : u;
				if (u + v > 1.f) {
					const float32 s = u + v;
					u /= s;
					v /= s;
				}
				w[0] = 1.f - u - v;
				w[1] = v;
				w[2] = u;
			}

			/// Lineaire vers sRGB sur 8 bits.
			uint8 VersSrgb(float32 c) {
				c = c < 0.f ? 0.f : (c > 1.f ? 1.f : c);
				const float32 s = c <= 0.0031308f ? 12.92f * c : 1.055f * math::NkPow(c, 1.f / 2.4f) - 0.055f;
				return (uint8)(s * 255.f + 0.5f);
			}

		} // namespace

		bool NkCsLireLignesNattes(const char *chemin, NkCsLignesNattes &ln) {
			NkFile fe(chemin, NkFileMode::NK_FileMode_Read_Binary);
			if (!fe.IsOpen())
				return false;
			NkString t = fe.ReadAll();
			fe.Close();
			const char *s = t.Data();
			const usize n = t.Length();
			usize i = 0u;
			char tok[64];
			ln.largeur.Clear();
			ln.debut.Clear();
			ln.p.Clear();
			ln.debut.PushBack(0u);
			while (Jeton(s, n, i, tok, sizeof(tok))) {
				if (!EgalD(tok, "natte"))
					continue;
				// natte g largeur L pas P ligne M collee C
				char k[9][64];
				for (uint32 q = 0u; q < 9u; ++q)
					if (!Jeton(s, n, i, k[q], sizeof(k[q])))
						return false;
				float64 larg = 0.0, m = 0.0;
				if (!EgalD(k[1], "largeur") || !EgalD(k[5], "ligne") || !geometry::text::Real(k[2], larg) ||
					!geometry::text::Real(k[6], m) || m < 0.0)
					return false;
				const uint32 M = (uint32)m;
				for (uint32 q = 0u; q < M; ++q) {
					float64 x[3] = {0.0, 0.0, 0.0};
					for (uint32 e = 0u; e < 3u; ++e)
						if (!Jeton(s, n, i, tok, sizeof(tok)) || !geometry::text::Real(tok, x[e]))
							return false;
					ln.p.PushBack(NkCsV3((float32)x[0], (float32)x[1], (float32)x[2]));
				}
				ln.largeur.PushBack((float32)larg);
				ln.debut.PushBack((uint32)ln.p.Size());
			}
			return ln.largeur.Size() > 0u;
		}

		uint32 NkCsTrianglesTubes(const NkCsLignesNattes &ln) {
			uint32 t = 0u;
			for (uint32 g = 0u; g < (uint32)ln.largeur.Size(); ++g)
				t += (Sections(LongueurLigne(ln, g)) - 1u) * kCsCotesTube * 2u + 2u * kCsCotesTube;
			return t;
		}

		void NkCsTuberNattes(const NkCsMechesLues &ml, const NkCsLignesNattes &ln, NkVector<uint8> &masque,
							 NkCsTubes &tb) {
			const uint32 nl = (uint32)ln.largeur.Size();
			masque.Clear();
			masque.Resize(ml.p, 0u);
			// les segments : leur ligne et l'abscisse de leur debut
			NkVector<uint32> ligneDe;
			NkVector<float32> s0, longueur;
			ligneDe.Resize(ln.p.Size(), 0xFFFFFFFFu);
			s0.Resize(ln.p.Size(), 0.f);
			longueur.Resize(nl, 0.f);
			NkCsV3 bmin(3.4e38f, 3.4e38f, 3.4e38f), bmax(-3.4e38f, -3.4e38f, -3.4e38f);
			float32 lmax = 0.f;
			for (uint32 g = 0u; g < nl; ++g) {
				float32 acc = 0.f;
				for (uint32 k = ln.debut[g]; k + 1u < ln.debut[g + 1u]; ++k) {
					ligneDe[k] = g;
					s0[k] = acc;
					acc += NkCsLong(ln.p[k + 1u] - ln.p[k]);
					bmin = MinV(bmin, MinV(ln.p[k], ln.p[k + 1u]));
					bmax = MaxV(bmax, MaxV(ln.p[k], ln.p[k + 1u]));
				}
				longueur[g] = acc;
				lmax = ln.largeur[g] > lmax ? ln.largeur[g] : lmax;
			}
			if (bmin.x > bmax.x)
				return;
			// la grille des segments : cases de 2 cm, chaque segment dans les cases de sa boite elargie de 0,75 largeur
			const float32 marge = 0.75f * lmax;
			Grille gs;
			gs.c = 0.02f;
			gs.o = bmin - NkCsV3(marge + gs.c, marge + gs.c, marge + gs.c);
			gs.nx = (int32)((bmax.x + marge - gs.o.x) / gs.c) + 2;
			gs.ny = (int32)((bmax.y + marge - gs.o.y) / gs.c) + 2;
			gs.nz = (int32)((bmax.z + marge - gs.o.z) / gs.c) + 2;
			gs.debut.Resize((usize)gs.nx * gs.ny * gs.nz + 1u, 0u);
			NkVector<uint32> pos;
			for (uint32 passe = 0u; passe < 2u; ++passe) {
				for (uint32 k = 0u; k < (uint32)ln.p.Size(); ++k) {
					if (ligneDe[k] == 0xFFFFFFFFu)
						continue;
					int32 i0, j0, k0, i1, j1, k1;
					gs.Indices(MinV(ln.p[k], ln.p[k + 1u]) - NkCsV3(marge, marge, marge), i0, j0, k0);
					gs.Indices(MaxV(ln.p[k], ln.p[k + 1u]) + NkCsV3(marge, marge, marge), i1, j1, k1);
					for (int32 c = k0; c <= k1; ++c)
						for (int32 b = j0; b <= j1; ++b)
							for (int32 a = i0; a <= i1; ++a) {
								const usize ca = gs.Case(a, b, c);
								if (passe == 0u)
									gs.debut[ca + 1u]++;
								else
									gs.liste[pos[ca]++] = k;
							}
				}
				if (passe == 0u) {
					for (usize c = 1u; c < gs.debut.Size(); ++c)
						gs.debut[c] += gs.debut[c - 1u];
					gs.liste.Resize(gs.debut[gs.debut.Size() - 1u], 0u);
					pos = gs.debut;
				}
			}
			// chaque point de meche : le segment le plus proche ; marque s'il est dans la natte, et compte dans sa
			// section
			NkVector<uint32> premiere;
			premiere.Resize(nl + 1u, 0u);
			for (uint32 g = 0u; g < nl; ++g)
				premiere[g + 1u] = premiere[g] + Sections(longueur[g]);
			NkVector<uint32> histo;
			histo.Resize((usize)premiere[nl] * kBacs, 0u);
			for (uint32 p = 0u; p < ml.p; ++p) {
				const NkCsV3 q(ml.pts[3u * (usize)p], ml.pts[3u * (usize)p + 1u], ml.pts[3u * (usize)p + 2u]);
				int32 i, j, k;
				if (!gs.Indices(q, i, j, k))
					continue;
				const usize ca = gs.Case(i, j, k);
				float32 meilleur = 3.4e38f, tm = 0.f;
				uint32 km = 0xFFFFFFFFu;
				for (uint32 e = gs.debut[ca]; e < gs.debut[ca + 1u]; ++e) {
					const uint32 s = gs.liste[e];
					const NkCsV3 ab = ln.p[s + 1u] - ln.p[s];
					const float32 l2 = NkCsDot(ab, ab);
					float32 t = l2 > 0.f ? NkCsDot(q - ln.p[s], ab) / l2 : 0.f;
					t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
					const float32 d = NkCsLong(q - (ln.p[s] + ab * t));
					if (d < meilleur) {
						meilleur = d;
						km = s;
						tm = t;
					}
				}
				if (km == 0xFFFFFFFFu)
					continue;
				const uint32 g = ligneDe[km];
				const float32 lim = 0.75f * ln.largeur[g];
				if (meilleur > lim)
					continue;
				masque[p] = 1u;
				const float32 L = longueur[g] > 1e-6f ? longueur[g] : 1e-6f;
				const uint32 ns = Sections(longueur[g]);
				const float32 s = s0[km] + tm * NkCsLong(ln.p[km + 1u] - ln.p[km]);
				uint32 js = (uint32)(s / L * (float32)(ns - 1u) + 0.5f);
				js = js > ns - 1u ? ns - 1u : js;
				uint32 bac = (uint32)(meilleur / lim * (float32)kBacs);
				bac = bac > kBacs - 1u ? kBacs - 1u : bac;
				histo[((usize)premiere[g] + js) * kBacs + bac]++;
			}
			// les tubes
			// (26/12, planche modele7 : les nattes en blocs empiles) les bandes d'uv rangees en K rangees : une natte
			// avait 0,5/nl de large (8 texels autour pour 60 nattes) et toute la hauteur (0,5 mm par texel le long) ;
			// K egalise le texel autour et le long : K^2 = (0,98 nl C) / (0,5 L), C le tour du tube (2 pi 0,4 largeur),
			// L la longueur moyenne. Ligne d'avant : w = 0,5 / nl, v sur toute la hauteur.
			float32 Lmoy = 0.f, largMoy = 0.f;
			for (uint32 g = 0u; g < nl; ++g) {
				Lmoy += longueur[g] / (float32)nl;
				largMoy += ln.largeur[g] / (float32)nl;
			}
			const float32 kReel = math::NkSqrt(0.98f * (float32)nl * 2.f * kPiD * 0.4f * largMoy /
											   (0.5f * (Lmoy > 1e-3f ? Lmoy : 1e-3f)));
			uint32 rangees = (uint32)(kReel + 0.5f);
			rangees = rangees < 1u ? 1u : (rangees > nl ? (nl > 0u ? nl : 1u) : rangees);
			const uint32 colonnes = nl > 0u ? (nl + rangees - 1u) / rangees : 1u;
			const float32 w = 0.5f / (float32)colonnes;
			const float32 hv = 1.f / (float32)rangees;
			NkVector<float32> r, r2;
			for (uint32 g = 0u; g < nl; ++g) {
				const uint32 ns = Sections(longueur[g]);
				const float32 L = longueur[g], larg = ln.largeur[g];
				r.Clear();
				r.Resize(ns, 0.f);
				for (uint32 j = 0u; j < ns; ++j) {
					const uint32 *h = histo.Data() + ((usize)premiere[g] + j) * kBacs;
					uint32 total = 0u;
					for (uint32 b = 0u; b < kBacs; ++b)
						total += h[b];
					// (26/12, decision du coordinateur) RETOUR au rayon du bac de 90 %, sommets a r, borne a [0,25 ;
					// 0,7] largeur. Essai abandonne : 98 % des points et le polygone circonscrit (sommets a r / cos(pi
					// / cotes)) fermaient les fentes d'un pixel entre nattes (H13 a des pendantes de 0,018-0,029 a
					// 0,004-0,006), mais des tubes plus gros, coupes de biais aux courbes, depassaient une largeur :
					// H15 tombait de 0,985 et 0,917 a 0,888 et 0,708 (banc_modele9), et encore 0,893 et 0,8125 bornes a
					// 0,55 largeur (banc_modele10). Lignes de l'essai : seuil 0,98 ; rj = ... / NkCos(kPiD /
					// kCsCotesTube) ; borne haute 0,55 largeur.
					float32 rj = 0.45f * larg;
					if (total >= 6u) {
						uint32 cumul = 0u, b = 0u;
						while (b < kBacs - 1u && (float32)(cumul + h[b]) < 0.9f * (float32)total)
							cumul += h[b++];
						rj = (float32)(b + 1u) / (float32)kBacs * 0.75f * larg;
					}
					r[j] = rj < 0.25f * larg ? 0.25f * larg : (rj > 0.7f * larg ? 0.7f * larg : rj);
				}
				for (uint32 tour = 0u; tour < 2u; ++tour) {
					r2 = r;
					for (uint32 j = 1u; j + 1u < ns; ++j)
						r[j] = 0.25f * r2[j - 1u] + 0.5f * r2[j] + 0.25f * r2[j + 1u];
				}
				NkCsV3 t;
				const NkCsV3 c0 = SurLigne(ln, g, 0.f, t);
				const NkCsV3 t0 = t;
				const NkCsV3 haut = (t.y < 0.9f && t.y > -0.9f) ? NkCsV3(0.f, 1.f, 0.f) : NkCsV3(1.f, 0.f, 0.f);
				NkCsV3 nrm = NkCsNorme(NkCsCross(t, haut), NkCsV3(1.f, 0.f, 0.f));
				const uint32 base = (uint32)tb.v.Size();
				const float32 u0 = 0.5f + w * (float32)(g % colonnes);
				const float32 v0 = hv * (float32)(g / colonnes);
				const uint32 anneau = kCsCotesTube + 1u;
				for (uint32 j = 0u; j < ns; ++j) {
					const float32 s = L * (float32)j / (float32)(ns - 1u);
					const NkCsV3 c = SurLigne(ln, g, s, t);
					// le repere transporte : la normale precedente, privee de sa part le long de la tangente
					nrm = NkCsNorme(nrm - t * NkCsDot(nrm, t), nrm);
					const NkCsV3 bi = NkCsCross(t, nrm);
					for (uint32 q = 0u; q < anneau; ++q) {
						const float32 a = 2.f * kPiD * (float32)(q % kCsCotesTube) / (float32)kCsCotesTube;
						const NkCsV3 d = nrm * math::NkCos(a) + bi * math::NkSin(a);
						tb.v.PushBack(c + d * r[j]);
						tb.n.PushBack(d);
						tb.t.PushBack(t);
						tb.uv.PushBack(u0 + w * (0.05f + 0.9f * (float32)q / (float32)kCsCotesTube));
						tb.uv.PushBack(v0 + hv * (0.01f + 0.98f * (float32)j / (float32)(ns - 1u)));
					}
					if (j + 1u < ns)
						for (uint32 q = 0u; q < kCsCotesTube; ++q) {
							const uint32 a = base + j * anneau + q, b = a + 1u, cc = a + anneau, d = cc + 1u;
							tb.tri.PushBack(a);
							tb.tri.PushBack(cc);
							tb.tri.PushBack(b);
							tb.tri.PushBack(b);
							tb.tri.PushBack(cc);
							tb.tri.PushBack(d);
						}
				}
				// les deux bouts fermes en eventail
				NkCsV3 t1;
				const NkCsV3 c1 = SurLigne(ln, g, L, t1);
				for (uint32 bout = 0u; bout < 2u; ++bout) {
					const uint32 centre = (uint32)tb.v.Size();
					tb.v.PushBack(bout == 0u ? c0 : c1);
					tb.n.PushBack(bout == 0u ? NkCsV3(0.f, 0.f, 0.f) - t0 : t1);
					tb.t.PushBack(bout == 0u ? t0 : t1);
					tb.uv.PushBack(u0 + 0.5f * w);
					tb.uv.PushBack(v0 + hv * (bout == 0u ? 0.005f : 0.995f));
					const uint32 a0 = base + (bout == 0u ? 0u : (ns - 1u) * anneau);
					for (uint32 q = 0u; q < kCsCotesTube; ++q) {
						tb.tri.PushBack(centre);
						tb.tri.PushBack(bout == 0u ? a0 + q + 1u : a0 + q);
						tb.tri.PushBack(bout == 0u ? a0 + q : a0 + q + 1u);
					}
				}
			}
		}

		void NkCsCuireAtlas(const NkCsMechesLues &ml, const NkVector<NkCsV3> &v, const NkVector<uint32> &tri,
							const NkVector<float32> &uv, uint32 A, NkVector<uint8> &rgb, NkVector<uint8> *dir,
							const NkVector<uint8> *garder, NkVector<uint8> *alpha, bool lisserDirections,
							bool couvertureTexel, float32 fenetreMonde, const NkVector<uint8> *triExclus) {
			rgb.Clear();
			rgb.Resize((usize)A * A * 3u, 0u);
			if (dir) {
				dir->Clear();
				dir->Resize((usize)A * A * 3u, 128u);
			}
			if (v.Size() == 0u || uv.Size() != 2u * v.Size() || A == 0u)
				return;
			Grille gv;
			GrilleSommets(v, gv);
			// (26/12, voile1 : la couverture du voile presque nulle) la recherche du sommet le plus proche couvre 1,5
			// arete moyenne (au moins 2 cm) : le voile, sur une grille 1,5 fois plus lache, a des sommets a pres de 2
			// cm, et ses meches sont a quelques centimetres de lui ; avant : les 3 x 3 x 3 cases de 1 cm
			float32 areteMoy = 0.f;
			for (usize t = 0u; t + 2u < tri.Size(); t += 3u)
				areteMoy += NkCsLong(v[tri[t + 1u]] - v[tri[t]]) / (float32)(tri.Size() / 3u);
			const float32 portee = 1.5f * areteMoy > 0.02f ? 1.5f * areteMoy : 0.02f;
			const int32 rc = (int32)math::NkCeil(portee / gv.c);
			// les triangles de chaque sommet
			NkVector<uint32> debutT, listeT;
			debutT.Resize(v.Size() + 1u, 0u);
			for (usize t = 0u; t < tri.Size(); ++t)
				debutT[tri[t] + 1u]++;
			for (usize s = 1u; s < debutT.Size(); ++s)
				debutT[s] += debutT[s - 1u];
			listeT.Resize(debutT[v.Size()], 0u);
			{
				NkVector<uint32> pos = debutT;
				for (usize t = 0u; t < tri.Size(); ++t)
					listeT[pos[tri[t]]++] = (uint32)(t / 3u);
			}
			// (26/12 vers 03h30, planche modele8 : les ondulees en marbrures) la direction d'un texel n'est plus celle
			// de la seule meche la plus en dehors (des plaques nettes, d'une meche a l'autre) mais la moyenne des
			// traits qui y passent, ponderee par exp(hauteur / 3 mm) : la couche du dessus domine, sans saut. Avant :
			// la meche de plus grande hauteur, tableau « haut ».
			NkVector<float32> somme, poids, poidsDir;
			NkVector<NkCsV3> sommeDir;
			somme.Resize((usize)A * A * 3u, 0.f);
			poids.Resize((usize)A * A, 0.f);
			if (dir) {
				poidsDir.Resize((usize)A * A, 0.f);
				sommeDir.Resize((usize)A * A, NkCsV3(0.f, 0.f, 0.f));
			}
			float32 moy[3] = {0.f, 0.f, 0.f};
			for (uint32 i = 0u; i < ml.n; ++i)
				for (uint32 q = 0u; q < 3u; ++q)
					moy[q] += ml.attr[4u * (usize)i + 1u + q] / (float32)(ml.n > 0u ? ml.n : 1u);
			// (27/12 01h00, la « coque de verre » : la couverture du voile surestimee) la couverture se cuit maintenant
			// en AIRE : chaque trait depose sa longueur dans le monde (entre ses deux points ramenes sur la coque) x
			// l'epaisseur moyenne de la meche, repartie sur ses echantillons, divisee par l'aire dans le monde d'un
			// texel du triangle ou il tombe. Avant : un echantillon par texel traverse valait « epaisseur x cote MOYEN
			// du texel » ; or les texels de la calotte sont tres allonges (crepue : ~2,3 mm en u, ~0,3 mm en v) : un
			// trait le long de v (les meridiens, le cas des meches) etait compte environ 2,8 fois, un trait le long de
			// u 2,8 fois trop peu. La contre-epreuve « couverture_texel » garde l'ancien compte.
			const bool couvAire = alpha != nullptr && !couvertureTexel;
			NkVector<float32> couv;
			float32 epaisseurCouv = 0.f;
			if (couvAire) {
				couv.Resize((usize)A * A, 0.f);
				for (uint32 i = 0u; i < ml.n; ++i)
					epaisseurCouv += ml.attr[4u * (usize)i] / (float32)(ml.n > 0u ? ml.n : 1u);
				epaisseurCouv *= 0.7f; // la meche s'effile (comme l'ancien calcul, plus bas)
			}
			for (uint32 i = 0u; i < ml.n; ++i) {
				// une meche : sa couleur, plus ou moins claire d'une meche a l'autre (comme les reflets des meches)
				uint32 hs = (i + 1u) * 2654435761u;
				hs ^= hs >> 16;
				const float32 eclat = 0.75f + 0.5f * (float32)(hs & 0xFFFFu) / 65535.f;
				bool avant = false;
				float32 pu = 0.f, pv = 0.f, pDehors = 0.f;
				NkCsV3 pq(0.f, 0.f, 0.f);
				NkCsV3 ppt(0.f, 0.f, 0.f); // (27/12 01h00) le point precedent ramene sur la coque
				const uint32 n = ml.nb[i];
				for (uint32 k = 0u; k < n; ++k) {
					const usize p = (usize)ml.debut[i] + k;
					// (26/12) un point non garde coupe le trait (le voile ne cuit que les meches hors de la forme)
					if (garder && (*garder)[p] == 0u) {
						avant = false;
						continue;
					}
					const NkCsV3 q(ml.pts[3u * p], ml.pts[3u * p + 1u], ml.pts[3u * p + 2u]);
					// le sommet le plus proche (cases voisines)
					int32 ci, cj, ck;
					// (26/12 vers 20h05, essais6 : apres la fusion de la couture, une bande de 7 texels sans trait le
					// long de la couture) le sommet de couture et son jumeau dedouble ont la meme position : le premier
					// trouve gagnait, et ses seuls triangles (d'un cote) recevaient, bornes a leur bord, des points qui
					// sont au-dessus des triangles de l'autre cote. Le jumeau (meme distance) est garde et ses
					// triangles cherches aussi.
					uint32 sm = 0xFFFFFFFFu, smJumeau = 0xFFFFFFFFu;
					float32 dm = 3.4e38f;
					if (gv.Indices(q, ci, cj, ck))
						for (int32 dc = -rc; dc <= rc; ++dc)
							for (int32 db = -rc; db <= rc; ++db)
								for (int32 da = -rc; da <= rc; ++da) {
									const int32 x = ci + da, y = cj + db, z = ck + dc;
									if (x < 0 || y < 0 || z < 0 || x >= gv.nx || y >= gv.ny || z >= gv.nz)
										continue;
									const usize ca = gv.Case(x, y, z);
									for (uint32 e = gv.debut[ca]; e < gv.debut[ca + 1u]; ++e) {
										const NkCsV3 d = v[gv.liste[e]] - q;
										const float32 d2 = NkCsDot(d, d);
										if (d2 < dm) {
											dm = d2;
											sm = gv.liste[e];
											smJumeau = 0xFFFFFFFFu;
										} else if (d2 == dm && gv.liste[e] != sm)
											smJumeau = gv.liste[e];
									}
								}
					if (sm == 0xFFFFFFFFu) {
						avant = false;
						continue;
					}
					// le triangle le plus proche parmi ceux du sommet (et de son jumeau de couture). Boucle d'avant :
					//   for (uint32 e = debutT[sm]; e < debutT[sm + 1u]; ++e) {
					float32 meilleur = 3.4e38f, cu = 0.f, cv = 0.f, dehors = 0.f;
					// (27/12 01h00) le point ramene sur la coque et l'aire dans le monde d'un texel de son triangle
					NkCsV3 ptMeilleur(0.f, 0.f, 0.f);
					float32 aireTexel = 0.f;
					uint32 tMeilleur = 0xFFFFFFFFu; // (27/12, triExclus) le triangle retenu
					const uint32 nbSm = debutT[sm + 1u] - debutT[sm];
					const uint32 nbJ = smJumeau != 0xFFFFFFFFu ? debutT[smJumeau + 1u] - debutT[smJumeau] : 0u;
					for (uint32 ie = 0u; ie < nbSm + nbJ; ++ie) {
						const uint32 e = ie < nbSm ? debutT[sm] + ie : debutT[smJumeau] + (ie - nbSm);
						const uint32 t = listeT[e];
						const uint32 a = tri[3u * t], b = tri[3u * t + 1u], c = tri[3u * t + 2u];
						float32 wb[3];
						PlusProcheTriangle(q, v[a], v[b], v[c], wb);
						const NkCsV3 pt = v[a] * wb[0] + v[b] * wb[1] + v[c] * wb[2];
						const float32 d = NkCsLong(pt - q);
						if (d < meilleur) {
							meilleur = d;
							tMeilleur = t;
							cu = uv[2u * a] * wb[0] + uv[2u * b] * wb[1] + uv[2u * c] * wb[2];
							cv = uv[2u * a + 1u] * wb[0] + uv[2u * b + 1u] * wb[1] + uv[2u * c + 1u] * wb[2];
							// (25/12) la hauteur du point au-dessus du triangle (le long de sa normale) : la carte des
							// directions garde la meche la plus en dehors, celle qu'on voit
							const NkCsV3 nt = NkCsNorme(NkCsCross(v[b] - v[a], v[c] - v[a]), NkCsV3(0.f, 0.f, 0.f));
							dehors = NkCsDot(q - pt, nt);
							if (couvAire) { // (27/12 01h00) l'aire d'un texel de ce triangle, dans le monde
								ptMeilleur = pt;
								const float32 am = 0.5f * NkCsLong(NkCsCross(v[b] - v[a], v[c] - v[a]));
								const float32 ux = uv[2u * b] - uv[2u * a], uy = uv[2u * b + 1u] - uv[2u * a + 1u];
								const float32 wx = uv[2u * c] - uv[2u * a], wy = uv[2u * c + 1u] - uv[2u * a + 1u];
								float32 au = 0.5f * (ux * wy - uy * wx);
								au = au < 0.f ? -au : au;
								aireTexel = au > 1e-12f ? am / (au * (float32)A * (float32)A) : 0.f;
							}
						}
					}
					if (meilleur >= 3.4e38f) {
						avant = false;
						continue;
					}
					// (27/12, la crepue : sa nappe interieure, tournee vers le cuir, a les memes uv que la nappe
					// exterieure) le trait d'un point dont le triangle le plus proche est exclu ne cuit pas de
					// direction ; sa couleur et sa couverture comptent (la colonne de cheveux au-dessus du texel).
					// Essai 1 (e n1 : le point n'etait pas cuit du tout, la couverture tombait, la coque devenait
					// marbree de veines claires) :
					//   if (triExclus && tMeilleur < triExclus->Size() && (*triExclus)[tMeilleur] != 0u) {
					//       avant = false;
					//       continue;
					//   }
					const bool exclu = triExclus && tMeilleur < triExclus->Size() && (*triExclus)[tMeilleur] != 0u;
					const bool memeZone = (cu >= 0.5f) == (pu >= 0.5f);
					// (26/12 vers 19h50, planche_essai5 : pointilles sur la raie de la raide, plaque claire au bas du
					// dos de la bouclee, la ou passe la couture de la coque) un trait qui franchit la couture du dos
					// (saut de u d'environ kCsUEtendue dans la coque) n'etait pas cuit : son point du debut de la coque
					// est decale de
					// + kCsUEtendue (le meme azimut, la ou sont les sommets dedoubles de la couture), le trait est
					// peint la, et la fusion des deux cotes de la couture (plus bas) le recopie de l'autre. Ligne
					// d'avant :
					//   const float32 du = cu - pu, dv = cv - pv;
					float32 puTrait = pu, cuTrait = cu;
					if (memeZone && cu < 0.5f) {
						if (cu - pu < -0.5f * kCsUEtendue)
							cuTrait = cu + kCsUEtendue;
						else if (cu - pu > 0.5f * kCsUEtendue)
							puTrait = pu + kCsUEtendue;
					}
					const float32 du = cuTrait - puTrait, dv = cv - pv;
					// la direction du trait, dans le sens racine vers pointe des cheveux qui tombent (d.y <= 0)
					NkCsV3 sens = NkCsNorme(q - pq, NkCsV3(0.f, 0.f, 0.f));
					if (sens.y > 0.f || (sens.y == 0.f && sens.x < 0.f))
						sens = sens * -1.f;
					const float32 dehorsTrait = dehors > pDehors ? dehors : pDehors;
					if (avant && memeZone && du < 0.02f && du > -0.02f && dv < 0.05f && dv > -0.05f) {
						const float32 teinte = eclat * (0.8f + 0.4f * (float32)k / (float32)(n > 1u ? n - 1u : 1u));
						const float32 x0 = puTrait * (float32)A, y0 = pv * (float32)A;
						const float32 dx = du * (float32)A, dy = dv * (float32)A;
						const float32 adx = dx < 0.f ? -dx : dx, ady = dy < 0.f ? -dy : dy;
						uint32 pas = (uint32)(adx > ady ? adx : ady) + 1u;
						pas = pas > 64u ? 64u : pas;
						// (27/12 01h00) la couverture d'un echantillon : sa part de la longueur du trait sur la coque x
						// l'epaisseur, sur l'aire d'un texel dans le monde
						const float32 couvEch =
							couvAire && aireTexel > 0.f
								? NkCsLong(ptMeilleur - ppt) / (float32)(pas + 1u) * epaisseurCouv / aireTexel
								: 0.f;
						for (uint32 s = 0u; s <= pas; ++s) {
							const float32 f = (float32)s / (float32)pas;
							const int32 x = (int32)(x0 + dx * f), y = (int32)(y0 + dy * f);
							if (x < 0 || y < 0 || x >= (int32)A || y >= (int32)A)
								continue;
							const usize ix = (usize)y * A + (usize)x;
							if (couvAire)
								couv[ix] += couvEch;
							for (uint32 c = 0u; c < 3u; ++c)
								somme[3u * ix + c] += ml.attr[4u * (usize)i + 1u + c] * teinte;
							poids[ix] += 1.f;
							// (27/12, triExclus) ligne d'avant : if (dir) {
							if (dir && !exclu) {
								const float32 e = dehorsTrait / 0.003f;
								const float32 pd = math::NkExp(e < -30.f ? -30.f : (e > 30.f ? 30.f : e));
								sommeDir[ix] += (NkCsDot(sens, sommeDir[ix]) < 0.f ? sens * -1.f : sens) * pd;
								poidsDir[ix] += pd;
							}
						}
					}
					avant = true;
					pu = cu;
					pv = cv;
					pq = q;
					ppt = ptMeilleur; // (27/12 01h00)
					pDehors = dehors;
				}
			}
			// (25/12 vers 23h10, planche modele6 : la forme scintille, texel par texel) la carte des directions lissee
			// : chaque direction devient la moyenne de ses voisines dans 5 x 5 texels (alignees sur elle, le sens des
			// cheveux n'ayant pas de signe pour le reflet), puis les texels sans meche prennent celle de leurs voisins,
			// quatre passes au plus ; les touffes (plusieurs millimetres) restent, le bruit d'un texel a l'autre part
			// (26/12 vers 03h30, planche modele8 : la couture du dos reste visible) les sommets dedoubles de la couture
			// ont u + kCsUEtendue : leurs texels sont les memes que ceux du debut de la coque ; ce que la cuisson n'a
			// peint que d'un cote est recopie de l'autre (couleur et directions)
			// (26/12 vers 19h50, planche_essai5 : la couture restait visible avec l'opacite de la forme) chaque trait
			// n'est peint que d'un cote (celui du triangle le plus proche de son point) : la ou les deux cotes en ont
			// recu, aucun n'avait tout. Les deux cotes sont maintenant FUSIONNES : chaque texel de la bande dedoublee
			// (u dans [0 ; 0,5 - kCsUEtendue[, et son jumeau a + kCsUEtendue) recoit la somme des deux (couleur, poids,
			// directions alignees), ce qui sert ensuite a la couverture et au lissage des directions. Code d'avant
			// (recopie d'un cote vers l'autre, seulement si un cote etait vide) :
			//   const int32 xa = (int32)((kCsUCoque0 + kCsUEtendue) * (float32)A), xb = (int32)(0.5f * (float32)A);
			//   for (int32 y = 0; y < cA0; ++y)
			//       for (int32 x = xa; x < xb; ++x) {
			//           const int32 xs = x - decal;
			//           if (xs < 0) continue;
			//           const usize id = (usize)y * A + (usize)x, is = (usize)y * A + (usize)xs;
			//           const bool vd = poids[id] > 0.f, vs = poids[is] > 0.f;
			//           if (vd != vs) {
			//               const usize de = vs ? is : id, vers = vs ? id : is;
			//               for (uint32 c = 0u; c < 3u; ++c) somme[3u * vers + c] = somme[3u * de + c];
			//               poids[vers] = poids[de];
			//               if (dir) { sommeDir[vers] = sommeDir[de]; poidsDir[vers] = poidsDir[de]; }
			//           }
			//       }
			{
				const int32 cA0 = (int32)A;
				const int32 decal = (int32)(kCsUEtendue * (float32)A + 0.5f);
				const int32 xb = (int32)(0.5f * (float32)A);
				for (int32 y = 0; y < cA0; ++y)
					for (int32 xs = 0; xs + decal < xb; ++xs) {
						const usize id = (usize)y * A + (usize)(xs + decal), is = (usize)y * A + (usize)xs;
						for (uint32 c = 0u; c < 3u; ++c) {
							const float32 s = somme[3u * id + c] + somme[3u * is + c];
							somme[3u * id + c] = s;
							somme[3u * is + c] = s;
						}
						const float32 p = poids[id] + poids[is];
						poids[id] = p;
						poids[is] = p;
						if (couvAire) { // (27/12 01h00) la couverture en aire, fusionnee comme les poids
							const float32 cs = couv[id] + couv[is];
							couv[id] = cs;
							couv[is] = cs;
						}
						if (dir) {
							const NkCsV3 dd = sommeDir[is];
							const NkCsV3 s = sommeDir[id] + (NkCsDot(dd, sommeDir[id]) < 0.f ? dd * -1.f : dd);
							sommeDir[id] = s;
							sommeDir[is] = s;
							const float32 pd = poidsDir[id] + poidsDir[is];
							poidsDir[id] = pd;
							poidsDir[is] = pd;
						}
					}
			}
			if (dir) {
				const usize nt = (usize)A * A;
				NkVector<NkCsV3> brut, liss;
				brut.Resize(nt, NkCsV3(0.f, 0.f, 0.f));
				// la moyenne ponderee des traits : sa direction (unitaire), et sa coherence propre |somme| / poids
				// (1 : tous paralleles), qui pese chaque voisine dans le lissage
				NkVector<float32> coh0;
				coh0.Resize(nt, 1.f);
				for (usize ix = 0u; ix < nt; ++ix)
					if (poidsDir[ix] > 0.f && NkCsDot(sommeDir[ix], sommeDir[ix]) > 0.f) {
						coh0[ix] = NkCsLong(sommeDir[ix]) / poidsDir[ix];
						brut[ix] = NkCsNorme(sommeDir[ix], NkCsV3(0.f, -1.f, 0.f));
					}
				liss = brut;
				// (26/12 vers 00h30, planche modele7 : taches noires sur les boucles) la coherence des meches autour du
				// texel, |somme des directions alignees| / leur nombre dans les memes 5 x 5 : une forme tient lieu de
				// beaucoup de meches, son reflet est la moyenne des leurs, d'autant plus large qu'elles s'ecartent ;
				// elle est portee par la longueur de la direction codee, 0,55 + 0,45 coherence
				NkVector<float32> coherence;
				coherence.Resize(nt, 1.f);
				const int32 cA = (int32)A;
				// (27/12, la crepue : la fenetre de 5 x 5 texels couvrait ~10 mm en u et ~1,5 mm en v sur sa calotte,
				// d'ou des trainees horizontales) avec `fenetreMonde`, les demi-largeurs de la fenetre, en u (demiU) et
				// en v (demiV), sont tirees rangee par rangee de la taille d'un texel dans le monde (moyenne, ponderee
				// par l'aire, des triangles de la coque dont le centre tombe dans la rangee ; les rangees vides
				// prennent la plus proche) : une fenetre presque carree dans le monde. Sans elle : 2 et 2, comme avant.
				NkVector<int32> demiU, demiV;
				demiU.Resize(A, 2);
				demiV.Resize(A, 2);
				if (fenetreMonde > 0.f) {
					NkVector<float32> su, sv, sp;
					su.Resize(A, 0.f);
					sv.Resize(A, 0.f);
					sp.Resize(A, 0.f);
					for (usize t = 0u; t + 2u < tri.Size(); t += 3u) {
						const uint32 a = tri[t], b = tri[t + 1u], c = tri[t + 2u];
						const float32 du1 = uv[2u * b] - uv[2u * a], dv1 = uv[2u * b + 1u] - uv[2u * a + 1u];
						const float32 du2 = uv[2u * c] - uv[2u * a], dv2 = uv[2u * c + 1u] - uv[2u * a + 1u];
						const float32 det = du1 * dv2 - du2 * dv1;
						const float32 uc = (uv[2u * a] + uv[2u * b] + uv[2u * c]) / 3.f;
						const float32 vc = (uv[2u * a + 1u] + uv[2u * b + 1u] + uv[2u * c + 1u]) / 3.f;
						if (det < 1e-12f && det > -1e-12f)
							continue;
						if (uc >= 0.5f || vc < 0.f || vc >= 1.f)
							continue;
						const NkCsV3 e1 = v[b] - v[a], e2 = v[c] - v[a];
						const NkCsV3 dpu = (e1 * dv2 - e2 * dv1) * (1.f / det),
									 dpv = (e2 * du1 - e1 * du2) * (1.f / det);
						const float32 aire = 0.5f * NkCsLong(NkCsCross(e1, e2));
						const usize ry = (usize)(vc * (float32)A);
						su[ry] += aire * NkCsLong(dpu) / (float32)A;
						sv[ry] += aire * NkCsLong(dpv) / (float32)A;
						sp[ry] += aire;
					}
					for (int32 y = 0; y < cA; ++y) {
						int32 src = y;
						if (sp[(usize)y] <= 0.f) {
							// la rangee pleine la plus proche (au-dessus ou au-dessous)
							src = -1;
							for (int32 k = 1; k < cA && src < 0; ++k) {
								if (y - k >= 0 && sp[(usize)(y - k)] > 0.f)
									src = y - k;
								else if (y + k < cA && sp[(usize)(y + k)] > 0.f)
									src = y + k;
							}
						}
						if (src < 0)
							continue;
						const float32 tu = su[(usize)src] / sp[(usize)src], tv = sv[(usize)src] / sp[(usize)src];
						const float32 hu = tu > 1e-7f ? 0.5f * fenetreMonde / tu : 8.f;
						const float32 hv = tv > 1e-7f ? 0.5f * fenetreMonde / tv : 16.f;
						demiU[(usize)y] = hu < 8.f ? (int32)hu : 8;
						demiV[(usize)y] = hv < 16.f ? (int32)hv : 16;
					}
				}
				for (int32 y = 0; y < cA; ++y)
					for (int32 x = 0; x < cA; ++x) {
						const NkCsV3 d0 = brut[(usize)y * A + (usize)x];
						if (NkCsDot(d0, d0) < 0.25f)
							continue;
						NkCsV3 s(0.f, 0.f, 0.f);
						float32 nb = 0.f;
						// (27/12) fenetre d'avant : for (int32 b = -2; b <= 2; ++b) for (int32 a = -2; a <= 2; ++a) {
						const int32 wu = x < cA / 2 ? demiU[(usize)y] : 2, wv = x < cA / 2 ? demiV[(usize)y] : 2;
						for (int32 b = -wv; b <= wv; ++b)
							for (int32 a = -wu; a <= wu; ++a) {
								const int32 xx = x + a, yy = y + b;
								if (xx < 0 || yy < 0 || xx >= cA || yy >= cA)
									continue;
								const NkCsV3 dv = brut[(usize)yy * A + (usize)xx];
								if (NkCsDot(dv, dv) < 0.25f)
									continue;
								s += (NkCsDot(dv, d0) < 0.f ? dv * -1.f : dv) * coh0[(usize)yy * A + (usize)xx];
								nb += 1.f;
							}
						// (26/12, le voile : ses texels sont des meches, pas une moyenne) sans lissage, le texel garde
						// la direction de sa meche ; la ligne du lissage reste celle d'avant, pour la forme opaque
						if (lisserDirections)
							liss[(usize)y * A + (usize)x] = NkCsNorme(s, d0);
						coherence[(usize)y * A + (usize)x] = nb > 0.f ? NkCsLong(s) / nb : 1.f;
					}
				for (uint32 passe = 0u; passe < 4u; ++passe) {
					brut = liss;
					const NkVector<float32> cohAvant = coherence;
					for (int32 y = 0; y < cA; ++y)
						for (int32 x = 0; x < cA; ++x) {
							if (NkCsDot(brut[(usize)y * A + (usize)x], brut[(usize)y * A + (usize)x]) >= 0.25f)
								continue;
							NkCsV3 s(0.f, 0.f, 0.f), ref(0.f, 0.f, 0.f);
							float32 sc = 0.f, nb = 0.f;
							for (int32 b = -1; b <= 1; ++b)
								for (int32 a = -1; a <= 1; ++a) {
									const int32 xx = x + a, yy = y + b;
									if (xx < 0 || yy < 0 || xx >= cA || yy >= cA)
										continue;
									const NkCsV3 dv = brut[(usize)yy * A + (usize)xx];
									if (NkCsDot(dv, dv) < 0.25f)
										continue;
									if (NkCsDot(ref, ref) < 0.25f)
										ref = dv;
									s += NkCsDot(dv, ref) < 0.f ? dv * -1.f : dv;
									sc += cohAvant[(usize)yy * A + (usize)xx];
									nb += 1.f;
								}
							if (NkCsDot(ref, ref) >= 0.25f) {
								liss[(usize)y * A + (usize)x] = NkCsNorme(s, ref);
								coherence[(usize)y * A + (usize)x] = sc / nb;
							}
						}
				}
				for (usize ix = 0u; ix < nt; ++ix) {
					NkCsV3 d = liss[ix];
					if (NkCsDot(d, d) < 0.25f)
						continue;
					if (d.y > 0.f || (d.y == 0.f && d.x < 0.f))
						d = d * -1.f;
					const float32 k = coherence[ix] < 0.f ? 0.f : (coherence[ix] > 1.f ? 1.f : coherence[ix]);
					d = d * (0.55f + 0.45f * k);
					for (uint32 c = 0u; c < 3u; ++c) {
						const float32 comp = c == 0u ? d.x : (c == 1u ? d.y : d.z);
						(*dir)[3u * ix + c] = (uint8)(128.f + 127.f * comp + (comp >= 0.f ? 0.5f : -0.5f));
					}
				}
			}
			// (26/12, seconde coque) la couverture : chaque echantillon de trait couvre l'epaisseur moyenne de la meche
			// sur la longueur d'un texel ; tau = echantillons x epaisseur / cote du texel (dans le monde, d'apres
			// l'aire des triangles et celle de leurs uv), alpha = 1 - exp(-tau), comme le depot des meches dans leur
			// apercu
			if (alpha) {
				float32 aireMonde = 0.f, aireUv = 0.f;
				for (usize t = 0u; t + 2u < tri.Size(); t += 3u) {
					const uint32 a = tri[t], b = tri[t + 1u], c = tri[t + 2u];
					aireMonde += 0.5f * NkCsLong(NkCsCross(v[b] - v[a], v[c] - v[a]));
					const float32 ux = uv[2u * b] - uv[2u * a], uy = uv[2u * b + 1u] - uv[2u * a + 1u];
					const float32 wx = uv[2u * c] - uv[2u * a], wy = uv[2u * c + 1u] - uv[2u * a + 1u];
					const float32 au = 0.5f * (ux * wy - uy * wx);
					aireUv += au < 0.f ? -au : au;
				}
				const float32 coteTexel =
					aireUv > 1e-12f ? math::NkSqrt(aireMonde / aireUv) / (float32)A : 0.001f; // metres par texel
				float32 epaisseur = 0.f;
				for (uint32 i = 0u; i < ml.n; ++i)
					epaisseur += ml.attr[4u * (usize)i] / (float32)(ml.n > 0u ? ml.n : 1u);
				epaisseur *= 0.7f; // la meche s'effile de la racine a la pointe (1 - 0,6 t dans l'apercu des meches)
				alpha->Clear();
				alpha->Resize((usize)A * A, 0u);
				for (usize ix = 0u; ix < (usize)A * A; ++ix) {
					// (27/12 01h00) la couverture en aire (voir couvAire) ; ligne d'avant, gardee sous «
					// couverture_texel » :
					//   const float32 tau = poids[ix] * epaisseur / (coteTexel > 1e-6f ? coteTexel : 1e-6f);
					const float32 tau =
						couvAire ? couv[ix] : poids[ix] * epaisseur / (coteTexel > 1e-6f ? coteTexel : 1e-6f);
					const float32 a = 1.f - math::NkExp(-tau);
					(*alpha)[ix] = (uint8)(255.f * (a < 0.f ? 0.f : (a > 1.f ? 1.f : a)) + 0.5f);
				}
			}
			// sous les traits : la couleur moyenne assombrie (le dessous de la chevelure)
			for (usize ix = 0u; ix < (usize)A * A; ++ix)
				for (uint32 c = 0u; c < 3u; ++c)
					rgb[3u * ix + c] = VersSrgb(poids[ix] > 0.f ? somme[3u * ix + c] / poids[ix] : 0.55f * moy[c]);
		}

	} // namespace studio
} // namespace nkentseu
