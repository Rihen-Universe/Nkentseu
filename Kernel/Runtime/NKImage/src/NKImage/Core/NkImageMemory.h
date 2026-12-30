/**
 * @file NkImageMemory.h
 * @brief Les enveloppes mémoire internes de NKImage (NkImageAlloc, NkImageAllocZero, NkImageFree, NkImageRealloc, NkImageCopyBytes, NkImageSetBytes) :
 *        toutes les allocations des fichiers de NKImage/Core passent par l'allocateur de NKMemory.
 * @note En-tête INTERNE : il n'est inclus que par NkImage.cpp, NkImageStream.cpp, NkDeflate.cpp et
 *       NkImageResample.cpp, qui ouvrent tous nkentseu avec la même directive using namespace nkentseu::memory.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKIMAGEMEMORY_H__
#define __NKENTSEU_NKIMAGE_NKIMAGEMEMORY_H__

#include "NKCore/NkTypes.h"
#include "NKMemory/NkAllocator.h" // NkAlloc, NkAllocZero, NkRealloc, NkFree
#include "NKMemory/NkFunction.h"  // NkCopy, NkSet

namespace nkentseu {
	using namespace nkentseu::memory;

	// =========================================================================
	//  §1  Wrappers mémoire internes
	//      Toutes les allocations passent par ces fonctions pour rester
	//      strictement dans l'allocateur NKMemory et éviter tout mélange
	//      accidentel avec le heap CRT.
	// =========================================================================

	/**
	 * @brief Alloue `n` octets (non initialisés).
	 * Équivalent de malloc() mais via l'allocateur NKMemory.
	 */
	static inline void *NkImageAlloc(usize n) noexcept {
		return NkAlloc(n);
	}

	/**
	 * @brief Alloue `n * s` octets mis à zéro.
	 * Équivalent de calloc() mais via NKMemory.
	 */
	static inline void *NkImageAllocZero(usize n, usize s) noexcept {
		return NkAllocZero(n, s);
	}

	/**
	 * Libère un pointeur alloué via NkImageAlloc/NkImageAllocZero/NkImageRealloc.
	 * Ne fait rien si p == nullptr.
	 */
	static inline void NkImageFree(void *p) noexcept {
		if (p)
			NkFree(p);
	}

	/**
	 * Réalloue un buffer.
	 * @param p  Pointeur existant (ou nullptr pour une allocation initiale).
	 * @param o  Ancienne taille (nécessaire pour certains allocateurs custom).
	 * @param n  Nouvelle taille souhaitée.
	 */
	static inline void *NkImageRealloc(void *p, usize o, usize n) noexcept {
		return NkRealloc(p, o, n);
	}

	/**
	 * @brief Copie mémoire interne : évite d'inclure <cstring> directement.
	 */
	static inline void NkImageCopyBytes(void *d, const void *s, usize n) noexcept {
		NkCopy(static_cast<uint8 *>(d), static_cast<const uint8 *>(s), n);
	}

	/**
	 * Remplit une zone mémoire avec la valeur `v`.
	 */
	static inline void NkImageSetBytes(void *d, int v, usize n) noexcept {
		NkSet(static_cast<uint8 *>(d), static_cast<uint8>(v), n);
	}

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKIMAGEMEMORY_H__
