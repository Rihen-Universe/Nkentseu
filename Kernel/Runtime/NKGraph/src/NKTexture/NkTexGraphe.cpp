// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexGraphe.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LE CALCUL du graphe de texture (voir NkTexGraphe.h). Les bruits sont ceux de
// NkMatieresProcedurales.cpp (meme hachage, memes formules) : une matiere refaite en
// graphe retrouve la matiere d'origine. Aucune bibliotheque standard.

#include "NKTexture/NkTexGraphe.h"
#include "NKTexture/NkTexReglages.h"
#include "NKImage/Core/NkImage.h"
#include "NKMath/NkFunctions.h"
#include "NKThreading/NkThreadPool.h"

namespace nkentseu {
	namespace textures {

		using graph::NkGraphValue;
		using graph::NkNode;
		using graph::NkNodeId;

		namespace {
			constexpr float32 kPi = 3.14159265f;
			bool sNonPeriodique = false; // la contre-epreuve du raccord

			inline int32 Plancher(float32 x) {
				const int32 i = (int32)x;
				return (x < (float32)i) ? i - 1 : i;
			}
			inline float32 Frac(float32 x) {
				return x - (float32)Plancher(x);
			}
			inline int32 ModVrai(int32 a, int32 p) {
				const int32 r = a % p;
				return r < 0 ? r + p : r;
			}
			inline int32 Mod(int32 a, int32 p) {
				return sNonPeriodique ? a : ModVrai(a, p);
			}
			inline float32 Borne(float32 x, float32 a, float32 b) {
				return x < a ? a : (x > b ? b : x);
			}
			inline float32 Lisse(float32 t) {
				return t * t * t * (t * (t * 6.f - 15.f) + 10.f);
			}
			inline float32 Marche(float32 a, float32 b, float32 x) {
				if (a == b)
					return x < a ? 0.f : 1.f; // un seuil net, jamais une division par zero
				const float32 t = Borne((x - a) / (b - a), 0.f, 1.f);
				return t * t * (3.f - 2.f * t);
			}
			inline float32 Melange(float32 a, float32 b, float32 t) {
				return a + (b - a) * t;
			}
			inline uint32 Hache(int32 x, int32 y, uint32 graine) {
				uint32 h = (uint32)x * 374761393u + (uint32)y * 668265263u + graine * 2246822519u;
				h = (h ^ (h >> 13)) * 1274126177u;
				return h ^ (h >> 16);
			}
			inline float32 Alea(int32 x, int32 y, uint32 g) {
				return (float32)(Hache(x, y, g) & 0xFFFFFFu) / 16777216.f;
			}
			float32 Valeur(float32 u, float32 v, int32 px, int32 py, uint32 g) {
				const float32 x = u * (float32)px, y = v * (float32)py;
				const int32 x0 = Plancher(x), y0 = Plancher(y);
				const float32 fx = Lisse(x - (float32)x0), fy = Lisse(y - (float32)y0);
				const int32 a = Mod(x0, px), b = Mod(x0 + 1, px), c = Mod(y0, py), d = Mod(y0 + 1, py);
				return Melange(Melange(Alea(a, c, g), Alea(b, c, g), fx), Melange(Alea(a, d, g), Alea(b, d, g), fx), fy);
			}
			float32 Fbm(float32 u, float32 v, int32 px, int32 py, int32 octaves, uint32 g) {
				float32 s = 0.f, amp = 0.5f, tot = 0.f;
				for (int32 o = 0; o < octaves; ++o) {
					s += amp * Valeur(u, v, px << o, py << o, g + (uint32)o * 101u);
					tot += amp;
					amp *= 0.5f;
				}
				return s / tot;
			}

			/// Les lignes d'une image, partagees entre les coeurs. Chaque ligne n'ecrit que
			/// chez elle : le resultat ne depend pas de l'ordre.
			template <typename F> void Lignes(int32 h, const F &f) {
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				if (h < 64 || pool.GetNumWorkers() < 2) {
					for (int32 y = 0; y < h; ++y)
						f(y);
					return;
				}
				auto une = [&f](nk_size y) { f((int32)y); };
				pool.ParallelFor((nk_size)h, une, 8);
				pool.Join();
			}

			/// Ce qu'un noeud voit : ses entrees (ou leur constante) et ses reglages.
			struct Vue {
					const NkNode *n = nullptr;
					const NkTexNature *nat = nullptr;
					int32 taille = 0;
					const NkTexImage *in[NK_TEX_ENTREES_MAX] = {};
					float32 def[NK_TEX_ENTREES_MAX][3] = {};
					bool defCouleur[NK_TEX_ENTREES_MAX] = {};
					float32 r[NK_TEX_REGLAGES_MAX] = {}; ///< nombre, ou rang du choix
					const char *t[NK_TEX_REGLAGES_MAX] = {};

					float32 Gris(uint32 k, int32 x, int32 y) const {
						return in[k] ? in[k]->Gris(x, y) : def[k][0];
					}
					float32 Canal(uint32 k, int32 x, int32 y, int32 c) const {
						return in[k] ? in[k]->Canal(x, y, c) : def[k][defCouleur[k] ? c : 0];
					}
					int32 Canaux(uint32 k) const {
						return in[k] ? in[k]->canaux : (defCouleur[k] ? 3 : 1);
					}
					/// Bilineaire et replie : (u, v) en fraction de tuile.
					float32 Lire(uint32 k, float32 u, float32 v, int32 c) const {
						if (!in[k])
							return def[k][defCouleur[k] ? c : 0];
						const NkTexImage &m = *in[k];
						const float32 x = u * (float32)m.w - 0.5f, y = v * (float32)m.h - 0.5f;
						const int32 x0 = Plancher(x), y0 = Plancher(y);
						const float32 fx = x - (float32)x0, fy = y - (float32)y0;
						const int32 xa = ModVrai(x0, m.w), xb = ModVrai(x0 + 1, m.w), ya = ModVrai(y0, m.h), yb = ModVrai(y0 + 1, m.h);
						return Melange(Melange(m.Canal(xa, ya, c), m.Canal(xb, ya, c), fx),
									   Melange(m.Canal(xa, yb, c), m.Canal(xb, yb, c), fx), fy);
					}
					uint32 Graine(uint32 k) const {
						return (uint32)(r[k] < 0.f ? 0.f : r[k]);
					}
			};

			/// UNE PARTIE DES PIXELS (16/12/2026) : quand une image pilote un reglage, le noeud se calcule une fois par
			/// niveau, et seulement la ou ce niveau sert (poids non nul). Nul le reste du temps : rien ne change.
			thread_local const float32 *tPoids = nullptr;
			/// Une passe interieure (un flou en deux temps) a besoin de TOUS ses pixels.
			struct SansMasque {
					const float32 *avant = tPoids;
					SansMasque() {
						tPoids = nullptr;
					}
					~SansMasque() {
						tPoids = avant;
					}
			};

			/// Un gris calcule au centre de chaque pixel.
			template <typename F> void ParPixel(NkTexImage &o, int32 taille, int32 canaux, const F &f) {
				o.Creer(taille, taille, canaux);
				float32 *px = o.px.Data();
				if (const float32 *poids = tPoids) {
					Lignes(taille, [&](int32 y) {
						const float32 v = ((float32)y + 0.5f) / (float32)taille;
						for (int32 x = 0; x < taille; ++x)
							if (poids[(usize)(y * taille + x)] > 0.f)
								f(x, y, ((float32)x + 0.5f) / (float32)taille, v, px + (usize)(y * taille + x) * (usize)canaux);
					});
					return;
				}
				Lignes(taille, [&](int32 y) {
					const float32 v = ((float32)y + 0.5f) / (float32)taille;
					for (int32 x = 0; x < taille; ++x)
						f(x, y, ((float32)x + 0.5f) / (float32)taille, v, px + (usize)(y * taille + x) * (usize)canaux);
				});
			}

			void Normale(const Vue &e, uint32 k, float32 reliefMm, float32 tuileM, NkTexImage &o) {
				const int32 t = e.taille;
				const float32 pixelM = tuileM / (float32)t, hauteurM = 0.001f * reliefMm;
				ParPixel(o, t, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					// differences centrees, repliees : la normale se raccorde comme la hauteur
					const float32 dx = (e.Gris(k, (x + 1) % t, y) - e.Gris(k, (x + t - 1) % t, y)) * hauteurM / (2.f * pixelM);
					const float32 dy = (e.Gris(k, x, (y + 1) % t) - e.Gris(k, x, (y + t - 1) % t)) * hauteurM / (2.f * pixelM);
					const float32 l = math::NkSqrt(dx * dx + dy * dy + 1.f);
					p[0] = -dx / l * 0.5f + 0.5f;
					p[1] = -dy / l * 0.5f + 0.5f;
					p[2] = 1.f / l * 0.5f + 0.5f;
				});
			}

			void Flou(const Vue &e, NkTexImage &o) {
				const int32 t = e.taille, c = e.Canaux(0);
				const float32 sigma = e.r[0] * (float32)t;
				int32 R = (int32)(3.f * sigma + 0.999f);
				if (R > t / 2)
					R = t / 2;
				NkVector<float32> poids;
				poids.Resize((usize)(R + 1));
				float32 somme = 0.f;
				for (int32 i = 0; i <= R; ++i) {
					poids[(usize)i] = (sigma > 0.f) ? math::NkExp(-(float32)(i * i) / (2.f * sigma * sigma)) : 1.f;
					somme += (i ? 2.f : 1.f) * poids[(usize)i];
				}
				NkTexImage tmp;
				{
					const SansMasque tout;
					ParPixel(tmp, t, c, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (int32 k = 0; k < c; ++k) {
							float32 s = poids[0] * e.Canal(0, x, y, k);
							for (int32 i = 1; i <= R; ++i)
								s += poids[(usize)i] * (e.Canal(0, (x + i) % t, y, k) + e.Canal(0, (x + t - i) % t, y, k));
							p[k] = s / somme;
						}
					});
				}
				ParPixel(o, t, c, [&](int32 x, int32 y, float32, float32, float32 *p) {
					for (int32 k = 0; k < c; ++k) {
						float32 s = poids[0] * tmp.Canal(x, y, k);
						for (int32 i = 1; i <= R; ++i)
							s += poids[(usize)i] * (tmp.Canal(x, (y + i) % t, k) + tmp.Canal(x, (y + t - i) % t, k));
						p[k] = s / somme;
					}
				});
			}

			float32 ProfilForme(const Vue &e, float32 x, float32 y) {
				// (x, y) centres, dans -1..1 a la taille de la forme ; rend 1 au centre, 0 au bord.
				const float32 a = e.r[4] * kPi / 180.f, ca = math::NkCos(a), sa = math::NkSin(a);
				const float32 rx = x * ca + y * sa, ry = -x * sa + y * ca;
				const float32 ax = rx < 0.f ? -rx : rx, ay = ry < 0.f ? -ry : ry;
				const float32 d = math::NkSqrt(rx * rx + ry * ry);
				switch ((int32)e.r[0]) {
					case 1: return 1.f - (ax > ay ? ax : ay);
					case 2:
					case 3: {
						const float32 pas = 2.f * kPi / e.r[2];
						float32 ang = math::NkAtan2(rx, -ry); // 0 vers le haut
						ang = ang - pas * math::NkFloor(ang / pas) - 0.5f * pas; // -pas/2..pas/2
						if ((int32)e.r[0] == 2)
							return 1.f - d * math::NkCos(ang) / math::NkCos(0.5f * pas);
						// l'etoile : le rayon du bord passe de 1 (pointe) a 1 - creux (entre deux)
						const float32 k = (ang < 0.f ? -ang : ang) / (0.5f * pas); // 1 a la pointe
						const float32 bord = (1.f - e.r[3]) + e.r[3] * k;
						return bord > 0.0001f ? 1.f - d / bord : 1.f - d * 10000.f;
					}
					case 4: return 1.f - (ax + ay);
					case 5: {
						const float32 m = 0.5f * (1.f + e.r[3]), demi = 0.5f * (1.f - e.r[3]);
						const float32 q = d - m;
						return demi > 0.f ? 1.f - (q < 0.f ? -q : q) / demi : -1.f;
					}
					case 6: { // feuille : un fuseau pointu, sa nervure en creux (« creux » : la minceur)
						const float32 w = (1.f - 0.9f * e.r[3]) * (1.f - ry * ry);
						if (w <= 0.001f)
							return -1.f;
						const float32 f = 1.f - ax / w;
						const float32 nerf = ax < 0.04f ? 0.35f * (1.f - ax / 0.04f) : 0.f;
						return f > 0.f ? math::NkSqrt(f) * (1.f - nerf) : f;
					}
					case 7: { // brin : une lame d'herbe, large au pied (en bas), fine a la pointe, un peu courbe
						const float32 haut = 0.5f * (1.f - ry), w = 0.45f * (1.f - 0.9f * e.r[3]) * (1.f - haut);
						const float32 x2 = rx - 0.35f * haut * haut;
						if (haut < 0.f || haut > 1.f || w <= 0.001f)
							return -1.f;
						return (1.f - (x2 < 0.f ? -x2 : x2) / w) * (0.35f + 0.65f * haut);
					}
					default: return 1.f - d;
				}
			}

			void Teinter(const float32 in[3], float32 rot, float32 sat, float32 lum, float32 *p) {
				float32 mx = in[0], mn = in[0];
				for (int32 i = 1; i < 3; ++i) {
					mx = in[i] > mx ? in[i] : mx;
					mn = in[i] < mn ? in[i] : mn;
				}
				const float32 d = mx - mn;
				float32 h = 0.f;
				if (d > 0.f) {
					if (mx == in[0])
						h = (in[1] - in[2]) / d;
					else if (mx == in[1])
						h = 2.f + (in[2] - in[0]) / d;
					else
						h = 4.f + (in[0] - in[1]) / d;
				}
				h = 6.f * Frac((h + rot / 60.f) / 6.f);
				const float32 s = Borne(mx > 0.f ? d / mx * sat : 0.f, 0.f, 1.f), v = Borne(mx * lum, 0.f, 1.f);
				const int32 i = (int32)h % 6;
				const float32 f = h - (float32)(int32)h;
				const float32 a = v * (1.f - s), b = v * (1.f - s * f), c = v * (1.f - s * (1.f - f));
				const float32 T[6][3] = {{v, c, a}, {b, v, a}, {a, v, c}, {a, b, v}, {c, a, v}, {v, a, b}};
				for (int32 k = 0; k < 3; ++k)
					p[k] = T[i][k];
			}

			inline float32 Fondre(int32 mode, float32 f, float32 d) {
				switch (mode) {
					case 1: return f * d;
					case 2: return 1.f - (1.f - f) * (1.f - d);
					case 3: return Borne(f + d, 0.f, 1.f);
					case 4: return Borne(f - d, 0.f, 1.f);
					case 5: return f < 0.5f ? 2.f * f * d : 1.f - 2.f * (1.f - f) * (1.f - d);
					case 6: return f > d ? f : d;
					case 7: return f < d ? f : d;
					case 8: return f > d ? f - d : d - f;
					case 9: return f + (2.f * d - 1.f) * (d < 0.5f ? f - f * f : math::NkSqrt(f < 0.f ? 0.f : f) - f); // lumiere douce
					default: return d;
				}
			}

			bool Est(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// Calcule un noeud. false : type sans calcul, ou echec (image illisible).
			bool Executer(const Vue &e, float32 tuileM, NkTexImage *o, NkString &err) {
				const int32 T = e.taille;
				const char *c = e.nat->cle;
				if (Est(c, "uniforme")) {
					float32 q[3] = {0.f, 0.f, 0.f};
					NkTexLireCouleur(e.t[0], q);
					ParPixel(o[0], T, 3, [&](int32, int32, float32, float32, float32 *p) {
						p[0] = q[0];
						p[1] = q[1];
						p[2] = q[2];
					});
				} else if (Est(c, "valeur")) {
					ParPixel(o[0], T, 1, [&](int32, int32, float32, float32, float32 *p) { p[0] = e.r[0]; });
				} else if (Est(c, "image")) {
					NkImage im;
					if (!e.t[0][0] || !im.Load(e.t[0], 4) || !im.IsValid()) {
						err = NkString("image illisible : « ");
						err.Append(e.t[0]);
						err.Append(" »");
						return false;
					}
					NkTexImage src;
					src.Creer(im.Width(), im.Height(), 3);
					for (int32 y = 0; y < src.h; ++y)
						for (int32 x = 0; x < src.w; ++x)
							for (int32 k = 0; k < 3; ++k)
								src.px[(usize)(y * src.w + x) * 3u + (usize)k] =
									NkTexDepuisSRGB((float32)im.RowPtr(y)[(usize)x * (usize)im.BytesPP() + (usize)k] / 255.f);
					Vue s = e;
					s.in[0] = &src;
					// une moyenne par pixel d'arrivee : une photo de 4000 px ne scintille pas a 256
					const int32 m = src.w > T ? (src.w / T < 8 ? src.w / T : 8) : 1;
					ParPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (int32 k = 0; k < 3; ++k) {
							float32 a = 0.f;
							for (int32 j = 0; j < m * m; ++j)
								a += s.Lire(0, ((float32)x + ((float32)(j % m) + 0.5f) / (float32)m) / (float32)T,
											((float32)y + ((float32)(j / m) + 0.5f) / (float32)m) / (float32)T, k);
							p[k] = a / (float32)(m * m);
						}
					});
				} else if (Est(c, "bruit")) {
					ParPixel(o[0], T, 1, [&](int32, int32, float32 u, float32 v, float32 *p) {
						p[0] = Fbm(u, v, (int32)e.r[0], (int32)e.r[1], (int32)e.r[2], e.Graine(3));
					});
				} else if (Est(c, "cellules")) {
					const int32 X = (int32)e.r[0], Y = (int32)e.r[1];
					const uint32 g = e.Graine(3);
					const float32 des = e.r[2], base = 0.5f - 0.5f * des;
					o[1].Creer(T, T, 1);
					o[2].Creer(T, T, 1);
					ParPixel(o[0], T, 1, [&](int32 px, int32 py, float32 u, float32 v, float32 *p) {
						const float32 x = u * (float32)X, y = v * (float32)Y;
						const int32 cx = Plancher(x), cy = Plancher(y);
						float32 f1 = 1e9f, f2 = 1e9f;
						int32 ix = 0, iy = 0;
						for (int32 j = -1; j <= 1; ++j)
							for (int32 i = -1; i <= 1; ++i) {
								const int32 wx = Mod(cx + i, X), wy = Mod(cy + j, Y);
								const float32 dx = (float32)(cx + i) + base + des * Alea(wx, wy, g) - x;
								const float32 dy = (float32)(cy + j) + base + des * Alea(wx, wy, g + 7u) - y;
								const float32 d = math::NkSqrt(dx * dx + dy * dy);
								if (d < f1) {
									f2 = f1;
									f1 = d;
									ix = wx;
									iy = wy;
								} else if (d < f2)
									f2 = d;
							}
						p[0] = Borne(f1, 0.f, 1.f);
						o[1].px[(usize)(py * T + px)] = Borne(f2 - f1, 0.f, 1.f);
						o[2].px[(usize)(py * T + px)] = Alea(ix, iy, g + 6u);
					});
				} else if (Est(c, "briques")) {
					const bool debout = (int32)e.r[7] == 1;
					const int32 C = (int32)(debout ? e.r[1] : e.r[0]), Rg = (int32)(debout ? e.r[0] : e.r[1]);
					const uint32 g = e.Graine(6);
					o[1].Creer(T, T, 1);
					o[2].Creer(T, T, 1);
					ParPixel(o[0], T, 1, [&](int32 px, int32 py, float32 u, float32 v, float32 *p) {
						const float32 a = debout ? v : u, b = debout ? u : v; // a : le long, b : en travers
						const float32 fb = b * (float32)Rg;
						const int32 ib = Plancher(fb);
						const float32 dec = ((ib & 1) ? e.r[2] : 0.f) + e.r[3] * Alea(Mod(ib, Rg), 0, g + 22u);
						const float32 fa = a * (float32)C + dec;
						const int32 ia = Plancher(fa);
						const float32 ca = fa - (float32)ia, cb = fb - (float32)ib;
						const float32 da = (ca < 1.f - ca ? ca : 1.f - ca) / (float32)C, db = (cb < 1.f - cb ? cb : 1.f - cb) / (float32)Rg;
						const float32 bord = da < db ? da : db;
						p[0] = e.r[4] > 0.f ? Marche(0.5f * e.r[4], 0.5f * e.r[4] + e.r[5], bord) : 1.f; // joint=0 : plus de joint, plus de trait
						o[1].px[(usize)(py * T + px)] = Alea(Mod(ia, C), Mod(ib, Rg), g);
						o[2].px[(usize)(py * T + px)] = Borne(2.f * bord * (float32)(C > Rg ? C : Rg), 0.f, 1.f);
					});
				} else if (Est(c, "damier")) {
					ParPixel(o[0], T, 1, [&](int32, int32, float32 u, float32 v, float32 *p) {
						p[0] = (float32)((Plancher(u * e.r[0]) + Plancher(v * e.r[1])) & 1);
					});
				} else if (Est(c, "onde")) {
					const int32 pr = (int32)e.r[4];
					ParPixel(o[0], T, 1, [&](int32 x, int32 y, float32 u, float32 v, float32 *p) {
						const float32 t = u * e.r[0] + v * e.r[1] + e.r[3] + e.r[2] * e.Gris(0, x, y);
						const float32 f = Frac(t);
						p[0] = pr == 1	 ? (f < 0.5f ? 2.f * f : 2.f - 2.f * f)
							   : pr == 2 ? f
							   : pr == 3 ? (f < 0.5f ? 1.f : 0.f)
										 : 0.5f + 0.5f * math::NkSin(2.f * kPi * f);
					});
				} else if (Est(c, "degrade")) {
					const int32 fo = (int32)e.r[0];
					ParPixel(o[0], T, 1, [&](int32, int32, float32 u, float32 v, float32 *p) {
						const float32 mu = 1.f - (u < 0.5f ? 1.f - 2.f * u : 2.f * u - 1.f), mv = 1.f - (v < 0.5f ? 1.f - 2.f * v : 2.f * v - 1.f);
						const float32 dx = 2.f * u - 1.f, dy = 2.f * v - 1.f;
						p[0] = fo == 0 ? mu : fo == 1 ? mv : fo == 2 ? u : fo == 3 ? v : Borne(1.f - math::NkSqrt(dx * dx + dy * dy), 0.f, 1.f);
					});
				} else if (Est(c, "forme")) {
					o[1].Creer(T, T, 1);
					ParPixel(o[0], T, 1, [&](int32 px, int32 py, float32 u, float32 v, float32 *p) {
						const float32 f = ProfilForme(e, (2.f * u - 1.f) / e.r[1], (2.f * v - 1.f) / e.r[1]);
						p[0] = Marche(0.f, e.r[5], f);
						o[1].px[(usize)(py * T + px)] = Borne(f, 0.f, 1.f);
					});
				} else if (Est(c, "tissage")) {
					const int32 X = (int32)e.r[0], Y = (int32)e.r[1], arm = (int32)e.r[2];
					const uint32 g = e.Graine(4);
					const float32 irr = e.r[3];
					o[1].Creer(T, T, 1);
					o[2].Creer(T, T, 1);
					ParPixel(o[0], T, 1, [&](int32 px, int32 py, float32 u, float32 v, float32 *p) {
						const float32 x = u * (float32)X, y = v * (float32)Y;
						const int32 ix = Plancher(x), iy = Plancher(y), mx = Mod(ix, X), my = Mod(iy, Y);
						const float32 fx = x - (float32)ix, fy = y - (float32)iy;
						const bool chaine = arm == 1 ? ((mx + my) & 3) < 2 : arm == 2 ? (((mx >> 1) + (my >> 1)) & 1) == 0 : ((mx + my) & 1) == 0;
						const float32 eC = 1.f - 0.5f * irr + irr * Valeur((float32)mx / (float32)X, v, X, 6, g);
						const float32 eT = 1.f - 0.5f * irr + irr * Valeur(u, (float32)my / (float32)Y, 6, Y, g + 2u);
						const float32 sC = math::NkSin(kPi * Borne(0.5f + (fx - 0.5f) / Borne(eC, 0.5f, 1.2f), 0.f, 1.f));
						const float32 sT = math::NkSin(kPi * Borne(0.5f + (fy - 0.5f) / Borne(eT, 0.5f, 1.2f), 0.f, 1.f));
						const float32 bombe = math::NkSin(kPi * (chaine ? fy : fx));
						const float32 hC = math::NkSqrt(Borne(sC, 0.f, 1.f)) * (chaine ? 0.7f + 0.3f * bombe : 0.45f);
						const float32 hT = math::NkSqrt(Borne(sT, 0.f, 1.f)) * (chaine ? 0.45f : 0.7f + 0.3f * bombe);
						p[0] = hC >= hT ? hC : hT;
						o[1].px[(usize)(py * T + px)] = hC >= hT ? Alea(mx, 0, g + 6u) : Alea(0, my, g + 8u);
						o[2].px[(usize)(py * T + px)] = hC >= hT ? 1.f : 0.f;
					});
				} else if (Est(c, "repartition")) {
					const int32 X = (int32)e.r[0], Y = (int32)e.r[1];
					const uint32 g = e.Graine(7);
					// la portee d'un motif, en cases : diagonale du plus grand, plus le desordre
					const int32 Rp = (int32)(0.7072f * e.r[2] * (1.f + e.r[3]) + 0.5f * e.r[5] + 0.5f) + 1;
					o[1].Creer(T, T, 1);
					const bool hasard = (int32)e.r[8] == 1; // empiles : le motif du dessus cache les autres
					ParPixel(o[0], T, 1, [&](int32 px, int32 py, float32 u, float32 v, float32 *p) {
						const float32 x = u * (float32)X, y = v * (float32)Y;
						const int32 cx = Plancher(x), cy = Plancher(y);
						float32 haut = 0.f, id = 0.f, rang = -1.f;
						for (int32 j = -Rp; j <= Rp; ++j)
							for (int32 i = -Rp; i <= Rp; ++i) {
								const int32 wx = Mod(cx + i, X), wy = Mod(cy + j, Y);
								const float32 gx = (float32)(cx + i) + 0.5f + e.r[5] * (Alea(wx, wy, g) - 0.5f);
								const float32 gy = (float32)(cy + j) + 0.5f + e.r[5] * (Alea(wx, wy, g + 1u) - 0.5f);
								const float32 ech = e.r[2] * (1.f + e.r[3] * (2.f * Alea(wx, wy, g + 2u) - 1.f));
								const float32 dx = x - gx, dy = y - gy;
								if (ech <= 0.001f || dx * dx + dy * dy > 0.5001f * ech * ech)
									continue;
								if (Alea(wx, wy, g + 3u) >= e.r[6] * e.Lire(1, gx / (float32)X, gy / (float32)Y, 0))
									continue;
								const float32 a = e.r[4] * (2.f * Alea(wx, wy, g + 4u) - 1.f) * kPi / 180.f;
								const float32 ca = math::NkCos(a), sa = math::NkSin(a);
								const float32 lu = (dx * ca + dy * sa) / ech + 0.5f, lv = (-dx * sa + dy * ca) / ech + 0.5f;
								if (lu < 0.f || lu > 1.f || lv < 0.f || lv > 1.f)
									continue;
								const float32 m = e.Lire(0, lu, lv, 0);
								if (hasard) {
									const float32 r = Alea(wx, wy, g + 6u);
									if (m > 0.01f && r > rang) {
										rang = r;
										haut = m;
										id = Alea(wx, wy, g + 5u);
									}
								} else if (m > haut) {
									haut = m;
									id = Alea(wx, wy, g + 5u);
								}
							}
						p[0] = haut;
						o[1].px[(usize)(py * T + px)] = id;
					});
				} else if (Est(c, "niveaux")) {
					const float32 etendue = e.r[1] - e.r[0], inv = 1.f / e.r[2];
					ParPixel(o[0], T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
						float32 t = etendue != 0.f ? Borne((e.Gris(0, x, y) - e.r[0]) / etendue, 0.f, 1.f) : (e.Gris(0, x, y) < e.r[0] ? 0.f : 1.f);
						if (inv != 1.f && t > 0.f)
							t = math::NkPow(t, inv);
						p[0] = Melange(e.r[3], e.r[4], t);
					});
				} else if (Est(c, "seuil")) {
					ParPixel(o[0], T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) { p[0] = Marche(e.r[0], e.r[1], e.Gris(0, x, y)); });
				} else if (Est(c, "rampe")) {
					NkVector<NkTexArret> ar;
					if (!NkTexLireRampe(e.t[0], ar, &err))
						return false;
					const int32 li = (int32)e.r[1], n = (int32)ar.Size();
					ParPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						const float32 t = e.Gris(0, x, y);
						int32 k = 0;
						while (k + 1 < n && t >= ar[(usize)(k + 1)].t)
							++k;
						const NkTexArret &a = ar[(usize)k], &b = ar[(usize)(k + 1 < n ? k + 1 : k)];
						float32 f = b.t > a.t ? Borne((t - a.t) / (b.t - a.t), 0.f, 1.f) : 0.f;
						f = li == 1 ? f * f * (3.f - 2.f * f) : (li == 2 ? 0.f : f);
						for (int32 q = 0; q < 3; ++q)
							p[q] = Melange(a.c[q], b.c[q], f);
					});
				} else if (Est(c, "teinte")) {
					ParPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						const float32 q[3] = {e.Canal(0, x, y, 0), e.Canal(0, x, y, 1), e.Canal(0, x, y, 2)};
						Teinter(q, e.r[0], e.r[1], e.r[2], p);
					});
				} else if (Est(c, "flou")) {
					Flou(e, o[0]);
				} else if (Est(c, "deformation")) {
					const int32 n = e.Canaux(0);
					const float32 a = e.r[2] * kPi / 180.f, ca = math::NkCos(a), sa = math::NkSin(a);
					const bool pente = (int32)e.r[1] == 1;
					ParPixel(o[0], T, n, [&](int32 x, int32 y, float32 u, float32 v, float32 *p) {
						float32 du, dv;
						if (pente) { // la pente du champ, par seizieme de tuile
							du = e.r[0] * (e.Gris(1, (x + 1) % T, y) - e.Gris(1, (x + T - 1) % T, y)) * (float32)T / 32.f;
							dv = e.r[0] * (e.Gris(1, x, (y + 1) % T) - e.Gris(1, x, (y + T - 1) % T)) * (float32)T / 32.f;
						} else {
							const float32 k = e.r[0] * (2.f * e.Gris(1, x, y) - 1.f);
							du = k * ca;
							dv = k * sa;
						}
						for (int32 q = 0; q < n; ++q)
							p[q] = e.Lire(0, u + du, v + dv, q);
					});
				} else if (Est(c, "transformer")) {
					const int32 n = e.Canaux(0), rep = (int32)e.r[0], quart = (int32)e.r[3], mir = (int32)e.r[4], repY = e.r[5] > 0.f ? (int32)e.r[5] : rep, plus = rep > repY ? rep : repY, m = plus < 4 ? plus : 4;
					auto Livre = [&](float32 u) { // « livre » : une repetition sur deux est le miroir de sa voisine (un placage)
						const float32 w = (u - e.r[1]) * (float32)rep;
						const float32 f = math::NkFloor(w);
						return mir == 3 && ((int32)f & 1) ? 2.f * f + 1.f - w : w;
					};
					ParPixel(o[0], T, n, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (int32 q = 0; q < n; ++q)
							p[q] = 0.f;
						for (int32 j = 0; j < m * m; ++j) {
							float32 u = ((float32)x + ((float32)(j % m) + 0.5f) / (float32)m) / (float32)T;
							float32 v = ((float32)y + ((float32)(j / m) + 0.5f) / (float32)m) / (float32)T;
							if (mir == 1)
								u = 1.f - u;
							else if (mir == 2)
								v = 1.f - v;
							for (int32 k = 0; k < quart; ++k) { // un quart de tour, sens horaire a l'ecran
								const float32 w = u;
								u = v;
								v = 1.f - w;
							}
							for (int32 q = 0; q < n; ++q)
								p[q] += e.Lire(0, Livre(u), (v - e.r[2]) * (float32)repY, q) / (float32)(m * m);
						}
					});
				} else if (Est(c, "mosaique")) { // la moyenne de 3 x 3 points de la case
					const int32 n = e.Canaux(0);
					ParPixel(o[0], T, n, [&](int32, int32, float32 u, float32 v, float32 *p) {
						const float32 cx = math::NkFloor(u * e.r[0]), cy = math::NkFloor(v * e.r[1]);
						for (int32 q = 0; q < n; ++q) {
							p[q] = 0.f;
							for (int32 k = 0; k < 9; ++k)
								p[q] += e.Lire(0, (cx + ((float32)(k % 3) + 1.f) * 0.25f) / e.r[0], (cy + ((float32)(k / 3) + 1.f) * 0.25f) / e.r[1], q) / 9.f;
						}
					});
				} else if (Est(c, "inverser")) {
					const int32 n = e.Canaux(0);
					ParPixel(o[0], T, n, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (int32 q = 0; q < n; ++q)
							p[q] = 1.f - e.Canal(0, x, y, q);
					});
				} else if (Est(c, "separer")) {
					for (int32 k = 0; k < 3; ++k)
						ParPixel(o[k], T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) { p[0] = e.Canal(0, x, y, k); });
				} else if (Est(c, "combiner")) {
					ParPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (uint32 k = 0; k < 3; ++k)
							p[k] = Borne(e.Gris(k, x, y), 0.f, 1.f);
					});
				} else if (Est(c, "normale")) {
					Normale(e, 0, e.r[0], tuileM, o[0]);
				} else if (Est(c, "melange")) {
					const int32 a = e.Canaux(0), b = e.Canaux(1), n = a > b ? a : b, mode = (int32)e.r[0];
					// le calque : cache, coupe sur cette carte, attenue, et son dossier (1 partout hors d'une pile)
					const float32 force = e.r[2] > 0.f || e.r[3] > 0.f || e.r[7] > 0.f ? 0.f : e.r[1] * e.r[4] * e.r[8];
					ParPixel(o[0], T, n, [&](int32 x, int32 y, float32, float32, float32 *p) {
						const float32 k = force * Borne(e.Gris(2, x, y), 0.f, 1.f);
						for (int32 q = 0; q < n; ++q) {
							const float32 f = e.Canal(0, x, y, q);
							p[q] = Melange(f, Fondre(mode, f, e.Canal(1, x, y, q)), k);
						}
					});
				} else if (Est(c, "math")) {
					const int32 op = (int32)e.r[0];
					const bool borner = (int32)e.r[1] == 0;
					ParPixel(o[0], T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
						const float32 a = e.Gris(0, x, y), b = e.Gris(1, x, y);
						float32 q = 0.f;
						switch (op) {
							case 1: q = a + b; break;
							case 2: q = a - b; break;
							case 3: q = b != 0.f ? a / b : 0.f; break;
							case 4: q = a < b ? a : b; break;
							case 5: q = a > b ? a : b; break;
							case 6: q = a > 0.f ? math::NkPow(a, b) : 0.f; break;
							case 7: q = a > b ? a - b : b - a; break;
							case 8: q = 0.5f * (a + b); break;
							default: q = a * b; break;
						}
						p[0] = borner ? Borne(q, 0.f, 1.f) : q;
					});
				} else if (Est(c, "sortie")) {
					ParPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (int32 q = 0; q < 3; ++q)
							p[q] = Borne(e.Canal(0, x, y, q), 0.f, 1.f);
					});
				} else {
					err = NkString("ce type de noeud n'a pas de calcul");
					return false;
				}
				return true;
			}

			/// UN REGLAGE LU DANS UNE IMAGE qui varie : ses valeurs, point par point.
			struct Pilote {
					const NkTexImage *im = nullptr;
					uint32 k = 0;
					float32 noir = 0.f, blanc = 1.f;
					bool entier = false;
					// les niveaux
					float32 bas = 0.f, haut = 0.f;
					int32 crans = 0; ///< crans + 1 niveaux
					NkTexImage pos;	 ///< la position de chaque pixel entre les niveaux
			};
			/// Le calcul du noeud a chaque niveau utile, et entre deux niveaux le passage de l'un a l'autre : tous les
			/// noeuds du catalogue savent donc lire une image sur chacun de leurs nombres, sans rien changer a leur calcul.
			/// Un nombre entier ne se melange pas : chaque pixel prend le sien.
			bool ExecuterPilote(const Vue &e, float32 tuileM, NkTexImage *o, NkString &err, NkVector<Pilote> &pil) {
				const int32 T = e.taille;
				const bool lourd = Est(e.nat->cle, "flou"); // une passe entiere par niveau
				const usize n = pil.Size();
				const int32 fin = lourd ? (n == 1u ? 10 : 4) : n == 1u ? 48 : n == 2u ? 12 : 6;
				const float32 finEntier = n == 1u ? 255.f : n == 2u ? 31.f : 11.f;
				for (Pilote &q : pil) {
					const NkTexReglage &r = e.nat->reglages[q.k];
					q.bas = 1e30f;
					q.haut = -1e30f;
					ParPixel(q.pos, T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
						const float32 v = Borne(Melange(q.noir, q.blanc, Borne(q.im->Gris(x, y), 0.f, 1.f)), r.mini, r.maxi);
						p[0] = q.entier ? math::NkFloor(v + 0.5f) : v;
					});
					for (usize i = 0; i < q.pos.px.Size(); ++i) {
						q.bas = q.pos.px[i] < q.bas ? q.pos.px[i] : q.bas;
						q.haut = q.pos.px[i] > q.haut ? q.pos.px[i] : q.haut;
					}
					const float32 etendue = q.haut - q.bas;
					q.crans = etendue <= 0.f ? 0 : q.entier ? (etendue < finEntier ? (int32)etendue : (int32)finEntier) : fin;
					for (usize i = 0; i < q.pos.px.Size(); ++i) {
						const float32 t = etendue > 0.f ? (q.pos.px[i] - q.bas) / etendue * (float32)q.crans : 0.f;
						q.pos.px[i] = q.entier ? math::NkFloor(t + 0.5f) : t;
					}
				}
				NkTexImage poids, tmp[NK_TEX_SORTIES_MAX];
				Vue f = e;
				NkVector<int32> rang;
				rang.Resize(n, 0);
				for (bool encore = true, premier = true; encore;) {
					for (usize i = 0; i < n; ++i) {
						const Pilote &q = pil[i];
						const float32 v = q.crans ? q.bas + (q.haut - q.bas) * (float32)rang[i] / (float32)q.crans : q.bas;
						f.r[q.k] = q.entier ? math::NkFloor(v + 0.5f) : v;
					}
					ParPixel(poids, T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
						float32 w = 1.f;
						for (usize i = 0; i < n; ++i) {
							const float32 d = pil[i].pos.px[(usize)(y * T + x)] - (float32)rang[i], a = d < 0.f ? -d : d;
							w *= a < 1.f ? 1.f - a : 0.f;
						}
						p[0] = w;
					});
					bool sert = false;
					for (usize i = 0; i < poids.px.Size() && !sert; ++i)
						sert = poids.px[i] > 0.f;
					if (sert) {
						tPoids = poids.px.Data();
						const bool ok = Executer(f, tuileM, tmp, err);
						tPoids = nullptr;
						if (!ok)
							return false;
						for (uint32 s = 0; s < e.nat->nSorties || s == 0u; ++s) {
							if (!tmp[s].Valide())
								continue;
							const int32 c = tmp[s].canaux;
							if (premier) {
								o[s].Creer(T, T, c);
								for (float32 &v : o[s].px)
									v = 0.f;
							}
							Lignes(T, [&](int32 y) {
								for (usize i = (usize)(y * T); i < (usize)((y + 1) * T); ++i)
									if (poids.px[i] > 0.f)
										for (int32 k = 0; k < c; ++k)
											o[s].px[i * (usize)c + (usize)k] += poids.px[i] * tmp[s].px[i * (usize)c + (usize)k];
							});
						}
						premier = false;
					}
					encore = false;
					for (usize i = 0; i < n && !encore; ++i)
						if (++rang[i] <= pil[i].crans)
							encore = true;
						else
							rang[i] = 0;
				}
				return true;
			}

			inline uint64 Mele(uint64 h, uint64 x) {
				return (h ^ x) * 1099511628211ull;
			}
			uint64 HacheTexte(uint64 h, const char *s) {
				for (; s && *s; ++s)
					h = Mele(h, (uint64)(uint8)*s);
				return Mele(h, 0x1Full);
			}
			uint64 HacheReel(uint64 h, float32 f) {
				union {
						float32 f;
						uint32 u;
				} b;
				b.f = f;
				return Mele(h, b.u);
			}

			/// Le rang de `mot` dans « a|b|c » ; -1 : absent.
			int32 RangChoix(const char *liste, const char *mot) {
				int32 r = 0;
				const char *p = liste;
				while (p && *p) {
					const char *m = mot;
					while (*p && *p != '|' && *p == *m) {
						++p;
						++m;
					}
					if (!*m && (!*p || *p == '|'))
						return r;
					while (*p && *p != '|')
						++p;
					if (*p)
						++p;
					++r;
				}
				return -1;
			}
		} // namespace

		void NkTexMutationNonPeriodique(bool actif) {
			sNonPeriodique = actif;
		}

		void NkTexTeinter(const float32 in[3], float32 rotation, float32 saturation, float32 lumiere, float32 *out) {
			Teinter(in, rotation, saturation, lumiere, out);
		}

		void NkTexImage::Creer(int32 l, int32 ht, int32 c) {
			w = l;
			h = ht;
			canaux = c;
			px.Resize((usize)l * (usize)ht * (usize)c);
		}
		float32 NkTexImage::Gris(int32 x, int32 y) const {
			const usize i = (usize)(y * w + x) * (usize)canaux;
			return canaux == 1 ? px[i] : 0.2126f * px[i] + 0.7152f * px[i + 1] + 0.0722f * px[i + 2];
		}
		float32 NkTexImage::Canal(int32 x, int32 y, int32 c) const {
			return px[(usize)(y * w + x) * (usize)canaux + (usize)(canaux == 1 ? 0 : c)];
		}

		float32 NkTexVersSRGB(float32 c) {
			return c <= 0.0031308f ? 12.92f * c : 1.055f * (float32)math::NkPow((float64)c, 1.0 / 2.4) - 0.055f;
		}
		float32 NkTexDepuisSRGB(float32 c) {
			return c <= 0.04045f ? c / 12.92f : (float32)math::NkPow(((float64)c + 0.055) / 1.055, 2.4);
		}

		bool NkTexLireCouleur(const char *s, float32 out[3]) {
			if (!s)
				return false;
			while (*s == ' ' || *s == '"')
				++s;
			if (*s != '#') { // un nom : « brun », « bleu_nuit » (une IA et une personne l'ecrivent)
				static const struct {
						const char *nom, *code;
				} kNoms[] = {{"noir", "#141414"}, {"black", "#141414"}, {"blanc", "#f2f2f0"}, {"white", "#f2f2f0"}, {"gris", "#808080"}, {"gray", "#808080"}, {"grey", "#808080"},
							 {"gris_clair", "#b4b4b2"}, {"gris_fonce", "#454547"}, {"anthracite", "#2f3236"}, {"argent", "#c4c6c8"}, {"silver", "#c4c6c8"},
							 {"rouge", "#b02a22"}, {"red", "#b02a22"}, {"rouge_fonce", "#6e1a17"}, {"bordeaux", "#5c1a24"}, {"brique", "#9a4630"}, {"terre_cuite", "#b5603c"},
							 {"rose", "#d98a94"}, {"pink", "#d98a94"}, {"orange", "#d2762a"}, {"rouille", "#8a4520"}, {"rust", "#8a4520"}, {"cuivre", "#b87248"}, {"bronze", "#7d5f35"},
							 {"or", "#d0a24a"}, {"gold", "#d0a24a"}, {"dore", "#d0a24a"}, {"jaune", "#dcb83c"}, {"yellow", "#dcb83c"}, {"ocre", "#b98035"}, {"moutarde", "#b8912e"},
							 {"beige", "#cdbb9a"}, {"creme", "#e9dfc6"}, {"ivoire", "#ece6d6"}, {"sable", "#cbb488"}, {"sand", "#cbb488"},
							 {"brun", "#6b4428"}, {"brown", "#6b4428"}, {"marron", "#6b4428"}, {"brun_fonce", "#3b2517"}, {"brun_clair", "#a57a52"}, {"chocolat", "#42291c"}, {"terre", "#6a4e35"},
							 {"vert", "#4a7a3a"}, {"green", "#4a7a3a"}, {"vert_fonce", "#274a26"}, {"vert_clair", "#8fb56e"}, {"mousse", "#4f6630"}, {"olive", "#6b6a32"}, {"kaki", "#7d7550"},
							 {"turquoise", "#3f9c98"}, {"bleu", "#2f5c9c"}, {"blue", "#2f5c9c"}, {"bleu_clair", "#86aed2"}, {"bleu_ciel", "#86aed2"}, {"bleu_fonce", "#1c2f58"}, {"bleu_nuit", "#151f3d"},
							 {"indigo", "#2b2d66"}, {"violet", "#6a3f86"}, {"purple", "#6a3f86"}, {"mauve", "#9c7fae"},
							 {"marine", "#1c2b4b"}, {"navy", "#1c2b4b"}, {"bleu_marine", "#1c2b4b"}, {"bleu_roi", "#2a49a5"}, {"bleu_canard", "#1f6f78"}, {"teal", "#1f6f78"}, {"bleu_petrole", "#1d4f5c"},
							 {"vert_bouteille", "#1f4030"}, {"vert_sauge", "#8a9a7b"}, {"menthe", "#8fcfa8"}, {"vert_menthe", "#8fcfa8"}, {"vert_amande", "#9bb58a"}, {"vert_sapin", "#1f3d2b"}, {"vert_emeraude", "#1f7a55"}, {"vert_pomme", "#7fae3a"}, {"emeraude", "#1f7a55"}, {"jaune_ocre", "#c08a35"}, {"caramel", "#a8692f"}, {"miel", "#c98f2f"},
							 {"cognac", "#8f4f25"}, {"fauve", "#a8622f"}, {"taupe", "#7a6c60"}, {"ecru", "#d9cdb4"}, {"saumon", "#e39a80"}, {"corail", "#e0705a"}, {"lavande", "#a99ccb"},
							 {"lilas", "#b79ac8"}, {"prune", "#5a2a4a"}, {"aubergine", "#3d2036"}};
				NkString mot;
				for (; *s && *s != ' ' && *s != ';' && *s != ',' && *s != '"'; ++s)
					mot.Append(*s);
				mot = NkTexNormalise(mot.CStr());
				// (16/12/2026) « bleu nuit », « vert bouteille » : les deux mots d'abord, sinon on lisait un simple bleu
				if (*s == ' ' && s[1] && s[1] != '#' && s[1] != '"') {
					NkString deux = mot + NkString("_");
					for (const char *p = s + 1; *p && *p != ' ' && *p != ';' && *p != ',' && *p != '"'; ++p)
						deux.Append(*p);
					deux = NkTexNormalise(deux.CStr());
					for (auto &k : kNoms)
						if (deux == NkString(k.nom))
							return NkTexLireCouleur(k.code, out);
				}
				for (auto &k : kNoms)
					if (mot == NkString(k.nom))
						return NkTexLireCouleur(k.code, out);
				return false;
			}
			++s;
			int32 v[6] = {}, n = 0;
			for (; n < 6; ++n) {
				const char c = s[n];
				const int32 d = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
				if (d < 0)
					break;
				v[n] = d;
			}
			if (n == 3) { // #rgb : chaque chiffre double
				v[4] = v[5] = v[2];
				v[2] = v[3] = v[1];
				v[1] = v[0];
			} else if (n != 6)
				return false;
			for (int32 k = 0; k < 3; ++k)
				out[k] = NkTexDepuisSRGB((float32)(v[2 * k] * 16 + v[2 * k + 1]) / 255.f);
			return true;
		}
		NkString NkTexEcrireCouleur(const float32 lin[3]) {
			static const char *const H = "0123456789abcdef";
			NkString s("#");
			for (int32 k = 0; k < 3; ++k) {
				const int32 o = (int32)(Borne(NkTexVersSRGB(Borne(lin[k], 0.f, 1.f)), 0.f, 1.f) * 255.f + 0.5f);
				s.Append(H[o >> 4]);
				s.Append(H[o & 15]);
			}
			return s;
		}

		bool NkTexLireRampe(const char *s, NkVector<NkTexArret> &out, NkString *erreur) {
			out.Clear();
			const char *p = s ? s : "";
			while (*p) {
				while (*p == ' ' || *p == ';' || *p == ',' || *p == '"')
					++p;
				if (!*p)
					break;
				NkTexArret a;
				float32 ech = 1.f;
				bool chiffre = false, point = false;
				for (; (*p >= '0' && *p <= '9') || *p == '.'; ++p) {
					if (*p == '.') {
						point = true;
						continue;
					}
					chiffre = true;
					if (point) {
						ech *= 0.1f;
						a.t += ech * (float32)(*p - '0');
					} else
						a.t = a.t * 10.f + (float32)(*p - '0');
				}
				while (*p == ' ' || *p == ':')
					++p;
				if (!chiffre || !NkTexLireCouleur(p, a.c)) {
					if (erreur)
						*erreur = NkString("rampe illisible ; attendu : « 0 #101010; 0.5 #804020; 1 #ffffff »");
					return false;
				}
				++p;
				while (*p && *p != ' ' && *p != ';' && *p != ',' && *p != '"')
					++p;
				if (a.t > 1.0001f || (out.Size() && a.t < out[out.Size() - 1].t)) {
					if (erreur)
						*erreur = NkString("les positions d'une rampe vont de 0 a 1, dans l'ordre croissant");
					return false;
				}
				out.PushBack(a);
			}
			if (out.Size() < 1 || out.Size() > 32) {
				if (erreur)
					*erreur = NkString("une rampe a de 1 a 32 arrets ; exemple : « 0 #101010; 1 #ffffff »");
				return false;
			}
			return true;
		}

		const NkTexImage *NkTexCalcul::ImageDe(NkNodeId n, uint32 sortie) const {
			for (usize i = 0; i < mCases.Size(); ++i)
				if (mCases[i].id == n && sortie < NK_TEX_SORTIES_MAX && mCases[i].img[sortie].Valide())
					return &mCases[i].img[sortie];
			return nullptr;
		}

		bool NkTexCalcul::Calculer(const graph::NkNodeGraph &g, int32 taille, NkTexCartes &out, NkString *erreur, bool tout) {
			mCalcules = mRepris = 0;
			auto Refus = [&](const char *a, const char *b) {
				if (erreur) {
					*erreur = NkString(a);
					erreur->Append(b);
				}
				return false;
			};
			if (taille < 16 || taille > 4096)
				return Refus("taille hors bornes : de 16 a 4096 pixels", "");
			NkVector<NkNodeId> ordre;
			if (!g.TopoSort(ordre))
				return Refus("le graphe a un cycle", "");

			// Ce que la sortie LIT (en remontant les fils) : le reste ne coute rien.
			NkVector<NkNodeId> utiles;
			for (usize i = 0; i < ordre.Size(); ++i)
				if (const NkNode *n = g.Find(ordre[i]))
					if (Est(n->type.CStr(), "sortie"))
						utiles.PushBack(n->id);
			const bool aSortie = utiles.Size() > 0;
			for (usize i = 0; i < utiles.Size(); ++i) {
				const NkNode *n = g.Find(utiles[i]);
				for (usize k = 0; n && k < n->sockets.Size(); ++k)
					if (const graph::NkLink *l = g.IncomingOf(n->id, (int32)k)) {
						bool deja = false;
						for (usize j = 0; j < utiles.Size() && !deja; ++j)
							deja = utiles[j] == l->fromNode;
						if (!deja)
							utiles.PushBack(l->fromNode);
					}
			}

			for (usize i = 0; i < mCases.Size(); ++i)
				mCases[i].vu = false;
			mCases.Reserve(mCases.Size() + ordre.Size()); // les cases ne bougent plus pendant la boucle

			for (usize o = 0; o < ordre.Size(); ++o) {
				const NkNode *n = g.Find(ordre[o]);
				if (!n)
					continue;
				bool utile = tout;
				for (usize j = 0; j < utiles.Size() && !utile; ++j)
					utile = utiles[j] == n->id;
				if (!utile)
					continue;
				const NkTexNature *nat = NkTexTrouveNature(n->type.CStr());
				if (!nat)
					return Refus("type de noeud inconnu : ", n->type.CStr());

				Vue e;
				e.n = n;
				e.nat = nat;
				e.taille = taille;
				uint64 cle = HacheTexte(Mele(1469598103934665603ull, (uint64)taille), nat->cle);
				cle = HacheReel(cle, tuileM);
				cle = Mele(cle, sNonPeriodique ? 3u : 5u);
				for (uint32 k = 0; k < nat->nReglages; ++k) {
					const NkTexReglage &r = nat->reglages[k];
					const NkGraphValue *v = g.FindProp(n->id, r.nom);
					e.t[k] = r.texte ? r.texte : "";
					if (r.genre == NkTexGenre::NK_REEL || r.genre == NkTexGenre::NK_ENTIER) {
						e.r[k] = Borne(v && v->numbers.Size() ? v->numbers[0] : r.defaut, r.mini, r.maxi);
						if (!r.calque || r.genre == NkTexGenre::NK_REEL) // le rang d'un calque ne change pas son image
							cle = HacheReel(cle, e.r[k]);
					} else {
						if (v && v->IsSet())
							e.t[k] = v->text.CStr();
						if (r.genre == NkTexGenre::NK_CHOIX) {
							const int32 rang = (v && v->IsSet()) ? RangChoix(r.texte, e.t[k]) : 0;
							e.r[k] = (float32)(rang < 0 ? 0 : rang);
						}
						if (!r.calque || r.genre == NkTexGenre::NK_CHOIX) // ni le nom de son dossier
							cle = HacheTexte(cle, e.t[k]);
					}
				}
				for (uint32 k = 0; k < nat->nEntrees; ++k) {
					const int32 s = n->FindSocket(nat->entrees[k].nom, graph::NkSocketDir::Input);
					const graph::NkLink *l = s >= 0 ? g.IncomingOf(n->id, s) : nullptr;
					e.def[k][0] = e.def[k][1] = e.def[k][2] = nat->entrees[k].defaut;
					if (l) {
						const NkNode *src = g.Find(l->fromNode);
						const NkTexNature *ns = src ? NkTexTrouveNature(src->type.CStr()) : nullptr;
						const int32 so = ns ? ns->TrouveSortie(src->sockets[(usize)l->fromSocket].name.CStr()) : -1;
						for (usize i = 0; i < mCases.Size() && so >= 0; ++i)
							if (mCases[i].id == l->fromNode) {
								e.in[k] = &mCases[i].img[so];
								cle = Mele(Mele(cle, mCases[i].cle), (uint64)(so + 1));
							}
						if (!e.in[k])
							return Refus("entree sans image sur le noeud ", n->label.CStr());
					} else {
						if (s >= 0) {
							const NkGraphValue &d = n->sockets[(usize)s].defaultValue;
							if (d.IsSet() && d.numbers.Size() >= 3) {
								e.defCouleur[k] = true;
								for (int32 q = 0; q < 3; ++q)
									e.def[k][q] = d.numbers[(usize)q];
							} else if (d.IsSet() && d.numbers.Size())
								e.def[k][0] = d.numbers[0];
						}
						cle = Mele(cle, 0xFFull + k);
						for (int32 q = 0; q < 3; ++q)
							cle = HacheReel(cle, e.def[k][q]);
					}
				}

				// les reglages qui viennent d'une image (NkTexReglages.h)
				NkVector<Pilote> pilotes;
				if (g.FindProp(n->id, NK_TP_PRISES) && !NkTexPrisesSourdes()) {
					NkVector<NkTexPriseImage> prises;
					NkTexLirePrises(g, n->id, prises);
					for (const NkTexPriseImage &p : prises) {
						const int32 k = nat->TrouveReglage(p.reglage.CStr()), s = n->FindSocket(p.reglage.CStr(), graph::NkSocketDir::Input);
						const graph::NkLink *l = k >= 0 && s >= 0 ? g.IncomingOf(n->id, s) : nullptr;
						const NkNode *src = l ? g.Find(l->fromNode) : nullptr;
						const NkTexNature *ns = src ? NkTexTrouveNature(src->type.CStr()) : nullptr;
						const int32 so = ns ? ns->TrouveSortie(src->sockets[(usize)l->fromSocket].name.CStr()) : -1;
						Pilote q;
						for (usize i = 0; i < mCases.Size() && so >= 0; ++i)
							if (mCases[i].id == l->fromNode) {
								q.im = &mCases[i].img[so];
								cle = Mele(Mele(Mele(cle, mCases[i].cle), (uint64)(so + 1)), 0xA0ull + (uint64)k);
							}
						if (!q.im)
							continue; // une prise libre : le reglage garde son nombre
						cle = HacheReel(HacheReel(cle, p.noir), p.blanc);
						q.k = (uint32)k;
						q.noir = p.noir;
						q.blanc = p.blanc;
						q.entier = nat->reglages[k].genre == NkTexGenre::NK_ENTIER;
						pilotes.PushBack(q);
					}
					if (pilotes.Size() > 3u)
						return Refus("trois reglages au plus lisent une image sur un meme noeud : ", n->label.CStr());
				}

				int32 place = -1;
				for (usize i = 0; i < mCases.Size(); ++i)
					if (mCases[i].id == n->id)
						place = (int32)i;
				if (place >= 0 && mCases[(usize)place].cle == cle) {
					mCases[(usize)place].vu = true;
					++mRepris;
				} else {
					// Le calcul s'ecrit DANS sa case (aucune copie d'image). Les pointeurs `e.in` visent
					// d'autres cases : la reserve prise avant la boucle leur evite de bouger.
					if (place < 0) {
						place = (int32)mCases.Size();
						mCases.PushBack(Case());
					}
					Case &c = mCases[(usize)place];
					c.id = n->id;
					c.cle = cle;
					c.vu = true;
					NkString err;
					if (!(pilotes.Size() ? ExecuterPilote(e, tuileM, c.img, err, pilotes) : Executer(e, tuileM, c.img, err))) {
						c.cle = 0; // rien de bon dedans : a refaire au prochain calcul
						NkString m = n->label;
						m.Append(" : ");
						m.Append(err);
						return Refus(m.CStr(), "");
					}
					++mCalcules;
				}

				if (Est(nat->cle, "sortie")) {
					out.couleur = mCases[(usize)place].img[0];
					ParPixel(out.hauteur, taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) { p[0] = Borne(e.Gris(3, x, y), 0.f, 1.f); });
					ParPixel(out.orm, taille, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						p[0] = Borne(e.Gris(4, x, y), 0.f, 1.f);
						p[1] = Borne(e.Gris(1, x, y), 0.02f, 1.f);
						p[2] = Borne(e.Gris(2, x, y), 0.f, 1.f);
					});
					if (e.in[5])
						ParPixel(out.normale, taille, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
							for (int32 q = 0; q < 3; ++q)
								p[q] = Borne(e.Canal(5, x, y, q), 0.f, 1.f);
						});
					else
						Normale(e, 3, e.r[0], tuileM, out.normale);
				}
			}
			// les noeuds retires rendent leur memoire
			NkVector<Case> garde;
			for (usize i = 0; i < mCases.Size(); ++i)
				if (mCases[i].vu)
					garde.PushBack(mCases[i]);
			if (garde.Size() != mCases.Size())
				mCases = garde;
			return aSortie ? true : Refus("il manque un noeud sortie : « ajouter sortie »", "");
		}

		float32 NkTexRaccord(const NkTexImage &im) {
			if (!im.Valide() || im.w < 8 || im.h < 8)
				return 0.f;
			float64 bord = 0.0, dedans = 0.0;
			const int32 w = im.w, h = im.h;
			for (int32 c = 0; c < im.canaux; ++c) {
				for (int32 y = 0; y < h; ++y) {
					const float64 b = im.Canal(w - 1, y, c) - im.Canal(0, y, c), a = im.Canal(w - 2, y, c) - im.Canal(w - 1, y, c),
								  d = im.Canal(0, y, c) - im.Canal(1, y, c);
					bord += b < 0 ? -b : b;
					dedans += 0.5 * ((a < 0 ? -a : a) + (d < 0 ? -d : d));
				}
				for (int32 x = 0; x < w; ++x) {
					const float64 b = im.Canal(x, h - 1, c) - im.Canal(x, 0, c), a = im.Canal(x, h - 2, c) - im.Canal(x, h - 1, c),
								  d = im.Canal(x, 0, c) - im.Canal(x, 1, c);
					bord += b < 0 ? -b : b;
					dedans += 0.5 * ((a < 0 ? -a : a) + (d < 0 ? -d : d));
				}
			}
			// un plancher d'un demi-octet par voisin : un aplat n'a pas de couture
			const float64 plancher = 0.002 * (float64)((w + h) * im.canaux);
			return (float32)((bord + plancher) / (dedans + plancher));
		}

	} // namespace textures
} // namespace nkentseu
