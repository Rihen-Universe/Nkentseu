/**
 * @file NkOpusPacket.h
 * @brief La structure des paquets Opus (RFC 6716, §3) : l'octet TOC et le découpage en trames.
 * @ingroup MediaModule
 * @note L'octet TOC donne le mode (SILK, hybride, CELT), la bande passante, la durée de trame et la stéréo ; le
 *       découpage suit les codes 0 à 3 (débit constant ou variable, bourrage).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKOPUSPACKET_H__
#define __NKENTSEU_NKMEDIA_NKOPUSPACKET_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @enum NkOpusMode
		 * @brief Le mode de codage d'un paquet : SILK seul, hybride ou CELT seul.
		 * @ingroup MediaModule
		 */
		enum class NkOpusMode { NK_OpusMode_Silk_Only, NK_OpusMode_Hybrid, NK_OpusMode_Celt_Only };
		/**
		 * @enum NkOpusBandwidth
		 * @brief La bande passante codée : 4, 6, 8, 12 ou 20 kHz.
		 * @ingroup MediaModule
		 */
		enum class NkOpusBandwidth {
			NK_OpusBandwidth_Nb, ///< Bande étroite (4 kHz).
			NK_OpusBandwidth_Mb, ///< Bande moyenne (6 kHz).
			NK_OpusBandwidth_Wb, ///< Large bande (8 kHz).
			NK_OpusBandwidth_Swb, ///< Super large bande (12 kHz).
			NK_OpusBandwidth_Fb ///< Pleine bande (20 kHz).
		}; // 4/6/8/12/20 kHz

		/**
		 * @struct NkOpusFrame
		 * @brief La position et la taille d'une trame dans son paquet.
		 * @ingroup MediaModule
		 */
		struct NkOpusFrame {
				usize offset = 0; ///< position de la trame dans le paquet
				usize size = 0;	  ///< taille (octets)
		};

		/**
		 * @struct NkOpusPacketInfo
		 * @brief Ce que l'analyse d'un paquet en tire : configuration, stéréo, mode, bande, durée de trame et trames
		 *        (48 au plus).
		 * @ingroup MediaModule
		 */
		struct NkOpusPacketInfo {
				int32 config = 0; ///< 0..31 (haut de l'octet TOC)
				bool stereo = false; ///< Vrai si le paquet est stéréo.
				NkOpusMode mode = NkOpusMode::NK_OpusMode_Celt_Only; ///< Mode de codage (SILK, hybride ou CELT).
				NkOpusBandwidth bandwidth = NkOpusBandwidth::NK_OpusBandwidth_Fb; ///< Largeur de bande audio.
				float32 frameSizeMs = 20.0f; ///< Durée d'une trame, en millisecondes.
				int32 frameCount = 0; ///< Nombre de trames du paquet.
				NkOpusFrame frames[48]; ///< Les trames du paquet.
		};

		/**
		 * @struct NkOpusPacket
		 * @brief L'analyse des paquets Opus.
		 * @ingroup MediaModule
		 */
		struct NkOpusPacket {
			public:
				// Analyse un paquet Opus (data/len). Renvoie false si malformé.
				/**
				 * @fn Parse
				 * @brief Analyse l'octet TOC d'un paquet et le découpe en trames.
				 * @param data Le paquet.
				 * @param len Sa taille en octets.
				 * @param out La description du paquet.
				 * @return false si le paquet est vide ou malformé : longueurs de trames qui débordent, nombre de trames
				 *         hors de 1..48, bourrage trop long, reste impair (code 1) ou non divisible (code 3 à débit
				 *         constant).
				 */
				static bool Parse(const uint8 *data, usize len, NkOpusPacketInfo &out);

				// Auto-test headless (table de config + découpage codes 0-3 synthétiques).
				/**
				 * @fn SelfTest
				 * @brief Vérifie quelques points de la table de configuration et le découpage de paquets synthétiques
				 *        des codes 0 à 3.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKOPUSPACKET_H__
