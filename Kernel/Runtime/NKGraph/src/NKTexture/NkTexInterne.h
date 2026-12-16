#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexInterne.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// CE QUE LES CALCULS DES NOEUDS PARTAGENT (16/12/2026) : le hasard, les bruits, les lignes reparties entre les coeurs,
// et ce qu'un noeud voit de ses entrees et de ses reglages. Deplace de NkTexGraphe.cpp, sans y changer un calcul.
//
// AJOUTER UN NOEUD : une ligne de catalogue ET son calcul, dans le fichier de sa famille (NkTexNoeuds*.cpp). Le champ
// `calcul` de sa nature suffit : l'ecran, les commandes, l'assistant et le banc lisent le meme catalogue.
//   - tout se replie sur le carre unite : une coordonnee passe par Frac, une case par Mod ;
//   - les longueurs sont des fractions de tuile, jamais des pixels ;
//   - une boucle sur les pixels passe par ParPixel (elle respecte une image branchee sur un reglage) ; une passe
//     interieure, qui a besoin de toute son image, s'ouvre sous `const SansMasque tout;`.

#include "NKMath/NkFunctions.h"
#include "NKTexture/NkTexGraphe.h"
#include "NKThreading/NkThreadPool.h"

namespace nkentseu {
	namespace textures {

		/// Les familles de noeuds, dans l'ordre du catalogue (chacune dans son fichier).
		const NkTexNature *NkTexNoeudsFormes(uint32 &n);
		const NkTexNature *NkTexNoeudsBruits(uint32 &n);

		namespace texcalcul {
			constexpr float32 kPi = 3.14159265f;
			extern bool gNonPeriodique; ///< la contre-epreuve du raccord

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
				return gNonPeriodique ? a : ModVrai(a, p);
			}
			inline float32 Borne(float32 x, float32 a, float32 b) {
				return x < a ? a : (x > b ? b : x);
			}
			inline float32 Absolu(float32 x) {
				return x < 0.f ? -x : x;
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
			inline float32 Valeur(float32 u, float32 v, int32 px, int32 py, uint32 g) {
				const float32 x = u * (float32)px, y = v * (float32)py;
				const int32 x0 = Plancher(x), y0 = Plancher(y);
				const float32 fx = Lisse(x - (float32)x0), fy = Lisse(y - (float32)y0);
				const int32 a = Mod(x0, px), b = Mod(x0 + 1, px), c = Mod(y0, py), d = Mod(y0 + 1, py);
				return Melange(Melange(Alea(a, c, g), Alea(b, c, g), fx), Melange(Alea(a, d, g), Alea(b, d, g), fx), fy);
			}
			inline float32 Fbm(float32 u, float32 v, int32 px, int32 py, int32 octaves, uint32 g) {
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
					const graph::NkNode *n = nullptr;
					const NkTexNature *nat = nullptr;
					int32 taille = 0;
					float32 instant = 0.f; ///< en secondes ; lu par les seuls noeuds `nat->temps`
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
						return Melange(Melange(m.Canal(xa, ya, c), m.Canal(xb, ya, c), fx), Melange(m.Canal(xa, yb, c), m.Canal(xb, yb, c), fx), fy);
					}
					/// Le gris au meme endroit (la luminance d'une couleur).
					float32 LireGris(uint32 k, float32 u, float32 v) const {
						if (Canaux(k) == 1)
							return Lire(k, u, v, 0);
						return 0.2126f * Lire(k, u, v, 0) + 0.7152f * Lire(k, u, v, 1) + 0.0722f * Lire(k, u, v, 2);
					}
					uint32 Graine(uint32 k) const {
						return (uint32)(r[k] < 0.f ? 0.f : r[k]);
					}
					int32 Entier(uint32 k) const {
						return (int32)r[k];
					}
			};

			/// UNE PARTIE DES PIXELS (16/12/2026) : quand une image pilote un reglage, le noeud se calcule une fois par
			/// niveau, et seulement la ou ce niveau sert (poids non nul). Nul le reste du temps : rien ne change.
			const float32 *PoidsCourants();
			void PoserPoids(const float32 *p);
			/// Une passe interieure (un flou en deux temps) a besoin de TOUS ses pixels.
			struct SansMasque {
					const float32 *avant = PoidsCourants();
					SansMasque() {
						PoserPoids(nullptr);
					}
					~SansMasque() {
						PoserPoids(avant);
					}
			};

			/// Un gris calcule au centre de chaque pixel.
			template <typename F> void ParPixel(NkTexImage &o, int32 taille, int32 canaux, const F &f) {
				o.Creer(taille, taille, canaux);
				float32 *px = o.px.Data();
				if (const float32 *poids = PoidsCourants()) {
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
			/// Deux ou trois gris d'un coup : `f(u, v, s)` remplit s[0], s[1], s[2], un par sortie du noeud.
			template <typename F> void ParPixelGris(const Vue &e, NkTexImage *o, const F &f) {
				const int32 T = e.taille;
				const uint32 nb = e.nat->nSorties;
				for (uint32 k = 1; k < nb; ++k)
					o[k].Creer(T, T, 1);
				ParPixel(o[0], T, 1, [&](int32 x, int32 y, float32 u, float32 v, float32 *p) {
					float32 s[NK_TEX_SORTIES_MAX] = {};
					f(u, v, s);
					p[0] = s[0];
					for (uint32 k = 1; k < nb; ++k)
						o[k].px[(usize)(y * T + x)] = s[k];
				});
			}

			bool Est(const char *a, const char *b);
		} // namespace texcalcul

	} // namespace textures
} // namespace nkentseu
