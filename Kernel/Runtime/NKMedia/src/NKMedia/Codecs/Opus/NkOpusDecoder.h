/**
 * @file NkOpusDecoder.h
 * @brief Le décodeur Opus complet (RFC 6716) : il lit l'octet TOC de chaque paquet et envoie chaque trame à CELT,
 *        à SILK ou aux deux (hybride).
 * @ingroup MediaModule
 * @note CELT seul (configurations 16 à 31) : NkCeltDecoder, à 48 kHz. SILK seul (0 à 11) : NkSilkTop puis
 *       NkSilkResampler vers 48 kHz. Hybride (12 à 15) : SILK pour la bande basse, CELT pour la bande haute, sur le
 *       même décodeur à plage. Sortie PCM int16 à 48 kHz, entrelacée en stéréo.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKOPUSDECODER_H__
#define __NKENTSEU_NKMEDIA_NKOPUSDECODER_H__

#include "NKCore/NkTypes.h"
#include "NkOpusPacket.h"
#include "Silk/NkSilkTop.h"
#include "Silk/NkSilkResampler.h"
#include "Celt/NkCeltDecoder.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkOpusDecoder
		 * @brief Le décodeur Opus d'un flux : l'état de SILK, de ses rééchantillonneurs et de CELT, gardé d'un paquet
		 *        à l'autre.
		 * @ingroup MediaModule
		 */
		struct NkOpusDecoder {
				NkSilkTop Silk; ///< Le décodeur SILK.
				NkSilkResampler Resampler;	   ///< canal gauche (ou mono)
				NkSilkResampler ResamplerSide; ///< canal droit (stéréo)
				NkCeltDecoder Celt; ///< Le décodeur CELT.
				int16 SMid[2] = {0, 0}; ///< Les deux derniers échantillons mono de SILK, pour le rééchantillonnage.
				int32 SilkFsKHz = 0; ///< 0 = SILK pas encore configuré
				int32 SilkNbSubfr = 0; ///< Nombre de sous-trames SILK de la trame courante.
				int32 SilkInternalCh = 0; ///< canaux internes SILK du dernier paquet (TOC)
				int32 Channels = 1; ///< Nombre de canaux décodés.
				int32 PrevMode = -1; ///< mode de la trame précédente (reset CELT au changement)

				/**
				 * @fn Init
				 * @brief Prépare le décodeur pour un flux.
				 * @param channels Le nombre de canaux de sortie (1 ou 2).
				 */
				void Init(int32 channels);

				// Décode un paquet Opus → PCM int16 48 kHz (entrelacé si stéréo).
				// Renvoie le nombre total de valeurs int16 écrites (échantillons × canaux).
				/**
				 * @fn DecodePacket
				 * @brief Décode un paquet en PCM int16 à 48 kHz, entrelacé en stéréo.
				 * @param data Le paquet.
				 * @param len Sa taille en octets.
				 * @param out48 La sortie ; prévoir 120 ms par canal (5760 valeurs par canal).
				 * @return Le nombre total de valeurs écrites (échantillons x canaux) ; 0 si le paquet est malformé.
				 * @note Dans un flux stéréo, une trame mono à composante CELT est sautée (le décodeur CELT a un nombre
				 *       de canaux fixe) ; une trame SILK mono est dupliquée.
				 */
				int32 DecodePacket(const uint8 *data, int32 len, int16 *out48);

				/**
				 * @fn SelfTest
				 * @brief Décode un paquet CELT seul de silence forgé (20 ms, mono) et vérifie le nombre d'échantillons.
				 * @return true si le décodage rend 960 échantillons.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKOPUSDECODER_H__
