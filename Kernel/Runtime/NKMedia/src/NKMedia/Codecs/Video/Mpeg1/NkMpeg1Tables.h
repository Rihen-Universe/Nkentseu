// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkMpeg1Tables.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les tables du format MPEG-1 Video (ISO/IEC 11172-2) : matrice intra, zig-zag, VLC des coefficients DC et AC,
 *        VLC des vecteurs de mouvement et du motif de blocs codés.
 * @ingroup MediaModule
 * @note Ce sont des constantes du format, réutilisables comme les eBands d'Opus ; l'algorithme d'encodage est
 *       réécrit.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKMPEG1TABLES_H__
#define __NKENTSEU_NKMEDIA_NKMPEG1TABLES_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkMpeg1Tables
		 * @brief L'accès aux tables MPEG-1 Video ; chaque fonction rend un tableau constant du format.
		 * @ingroup MediaModule
		 */
		struct NkMpeg1Tables {
			public:
				/**
				 * @fn IntraMatrix
				 * @brief La matrice de quantification intra par défaut.
				 * @return 64 valeurs, en ordre raster.
				 */
				static const uint16 *IntraMatrix(); // 64, ordre raster
				/**
				 * @fn ZigZag
				 * @brief Le balayage zig-zag.
				 * @return 64 valeurs : pour chaque position de balayage, l'indice raster.
				 */
				static const uint8 *ZigZag(); // 64 : index raster pour la position de scan
				/**
				 * @fn DcLumCode
				 * @brief Les codes VLC de la taille du DC luma.
				 * @return 12 codes, indexés par la taille (0 à 11).
				 */
				static const uint16 *DcLumCode(); // 12
				/**
				 * @fn DcLumBits
				 * @brief Les longueurs en bits des codes de DcLumCode.
				 * @return 12 longueurs.
				 */
				static const uint8 *DcLumBits(); // 12
				/**
				 * @fn DcChromaCode
				 * @brief Les codes VLC de la taille du DC chroma.
				 * @return 12 codes, indexés par la taille (0 à 11).
				 */
				static const uint16 *DcChromaCode(); // 12
				/**
				 * @fn DcChromaBits
				 * @brief Les longueurs en bits des codes de DcChromaCode.
				 * @return 12 longueurs.
				 */
				static const uint8 *DcChromaBits(); // 12
				// AC : 111 entrées (run/level) + escape(111) + EOB(112).
				/**
				 * @fn AcVlc
				 * @brief Les codes VLC des coefficients AC : 111 couples (course, niveau), puis l'échappement (111) et
				 *        la fin de bloc (112).
				 * @return Un tableau de 113 paires {code, bits}.
				 */
				static const uint16 (*AcVlc())[2]; // [113][2] : {code, bits}
				/**
				 * @fn AcRun
				 * @brief La course de chacun des 111 couples de AcVlc.
				 * @return 111 courses.
				 */
				static const int8 *AcRun(); // 111
				/**
				 * @fn AcLevel
				 * @brief Le niveau (valeur absolue) de chacun des 111 couples de AcVlc.
				 * @return 111 niveaux.
				 */
				static const int8 *AcLevel(); // 111
				static constexpr int32 kAcCount = 111;
				static constexpr int32 kAcEscape = 111;
				static constexpr int32 kAcEob = 112;

				/**
				 * @fn FindAc
				 * @brief L'indice VLC d'un couple (course, niveau).
				 * @param run La course de zéros.
				 * @param absLevel La valeur absolue du niveau.
				 * @return L'indice dans AcVlc ; -1 si le couple n'a pas de code (il passe alors par l'échappement).
				 */
				static int32 FindAc(int32 run, int32 absLevel);

				// --- P-frames ---
				/**
				 * @fn MotionVlc
				 * @brief Les codes VLC des vecteurs de mouvement des images P.
				 * @return Un tableau de 17 paires {code, bits}, indexé par |motion_code| (0 à 16).
				 */
				static const uint8 (*MotionVlc())[2]; // [17][2] : {code, bits}, index = |mv_code| 0..16
				/**
				 * @fn CbpVlc
				 * @brief Les codes VLC du motif de blocs codés (coded_block_pattern).
				 * @return Un tableau de 64 paires {code, bits}, indexé par le motif (1 à 63 utilisés).
				 */
				static const uint8 (*CbpVlc())[2]; // [64][2] : {code, bits}, index = coded_block_pattern 1..63
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKMPEG1TABLES_H__
