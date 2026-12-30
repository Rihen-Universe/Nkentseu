/**
 * @file NkTexInternal.h
 * @brief CE QUE LES CALCULS DES NOEUDS PARTAGENT (16/12/2026) : le hasard, les bruits, les lignes reparties entre les coeurs,
 *        et ce qu'un noeud voit de ses entrees et de ses reglages. Deplace de NkTexGraph.cpp, sans y changer un calcul.
 * @details AJOUTER UN NOEUD : une ligne de catalogue ET son calcul, dans le fichier de sa famille (NkTex*Nodes.cpp). Le champ
 *          `calc` de sa nature suffit : l'ecran, les commandes, l'assistant et le banc lisent le meme catalogue.
 *            - tout se replie sur le carre unite : une coordonnee passe par Frac, une case par Mod ;
 *            - les longueurs sont des fractions de tuile, jamais des pixels ;
 *            - une boucle sur les pixels passe par ForEachPixel (elle respecte une image branchee sur un reglage) ; une passe
 *              interieure, qui a besoin de toute son image, s'ouvre sous `const WithoutMask tout;`.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXINTERNAL_H__
#define __NKENTSEU_NKGRAPH_NKTEXINTERNAL_H__

#include "NKMath/NkFunctions.h"
#include "NKTexture/NkTexGraph.h"
#include "NKThreading/NkThreadPool.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @fn NkTexShapeNodes
		 * @brief La famille des formes du catalogue (NkTexShapeNodes.cpp). Les familles qui suivent sont dans
		 * l'ordre du catalogue, chacune dans son fichier.
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexKind *NkTexShapeNodes(uint32 &n);
		/**
		 * @fn NkTexNoiseNodes
		 * @brief La famille des bruits du catalogue (NkTexNoiseNodes.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexKind *NkTexNoiseNodes(uint32 &n);
		/**
		 * @fn NkTexBaseNodes
		 * @brief La famille de base du catalogue (NkTexBaseNodes.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexKind *NkTexBaseNodes(uint32 &n);
		/**
		 * @fn NkTexDeformNodes
		 * @brief La famille des deformations du catalogue (NkTexDeformNodes.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexKind *NkTexDeformNodes(uint32 &n);
		/**
		 * @fn NkTexReliefNodes
		 * @brief La famille du relief du catalogue (NkTexReliefNodes.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexKind *NkTexReliefNodes(uint32 &n);
		/**
		 * @fn NkTexColorNodes
		 * @brief La famille de la couleur du catalogue (NkTexColorNodes.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexKind *NkTexColorNodes(uint32 &n);
		/**
		 * @fn NkTexBlendNodes
		 * @brief La famille des melanges du catalogue (NkTexBlendNodes.cpp).
		 * @param n Recoit le nombre de types de la famille.
		 * @return Le tableau des types de la famille.
		 */
		const NkTexKind *NkTexBlendNodes(uint32 &n);

		namespace texcompute {
			/// @brief Pi, pour les calculs des noeuds.
			constexpr float32 kPi = 3.14159265f;
			extern bool gNotPeriodic; ///< la contre-epreuve du raccord

			/**
			 * @fn Floor
			 * @brief L'entier inferieur ou egal (vers moins l'infini, meme pour un negatif).
			 * @param x Le reel.
			 * @return Le plancher de `x`.
			 */
			inline int32 Floor(float32 x) {
				const int32 i = (int32)x;
				return (x < (float32)i) ? i - 1 : i;
			}

			/**
			 * @fn Frac
			 * @brief La partie fractionnaire, toujours dans [0, 1) : replie une coordonnee sur la tuile.
			 * @param x Le reel.
			 * @return x - Plancher(x).
			 */
			inline float32 Frac(float32 x) {
				return x - (float32)Floor(x);
			}

			/**
			 * @fn PositiveMod
			 * @brief Le reste positif de a par p, meme pour un `a` negatif.
			 * @param a Le dividende.
			 * @param p Le diviseur, positif.
			 * @return Le reste, de 0 a p - 1.
			 */
			inline int32 PositiveMod(int32 a, int32 p) {
				const int32 r = a % p;
				return r < 0 ? r + p : r;
			}

			/**
			 * @fn Mod
			 * @brief Replie une case de grille sur la tuile (PositiveMod) ; sous la contre-epreuve
			 * NkTexMutationNonPeriodic, ne replie pas.
			 * @param a La case.
			 * @param p Le nombre de cases de la tuile.
			 * @return La case repliee, ou `a` tel quel sous la contre-epreuve.
			 */
			inline int32 Mod(int32 a, int32 p) {
				return gNotPeriodic ? a : PositiveMod(a, p);
			}

			/**
			 * @fn Clamp
			 * @brief Borne une valeur entre deux limites.
			 * @param x La valeur.
			 * @param a La limite basse.
			 * @param b La limite haute.
			 * @return `x` ramene dans [a, b].
			 */
			inline float32 Clamp(float32 x, float32 a, float32 b) {
				return x < a ? a : (x > b ? b : x);
			}

			/**
			 * @fn Absolute
			 * @brief La valeur absolue.
			 * @param x Le reel.
			 * @return |x|.
			 */
			inline float32 Absolute(float32 x) {
				return x < 0.f ? -x : x;
			}

			/**
			 * @fn Smooth
			 * @brief La courbe de lissage quintique 6t^5 - 15t^4 + 10t^3 (pentes et courbures nulles en 0 et 1).
			 * @param t La position, de 0 a 1.
			 * @return La valeur lissee.
			 */
			inline float32 Smooth(float32 t) {
				return t * t * t * (t * (t * 6.f - 15.f) + 10.f);
			}

			/**
			 * @fn SmoothStep
			 * @brief Une marche douce (smoothstep) de 0 en `a` a 1 en `b` ; si a == b, un seuil net.
			 * @param a Le debut de la marche.
			 * @param b Sa fin.
			 * @param x La valeur.
			 * @return 0 avant `a`, 1 apres `b`, la courbe 3t^2 - 2t^3 entre les deux.
			 */
			inline float32 SmoothStep(float32 a, float32 b, float32 x) {
				if (a == b)
					return x < a ? 0.f : 1.f; // un seuil net, jamais une division par zero
				const float32 t = Clamp((x - a) / (b - a), 0.f, 1.f);
				return t * t * (3.f - 2.f * t);
			}

			/**
			 * @fn Blend
			 * @brief L'interpolation lineaire entre deux valeurs.
			 * @param a La valeur en t = 0.
			 * @param b La valeur en t = 1.
			 * @param t La part de `b`.
			 * @return a + (b - a) t.
			 */
			inline float32 Blend(float32 a, float32 b, float32 t) {
				return a + (b - a) * t;
			}

			/**
			 * @fn Hash
			 * @brief Le hachage entier d'une case de grille : le hasard reproductible des bruits.
			 * @param x La colonne de la case.
			 * @param y Sa ligne.
			 * @param seed La graine.
			 * @return Un entier de 32 bits.
			 */
			inline uint32 Hash(int32 x, int32 y, uint32 seed) {
				uint32 h = (uint32)x * 374761393u + (uint32)y * 668265263u + seed * 2246822519u;
				h = (h ^ (h >> 13)) * 1274126177u;
				return h ^ (h >> 16);
			}

			/**
			 * @fn Random
			 * @brief Un hasard reproductible dans [0, 1) pour une case de grille (24 bits de Hash).
			 * @param x La colonne de la case.
			 * @param y Sa ligne.
			 * @param g La graine.
			 * @return La valeur, de 0 a 1 (1 exclu).
			 */
			inline float32 Random(int32 x, int32 y, uint32 g) {
				return (float32)(Hash(x, y, g) & 0xFFFFFFu) / 16777216.f;
			}

			/**
			 * @fn ValueNoise
			 * @brief Un bruit de valeurs, de 0 a 1 : un hasard par coin de grille, interpole par Smooth ; replie sur la
			 * tuile.
			 * @param u La position horizontale, en fraction de tuile.
			 * @param v La position verticale, en fraction de tuile.
			 * @param px Le nombre de cases sur la largeur.
			 * @param py Le nombre de cases sur la hauteur.
			 * @param g La graine.
			 * @return La valeur du bruit.
			 */
			inline float32 ValueNoise(float32 u, float32 v, int32 px, int32 py, uint32 g) {
				const float32 x = u * (float32)px, y = v * (float32)py;
				const int32 x0 = Floor(x), y0 = Floor(y);
				const float32 fx = Smooth(x - (float32)x0), fy = Smooth(y - (float32)y0);
				const int32 a = Mod(x0, px), b = Mod(x0 + 1, px), c = Mod(y0, py), d = Mod(y0 + 1, py);
				return Blend(Blend(Random(a, c, g), Random(b, c, g), fx), Blend(Random(a, d, g), Random(b, d, g), fx),
							 fy);
			}

			/**
			 * @fn Fbm
			 * @brief Des octaves de ValueNoise sommees (chacune deux fois plus fine et deux fois plus faible), ramenees
			 * a 0..1.
			 * @param u La position horizontale, en fraction de tuile.
			 * @param v La position verticale, en fraction de tuile.
			 * @param px Le nombre de cases de la premiere octave, sur la largeur.
			 * @param py Le meme, sur la hauteur.
			 * @param octaves Le nombre d'octaves (1 au moins).
			 * @param g La graine.
			 * @return La valeur du bruit.
			 */
			inline float32 Fbm(float32 u, float32 v, int32 px, int32 py, int32 octaves, uint32 g) {
				float32 s = 0.f, amp = 0.5f, total = 0.f;
				for (int32 o = 0; o < octaves; ++o) {
					s += amp * ValueNoise(u, v, px << o, py << o, g + (uint32)o * 101u);
					total += amp;
					amp *= 0.5f;
				}
				return s / total;
			}

			/**
			 * @fn GradientNoise
			 * @brief Un bruit de PENTES, de -1 a 1 : chaque coin de la grille tire une direction, pas une valeur. Ses
			 * bosses ne s'alignent pas sur la grille (ValueNoise fait des carres des qu'on en suit les cretes).
			 * @param u La position horizontale, en fraction de tuile.
			 * @param v La position verticale, en fraction de tuile.
			 * @param px Le nombre de cases sur la largeur.
			 * @param py Le nombre de cases sur la hauteur.
			 * @param g La graine.
			 * @return La valeur du bruit.
			 */
			inline float32 GradientNoise(float32 u, float32 v, int32 px, int32 py, uint32 g) {
				const float32 x = u * (float32)px, y = v * (float32)py;
				const int32 x0 = Floor(x), y0 = Floor(y);
				const float32 fx = x - (float32)x0, fy = y - (float32)y0;
				auto Corner = [&](int32 i, int32 j) {
					const float32 t = 2.f * kPi * Random(Mod(x0 + i, px), Mod(y0 + j, py), g);
					return (fx - (float32)i) * math::NkCos(t) + (fy - (float32)j) * math::NkSin(t);
				};
				const float32 a = Smooth(fx), b = Smooth(fy);
				return 1.41421356f *
					   Blend(Blend(Corner(0, 0), Corner(1, 0), a), Blend(Corner(0, 1), Corner(1, 1), a), b);
			}

			/**
			 * @fn ParallelRows
			 * @brief Les lignes d'une image, partagees entre les coeurs. Chaque ligne n'ecrit que
			 * chez elle : le resultat ne depend pas de l'ordre.
			 * @param h Le nombre de lignes ; sous 64, ou sans deux coeurs, elles se font sur ce fil.
			 * @param f L'appel `f(y)` pour chaque ligne.
			 */
			template <typename F> void ParallelRows(int32 h, const F &f) {
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				if (h < 64 || pool.GetNumWorkers() < 2) {
					for (int32 y = 0; y < h; ++y)
						f(y);
					return;
				}
				auto one = [&f](nk_size y) {
					// Appelle f pour une ligne de l'image.
					f((int32)y);
				};
				pool.ParallelFor((nk_size)h, one, 8);
				pool.Join();
			}

			/**
			 * @struct View
			 * @brief Ce qu'un noeud voit : ses entrees (ou leur constante) et ses reglages.
			 * @ingroup NKTexture
			 */
			struct View {
					const graph::NkNode *n = nullptr; ///< le noeud calcule
					const NkTexKind *nat = nullptr; ///< son type
					int32 size = 0; ///< le cote de l'image, en pixels
					float32 instant = 0.f; ///< en secondes ; lu par les seuls noeuds `nat->temps`
					const NkTexImage *in[NK_TEX_INPUTS_MAX] = {}; ///< les images des entrees ; nul : entree libre
					float32 def[NK_TEX_INPUTS_MAX][3] = {}; ///< la constante d'une entree libre
					bool defColor[NK_TEX_INPUTS_MAX] = {}; ///< cette constante est une couleur
					float32 r[NK_TEX_SETTINGS_MAX] = {}; ///< nombre, ou rang du choix
					const char *t[NK_TEX_SETTINGS_MAX] = {}; ///< le texte des reglages
					const NkTexImage *pim[NK_TEX_SETTINGS_MAX] =
						{}; ///< l'image branchee sur un reglage (semeurs seulement)
					/// @brief les bornes noire et blanche, par reglage
					float32 pblack[NK_TEX_SETTINGS_MAX] = {}, pwhite[NK_TEX_SETTINGS_MAX] = {};

					/**
					 * @fn At
					 * @brief Le reglage `k` a l'endroit (u, v) : son nombre, ou ce que dit l'image branchee dessus.
					 * @param k Le rang du reglage.
					 * @param u La position horizontale, en fraction de tuile.
					 * @param v La position verticale.
					 * @return Le nombre du reglage, ou, si une image y est branchee, le melange de ses bornes noir et
					 * blanc selon le gris lu, borne au reglage.
					 */
					float32 At(uint32 k, float32 u, float32 v) const {
						if (!pim[k])
							return r[k];
						const NkTexImage &m = *pim[k];
						const float32 g = Clamp(m.Gray(PositiveMod(Floor(u * (float32)m.w), m.w),
													   PositiveMod(Floor(v * (float32)m.h), m.h)),
												0.f, 1.f);
						return Clamp(Blend(pblack[k], pwhite[k], g), nat->settings[k].minimum,
									 nat->settings[k].maximum);
					}

					/**
					 * @fn MaxAt
					 * @brief Le plus grand que ce reglage peut valoir.
					 * @param k Le rang du reglage.
					 * @return Le nombre du reglage, ou la plus grande de ses deux bornes si une image y est branchee.
					 */
					float32 MaxAt(uint32 k) const {
						return !pim[k] ? r[k]
									   : Clamp(pblack[k] > pwhite[k] ? pblack[k] : pwhite[k], nat->settings[k].minimum,
											   nat->settings[k].maximum);
					}

					/**
					 * @fn Gray
					 * @brief Le gris de l'entree `k` au pixel (x, y), ou sa constante si rien n'y est branche.
					 * @param k Le rang de l'entree.
					 * @param x La colonne.
					 * @param y La ligne.
					 * @return La valeur grise.
					 */
					float32 Gray(uint32 k, int32 x, int32 y) const {
						return in[k] ? in[k]->Gray(x, y) : def[k][0];
					}

					/**
					 * @fn Channel
					 * @brief Un canal de l'entree `k` au pixel (x, y), ou celui de sa constante.
					 * @param k Le rang de l'entree.
					 * @param x La colonne.
					 * @param y La ligne.
					 * @param c Le canal, de 0 a 2.
					 * @return La valeur du canal.
					 */
					float32 Channel(uint32 k, int32 x, int32 y, int32 c) const {
						return in[k] ? in[k]->Channel(x, y, c) : def[k][defColor[k] ? c : 0];
					}

					/**
					 * @fn Channels
					 * @brief Le nombre de canaux de l'entree `k`.
					 * @param k Le rang de l'entree.
					 * @return 1 ou 3 : ceux de l'image branchee, ou ceux de la constante.
					 */
					int32 Channels(uint32 k) const {
						return in[k] ? in[k]->channels : (defColor[k] ? 3 : 1);
					}

					/**
					 * @fn Read
					 * @brief Bilineaire et replie : (u, v) en fraction de tuile.
					 * @param k Le rang de l'entree.
					 * @param u La position horizontale, en fraction de tuile.
					 * @param v La position verticale.
					 * @param c Le canal.
					 * @return La valeur interpolee, ou la constante de l'entree.
					 */
					float32 Read(uint32 k, float32 u, float32 v, int32 c) const {
						if (!in[k])
							return def[k][defColor[k] ? c : 0];
						const NkTexImage &m = *in[k];
						const float32 x = u * (float32)m.w - 0.5f, y = v * (float32)m.h - 0.5f;
						const int32 x0 = Floor(x), y0 = Floor(y);
						const float32 fx = x - (float32)x0, fy = y - (float32)y0;
						const int32 xa = PositiveMod(x0, m.w), xb = PositiveMod(x0 + 1, m.w), ya = PositiveMod(y0, m.h),
									yb = PositiveMod(y0 + 1, m.h);
						return Blend(Blend(m.Channel(xa, ya, c), m.Channel(xb, ya, c), fx),
									 Blend(m.Channel(xa, yb, c), m.Channel(xb, yb, c), fx), fy);
					}

					/**
					 * @fn ReadGray
					 * @brief Le gris au meme endroit (la luminance d'une couleur).
					 * @param k Le rang de l'entree.
					 * @param u La position horizontale, en fraction de tuile.
					 * @param v La position verticale.
					 * @return Le gris interpole.
					 */
					float32 ReadGray(uint32 k, float32 u, float32 v) const {
						if (Channels(k) == 1)
							return Read(k, u, v, 0);
						return 0.2126f * Read(k, u, v, 0) + 0.7152f * Read(k, u, v, 1) + 0.0722f * Read(k, u, v, 2);
					}

					/**
					 * @fn Seed
					 * @brief Le reglage `k` lu comme une graine.
					 * @param k Le rang du reglage.
					 * @return Son nombre en entier ; 0 s'il est negatif.
					 */
					uint32 Seed(uint32 k) const {
						return (uint32)(r[k] < 0.f ? 0.f : r[k]);
					}

					/**
					 * @fn Integer
					 * @brief Le reglage `k` lu comme un entier (ou le rang d'un choix).
					 * @param k Le rang du reglage.
					 * @return Son nombre, tronque.
					 */
					int32 Integer(uint32 k) const {
						return (int32)r[k];
					}
			};

			/**
			 * @fn CurrentWeights
			 * @brief UNE PARTIE DES PIXELS (16/12/2026) : quand une image pilote un reglage, le noeud se calcule une
			 * fois par niveau, et seulement la ou ce niveau sert (poids non nul). Nul le reste du temps : rien ne
			 * change.
			 * @return Les poids poses sur ce fil (un par pixel), ou nullptr.
			 */
			const float32 *CurrentWeights();
			/**
			 * @fn SetWeights
			 * @brief Pose les poids de ce fil (voir CurrentWeights).
			 * @param p Un poids par pixel, ou nullptr pour tout calculer.
			 */
			void SetWeights(const float32 *p);

			/**
			 * @struct WithoutMask
			 * @brief Une passe interieure (un flou en deux temps) a besoin de TOUS ses pixels.
			 * @ingroup NKTexture
			 */
			struct WithoutMask {
					/** @brief Les poids poses avant la passe, rendus a la fin. */
					const float32 *before = CurrentWeights();

					/**
					 * @brief Ote les poids de ce fil : la passe calcule tous ses pixels.
					 */
					WithoutMask() {
						SetWeights(nullptr);
					}

					/**
					 * @brief Repose les poids d'avant la passe.
					 */
					~WithoutMask() {
						SetWeights(before);
					}
			};

			/**
			 * @fn ForEachPixel
			 * @brief Remplit une image `size` x `size` : `f(x, y, u, v, p)` est appele au centre de chaque pixel
			 * ((u, v) en fraction de tuile) et ecrit ses canaux dans `p`. Avec des poids poses, seuls les pixels de
			 * poids non nul sont calcules. Les lignes se partagent entre les coeurs (ParallelRows).
			 * @param o L'image a remplir ; elle est creee a la taille voulue.
			 * @param size Le cote, en pixels.
			 * @param channels Le nombre de canaux (1 ou 3).
			 * @param f L'appel par pixel.
			 */
			template <typename F> void ForEachPixel(NkTexImage &o, int32 size, int32 channels, const F &f) {
				o.Create(size, size, channels);
				float32 *px = o.px.Data();
				if (const float32 *weight = CurrentWeights()) {
					ParallelRows(size, [&](int32 y) {
						const float32 v = ((float32)y + 0.5f) / (float32)size;
						for (int32 x = 0; x < size; ++x)
							if (weight[(usize)(y * size + x)] > 0.f)
								f(x, y, ((float32)x + 0.5f) / (float32)size, v,
								  px + (usize)(y * size + x) * (usize)channels);
					});
					return;
				}
				ParallelRows(size, [&](int32 y) {
					const float32 v = ((float32)y + 0.5f) / (float32)size;
					for (int32 x = 0; x < size; ++x)
						f(x, y, ((float32)x + 0.5f) / (float32)size, v, px + (usize)(y * size + x) * (usize)channels);
				});
			}

			/**
			 * @fn ForEachPixelGray
			 * @brief Deux ou trois gris d'un coup : `f(u, v, s)` remplit s[0], s[1], s[2], un par sortie du noeud.
			 * @param e Ce que voit le noeud ; sa taille et son nombre de sorties.
			 * @param o Les images de sortie, une par sortie du noeud, toutes grises.
			 * @param f L'appel `f(u, v, s)`.
			 */
			template <typename F> void ForEachPixelGray(const View &e, NkTexImage *o, const F &f) {
				const int32 T = e.size;
				const uint32 count = e.nat->nOutputs;
				for (uint32 k = 1; k < count; ++k)
					o[k].Create(T, T, 1);
				ForEachPixel(o[0], T, 1, [&](int32 x, int32 y, float32 u, float32 v, float32 *p) {
					float32 s[NK_TEX_OUTPUTS_MAX] = {};
					f(u, v, s);
					p[0] = s[0];
					for (uint32 k = 1; k < count; ++k)
						o[k].px[(usize)(y * T + x)] = s[k];
				});
			}

			/**
			 * @fn Equals
			 * @brief Deux textes sont-ils egaux, caractere pour caractere ?
			 * @param a Le premier texte.
			 * @param b Le second.
			 * @return true s'ils sont identiques.
			 */
			bool Equals(const char *a, const char *b);

			/**
			 * @fn ForEachPixelLike
			 * @brief Autant de canaux que l'entree 0 : une image deplacee reste en gris, ou en couleur. `f(x, y, u, v,
			 * p, n)`.
			 * @param e Ce que voit le noeud.
			 * @param o L'image a remplir.
			 * @param f L'appel par pixel.
			 */
			template <typename F> void ForEachPixelLike(const View &e, NkTexImage &o, const F &f) {
				const int32 n = e.Channels(0);
				ForEachPixel(o, e.size, n, [&](int32 x, int32 y, float32 u, float32 v, float32 *p) {
					// Passe à f le pixel et le nombre n.
					f(x, y, u, v, p, n);
				});
			}

			/**
			 * @fn Distances
			 * @brief La distance (en fraction de tuile, `scope` au plus) au plus proche point blanc de l'entree `k`
			 * (au-dessus de `threshold`), ou au plus proche point noir si `inside`. Repliee : la tuile suivante compte.
			 * @param e Ce que voit le noeud.
			 * @param k Le rang de l'entree.
			 * @param threshold Le seuil du blanc.
			 * @param inside Vrai : la distance au plus proche point noir.
			 * @param scope La distance la plus grande, en fraction de tuile.
			 * @param o Recoit l'image des distances.
			 */
			void Distances(const View &e, uint32 k, float32 threshold, bool inside, float32 scope, NkTexImage &o);
			/**
			 * @fn BlurGray
			 * @brief Le gris de l'entree `k`, adouci (gaussien, `sigma` en fraction de tuile), tous ses pixels.
			 * @param e Ce que voit le noeud.
			 * @param k Le rang de l'entree.
			 * @param sigma L'ecart type, en fraction de tuile.
			 * @param o Recoit l'image adoucie.
			 */
			void BlurGray(const View &e, uint32 k, float32 sigma, NkTexImage &o);
		} // namespace texcompute

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXINTERNAL_H__
