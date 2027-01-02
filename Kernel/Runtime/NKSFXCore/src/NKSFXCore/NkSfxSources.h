/**
 * @file NkSfxSources.h
 * @brief Les cinq sources d'une couche : ton, bruit, grains, modes, échantillon.
 * @details Interne au module. Chaque source remplit un tampon entrelacé, déjà à zéro. En boucle, elle est périodique
 * par construction : ses phases font un nombre entier de tours, ses grains débordent de la fin sur le début.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSFXCORE_NKSFXSOURCES_H__
#define __NKENTSEU_NKSFXCORE_NKSFXSOURCES_H__

#include "NKCore/NkTypes.h"
#include "NKSFXCore/NkSfxControl.h"
#include "NKSFXCore/NkSfxRecipe.h"

namespace nkentseu {
	namespace sfx {

		/// @brief Le tampon qu'une source remplit, et ce qui la règle.
		struct NkSfxSourceTarget {
				const NkSfxRenderContext *context = nullptr; ///< le rendu
				const NkSfxControl *control = nullptr;		 ///< ce qui bouge
				float32 *samples = nullptr;					 ///< entrelacé, `frames` fois `channels`, à zéro
				uint32 frames = 0u;							 ///< la longueur de la couche
				uint64 seed = 0u;							 ///< la graine de cette variante
				uint64 shapeSeed = 0u; ///< la graine de la forme, la même pour toutes les variantes
		};

		/// @brief Remplit le tampon avec la source de la couche.
		/// @param layer La couche.
		/// @param target Le tampon et ses réglages.
		/// @param reason Reçoit la raison d'un échec, 192 octets au moins.
		/// @return Faux si l'enregistrement de la couche ne se lit pas ; vrai pour toutes les autres sources.
		bool NkSfxFillSource(const NkSfxLayer &layer, const NkSfxSourceTarget &target, char *reason);

		/// @brief Les gains gauche et droit d'une position, à puissance constante ; 1 et 1 au centre.
		/// @param pan La position, ramenée dans [-1, 1].
		/// @param left Reçoit le gain gauche.
		/// @param right Reçoit le gain droit.
		void NkSfxPanGains(float32 pan, float32 &left, float32 &right) noexcept;

	} // namespace sfx
} // namespace nkentseu

#endif // __NKENTSEU_NKSFXCORE_NKSFXSOURCES_H__
