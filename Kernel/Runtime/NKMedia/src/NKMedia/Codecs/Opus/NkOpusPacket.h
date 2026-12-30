// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkOpusPacket.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La structure des paquets Opus (RFC 6716, §3) : l'octet TOC et le découpage en trames.
 * @ingroup MediaModule
 * @note L'octet TOC donne le mode (SILK, hybride, CELT), la bande passante, la durée de trame et la stéréo ; le
 *       découpage suit les codes 0 à 3 (débit constant ou variable, bourrage).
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
			NK_OpusBandwidth_Nb,
			NK_OpusBandwidth_Mb,
			NK_OpusBandwidth_Wb,
			NK_OpusBandwidth_Swb,
			NK_OpusBandwidth_Fb
		}; // 4/6/8/12/20 kHz

		/**
		 * @struct NkOpusFrame
		 * @brief La position et la taille d'une trame dans son paquet.
		 * @ingroup MediaModule
		 */
		struct NkOpusFrame {
				usize offset = 0; // position de la trame dans le paquet
				usize size = 0;	  // taille (octets)
		};

		/**
		 * @struct NkOpusPacketInfo
		 * @brief Ce que l'analyse d'un paquet en tire : configuration, stéréo, mode, bande, durée de trame et trames
		 *        (48 au plus).
		 * @ingroup MediaModule
		 */
		struct NkOpusPacketInfo {
				int32 config = 0; // 0..31 (haut de l'octet TOC)
				bool stereo = false;
				NkOpusMode mode = NkOpusMode::NK_OpusMode_Celt_Only;
				NkOpusBandwidth bandwidth = NkOpusBandwidth::NK_OpusBandwidth_Fb;
				float32 frameSizeMs = 20.0f;
				int32 frameCount = 0;
				NkOpusFrame frames[48];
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
