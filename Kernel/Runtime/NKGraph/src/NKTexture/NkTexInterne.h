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

		/**
		 * @brief Les familles de noeuds, dans l'ordre du catalogue (chacune dans son fichier).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille des formes (NkTexNoeudsFormes.cpp).
		 */
		const NkTexNature *NkTexNoeudsFormes(uint32 &n);
		/**
		 * @brief La famille des bruits du catalogue (NkTexNoeudsBruits.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexNature *NkTexNoeudsBruits(uint32 &n);
		/**
		 * @brief La famille de base du catalogue (NkTexNoeudsBase.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexNature *NkTexNoeudsBase(uint32 &n);
		/**
		 * @brief La famille des deformations du catalogue (NkTexNoeudsDeformer.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexNature *NkTexNoeudsDeformer(uint32 &n);
		/**
		 * @brief La famille du relief du catalogue (NkTexNoeudsRelief.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexNature *NkTexNoeudsRelief(uint32 &n);
		/**
		 * @brief La famille de la couleur du catalogue (NkTexNoeudsCouleur.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexNature *NkTexNoeudsCouleur(uint32 &n);
		/**
		 * @brief La famille des melanges du catalogue (NkTexNoeudsMelange.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexNature *NkTexNoeudsMelange(uint32 &n);

		namespace texcalcul {
			constexpr float32 kPi = 3.14159265f;
			extern bool gNonPeriodique; ///< la contre-epreuve du raccord

			/**
			 * @brief L'entier inferieur ou egal (vers moins l'infini, meme pour un negatif).
			 * @param x Le reel.
			 * @return Le plancher de `x`.
			 */
			inline int32 Plancher(float32 x) {
				const int32 i = (int32)x;
				return (x < (float32)i) ? i - 1 : i;
			}
			/**
			 * @brief La partie fractionnaire, toujours dans [0, 1) : replie une coordonnee sur la tuile.
			 * @param x Le reel.
			 * @return x - Plancher(x).
			 */
			inline float32 Frac(float32 x) {
				return x - (float32)Plancher(x);
			}
			/**
			 * @brief Le reste positif de a par p, meme pour un `a` negatif.
			 * @param a Le dividende.
			 * @param p Le diviseur, positif.
			 * @return Le reste, de 0 a p - 1.
			 */
			inline int32 ModVrai(int32 a, int32 p) {
				const int32 r = a % p;
				return r < 0 ? r + p : r;
			}
			/**
			 * @brief Replie une case de grille sur la tuile (ModVrai) ; sous la contre-epreuve NkTexMutationNonPeriodique, ne replie pas.
			 * @param a La case.
			 * @param p Le nombre de cases de la tuile.
			 * @return La case repliee, ou `a` tel quel sous la contre-epreuve.
			 */
			inline int32 Mod(int32 a, int32 p) {
				return gNonPeriodique ? a : ModVrai(a, p);
			}
			/**
			 * @brief Borne une valeur entre deux limites.
			 * @param x La valeur.
			 * @param a La limite basse.
			 * @param b La limite haute.
			 * @return `x` ramene dans [a, b].
			 */
			inline float32 Borne(float32 x, float32 a, float32 b) {
				return x < a ? a : (x > b ? b : x);
			}
			/**
			 * @brief La valeur absolue.
			 * @param x Le reel.
			 * @return |x|.
			 */
			inline float32 Absolu(float32 x) {
				return x < 0.f ? -x : x;
			}
			/**
			 * @brief La courbe de lissage quintique 6t^5 - 15t^4 + 10t^3 (pentes et courbures nulles en 0 et 1).
			 * @param t La position, de 0 a 1.
			 * @return La valeur lissee.
			 */
			inline float32 Lisse(float32 t) {
				return t * t * t * (t * (t * 6.f - 15.f) + 10.f);
			}
			/**
			 * @brief Une marche douce (smoothstep) de 0 en `a` a 1 en `b` ; si a == b, un seuil net.
			 * @param a Le debut de la marche.
			 * @param b Sa fin.
			 * @param x La valeur.
			 * @return 0 avant `a`, 1 apres `b`, la courbe 3t^2 - 2t^3 entre les deux.
			 */
			inline float32 Marche(float32 a, float32 b, float32 x) {
				if (a == b)
					return x < a ? 0.f : 1.f; // un seuil net, jamais une division par zero
				const float32 t = Borne((x - a) / (b - a), 0.f, 1.f);
				return t * t * (3.f - 2.f * t);
			}
			/**
			 * @brief L'interpolation lineaire entre deux valeurs.
			 * @param a La valeur en t = 0.
			 * @param b La valeur en t = 1.
			 * @param t La part de `b`.
			 * @return a + (b - a) t.
			 */
			inline float32 Melange(float32 a, float32 b, float32 t) {
				return a + (b - a) * t;
			}
			/**
			 * @brief Le hachage entier d'une case de grille : le hasard reproductible des bruits.
			 * @param x La colonne de la case.
			 * @param y Sa ligne.
			 * @param seed La graine.
			 * @return Un entier de 32 bits.
			 */
			inline uint32 Hache(int32 x, int32 y, uint32 graine) {
				uint32 h = (uint32)x * 374761393u + (uint32)y * 668265263u + graine * 2246822519u;
				h = (h ^ (h >> 13)) * 1274126177u;
				return h ^ (h >> 16);
			}
			/**
			 * @brief Un hasard reproductible dans [0, 1) pour une case de grille (24 bits de Hache).
			 * @param x La colonne de la case.
			 * @param y Sa ligne.
			 * @param g La graine.
			 * @return La valeur, de 0 a 1 (1 exclu).
			 */
			inline float32 Alea(int32 x, int32 y, uint32 g) {
				return (float32)(Hache(x, y, g) & 0xFFFFFFu) / 16777216.f;
			}
			/**
			 * @brief Un bruit de valeurs, de 0 a 1 : un hasard par coin de grille, interpole par Lisse ; replie sur la tuile.
			 * @param u La position horizontale, en fraction de tuile.
			 * @param v La position verticale, en fraction de tuile.
			 * @param px Le nombre de cases sur la largeur.
			 * @param py Le nombre de cases sur la hauteur.
			 * @param g La graine.
			 * @return La valeur du bruit.
			 */
			inline float32 Valeur(float32 u, float32 v, int32 px, int32 py, uint32 g) {
				const float32 x = u * (float32)px, y = v * (float32)py;
				const int32 x0 = Plancher(x), y0 = Plancher(y);
				const float32 fx = Lisse(x - (float32)x0), fy = Lisse(y - (float32)y0);
				const int32 a = Mod(x0, px), b = Mod(x0 + 1, px), c = Mod(y0, py), d = Mod(y0 + 1, py);
				return Melange(Melange(Alea(a, c, g), Alea(b, c, g), fx), Melange(Alea(a, d, g), Alea(b, d, g), fx), fy);
			}
			/**
			 * @brief Des octaves de Valeur sommees (chacune deux fois plus fine et deux fois plus faible), ramenees a 0..1.
			 * @param u La position horizontale, en fraction de tuile.
			 * @param v La position verticale, en fraction de tuile.
			 * @param px Le nombre de cases de la premiere octave, sur la largeur.
			 * @param py Le meme, sur la hauteur.
			 * @param octaves Le nombre d'octaves (1 au moins).
			 * @param g La graine.
			 * @return La valeur du bruit.
			 */
			inline float32 Fbm(float32 u, float32 v, int32 px, int32 py, int32 octaves, uint32 g) {
				float32 s = 0.f, amp = 0.5f, tot = 0.f;
				for (int32 o = 0; o < octaves; ++o) {
					s += amp * Valeur(u, v, px << o, py << o, g + (uint32)o * 101u);
					tot += amp;
					amp *= 0.5f;
				}
				return s / tot;
			}

			/**
			 * @brief Un bruit de PENTES, de -1 a 1 : chaque coin de la grille tire une direction, pas une valeur. Ses bosses ne
			 * s'alignent pas sur la grille (Valeur fait des carres des qu'on en suit les cretes).
			 * @param u La position horizontale, en fraction de tuile.
			 * @param v La position verticale, en fraction de tuile.
			 * @param px Le nombre de cases sur la largeur.
			 * @param py Le nombre de cases sur la hauteur.
			 * @param g La graine.
			 * @return La valeur du bruit.
			 */
			inline float32 Pentes(float32 u, float32 v, int32 px, int32 py, uint32 g) {
				const float32 x = u * (float32)px, y = v * (float32)py;
				const int32 x0 = Plancher(x), y0 = Plancher(y);
				const float32 fx = x - (float32)x0, fy = y - (float32)y0;
				auto Coin = [&](int32 i, int32 j) {
					const float32 t = 2.f * kPi * Alea(Mod(x0 + i, px), Mod(y0 + j, py), g);
					return (fx - (float32)i) * math::NkCos(t) + (fy - (float32)j) * math::NkSin(t);
				};
				const float32 a = Lisse(fx), b = Lisse(fy);
				return 1.41421356f * Melange(Melange(Coin(0, 0), Coin(1, 0), a), Melange(Coin(0, 1), Coin(1, 1), a), b);
			}

			/**
			 * @brief Les lignes d'une image, partagees entre les coeurs. Chaque ligne n'ecrit que
			 * chez elle : le resultat ne depend pas de l'ordre.
			 * @param h Le nombre de lignes ; sous 64, ou sans deux coeurs, elles se font sur ce fil.
			 * @param f L'appel `f(y)` pour chaque ligne.
			 */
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

			/**
			 * @brief Ce qu'un noeud voit : ses entrees (ou leur constante) et ses reglages.
			 * @ingroup NKTexture
			 */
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
					const NkTexImage *pim[NK_TEX_REGLAGES_MAX] = {}; ///< l'image branchee sur un reglage (semeurs seulement)
					float32 pnoir[NK_TEX_REGLAGES_MAX] = {}, pblanc[NK_TEX_REGLAGES_MAX] = {};

					/**
					 * @brief Le reglage `k` a l'endroit (u, v) : son nombre, ou ce que dit l'image branchee dessus.
					 * @param k Le rang du reglage.
					 * @param u La position horizontale, en fraction de tuile.
					 * @param v La position verticale.
					 * @return Le nombre du reglage, ou, si une image y est branchee, le melange de ses bornes noir et blanc selon le gris lu, borne au reglage.
					 */
					float32 Au(uint32 k, float32 u, float32 v) const {
						if (!pim[k])
							return r[k];
						const NkTexImage &m = *pim[k];
						const float32 g = Borne(m.Gris(ModVrai(Plancher(u * (float32)m.w), m.w), ModVrai(Plancher(v * (float32)m.h), m.h)), 0.f, 1.f);
						return Borne(Melange(pnoir[k], pblanc[k], g), nat->reglages[k].mini, nat->reglages[k].maxi);
					}
					/**
					 * @brief Le plus grand que ce reglage peut valoir.
					 * @param k Le rang du reglage.
					 * @return Le nombre du reglage, ou la plus grande de ses deux bornes si une image y est branchee.
					 */
					float32 AuPlus(uint32 k) const {
						return !pim[k] ? r[k] : Borne(pnoir[k] > pblanc[k] ? pnoir[k] : pblanc[k], nat->reglages[k].mini, nat->reglages[k].maxi);
					}

					/**
					 * @brief Le gris de l'entree `k` au pixel (x, y), ou sa constante si rien n'y est branche.
					 * @param k Le rang de l'entree.
					 * @param x La colonne.
					 * @param y La ligne.
					 * @return La valeur grise.
					 */
					float32 Gris(uint32 k, int32 x, int32 y) const {
						return in[k] ? in[k]->Gris(x, y) : def[k][0];
					}
					/**
					 * @brief Un canal de l'entree `k` au pixel (x, y), ou celui de sa constante.
					 * @param k Le rang de l'entree.
					 * @param x La colonne.
					 * @param y La ligne.
					 * @param c Le canal, de 0 a 2.
					 * @return La valeur du canal.
					 */
					float32 Canal(uint32 k, int32 x, int32 y, int32 c) const {
						return in[k] ? in[k]->Canal(x, y, c) : def[k][defCouleur[k] ? c : 0];
					}
					/**
					 * @brief Le nombre de canaux de l'entree `k`.
					 * @param k Le rang de l'entree.
					 * @return 1 ou 3 : ceux de l'image branchee, ou ceux de la constante.
					 */
					int32 Canaux(uint32 k) const {
						return in[k] ? in[k]->canaux : (defCouleur[k] ? 3 : 1);
					}
					/**
					 * @brief Bilineaire et replie : (u, v) en fraction de tuile.
					 * @param k Le rang de l'entree.
					 * @param u La position horizontale, en fraction de tuile.
					 * @param v La position verticale.
					 * @param c Le canal.
					 * @return La valeur interpolee, ou la constante de l'entree.
					 */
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
					/**
					 * @brief Le gris au meme endroit (la luminance d'une couleur).
					 * @param k Le rang de l'entree.
					 * @param u La position horizontale, en fraction de tuile.
					 * @param v La position verticale.
					 * @return Le gris interpole.
					 */
					float32 LireGris(uint32 k, float32 u, float32 v) const {
						if (Canaux(k) == 1)
							return Lire(k, u, v, 0);
						return 0.2126f * Lire(k, u, v, 0) + 0.7152f * Lire(k, u, v, 1) + 0.0722f * Lire(k, u, v, 2);
					}
					/**
					 * @brief Le reglage `k` lu comme une graine.
					 * @param k Le rang du reglage.
					 * @return Son nombre en entier ; 0 s'il est negatif.
					 */
					uint32 Graine(uint32 k) const {
						return (uint32)(r[k] < 0.f ? 0.f : r[k]);
					}
					/**
					 * @brief Le reglage `k` lu comme un entier (ou le rang d'un choix).
					 * @param k Le rang du reglage.
					 * @return Son nombre, tronque.
					 */
					int32 Entier(uint32 k) const {
						return (int32)r[k];
					}
			};

			/**
			 * @brief UNE PARTIE DES PIXELS (16/12/2026) : quand une image pilote un reglage, le noeud se calcule une fois par
			 * niveau, et seulement la ou ce niveau sert (poids non nul). Nul le reste du temps : rien ne change.
			 * @return Les poids poses sur ce fil (un par pixel), ou nullptr.
			 */
			const float32 *PoidsCourants();
			/**
			 * @brief Pose les poids de ce fil (voir PoidsCourants).
			 * @param p Un poids par pixel, ou nullptr pour tout calculer.
			 */
			void PoserPoids(const float32 *p);
			/**
			 * @brief Une passe interieure (un flou en deux temps) a besoin de TOUS ses pixels.
			 * @ingroup NKTexture
			 */
			struct SansMasque {
					/** @brief Les poids poses avant la passe, rendus a la fin. */
					const float32 *avant = PoidsCourants();
					/**
					 * @brief Ote les poids de ce fil : la passe calcule tous ses pixels.
					 */
					SansMasque() {
						PoserPoids(nullptr);
					}
					/**
					 * @brief Repose les poids d'avant la passe.
					 */
					~SansMasque() {
						PoserPoids(avant);
					}
			};

			/**
			 * @brief Remplit une image `size` x `size` : `f(x, y, u, v, p)` est appele au centre de chaque pixel
			 * ((u, v) en fraction de tuile) et ecrit ses canaux dans `p`. Avec des poids poses, seuls les pixels de poids non nul
			 * sont calcules. Les lignes se partagent entre les coeurs (Lignes).
			 * @param o L'image a remplir ; elle est creee a la taille voulue.
			 * @param size Le cote, en pixels.
			 * @param channels Le nombre de canaux (1 ou 3).
			 * @param f L'appel par pixel.
			 */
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
			/**
			 * @brief Deux ou trois gris d'un coup : `f(u, v, s)` remplit s[0], s[1], s[2], un par sortie du noeud.
			 * @param e Ce que voit le noeud ; sa taille et son nombre de sorties.
			 * @param o Les images de sortie, une par sortie du noeud, toutes grises.
			 * @param f L'appel `f(u, v, s)`.
			 */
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

			/**
			 * @brief Deux textes sont-ils egaux, caractere pour caractere ?
			 * @param a Le premier texte.
			 * @param b Le second.
			 * @return true s'ils sont identiques.
			 */
			bool Est(const char *a, const char *b);

			/**
			 * @brief Autant de canaux que l'entree 0 : une image deplacee reste en gris, ou en couleur. `f(x, y, u, v, p, n)`.
			 * @param e Ce que voit le noeud.
			 * @param o L'image a remplir.
			 * @param f L'appel par pixel.
			 */
			template <typename F> void ParPixelComme(const Vue &e, NkTexImage &o, const F &f) {
				const int32 n = e.Canaux(0);
				ParPixel(o, e.taille, n, [&](int32 x, int32 y, float32 u, float32 v, float32 *p) { f(x, y, u, v, p, n); });
			}
			/**
			 * @brief La distance (en fraction de tuile, `scope` au plus) au plus proche point blanc de l'entree `k`
			 * (au-dessus de `threshold`), ou au plus proche point noir si `inside`. Repliee : la tuile suivante compte.
			 * @param e Ce que voit le noeud.
			 * @param k Le rang de l'entree.
			 * @param threshold Le seuil du blanc.
			 * @param inside Vrai : la distance au plus proche point noir.
			 * @param scope La distance la plus grande, en fraction de tuile.
			 * @param o Recoit l'image des distances.
			 */
			void Distances(const Vue &e, uint32 k, float32 seuil, bool dedans, float32 portee, NkTexImage &o);
			/**
			 * @brief Le gris de l'entree `k`, adouci (gaussien, `sigma` en fraction de tuile), tous ses pixels.
			 * @param e Ce que voit le noeud.
			 * @param k Le rang de l'entree.
			 * @param sigma L'ecart type, en fraction de tuile.
			 * @param o Recoit l'image adoucie.
			 */
			void FlouGris(const Vue &e, uint32 k, float32 sigma, NkTexImage &o);
		} // namespace texcalcul

	} // namespace textures
} // namespace nkentseu
