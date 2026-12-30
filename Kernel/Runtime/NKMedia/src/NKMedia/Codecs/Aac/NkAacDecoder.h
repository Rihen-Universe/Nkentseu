// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkAacDecoder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le décodeur AAC-LC (ISO/IEC 14496-3) : il décode un raw_data_block en PCM en enchaînant NkAacIcs,
 *        NkAacDequant et NkAacFilterbank.
 * @ingroup MediaModule
 * @note Mono (SCE) et stéréo (CPE avec M/S, intensité, PNS, TNS) ; résultat comparé à ffmpeg (corrélation
 *       1.000000). Un raw_data_block donne 1024 échantillons par canal.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAACDECODER_H__
#define __NKENTSEU_NKMEDIA_NKAACDECODER_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Aac/NkAacFilterbank.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkAacDecoder
		 * @brief Le décodeur AAC-LC d'un flux ; il garde le recouvrement des bancs de filtres et l'état du bruit PNS
		 *        d'une trame à l'autre.
		 * @ingroup MediaModule
		 */
		struct NkAacDecoder {
			public:
				// `sampleRate` en Hz, `channels` (1 ou 2). Renvoie false si config non gérée.
				/**
				 * @fn Init
				 * @brief Prépare le décodeur.
				 * @param sampleRate La fréquence en Hz.
				 * @param channels Le nombre de canaux : 2 pour la stéréo, toute autre valeur donne 1.
				 * @return false si la fréquence n'est pas dans la table AAC.
				 */
				bool Init(int32 sampleRate, int32 channels);

				// Décode un raw_data_block (`data/len`) → `pcmOut` (int16 entrelacé, 1024
				// échantillons/canal). Renvoie le nombre d'échantillons par canal (0 si échec).
				/**
				 * @fn DecodeFrame
				 * @brief Décode un raw_data_block en PCM int16 entrelacé.
				 * @param data Le bloc.
				 * @param len Sa taille en octets.
				 * @param pcmOut La sortie : 1024 échantillons par canal ; un canal non décodé est rempli de silence.
				 * @return 1024 ; 0 si un canal ne se lit pas, si un élément CCE ou PCE est rencontré, si msMask vaut 3
				 *         ou si la lecture dépasse le bloc.
				 */
				int32 DecodeFrame(const uint8 *data, int32 len, int16 *pcmOut);

				/**
				 * @fn SelfTest
				 * @brief Décode un bloc réduit à ID_END et vérifie qu'il donne 1024 échantillons de silence.
				 * @return true si c'est le cas.
				 */
				static bool SelfTest();

			private:
				int32 mSfIndex = 3;
				int32 mChannels = 1;
				int32 mPrevWindowShape[2] = {0, 0};
				uint32 mRandomState = 0x1f2e3d4c; // état RNG PNS (LCG ffmpeg), persistant / trames+canaux
				NkAacFilterbank mFb[2];
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAACDECODER_H__
