// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.

/**
 * @file NkAacEncoder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Un codeur AAC-LC minimal (ISO/IEC 14496-3), écrit le 23/10 pour le son du Direct de NKCode (le micro).
 * @ingroup MediaModule
 * @note Fenêtre longue seulement (ONLY_LONG_SEQUENCE, sinus), MDCT 2048 par repliement TDAC et DCT-IV par FFT de
 *       512 points, un élément CPE stéréo en M/S sur toutes les bandes (un micro mono donne S nul), livre de code 11
 *       (ZERO_HCB pour une bande nulle), un seul facteur d'échelle par trame, cherché par dichotomie sous le budget
 *       du débit. Les tables Huffman sont celles du décodeur maison (NkAacHuffmanTables.cpp). Prouvé le 23/10 par
 *       ffmpeg : une sinusoïde de 440 Hz revient à 440,0 Hz, à son niveau, rapport signal sur bruit 77,7 dB, sans
 *       décalage. La trame k code la fenêtre [bloc k, bloc k+1] : le décodeur en rend exactement le bloc k, au prix
 *       d'un bloc d'avance à l'encodage.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAACENCODER_H__
#define __NKENTSEU_NKMEDIA_NKAACENCODER_H__
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace media {
		/**
		 * @class NkAacEncoder
		 * @brief Le codeur AAC-LC stéréo du Direct.
		 * @ingroup MediaModule
		 */
		class NkAacEncoder {
			public:
				/**
				 * @fn Open
				 * @brief Ouvre le codeur.
				 * @param sampleRate La fréquence : 44 100 Hz seulement pour l'instant (le Direct).
				 * @param debit Le débit en bit/s (128 000 conseillé).
				 * @return false si la fréquence n'est pas 44 100 Hz, si le débit n'est pas positif ou si les tables
				 *         manquent.
				 */
				bool Open(int32 sampleRate, int32 debit);
				/**
				 * @fn EncodeFrame
				 * @brief Code la fenêtre [bloc k, bloc k+1] de 2048 échantillons par canal en une trame brute
				 *        (raw_data_block).
				 * @param left Les 2048 échantillons du canal gauche, à l'échelle int16 (+-32767).
				 * @param right Les 2048 échantillons du canal droit, à la même échelle.
				 * @param trame La trame produite.
				 * @return false si le codeur n'est pas ouvert ou si un canal est nul.
				 */
				bool EncodeFrame(const float32 *left, const float32 *right, NkVector<uint8> &trame);
				/**
				 * @fn AudioSpecificConfig
				 * @brief L'AudioSpecificConfig de 2 octets : AAC LC, la fréquence, 2 canaux.
				 * @param sampleRate La fréquence.
				 * @param out Les 2 octets écrits.
				 * @return 2 ; 0 si la fréquence n'est pas dans la table AAC.
				 */
				static int32 AudioSpecificConfig(int32 sampleRate, uint8 out[2]);
				/**
				 * @fn SelfTestMdct
				 * @brief Compare la MDCT rapide à la formule directe sur des données pseudo-aléatoires.
				 * @return L'écart relatif.
				 */
				static float64 SelfTestMdct();

				/**
				 * @fn LastFactor
				 * @brief Le facteur d'échelle retenu pour la dernière trame codée.
				 * @return Ce facteur.
				 */
				int32 LastFactor() const {
					return mLastFactor;
				}

				// (bancs) contre-epreuve : la MDCT sans le facteur 2 de la norme (le son sort a moitie).
				bool mutationWithoutFactorTwo = false;

			private:
				bool mOpen = false;
				int32 mSfIndex = 4;
				int32 mBudget = 0; ///< bits par trame
				int32 mMaxSfb = 0;
				const uint16 *mSwb = nullptr;
				int32 mLastFactor = 0;
				float32 mM[1024], mS[1024];
				int32 mQ[1024];
		};
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAACENCODER_H__
