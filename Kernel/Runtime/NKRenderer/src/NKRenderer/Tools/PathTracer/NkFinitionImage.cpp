// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkFinitionImage.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// La finition de l'image du traceur : voir NkFinitionImage.h.

#include "NKRenderer/Tools/PathTracer/NkFinitionImage.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"
#include "NKThreading/NkThread.h" // (24/11/2026, film-final-maison) la finition sur plusieurs fils
#include "NKTime/NkChrono.h"	  // (24/11/2026) le banc : le temps d'un fil et de plusieurs
#include "NKMemory/NkUtils.h"	  // (24/11/2026) le banc : NkMemCompare (l'image au bit pres)

namespace nkentseu {
	namespace renderer {

		namespace {
			bool Mutation() {
				static const bool m = env::GetEnvVar("NK_FINITION_MUTATION") != nullptr;
				return m;
			}

			float32 Lum3(const float32 *c) {
				return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
			}

			int32 Bound(int32 v, int32 a, int32 b) {
				return v < a ? a : (v > b ? b : v);
			}

			// (24/11/2026, film-final-maison) LA FINITION SUR PLUSIEURS FILS. Le film trace : 2,9 s de finition par
			// image (1920 x 1080 : halo, vignette, etalonnage) sur un seul fil. La fin d'image en fond
			// (NkTraceurChemins) la cache tant que la carte est bridee, plus a pleine puissance (rendu ~1,4 s a 16
			// echantillons) : elle fixerait le pas du film. Chaque boucle est coupee en tranches INDEPENDANTES (lignes,
			// colonnes, pixels) : chaque valeur se calcule avec les memes operations, dans le meme ordre qu'avant --
			// l'image au bit pres (NkFinitionBanc, 7 : plusieurs fils = un seul fil = l'ancienne passe en colonnes).
			// Des fils a part, pas le groupe global : la finition tourne aussi dans le fil de fond du traceur pendant
			// que le fil du rendu se sert du groupe et l'attend (son Join attend TOUTES les taches du groupe).
			// NK_FINITION_FILS=<n> (1 a 16, 8 par defaut ; 1 : un seul fil) ; NK_FINITION_FILS_MUTATION=1, la
			// contre-epreuve : chaque tranche oublie son dernier indice.
			int32 gFilsForces = 0;	 // le banc : le nombre de fils impose (0 : la variable, ou 8)
			bool gReference = false; // le banc : l'ancienne passe en colonnes (BoiteColonnes)

			int32 Fils() {
				if (gFilsForces > 0)
					return gFilsForces;
				static const int32 n = [] {
					const char *s = env::GetEnvVar("NK_FINITION_FILS");
					int32 v = 0;
					for (; s && *s >= '0' && *s <= '9'; ++s)
						v = v * 10 + (int32)(*s - '0');
					return v > 0 ? (v > 16 ? 16 : v) : 8;
				}();
				return n;
			}

			bool MutationFils() {
				static const bool m = env::GetEnvVar("NK_FINITION_FILS_MUTATION") != nullptr;
				return m;
			}

			// fn(a, b) : les indices [a, b) ; K tranches contigues, la premiere dans le fil appelant ; un fil qui ne
			// demarre pas : sa tranche se fait ici
			template <typename Fn> void EnTranches(int32 n, const Fn &fn) {
				const int32 K = Fils();
				if (K <= 1 || n < 2 * K) {
					fn(0, n);
					return;
				}
				threading::NkThread fils[16];
				const bool mut = MutationFils();
				for (int32 k = 1; k < K; ++k) {
					const int32 a = (int32)((usize)n * (usize)k / (usize)K);
					const int32 b = (int32)((usize)n * (usize)(k + 1) / (usize)K) - (mut ? 1 : 0);
					fils[k] = threading::NkThread([&fn, a, b](void *) {
						// Chaque fil traite sa tranche.
						fn(a, b);
					});
					if (!fils[k].Joinable())
						fn(a, b);
				}
				fn(0, (int32)((usize)n / (usize)K) - (mut ? 1 : 0));
				for (int32 k = 1; k < K; ++k)
					if (fils[k].Joinable())
						fils[k].Join();
			}

			// une moyenne glissante (fenetre 2r + 1, bords prolonges), en x puis en y, sur 3 canaux
			// (24/11/2026) LA PASSE D'AVANT, gardee : la reference du banc (gReference) ; Boite, plus bas, la remplace
			void BoiteColonnes(NkVector<float32> &a, NkVector<float32> &t, int32 L, int32 H, int32 r) {
				const float32 inv = 1.f / (float32)(2 * r + 1);
				t.Resize(a.Size());
				for (int32 y = 0; y < H; ++y)
					for (int32 c = 0; c < 3; ++c) {
						const float32 *l = a.Data() + (usize)y * (usize)L * 3u + (usize)c;
						float32 *o = t.Data() + (usize)y * (usize)L * 3u + (usize)c;
						float32 s = 0.f;
						for (int32 k = -r; k <= r; ++k)
							s += l[(usize)Bound(k, 0, L - 1) * 3u];
						for (int32 x = 0; x < L; ++x) {
							o[(usize)x * 3u] = s * inv;
							s += l[(usize)Bound(x + r + 1, 0, L - 1) * 3u] - l[(usize)Bound(x - r, 0, L - 1) * 3u];
						}
					}
				for (int32 x = 0; x < L; ++x)
					for (int32 c = 0; c < 3; ++c) {
						const usize pas = (usize)L * 3u;
						const float32 *l = t.Data() + (usize)x * 3u + (usize)c;
						float32 *o = a.Data() + (usize)x * 3u + (usize)c;
						float32 s = 0.f;
						for (int32 k = -r; k <= r; ++k)
							s += l[(usize)Bound(k, 0, H - 1) * pas];
						for (int32 y = 0; y < H; ++y) {
							o[(usize)y * pas] = s * inv;
							s += l[(usize)Bound(y + r + 1, 0, H - 1) * pas] - l[(usize)Bound(y - r, 0, H - 1) * pas];
						}
					}
			}

			// (24/11/2026, film-final-maison) LA MEME MOYENNE GLISSANTE, EN TRANCHES : en x, des tranches de lignes ;
			// en y, des tranches de COLONNES (x, c) contigues, parcourues ligne a ligne avec une somme par colonne :
			// pour chaque colonne, la meme somme de depart (k de -r a r) et les memes ajouts (s += bas - haut) dans le
			// meme ordre que BoiteColonnes, mais la memoire lue dans l'ordre (la passe en colonnes sautait d'une ligne
			// a chaque lecture)
			void Boite(NkVector<float32> &a, NkVector<float32> &t, int32 L, int32 H, int32 r) {
				const float32 inv = 1.f / (float32)(2 * r + 1);
				t.Resize(a.Size());
				float32 *A = a.Data();
				float32 *Tt = t.Data();
				const usize pas = (usize)L * 3u;
				EnTranches(H, [&](int32 y0, int32 y1) {
					for (int32 y = y0; y < y1; ++y)
						for (int32 c = 0; c < 3; ++c) {
							const float32 *l = A + (usize)y * pas + (usize)c;
							float32 *o = Tt + (usize)y * pas + (usize)c;
							float32 s = 0.f;
							for (int32 k = -r; k <= r; ++k)
								s += l[(usize)Bound(k, 0, L - 1) * 3u];
							for (int32 x = 0; x < L; ++x) {
								o[(usize)x * 3u] = s * inv;
								s += l[(usize)Bound(x + r + 1, 0, L - 1) * 3u] - l[(usize)Bound(x - r, 0, L - 1) * 3u];
							}
						}
				});
				EnTranches(L * 3, [&](int32 j0, int32 j1) {
					if (j1 <= j0)
						return;
					NkVector<float32> s;
					s.Resize((usize)(j1 - j0));
					float32 *S = s.Data(); // S[j - j0] : la somme de la colonne j
					const int32 m = j1 - j0;
					for (int32 j = 0; j < m; ++j)
						S[j] = 0.f;
					for (int32 k = -r; k <= r; ++k) {
						const float32 *l = Tt + (usize)Bound(k, 0, H - 1) * pas + (usize)j0;
						for (int32 j = 0; j < m; ++j)
							S[j] += l[j];
					}
					for (int32 y = 0; y < H; ++y) {
						float32 *o = A + (usize)y * pas + (usize)j0;
						const float32 *bas = Tt + (usize)Bound(y + r + 1, 0, H - 1) * pas + (usize)j0;
						const float32 *top = Tt + (usize)Bound(y - r, 0, H - 1) * pas + (usize)j0;
						for (int32 j = 0; j < m; ++j) {
							o[j] = S[j] * inv;
							S[j] += bas[j] - top[j];
						}
					}
				});
			}

			// une gaussienne d'ecart type `sigma` pixels : trois moyennes glissantes (Wells 1986)
			void Gauss(NkVector<float32> &a, NkVector<float32> &t, int32 L, int32 H, float32 sigma) {
				const float32 w = math::NkSqrt(4.f * sigma * sigma + 1.f);
				int32 r = (int32)((w - 1.f) * 0.5f + 0.5f);
				r = r < 1 ? 1 : r;
				for (int32 k = 0; k < 3; ++k) {
					if (gReference)
						BoiteColonnes(a, t, L, H, r);
					else
						Boite(a, t, L, H, r);
				}
			}

			// la part au-dessus du seuil (seuil doux : la meme teinte, la luminance en exces)
			void Exces(const float32 *rgb, usize n, float32 threshold, NkVector<float32> &br) {
				br.Resize(n * 3u);
				float32 *B = br.Data();
				EnTranches((int32)n, [&](int32 i0, int32 i1) { // (24/11/2026) en tranches de pixels
					for (usize i = (usize)i0; i < (usize)i1; ++i) {
						const float32 l = Lum3(rgb + i * 3u);
						const float32 k = l > threshold ? (l - threshold) / l : 0.f;
						for (int32 c = 0; c < 3; ++c)
							B[i * 3u + (usize)c] = rgb[i * 3u + (usize)c] * k;
					}
				});
			}

			// 1. LE HALO : trois gaussiennes (r, 2r, 4r ; 0,5 0,3 0,2), energie conservee
			void Halo(const NkFinish &f, float32 *rgb, int32 L, int32 H) {
				const usize n = (usize)L * (usize)H;
				NkVector<float32> br, g, t, acc;
				Exces(rgb, n, f.bloomThreshold, br);
				acc.Resize(n * 3u);
				// (24/11/2026) chaque boucle par pixel en tranches (EnTranches) : les memes operations, element par
				// element
				float32 *Ac = acc.Data();
				EnTranches((int32)(n * 3u), [&](int32 i0, int32 i1) {
					for (usize i = (usize)i0; i < (usize)i1; ++i)
						Ac[i] = 0.f;
				});
				const float32 r0 = math::NkMax(0.5f, f.bloomRadius * (float32)H);
				const float32 sig[3] = {r0, 2.f * r0, 4.f * r0}, pds[3] = {0.5f, 0.3f, 0.2f};
				for (int32 k = 0; k < 3; ++k) {
					g = br;
					Gauss(g, t, L, H, sig[k]);
					const float32 pk = pds[k];
					const float32 *G = g.Data();
					EnTranches((int32)(n * 3u), [&](int32 i0, int32 i1) {
						for (usize i = (usize)i0; i < (usize)i1; ++i)
							Ac[i] += pk * G[i];
					});
				}
				const float32 b = math::NkMin(1.f, f.bloom);
				const bool mut = Mutation();
				const float32 *B = br.Data();
				EnTranches((int32)(n * 3u), [&](int32 i0, int32 i1) {
					for (usize i = (usize)i0; i < (usize)i1; ++i)
						rgb[i] += b * (Ac[i] - (mut ? 0.f : B[i]));
				});
			}

			// 2. LES ETOILES : N/2 directions, decroissance exponentielle, calculees au quart de la taille (le reflet
			// est doux) puis remontees en bilineaire ; energie conservee (noyau normalise, moyennes de cellules)
			void Etoiles(const NkFinish &f, float32 *rgb, int32 L, int32 H) {
				const usize n = (usize)L * (usize)H;
				NkVector<float32> br;
				Exces(rgb, n, f.bloomThreshold, br);
				const int32 q = 4, l4 = (L + q - 1) / q, h4 = (H + q - 1) / q;
				NkVector<float32> pt, st;
				pt.Resize((usize)l4 * (usize)h4 * 3u);
				st.Resize(pt.Size());
				for (usize i = 0; i < pt.Size(); ++i)
					pt[i] = st[i] = 0.f;
				for (int32 y = 0; y < H; ++y)
					for (int32 x = 0; x < L; ++x)
						for (int32 c = 0; c < 3; ++c)
							pt[((usize)(y / q) * (usize)l4 + (usize)(x / q)) * 3u + (usize)c] +=
								br[((usize)y * (usize)L + (usize)x) * 3u + (usize)c];
				// pt : SOMMES par cellule (l'energie) ; le noyau les repartit
				int32 nb = f.branches < 4 ? 4 : (f.branches > 16 ? 16 : f.branches);
				nb = (nb / 2) * 2;
				const int32 dirs = nb / 2;
				const float32 tau = math::NkMax(1.f, 0.03f * (float32)h4);
				const int32 T = (int32)(4.f * tau);
				float32 z = 0.f;
				for (int32 t = 1; t <= T; ++t)
					z += 2.f * math::NkExp(-(float32)t / tau);
				z *= (float32)dirs;
				for (int32 j = 0; j < dirs; ++j) {
					const float32 a = 3.14159265f * (float32)j / (float32)dirs;
					const float32 dx = math::NkCos(a), dy = math::NkSin(a);
					for (int32 y = 0; y < h4; ++y)
						for (int32 x = 0; x < l4; ++x) {
							const float32 *s = pt.Data() + ((usize)y * (usize)l4 + (usize)x) * 3u;
							if (s[0] + s[1] + s[2] <= 0.f)
								continue;
							// diffusion (scatter) : chaque cellule envoie sa lumiere le long des branches
							for (int32 t = 1; t <= T; ++t) {
								const float32 w = math::NkExp(-(float32)t / tau) / z;
								for (int32 sg = -1; sg <= 1; sg += 2) {
									const int32 xx = x + (int32)math::NkFloor((float32)(sg * t) * dx + 0.5f);
									const int32 yy = y + (int32)math::NkFloor((float32)(sg * t) * dy + 0.5f);
									if (xx < 0 || yy < 0 || xx >= l4 || yy >= h4)
										continue;
									float32 *o = st.Data() + ((usize)yy * (usize)l4 + (usize)xx) * 3u;
									for (int32 c = 0; c < 3; ++c)
										o[c] += w * s[c];
								}
							}
						}
				}
				// remontee : la cellule (somme) redevient une densite par pixel, en bilineaire
				const float32 e = math::NkMin(1.f, f.eblouissement);
				const float32 parPixel = 1.f / (float32)(q * q);
				const bool mut = Mutation();
				for (int32 y = 0; y < H; ++y) {
					const float32 fy = ((float32)y + 0.5f) / (float32)q - 0.5f;
					const int32 y0 = Bound((int32)math::NkFloor(fy), 0, h4 - 1), y1 = Bound(y0 + 1, 0, h4 - 1);
					const float32 ty = math::NkMin(1.f, math::NkMax(0.f, fy - (float32)y0));
					for (int32 x = 0; x < L; ++x) {
						const float32 fx = ((float32)x + 0.5f) / (float32)q - 0.5f;
						const int32 x0 = Bound((int32)math::NkFloor(fx), 0, l4 - 1), x1 = Bound(x0 + 1, 0, l4 - 1);
						const float32 tx = math::NkMin(1.f, math::NkMax(0.f, fx - (float32)x0));
						const usize i = ((usize)y * (usize)L + (usize)x) * 3u;
						for (int32 c = 0; c < 3; ++c) {
							const float32 v00 = st[((usize)y0 * (usize)l4 + (usize)x0) * 3u + (usize)c];
							const float32 v10 = st[((usize)y0 * (usize)l4 + (usize)x1) * 3u + (usize)c];
							const float32 v01 = st[((usize)y1 * (usize)l4 + (usize)x0) * 3u + (usize)c];
							const float32 v11 = st[((usize)y1 * (usize)l4 + (usize)x1) * 3u + (usize)c];
							const float32 v =
								((v00 * (1.f - tx) + v10 * tx) * (1.f - ty) + (v01 * (1.f - tx) + v11 * tx) * ty) *
								parPixel;
							rgb[i + (usize)c] += e * (v - (mut ? 0.f : br[i + (usize)c]));
						}
					}
				}
			}

			// 3. L'ABERRATION LATERALE : le rouge lu plus pres du centre (il sort plus loin), le bleu plus loin
			void Aberration(const NkFinish &f, float32 *rgb, int32 L, int32 H) {
				const usize n = (usize)L * (usize)H;
				NkVector<float32> src;
				src.Resize(n * 3u);
				for (usize i = 0; i < n * 3u; ++i)
					src[i] = rgb[i];
				const float32 cx = 0.5f * (float32)L, cy = 0.5f * (float32)H;
				const float32 rc = math::NkSqrt(cx * cx + cy * cy);
				const float32 k = (Mutation() ? -1.f : 1.f) * f.aberration / math::NkMax(1.f, rc);
				const float32 scale[2] = {1.f - k, 1.f + k}; // rouge, bleu
				const int32 channel[2] = {0, 2};
				for (int32 j = 0; j < 2; ++j)
					EnTranches(H, [&](int32 ya, int32 yz) { // (24/11/2026) en tranches de lignes
						for (int32 y = ya; y < yz; ++y)
							for (int32 x = 0; x < L; ++x) {
								const float32 sx = cx + ((float32)x + 0.5f - cx) * scale[j] - 0.5f;
								const float32 sy = cy + ((float32)y + 0.5f - cy) * scale[j] - 0.5f;
								const int32 x0 = (int32)math::NkFloor(sx), y0 = (int32)math::NkFloor(sy);
								const float32 tx = sx - (float32)x0, ty = sy - (float32)y0;
								const int32 xa = Bound(x0, 0, L - 1), xb = Bound(x0 + 1, 0, L - 1);
								const int32 ya = Bound(y0, 0, H - 1), yb = Bound(y0 + 1, 0, H - 1);
								const usize c = (usize)channel[j];
								const float32 v = (src[((usize)ya * (usize)L + (usize)xa) * 3u + c] * (1.f - tx) +
												   src[((usize)ya * (usize)L + (usize)xb) * 3u + c] * tx) *
													  (1.f - ty) +
												  (src[((usize)yb * (usize)L + (usize)xa) * 3u + c] * (1.f - tx) +
												   src[((usize)yb * (usize)L + (usize)xb) * 3u + c] * tx) *
													  ty;
								rgb[((usize)y * (usize)L + (usize)x) * 3u + c] = v;
							}
					});
			}

			// 4. LA VIGNETTE : cos^4 de l'angle de chaque pixel a l'axe, dosee
			void Vignette(const NkFinish &f, float32 *rgb, int32 L, int32 H, float32 tanHalfV) {
				const float32 asp = (float32)L / (float32)H;
				const float32 v = math::NkMin(1.f, f.vignette);
				const bool mut = Mutation();
				EnTranches(H, [&](int32 ya, int32 yz) { // (24/11/2026) en tranches de lignes
					for (int32 y = ya; y < yz; ++y)
						for (int32 x = 0; x < L; ++x) {
							const float32 px = (((float32)x + 0.5f) / (float32)L * 2.f - 1.f) * asp * tanHalfV;
							const float32 py = (1.f - ((float32)y + 0.5f) / (float32)H * 2.f) * tanHalfV;
							const float32 c2 = 1.f / (1.f + px * px + py * py); // cos^2
							const float32 loi = mut ? c2 : c2 * c2;
							const float32 k = 1.f - v + v * loi;
							for (int32 c = 0; c < 3; ++c)
								rgb[((usize)y * (usize)L + (usize)x) * 3u + (usize)c] *= k;
						}
				});
			}

			// 5. L'ETALONNAGE : contraste (log, autour de 0,18), saturation, chaleur
			void Etalonnage(const NkFinish &f, float32 *rgb, usize n) {
				EnTranches((int32)n, [&](int32 i0, int32 i1) { // (24/11/2026) en tranches de pixels
					for (usize i = (usize)i0; i < (usize)i1; ++i) {
						float32 *c = rgb + i * 3u;
						const float32 l = Lum3(c);
						float32 l2 = l;
						if (f.contraste != 1.f && l > 1e-8f)
							l2 = 0.18f * (float32)math::NkPow((float64)(l / 0.18f), (float64)f.contraste);
						const float32 k = l > 1e-8f ? l2 / l : 0.f;
						for (int32 a = 0; a < 3; ++a) {
							float32 v = l2 + (c[a] * k - l2) * f.saturation;
							if (a == 0)
								v *= 1.f + 0.1f * f.chaleur;
							if (a == 2)
								v *= 1.f - 0.1f * f.chaleur;
							c[a] = v > 0.f ? v : 0.f;
						}
					}
				});
			}
		} // namespace

		void NkFinitionAppliquer(const NkFinish &f, float32 *rgb, int32 L, int32 H, float32 tanHalfV) {
			if (!rgb || L <= 0 || H <= 0 || !f.Active())
				return;
			if (f.bloom > 0.f)
				Halo(f, rgb, L, H);
			if (f.eblouissement > 0.f)
				Etoiles(f, rgb, L, H);
			if (f.aberration > 0.f)
				Aberration(f, rgb, L, H);
			if (f.vignette > 0.f)
				Vignette(f, rgb, L, H, tanHalfV);
			if (f.contraste != 1.f || f.saturation != 1.f || f.chaleur != 0.f)
				Etalonnage(f, rgb, (usize)L * (usize)H);
		}

		int32 NkFinitionBanc() {
			int32 failures = 0;
			auto juge = [&](bool ok, const char *what, float64 a, float64 b) {
				NkPrintfOutput("[finition] BANC %-58s %.5f / %.5f -> %s\n", what, a, b, ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			auto sum = [](const NkVector<float32> &v) {
				float64 s = 0.0;
				for (usize i = 0; i < v.Size(); ++i)
					s += (float64)v[i];
				return s;
			};
			const int32 L = 256, H = 256;
			NkVector<float32> img;
			auto source = [&]() {
				img.Resize((usize)L * (usize)H * 3u);
				for (usize i = 0; i < img.Size(); ++i)
					img[i] = 0.f;
				for (int32 y = 127; y <= 129; ++y)
					for (int32 x = 127; x <= 129; ++x)
						for (int32 c = 0; c < 3; ++c)
							img[((usize)y * (usize)L + (usize)x) * 3u + (usize)c] = 100.f;
			};
			auto lumAt = [&](int32 x, int32 y) {
				return (float64)Lum3(img.Data() + ((usize)y * (usize)L + (usize)x) * 3u);
			};
			// 0. neutre : l'identite au bit
			{
				source();
				NkVector<float32> before = img;
				NkFinish f;
				NkFinitionAppliquer(f, img.Data(), L, H, 0.5f);
				bool identical = true;
				for (usize i = 0; i < img.Size(); ++i)
					identical = identical && img[i] == before[i];
				juge(identical && !f.Active(), "neutre : image inchangee au bit", 0.0, 0.0);
			}
			// 1. le halo : energie conservee, profil decroissant
			{
				source();
				const float64 s0 = sum(img);
				NkFinish f;
				f.bloom = 0.3f;
				f.bloomRadius = 0.02f;
				NkFinitionAppliquer(f, img.Data(), L, H, 0.5f);
				const float64 s1 = sum(img);
				juge(math::NkFabs((float32)((s1 - s0) / s0)) < 1e-3f, "halo : energie conservee (somme apres / avant)",
					 s1, s0);
				const float64 a = lumAt(136, 128), b = lumAt(144, 128), c = lumAt(160, 128);
				juge(a > b && b > c && c > 0.0, "halo : profil decroissant a 8, 16, 32 px (8 puis 32)", a, c);
			}
			// 2. les etoiles a 6 branches : energie conservee, lumiere sur les axes (0 deg) et pas a 30 deg
			{
				source();
				const float64 s0 = sum(img);
				NkFinish f;
				f.eblouissement = 0.3f;
				f.branches = 6;
				NkFinitionAppliquer(f, img.Data(), L, H, 0.5f);
				const float64 s1 = sum(img);
				juge(math::NkFabs((float32)((s1 - s0) / s0)) < 1e-2f,
					 "etoiles : energie conservee (somme apres / avant)", s1, s0);
				const float64 axe = lumAt(128 + 24, 128);
				const float64 outside = lumAt(128 + 21, 128 - 12); // 30 deg, meme distance
				juge(axe > 4.0 * outside && axe > 0.0, "etoiles : sur l'axe a 24 px contre 30 deg hors axe (x4)", axe,
					 outside);
			}
			// 3. la vignette : cos^4 de l'angle du coin
			{
				img.Resize((usize)L * (usize)H * 3u);
				for (usize i = 0; i < img.Size(); ++i)
					img[i] = 1.f;
				NkFinish f;
				f.vignette = 1.f;
				const float32 t = 0.5f;
				NkFinitionAppliquer(f, img.Data(), L, H, t);
				// le coin : centre du pixel (0, 0) ; l'angle depuis la geometrie, independamment de la formule
				const float64 ux = (0.5 / L * 2.0 - 1.0) * t, uy = (1.0 - 0.5 / H * 2.0) * t;
				const float64 th = math::NkAtan((float32)math::NkSqrt((float32)(ux * ux + uy * uy)));
				const float64 cs = math::NkCos((float32)th);
				const float64 expected = cs * cs * cs * cs;
				juge(math::NkFabs((float32)(img[0] - expected)) < 1e-3f, "vignette : coin = cos^4 de son angle", img[0],
					 expected);
			}
			// 4. l'aberration : une ligne verticale a droite, rouge dehors, bleu dedans
			{
				const int32 L2 = 400, H2 = 200;
				img.Resize((usize)L2 * (usize)H2 * 3u);
				for (usize i = 0; i < img.Size(); ++i)
					img[i] = 0.f;
				for (int32 y = 0; y < H2; ++y)
					for (int32 c = 0; c < 3; ++c)
						img[((usize)y * (usize)L2 + 350u) * 3u + (usize)c] = 1.f;
				NkFinish f;
				f.aberration = 2.f;
				NkFinitionAppliquer(f, img.Data(), L2, H2, 0.5f);
				float64 cr = 0.0, sr = 0.0, cb = 0.0, sb = 0.0;
				for (int32 x = 330; x < 370; ++x) {
					const usize i = ((usize)100 * (usize)L2 + (usize)x) * 3u;
					cr += (float64)x * img[i];
					sr += img[i];
					cb += (float64)x * img[i + 2u];
					sb += img[i + 2u];
				}
				const float64 deviation = (sr > 0.0 && sb > 0.0) ? cr / sr - cb / sb : 0.0;
				const float64 rc = math::NkSqrt(200.f * 200.f + 100.f * 100.f);
				const float64 expected = 2.0 * 2.0 * (350.5 - 200.0) / rc; // rouge + delta, bleu - delta
				juge(math::NkFabs((float32)(deviation - expected)) < 0.25f,
					 "aberration : rouge - bleu au rang central (px)", deviation, expected);
			}
			// 5. l'etalonnage : le gris 0,18 ne bouge pas, 0,36 suit la puissance, saturation nulle = gris
			{
				img.Resize(9u);
				const float32 v[9] = {0.18f, 0.18f, 0.18f, 0.36f, 0.36f, 0.36f, 0.5f, 0.2f, 0.1f};
				for (usize i = 0; i < 9u; ++i)
					img[i] = v[i];
				NkFinish f;
				f.contraste = 1.5f;
				NkFinitionAppliquer(f, img.Data(), 3, 1, 0.5f);
				juge(math::NkFabs(img[0] - 0.18f) < 1e-5f, "etalonnage : le gris 0,18 fixe sous contraste 1,5", img[0],
					 0.18);
				const float64 att = 0.18 * math::NkPow(2.0, 1.5);
				juge(math::NkFabs((float32)(img[3] - att)) < 1e-4f, "etalonnage : 0,36 -> 0,18 x 2^1,5", img[3], att);
				for (usize i = 0; i < 9u; ++i)
					img[i] = v[i];
				NkFinish g;
				g.saturation = 0.f;
				NkFinitionAppliquer(g, img.Data(), 3, 1, 0.5f);
				juge(math::NkFabs(img[6] - img[7]) < 1e-6f && math::NkFabs(img[7] - img[8]) < 1e-6f,
					 "etalonnage : saturation 0 -> R = G = B", img[6], img[8]);
			}
			// (24/11/2026, film-final-maison) 6. PLUSIEURS FILS, L'IMAGE AU BIT PRES : une image de la taille du film
			// (1920 x 1080), un fond bruite sous le seuil et des taches au-dessus, la finition du film (halo 0,04 1,0
			// 0,012, vignette 0,30, etalonnage 1,04 1,0 0,3) plus l'aberration ; trois passes : (a) la reference,
			// l'ancienne passe en colonnes sur un fil ; (b) Boite en tranches sur un fil ; (c) sur 8 fils. Octet pour
			// octet : (b) = (a), (c) = (a). Les temps : ce que la fin d'image en fond gagne.
			// NK_FINITION_FILS_MUTATION=1 : (c) doit tomber ROUGE.
			{
				const int32 L6 = 1920, H6 = 1080;
				NkVector<float32> src;
				src.Resize((usize)L6 * (usize)H6 * 3u);
				uint32 alea = 12345u;
				for (usize i = 0; i < src.Size(); ++i) {
					alea = alea * 1664525u + 1013904223u;
					src[i] = (float32)(alea >> 8) * (0.6f / 16777216.f);
				}
				for (int32 t = 0; t < 40; ++t) { // des lampes et des reflets : 40 taches de 9 x 9 au-dessus du seuil
					alea = alea * 1664525u + 1013904223u;
					const int32 cx = (int32)((alea >> 8) % (uint32)L6);
					alea = alea * 1664525u + 1013904223u;
					const int32 cy = (int32)((alea >> 8) % (uint32)H6);
					for (int32 y = cy - 4; y <= cy + 4; ++y)
						for (int32 x = cx - 4; x <= cx + 4; ++x)
							if (x >= 0 && y >= 0 && x < L6 && y < H6)
								for (int32 c = 0; c < 3; ++c)
									src[((usize)y * (usize)L6 + (usize)x) * 3u + (usize)c] = 6.f + (float32)c;
				}
				NkFinish f;
				f.bloom = 0.04f;
				f.bloomThreshold = 1.f;
				f.bloomRadius = 0.012f;
				f.vignette = 0.3f;
				f.contraste = 1.04f;
				f.saturation = 1.f;
				f.chaleur = 0.3f;
				f.aberration = 1.5f;
				NkVector<float32> ref = src, un = src, plus = src;
				gReference = true;
				gFilsForces = 1;
				const NkElapsedTime t0 = NkChrono::Now();
				NkFinitionAppliquer(f, ref.Data(), L6, H6, 0.5f);
				const NkElapsedTime t1 = NkChrono::Now();
				gReference = false;
				NkFinitionAppliquer(f, un.Data(), L6, H6, 0.5f);
				const NkElapsedTime t2 = NkChrono::Now();
				gFilsForces = 8;
				NkFinitionAppliquer(f, plus.Data(), L6, H6, 0.5f);
				const NkElapsedTime t3 = NkChrono::Now();
				gFilsForces = 0;
				auto different = [&](const NkVector<float32> &a) {
					int32 d = 0;
					for (usize i = 0; i < a.Size(); ++i)
						d += (a[i] != ref[i]) ? 1 : 0;
					return d;
				};
				auto sameOnes = [&](const NkVector<float32> &a) {
					return a.Size() == ref.Size() &&
						   memory::NkMemCompare(a.Data(), ref.Data(), (nk_size)(a.Size() * sizeof(float32))) == 0;
				};
				bool change = false; // la finition a bien agi (une reference inchangee ne prouverait rien)
				for (usize i = 0; i < src.Size() && !change; ++i)
					change = ref[i] != src[i];
				const float64 ms[3] = {(t1 - t0).ToMilliseconds(), (t2 - t1).ToMilliseconds(),
									   (t3 - t2).ToMilliseconds()};
				NkPrintfOutput("[finition] FILS : 1920 x 1080, reference (colonnes, 1 fil) %.0f ms, tranches 1 fil "
							   "%.0f ms, 8 fils %.0f ms ; "
							   "valeurs differentes de la reference : %d et %d%s\n",
							   ms[0], ms[1], ms[2], (int)different(un), (int)different(plus),
							   MutationFils() ? " (MUTATION : chaque tranche oublie son dernier indice)" : "");
				juge(change && sameOnes(un), "fils : tranches sur 1 fil = passe en colonnes, au bit", ms[1], ms[0]);
				juge(change && sameOnes(plus), "fils : 8 fils = passe en colonnes, au bit", ms[2], ms[0]);
			}
			NkPrintfOutput("[finition] BANC DE LA FINITION : %d echec(s)%s -> %s\n", (int)failures,
						   Mutation() ? " (MUTATION : halo ajoute, vignette cos^2, aberration inversee)" : "",
						   failures == 0 ? "VERT" : "ROUGE");
			return failures;
		}

	} // namespace renderer
} // namespace nkentseu
