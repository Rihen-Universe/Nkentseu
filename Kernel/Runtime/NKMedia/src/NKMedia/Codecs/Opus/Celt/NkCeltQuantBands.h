// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltQuantBands.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le décodage des bandes de CELT (quant_all_bands, RFC 6716) : la forme spectrale de chacune des 21 bandes.
 * @ingroup MediaModule
 * @note Chaque bande se décode par découpage récursif (angle θ et Haar), repliement (LCG ou spectre replié) et
 *       AlgUnquant aux feuilles. Le résultat est le spectre normalisé X (et Y en stéréo) avec les masques
 *       d'effondrement. Mono et stéréo : θ milieu et côtés à densité en escalier, cas N = 2 à un bit de signe,
 *       stéréo d'intensité (qn = 1 et drapeau d'inversion), stéréo double (deux canaux indépendants), stereo_merge.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTQUANTBANDS_H__
#define __NKENTSEU_NKMEDIA_NKCELTQUANTBANDS_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltQuantBands
		 * @brief Le décodage de la forme spectrale de toutes les bandes d'une trame CELT.
		 * @ingroup MediaModule
		 */
		struct NkCeltQuantBands {
			public:
				// Décode les bandes [start,end). `X_` (taille M*eBands[nbBands]) reçoit le spectre normalisé
				// du canal 0 ; `Y_` = canal 1 en stéréo (nullptr = mono). `collapseMasks` (nbBands*C octets,
				// indexé [i*C+c]) reçoit les masques. `pulses` = allocation par bande (index cache).
				// `shortBlocks` = transient. `dualStereo`/`intensity` = paramètres stéréo décodés par
				// l'allocation (ignorés si Y_ == nullptr). `tfRes` = résolution T/F par bande.
				// `totalBits`/`balance` = budget (unités BITRES). `LM` = facteur, `codedBands` = bandes codées.
				// `seed` = graine LCG (in/out).
				/**
				 * @fn QuantAllBands
				 * @brief Décode la forme spectrale des bandes [start, end).
				 * @param dec Le décodeur à plage.
				 * @param start La première bande.
				 * @param end La bande qui suit la dernière.
				 * @param X_ Reçoit le spectre normalisé du canal 0 (taille M x eBands[nbBands]).
				 * @param Y_ Reçoit celui du canal 1 en stéréo ; nullptr en mono.
				 * @param collapseMasks Reçoit les masques d'effondrement, nbBands x C octets, indexés [i * C + c].
				 * @param pulses L'allocation de chaque bande, en huitièmes de bit (BITRES).
				 * @param shortBlocks Non nul pour une trame transitoire (blocs courts).
				 * @param spread Le mode d'étalement décodé (0 à 3).
				 * @param dualStereo Non nul pour la stéréo double ; ignoré en mono.
				 * @param intensity La première bande en stéréo d'intensité ; ignorée en mono.
				 * @param tfRes La résolution temps et fréquence de chaque bande.
				 * @param totalBits Le budget total, en huitièmes de bit.
				 * @param balance Le solde de départ, en huitièmes de bit.
				 * @param LM Le facteur de longueur (0 à 3).
				 * @param codedBands Le nombre de bandes codées.
				 * @param seed La graine du générateur LCG, lue puis mise à jour.
				 * @note Aucune garde à l'entrée : les tableaux doivent avoir la taille annoncée.
				 */
				static void QuantAllBands(NkOpusRangeDecoder &dec, int32 start, int32 end, float32 *X_, float32 *Y_,
										  uint8 *collapseMasks, const int32 *pulses, int32 shortBlocks, int32 spread,
										  int32 dualStereo, int32 intensity, const int32 *tfRes, int32 totalBits,
										  int32 balance, int32 LM, int32 codedBands, uint32 *seed);

				/**
				 * @fn SelfTest
				 * @brief Test structurel : décode les 21 bandes avec une allocation nulle et vérifie que la sortie
				 *        reste saine.
				 * @return true si le test passe.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTQUANTBANDS_H__
