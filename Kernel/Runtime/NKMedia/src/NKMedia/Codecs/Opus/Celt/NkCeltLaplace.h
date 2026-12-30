// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltLaplace.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le codeur de Laplace de CELT (laplace.c) : décodeur et encodeur, aller-retour prouvé.
 * @ingroup MediaModule
 * @note Il sert au résidu de l'énergie grossière des bandes, par le codeur à plage.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTLAPLACE_H__
#define __NKENTSEU_NKMEDIA_NKCELTLAPLACE_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltLaplace
		 * @brief Le codage d'une valeur signée suivant une loi de Laplace discrète.
		 * @ingroup MediaModule
		 */
		struct NkCeltLaplace {
			public:
				// Décode une valeur signée de loi de Laplace. `fs` = P(0) initiale (Q15), `decay` = décroissance.
				/**
				 * @fn Decode
				 * @brief Décode une valeur signée de loi de Laplace.
				 * @param dec Le décodeur à plage.
				 * @param fs La probabilité initiale de 0, en Q15.
				 * @param decay La décroissance de la loi.
				 * @return La valeur décodée.
				 */
				static int32 Decode(NkOpusRangeDecoder &dec, uint32 fs, int32 decay);
				// Encode `value` (peut être clampé → écrit la valeur réellement codée dans *value).
				/**
				 * @fn Encode
				 * @brief Encode une valeur ; si elle dépasse ce que la loi peut coder, elle est bornée.
				 * @param enc Le codeur à plage.
				 * @param value La valeur à coder ; reçoit la valeur réellement codée.
				 * @param fs La probabilité initiale de 0, en Q15.
				 * @param decay La décroissance de la loi.
				 */
				static void Encode(NkOpusRangeEncoder &enc, int32 *value, uint32 fs, int32 decay);

				/**
				 * @fn SelfTest
				 * @brief Code puis décode des valeurs, grandes comprises, et vérifie que le décodeur rend la valeur
				 *        réellement codée.
				 * @return true si l'aller-retour est exact.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTLAPLACE_H__
