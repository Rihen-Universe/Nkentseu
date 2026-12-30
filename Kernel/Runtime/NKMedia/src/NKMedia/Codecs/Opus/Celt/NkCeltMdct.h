// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltMdct.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La MDCT et l'IMDCT de CELT, avec la fenêtre sinus de Princen-Bradley.
 * @ingroup MediaModule
 * @note L'IMDCT est la dernière étape de CELT (fréquence vers temps), suivie de l'addition recouvrante fenêtrée.
 *       Le calcul est direct, en O(N²) (vérifié au 24/12/2026 : pas encore de FFT). La reconstruction parfaite
 *       (TDAC) est prouvée par le test intégré.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTMDCT_H__
#define __NKENTSEU_NKMEDIA_NKCELTMDCT_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltMdct
		 * @brief La transformée en cosinus modifiée de CELT, directe et inverse.
		 * @ingroup MediaModule
		 */
		struct NkCeltMdct {
			public:
				// MDCT : 2N échantillons temps `in` → N coefficients fréquence `out`.
				/**
				 * @fn Forward
				 * @brief MDCT : 2N échantillons temporels donnent N coefficients fréquentiels.
				 * @param in Les 2N échantillons temporels.
				 * @param N Le nombre de coefficients ; rien n'est fait si N <= 0.
				 * @param out Reçoit les N coefficients.
				 * @note Rien n'est fait si in ou out est nul.
				 */
				static void Forward(const float32 *in, int32 N, float32 *out);
				// IMDCT : N coefficients `in` → 2N échantillons temps `out` (à fenêtrer + overlap-add).
				/**
				 * @fn Inverse
				 * @brief IMDCT : N coefficients donnent 2N échantillons temporels, à fenêtrer puis à additionner
				 *        avec recouvrement.
				 * @param in Les N coefficients.
				 * @param N Le nombre de coefficients ; rien n'est fait si N <= 0.
				 * @param out Reçoit les 2N échantillons.
				 * @note Rien n'est fait si in ou out est nul.
				 */
				static void Inverse(const float32 *in, int32 N, float32 *out);

				// Fenêtre sinus de longueur 2N (analyse = synthèse, satisfait Princen-Bradley).
				/**
				 * @fn SineWindow
				 * @brief Remplit une fenêtre sinus de longueur 2N, la même à l'analyse et à la synthèse
				 *        (condition de Princen-Bradley).
				 * @param N La demi-longueur ; rien n'est fait si N <= 0.
				 * @param out2N Reçoit les 2N coefficients ; rien n'est fait s'il est nul.
				 */
				static void SineWindow(int32 N, float32 *out2N);

				/**
				 * @fn SelfTest
				 * @brief Vérifie la condition de Princen-Bradley et la reconstruction d'un signal par recouvrement
				 *        de 50 %.
				 * @return true si la reconstruction est exacte à la tolérance près.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTMDCT_H__
