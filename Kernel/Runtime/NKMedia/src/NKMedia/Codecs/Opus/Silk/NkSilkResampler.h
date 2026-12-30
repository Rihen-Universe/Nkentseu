/**
 * @file NkSilkResampler.h
 * @brief Le rééchantillonneur de SILK (silk/resampler*.c), chemin du décodeur seulement, exact au bit.
 * @ingroup MediaModule
 * @note Du débit interne (8, 12 ou 16 kHz) au débit de sortie (24 ou 48 kHz) : suréchantillonnage 2x de haute
 *       qualité (filtres passe-tout) puis interpolation FIR fractionnaire, avec compensation du délai (1 ms).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKRESAMPLER_H__
#define __NKENTSEU_NKMEDIA_NKSILKRESAMPLER_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkSilkResampler
		 * @brief L'état d'un rééchantillonneur SILK du décodeur.
		 * @ingroup MediaModule
		 */
		struct NkSilkResampler {
				static constexpr int32 kMaxIIROrder = 6; ///< Ordre maximal de la partie récursive.
				static constexpr int32 kMaxFIROrder = 36; ///< Ordre maximal de la partie non récursive.
				static constexpr int32 kOrderFIR12 = 8; ///< Ordre de l'interpolation fractionnaire sur 12 phases.
				static constexpr int32 kMaxBatchMs = 10; ///< Durée maximale d'un lot, en millisecondes.

				int32 sIIR[kMaxIIROrder] = {0}; ///< État des filtres récursifs.
				int16 sFIR_i16[kMaxFIROrder] = {0}; ///< Historique de la partie non récursive.
				int16 delayBuf[96] = {0}; ///< Tampon de retard d'entrée.
				int32 invRatio_Q16 = 0; ///< Rapport entrée sur sortie (Q16).
				/// @brief Fréquences d'entrée et de sortie en kHz, taille de lot et retard d'entrée.
				int32 Fs_in_kHz = 16, Fs_out_kHz = 48, batchSize = 160, inputDelay = 0;
				int32 function = 0; ///< 0=copy, 1=up2wrapper, 2=IIR_FIR

				// Décodeur : Fs_in ∈ {8000,12000,16000}, Fs_out ∈ {…,24000,48000}.
				/**
				 * @fn Init
				 * @brief Prépare le rééchantillonneur et choisit le mode : copie, suréchantillonnage 2x exact,
				 *        IIR puis FIR, ou sous-échantillonnage.
				 * @param Fs_Hz_in La fréquence d'entrée (8000, 12000 ou 16000).
				 * @param Fs_Hz_out La fréquence de sortie (24000 ou 48000).
				 */
				void Init(int32 Fs_Hz_in, int32 Fs_Hz_out);
				// Rééchantillonne inLen échantillons → out (inLen*Fs_out/Fs_in échantillons).
				/**
				 * @fn Process
				 * @brief Rééchantillonne inLen échantillons ; out en reçoit inLen x Fs_out / Fs_in.
				 * @param out Reçoit les échantillons de sortie.
				 * @param in Les échantillons d'entrée.
				 * @param inLen Le nombre d'échantillons d'entrée.
				 * @note Vérifié au 24/12/2026 : seul le mode IIR puis FIR est porté ; les modes « 2x exact »
				 *       (par exemple 12 vers 24 kHz) et « sous-échantillonnage » retombent sur la copie et rendent
				 *       inLen échantillons. Constat non corrigé.
				 */
				void Process(int16 *out, const int16 *in, int32 inLen);

				/**
				 * @fn SelfTest
				 * @brief Vérifie que 16 vers 48 kHz choisit le mode IIR puis FIR avec un délai de 7, et rend trois
				 *        fois plus d'échantillons, bornés et déterministes.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKRESAMPLER_H__
