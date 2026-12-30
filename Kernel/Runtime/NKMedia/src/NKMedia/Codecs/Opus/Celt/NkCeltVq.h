// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltVq.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le décodage de la forme d'une bande de CELT (alg_unquant, vq.c) : pulsations, normalisation, puis
 *        rotation d'étalement.
 * @ingroup MediaModule
 * @note Le vecteur de pulsations (PVQ) est normalisé à la norme gain, puis tourné (exp_rotation) pour réduire les
 *       artefacts tonals. La rotation conserve la norme.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTVQ_H__
#define __NKENTSEU_NKMEDIA_NKCELTVQ_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltVq
		 * @brief La forme spectrale normalisée d'une bande et sa rotation d'étalement.
		 * @ingroup MediaModule
		 */
		struct NkCeltVq {
			public:
				// Décode la forme d'une bande : pulses (N dims, K pulses) → X normalisé (norme = gain),
				// avec spreading `spread` (0=aucun..3) et `B` blocs. Renvoie le masque de collapse.
				/**
				 * @fn AlgUnquant
				 * @brief Décode la forme d'une bande : K pulsations sur N dimensions, normalisées à la norme gain,
				 *        puis étalées.
				 * @param dec Le décodeur à plage.
				 * @param X Reçoit les N composantes.
				 * @param N La dimension.
				 * @param K Le nombre de pulsations.
				 * @param spread Le mode d'étalement (0 : aucun, jusqu'à 3).
				 * @param B Le nombre de blocs.
				 * @param gain La norme visée.
				 * @return Le masque d'effondrement : le bit b vaut 1 si le bloc b a une pulsation ; 0 si N <= 0.
				 */
				static uint32 AlgUnquant(NkOpusRangeDecoder &dec, float32 *X, int32 N, int32 K, int32 spread, int32 B,
										 float32 gain);

				// Rotation de spreading (exp_rotation), exposée pour test. dir=-1 (décodage).
				/**
				 * @fn ExpRotation
				 * @brief La rotation d'étalement (exp_rotation), exposée pour les tests.
				 * @param X Le vecteur, tourné sur place.
				 * @param len Sa longueur.
				 * @param dir Le sens : -1 au décodage.
				 * @param stride L'entrelacement (nombre de blocs).
				 * @param K Le nombre de pulsations.
				 * @param spread Le mode d'étalement.
				 * @note Rien n'est fait si spread vaut 0 ou si 2K >= len.
				 */
				static void ExpRotation(float32 *X, int32 len, int32 dir, int32 stride, int32 K, int32 spread);

				/**
				 * @fn SelfTest
				 * @brief Code des pulsations puis vérifie que AlgUnquant rend un vecteur de norme gain.
				 * @return true si toutes les normes concordent.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTVQ_H__
