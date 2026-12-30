/**
 * @file NkHevcDecoder.h
 * @brief Le décodeur H.265/HEVC : découpage des NAL, VPS, SPS, PPS, en-têtes de slice, slices I, P et B en pixels,
 *        POC et listes de références.
 * @ingroup MediaModule
 * @note Dérivé de NkH264Decoder (même lecteur Exp-Golomb, même découpage Annex-B et même anti-émulation 00 00 03) ;
 *       l'en-tête NAL HEVC fait 2 octets. L'ancien en-tête disait « brique 1 » et « décodage des images à venir » :
 *       périmé au 24/12/2026, NkHevcCtu.cpp décode les slices I, P et B avec déblocage et SAO. Limites relevées dans
 *       le code : une seule slice par image, 4:2:0 seulement, pas de scaling_list_data (SPS et PPS refusés), pas de
 *       ref_pic_lists_modification, pas de pcm_loop_filter_disabled, POC sans sous-couches temporelles, pas de
 *       références long terme dans les listes.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKHEVCDECODER_H__
#define __NKENTSEU_NKMEDIA_NKHEVCDECODER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace media {

		// Une unité NAL isolée (pointe dans le buffer source ; ne copie pas). §7.3.1.2.
		/**
		 * @struct NkHevcNal
		 * @brief Une unité NAL repérée dans le tampon source (§7.3.1.2), sans copie.
		 * @ingroup MediaModule
		 */
		struct NkHevcNal {
				usize offset = 0;	  ///< position de l'octet d'en-tête NAL (2 octets) dans le buffer
				usize size = 0;		  ///< taille (en-tête + RBSP, hors start code)
				int32 type = 0;		  ///< nal_unit_type (32=VPS, 33=SPS, 34=PPS, 19/20=IDR, 21=CRA, …)
				int32 layerId = 0;	  ///< nuh_layer_id (0 = couche de base)
				int32 temporalId = 0; ///< nuh_temporal_id_plus1 - 1
		};

		// Types de NAL utiles (Table 7-1) : pas la liste complète, juste ceux
		// consultés par le décodeur (structure + futures briques inter/intra).
		/**
		 * @enum NkHevcNalType
		 * @brief Les types de NAL consultés par le décodeur (extrait de la table 7-1).
		 * @ingroup MediaModule
		 */
		enum NkHevcNalType : nk_int32 {
			NK_HevcNalType_Trail_N = 0, ///< Image suivante non référencée.
			NK_HevcNalType_Trail_R = 1, ///< Image suivante de référence.
			NK_HevcNalType_Tsa_N = 2, ///< Accès à une sous-couche temporelle, non référencée.
			NK_HevcNalType_Tsa_R = 3, ///< Accès à une sous-couche temporelle, de référence.
			NK_HevcNalType_Stsa_N = 4, ///< Accès pas à pas à une sous-couche, non référencé.
			NK_HevcNalType_Stsa_R = 5, ///< Accès pas à pas à une sous-couche, de référence.
			NK_HevcNalType_Radl_N = 6, ///< Image antérieure décodable, non référencée.
			NK_HevcNalType_Radl_R = 7, ///< Image antérieure décodable, de référence.
			NK_HevcNalType_Rasl_N = 8, ///< Image antérieure sautée à l'accès aléatoire, non référencée.
			NK_HevcNalType_Rasl_R = 9, ///< Image antérieure sautée à l'accès aléatoire, de référence.
			NK_HevcNalType_Bla_W_Lp = 16, ///< Accès par coupure de lien, avec images antérieures.
			NK_HevcNalType_Bla_W_Radl = 17, ///< Accès par coupure de lien, avec images antérieures décodables.
			NK_HevcNalType_Bla_N_Lp = 18, ///< Accès par coupure de lien, sans image antérieure.
			NK_HevcNalType_Idr_W_Radl = 19, ///< Image IDR avec images antérieures décodables.
			NK_HevcNalType_Idr_N_Lp = 20, ///< Image IDR sans image antérieure.
			NK_HevcNalType_Cra = 21, ///< Accès aléatoire propre (CRA).
			NK_HevcNalType_Vps = 32, ///< Jeu de paramètres vidéo.
			NK_HevcNalType_Sps = 33, ///< Jeu de paramètres de séquence.
			NK_HevcNalType_Pps = 34, ///< Jeu de paramètres d'image.
			NK_HevcNalType_Aud = 35, ///< Délimiteur d'unité d'accès.
			NK_HevcNalType_Eos = 36, ///< Fin de séquence.
			NK_HevcNalType_Eob = 37, ///< Fin de flux.
			NK_HevcNalType_Fd = 38, ///< Bourrage.
			NK_HevcNalType_Prefix_Sei = 39, ///< Informations complémentaires avant l'image.
			NK_HevcNalType_Suffix_Sei = 40, ///< Informations complémentaires après l'image.
		};

		// profile_tier_level() (§7.3.3) : seuls les champs "general_*" utiles à la
		// brique 1 sont exposés ; les 88 bits de constraint/compatibility flags et
		// les infos par sous-couche sont lus (bit-exactement, pour rester synchrone
		// avec le reste du RBSP) mais pas exposés : pas nécessaires hors extensions
		// scalables/multivues.
		/**
		 * @struct NkHevcProfileTierLevel
		 * @brief Les champs general_* de profile_tier_level() (§7.3.3) ; le reste est lu mais pas exposé.
		 * @ingroup MediaModule
		 */
		struct NkHevcProfileTierLevel {
				int32 generalProfileSpace = 0; ///< Espace des profils.
				bool generalTierFlag = false; ///< Vrai pour le palier haut.
				int32 generalProfileIdc = 0; ///< Profil.
				int32 generalLevelIdc = 0; ///< = level_idc réel * 30 (ex. niveau 5.0 -> 150)
		};

		// short_term_ref_pic_set() DÉRIVÉ (§7.4.8) : deltas de POC CUMULÉS (négatifs pour
		// S0, positifs pour S1), après résolution éventuelle de la prédiction inter-RPS.
		/**
		 * @struct NkHevcShortTermRps
		 * @brief Un jeu de références court terme dérivé (§7.4.8) : deltas de POC cumulés, négatifs pour S0 et positifs
		 *        pour S1, prédiction inter-RPS déjà résolue.
		 * @ingroup MediaModule
		 */
		struct NkHevcShortTermRps {
				int32 numNegativePics = 0; ///< Nombre d'images précédentes dans le jeu.
				int32 numPositivePics = 0; ///< Nombre d'images suivantes dans le jeu.
				int32 deltaPocS0[16] = {0}; ///< valeurs NÉGATIVES, ordre POC décroissant
				bool usedS0[16] = {false}; ///< Images précédentes employées par l'image courante.
				int32 deltaPocS1[16] = {0}; ///< valeurs POSITIVES, ordre POC croissant
				bool usedS1[16] = {false}; ///< Images suivantes employées par l'image courante.
		};

		// Infos extraites d'un SPS. §7.3.2.2.
		/**
		 * @struct NkHevcSps
		 * @brief Ce que le décodeur retient d'un SPS (§7.3.2.2).
		 * @ingroup MediaModule
		 */
		struct NkHevcSps {
				bool valid = false; ///< Vrai si le jeu de paramètres a été lu.
				int32 spsId = 0; ///< Identifiant du jeu de séquence.
				int32 vpsId = 0; ///< Jeu de paramètres vidéo employé.
				int32 maxSubLayersMinus1 = 0; ///< Nombre de sous-couches temporelles, moins un.
				NkHevcProfileTierLevel ptl; ///< Profil, palier et niveau.
				int32 chromaFormatIdc = 1; ///< 0=mono,1=4:2:0,2=4:2:2,3=4:4:4
				bool separateColourPlane = false; ///< Vrai si les trois plans sont codés séparément.
				int32 width = 0;  ///< pic_width_in_luma_samples (AVANT conformance window crop)
				int32 height = 0; ///< pic_height_in_luma_samples
				/// @brief Fenêtre de conformance (recadrage affichage) : en unités de SOUS-ÉCHANTILLON
				/// chroma (§7.4.3.2.1 : ×SubWidthC/SubHeightC pour convertir en pixels luma).
				bool conformanceWindow = false;
				/// @brief Fenêtre de conformité (recadrage).
				int32 confWinLeft = 0, confWinRight = 0, confWinTop = 0, confWinBottom = 0;
				int32 bitDepthLuma = 8;	  ///< bit_depth_luma_minus8 + 8
				int32 bitDepthChroma = 8; ///< bit_depth_chroma_minus8 + 8
				int32 log2MaxPocLsb = 4;  ///< log2_max_pic_order_cnt_lsb_minus4 + 4
				// Taille des CTU (arbre de codage) : nécessaire pour dériver PicSizeInCtbsY,
				// qui fixe la largeur en bits de slice_segment_address dans le slice header
				// (§7.4.7.1) : CtbLog2SizeY = log2MinCbSizeY + log2DiffMaxMinCbSizeY.
				int32 log2MinCbSizeY = 3;		 ///< log2_min_luma_coding_block_size_minus3 + 3
				int32 log2DiffMaxMinCbSizeY = 0; ///< log2_diff_max_min_luma_coding_block_size
				int32 log2MinTbSizeY = 2;		 ///< log2_min_luma_transform_block_size_minus2 + 2
				int32 log2DiffMaxMinTbSizeY = 3; ///< log2_diff_max_min_luma_transform_block_size
				int32 maxTransformHierarchyDepthInter = 0; ///< Profondeur maximale de l'arbre de transformées en inter.
				int32 maxTransformHierarchyDepthIntra = 0; ///< Profondeur maximale de l'arbre de transformées en intra.
				bool scalingListEnabled = false; ///< Vrai si les listes de mise à l'échelle sont employées.
				bool ampEnabled = false; ///< Autorise les partitions asymétriques.
				bool sampleAdaptiveOffsetEnabled = false; ///< gate des flags SAO du slice header
				bool pcmEnabled = false; ///< Autorise les blocs bruts (PCM).
				// PCM (I_PCM, §7.3.8.5/8.4.4.1) : profondeurs des échantillons bruts et
				// bornes de taille de bloc PCM (en log2 luma). Valides si pcmEnabled.
				int32 pcmBitDepthLuma = 8;			///< pcm_sample_bit_depth_luma_minus1 + 1
				int32 pcmBitDepthChroma = 8;		///< pcm_sample_bit_depth_chroma_minus1 + 1
				int32 log2MinPcmCbSize = 3;			///< log2_min_pcm_luma_..._minus3 + 3
				int32 log2MaxPcmCbSize = 3;			///< + log2_diff_max_min_pcm_...
				bool pcmLoopFilterDisabled = false; ///< pcm_loop_filter_disabled_flag
				/// @brief Jeux de RPS candidats signalés dans le SPS (une slice les référence par index,
				/// ou signale le sien inline : x265 par défaut : num=0, RPS inline par slice).
				int32 numShortTermRefPicSets = 0; // <= 64
				NkHevcShortTermRps shortTermRps[64]; ///< Jeux de références à court terme.
				bool longTermRefPicsPresent = false; ///< Vrai si des références à long terme sont possibles.
				int32 numLongTermRefPicsSps = 0; ///< Nombre de références à long terme décrites ici.
				bool spsTemporalMvpEnabled = false; ///< gate de slice_temporal_mvp_enabled_flag
				bool strongIntraSmoothingEnabled = false; ///< Active le lissage intra fort.
		};

		// Type de slice (§7.4.7.1, Table 7-7) : même convention numérique que H.264
		// (0=B, 1=P, 2=I) bien que ce soit une coïncidence de la spec, pas un partage.
		/**
		 * @enum NkHevcSliceType
		 * @brief Le type de slice (§7.4.7.1, table 7-7) : 0 = B, 1 = P, 2 = I.
		 * @ingroup MediaModule
		 */
		enum NkHevcSliceType : nk_int32 {
			NK_HevcSliceType_B = 0, ///< Tranche B.
			NK_HevcSliceType_P = 1, ///< Tranche P.
			NK_HevcSliceType_I = 2, ///< Tranche I.
		};

		// En-tête de slice : briques 2+3 : parsing COMPLET jusqu'à slice_qp_delta inclus
		// (avant les offsets QP chroma/SAO-déblocage par slice/points d'entrée tuiles).
		// Refus propre (return false) sur : pred_weight_table (pondération explicite),
		// ref_pic_lists_modification (si réellement présent), scaling_list_data.
		/**
		 * @struct NkHevcSliceHeader
		 * @brief L'en-tête d'un segment de slice (§7.3.6.1), lu jusqu'aux points d'entrée et à l'alignement.
		 * @ingroup MediaModule
		 * @note Le commentaire ci-dessus (lecture « jusqu'à slice_qp_delta », refus de pred_weight_table) est périmé
		 *       au 24/12/2026 : la table de pondération, les points d'entrée et l'extension sont lus ; seul
		 *       ref_pic_lists_modification reste refusé quand il est présent.
		 */
		struct NkHevcSliceHeader {
				bool valid = false; ///< Vrai si l'en-tête a été lu.
				int32 nalType = 0; ///< Type d'unité NAL.
				bool firstSliceSegmentInPic = false; ///< Vrai pour la première tranche de l'image.
				bool noOutputOfPriorPics = false; ///< valide seulement si IRAP (BLA/IDR/CRA)
				int32 ppsId = 0; ///< Jeu de paramètres d'image employé.
				bool dependentSliceSegment = false; ///< Vrai pour une tranche dépendante.
				int32 sliceSegmentAddress = 0; ///< Adresse de la première unité de l'arbre.
				int32 sliceType = 0; ///< NkHevcSliceType
				bool picOutputFlag = true; ///< Vrai si l'image doit être sortie.
				int32 colourPlaneId = 0; ///< Plan codé, si les plans sont séparés.
				bool isIdr = false; ///< Vrai pour une image IDR.
				int32 picOrderCntLsb = 0;				///< valide seulement si !isIdr
				bool shortTermRefPicSetSpsFlag = false; ///< valide seulement si !isIdr
				/// @brief RPS effectif de la slice (inline décodé, ou copié du SPS via l'index).
				NkHevcShortTermRps rps;
				int32 shortTermRefPicSetIdx = 0; ///< Jeu de références à court terme choisi.
				bool sliceTemporalMvpEnabled = false; ///< Vrai si la prédiction temporelle des vecteurs est active.
				bool saoLuma = false, saoChroma = false; ///< Active le filtre SAO sur la luminance et la chrominance.
				int32 numRefIdxL0Active = 0, numRefIdxL1Active = 0; ///< résolus (override ou défauts PPS)
				bool mvdL1Zero = false; ///< Vrai si les différences de vecteurs de la liste 1 sont nulles.
				bool cabacInit = false; ///< Choix de la table d'initialisation arithmétique.
				bool collocatedFromL0 = true; ///< Vrai si l'image colocalisée vient de la liste 0.
				int32 collocatedRefIdx = 0; ///< Indice de l'image colocalisée.
				/// @brief pred_weight_table() (§7.3.6.3/§8.5.3.3.4.2 pour la dérivation des defauts)
				/// brique 10 : poids/offsets RÉSOLUS (pas les flags bruts). Poids par
				/// défaut = 1<<denom, offset 0, quand le flag correspondant est à 0.
				int32 lumaLog2WeightDenom = 0, chromaLog2WeightDenom = 0;
				/// @brief Poids et décalages de luminance de la liste 0.
				int32 lumaWeightL0[16] = {0}, lumaOffsetL0[16] = {0};
				/// @brief Poids et décalages de chrominance de la liste 0.
				int32 chromaWeightL0[16][2] = {{0}}, chromaOffsetL0[16][2] = {{0}};
				/// @brief Poids et décalages de luminance de la liste 1.
				int32 lumaWeightL1[16] = {0}, lumaOffsetL1[16] = {0};
				/// @brief Poids et décalages de chrominance de la liste 1.
				int32 chromaWeightL1[16][2] = {{0}}, chromaOffsetL1[16][2] = {{0}};
				int32 maxNumMergeCand = 5; ///< 5 - five_minus_max_num_merge_cand
				int32 sliceQp = 26;		   ///< 26 + init_qp_minus26 (PPS) + slice_qp_delta
				/// @brief Écarts de quantification de chrominance de la tranche.
				int32 sliceCbQpOffset = 0, sliceCrQpOffset = 0;
				/// @brief Déblocage effectif (override de slice OU valeurs PPS par défaut).
				bool deblockingFilterDisabled = false;
				/// @brief Décalages du filtre de déblocage, divisés par deux.
				int32 sliceBetaOffsetDiv2 = 0, sliceTcOffsetDiv2 = 0;
				bool loopFilterAcrossSlices = false; ///< Vrai si le filtrage traverse les limites de tranches.
				/// @brief Points d'entrée (tuiles/WPP §7.4.7.1). ⚠ Offsets BRUTS du bitstream, en
				/// octets du flux NAL ÉMULÉ (les octets d'anti-émulation comptent) : la brique
				/// de décodage WPP devra les convertir vers le domaine RBSP dé-émulé.
				int32 numEntryPointOffsets = 0;
				NkVector<uint32> entryPointOffsets; ///< entry_point_offset_minus1[i] + 1
				/// @brief Début de slice_data() : offset en OCTETS dans le RBSP dé-émulé (après
				/// byte_alignment()) : point d'initialisation du moteur CABAC.
				usize dataByteOffset = 0;
		};

		// Infos extraites d'un PPS. §7.3.2.3 (sous-ensemble structurel : brique 1).
		/**
		 * @struct NkHevcPps
		 * @brief Ce que le décodeur retient d'un PPS (§7.3.2.3).
		 * @ingroup MediaModule
		 */
		struct NkHevcPps {
				bool valid = false; ///< Vrai si le jeu de paramètres a été lu.
				int32 ppsId = 0; ///< Identifiant du jeu d'image.
				int32 spsId = 0; ///< Jeu de paramètres de séquence employé.
				bool dependentSliceSegmentsEnabled = false; ///< Autorise les tranches dépendantes.
				bool outputFlagPresent = false; ///< Vrai si la tranche porte le drapeau de sortie.
				int32 numExtraSliceHeaderBits = 0; ///< Bits réservés dans les en-têtes de tranche.
				bool signDataHiding = false; ///< Active le masquage du signe d'un coefficient.
				bool cabacInitPresent = false; ///< Vrai si le choix d'initialisation est dans la tranche.
				int32 numRefIdxL0DefaultActive = 1; ///< num_ref_idx_l0_default_active_minus1 + 1
				int32 numRefIdxL1DefaultActive = 1; ///< Nombre de références actives par défaut en liste 1.
				int32 initQp = 26; ///< 26 + init_qp_minus26
				bool constrainedIntraPred = false; ///< Vrai si la prédiction intra ignore les voisins inter.
				bool transformSkipEnabled = false; ///< Autorise le saut de transformée.
				bool cuQpDeltaEnabled = false; ///< Vrai si le quantificateur varie par unité de codage.
				int32 diffCuQpDeltaDepth = 0;				///< taille des groupes de quantification
				int32 ppsCbQpOffset = 0, ppsCrQpOffset = 0; ///< offsets QP chroma (déquant)
				bool transquantBypassEnabled = false;		///< gate de cu_transquant_bypass_flag
				bool sliceChromaQpOffsetsPresent = false;	///< gate de slice_cb/cr_qp_offset
				bool weightedPred = false;					///< weighted_pred_flag (P) : gate de pred_weight_table
				bool weightedBipred = false;				///< weighted_bipred_flag (B)
				bool tilesEnabled = false; ///< Vrai si l'image est découpée en tuiles.
				bool entropyCodingSyncEnabled = false; ///< Vrai si les lignes d'unités sont décodables en parallèle.
				/// @brief Nombre de colonnes et de lignes de tuiles, moins un.
				int32 numTileColumnsMinus1 = 0, numTileRowsMinus1 = 0;
				/// @brief Géométrie des tuiles (§6.5.1) : espacement uniforme, ou largeurs/hauteurs
				/// EXPLICITES en CTB (column_width_minus1[i]+1 ; la dernière colonne/rangée
				/// prend le reste de l'image). Bornées à 24 (au-delà : refus au parsing).
				bool tileUniformSpacing = true;
				int32 tileColWidth[24] = {0};  ///< explicite : largeur des colonnes 0..numTileColumnsMinus1-1
				int32 tileRowHeight[24] = {0}; ///< explicite : hauteur des rangées 0..numTileRowsMinus1-1
				bool loopFilterAcrossTiles = true; ///< Vrai si le filtrage traverse les limites de tuiles.
				bool loopFilterAcrossSlices = false; ///< Vrai si le filtrage traverse les limites de tranches.
				/// @brief Vrai si les réglages du filtre de déblocage sont présents.
				bool deblockingFilterControlPresent = false;
				bool deblockingFilterOverrideEnabled = false; ///< Vrai si la tranche peut les remplacer.
				bool ppsDeblockingFilterDisabled = false; ///< Vrai si le filtre de déblocage est coupé.
				/// @brief Décalages du filtre de déblocage, divisés par deux.
				int32 ppsBetaOffsetDiv2 = 0, ppsTcOffsetDiv2 = 0;
				bool listsModificationPresent = false; ///< Vrai si les listes de références peuvent être modifiées.
				int32 log2ParallelMergeLevel = 2; ///< log2_parallel_merge_level_minus2 + 2
				bool sliceSegmentHeaderExtensionPresent = false; ///< Vrai si les en-têtes de tranche ont une extension.
		};

		// Image décodée en plans YUV 4:2:0, échantillons uint16 (8 ou 10 bits selon le
		// SPS). Dimensions CODÉES (multiples de CTU) ; cropW/H = fenêtre de conformance.
		/**
		 * @struct NkHevcFrame
		 * @brief Une image décodée en 4:2:0, échantillons uint16 (8 ou 10 bits selon le SPS), avec son POC et le champ
		 *        de vecteurs gardé pour le candidat temporel de la trame suivante.
		 * @ingroup MediaModule
		 * @note lumaW et lumaH sont les dimensions codées ; cropW et cropH la fenêtre de conformance. Le champ mvCol*
		 *       reste vide pour une trame I.
		 */
		struct NkHevcFrame {
				NkVector<nk_uint16> y, cb, cr; ///< Les plans Y, Cb et Cr.
				int32 lumaW = 0, lumaH = 0; ///< Taille du plan de luminance.
				int32 chromaW = 0, chromaH = 0; ///< Taille des plans de chrominance.
				int32 cropW = 0, cropH = 0; ///< Taille après recadrage.
				int32 bitDepth = 8; ///< Bits par échantillon.
				int32 poc = 0;			 ///< PicOrderCntVal (§8.3.1) : ordre d'AFFICHAGE, pas décodage
				bool isReference = true; ///< faux pour TRAIL_N/TSA_N/STSA_N/RADL_N/RASL_N (non gardées au DPB)

				// ---- Champ de MV persistant (brique 12, §8.5.3.2.8/9) : par bloc 4x4,
				// rempli par DecodeSliceP/DecodeSliceIntra APRÈS reconstruction de CETTE
				// trame ; consommé au décodage de la trame SUIVANTE quand celle-ci l'utilise
				// comme "collocated picture" (refsL0[collocated_ref_idx]) pour le candidat
				// temporel AMVP/merge. La compression normative à 16x16 (note §8.3.1) n'a
				// pas besoin d'être appliquée explicitement : la position d'échantillonnage
				// est TOUJOURS ré-alignée sur 16 avant indexation (xColPb=(xColBr>>4)<<4),
				// donc conserver le champ complet 4x4 donne un résultat identique. Vide
				// (mvColValid.IsEmpty()) pour une trame intra (I) : aucun MV, le candidat
				// temporel y est authentiquement indisponible.
				NkVector<int16> mvColX, mvColY;		///< MV L0 par bloc 4x4 (grille mvColPuWidth x mvColPuHeight)
				NkVector<int16> mvColL1X, mvColL1Y; ///< MV L1 par bloc 4x4 (bi-prédiction, brique B)
				NkVector<int32> mvColRefPocL0;		///< POC de la référence L0 utilisée par ce bloc
				NkVector<int32> mvColRefPocL1;		///< POC de la référence L1 utilisée par ce bloc (bi)
				NkVector<uint8> mvColPredFlag;		///< bit0=L0, bit1=L1 (0=intra/none)
				NkVector<uint8> mvColValid;			///< 1 si le bloc 4x4 est INTER (= mvColPredFlag != 0)
				/// @brief Taille du tableau des vecteurs colocalisés, en unités de prédiction.
				int32 mvColPuWidth = 0, mvColPuHeight = 0;
		};

		// Listes de références résolues en POC (brique 9) : RefPicList0/1 (§8.3.4),
		// AVANT résolution en pointeurs d'image réels (rôle du futur appelant
		// NkVideoReader, comme h264Dpb/vp9RefSlots : ce décodeur ne stocke aucune
		// image, seulement les POC). Max 16 (limite spec num_ref_idx_active).
		/**
		 * @struct NkHevcRefPicLists
		 * @brief Les listes RefPicList0 et RefPicList1 (§8.3.4) exprimées en POC ; l'appelant les résout en images.
		 * @ingroup MediaModule
		 */
		struct NkHevcRefPicLists {
				int32 l0[16] = {0}; ///< Indices des images de la liste 0.
				int32 numL0 = 0; ///< Nombre d'images de la liste 0.
				int32 l1[16] = {0}; ///< Indices des images de la liste 1.
				int32 numL1 = 0; ///< Nombre d'images de la liste 1.
		};

		// Statistiques structurelles du parsing de slice_segment_data() (brique 5)
		// la validation est du même type que les tiles VP9 : TOUT le flux CABAC de la
		// slice doit être consommé exactement (nb de CTU, terminaisons aux bons endroits).
		/**
		 * @struct NkHevcSliceDataStats
		 * @brief Les statistiques de lecture de slice_segment_data() : CTU, rangées, CU, blocs de résidus,
		 *        coefficients non nuls, deltas de QP, écart aux points d'entrée.
		 * @ingroup MediaModule
		 */
		struct NkHevcSliceDataStats {
				int32 ctusParsed = 0; ///< Unités d'arbre analysées.
				int32 rows = 0;				  ///< rangées de CTU (WPP : doit valoir numEntryPointOffsets+1)
				int32 cuCount = 0;			  ///< CU feuilles parsées
				int32 tuCount = 0;			  ///< blocs de résidus décodés (residual_coding)
				nk_int64 nonZeroCoeffs = 0;	  ///< coefficients non nuls décodés
				int32 qpDeltaCount = 0;		  ///< cu_qp_delta_abs lus
				int32 maxSubsetDeviation = 0; ///< écart max (octets) fin de rangée vs entry point
		};

		/**
		 * @struct NkHevcDecoder
		 * @brief Le décodeur HEVC : des fonctions statiques ; l'appelant tient les paramètres, les images de
		 *        référence et le POC.
		 * @ingroup MediaModule
		 */
		struct NkHevcDecoder {
			public:
				// Découpe un flux Annex-B (start codes 00 00 01 / 00 00 00 01) en unités
				// NAL individuelles. En-tête NAL HEVC = 2 OCTETS (contre 1 en H.264) :
				// forbidden_zero_bit(1) + nal_unit_type(6) + nuh_layer_id(6) +
				// nuh_temporal_id_plus1(3).
				/**
				 * @fn SplitNalsAnnexB
				 * @brief Découpe un flux Annex-B (codes de départ 00 00 01 ou 00 00 00 01) en unités NAL.
				 * @param data Le flux.
				 * @param size Sa taille en octets.
				 * @param out Les unités trouvées (vidé au départ ; reste vide si size < 5).
				 */
				static void SplitNalsAnnexB(const uint8 *data, usize size, NkVector<NkHevcNal> &out);

				// Extrait le RBSP dé-émulé d'une unité NAL (saute l'en-tête 2 octets puis
				// retire les 00 00 03 -> 00 00). C'est le buffer dans lequel pointent les
				// offsets de NkHevcSliceHeader::dataByteOffset (départ CABAC) : exposé pour
				// que l'appelant travaille sur EXACTEMENT le même buffer que le parseur.
				/**
				 * @fn DeemulateRbsp
				 * @brief Extrait le RBSP d'une unité NAL : saute l'en-tête de 2 octets et retire les octets
				 *        d'anti-émulation (00 00 03 devient 00 00).
				 * @param nal L'unité NAL, en-tête compris.
				 * @param size Sa taille en octets.
				 * @param out Le RBSP (vidé au départ ; reste vide si size < 2) ; c'est le tampon où pointe
				 *        NkHevcSliceHeader::dataByteOffset.
				 */
				static void DeemulateRbsp(const uint8 *nal, usize size, NkVector<uint8> &out);

				// Parse un VPS (§7.3.2.1) : validation structurelle minimale (id +
				// profile_tier_level) : le VPS complet (couches/sous-couches HRD) sert aux
				// extensions scalables/multivues, hors périmètre décodage simple couche.
				/**
				 * @fn ParseVps
				 * @brief Lit l'identifiant et le profile_tier_level d'un VPS (§7.3.2.1) ; le reste ne sert qu'aux
				 *        extensions multicouches.
				 * @param nal L'unité NAL, en-tête compris.
				 * @param size Sa taille en octets.
				 * @param outVpsId L'identifiant du VPS.
				 * @param outPtl Le profil, le palier et le niveau.
				 * @return false si nal est nul, si size < 4, si la NAL n'est pas un VPS ou si le RBSP est trop court.
				 */
				static bool ParseVps(const uint8 *nal, usize size, int32 &outVpsId, NkHevcProfileTierLevel &outPtl);

				// Parse un SPS (§7.3.2.2) : dimensions/profil/niveau/chroma/profondeur de
				// bits + taille des CTU (log2MinCbSizeY/log2DiffMaxMinCbSizeY, nécessaire
				// pour dériver PicSizeInCtbsY côté slice header) : ne consomme PAS
				// scaling_list_data()/TU-tree/PCM/st_ref_pic_set()/vui_parameters() (pas
				// nécessaires ici, chacun un chantier propre pour les briques suivantes).
				/**
				 * @fn ParseSps
				 * @brief Lit un SPS (§7.3.2.2) jusqu'aux drapeaux qui précèdent vui_parameters().
				 * @param nal L'unité NAL, en-tête compris.
				 * @param size Sa taille en octets.
				 * @param out Le SPS lu (remis à son état par défaut au départ).
				 * @return out.valid : false si la NAL n'est pas un SPS, si elle est trop courte, si elle porte
				 *         scaling_list_data, plus de 64 jeux de références ou un jeu illisible, ou si la taille de
				 * l'image est nulle.
				 * @note Le commentaire ci-dessus est en partie périmé au 24/12/2026 : PCM et les jeux de références
				 *       court terme sont lus ; vui_parameters et sps_extension ne le sont pas.
				 */
				static bool ParseSps(const uint8 *nal, usize size, NkHevcSps &out);

				// Parse un PPS (§7.3.2.3) : sous-ensemble structurel (tuiles, QP init,
				// flags de contrôle) : s'arrête avant deblocking_filter_control /
				// scaling_list_data / pps_extension.
				/**
				 * @fn ParsePps
				 * @brief Lit un PPS (§7.3.2.3) jusqu'à pps_extension, non lu.
				 * @param nal L'unité NAL, en-tête compris.
				 * @param size Sa taille en octets.
				 * @param out Le PPS lu (remis à son état par défaut au départ).
				 * @return false si la NAL n'est pas un PPS, si elle est trop courte, si elle déclare 24 colonnes ou
				 *         rangées de tuiles ou plus, ou si elle porte scaling_list_data.
				 * @note Le commentaire ci-dessus est périmé au 24/12/2026 : le contrôle du déblocage est lu.
				 */
				static bool ParsePps(const uint8 *nal, usize size, NkHevcPps &out);

				// Parse un slice_segment_header() (§7.3.6.1) : briques 2+3 : COMPLET jusqu'à
				// slice_qp_delta inclus (RPS inline via st_ref_pic_set() ou par index SPS,
				// refs long terme, temporal MVP, SAO, listes de références, merge cand, QP).
				// Refus propre sur pred_weight_table/ref_pic_lists_modification/scaling lists
				// (jamais émis par x265 par défaut). Nécessite le SPS/PPS déjà résolus via
				// slice_pic_parameter_set_id (à faire par l'appelant, comme pour H.264).
				/**
				 * @fn ParseSliceHeader
				 * @brief Lit l'en-tête d'un segment de slice (§7.3.6.1) ; l'appelant a déjà choisi le SPS et le PPS
				 *        d'après slice_pic_parameter_set_id.
				 * @param nal L'unité NAL de la slice, en-tête compris.
				 * @param size Sa taille en octets.
				 * @param sps Le SPS actif.
				 * @param pps Le PPS actif.
				 * @param out L'en-tête lu (remis à son état par défaut au départ).
				 * @return false si un paramètre est invalide, si la NAL n'est pas une slice, si un jeu de références,
				 *         le nombre de références, de candidats de fusion, le QP, les points d'entrée ou l'extension
				 *         sortent de leurs bornes, si ref_pic_lists_modification est présent, ou si l'alignement final
				 *         est faux.
				 */
				static bool ParseSliceHeader(const uint8 *nal, usize size, const NkHevcSps &sps, const NkHevcPps &pps,
											 NkHevcSliceHeader &out);

				// Brique 5 : parse la TOTALITÉ de slice_segment_data() d'une slice INTRA (I)
				// au-dessus du CABAC : sao(), coding_quadtree (CTU→CU), modes intra (MPM),
				// transform_tree, residual_coding (coefficients complets), WPP (rangées via
				// entry points + copie d'état des contextes après le 2e CTB). Les valeurs
				// décodées ne sont PAS encore reconstruites en pixels (brique suivante) :
				// la validation est STRUCTURELLE (implémentée dans NkHevcCtu.cpp)
				// end_of_slice_segment_flag/end_of_subset_one_bit aux positions exactes,
				// nb de CTU == PicSizeInCtbsY, rangées == entry points + 1.
				// Refus propre : slices P/B (brique 6), 4:2:2/4:4:4. Tuiles et PCM gérés.
				/**
				 * @fn ParseSliceDataIntra
				 * @brief Lit toute la slice_segment_data() d'une slice I sans reconstruire les pixels : sert à valider
				 *        la consommation exacte du flux CABAC.
				 * @param nal L'unité NAL de la slice, en-tête compris.
				 * @param size Sa taille en octets.
				 * @param sps Le SPS actif.
				 * @param pps Le PPS actif.
				 * @param sh L'en-tête de slice.
				 * @param out Les statistiques de lecture (remises à zéro au départ).
				 * @return false si un paramètre est invalide, si la slice n'est pas la première et seule de l'image, si
				 *         le format n'est pas 4:2:0, si pcm_loop_filter_disabled vaut 1, ou si le flux ne se consomme
				 * pas exactement (nombre de CTU, terminaisons, rangées).
				 * @note Le commentaire ci-dessus annonce un refus des slices P et B ; sans image, le code ne vérifie
				 * pas le type de slice à l'entrée.
				 */
				static bool ParseSliceDataIntra(const uint8 *nal, usize size, const NkHevcSps &sps,
												const NkHevcPps &pps, const NkHevcSliceHeader &sh,
												NkHevcSliceDataStats &out);

				// Brique 6 : DÉCODE une slice INTRA en pixels, même parsing que
				// ParseSliceDataIntra + reconstruction complète : dérivation du QP par
				// groupe de quantification (§8.6.1, offsets chroma inclus), déquant
				// (§8.6.3), transformées inverses (DST 4×4 luma intra + DCT 4-32, deux
				// passes avec écrêtage 16 bits, §8.6.4), prédiction intra 35 modes
				// (référence + substitution §8.4.4.2.2, lissage [1 2 1] et lissage fort
				// 32×32, Planar/DC/angulaire avec filtres de bord §8.4.4.2.3-6).
				// À valider vs ffmpeg sur flux SANS déblocage/SAO (comme H.264 :
				// la reconstruction pure d'abord, les filtres en brique suivante).
				/**
				 * @fn DecodeSliceIntra
				 * @brief Décode une slice I en pixels : QP, déquantification, transformées inverses, prédiction intra
				 *        à 35 modes, puis déblocage et SAO selon les drapeaux de la slice.
				 * @param nal L'unité NAL de la slice, en-tête compris.
				 * @param size Sa taille en octets.
				 * @param sps Le SPS actif.
				 * @param pps Le PPS actif.
				 * @param sh L'en-tête de slice.
				 * @param frame L'image à remplir.
				 * @param out Les statistiques de lecture.
				 * @return false dans les mêmes cas que ParseSliceDataIntra.
				 * @note « Les filtres en brique suivante » (commentaire ci-dessus) est périmé au 24/12/2026 : le
				 *       déblocage et SAO sont appliqués aux slices I, P et B.
				 */
				static bool DecodeSliceIntra(const uint8 *nal, usize size, const NkHevcSps &sps, const NkHevcPps &pps,
											 const NkHevcSliceHeader &sh, NkHevcFrame &frame,
											 NkHevcSliceDataStats &out);

				// ✅ BRIQUES 11+12+13 VALIDÉES (2026-07-26) : chaînage P-sur-P COMPLET,
				// **4/4 flux de test BIT-EXACTS bout-en-bout** (51 trames P chaînées).
				// Brique 12 : candidat temporel AMVP/merge (§8.5.3.2.8/9, DeriveTemporalCand
				// dans NkHevcCtu.cpp) via le champ de MV persistant
				// `NkHevcFrame::mvColX/Y/RefPoc/Valid` rempli par CETTE fonction et consommé
				// au décodage de la trame SUIVANTE comme "collocated picture"
				// (refsL0[collocated_ref_idx]) : cf. mémoire project_nkmedia_hevc_p_multiref_bug
				// pour le diagnostic complet (cross-check Python indépendant ayant confirmé que
				// le CABAC/mvd était déjà correct, la vraie cause étant ce candidat manquant).
				// Brique 13 : `CandUpRight` (voisinage merge/AMVP, NkHevcCtu.cpp) ne vérifiait
				// pas que le voisin bas-droit `(x0+nPbW, y0-1)` reste DANS L'IMAGE (§6.4.1) pour
				// les CU forcé-scindés en bord droit (une colonne de CTU partielle peut avoir
				// `x0+nPbW==picW` sans toucher un bord de CTB) : un voisin fantôme hors image
				// s'indexait par ALIASING SILENCIEUX dans le champ de MV (`px==minPuWidth`
				// retombe exactement sur la ligne suivante), renvoyant un MV plausible mais
				// faux. Fix : vérification picture-bounds en tout premier dans `CandUpRight`.
				// Brique 10+11+12+13 : DÉCODE une slice P en pixels, MULTI-référence L0
				// (`refsL0`/`numRefsL0` = références déjà résolues par l'appelant, dans
				// l'ORDRE de RefPicList0 : cf. NkHevcRefPicLists/BuildRefPicLists, chaque
				// `.poc` DOIT être renseigné, ainsi que `frame.poc`, tous deux via
				// ComputePoc) : dérivation des MV par fusion spatiale (§8.5.3.2.2,
				// positions A1/B1/B0/A0/B2 + exclusions de partition + élagage anti-
				// doublon) + candidat TEMPOREL (§8.5.3.2.9, via le champ de MV persistant
				// de la trame collocalisée) + repli MV nul, ou AMVP spatial (§8.5.3.2.6/7,
				// groupe gauche A0/A1 + groupe haut B0/B1/B2, AVEC mise à l'échelle réelle
				// par distance POC §8.5.3.2.8 quand le voisin choisi référence un POC
				// différent de la cible) + candidat temporel (§8.5.3.2.8) si les 2 spatiaux
				// ne suffisent pas. Puis compensation de mouvement (§8.5.4.2.2 :
				// interpolation qpel luma 8 taps / epel chroma 4 taps séparables,
				// échantillonnage hors-image étendu par bord ; pondération explicite
				// §8.5.3.3.4.2/8.5.4.2.3 si pps.weightedPred). Résidu ajouté PAR-DESSUS
				// par le même pipeline transform_tree/residual_coding que l'intra. Ce
				// décodeur ne stocke aucun DPB lui-même (cf. NkHevcRefPicLists) : c'est à
				// l'appelant de résoudre POC→pointeur avant chaque appel (mais le champ de
				// MV colocalisé, lui, est porté par NkHevcFrame : pas d'état externe requis).
				// Filtres en boucle APPLIQUÉS (brique 14) : déblocage (BS inter §8.7.2.4)
				// + SAO, gatés par les drapeaux de slice. Tuiles, I_PCM et
				// log2ParallelMergeLevel > 2 (liste de fusion partagée des CU 8x8
				// §8.5.3.2.1) GÉRÉS : validés bit-exact sur les flux de conformance JCT-VC
				// TILES_A_Cisco_2 / ipcm_A+B_NEC_3 / PMERGE_B_TI_3 (2026-07-28).
				// Refus propre : 4:2:2/4:4:4, pcm_loop_filter_disabled=1.
				/**
				 * @fn DecodeSliceP
				 * @brief Décode une slice P en pixels : vecteurs par fusion ou AMVP (candidats spatiaux et temporel),
				 *        compensation de mouvement, résidu, déblocage et SAO.
				 * @param nal L'unité NAL de la slice, en-tête compris.
				 * @param size Sa taille en octets.
				 * @param sps Le SPS actif.
				 * @param pps Le PPS actif.
				 * @param sh L'en-tête de slice.
				 * @param refsL0 Les images de RefPicList0, dans l'ordre de la liste, chacune avec son poc renseigné.
				 * @param numRefsL0 Leur nombre (au moins sh.numRefIdxL0Active).
				 * @param frame L'image à remplir ; son poc doit être renseigné (ComputePoc). Son champ de vecteurs est
				 *        rempli pour la trame suivante.
				 * @param out Les statistiques de lecture.
				 * @return false dans les cas de ParseSliceDataIntra, ou si refsL0 est nul ou trop court.
				 */
				static bool DecodeSliceP(const uint8 *nal, usize size, const NkHevcSps &sps, const NkHevcPps &pps,
										 const NkHevcSliceHeader &sh, const NkHevcFrame *const *refsL0, int32 numRefsL0,
										 NkHevcFrame &frame, NkHevcSliceDataStats &out);

				// Brique B : DÉCODE une slice B (bi-prédiction) en pixels, RefPicList0 ET
				// RefPicList1 résolues par l'appelant (chaque `.poc` renseigné, ainsi que
				// `frame.poc`). Merge (spatiaux/temporel/combiné-bi/nuls bi), AMVP par liste
				// (§8.5.3.2.6/7 avec dérivation L0/L1 par voisin), candidat temporel bi-liste
				// (§8.5.3.2.8/9, collocated_from_l0 + check_diffpicount), compensation de
				// mouvement uni L0/uni L1/bi (§8.5.3.3.3/4, pondération explicite si
				// pps.weightedBipred). Filtres en boucle APPLIQUÉS (déblocage BS bi §8.7.2.4
				// + SAO). Tuiles, I_PCM et log2ParallelMergeLevel > 2 gérés (cf.
				// DecodeSliceP). Refus propre : 4:2:2/4:4:4, pcm_loop_filter_disabled=1.
				// DecodeSliceP délègue à la même routine interne (refsL1=nullptr/0).
				/**
				 * @fn DecodeSliceB
				 * @brief Décode une slice B en pixels (bi-prédiction), comme DecodeSliceP avec la seconde liste.
				 * @param nal L'unité NAL de la slice, en-tête compris.
				 * @param size Sa taille en octets.
				 * @param sps Le SPS actif.
				 * @param pps Le PPS actif.
				 * @param sh L'en-tête de slice.
				 * @param refsL0 Les images de RefPicList0, chacune avec son poc renseigné.
				 * @param numRefsL0 Leur nombre (au moins sh.numRefIdxL0Active).
				 * @param refsL1 Les images de RefPicList1, chacune avec son poc renseigné.
				 * @param numRefsL1 Leur nombre (au moins sh.numRefIdxL1Active).
				 * @param frame L'image à remplir ; son poc doit être renseigné.
				 * @param out Les statistiques de lecture.
				 * @return false dans les cas de DecodeSliceP, ou si refsL1 est nul ou trop court.
				 */
				static bool DecodeSliceB(const uint8 *nal, usize size, const NkHevcSps &sps, const NkHevcPps &pps,
										 const NkHevcSliceHeader &sh, const NkHevcFrame *const *refsL0, int32 numRefsL0,
										 const NkHevcFrame *const *refsL1, int32 numRefsL1, NkHevcFrame &frame,
										 NkHevcSliceDataStats &out);

				// Brique 9 : dérive le POC réel (§8.3.1, PicOrderCntVal), cas SIMPLIFIÉ
				// mono-couche (TemporalId toujours 0, pas de sous-couches temporelles
				// vrai pour tous nos flux de test x265 : maxSubLayersMinus1=0). `prevPocTid0`
				// = POC complet de la dernière image décodée AVANT celle-ci (0 au début) ;
				// l'appelant le met à jour avec le POC retourné après CHAQUE image (IDR
				// incluse). Ne gère PAS RASL/BLA-avec-NoRaslOutputFlag (aucun de nos flux
				// de test n'a de CRA/BLA : IDR unique en tête de flux).
				/**
				 * @fn ComputePoc
				 * @brief Dérive le POC d'une image (§8.3.1), sans sous-couches temporelles ni RASL ou BLA.
				 * @param picOrderCntLsb Le slice_pic_order_cnt_lsb de la slice.
				 * @param log2MaxPocLsb log2_max_pic_order_cnt_lsb du SPS.
				 * @param isIdr true pour une image IDR.
				 * @param prevPocTid0 Le POC de l'image décodée juste avant (0 au début) ; l'appelant le met à jour
				 * après chaque image.
				 * @return 0 pour une IDR ; sinon le POC complet, avec le passage de période de picOrderCntLsb.
				 */
				static int32 ComputePoc(int32 picOrderCntLsb, int32 log2MaxPocLsb, bool isIdr, int32 prevPocTid0);

				// Brique 9 : construit RefPicList0 (et RefPicList1 si `isB`) en POC, à
				// partir du RPS déjà résolu de la slice (§8.3.2 PocStCurrBefore/After) et
				// du POC courant (§8.3.4 : construction + repli modulo si NumPicTotalCurr
				// < num_ref_idx_active). Ne résout PAS les POC en images réelles (ni
				// ref_pic_lists_modification, refusé au parsing : jamais émis par x265).
				/**
				 * @fn BuildRefPicLists
				 * @brief Construit RefPicList0, et RefPicList1 pour une slice B, en POC (§8.3.2 et §8.3.4), avec la
				 *        répétition modulo quand il y a moins de références que d'indices actifs.
				 * @param rps Le jeu de références court terme de la slice.
				 * @param poc Le POC de l'image courante.
				 * @param numRefIdxL0Active Le nombre d'indices actifs de la liste 0 (16 au plus retenus).
				 * @param numRefIdxL1Active Le nombre d'indices actifs de la liste 1 (16 au plus retenus).
				 * @param isB true pour construire aussi la liste 1.
				 * @param out Les listes (remises à zéro au départ ; vides si le jeu n'a aucune référence utilisée).
				 */
				static void BuildRefPicLists(const NkHevcShortTermRps &rps, int32 poc, int32 numRefIdxL0Active,
											 int32 numRefIdxL1Active, bool isB, NkHevcRefPicLists &out);

				// ---- Multithreading (SAO / déblocage / WPP wavefront) ----------------
				// Nombre de threads de décodage : 0 = auto (cœurs logiques), 1 = chemin
				// strictement séquentiel, N>1 = N threads au plus (thread appelant
				// inclus). ⚠ Le multithread est DÉTERMINISTE et BIT-EXACT par
				// construction (tâches disjointes / porte de progression WPP) : la
				// valeur ne change jamais les pixels produits, seulement la vitesse.
				/**
				 * @fn SetThreadCount
				 * @brief Règle le nombre de fils de décodage (SAO, déblocage, WPP) ; le résultat reste identique au bit
				 *        près, seule la vitesse change.
				 * @param n 0 = automatique (cœurs logiques), 1 = séquentiel, N > 1 = N fils au plus, appelant compris.
				 */
				static void SetThreadCount(int32 n);
				// Nombre de threads réellement utilisés (résolu : bornes cœurs/config).
				/**
				 * @fn GetThreadCount
				 * @brief Le nombre de fils réellement utilisés, une fois le réglage résolu.
				 * @return Ce nombre.
				 */
				static int32 GetThreadCount();

				/**
				 * @fn SelfTest
				 * @brief Vérifie le découpage de deux NAL synthétiques, la lecture de VPS, SPS, PPS et d'un en-tête de
				 *        slice réels (322x242), ComputePoc avec et sans passage de période, et BuildRefPicLists.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKHEVCDECODER_H__
