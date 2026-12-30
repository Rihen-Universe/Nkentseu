// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkH264Transform.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les transformées et la quantification de H.264 (ISO 14496-10) : transformée entière 4x4 et 8x8, Hadamard
 *        4x4 et 2x2, quantification et déquantification pilotées par le QP.
 * @ingroup MediaModule
 * @note La transformée entière se passe de multiplications irrationnelles ; les tables normAdjust et MF sont
 *       celles de la norme. Réécrit à la sauce Nkentseu.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKH264TRANSFORM_H__
#define __NKENTSEU_NKMEDIA_NKH264TRANSFORM_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkH264Transform
		 * @brief Les transformées entières et la quantification de H.264, en fonctions statiques.
		 * @ingroup MediaModule
		 */
		struct NkH264Transform {
			public:
				// Cœur : transformée 4×4 directe/inverse (blocs 16 coeffs, raster).
				/**
				 * @fn Forward4x4
				 * @brief Transformée entière 4x4 directe.
				 * @param in Le résidu, 16 valeurs en ordre raster.
				 * @param out Reçoit les 16 coefficients.
				 */
				static void Forward4x4(const int32 in[16], int32 out[16]);
				/**
				 * @fn Inverse4x4
				 * @brief Transformée entière 4x4 inverse, arrondi (x + 32) >> 6 compris.
				 * @param in Les 16 coefficients déquantifiés.
				 * @param out Reçoit le résidu.
				 */
				static void Inverse4x4(const int32 in[16], int32 out[16]); // inclut (·+32)>>6

				// Hadamard 4×4 (DC de l'Intra_16×16 / chroma).
				/**
				 * @fn HadamardForward4x4
				 * @brief Hadamard 4x4 directe, pour les DC de l'Intra 16x16.
				 * @param in Les 16 DC.
				 * @param out Reçoit les 16 valeurs transformées.
				 */
				static void HadamardForward4x4(const int32 in[16], int32 out[16]);
				/**
				 * @fn HadamardInverse4x4
				 * @brief Hadamard 4x4 inverse.
				 * @param in Les 16 valeurs.
				 * @param out Reçoit les 16 DC.
				 */
				static void HadamardInverse4x4(const int32 in[16], int32 out[16]);

				// Quantifie un bloc 4×4 (résidu transformé) → niveaux `lvl`. `qp` 0..51. `intra` change l'arrondi.
				/**
				 * @fn Quant4x4
				 * @brief Quantifie un bloc 4x4 transformé.
				 * @param coef Les 16 coefficients.
				 * @param lvl Reçoit les 16 niveaux.
				 * @param qp Le QP, de 0 à 51.
				 * @param intra true pour l'arrondi des blocs intra (1/3), false pour l'inter (1/6).
				 */
				static void Quant4x4(const int32 coef[16], int32 lvl[16], int32 qp, bool intra);
				// Déquantifie les niveaux → coefficients (avant transformée inverse).
				// `w` (optionnel) = liste de quantification 4×4 en ordre RASTER (16 valeurs, profil High
				// avec scaling matrices custom) ; nullptr = liste PLATE (weightScale=16, chemin prouvé).
				/**
				 * @fn Dequant4x4
				 * @brief Déquantifie un bloc 4x4, avant la transformée inverse.
				 * @param lvl Les 16 niveaux.
				 * @param coef Reçoit les 16 coefficients.
				 * @param qp Le QP.
				 * @param w La liste de quantification 4x4 en ordre raster (profil High) ; nullptr pour la liste
				 *        plate (weightScale = 16, le chemin prouvé).
				 */
				static void Dequant4x4(const int32 lvl[16], int32 coef[16], int32 qp, const uint8 *w = nullptr);

				// Quant/dequant du DC (après Hadamard), pour l'Intra_16×16 luma (nDC=16) / chroma (nDC=4).
				// `w00` = weightScale de la position (0,0) de la liste (16 = plat).
				/**
				 * @fn QuantDC
				 * @brief Quantifie les DC après Hadamard (classe 0, facteur 2 de la norme § 8.5.10).
				 * @param dc Les DC transformés.
				 * @param lvl Reçoit les niveaux.
				 * @param n Le nombre de DC : 16 pour la luma de l'Intra 16x16, 4 pour la chroma.
				 * @param qp Le QP.
				 * @param intra true pour l'arrondi intra.
				 */
				static void QuantDC(const int32 dc[16], int32 lvl[16], int32 n, int32 qp, bool intra);
				/**
				 * @fn DequantDC
				 * @brief Déquantifie les DC, appliquée après l'Hadamard inverse (§ 8.5.10.2).
				 * @param lvl Les valeurs après Hadamard inverse.
				 * @param dc Reçoit les DC déquantifiés.
				 * @param n Le nombre de DC (16 ou 4).
				 * @param qp Le QP.
				 * @param w00 Le weightScale de la position (0, 0) de la liste ; 16 pour la liste plate.
				 */
				static void DequantDC(const int32 lvl[16], int32 dc[16], int32 n, int32 qp, int32 w00 = 16);

				// Transformée 8×8 (profil High). Inverse §8.5.13.2 (blocs 64 coeffs raster, inclut (·+32)>>6)
				// et déquantification 8×8 §8.5.13.1 (scaling lists FLAT = défaut x264).
				/**
				 * @fn Inverse8x8
				 * @brief Transformée entière 8x8 inverse du profil High (§ 8.5.13.2), arrondi (x + 32) >> 6 compris.
				 * @param in Les 64 coefficients en ordre raster.
				 * @param out Reçoit le résidu.
				 */
				static void Inverse8x8(const int32 in[64], int32 out[64]);
				// `w` (optionnel) = liste 8×8 en ordre RASTER (64 valeurs) ; nullptr = plate (weightScale=16).
				/**
				 * @fn Dequant8x8
				 * @brief Déquantifie un bloc 8x8 (§ 8.5.13.1).
				 * @param lvl Les 64 niveaux.
				 * @param coef Reçoit les 64 coefficients.
				 * @param qp Le QP.
				 * @param w La liste 8x8 en ordre raster ; nullptr pour la liste plate (le défaut de x264).
				 */
				static void Dequant8x8(const int32 lvl[64], int32 coef[64], int32 qp, const uint8 *w = nullptr);

				// Chroma 4:2:0 : transformée DC 2×2 (Hadamard, directe = inverse), quant/dequant DC chroma
				// (échelle spec 8.5.11 : facteur ×16, décalage >>5), et table de QP chroma (qPi → QPc).
				/**
				 * @fn Hadamard2x2
				 * @brief Hadamard 2x2 des DC de chroma 4:2:0 ; la directe est aussi l'inverse.
				 * @param in Les 4 DC.
				 * @param out Reçoit les 4 valeurs.
				 */
				static void Hadamard2x2(const int32 in[4], int32 out[4]);
				/**
				 * @fn QuantChromaDC
				 * @brief Quantifie les 4 DC de chroma.
				 * @param f Les DC après Hadamard 2x2.
				 * @param lvl Reçoit les 4 niveaux.
				 * @param qp Le QP de chroma.
				 * @param intra true pour l'arrondi intra.
				 */
				static void QuantChromaDC(const int32 f[4], int32 lvl[4], int32 qp, bool intra);
				/**
				 * @fn DequantChromaDC
				 * @brief Déquantifie les 4 DC de chroma (§ 8.5.11 : facteur 16, décalage >> 5).
				 * @param g Les valeurs après Hadamard 2x2.
				 * @param dc Reçoit les 4 DC.
				 * @param qp Le QP de chroma.
				 * @param w00 Le weightScale de la position (0, 0) ; 16 pour la liste plate.
				 */
				static void DequantChromaDC(const int32 g[4], int32 dc[4], int32 qp, int32 w00 = 16);
				/**
				 * @fn ChromaQp
				 * @brief Le QP de chroma tiré du QP de luma (table 8-15).
				 * @param lumaQp Le QP de luma, borné à 0..51.
				 * @return QPc : l'identité sous 30, puis compressé jusqu'à 39.
				 */
				static int32 ChromaQp(int32 lumaQp);

				/**
				 * @fn SelfTest
				 * @brief Vérifie l'aller-retour des transformées et de la quantification (PSNR élevé à bas QP).
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKH264TRANSFORM_H__
