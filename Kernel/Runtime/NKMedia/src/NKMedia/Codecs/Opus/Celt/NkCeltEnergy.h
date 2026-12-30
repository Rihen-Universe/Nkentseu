// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltEnergy.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'énergie des bandes de CELT (quant_bands.c) : énergie grossière prédite plus un résidu de Laplace, puis
 *        énergie fine en bits bruts.
 * @ingroup MediaModule
 * @note L'énergie grossière de chaque bande, en dB, est prédite dans le temps et en fréquence. Des encodeurs
 *       simplifiés servent à prouver l'aller-retour.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTENERGY_H__
#define __NKENTSEU_NKMEDIA_NKCELTENERGY_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltEnergy
		 * @brief Le décodage, et l'encodage simplifié de test, de l'énergie des bandes CELT.
		 * @ingroup MediaModule
		 */
		struct NkCeltEnergy {
			public:
				// Décode l'énergie grossière des bandes [start,end) pour `C` canaux, facteur `LM` (0..3),
				// mode `intra`. `oldEBands` = tableau [nbBands*C] (dB) mis à jour en place.
				/**
				 * @fn UnquantCoarse
				 * @brief Décode l'énergie grossière des bandes [start, end) (unquant_coarse_energy).
				 * @param dec Le décodeur à plage.
				 * @param oldEBands Les énergies en dB, nbBands x C, mises à jour sur place.
				 * @param nbBands Le nombre de bandes.
				 * @param start La première bande.
				 * @param end La bande qui suit la dernière.
				 * @param intra true pour une trame intra (sans prédiction temporelle).
				 * @param C Le nombre de canaux.
				 * @param LM Le facteur de longueur (0 à 3).
				 */
				static void UnquantCoarse(NkOpusRangeDecoder &dec, float32 *oldEBands, int32 nbBands, int32 start,
										  int32 end, bool intra, int32 C, int32 LM);

				// Encodeur SIMPLIFIÉ (chemin Laplace uniquement, pour les tests) : quantifie `targetE`
				// (dB) et écrit les résidus ; met à jour `oldEBands` comme le fera le décodeur.
				/**
				 * @fn QuantCoarseSimple
				 * @brief Encodeur simplifié de test (Laplace seulement) : quantifie les énergies visées et met
				 *        oldEBands à jour comme le décodeur.
				 * @param enc Le codeur à plage.
				 * @param targetE Les énergies visées en dB.
				 * @param oldEBands Les énergies en dB, mises à jour sur place.
				 * @param nbBands Le nombre de bandes.
				 * @param start La première bande.
				 * @param end La bande qui suit la dernière.
				 * @param intra true pour une trame intra.
				 * @param C Le nombre de canaux.
				 * @param LM Le facteur de longueur (0 à 3).
				 */
				static void QuantCoarseSimple(NkOpusRangeEncoder &enc, const float32 *targetE, float32 *oldEBands,
											  int32 nbBands, int32 start, int32 end, bool intra, int32 C, int32 LM);

				// ÉNERGIE FINE : raffine chaque bande avec `fineQuant[i]` bits bruts (unquant_fine_energy).
				/**
				 * @fn UnquantFine
				 * @brief Raffine l'énergie de chaque bande avec fineQuant[i] bits bruts (unquant_fine_energy).
				 * @param dec Le décodeur à plage.
				 * @param oldEBands Les énergies en dB, mises à jour sur place.
				 * @param nbBands Le nombre de bandes.
				 * @param fineQuant Le nombre de bits fins de chaque bande.
				 * @param start La première bande.
				 * @param end La bande qui suit la dernière.
				 * @param C Le nombre de canaux.
				 */
				static void UnquantFine(NkOpusRangeDecoder &dec, float32 *oldEBands, int32 nbBands,
										const int32 *fineQuant, int32 start, int32 end, int32 C);
				// Encodeur d'énergie fine (pour tests) : encode `residual` (dB, à raffiner) → oldEBands.
				/**
				 * @fn QuantFineSimple
				 * @brief Encodeur de test de l'énergie fine : code les résidus et met oldEBands à jour.
				 * @param enc Le codeur à plage.
				 * @param oldEBands Les énergies en dB, mises à jour sur place.
				 * @param residual Les résidus à raffiner, en dB.
				 * @param nbBands Le nombre de bandes.
				 * @param fineQuant Le nombre de bits fins de chaque bande.
				 * @param start La première bande.
				 * @param end La bande qui suit la dernière.
				 * @param C Le nombre de canaux.
				 */
				static void QuantFineSimple(NkOpusRangeEncoder &enc, float32 *oldEBands, const float32 *residual,
											int32 nbBands, const int32 *fineQuant, int32 start, int32 end, int32 C);

				/**
				 * @fn SelfTest
				 * @brief Code puis décode des énergies grossières et fines et vérifie que l'encodeur et le décodeur
				 *        reconstruisent la même énergie.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTENERGY_H__
