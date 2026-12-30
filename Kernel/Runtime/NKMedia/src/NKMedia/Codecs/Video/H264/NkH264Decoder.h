/**
 * @file NkH264Decoder.h
 * @brief Le décodeur H.264 (AVC), le pendant de NkH264Encoder : découpage NAL Annex-B, SPS, PPS, en-têtes de
 *        slice et décodage des images I, P et B en YUV 4:2:0.
 * @ingroup MediaModule
 * @note Le décodage des images vit dans NkH264IntraDecoder.cpp : CAVLC et CABAC, prédictions intra et inter,
 *       références multiples, B en CABAC seulement, déblocage, ordre d'affichage par POC.
 *       Périmé au 24/12/2026 : l'ancien en-tête parlait d'une « brique 1 » (NAL, SPS, PPS) et d'un « décodage
 *       des images à venir ».
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKH264DECODER_H__
#define __NKENTSEU_NKMEDIA_NKH264DECODER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace media {

		// Une unité NAL isolée (pointe dans le buffer source ; ne copie pas).
		/**
		 * @struct NkH264Nal
		 * @brief Une unité NAL repérée dans le tampon source, sans copie.
		 * @ingroup MediaModule
		 */
		struct NkH264Nal {
				usize offset = 0; ///< position de l'octet d'en-tête NAL dans le buffer
				usize size = 0;	  ///< taille (en-tête + RBSP, hors start code)
				int32 type = 0;	  ///< nal_unit_type (7=SPS, 8=PPS, 5=IDR, 1=non-IDR, …)
				int32 refIdc = 0; ///< nal_ref_idc : importance de l'unité comme référence.
		};

		// Listes de quantification (profil High, scaling matrices §7.3.2.1.1). 8 listes en 4:2:0 :
		// 4x4 [0]=IntraY [1]=IntraCb [2]=IntraCr [3]=InterY [4]=InterCb [5]=InterCr ;
		// 8x8 [0]=IntraY [1]=InterY. Stockées en ordre RASTER (le zigzag est appliqué au parsing).
		/**
		 * @struct NkH264ScalingLists
		 * @brief Les matrices de quantification du profil High (§ 7.3.2.1.1), en ordre raster.
		 * @ingroup MediaModule
		 */
		struct NkH264ScalingLists {
				bool present = false;		   ///< scaling_matrix_present_flag (SPS ou PPS)
				nk_uint8 listPresent[8] = {0}; ///< scaling_list_present_flag par liste (pour le fallback B)
				nk_uint8 w4[6][16]; ///< Listes de mise à l'échelle 4 x 4.
				nk_uint8 w8[2][64]; ///< Listes de mise à l'échelle 8 x 8.
		};

		// Infos extraites d'un SPS.
		/**
		 * @struct NkH264Sps
		 * @brief Les champs lus dans un SPS.
		 * @ingroup MediaModule
		 */
		struct NkH264Sps {
				bool valid = false; ///< Vrai si le jeu de paramètres a été lu.
				int32 profileIdc = 0; ///< Profil du flux.
				int32 levelIdc = 0; ///< Niveau du flux.
				int32 width = 0;  ///< en pixels (après cropping, hypothèse 4:2:0)
				int32 height = 0; ///< en pixels
				int32 numRefFrames = 0; ///< Nombre maximal d'images de référence.
				// Champs nécessaires au décodage du slice header / des macroblocs.
				int32 log2MaxFrameNum = 4;	  ///< log2_max_frame_num_minus4 + 4
				int32 pocType = 0;			  ///< pic_order_cnt_type
				int32 log2MaxPocLsb = 4;	  ///< (poc type 0)
				int32 deltaPocAlwaysZero = 0; ///< (poc type 1)
				int32 frameMbsOnly = 1; ///< Vrai pour des trames entières (pas de champs).
				int32 directInference = 1; ///< direct_8x8_inference_flag (B Direct + transform 8x8)
				int32 qpprimeBypass = 0;   ///< qpprime_y_zero_transform_bypass_flag : QP'=0 -> lossless §8.5.15
				int32 picWidthInMbs = 0; ///< Largeur en macroblocs.
				int32 picHeightInMapUnits = 0; ///< Hauteur en unités de carte.
				/// @brief Scaling matrices du SPS (résolues au parsing : fallback A + listes par défaut).
				NkH264ScalingLists scaling;
				/// @brief (10/12/2026) VUI, video_signal_type (§E.2.1) : l'encodeur maison écrit
				/// video_full_range_flag = 1 (YUV 0..255, BT.601) ; le lecteur supposait la plage limitée et
				/// assombrissait tout (fond 20,23,31 relu 3,9,16). 0 = plage limitée (défaut de la norme).
				int32 fullRange = 0;
				int32 matrixCoeffs = 2; ///< matrix_coefficients : 2 = non précisé ; 1 = BT.709 ; 5/6 = BT.601
		};

		// Infos extraites d'un PPS (baseline / CAVLC).
		/**
		 * @struct NkH264Pps
		 * @brief Les champs lus dans un PPS (CAVLC ou CABAC, extension High comprise).
		 * @ingroup MediaModule
		 */
		struct NkH264Pps {
				bool valid = false; ///< Vrai si le jeu de paramètres a été lu.
				int32 ppsId = 0; ///< Identifiant du jeu d'image.
				int32 spsId = 0; ///< Identifiant du jeu de séquence employé.
				int32 entropyCodingMode = 0; ///< 0 = CAVLC, 1 = CABAC
				int32 bottomFieldPocPresent = 0; ///< Vrai si l'ordre du champ bas est écrit dans la tranche.
				int32 numSliceGroups = 1; ///< Nombre de groupes de tranches.
				int32 picInitQp = 26; ///< 26 + pic_init_qp_minus26
				int32 chromaQpIndexOffset = 0; ///< Décalage du quantificateur de chrominance.
				int32 deblockingControlPresent = 0; ///< Vrai si la tranche règle le filtre de déblocage.
				int32 constrainedIntraPred = 0; ///< Vrai si la prédiction intra ignore les voisins inter.
				int32 redundantPicCntPresent = 0; ///< Vrai si des images redondantes sont comptées.
				int32 numRefIdxL0DefaultActive = 1; ///< num_ref_idx_l0_default_active_minus1 + 1
				int32 numRefIdxL1DefaultActive = 1; ///< num_ref_idx_l1_default_active_minus1 + 1 (B)
				int32 transform8x8Mode = 0;			///< transform_8x8_mode_flag (extension High)
				int32 secondChromaQpOffset = 0;		///< second_chroma_qp_index_offset (defaut = chromaQpIndexOffset)
				int32 weightedPred = 0;				///< weighted_pred_flag : pred_weight_table dans les slices P/SP
				int32 weightedBipredIdc = 0;		///< weighted_bipred_idc : 1 = explicite en B, 2 = implicite
				/// @brief Scaling matrices du PPS (listes BRUTES + listPresent ; le fallback B : qui référence les
				/// listes du SPS : est résolu au décodage, quand SPS et PPS sont tous deux disponibles).
				NkH264ScalingLists scaling;
		};

		// En-tête de slice (chemin I-slice IDR baseline).
		/**
		 * @struct NkH264SliceHeader
		 * @brief Les champs lus dans un en-tête de slice par ParseSliceHeader.
		 * @ingroup MediaModule
		 */
		struct NkH264SliceHeader {
				bool valid = false; ///< Vrai si l'en-tête a été lu.
				int32 firstMbInSlice = 0; ///< Adresse du premier macrobloc.
				int32 sliceType = 0; ///< 2 ou 7 = I
				int32 ppsId = 0; ///< Jeu de paramètres d'image employé.
				int32 frameNum = 0; ///< Numéro d'image.
				int32 idrPicId = 0; ///< Identifiant d'image IDR.
				int32 sliceQp = 26;		///< pic_init_qp + slice_qp_delta
				int32 cabacInitIdc = 0; ///< 0..2 : variante de table d'init CABAC (P/B seulement)
				bool isIntra = false; ///< Vrai pour une tranche intra.
		};

		// Image décodée en plans YUV 4:2:0 (dimensions codées = multiples de 16 ; cropW/H = affichage).
		/**
		 * @struct NkH264Frame
		 * @brief Une image décodée en plans YUV 4:2:0, avec ce qu'il faut garder pour servir de référence (POC,
		 *        champ de mouvement).
		 * @ingroup MediaModule
		 */
		struct NkH264Frame {
				NkVector<nk_uint8> y, cb, cr; ///< Les plans Y, Cb et Cr.
				int32 lumaW = 0, lumaH = 0; ///< Taille du plan de luminance.
				int32 chromaW = 0, chromaH = 0; ///< Taille des plans de chrominance.
				int32 cropW = 0, cropH = 0; ///< Taille après recadrage.
				/// @brief (10/12/2026) Plage et matrice du SPS de l'image (voir NkH264Sps) : la conversion en RGB en
				/// dépend ; 0 = plage limitée 16..235, 1 = pleine plage 0..255.
				int32 fullRange = 0;
				int32 matrixCoeffs = 2; ///< Matrice de conversion des couleurs (2 : non précisée).
				/// @brief frame_num de l'image : identifie la reference pour ref_pic_list_modification
				/// (§8.2.4.3.1 reordonne la liste par PicNum, derive de frame_num).
				int32 frameNum = 0;
				// ── Ordre d'affichage (POC, §8.2.1) ──────────────────────────────────
				// Avec des B-frames l'ordre de DECODAGE n'est PAS l'ordre d'AFFICHAGE : c'est le POC
				// qui donne l'ordre d'affichage, et il ordonne aussi les listes L0/L1 des B (§8.2.4.2.3).
				int32 poc = 0;	  ///< PicOrderCnt
				int32 pocLsb = 0; ///< pic_order_cnt_lsb   } etat necessaire a la derivation du POC
				int32 pocMsb = 0; ///< PicOrderCntMsb      } de l'image SUIVANTE (§8.2.1.1)
				/// @brief nal_ref_idc != 0 : l'image sert de reference et entre dans le DPB. Les B de x264 sont
				/// non-references par defaut (pas de B-pyramid) : elles ne doivent PAS y entrer, sinon
				/// l'etat POC "image de reference precedente" est fausse.
				bool isReference = true;
				// ── Champ de mouvement (grilles par bloc 4x4, largeur mbW*4) ──────────
				/// @brief Le Direct SPATIAL des B (§8.4.1.2.2) interroge l'image CO-LOCALISEE (= RefPicList1[0])
				/// pour detecter un bloc "immobile" (reference 0 + MV quasi nulle) : chaque image doit
				/// donc CONSERVER le mouvement avec lequel elle a ete decodee. mvRef : -1 = intra/inutilise.
				NkVector<nk_int32> mvL0x, mvL0y, mvL0Ref;
				/// @brief Vecteurs de mouvement de la liste 1 et indice de référence, pour les images B.
				NkVector<nk_int32> mvL1x, mvL1y, mvL1Ref;
				int32 mvW = 0, mvH = 0; ///< dimensions de ces grilles (mbW*4, mbH*4)
				/// @brief Par MACROBLOC : 1 si le MB est 16x16 ou intra. Le Direct spatial en a besoin pour la
				/// GRANULARITE du test "bloc immobile" de la co-localisee : un seul test pour tout le MB
				/// si elle est 16x16/intra, un test par 8x8 sinon.
				NkVector<nk_uint8> mb16x16OrIntra;
		};

		/**
		 * @class NkH264Decoder
		 * @brief Le décodeur H.264 : fonctions statiques, sans état propre.
		 * @ingroup MediaModule
		 */
		class NkH264Decoder {
			public:
				/// @brief (10/12/2026) Contre-épreuves du banc aller-retour H.264
				/// (NkVideoReader::SelfTestH264), dans le MÊME binaire : 1 = « h264-premiere-tranche » (seule la
				/// 1re tranche est décodée, le défaut d'avant) ; 2 = « h264-plage-limitee » (le lecteur ignore la
				/// pleine plage signalée). 0 en service ; seul un banc le change.
				static int32 sBenchMutation;

				// Découpe un flux Annex-B (start codes 00 00 01 / 00 00 00 01) en unités NAL.
				/**
				 * @fn SplitNalsAnnexB
				 * @brief Découpe un flux Annex-B (codes de départ 00 00 01 ou 00 00 00 01) en unités NAL.
				 * @param data Le flux.
				 * @param size Sa taille en octets.
				 * @param out Reçoit les unités NAL trouvées.
				 */
				static void SplitNalsAnnexB(const uint8 *data, usize size, NkVector<NkH264Nal> &out);

				// Décode UNE image IDR (I-slice) d'un flux Annex-B (SPS+PPS+slice) -> YUV 4:2:0.
				/**
				 * @fn DecodeIdrFrame
				 * @brief Décode une image IDR d'un flux Annex-B (SPS, PPS et slice) en YUV 4:2:0 ; revient
				 *        à DecodeFrame sans référence.
				 * @param annexB Le flux.
				 * @param size Sa taille en octets.
				 * @param out Reçoit l'image.
				 * @return true si l'image est décodée ; false dans les mêmes cas que DecodeFrame.
				 */
				static bool DecodeIdrFrame(const uint8 *annexB, usize size, NkH264Frame &out);

				// Décode UNE image (I-slice IDR OU P-slice) baseline CAVLC. `ref` = image précédente
				// décodée (nécessaire pour une P-slice ; nullptr pour une IDR). Renvoie false si non
				// géré (B-slice CAVLC, I_PCM CAVLC…). (10/12/2026) Les tranches MULTIPLES sont décodées en
				// CAVLC (toutes, dans l'ordre) ; en CABAC seule la première l'est encore.
				/**
				 * @fn DecodeFrame
				 * @brief Décode une image avec au plus une référence ; revient à la variante à références multiples.
				 * @param annexB Le flux de l'image (SPS, PPS et tranches).
				 * @param size Sa taille en octets.
				 * @param ref L'image précédente, nécessaire à une slice P ou B ; nullptr pour une IDR.
				 * @param out Reçoit l'image.
				 * @return true si l'image est décodée ; false dans les mêmes cas que la variante à références
				 *         multiples.
				 * @note Vérifié au 24/12/2026 : les tranches multiples sont toutes décodées en CAVLC ; en CABAC,
				 *       seule la première l'est encore.
				 */
				static bool DecodeFrame(const uint8 *annexB, usize size, const NkH264Frame *ref, NkH264Frame &out);

				// Variante MULTI-RÉFÉRENCE : `refs` = RefPicList0 (index 0 = référence la plus récente),
				// `numRefs` sa taille. Nécessaire pour les flux P baseline avec num_ref_idx_l0_active > 1
				// (ref_idx_l0 codé par partition). Une IDR ignore la liste.
				/**
				 * @fn DecodeFrame
				 * @brief Décode une image avec une liste de références (RefPicList0, la plus récente en tête).
				 * @param annexB Le flux de l'image (SPS, PPS et tranches).
				 * @param size Sa taille en octets.
				 * @param refs Les références ; ignorées par une IDR.
				 * @param numRefs Le nombre de références.
				 * @param out Reçoit l'image.
				 * @return true si l'image est décodée ; false si le SPS, le PPS ou la slice manque ou se lit mal,
				 *         pour un flux entrelacé, une slice P ou B sans référence, une B en CAVLC, une référence
				 *         long terme ou de taille différente, des tranches d'ordre arbitraire, un I_PCM en CAVLC ou
				 *         un macrobloc qui ne se décode pas.
				 */
				static bool DecodeFrame(const uint8 *annexB, usize size, const NkH264Frame *const *refs, int32 numRefs,
										NkH264Frame &out);

				// Décode un SPS depuis une unité NAL (type 7). data/size = l'unité NAL complète
				// (en-tête inclus). Retire l'anti-émulation et lit les champs Exp-Golomb.
				/**
				 * @fn ParseSps
				 * @brief Lit un SPS depuis une unité NAL complète (type 7, en-tête compris), après retrait de
				 *        l'anti-émulation.
				 * @param nal L'unité NAL.
				 * @param size Sa taille en octets.
				 * @param out Reçoit les champs ; remis à zéro d'abord.
				 * @return false si nal est nul, si size < 5, si le type n'est pas 7, si le RBSP fait moins de
				 *         4 octets ou pour des matrices de quantification 4:4:4 ou illisibles.
				 */
				static bool ParseSps(const uint8 *nal, usize size, NkH264Sps &out);

				// Décode un PPS depuis une unité NAL (type 8). `sps` (optionnel) : nécessaire au fallback B
				// des scaling matrices (les listes absentes du PPS héritent de celles du SPS).
				/**
				 * @fn ParsePps
				 * @brief Lit un PPS depuis une unité NAL complète (type 8).
				 * @param nal L'unité NAL.
				 * @param size Sa taille en octets.
				 * @param out Reçoit les champs ; remis à zéro d'abord.
				 * @param sps Le SPS, facultatif : les listes de quantification absentes du PPS héritent des siennes
				 *        (repli B).
				 * @return false si nal est nul, si size < 2, si le type n'est pas 8, pour des groupes de slices
				 *         (FMO) ou des matrices illisibles.
				 */
				static bool ParsePps(const uint8 *nal, usize size, NkH264Pps &out, const NkH264Sps *sps = nullptr);

				// Décode l'en-tête de slice (chemin I-slice IDR). `nalType` = 5 (IDR) ou 1 (non-IDR).
				/**
				 * @fn ParseSliceHeader
				 * @brief Lit un en-tête de slice ; le type d'unité (5 pour IDR, 1 sinon) est tiré de l'octet
				 *        d'en-tête.
				 * @param nal L'unité NAL.
				 * @param size Sa taille en octets.
				 * @param sps Le SPS actif.
				 * @param pps Le PPS actif.
				 * @param out Reçoit les champs ; remis à zéro d'abord.
				 * @return true si le QP de la slice est dans 0..51 et cabac_init_idc dans 0..2 ; false si nal est
				 *         nul ou si size < 2.
				 * @note Vérifié au 24/12/2026 : il n'y a pas de paramètre nalType (le commentaire ci-dessus est
				 *       périmé), et seul le chemin des slices I est complet : pour une P ou une B, les champs avant
				 *       slice_qp_delta (ref_pic_list_modification, pred_weight_table) ne sont pas lus. DecodeFrame
				 *       a sa propre lecture.
				 */
				static bool ParseSliceHeader(const uint8 *nal, usize size, const NkH264Sps &sps, const NkH264Pps &pps,
											 NkH264SliceHeader &out);

				// Auto-test headless : parse SPS + PPS + slice header d'un flux baseline connu.
				/**
				 * @fn SelfTest
				 * @brief Test sans fenêtre : lit le SPS, le PPS et l'en-tête de slice d'un flux de base connu
				 *        (48x32, produit par x264).
				 * @return true si les champs attendus sont lus.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKH264DECODER_H__
