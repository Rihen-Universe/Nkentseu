// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkH264Cavlc.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief CAVLC de H.264 (§ 9.2) : le codage entropique des coefficients résiduels d'un bloc 4x4.
 * @ingroup MediaModule
 * @note coeff_token (total_coeff et trailing_ones selon le contexte nC), signes des trailing ones, niveaux
 *       (préfixe et suffixe adaptatifs), total_zeros, run_before. Tables de la norme, relevées dans minih264 et
 *       vérifiées. Réécrit à la sauce Nkentseu.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKH264CAVLC_H__
#define __NKENTSEU_NKMEDIA_NKH264CAVLC_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Video/H264/NkH264BitWriter.h"
#include "NKMedia/Codecs/Video/H264/NkH264BitReader.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkH264Cavlc
		 * @brief Le codage et le décodage CAVLC d'un bloc résiduel.
		 * @ingroup MediaModule
		 */
		struct NkH264Cavlc {
			public:
				// Encode un bloc résiduel. `coef` = coefficients en ordre de BALAYAGE (zig-zag),
				// `maxNumCoeff` = 16 (bloc complet / DC luma), 15 (AC de l'Intra_16×16), 4 (DC chroma 2×2).
				// `nC` = contexte (moyenne des coeffs non nuls voisins) ; nC = -1 pour le DC chroma.
				// Renvoie total_coeff (pour la mise à jour du contexte nC des voisins).
				/**
				 * @fn EncodeResidual
				 * @brief Encode un bloc résiduel.
				 * @param bs L'écrivain de bits.
				 * @param coef Les coefficients, dans l'ordre de balayage (zigzag).
				 * @param maxNumCoeff 16 (bloc complet ou DC de luma), 15 (AC de l'Intra 16x16) ou 4 (DC de chroma 2x2).
				 * @param nC Le contexte (moyenne des coefficients non nuls voisins) ; -1 pour le DC de chroma.
				 * @return total_coeff, qui sert au contexte nC des voisins.
				 */
				static int32 EncodeResidual(NkH264BitWriter &bs, const int32 *coef, int32 maxNumCoeff, int32 nC);

				// DÉCODE un bloc résiduel (le miroir de EncodeResidual). Remplit `coefOut[0..maxNumCoeff-1]`
				// (ordre de balayage, mis à zéro d'abord) et renvoie total_coeff. `nC` = même contexte.
				/**
				 * @fn DecodeResidual
				 * @brief Décode un bloc résiduel, le miroir de EncodeResidual.
				 * @param bs Le lecteur de bits.
				 * @param coefOut Mis à zéro puis rempli de maxNumCoeff coefficients, dans l'ordre de balayage.
				 * @param maxNumCoeff Le nombre de coefficients du bloc (16, 15 ou 4).
				 * @param nC Le même contexte qu'à l'encodage.
				 * @return total_coeff ; 0 aussi si aucun coeff_token ne correspond aux bits lus.
				 */
				static int32 DecodeResidual(NkH264BitReader &bs, int32 *coefOut, int32 maxNumCoeff, int32 nC);

				/**
				 * @fn SelfTest
				 * @brief Encode des blocs connus, vérifie total_coeff, puis l'aller-retour encodage, décodage
				 *        (blocs 4x4 et DC de chroma).
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKH264CAVLC_H__
