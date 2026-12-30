/**
 * @file NkAv1DecoderTypes.inl
 * @brief Décodeur AV1 : énumérations locales de la norme, aides arithmétiques, tables CDF, emplacement du DPB,
 *        état du décodeur et contexte de décodage (NkAv1Ctx), aides de grille et déclarations anticipées.
 * @note Morceau de NkAv1Decoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// -----------------------------------------------------------------------
			// Local enums matching the spec's numeric encodings (verified against the
			// Mode_To_Angle / Mi_Width_Log2 / Subsampled_Size tables above).
			// -----------------------------------------------------------------------
			enum NkAv1YMode : int32 {
				NK_Av1YMode_Dc = 0,
				NK_Av1YMode_V = 1,
				NK_Av1YMode_H = 2,
				NK_Av1YMode_D45 = 3,
				NK_Av1YMode_D135 = 4,
				NK_Av1YMode_D113 = 5,
				NK_Av1YMode_D157 = 6,
				NK_Av1YMode_D203 = 7,
				NK_Av1YMode_D67 = 8,
				NK_Av1YMode_Smooth = 9,
				NK_Av1YMode_Smooth_V = 10,
				NK_Av1YMode_Smooth_H = 11,
				NK_Av1YMode_Paeth = 12,
				NK_Av1YMode_UV_Cfl = 13
			};

			enum NkAv1Partition : int32 {
				NK_Av1Partition_None = 0,
				NK_Av1Partition_Horz = 1,
				NK_Av1Partition_Vert = 2,
				NK_Av1Partition_Split = 3,
				NK_Av1Partition_Horz_A = 4,
				NK_Av1Partition_Horz_B = 5,
				NK_Av1Partition_Vert_A = 6,
				NK_Av1Partition_Vert_B = 7,
				NK_Av1Partition_Horz_4 = 8,
				NK_Av1Partition_Vert_4 = 9
			};

			enum NkAv1TxType : int32 {
				NK_Av1TxType_Dct_Dct = 0,
				NK_Av1TxType_Adst_Dct = 1,
				NK_Av1TxType_Dct_Adst = 2,
				NK_Av1TxType_Adst_Adst = 3,
				NK_Av1TxType_Flipadst_Dct = 4,
				NK_Av1TxType_Dct_Flipadst = 5,
				NK_Av1TxType_Flipadst_Flipadst = 6,
				NK_Av1TxType_Adst_Flipadst = 7,
				NK_Av1TxType_Flipadst_Adst = 8,
				NK_Av1TxType_Idtx = 9,
				NK_Av1TxType_V_Dct = 10,
				NK_Av1TxType_H_Dct = 11,
				NK_Av1TxType_V_Adst = 12,
				NK_Av1TxType_H_Adst = 13,
				NK_Av1TxType_V_Flipadst = 14,
				NK_Av1TxType_H_Flipadst = 15
			};

			// TX sizes (TX_SIZES_ALL=19), matches Tx_Width/Tx_Height table row order.
			enum NkAv1TxSize : int32 {
				NK_Av1TxSize_4_X4 = 0,
				NK_Av1TxSize_8_X8 = 1,
				NK_Av1TxSize_16_X16 = 2,
				NK_Av1TxSize_32_X32 = 3,
				NK_Av1TxSize_64_X64 = 4,
				NK_Av1TxSize_4_X8 = 5,
				NK_Av1TxSize_8_X4 = 6,
				NK_Av1TxSize_8_X16 = 7,
				NK_Av1TxSize_16_X8 = 8,
				NK_Av1TxSize_16_X32 = 9,
				NK_Av1TxSize_32_X16 = 10,
				NK_Av1TxSize_32_X64 = 11,
				NK_Av1TxSize_64_X32 = 12,
				NK_Av1TxSize_4_X16 = 13,
				NK_Av1TxSize_16_X4 = 14,
				NK_Av1TxSize_8_X32 = 15,
				NK_Av1TxSize_32_X8 = 16,
				NK_Av1TxSize_16_X64 = 17,
				NK_Av1TxSize_64_X16 = 18
			};

#include "NKMedia/Codecs/Video/AV1/NkAv1Tables.inc"

			// -----------------------------------------------------------------------
			// Basic math helpers (§4.7 "Mathematical functions").
			// -----------------------------------------------------------------------
			inline int32 NkAv1Abs(int32 x) {
				return x < 0 ? -x : x;
			}

			inline int32 NkAv1Min(int32 a, int32 b) {
				return a < b ? a : b;
			}

			inline int32 NkAv1Max(int32 a, int32 b) {
				return a > b ? a : b;
			}

			inline int32 NkAv1Clip3(int32 lo, int32 hi, int32 v) {
				return v < lo ? lo : (v > hi ? hi : v);
			}

			inline int32 NkAv1Round2(int32 x, int32 n) {
				return n == 0 ? x : (x + (1 << (n - 1))) >> n;
			}

			inline int64 NkAv1Round2Int64(int64 x, int32 n) {
				return n == 0 ? x : (x + ((int64)1 << (n - 1))) >> n;
			}

			inline int32 NkAv1Round2Signed(int32 x, int32 n) {
				return x >= 0 ? NkAv1Round2(x, n) : -NkAv1Round2(-x, n);
			}

			// -----------------------------------------------------------------------
			// Tile-local CDF context (§init_non_coeff_cdfs / init_coeff_cdfs subset
			// needed for intra key frames). All arrays use the spec's own
			// [nsymbs+1] convention (last slot = adaptation counter), so they can be
			// passed directly to NkAv1SymbolDecoder::DecodeSymbol.
			// -----------------------------------------------------------------------
			struct NkAv1Cdfs {
					uint16 partitionW8[4][5];
					uint16 partitionW16[4][11];
					uint16 partitionW32[4][11];
					uint16 partitionW64[4][11];
					uint16 partitionW128[4][9];
					uint16 skip[3][3];
					uint16 intraFrameYMode[5][5][14];
					uint16 uvModeCflNotAllowed[13][14];
					uint16 uvModeCflAllowed[13][15];
					uint16 angleDelta[8][8];
					uint16 tx8x8[3][3];
					uint16 tx16x16[3][4];
					uint16 tx32x32[3][4];
					uint16 tx64x64[3][4];
					uint16 filterIntraMode[6];
					uint16 filterIntra[22][3];
					uint16 segmentId[3][9];
					uint16 deltaQ[5];
					uint16 deltaLf[5];
					uint16 intraTxTypeSet1[2][13][8];
					uint16 intraTxTypeSet2[3][13][6];
					uint16 cflSign[9];
					uint16 cflAlpha[6][17];
					uint16 intrabc[3];
					uint16 paletteYMode[7][3][3];
					uint16 paletteUvMode[2][3];
					// ----- inter (§ init_non_coeff_cdfs, portée inter) -----
					uint16 yMode[4][14];
					uint16 skipMode[3][3];
					uint16 segIdPredicted[3][3];
					uint16 newMv[6][3];
					uint16 zeroMv[2][3];
					uint16 refMv[6][3];
					uint16 drlMode[3][3];
					uint16 isInter[4][3];
					uint16 compMode[5][3];
					uint16 compRefType[5][3];
					uint16 uniCompRef[3][3][3];
					uint16 compRef[3][3][3];
					uint16 compBwdRef[3][2][3];
					uint16 singleRef[3][6][3];
					uint16 compoundMode[8][9];
					uint16 interpFilter[16][4];
					uint16 motionMode[22][4];
					uint16 useObmc[22][3];
					uint16 interIntra[3][3];
					uint16 interIntraMode[3][5];
					uint16 wedgeInterIntra[22][3];
					uint16 wedgeIndex[22][17];
					uint16 compGroupIdx[6][3];
					uint16 compoundIdx[6][3];
					uint16 compoundType[22][3];
					uint16 mvJoint[2][5];
					uint16 mvClass[2][2][12];
					uint16 mvClass0Bit[2][2][3];
					uint16 mvFr[2][2][5];
					uint16 mvClass0Fr[2][2][2][5];
					uint16 mvClass0Hp[2][2][3];
					uint16 mvSign[2][2][3];
					uint16 mvBit[2][2][10][3];
					uint16 mvHp[2][2][3];
					uint16 txfmSplit[21][3];
					uint16 interTxTypeSet1[2][17];
					uint16 interTxTypeSet2[13];
					uint16 interTxTypeSet3[4][3];
					uint16 deltaLfMulti[4][5];
					// coeff (already selected qCtx at init time)
					uint16 txbSkip[5][13][3];
					uint16 eobPt16[2][2][6];
					uint16 eobPt32[2][2][7];
					uint16 eobPt64[2][2][8];
					uint16 eobPt128[2][2][9];
					uint16 eobPt256[2][2][10];
					uint16 eobPt512[2][11];
					uint16 eobPt1024[2][12];
					uint16 eobExtra[5][2][9][3];
					uint16 dcSign[2][3][3];
					uint16 coeffBaseEob[5][2][4][4];
					uint16 coeffBase[5][2][42][5];
					uint16 coeffBr[5][2][21][5];
			};

			template <typename TDst, typename TSrc> void CopyFlat(TDst *dst, const TSrc *src, usize n) {
				for (usize i = 0; i < n; ++i)
					dst[i] = (TDst)src[i];
			}

			void NkAv1InitCdfs(NkAv1Cdfs &c, int32 baseQIdx) {
				CopyFlat(&c.partitionW8[0][0], &kDefaultPartitionW8Cdf[0][0], 4 * 5);
				CopyFlat(&c.partitionW16[0][0], &kDefaultPartitionW16Cdf[0][0], 4 * 11);
				CopyFlat(&c.partitionW32[0][0], &kDefaultPartitionW32Cdf[0][0], 4 * 11);
				CopyFlat(&c.partitionW64[0][0], &kDefaultPartitionW64Cdf[0][0], 4 * 11);
				CopyFlat(&c.partitionW128[0][0], &kDefaultPartitionW128Cdf[0][0], 4 * 9);
				CopyFlat(&c.skip[0][0], &kDefaultSkipCdf[0][0], 3 * 3);
				CopyFlat(&c.intraFrameYMode[0][0][0], &kDefaultIntraFrameYModeCdf[0][0][0], 5 * 5 * 14);
				CopyFlat(&c.uvModeCflNotAllowed[0][0], &kDefaultUvModeCflNotAllowedCdf[0][0], 13 * 14);
				CopyFlat(&c.uvModeCflAllowed[0][0], &kDefaultUvModeCflAllowedCdf[0][0], 13 * 15);
				CopyFlat(&c.angleDelta[0][0], &kDefaultAngleDeltaCdf[0][0], 8 * 8);
				CopyFlat(&c.tx8x8[0][0], &kDefaultTx8x8Cdf[0][0], 3 * 3);
				CopyFlat(&c.tx16x16[0][0], &kDefaultTx16x16Cdf[0][0], 3 * 4);
				CopyFlat(&c.tx32x32[0][0], &kDefaultTx32x32Cdf[0][0], 3 * 4);
				CopyFlat(&c.tx64x64[0][0], &kDefaultTx64x64Cdf[0][0], 3 * 4);
				CopyFlat(&c.filterIntraMode[0], &kDefaultFilterIntraModeCdf[0], 6);
				CopyFlat(&c.filterIntra[0][0], &kDefaultFilterIntraCdf[0][0], 22 * 3);
				CopyFlat(&c.segmentId[0][0], &kDefaultSegmentIdCdf[0][0], 3 * 9);
				CopyFlat(&c.deltaQ[0], &kDefaultDeltaQCdf[0], 5);
				CopyFlat(&c.deltaLf[0], &kDefaultDeltaLfCdf[0], 5);
				CopyFlat(&c.intraTxTypeSet1[0][0][0], &kDefaultIntraTxTypeSet1Cdf[0][0][0], 2 * 13 * 8);
				CopyFlat(&c.intraTxTypeSet2[0][0][0], &kDefaultIntraTxTypeSet2Cdf[0][0][0], 3 * 13 * 6);
				CopyFlat(&c.cflSign[0], &kDefaultCflSignCdf[0], 9);
				CopyFlat(&c.cflAlpha[0][0], &kDefaultCflAlphaCdf[0][0], 6 * 17);
				CopyFlat(&c.intrabc[0], &kDefaultIntrabcCdf[0], 3);
				CopyFlat(&c.paletteYMode[0][0][0], &kDefaultPaletteYModeCdf[0][0][0], 7 * 3 * 3);
				CopyFlat(&c.paletteUvMode[0][0], &kDefaultPaletteUvModeCdf[0][0], 2 * 3);

				// ----- inter -----
				CopyFlat(&c.yMode[0][0], &kDefaultYModeCdf[0][0], 4 * 14);
				CopyFlat(&c.skipMode[0][0], &kDefaultSkipModeCdf[0][0], 3 * 3);
				CopyFlat(&c.segIdPredicted[0][0], &kDefaultSegmentIdPredictedCdf[0][0], 3 * 3);
				CopyFlat(&c.newMv[0][0], &kDefaultNewMvCdf[0][0], 6 * 3);
				CopyFlat(&c.zeroMv[0][0], &kDefaultZeroMvCdf[0][0], 2 * 3);
				CopyFlat(&c.refMv[0][0], &kDefaultRefMvCdf[0][0], 6 * 3);
				CopyFlat(&c.drlMode[0][0], &kDefaultDrlModeCdf[0][0], 3 * 3);
				CopyFlat(&c.isInter[0][0], &kDefaultIsInterCdf[0][0], 4 * 3);
				CopyFlat(&c.compMode[0][0], &kDefaultCompModeCdf[0][0], 5 * 3);
				CopyFlat(&c.compRefType[0][0], &kDefaultCompRefTypeCdf[0][0], 5 * 3);
				CopyFlat(&c.uniCompRef[0][0][0], &kDefaultUniCompRefCdf[0][0][0], 3 * 3 * 3);
				CopyFlat(&c.compRef[0][0][0], &kDefaultCompRefCdf[0][0][0], 3 * 3 * 3);
				CopyFlat(&c.compBwdRef[0][0][0], &kDefaultCompBwdRefCdf[0][0][0], 3 * 2 * 3);
				CopyFlat(&c.singleRef[0][0][0], &kDefaultSingleRefCdf[0][0][0], 3 * 6 * 3);
				CopyFlat(&c.compoundMode[0][0], &kDefaultCompoundModeCdf[0][0], 8 * 9);
				CopyFlat(&c.interpFilter[0][0], &kDefaultInterpFilterCdf[0][0], 16 * 4);
				CopyFlat(&c.motionMode[0][0], &kDefaultMotionModeCdf[0][0], 22 * 4);
				CopyFlat(&c.useObmc[0][0], &kDefaultUseObmcCdf[0][0], 22 * 3);
				CopyFlat(&c.interIntra[0][0], &kDefaultInterIntraCdf[0][0], 3 * 3);
				CopyFlat(&c.interIntraMode[0][0], &kDefaultInterIntraModeCdf[0][0], 3 * 5);
				CopyFlat(&c.wedgeInterIntra[0][0], &kDefaultWedgeInterIntraCdf[0][0], 22 * 3);
				CopyFlat(&c.wedgeIndex[0][0], &kDefaultWedgeIndexCdf[0][0], 22 * 17);
				CopyFlat(&c.compGroupIdx[0][0], &kDefaultCompGroupIdxCdf[0][0], 6 * 3);
				CopyFlat(&c.compoundIdx[0][0], &kDefaultCompoundIdxCdf[0][0], 6 * 3);
				CopyFlat(&c.compoundType[0][0], &kDefaultCompoundTypeCdf[0][0], 22 * 3);
				for (int32 mc = 0; mc < 2; ++mc) {
					CopyFlat(&c.mvJoint[mc][0], &kDefaultMvJointCdf[0], 5);
					CopyFlat(&c.mvClass[mc][0][0], &kDefaultMvClassCdf[0][0], 2 * 12);
					CopyFlat(&c.mvFr[mc][0][0], &kDefaultMvFrCdf[0][0], 2 * 5);
					CopyFlat(&c.mvClass0Fr[mc][0][0][0], &kDefaultMvClass0FrCdf[0][0][0], 2 * 2 * 5);
					for (int32 comp = 0; comp < 2; ++comp) {
						CopyFlat(&c.mvClass0Bit[mc][comp][0], &kDefaultMvClass0BitCdf[0], 3);
						CopyFlat(&c.mvClass0Hp[mc][comp][0], &kDefaultMvClass0HpCdf[0], 3);
						CopyFlat(&c.mvSign[mc][comp][0], &kDefaultMvSignCdf[0], 3);
						CopyFlat(&c.mvHp[mc][comp][0], &kDefaultMvHpCdf[0], 3);
						CopyFlat(&c.mvBit[mc][comp][0][0], &kDefaultMvBitCdf[0][0], 10 * 3);
					}
				}
				CopyFlat(&c.txfmSplit[0][0], &kDefaultTxfmSplitCdf[0][0], 21 * 3);
				CopyFlat(&c.interTxTypeSet1[0][0], &kDefaultInterTxTypeSet1Cdf[0][0], 2 * 17);
				CopyFlat(&c.interTxTypeSet2[0], &kDefaultInterTxTypeSet2Cdf[0], 13);
				CopyFlat(&c.interTxTypeSet3[0][0], &kDefaultInterTxTypeSet3Cdf[0][0], 4 * 3);
				for (int32 i = 0; i < 4; ++i)
					CopyFlat(&c.deltaLfMulti[i][0], &kDefaultDeltaLfCdf[0], 5);

				int32 idx = (baseQIdx <= 20) ? 0 : (baseQIdx <= 60) ? 1 : (baseQIdx <= 120) ? 2 : 3;
				CopyFlat(&c.txbSkip[0][0][0], &kDefaultTxbSkipCdf[idx][0][0][0], 5 * 13 * 3);
				CopyFlat(&c.eobPt16[0][0][0], &kDefaultEobPt16Cdf[idx][0][0][0], 2 * 2 * 6);
				CopyFlat(&c.eobPt32[0][0][0], &kDefaultEobPt32Cdf[idx][0][0][0], 2 * 2 * 7);
				CopyFlat(&c.eobPt64[0][0][0], &kDefaultEobPt64Cdf[idx][0][0][0], 2 * 2 * 8);
				CopyFlat(&c.eobPt128[0][0][0], &kDefaultEobPt128Cdf[idx][0][0][0], 2 * 2 * 9);
				CopyFlat(&c.eobPt256[0][0][0], &kDefaultEobPt256Cdf[idx][0][0][0], 2 * 2 * 10);
				CopyFlat(&c.eobPt512[0][0], &kDefaultEobPt512Cdf[idx][0][0], 2 * 11);
				CopyFlat(&c.eobPt1024[0][0], &kDefaultEobPt1024Cdf[idx][0][0], 2 * 12);
				CopyFlat(&c.eobExtra[0][0][0][0], &kDefaultEobExtraCdf[idx][0][0][0][0], 5 * 2 * 9 * 3);
				CopyFlat(&c.dcSign[0][0][0], &kDefaultDcSignCdf[idx][0][0][0], 2 * 3 * 3);
				CopyFlat(&c.coeffBaseEob[0][0][0][0], &kDefaultCoeffBaseEobCdf[idx][0][0][0][0], 5 * 2 * 4 * 4);
				CopyFlat(&c.coeffBase[0][0][0][0], &kDefaultCoeffBaseCdf[idx][0][0][0][0], 5 * 2 * 42 * 5);
				CopyFlat(&c.coeffBr[0][0][0][0], &kDefaultCoeffBrCdf[idx][0][0][0][0], 5 * 2 * 21 * 5);
			}

			// load_cdfs (§7.20 / semantics) : quand les CDF sont CHARGEES depuis un slot de
			// reference, le compteur d'adaptation (DERNIERE entree de chaque rangee) est
			// remis a 0. Enumeration mecanique de chaque tableau du struct.
			void NkAv1ZeroCdfCounters(NkAv1Cdfs &c) {
#define NK_ZC(first, rows, rowLen)                                                                                     \
	do {                                                                                                               \
		uint16 *zp = (first);                                                                                          \
		for (int32 zr = 0; zr < (rows); ++zr)                                                                          \
			zp[(usize)zr * (rowLen) + (rowLen) - 1] = 0;                                                               \
	} while (0)
				NK_ZC(&c.partitionW8[0][0], 4, 5);
				NK_ZC(&c.partitionW16[0][0], 4, 11);
				NK_ZC(&c.partitionW32[0][0], 4, 11);
				NK_ZC(&c.partitionW64[0][0], 4, 11);
				NK_ZC(&c.partitionW128[0][0], 4, 9);
				NK_ZC(&c.skip[0][0], 3, 3);
				NK_ZC(&c.intraFrameYMode[0][0][0], 25, 14);
				NK_ZC(&c.uvModeCflNotAllowed[0][0], 13, 14);
				NK_ZC(&c.uvModeCflAllowed[0][0], 13, 15);
				NK_ZC(&c.angleDelta[0][0], 8, 8);
				NK_ZC(&c.tx8x8[0][0], 3, 3);
				NK_ZC(&c.tx16x16[0][0], 3, 4);
				NK_ZC(&c.tx32x32[0][0], 3, 4);
				NK_ZC(&c.tx64x64[0][0], 3, 4);
				NK_ZC(&c.filterIntraMode[0], 1, 6);
				NK_ZC(&c.filterIntra[0][0], 22, 3);
				NK_ZC(&c.segmentId[0][0], 3, 9);
				NK_ZC(&c.deltaQ[0], 1, 5);
				NK_ZC(&c.deltaLf[0], 1, 5);
				NK_ZC(&c.intraTxTypeSet1[0][0][0], 26, 8);
				NK_ZC(&c.intraTxTypeSet2[0][0][0], 39, 6);
				NK_ZC(&c.cflSign[0], 1, 9);
				NK_ZC(&c.cflAlpha[0][0], 6, 17);
				NK_ZC(&c.intrabc[0], 1, 3);
				NK_ZC(&c.paletteYMode[0][0][0], 21, 3);
				NK_ZC(&c.paletteUvMode[0][0], 2, 3);
				NK_ZC(&c.yMode[0][0], 4, 14);
				NK_ZC(&c.skipMode[0][0], 3, 3);
				NK_ZC(&c.segIdPredicted[0][0], 3, 3);
				NK_ZC(&c.newMv[0][0], 6, 3);
				NK_ZC(&c.zeroMv[0][0], 2, 3);
				NK_ZC(&c.refMv[0][0], 6, 3);
				NK_ZC(&c.drlMode[0][0], 3, 3);
				NK_ZC(&c.isInter[0][0], 4, 3);
				NK_ZC(&c.compMode[0][0], 5, 3);
				NK_ZC(&c.compRefType[0][0], 5, 3);
				NK_ZC(&c.uniCompRef[0][0][0], 9, 3);
				NK_ZC(&c.compRef[0][0][0], 9, 3);
				NK_ZC(&c.compBwdRef[0][0][0], 6, 3);
				NK_ZC(&c.singleRef[0][0][0], 18, 3);
				NK_ZC(&c.compoundMode[0][0], 8, 9);
				NK_ZC(&c.interpFilter[0][0], 16, 4);
				NK_ZC(&c.motionMode[0][0], 22, 4);
				NK_ZC(&c.useObmc[0][0], 22, 3);
				NK_ZC(&c.interIntra[0][0], 3, 3);
				NK_ZC(&c.interIntraMode[0][0], 3, 5);
				NK_ZC(&c.wedgeInterIntra[0][0], 22, 3);
				NK_ZC(&c.wedgeIndex[0][0], 22, 17);
				NK_ZC(&c.compGroupIdx[0][0], 6, 3);
				NK_ZC(&c.compoundIdx[0][0], 6, 3);
				NK_ZC(&c.compoundType[0][0], 22, 3);
				NK_ZC(&c.mvJoint[0][0], 2, 5);
				NK_ZC(&c.mvClass[0][0][0], 4, 12);
				NK_ZC(&c.mvClass0Bit[0][0][0], 4, 3);
				NK_ZC(&c.mvFr[0][0][0], 4, 5);
				NK_ZC(&c.mvClass0Fr[0][0][0][0], 8, 5);
				NK_ZC(&c.mvClass0Hp[0][0][0], 4, 3);
				NK_ZC(&c.mvSign[0][0][0], 4, 3);
				NK_ZC(&c.mvBit[0][0][0][0], 40, 3);
				NK_ZC(&c.mvHp[0][0][0], 4, 3);
				NK_ZC(&c.txfmSplit[0][0], 21, 3);
				NK_ZC(&c.interTxTypeSet1[0][0], 2, 17);
				NK_ZC(&c.interTxTypeSet2[0], 1, 13);
				NK_ZC(&c.interTxTypeSet3[0][0], 4, 3);
				NK_ZC(&c.deltaLfMulti[0][0], 4, 5);
				NK_ZC(&c.txbSkip[0][0][0], 65, 3);
				NK_ZC(&c.eobPt16[0][0][0], 4, 6);
				NK_ZC(&c.eobPt32[0][0][0], 4, 7);
				NK_ZC(&c.eobPt64[0][0][0], 4, 8);
				NK_ZC(&c.eobPt128[0][0][0], 4, 9);
				NK_ZC(&c.eobPt256[0][0][0], 4, 10);
				NK_ZC(&c.eobPt512[0][0], 2, 11);
				NK_ZC(&c.eobPt1024[0][0], 2, 12);
				NK_ZC(&c.eobExtra[0][0][0][0], 90, 3);
				NK_ZC(&c.dcSign[0][0][0], 6, 3);
				NK_ZC(&c.coeffBaseEob[0][0][0][0], 40, 4);
				NK_ZC(&c.coeffBase[0][0][0][0], 420, 5);
				NK_ZC(&c.coeffBr[0][0][0][0], 210, 5);
#undef NK_ZC
			}

			// -----------------------------------------------------------------------
			// DPB : un slot de reference (§7.20 reference frame update process). Contient
			// les pixels FINAUX (post loop filter/CDEF), les MV sauvegardes (MfMvs), les
			// order hints, les CDF sauvegardees, et les parametres persistants charges par
			// load_previous().
			// -----------------------------------------------------------------------
			struct NkAv1RefSlot {
					bool valid = false;
					NkVector<uint8> y, u, v;
					int32 yStride = 0, uvStride = 0;
					int32 upscaledWidth = 0, frameWidth = 0, frameHeight = 0;
					int32 renderWidth = 0, renderHeight = 0;
					int32 uvW = 0, uvH = 0;
					int32 miCols = 0, miRows = 0;
					int32 frameType = 0;
					int32 orderHint = 0;
					int32 savedOrderHints[8] = {0};
					NkVector<int8> savedRefFrames;	// MfRefFrames (miRows*miCols)
					NkVector<int16> savedMvs;		// MfMvs (miRows*miCols*2)
					NkVector<int8> savedSegmentIds; // (miRows*miCols)
					int32 savedGmParams[8][6] = {{0}};
					int32 lfRefDeltas[8] = {1, 0, 0, 0, -1, 0, -1, -1};
					int32 lfModeDeltas[2] = {0, 0};
					bool segFeatureEnabled[8][8] = {{false}};
					int32 segFeatureData[8][8] = {{0}};
					NkAv1Cdfs cdfs;
					bool showableFrame = false;
			};

			// Etat persistant du decodeur de flux (DPB 8 slots + sequence header).
			struct NkAv1DecoderState {
					NkAv1SequenceHeader seq;
					bool haveSeq = false;
					NkAv1RefSlot refs[8];
					const char *lastError = "";
			};

			// -----------------------------------------------------------------------
			// Frame-level decode context: sequence/frame header refs, grids, CDFs,
			// current-block state, working pixel planes and symbol decoder.
			// -----------------------------------------------------------------------
			struct NkAv1Ctx {
					const NkAv1SequenceHeader *seq;
					const NkAv1FrameHeader *fh;
					NkAv1SymbolDecoder sd;
					NkAv1Cdfs cdf;

					int32 miCols, miRows;
					int32 gridStride, gridRows; // miCols/miRows padded up by sbSize4 -- decode_block writes
												// grid cells for the full nominal block extent (bw4 x bh4)
												// even when that extent runs past the frame edge (§5.11.5).
					int32 sbSize;				// BLOCK_128X128(15) or BLOCK_64X64(12)
					int32 sbSize4;				// Num_4x4_Blocks_Wide[sbSize]
					int32 miColStart, miColEnd, miRowStart, miRowEnd;

					// Per-tile grids (row-major, stride = miCols).
					NkVector<int8> yModes, uvModes, miSizes, segmentIds, skips, txSizesGrid; // InterTxSizes for ctx use
					NkVector<int8> txTypes; // TxTypes[y4][x4], stride = miCols
					NkVector<int8>
						loopfilterTxSizes[3]; // LoopfilterTxSizes[plane][row>>subY][col>>subX], stride = gridStride
					NkVector<int8> deltaLfGrid[4]; // DeltaLFs[row][col][i], stride = gridStride

					// Above context: full tile width (in 4x4 units), per plane.
					NkVector<int16> aboveLevel[3], aboveDc[3];
					// Left context: superblock height (in 4x4 units), per plane.
					NkVector<int16> leftLevel[3], leftDc[3];

					// BlockDecoded[plane][y+1][x+1] local to current superblock; sized (sbSize4/subY+2) etc.
					// We size it to the max possible (sbSize4+2) for simplicity and re-clear per SB.
					NkVector<uint8> blockDecoded[3];
					int32 bdStride[3]; // stride for blockDecoded plane (in cells, offset baked via +1)

					// Working reconstructed pixel planes, padded to miCols*4 x miRows*4 (subsampled for chroma).
					NkVector<uint8> curY, curU, curV;
					int32 curYStride, curUvStride, curUvW, curUvH;

					// Per-block state (set during mode_info / used by residual/transform_block).
					int32 MiRow, MiCol, MiSize;
					bool AvailU, AvailL, AvailUChroma, AvailLChroma, HasChroma;
					bool skip_, useIntrabc;
					int32 segmentId_;
					bool Lossless;
					int32 YMode, UVMode, AngleDeltaY, AngleDeltaUV;
					bool useFilterIntra;
					int32 filterIntraMode_;
					int32 CflAlphaU, CflAlphaV;
					int32 PaletteSizeY, PaletteSizeUV;
					int32 TxSize_;
					int32 PlaneTxType;		  // set per transform_block call
					int32 MaxLumaW, MaxLumaH; // set by transform_block(plane=0), used by CFL
					bool ReadDeltas;
					int32 CurrentQIndex;
					int32 DeltaLF[4];

					bool ok;		 // sticky error flag
					const char *err; // reason for !ok (static string)

					struct NkAv1BlockScratch *scratch; // block-local dequant/residual buffers (owned by caller)

					// =================== INTER state ===================
					bool frameIsIntra;
					const NkAv1DecoderState *state; // DPB (null pour le chemin intra pur)
					// Grilles supplementaires (stride = gridStride)
					NkVector<int8> refFrames0, refFrames1; // RefFrames[..][0/1]
					NkVector<int8> interpFilters0, interpFilters1;
					NkVector<int8> compGroupIdxs, compoundIdxs, skipModes, isInters;
					NkVector<uint8> refWritten;				  // "RefFrames a ete ecrit" (scan point / warp)
					NkVector<int16> mvsGrid;				  // Mvs[cell][list][comp] : cell*4 + list*2 + comp
					NkVector<int8> segPredAbove, segPredLeft; // Above/LeftSegPredContext
					NkVector<int8> prevSegmentIds;			  // PrevSegmentIds (vide => 0)
					NkVector<int16> motionFieldMvs;			  // [ref 1..7][y8][x8][2]
					int32 mfW8, mfH8;
					NkVector<int8> cdefIdxGrid; // cdef_idx par 4x4 (-1 = non lu)
					// Parametres de trame inter
					int32 interpFilterFrame; // interpolation_filter (3 = SWITCHABLE)
					bool enableDualFilter, enableJntComp, enableMaskedCompound, enableInterintraCompound;
					bool allowHighPrecisionMv;
					int32 forceIntegerMv;
					bool isMotionModeSwitchable, allowWarpedMotion;
					int32 referenceSelect;
					bool skipModePresent;
					int32 skipModeFrame[2];
					bool useRefFrameMvsFrame;
					// Etat de bloc inter
					bool isInter_, skipMode_;
					int32 refFrame[2]; // RefFrame[0..1] (NONE=-1)
					int32 mvBlk[2][2]; // Mv[list][row/col]
					int32 predMv[2][2];
					int32 interpFilterBlk[2];
					int32 compGroupIdx_, compoundIdx_, compoundTypeBlk;
					int32 wedgeIndexBlk, wedgeSignBlk, maskTypeBlk;
					int32 motionModeBlk;	 // 0=SIMPLE 1=OBMC 2=LOCALWARP
					int32 interIntraBlk;	 // interintra (bloc single-ref + prediction intra melangee)
					int32 interIntraModeBlk; // II_DC/II_V/II_H/II_SMOOTH
					int32 wedgeInterIntraBlk;
					// Pile de MV (§7.10.2)
					int32 refStackMv[8][2][2];
					int32 weightStack[8];
					int32 numMvFound, newMvCount;
					int32 newMvContext, refMvContext, zeroMvContext;
					int32 drlCtxStack[8];
					int32 globalMvs[2][2];
					int32 foundMatch, closeMatches, totalMatches;
					int32 numSamples, numSamplesScanned; // find_warp_samples
					int32 candList[8][4];				 // CandList (warp samples, 1/8 pel)
					int32 localWarpParams[6];			 // LocalWarpParams (§7.11.3.8)
					bool localValid;
					int32 refMvIdx_;
					// Contexte voisin (inter_frame_mode_info)
					int32 aboveRefFrame[2], leftRefFrame[2];
					bool aboveIntra, leftIntra, aboveSingle, leftSingle;
			};

			// ------------------------------------------------------------------
			// Grid helpers.
			// ------------------------------------------------------------------
			inline int8 &Grid(NkVector<int8> &g, int32 stride, int32 r, int32 c) {
				return g[(usize)r * (usize)stride + (usize)c];
			}

			inline int8 Grid(const NkVector<int8> &g, int32 stride, int32 r, int32 c) {
				return g[(usize)r * (usize)stride + (usize)c];
			}

			bool IsInside(NkAv1Ctx &ctx, int32 candR, int32 candC) {
				return candC >= ctx.miColStart && candC < ctx.miColEnd && candR >= ctx.miRowStart &&
					   candR < ctx.miRowEnd;
			}

			// is_directional_mode (§ decode_partition-adjacent).
			inline bool IsDirectionalMode(int32 mode) {
				return mode >= NK_Av1YMode_V && mode <= NK_Av1YMode_D67;
			}

			// -----------------------------------------------------------------------
			// Forward declarations (mutual recursion decode_partition <-> decode_block,
			// and the various sub-processes called from decode_block).
			// -----------------------------------------------------------------------
			void DecodePartition(NkAv1Ctx &ctx, int32 r, int32 c, int32 bSize);
			void DecodeBlock(NkAv1Ctx &ctx, int32 r, int32 c, int32 subSize);
			void ModeInfo(NkAv1Ctx &ctx);
			void IntraFrameModeInfo(NkAv1Ctx &ctx);
			void ReadTxSize(NkAv1Ctx &ctx, bool allowSelect);
			void ReadBlockTxSize(NkAv1Ctx &ctx);
			void Residual(NkAv1Ctx &ctx);
			void TransformBlock(NkAv1Ctx &ctx, int32 plane, int32 baseX, int32 baseY, int32 txSz, int32 x, int32 y);
			int32 Coeffs(NkAv1Ctx &ctx, int32 plane, int32 startX, int32 startY, int32 txSz);
			void Reconstruct(NkAv1Ctx &ctx, int32 plane, int32 x, int32 y, int32 txSz);
			struct NkAv1BlockScratch;
			void PredictIntra(NkAv1Ctx &ctx, int32 plane, int32 x, int32 y, bool haveLeft, bool haveAbove,
							  bool haveAboveRight, bool haveBelowLeft, int32 mode, int32 log2W, int32 log2H);
			void PredictChromaFromLuma(NkAv1Ctx &ctx, int32 plane, int32 startX, int32 startY, int32 txSz);
			int32 GetTxSize(NkAv1Ctx &ctx, int32 plane, int32 txSz);
			int32 GetPlaneResidualSize(NkAv1Ctx &ctx, int32 subsize, int32 plane);
			const nk_uint16 *GetScan(NkAv1Ctx &ctx, int32 txSz);
			int32 ComputeTxType(NkAv1Ctx &ctx, int32 plane, int32 txSz, int32 blockX, int32 blockY);
			int32 GetTxSet(NkAv1Ctx &ctx, int32 txSz);
			void TransformType(NkAv1Ctx &ctx, int32 x4, int32 y4, int32 txSz);
			void IntraAngleInfoY(NkAv1Ctx &ctx);
			void IntraAngleInfoUV(NkAv1Ctx &ctx);
			void ReadCflAlphas(NkAv1Ctx &ctx);
			void FilterIntraModeInfo(NkAv1Ctx &ctx);
			void ClearBlockDecodedFlags(NkAv1Ctx &ctx, int32 r, int32 c, int32 sbSize4);
			void ResetBlockContext(NkAv1Ctx &ctx, int32 bw4, int32 bh4);
			int32 GetTxClass(int32 txType);
			int32 GetCoeffBaseCtx(NkAv1Ctx &ctx, int32 txSz, int32 plane, int32 blockX, int32 blockY, int32 pos,
								  int32 c, int32 isEob);
			void IntraSegmentId(NkAv1Ctx &ctx);
			void ReadSegmentId(NkAv1Ctx &ctx);
			void ReadSkip(NkAv1Ctx &ctx);
			void ReadDeltaQIndex(NkAv1Ctx &ctx);
			void ReadDeltaLf(NkAv1Ctx &ctx);
			bool SegFeatureActiveIdx(NkAv1Ctx &ctx, int32 idx, int32 feature);
			bool SegFeatureActive(NkAv1Ctx &ctx, int32 feature);
			int32 GetQIndex(NkAv1Ctx &ctx, int32 ignoreDeltaQ, int32 segmentId);
			uint8 &CurPix(NkAv1Ctx &ctx, int32 plane, int32 x, int32 y);
			// --- inter ---
			void InterFrameModeInfo(NkAv1Ctx &ctx);
			void InterBlockModeInfo(NkAv1Ctx &ctx);
			void IntraBlockModeInfo(NkAv1Ctx &ctx);
			void FindMvStack(NkAv1Ctx &ctx, bool isCompound);
			void ComputePrediction(NkAv1Ctx &ctx);
			void PredictInter(NkAv1Ctx &ctx, int32 plane, int32 x, int32 y, int32 w, int32 h, int32 candRow,
							  int32 candCol);
			void ReadVarTxSize(NkAv1Ctx &ctx, int32 row, int32 col, int32 txSz, int32 depth);
			void TransformTree(NkAv1Ctx &ctx, int32 startX, int32 startY, int32 w, int32 h);
			void ReadCdef(NkAv1Ctx &ctx);
			void ClearCdef(NkAv1Ctx &ctx, int32 r, int32 c);

			// get_above_tx_width / get_left_tx_height (§ CDF selection for txfm_split, also used by tx_depth).
			int32 GetAboveTxWidth(NkAv1Ctx &ctx, int32 row, int32 col) {
				if (row == ctx.MiRow) {
					if (!ctx.AvailU)
						return 64;
					if (Grid(ctx.skips, ctx.gridStride, row - 1, col) &&
						Grid(ctx.isInters, ctx.gridStride, row - 1, col))
						return kNum4x4BlocksWide[(int32)Grid(ctx.miSizes, ctx.gridStride, row - 1, col)] * 4;
				}
				int32 tsz = Grid(ctx.txSizesGrid, ctx.gridStride, row - 1, col);
				return kTxWidth[tsz];
			}

			int32 GetLeftTxHeight(NkAv1Ctx &ctx, int32 row, int32 col) {
				if (col == ctx.MiCol) {
					if (!ctx.AvailL)
						return 64;
					if (Grid(ctx.skips, ctx.gridStride, row, col - 1) &&
						Grid(ctx.isInters, ctx.gridStride, row, col - 1))
						return kNum4x4BlocksHigh[(int32)Grid(ctx.miSizes, ctx.gridStride, row, col - 1)] * 4;
				}
				int32 tsz = Grid(ctx.txSizesGrid, ctx.gridStride, row, col - 1);
				return kTxHeight[tsz];
			}
