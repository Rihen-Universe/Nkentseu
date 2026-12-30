/**
 * @file NkSilkNlsf.h
 * @brief Les NLSF de SILK (RFC 6716 § 4.2.7.5), port fidèle de NLSF_decode.c, NLSF_unpack.c, NLSF_stabilize.c et
 *        de la partie LSF de decode_indices.c.
 * @ingroup MediaModule
 * @note Le vecteur NLSF Q15 se reconstruit depuis les indices : VQ du premier étage (CB1), résidu prédictif du
 *       second étage, poids inverses, puis stabilisation (ordre croissant, distance minimale). La conversion en
 *       LPC passe par NkSilkLpc. Dictionnaires NB/MB et WB générés depuis la référence, exacts au bit.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKNLSF_H__
#define __NKENTSEU_NKMEDIA_NKSILKNLSF_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		// POD miroir de silk_NLSF_CB_struct (libopus).
		/**
		 * @struct NkSilkNlsfCB
		 * @brief Un dictionnaire NLSF, miroir de silk_NLSF_CB_struct.
		 * @ingroup MediaModule
		 */
		struct NkSilkNlsfCB {
				int16 nVectors; ///< Nombre de vecteurs du premier étage.
				int16 order; ///< Ordre du filtre.
				int16 quantStepSize_Q16; ///< Pas de quantification (Q16).
				int16 invQuantStepSize_Q6; ///< Inverse du pas de quantification (Q6).
				const uint8 *CB1_NLSF_Q8; ///< Dictionnaire du premier étage (Q8).
				const int16 *CB1_Wght_Q9; ///< Poids du premier étage (Q9).
				const uint8 *CB1_iCDF; ///< Distributions cumulées inverses du premier étage.
				const uint8 *pred_Q8; ///< Coefficients de prédiction du second étage (Q8).
				const uint8 *ec_sel; ///< Sélection des tables entropiques du second étage.
				const uint8 *ec_iCDF; ///< Distributions cumulées inverses du second étage.
				const uint8 *ec_Rates_Q5; ///< Coûts en bits du second étage (Q5).
				const int16 *deltaMin_Q15; ///< Écarts minimaux entre NLSF voisines (Q15).
		};

		// Codebooks NLSF (définis dans NkSilkNlsfTables.cpp, générés depuis libopus).
		extern const NkSilkNlsfCB kNlsfCB_NB_MB; // order 10 (NB/MB)
		extern const NkSilkNlsfCB kNlsfCB_WB;	 // order 16 (WB)

		/**
		 * @struct NkSilkNlsf
		 * @brief La lecture des indices NLSF, la reconstruction du vecteur et sa stabilisation.
		 * @ingroup MediaModule
		 */
		struct NkSilkNlsf {
				// Décode le chemin d'index NLSF (CB1 + résidus étage-2) depuis le range
				// decoder → NLSFIndices[ order + 1 ]. signalType ∈ {0,1,2}.
				/**
				 * @fn DecodeIndices
				 * @brief Lit les indices NLSF : l'entrée CB1 puis les résidus du second étage.
				 * @param dec Le décodeur à plage.
				 * @param NLSFIndices Reçoit order + 1 indices.
				 * @param cb Le dictionnaire.
				 * @param signalType Le type de signal (0, 1 ou 2).
				 */
				static void DecodeIndices(NkOpusRangeDecoder &dec, int8 *NLSFIndices, const NkSilkNlsfCB *cb,
										  int32 signalType);

				// Reconstruit le vecteur NLSF Q15 [order] depuis NLSFIndices + codebook.
				/**
				 * @fn Decode
				 * @brief Reconstruit le vecteur NLSF, stabilisé.
				 * @param pNLSF_Q15 Reçoit order valeurs en Q15.
				 * @param NLSFIndices Les order + 1 indices.
				 * @param cb Le dictionnaire.
				 */
				static void Decode(int16 *pNLSF_Q15, const int8 *NLSFIndices, const NkSilkNlsfCB *cb);

				// Stabilise un vecteur NLSF (ordre croissant + distance min). [order]
				/**
				 * @fn Stabilize
				 * @brief Stabilise un vecteur NLSF : ordre croissant et distance minimale entre voisins.
				 * @param NLSF_Q15 Les L valeurs, corrigées sur place.
				 * @param NDeltaMin_Q15 Les L + 1 distances minimales.
				 * @param L L'ordre.
				 */
				static void Stabilize(int16 *NLSF_Q15, const int16 *NDeltaMin_Q15, int32 L);

				/**
				 * @fn SelfTest
				 * @brief Vérifie l'aller-retour des indices, la reconstruction et la stabilisation.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKNLSF_H__
