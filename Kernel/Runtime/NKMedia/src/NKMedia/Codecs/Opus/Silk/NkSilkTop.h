// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkSilkTop.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le décodage d'un paquet SILK entier (RFC 6716 § 4.2.1, dec_API.c), mono ou stéréo, en PCM au débit
 *        interne (8, 12 ou 16 kHz).
 * @ingroup MediaModule
 * @note Lit l'en-tête de la couche LP (drapeaux VAD par trame et drapeau LBRR, deux fois en stéréo), puis décode
 *       chaque trame (la première indépendante, les suivantes conditionnelles). Stéréo : poids de prédiction
 *       milieu et côtés (stereo_decode_pred), drapeau « milieu seul » quand le VAD des côtés est nul, remise
 *       à zéro du canal des côtés à la reprise, conversion vers gauche et droite avec interpolation des prédicteurs
 *       sur 8 ms (stereo_MS_to_LR). Le rééchantillonnage vers 48 kHz se fait ensuite (NkSilkResampler).
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKTOP_H__
#define __NKENTSEU_NKMEDIA_NKSILKTOP_H__

#include "NkSilkDecoder.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkSilkTop
		 * @brief Le décodeur de paquets SILK : canal milieu (ou mono), canal des côtés et état stéréo, gardés
		 *        d'un paquet à l'autre.
		 * @ingroup MediaModule
		 */
		struct NkSilkTop {
				NkSilkDecoder dec;	   // canal mid (ou mono) — état persistant (inter-paquets)
				NkSilkDecoder decSide; // canal side (stéréo seulement)
				// État stéréo (stereo_dec_state de libopus).
				int32 predPrevQ13[2] = {0, 0};
				int16 sMid[2] = {0, 0};
				int16 sSide[2] = {0, 0};
				int32 prevDecodeOnlyMiddle = 0;
				int32 stereo = 0;

				/**
				 * @fn Init
				 * @brief Prépare un décodeur mono.
				 * @param fs_kHz La fréquence interne en kHz (8, 12 ou 16).
				 * @param nb_subfr Le nombre de sous-trames (2 ou 4).
				 */
				void Init(int32 fs_kHz, int32 nb_subfr) {
					Init(fs_kHz, nb_subfr, 1);
				}

				/**
				 * @fn Init
				 * @brief Prépare le décodeur ; en stéréo, prépare aussi le canal des côtés et remet l'état stéréo
				 *        à zéro.
				 * @param fs_kHz La fréquence interne en kHz.
				 * @param nb_subfr Le nombre de sous-trames.
				 * @param nChannels 2 pour la stéréo, toute autre valeur pour le mono.
				 */
				void Init(int32 fs_kHz, int32 nb_subfr, int32 nChannels);

				// Décode un paquet SILK (nFramesPerPacket trames) → PCM interne.
				// MONO : out = trames concaténées (frame_length échantillons chacune) ;
				// renvoie le nombre d'échantillons écrits.
				// STÉRÉO : out = par trame, (frame_length+2) échantillons GAUCHE puis
				// (frame_length+2) DROITE — les 2 premiers de chaque bloc sont le tampon
				// inter-trames (convention libopus : le resampler amont lit &x[1]) ;
				// renvoie le nombre total d'int16 écrits.
				// ⚠️ Suppose un flux SANS FEC (LBRR = 0).
				/**
				 * @fn DecodePacket
				 * @brief Décode un paquet SILK de nFramesPerPacket trames en PCM au débit interne.
				 * @param rd Le décodeur à plage.
				 * @param nFramesPerPacket Le nombre de trames du paquet.
				 * @param out Mono : les trames à la suite, frame_length échantillons chacune. Stéréo : pour chaque
				 *        trame, frame_length + 2 échantillons de gauche puis autant de droite ; les deux premiers de
				 *        chaque bloc sont le tampon entre trames (convention libopus : le rééchantillonneur lit
				 *        à partir de &x[1]).
				 * @return Le nombre d'échantillons écrits en mono, le nombre total d'int16 écrits en stéréo.
				 * @note Suppose un flux sans FEC : le drapeau LBRR est lu puis ignoré, donc un paquet qui porte des
				 *       trames LBRR serait mal lu.
				 */
				int32 DecodePacket(NkOpusRangeDecoder &rd, int32 nFramesPerPacket, int16 *out);

				/**
				 * @fn SelfTest
				 * @brief Encode un en-tête (VAD, LBRR nul) et des trames, décode le paquet et vérifie le résultat.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKTOP_H__
