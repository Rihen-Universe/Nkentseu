// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkHevcCabac.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le CABAC de HEVC (§9.3) : les contextes propres à H.265 et leur initialisation ; le moteur arithmétique est
 *        celui de H.264.
 * @ingroup MediaModule
 * @note Le moteur (tables 9-44 et 9-45, range 510, DecodeDecision, DecodeBypass, DecodeTerminate) est identique
 *       à celui de H.264 : NkCabacEngine de NkH264Cabac.h est réutilisé tel quel. Propre à HEVC : un initValue de
 *       8 bits par contexte (§9.3.2.2), qui donne m = slopeIdx * 5 - 45 et n = (offsetIdx << 3) - 16, puis la formule
 *       preCtxState de H.264 (NkCabacInitOne) ; les tables de trois initType alignées sur la référence ffmpeg
 *       (libavcodec/hevc/cabac.c) et vérifiées contre elle. L'ancien en-tête annonçait le décodage des éléments de
 *       CTU « dans les briques suivantes » : périmé au 24/12/2026, il est dans NkHevcCtu.cpp.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKHEVCCABAC_H__
#define __NKENTSEU_NKMEDIA_NKHEVCCABAC_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Video/H264/NkH264Cabac.h"

namespace nkentseu {
	namespace media {

		// Index de DÉPART des contextes de chaque élément de syntaxe dans le tableau
		// d'états (chaînés pour éviter toute erreur d'arithmétique manuelle). Même
		// disposition que la référence ffmpeg. Les éléments 100% bypass (sao_offset_sign,
		// mpm_idx, coeff_sign…) n'ont pas de contexte et n'apparaissent pas ici.
		/**
		 * @enum NkHevcCtxIdx
		 * @brief L'indice de départ des contextes de chaque élément de syntaxe dans NkHevcCabacState::ctx ;
		 *        NK_HevcCtxIdx_HEVC_Context_Count en donne le nombre total (179).
		 * @ingroup MediaModule
		 * @note Même disposition que la référence ffmpeg ; les éléments décodés seulement en bypass n'y figurent pas.
		 */
		enum NkHevcCtxIdx : nk_int32 {
			NK_HevcCtxIdx_Sao_Merge_Flag = 0,													// 1 ctx
			NK_HevcCtxIdx_Sao_Type_Idx = NK_HevcCtxIdx_Sao_Merge_Flag + 1,						// 1
			NK_HevcCtxIdx_Split_Cu_Flag = NK_HevcCtxIdx_Sao_Type_Idx + 1,						// 3
			NK_HevcCtxIdx_Cu_Transquant_Bypass = NK_HevcCtxIdx_Split_Cu_Flag + 3,				// 1
			NK_HevcCtxIdx_Skip_Flag = NK_HevcCtxIdx_Cu_Transquant_Bypass + 1,					// 3
			NK_HevcCtxIdx_Cu_Qp_Delta = NK_HevcCtxIdx_Skip_Flag + 3,							// 3
			NK_HevcCtxIdx_Pred_Mode_Flag = NK_HevcCtxIdx_Cu_Qp_Delta + 3,						// 1
			NK_HevcCtxIdx_Part_Mode = NK_HevcCtxIdx_Pred_Mode_Flag + 1,							// 4
			NK_HevcCtxIdx_Prev_Intra_Luma_Pred = NK_HevcCtxIdx_Part_Mode + 4,					// 1
			NK_HevcCtxIdx_Intra_Chroma_Pred_Mode = NK_HevcCtxIdx_Prev_Intra_Luma_Pred + 1,		// 2
			NK_HevcCtxIdx_Merge_Flag = NK_HevcCtxIdx_Intra_Chroma_Pred_Mode + 2,				// 1
			NK_HevcCtxIdx_Merge_Idx = NK_HevcCtxIdx_Merge_Flag + 1,								// 1
			NK_HevcCtxIdx_Inter_Pred_Idc = NK_HevcCtxIdx_Merge_Idx + 1,							// 5
			NK_HevcCtxIdx_Ref_Idx_L0 = NK_HevcCtxIdx_Inter_Pred_Idc + 5,						// 2
			NK_HevcCtxIdx_Ref_Idx_L1 = NK_HevcCtxIdx_Ref_Idx_L0 + 2,							// 2
			NK_HevcCtxIdx_Abs_Mvd_Greater_0 = NK_HevcCtxIdx_Ref_Idx_L1 + 2,						// 2
			NK_HevcCtxIdx_Abs_Mvd_Greater_1 = NK_HevcCtxIdx_Abs_Mvd_Greater_0 + 2,				// 2
			NK_HevcCtxIdx_Mvp_LX_Flag = NK_HevcCtxIdx_Abs_Mvd_Greater_1 + 2,					// 1
			NK_HevcCtxIdx_No_Residual_Data = NK_HevcCtxIdx_Mvp_LX_Flag + 1,						// 1
			NK_HevcCtxIdx_Split_Transform = NK_HevcCtxIdx_No_Residual_Data + 1,					// 3
			NK_HevcCtxIdx_Cbf_Luma = NK_HevcCtxIdx_Split_Transform + 3,							// 2
			NK_HevcCtxIdx_Cbf_Cb_CR = NK_HevcCtxIdx_Cbf_Luma + 2,								// 5
			NK_HevcCtxIdx_Transform_Skip = NK_HevcCtxIdx_Cbf_Cb_CR + 5,							// 2
			NK_HevcCtxIdx_Explicit_Rdpcm_Flag = NK_HevcCtxIdx_Transform_Skip + 2,				// 2
			NK_HevcCtxIdx_Explicit_Rdpcm_Dir = NK_HevcCtxIdx_Explicit_Rdpcm_Flag + 2,			// 2
			NK_HevcCtxIdx_Last_Sig_Coeff_X_Prefix = NK_HevcCtxIdx_Explicit_Rdpcm_Dir + 2,		// 18
			NK_HevcCtxIdx_Last_Sig_Coeff_Y_Prefix = NK_HevcCtxIdx_Last_Sig_Coeff_X_Prefix + 18, // 18
			NK_HevcCtxIdx_Sig_Coeff_Group_Flag = NK_HevcCtxIdx_Last_Sig_Coeff_Y_Prefix + 18,	// 4
			NK_HevcCtxIdx_Sig_Coeff_Flag = NK_HevcCtxIdx_Sig_Coeff_Group_Flag + 4,				// 44 (42 Main + 2 ext)
			NK_HevcCtxIdx_Coeff_Abs_Greater_1 = NK_HevcCtxIdx_Sig_Coeff_Flag + 44,				// 24
			NK_HevcCtxIdx_Coeff_Abs_Greater_2 = NK_HevcCtxIdx_Coeff_Abs_Greater_1 + 24,			// 6
			NK_HevcCtxIdx_Log_2_Res_Scale_Abs = NK_HevcCtxIdx_Coeff_Abs_Greater_2 + 6,			// 8 (ext 4:4:4)
			NK_HevcCtxIdx_Res_Scale_Sign = NK_HevcCtxIdx_Log_2_Res_Scale_Abs + 8,				// 2 (ext 4:4:4)
			NK_HevcCtxIdx_Cu_Chroma_Qp_Offset_Flag = NK_HevcCtxIdx_Res_Scale_Sign + 2,			// 1 (ext)
			NK_HevcCtxIdx_Cu_Chroma_Qp_Offset_Idx = NK_HevcCtxIdx_Cu_Chroma_Qp_Offset_Flag + 1, // 1 (ext)
			NK_HevcCtxIdx_HEVC_Context_Count = NK_HevcCtxIdx_Cu_Chroma_Qp_Offset_Idx + 1,
		};

		// État CABAC d'une slice : les NK_HevcCtxIdx_HEVC_Context_Count modèles de contexte.
		// (WPP : la brique de décodage CTU devra en garder une COPIE après le 2e CTB
		// de chaque rangée pour initialiser la rangée suivante — §9.3.1.)
		/**
		 * @struct NkHevcCabacState
		 * @brief L'état CABAC d'une slice : les NK_HevcCtxIdx_HEVC_Context_Count modèles de contexte.
		 * @ingroup MediaModule
		 * @note Avec WPP, le décodage des CTU en garde une copie après le deuxième CTB de chaque rangée pour
		 *       initialiser la suivante (§9.3.1).
		 */
		struct NkHevcCabacState {
			public:
				NkCabacCtx ctx[NK_HevcCtxIdx_HEVC_Context_Count];

				// §9.3.2.2 : initType effectif d'une slice.
				// I -> 0 ; P -> (cabac_init ? 2 : 1) ; B -> (cabac_init ? 1 : 2).
				/**
				 * @fn InitTypeFor
				 * @brief Le type d'initialisation d'une slice (§9.3.2.2).
				 * @param sliceType Le type de slice (NkHevcSliceType : 0 = B, 1 = P, 2 = I).
				 * @param cabacInitFlag Le cabac_init_flag de l'en-tête de slice.
				 * @return 0 pour I ; pour P, 2 si cabacInitFlag est vrai, sinon 1 ; pour B, 1 si cabacInitFlag est
				 *         vrai, sinon 2.
				 */
				static int32 InitTypeFor(int32 sliceType /*NkHevcSliceType*/, bool cabacInitFlag);

				// Initialise les contextes pour (SliceQpY, initType).
				/**
				 * @fn Init
				 * @brief Initialise tous les contextes pour un QP de slice et un type d'initialisation.
				 * @param sliceQp Le SliceQpY.
				 * @param initType Le type d'initialisation, ramené à 0..2 s'il en sort.
				 */
				void Init(int32 sliceQp, int32 initType);

				// Table brute (exposée pour le self-test/cross-check) :
				// [initType][ctxIdx] -> initValue 8 bits.
				/**
				 * @fn InitValues
				 * @brief La table brute des initValue d'un type d'initialisation, exposée pour les vérifications.
				 * @param initType Le type d'initialisation (0 à 2).
				 * @return NK_HevcCtxIdx_HEVC_Context_Count valeurs de 8 bits, ou nullptr si initType sort de 0..2.
				 */
				static const uint8 *InitValues(int32 initType);

				/**
				 * @fn SelfTest
				 * @brief Vérifie le nombre de contextes (179) et les sommes de contrôle des trois tables, deux cas de
				 *        la formule d'initialisation, et une séquence connue du moteur arithmétique.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKHEVCCABAC_H__
