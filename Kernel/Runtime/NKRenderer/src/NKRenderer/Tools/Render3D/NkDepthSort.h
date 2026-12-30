// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// NKRenderer/Tools/Render3D/NkDepthSort.h : le tri des dessins par
// profondeur, STABLE et en temps lineaire, sans la bibliotheque standard.
//
// POURQUOI (sim-cabine, 12/11/2026). NkRender3D::SortDrawCalls triait mOpaque
// et mTransparent par INSERTION, en recopiant des SortedDC entiers (un
// NkDrawCall3D d'environ 400 octets, avec un NkVector) a chaque decalage :
// O(n2) recopies lourdes. Mesure dans le demonstrateur CAMRAIL : 29 pieces de
// cabine (les plus proches) soumises APRES ~430 pieces de decor remontaient
// chacune toute la liste, ~2,5 ms par image.
//
// CE QUI EST TRIE : des CLES de 32 bits (la profondeur rendue triable en
// entier) et des INDICES, jamais les dessins. Tri par base 256 (4 passes,
// LSD) : chaque passe est stable, l'ordre d'arrivee departage donc les
// profondeurs egales EXACTEMENT comme le faisait l'insertion (comparaison
// stricte). Les dessins sont ensuite permutes une seule fois (cycles).
//
// Les NaN : l'insertion les traitait a sa facon (une comparaison fausse les
// laisse en place) ; NkStableDepthSort refuse une liste qui en contient
// et l'appelant garde alors l'ancien tri (meme resultat qu'avant, au bit pres).
// -----------------------------------------------------------------------------
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKDEPTHSORT_H__
#define __NKENTSEU_NKRENDERER_NKDEPTHSORT_H__
/**
 * @file NkDepthSort.h
 * @brief Le tri des dessins par profondeur, stable et en temps linéaire, sans la bibliothèque standard.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		/// La cle d'une profondeur : l'ordre des entiers non signes est celui des
		/// flottants (finis ou infinis) ; -0 et +0 donnent la meme cle (egaux pour <).
		inline uint32 NkDepthKey(float32 f) {
			union {
					float32 f;
					uint32 u;
			} v;

			v.f = f;
			if ((v.u & 0x7FFFFFFFu) == 0u) {
				return 0x80000000u; // -0 comme +0
			}
			return (v.u & 0x80000000u) ? ~v.u : (v.u | 0x80000000u);
		}

		inline bool NkIsNaN(float32 f) {
			union {
					float32 f;
					uint32 u;
			} v;

			v.f = f;
			return (v.u & 0x7F800000u) == 0x7F800000u && (v.u & 0x007FFFFFu) != 0u;
		}

		/// Tri STABLE de n profondeurs : rend dans `ordre` les indices d'origine,
		/// du premier dessine au dernier (croissant ; decroissant pour les
		/// transparents). Quatre tampons de n entiers sont fournis par l'appelant.
		/// Rend faux (et ne trie rien) si une profondeur est NaN.
		/// `instable` (bancs seulement) : contre-epreuve, les egalites sont
		/// departagees a l'envers ; le banc d'empreinte DOIT alors rougir.
		inline bool NkStableDepthSort(const float32 *prof, uint32 n, bool descending, uint32 *order, uint32 *keys,
									  uint32 *tmpOrder, uint32 *tmpKeys, bool instable = false) {
			for (uint32 i = 0; i < n; ++i) {
				if (NkIsNaN(prof[i])) {
					return false;
				}
			}
			for (uint32 i = 0; i < n; ++i) {
				const uint32 src = instable ? n - 1u - i : i;
				const uint32 c = NkDepthKey(prof[src]);
				keys[i] = descending ? ~c : c;
				order[i] = src;
			}
			uint32 *ca = keys, *oa = order, *cb = tmpKeys, *ob = tmpOrder;
			for (uint32 passe = 0; passe < 4; ++passe) {
				const uint32 decal = passe * 8u;
				uint32 count[257];
				for (uint32 k = 0; k < 257; ++k) {
					count[k] = 0u;
				}
				for (uint32 i = 0; i < n; ++i) {
					++count[((ca[i] >> decal) & 0xFFu) + 1u];
				}
				// Un octet partout le meme : la passe ne changerait rien.
				bool inutile = false;
				for (uint32 k = 1; k <= 256; ++k) {
					if (count[k] == n) {
						inutile = true;
						break;
					}
				}
				if (inutile) {
					continue;
				}
				for (uint32 k = 1; k <= 256; ++k) {
					count[k] += count[k - 1];
				}
				for (uint32 i = 0; i < n; ++i) {
					const uint32 b = (ca[i] >> decal) & 0xFFu;
					const uint32 j = count[b]++;
					cb[j] = ca[i];
					ob[j] = oa[i];
				}
				uint32 *t = ca;
				ca = cb;
				cb = t;
				t = oa;
				oa = ob;
				ob = t;
			}
			if (oa != order) {
				for (uint32 i = 0; i < n; ++i) {
					order[i] = oa[i];
					keys[i] = ca[i];
				}
			}
			return true;
		}

		/// L'ANCIEN tri (insertion, comparaison stricte), sur les seules profondeurs :
		/// la reference des bancs, et le repli quand une profondeur est NaN.
		inline void NkReferenceInsertionSort(const float32 *prof, uint32 n, bool descending, uint32 *order) {
			for (uint32 i = 0; i < n; ++i) {
				order[i] = i;
			}
			for (uint32 i = 1; i < n; ++i) {
				const uint32 key = order[i];
				int32 j = (int32)i - 1;
				while (j >= 0 && (descending ? prof[order[j]] < prof[key] : prof[order[j]] > prof[key])) {
					order[j + 1] = order[j];
					j--;
				}
				order[j + 1] = key;
			}
		}

		/// Vrai si l'insertion ne deplacerait rien : aucune paire VOISINE inversee
		/// (l'insertion ne deplace un element que si son voisin de gauche le depasse).
		inline bool NkAlreadySorted(const float32 *prof, uint32 n, bool descending) {
			for (uint32 i = 1; i < n; ++i) {
				if (descending ? prof[i - 1] < prof[i] : prof[i - 1] > prof[i]) {
					return false;
				}
			}
			return true;
		}

		/// Applique un ordre : la position j recoit l'element ordre[j]. Par cycles,
		/// chaque element est DEPLACE une fois, jamais recopie. `ordre` est consomme
		/// (rendu a l'identite).
		template <typename T> inline void NkPermuterParCycles(T *elems, uint32 *order, uint32 n) {
			for (uint32 i = 0; i < n; ++i) {
				if (order[i] == i) {
					continue;
				}
				T tmp = static_cast<T &&>(elems[i]);
				uint32 j = i;
				for (;;) {
					const uint32 k = order[j];
					order[j] = j;
					if (k == i) {
						elems[j] = static_cast<T &&>(tmp);
						break;
					}
					elems[j] = static_cast<T &&>(elems[k]);
					j = k;
				}
			}
		}

		/// Le tri d'une file de dessins (elements a champ `depth`), tel que
		/// NkRender3D::SortDrawCalls l'appelle, et tel que les bancs le mesurent :
		///  - deja dans l'ordre (second appel d'une image) : rien ne bouge ;
		///  - sinon cles stables (repli : l'ancien tri si NaN), puis permutation.
		/// `prof` et `tampon` sont des tampons de travail (redimensionnes ici).
		/// `rappel` (facultatif) voit les profondeurs et l'ordre avant la permutation.
		/// Rend vrai si la file a ete permutee.
		template <typename T>
		inline bool NkSortByDepth(T *elems, uint32 n, bool descending, NkVector<float32> &prof,
								  NkVector<uint32> &buffer,
								  void (*callback)(const float32 *, const uint32 *, uint32, void *) = nullptr,
								  void *datum = nullptr, bool instable = false) {
			if (n < 2u) {
				return false;
			}
			prof.Resize(n);
			for (uint32 i = 0; i < n; ++i) {
				prof[i] = elems[i].depth;
			}
			if (NkAlreadySorted(prof.Data(), n, descending)) {
				return false;
			}
			buffer.Resize((usize)n * 4u);
			uint32 *order = buffer.Data(), *keys = order + n, *tmpOrder = keys + n, *tmpKeys = tmpOrder + n;
			if (!NkStableDepthSort(prof.Data(), n, descending, order, keys, tmpOrder, tmpKeys, instable)) {
				NkReferenceInsertionSort(prof.Data(), n, descending, order); // une profondeur NaN
			}
			if (callback != nullptr) {
				callback(prof.Data(), order, n, datum);
			}
			NkPermuterParCycles(elems, order, n);
			return true;
		}

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKDEPTHSORT_H__
