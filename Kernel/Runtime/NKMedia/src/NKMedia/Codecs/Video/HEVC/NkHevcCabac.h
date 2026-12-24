// =============================================================================
// AUTEUR : Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkHevcCabac.h
 * @brief Le CABAC de HEVC (§9.3) : les contextes propres à H.265 et leur initialisation ; le moteur arithmétique est
 *        celui de H.264.
 * @ingroup MediaModule
 * @note Le moteur (tables 9-44 et 9-45, range 510, DecodeDecision, DecodeBypass, DecodeTerminate) est identique à
 *       celui de H.264 : NkCabacEngine de NkH264Cabac.h est réutilisé tel quel. Propre à HEVC : un initValue de
 *       8 bits par contexte (§9.3.2.2), qui donne m = slopeIdx * 5 - 45 et n = (offsetIdx << 3) - 16, puis la formule
 *       preCtxState de H.264 (NkCabacInitOne) ; les tables de trois initType alignées sur la référence ffmpeg
 *       (libavcodec/hevc/cabac.c) et vérifiées contre elle. L'ancien en-tête annonçait le décodage des éléments de
 *       CTU « dans les briques suivantes » : périmé au 24/12/2026, il est dans NkHevcCtu.cpp.
 */

#pragma once

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Video/H264/NkH264Cabac.h"

namespace nkentseu {
	namespace media {

		// Index de DÉPART des contextes de chaque élément de syntaxe dans le tableau
		// d'états (chaînés pour éviter toute erreur d'arithmétique manuelle). Même
		// disposition que la référence ffmpeg. Les éléments 100% bypass (sao_offset_sign,
		// mpm_idx, coeff_sign…) n'ont pas de contexte et n'apparaissent pas ici.
		/**
		 * @brief L'indice de départ des contextes de chaque élément de syntaxe dans NkHevcCabacState::ctx ;
		 *        kHevcContextCount en donne le nombre total (179).
		 * @ingroup MediaModule
		 * @note Même disposition que la référence ffmpeg ; les éléments décodés seulement en bypass n'y figurent pas.
		 */
		enum NkHevcCtxIdx : nk_int32 {
			kHevcCtxSaoMergeFlag = 0,											 // 1 ctx
			kHevcCtxSaoTypeIdx = kHevcCtxSaoMergeFlag + 1,						 // 1
			kHevcCtxSplitCuFlag = kHevcCtxSaoTypeIdx + 1,						 // 3
			kHevcCtxCuTransquantBypass = kHevcCtxSplitCuFlag + 3,				 // 1
			kHevcCtxSkipFlag = kHevcCtxCuTransquantBypass + 1,					 // 3
			kHevcCtxCuQpDelta = kHevcCtxSkipFlag + 3,							 // 3
			kHevcCtxPredModeFlag = kHevcCtxCuQpDelta + 3,						 // 1
			kHevcCtxPartMode = kHevcCtxPredModeFlag + 1,						 // 4
			kHevcCtxPrevIntraLumaPred = kHevcCtxPartMode + 4,					 // 1
			kHevcCtxIntraChromaPredMode = kHevcCtxPrevIntraLumaPred + 1,		 // 2
			kHevcCtxMergeFlag = kHevcCtxIntraChromaPredMode + 2,				 // 1
			kHevcCtxMergeIdx = kHevcCtxMergeFlag + 1,							 // 1
			kHevcCtxInterPredIdc = kHevcCtxMergeIdx + 1,						 // 5
			kHevcCtxRefIdxL0 = kHevcCtxInterPredIdc + 5,						 // 2
			kHevcCtxRefIdxL1 = kHevcCtxRefIdxL0 + 2,							 // 2
			kHevcCtxAbsMvdGreater0 = kHevcCtxRefIdxL1 + 2,						 // 2
			kHevcCtxAbsMvdGreater1 = kHevcCtxAbsMvdGreater0 + 2,				 // 2
			kHevcCtxMvpLxFlag = kHevcCtxAbsMvdGreater1 + 2,						 // 1
			kHevcCtxNoResidualData = kHevcCtxMvpLxFlag + 1,						 // 1
			kHevcCtxSplitTransform = kHevcCtxNoResidualData + 1,				 // 3
			kHevcCtxCbfLuma = kHevcCtxSplitTransform + 3,						 // 2
			kHevcCtxCbfCbCr = kHevcCtxCbfLuma + 2,								 // 5
			kHevcCtxTransformSkip = kHevcCtxCbfCbCr + 5,						 // 2
			kHevcCtxExplicitRdpcmFlag = kHevcCtxTransformSkip + 2,				 // 2
			kHevcCtxExplicitRdpcmDir = kHevcCtxExplicitRdpcmFlag + 2,			 // 2
			kHevcCtxLastSigCoeffXPrefix = kHevcCtxExplicitRdpcmDir + 2,			 // 18
			kHevcCtxLastSigCoeffYPrefix = kHevcCtxLastSigCoeffXPrefix + 18,		 // 18
			kHevcCtxSigCoeffGroupFlag = kHevcCtxLastSigCoeffYPrefix + 18,		 // 4
			kHevcCtxSigCoeffFlag = kHevcCtxSigCoeffGroupFlag + 4,				 // 44 (42 Main + 2 ext)
			kHevcCtxCoeffAbsGreater1 = kHevcCtxSigCoeffFlag + 44,				 // 24
			kHevcCtxCoeffAbsGreater2 = kHevcCtxCoeffAbsGreater1 + 24,			 // 6
			kHevcCtxLog2ResScaleAbs = kHevcCtxCoeffAbsGreater2 + 6,				 // 8 (ext 4:4:4)
			kHevcCtxResScaleSign = kHevcCtxLog2ResScaleAbs + 8,					 // 2 (ext 4:4:4)
			kHevcCtxCuChromaQpOffsetFlag = kHevcCtxResScaleSign + 2,			 // 1 (ext)
			kHevcCtxCuChromaQpOffsetIdx = kHevcCtxCuChromaQpOffsetFlag + 1,		 // 1 (ext)
			kHevcContextCount = kHevcCtxCuChromaQpOffsetIdx + 1,
		};

		// État CABAC d'une slice : les kHevcContextCount modèles de contexte.
		// (WPP : la brique de décodage CTU devra en garder une COPIE après le 2e CTB
		// de chaque rangée pour initialiser la rangée suivante — §9.3.1.)
		/**
		 * @brief L'état CABAC d'une slice : les kHevcContextCount modèles de contexte.
		 * @ingroup MediaModule
		 * @note Avec WPP, le décodage des CTU en garde une copie après le deuxième CTB de chaque rangée pour
		 *       initialiser la suivante (§9.3.1).
		 */
		struct NkHevcCabacState {
			public:
				NkCabacCtx ctx[kHevcContextCount];

				// §9.3.2.2 : initType effectif d'une slice.
				// I -> 0 ; P -> (cabac_init ? 2 : 1) ; B -> (cabac_init ? 1 : 2).
				/**
				 * @brief Le type d'initialisation d'une slice (§9.3.2.2).
				 * @param sliceType Le type de slice (NkHevcSliceType : 0 = B, 1 = P, 2 = I).
				 * @param cabacInitFlag Le cabac_init_flag de l'en-tête de slice.
				 * @return 0 pour I ; pour P, 2 si cabacInitFlag est vrai, sinon 1 ; pour B, 1 si cabacInitFlag est
				 *         vrai, sinon 2.
				 */
				static int32 InitTypeFor(int32 sliceType /*NkHevcSliceType*/, bool cabacInitFlag);

				// Initialise les contextes pour (SliceQpY, initType).
				/**
				 * @brief Initialise tous les contextes pour un QP de slice et un type d'initialisation.
				 * @param sliceQp Le SliceQpY.
				 * @param initType Le type d'initialisation, ramené à 0..2 s'il en sort.
				 */
				void Init(int32 sliceQp, int32 initType);

				// Table brute (exposée pour le self-test/cross-check) :
				// [initType][ctxIdx] -> initValue 8 bits.
				/**
				 * @brief La table brute des initValue d'un type d'initialisation, exposée pour les vérifications.
				 * @param initType Le type d'initialisation (0 à 2).
				 * @return kHevcContextCount valeurs de 8 bits, ou nullptr si initType sort de 0..2.
				 */
				static const uint8 *InitValues(int32 initType);

				/**
				 * @brief Vérifie le nombre de contextes (179) et les sommes de contrôle des trois tables, deux cas de
				 *        la formule d'initialisation, et une séquence connue du moteur arithmétique.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu
