/**
 * @file NkSort.h
 * @brief Tri d'une plage d'éléments, sans la bibliothèque standard.
 * @details POURQUOI CE FICHIER EXISTE (2026-08-17) :
 *            `NkVector` ne sait pas trier — vérifié, aucune méthode `Sort` dans
 *            `NkVector.h`. Conséquence : qui a besoin d'ordonner une séquence appelle
 *            `std::sort`, y compris **à l'intérieur de NKContainers lui-même**
 *            (`NkBasicString.h`, `NkSpan.h`) et dans les modules qui le consomment.
 *            Un moteur qui refuse la STL ne peut pas laisser son conteneur principal
 *            sans tri : le manque se paie en dépendances dispersées, une par site.
 *
 *          CE QU'IL FAIT : tri en place, sans allocation, comparateur paramétrable.
 *            - **quicksort** avec pivot médian-de-trois — le pivot naïf (premier
 *              élément) dégénère en O(n²) sur une séquence DÉJÀ TRIÉE, qui est
 *              précisément le cas fréquent quand on trie des chemins de fichiers ou des
 *              identifiants ;
 *            - bascule en **tri par insertion** sous 16 éléments : plus rapide à cette
 *              taille, et c'est là que la récursion coûterait plus que le tri ;
 *            - **récursion bornée** sur la plus petite moitié, itération sur l'autre :
 *              la profondeur de pile reste en O(log n) même dans le pire découpage.
 *
 *          CE QU'IL NE FAIT PAS : il n'est **pas stable**. Deux éléments équivalents
 *          peuvent changer d'ordre relatif. C'est écrit ici parce qu'un tri instable
 *          employé là où l'on attendait la stabilité produit un défaut qui ne se voit
 *          qu'avec des doublons — donc tard, et rarement.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSORT_H__
#define __NKENTSEU_NKSORT_H__

#include "NKCore/NkTypes.h"
#include "NKCore/NkTraits.h"
#include "NKMemory/NkAllocator.h"

namespace nkentseu {

	namespace detail {

		/**
		 * @brief Échange deux valeurs par déplacement (sans copie)
		 * @tparam T Type des valeurs
		 * @param a Première valeur
		 * @param b Seconde valeur
		 */
		template <typename T> inline void NkSwapValues(T &a, T &b) noexcept {
			T tmp = traits::NkMove(a);
			a = traits::NkMove(b);
			b = traits::NkMove(tmp);
		}

		/**
		 * @brief Tri par insertion de [begin, end) : le meilleur choix en dessous de quelques
		 *        dizaines d'éléments, et la brique sur laquelle le quicksort se replie
		 * @tparam T Type des éléments
		 * @tparam Compare Type du comparateur
		 * @param begin Premier élément
		 * @param end Position après le dernier élément
		 * @param precedes Vrai si son premier argument doit précéder le second
		 */
		template <typename T, typename Compare> inline void NkInsertionSort(T *begin, T *end, Compare precedes) {
			for (T *i = begin + 1; i < end; ++i) {
				T value = traits::NkMove(*i);
				T *j = i;
				while (j > begin && precedes(value, *(j - 1))) {
					*j = traits::NkMove(*(j - 1));
					--j;
				}
				*j = traits::NkMove(value);
			}
		}

		/**
		 * @brief Médiane de trois, placée en position `begin` : protège du pire cas
		 *        sur une séquence déjà ordonnée
		 * @tparam T Type des éléments
		 * @tparam Compare Type du comparateur
		 * @param begin Premier élément
		 * @param end Position après le dernier élément
		 * @param precedes Vrai si son premier argument doit précéder le second
		 * @return Le pivot, rangé en `*begin`
		 */
		template <typename T, typename Compare> inline T &NkPivotMedian(T *begin, T *end, Compare precedes) {
			T *middle = begin + (end - begin) / 2;
			T *last = end - 1;
			if (precedes(*middle, *begin))
				NkSwapValues(*middle, *begin);
			if (precedes(*last, *begin))
				NkSwapValues(*last, *begin);
			if (precedes(*last, *middle))
				NkSwapValues(*last, *middle);
			NkSwapValues(*begin, *middle);
			return *begin;
		}

	} // namespace detail

	/**
	 * @fn NkSort
	 * @brief Trie [begin, end) en place (quicksort, repli sur l'insertion), ordre non stable
	 * @tparam T Type des éléments
	 * @tparam Compare Type du comparateur
	 * @param begin Premier élément
	 * @param end Position après le dernier élément
	 * @param precedes `precedes(a, b)` vrai si `a` doit précéder `b`
	 */
	template <typename T, typename Compare> inline void NkSort(T *begin, T *end, Compare precedes) {
		constexpr isize kInsertionThreshold = 16;

		while (end - begin > kInsertionThreshold) {
			T &pivot = detail::NkPivotMedian(begin, end, precedes);

			T *i = begin;
			T *j = end;
			for (;;) {
				do {
					++i;
				} while (i < end && precedes(*i, pivot));
				do {
					--j;
				} while (precedes(pivot, *j));
				if (i >= j)
					break;
				detail::NkSwapValues(*i, *j);
			}
			detail::NkSwapValues(*begin, *j);

			// Récursion sur la PLUS PETITE moitié, itération sur l'autre : la
			// pile reste en O(log n) même si les découpages sont déséquilibrés.
			if (j - begin < end - (j + 1)) {
				NkSort(begin, j, precedes);
				begin = j + 1;
			} else {
				NkSort(j + 1, end, precedes);
				end = j;
			}
		}

		if (end - begin > 1)
			detail::NkInsertionSort(begin, end, precedes);
	}

	/**
	 * @fn NkSort
	 * @brief Surcharge par défaut : ordre croissant via `operator<`.
	 * @tparam T Type des éléments
	 * @param begin Pointeur sur le premier élément de la plage à trier.
	 * @param end Pointeur juste après le dernier élément de la plage.
	 */
	template <typename T> inline void NkSort(T *begin, T *end) {
		NkSort(begin, end, [](const T &a, const T &b) {
			// Ordre croissant par défaut.
			return a < b;
		});
	}

	// -------------------------------------------------------------------------
	// TRI FUSION STABLE (04/11/2026)
	//
	// Principe (Knuth, TAOCP vol. 3, § 5.2.4). On coupe la plage en deux moitiés,
	// on trie chacune récursivement, puis on les FUSIONNE : on compare les têtes
	// des deux moitiés triées et on recopie la plus petite. Le coût vérifie
	// T(n) = 2 T(n/2) + O(n), soit O(n log n) comparaisons dans tous les cas, sans
	// pire cas quadratique (contrairement au quicksort de NkSort).
	//
	// Stabilité. Si deux éléments sont équivalents (ni a < b ni b < a), leur ordre
	// d'origine est conservé. À la fusion, l'élément de la moitié DROITE ne passe
	// devant celui de la moitié gauche que s'il lui est STRICTEMENT inférieur :
	// en cas d'égalité on prend la gauche, qui précédait déjà. C'est la propriété
	// dont le jeu a besoin pour l'ordre de dessin : deux objets à la même
	// profondeur ne doivent pas scintiller d'une image à l'autre.
	//
	// Mémoire. La fusion a besoin d'un tampon pour la moitié gauche (n/2 éléments
	// au plus). Il est pris UNE fois par NkGetDefaultAllocator, pas par appel
	// récursif. Les éléments sont déplacés (NkMove), jamais copiés : le tri
	// accepte donc les types qu'on ne peut que déplacer.
	// Sous 16 éléments on garde le tri par insertion, déjà stable (comparaison
	// stricte), comme NkSort.
	// -------------------------------------------------------------------------
	namespace detail {

		/**
		 * @brief Fusionne [begin, middle) et [middle, end), déjà triées, à l'aide de `buffer` (middle - begin places)
		 * @tparam T Type des éléments
		 * @tparam Compare Type du comparateur
		 * @param begin Début de la moitié gauche
		 * @param middle Début de la moitié droite
		 * @param end Position après le dernier élément
		 * @param buffer Tampon non initialisé d'au moins middle - begin places
		 * @param precedes Vrai si son premier argument doit précéder le second
		 */
		template <typename T, typename Compare>
		inline void NkStableMerge(T *begin, T *middle, T *end, T *buffer, Compare precedes) {
			const isize n = middle - begin;
			for (isize k = 0; k < n; ++k) {
				new (buffer + k) T(traits::NkMove(begin[k]));
			}
			T *g = buffer; // tête de la moitié gauche (dans le tampon)
			T *leftEnd = buffer + n;
			T *d = middle; // tête de la moitié droite (en place)
			T *out = begin;
			while (g < leftEnd && d < end) {
				if (precedes(*d, *g)) { // droite STRICTEMENT avant gauche seulement
					*out++ = traits::NkMove(*d++);
				} else {
					*out++ = traits::NkMove(*g++);
				}
			}
			while (g < leftEnd) {
				*out++ = traits::NkMove(*g++);
			}
			for (isize k = 0; k < n; ++k) {
				buffer[k].~T();
			}
		}

		/**
		 * @brief Tri fusion récursif de [begin, end) ; insertion en dessous de 16 éléments
		 * @tparam T Type des éléments
		 * @tparam Compare Type du comparateur
		 * @param begin Premier élément
		 * @param end Position après le dernier élément
		 * @param buffer Tampon de fusion
		 * @param precedes Vrai si son premier argument doit précéder le second
		 */
		template <typename T, typename Compare>
		inline void NkMergeSortRec(T *begin, T *end, T *buffer, Compare precedes) {
			if (end - begin <= 16) {
				if (end - begin > 1) {
					NkInsertionSort(begin, end, precedes);
				}
				return;
			}
			T *middle = begin + (end - begin) / 2;
			NkMergeSortRec(begin, middle, buffer, precedes);
			NkMergeSortRec(middle, end, buffer, precedes);
			// Déjà en ordre : rien à fusionner (cas fréquent sur données presque triées).
			if (!precedes(*middle, *(middle - 1))) {
				return;
			}
			NkStableMerge(begin, middle, end, buffer, precedes);
		}

	} // namespace detail

	/**
	 * @fn NkStableSort
	 * @brief Trie [begin, end) en place, de façon STABLE (tri fusion)
	 * @tparam T Type des éléments
	 * @tparam Compare Type du comparateur
	 * @param begin Premier élément
	 * @param end Position après le dernier élément
	 * @param precedes `precedes(a, b)` vrai si `a` doit précéder `b` ; deux éléments égaux gardent leur ordre
	 */
	template <typename T, typename Compare> inline void NkStableSort(T *begin, T *end, Compare precedes) {
		const isize n = end - begin;
		if (n < 2) {
			return;
		}
		if (n <= 16) {
			detail::NkInsertionSort(begin, end, precedes);
			return;
		}
		memory::NkAllocator &alloc = memory::NkGetDefaultAllocator();
		T *buffer = static_cast<T *>(
			alloc.Allocate(static_cast<memory::NkAllocator::SizeType>((n / 2 + 1) * static_cast<isize>(sizeof(T))),
						   static_cast<memory::NkAllocator::AlignType>(alignof(T))));
		detail::NkMergeSortRec(begin, end, buffer, precedes);
		alloc.Deallocate(buffer);
	}

	/**
	 * @fn NkStableSort
	 * @brief Surcharge par défaut : ordre croissant via `operator<`.
	 * @tparam T Type des éléments
	 * @param begin Pointeur sur le premier élément de la plage à trier.
	 * @param end Pointeur juste après le dernier élément de la plage.
	 */
	template <typename T> inline void NkStableSort(T *begin, T *end) {
		NkStableSort(begin, end, [](const T &a, const T &b) {
			// Ordre croissant par défaut.
			return a < b;
		});
	}

} // namespace nkentseu

#endif // __NKENTSEU_NKSORT_H__
