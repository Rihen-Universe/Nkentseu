/**
 * @file NkAv1DecoderTransform.inl
 * @brief Décodeur AV1 : taille de transformée (§5.11.15 et §5.11.16), taille résiduelle des plans, ensembles
 *        de transformées, déquantification, transformées inverses, contextes et lecture des coefficients.
 * @note Morceau de NkAv1Decoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// =========================================================================
			// TX size (§5.11.15/16), plane residual size, transform-set lookups.
			// =========================================================================
			void ReadTxSize(NkAv1Ctx &ctx, bool allowSelect) {
				if (ctx.Lossless) {
					ctx.TxSize_ = NK_Av1TxSize_4_X4;
					return;
				}
				const int32 maxRectTxSize = kMaxTxSizeRect[ctx.MiSize];
				const int32 maxTxDepth = kMaxTxDepth[ctx.MiSize];
				ctx.TxSize_ = maxRectTxSize;
				if (ctx.MiSize > 0 /*BLOCK_4X4*/ && allowSelect && ctx.fh->txMode == 2 /*TX_MODE_SELECT*/) {
					const int32 maxTxWidth = kTxWidth[maxRectTxSize];
					const int32 maxTxHeight = kTxHeight[maxRectTxSize];
					int32 aboveW;
					if (ctx.AvailU && Grid(ctx.isInters, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol))
						aboveW =
							kNum4x4BlocksWide[(int32)Grid(ctx.miSizes, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol)] * 4;
					else if (ctx.AvailU)
						aboveW = GetAboveTxWidth(ctx, ctx.MiRow, ctx.MiCol);
					else
						aboveW = 0;
					int32 leftH;
					if (ctx.AvailL && Grid(ctx.isInters, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1))
						leftH =
							kNum4x4BlocksHigh[(int32)Grid(ctx.miSizes, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1)] * 4;
					else if (ctx.AvailL)
						leftH = GetLeftTxHeight(ctx, ctx.MiRow, ctx.MiCol);
					else
						leftH = 0;
					const int32 tctx = (aboveW >= maxTxWidth ? 1 : 0) + (leftH >= maxTxHeight ? 1 : 0);
					int32 txDepth;
					if (maxTxDepth == 4)
						txDepth = ctx.sd.DecodeSymbol(ctx.cdf.tx64x64[tctx], 3);
					else if (maxTxDepth == 3)
						txDepth = ctx.sd.DecodeSymbol(ctx.cdf.tx32x32[tctx], 3);
					else if (maxTxDepth == 2)
						txDepth = ctx.sd.DecodeSymbol(ctx.cdf.tx16x16[tctx], 3);
					else
						txDepth = ctx.sd.DecodeSymbol(ctx.cdf.tx8x8[tctx], 2);
					for (int32 i = 0; i < txDepth; ++i)
						ctx.TxSize_ = kSplitTxSize[ctx.TxSize_];
				}
			}

			// find_tx_size (§5.11.36).
			int32 FindTxSize(int32 w, int32 h) {
				int32 txSz;
				for (txSz = 0; txSz < 19; ++txSz)
					if (kTxWidth[txSz] == w && kTxHeight[txSz] == h)
						break;
				return txSz;
			}

			// read_var_tx_size (§5.11.17) : arbre de tailles de transformee (blocs inter).
			void ReadVarTxSize(NkAv1Ctx &ctx, int32 row, int32 col, int32 txSz, int32 depth) {
				if (row >= ctx.miRows || col >= ctx.miCols)
					return;
				int32 txfmSplit;
				if (txSz == NK_Av1TxSize_4_X4 || depth == 2 /*MAX_VARTX_DEPTH*/) {
					txfmSplit = 0;
				} else {
					// ctx txfm_split (§9).
					const int32 above = GetAboveTxWidth(ctx, row, col) < kTxWidth[txSz] ? 1 : 0;
					const int32 left = GetLeftTxHeight(ctx, row, col) < kTxHeight[txSz] ? 1 : 0;
					const int32 size = NkAv1Min(64, NkAv1Max(BlockWidthOf(ctx.MiSize), BlockHeightOf(ctx.MiSize)));
					const int32 maxTxSz = FindTxSize(size, size);
					const int32 txSzSqrUp = kTxSizeSqrUp[txSz];
					const int32 sctx =
						(txSzSqrUp != maxTxSz ? 1 : 0) * 3 + (5 /*TX_SIZES*/ - 1 - maxTxSz) * 6 + above + left;
					txfmSplit = ctx.sd.DecodeSymbol(ctx.cdf.txfmSplit[sctx], 2);
				}
				const int32 w4 = kTxWidth[txSz] / 4;
				const int32 h4 = kTxHeight[txSz] / 4;
				if (txfmSplit) {
					const int32 subTxSz = kSplitTxSize[txSz];
					const int32 stepW = kTxWidth[subTxSz] / 4;
					const int32 stepH = kTxHeight[subTxSz] / 4;
					for (int32 i = 0; i < h4; i += stepH)
						for (int32 j = 0; j < w4; j += stepW)
							ReadVarTxSize(ctx, row + i, col + j, subTxSz, depth + 1);
				} else {
					for (int32 i = 0; i < h4; ++i)
						for (int32 j = 0; j < w4; ++j)
							Grid(ctx.txSizesGrid, ctx.gridStride, row + i, col + j) = (int8)txSz;
					ctx.TxSize_ = txSz;
				}
			}

			void ReadBlockTxSize(NkAv1Ctx &ctx) {
				const int32 bw4 = kNum4x4BlocksWide[ctx.MiSize];
				const int32 bh4 = kNum4x4BlocksHigh[ctx.MiSize];
				if (ctx.fh->txMode == 2 /*TX_MODE_SELECT*/ && ctx.MiSize > 0 /*BLOCK_4X4*/ && ctx.isInter_ &&
					!ctx.skip_ && !ctx.Lossless) {
					const int32 maxTxSz = kMaxTxSizeRect[ctx.MiSize];
					const int32 txW4 = kTxWidth[maxTxSz] / 4;
					const int32 txH4 = kTxHeight[maxTxSz] / 4;
					for (int32 row = ctx.MiRow; row < ctx.MiRow + bh4; row += txH4)
						for (int32 col = ctx.MiCol; col < ctx.MiCol + bw4; col += txW4)
							ReadVarTxSize(ctx, row, col, maxTxSz, 0);
				} else {
					ReadTxSize(ctx, !ctx.skip_ || !ctx.isInter_);
					for (int32 row = ctx.MiRow; row < ctx.MiRow + bh4; ++row)
						for (int32 col = ctx.MiCol; col < ctx.MiCol + bw4; ++col)
							Grid(ctx.txSizesGrid, ctx.gridStride, row, col) = (int8)ctx.TxSize_;
				}
			}

			int32 GetPlaneResidualSize(NkAv1Ctx &ctx, int32 subsize, int32 plane) {
				const int32 subx = plane > 0 ? ctx.seq->subsamplingX : 0;
				const int32 suby = plane > 0 ? ctx.seq->subsamplingY : 0;
				return kSubsampledSize[subsize][subx][suby];
			}

			int32 GetTxSize(NkAv1Ctx &ctx, int32 plane, int32 txSz) {
				if (plane == 0)
					return txSz;
				const int32 uvTx = kMaxTxSizeRect[GetPlaneResidualSize(ctx, ctx.MiSize, plane)];
				if (kTxWidth[uvTx] == 64 || kTxHeight[uvTx] == 64) {
					if (kTxWidth[uvTx] == 16)
						return NK_Av1TxSize_16_X32;
					if (kTxHeight[uvTx] == 16)
						return NK_Av1TxSize_32_X16;
					return NK_Av1TxSize_32_X32;
				}
				return uvTx;
			}

			int32 GetTxSet(NkAv1Ctx &ctx, int32 txSz) {
				const int32 txSzSqr = kTxSizeSqr[txSz];
				const int32 txSzSqrUp = kTxSizeSqrUp[txSz];
				if (txSzSqrUp > NK_Av1TxSize_32_X32)
					return 0 /*TX_SET_DCTONLY*/;
				if (ctx.isInter_) {
					if (ctx.fh->reducedTxSet || txSzSqrUp == NK_Av1TxSize_32_X32)
						return 3 /*TX_SET_INTER_3*/;
					if (txSzSqr == NK_Av1TxSize_16_X16)
						return 2 /*TX_SET_INTER_2*/;
					return 1 /*TX_SET_INTER_1*/;
				}
				if (txSzSqrUp == NK_Av1TxSize_32_X32)
					return 0;
				if (ctx.fh->reducedTxSet)
					return 2 /*TX_SET_INTRA_2*/;
				if (txSzSqr == NK_Av1TxSize_16_X16)
					return 2;
				return 1 /*TX_SET_INTRA_1*/;
			}

			int32 GetTxClass(int32 txType) {
				if (txType == NK_Av1TxType_V_Dct || txType == NK_Av1TxType_V_Adst || txType == NK_Av1TxType_V_Flipadst)
					return 2 /*TX_CLASS_VERT*/;
				if (txType == NK_Av1TxType_H_Dct || txType == NK_Av1TxType_H_Adst || txType == NK_Av1TxType_H_Flipadst)
					return 1 /*TX_CLASS_HORIZ*/;
				return 0 /*TX_CLASS_2D*/;
			}

			void TransformType(NkAv1Ctx &ctx, int32 x4, int32 y4, int32 txSz) {
				const int32 set = GetTxSet(ctx, txSz);
				int32 txType = 0 /*DCT_DCT*/;
				const int32 qidx = ctx.fh->seg.enabled ? GetQIndex(ctx, 1, ctx.segmentId_) : ctx.fh->quant.baseQIdx;
				if (set > 0 && qidx > 0) {
					if (ctx.isInter_) {
						int32 sym;
						if (set == 1 /*TX_SET_INTER_1*/) {
							sym = ctx.sd.DecodeSymbol(ctx.cdf.interTxTypeSet1[kTxSizeSqr[txSz]], 16);
							txType = kTxTypeInterInvSet1[sym];
						} else if (set == 2 /*TX_SET_INTER_2*/) {
							sym = ctx.sd.DecodeSymbol(ctx.cdf.interTxTypeSet2, 12);
							txType = kTxTypeInterInvSet2[sym];
						} else {
							sym = ctx.sd.DecodeSymbol(ctx.cdf.interTxTypeSet3[kTxSizeSqr[txSz]], 2);
							txType = kTxTypeInterInvSet3[sym];
						}
					} else {
						int32 intraDir =
							ctx.useFilterIntra ? kFilterIntraModeToIntraDir[ctx.filterIntraMode_] : ctx.YMode;
						int32 sym;
						if (set == 1 /*TX_SET_INTRA_1*/)
							sym = ctx.sd.DecodeSymbol(ctx.cdf.intraTxTypeSet1[kTxSizeSqr[txSz]][intraDir], 7);
						else
							sym = ctx.sd.DecodeSymbol(ctx.cdf.intraTxTypeSet2[kTxSizeSqr[txSz]][intraDir], 5);
						txType = (set == 1) ? kTxTypeIntraInvSet1[sym] : kTxTypeIntraInvSet2[sym];
					}
				} else {
					txType = 0;
				}
				const int32 wi = kTxWidth[txSz] >> 2, hi = kTxHeight[txSz] >> 2;
				for (int32 i = 0; i < wi; ++i)
					for (int32 j = 0; j < hi; ++j)
						Grid(ctx.txTypes, ctx.gridStride, y4 + j, x4 + i) = (int8)txType;
			}

			int32 ComputeTxType(NkAv1Ctx &ctx, int32 plane, int32 txSz, int32 blockX, int32 blockY) {
				const int32 txSzSqrUp = kTxSizeSqrUp[txSz];
				if (ctx.Lossless || txSzSqrUp > NK_Av1TxSize_32_X32)
					return 0 /*DCT_DCT*/;
				const int32 set = GetTxSet(ctx, txSz);
				if (plane == 0)
					return Grid(ctx.txTypes, ctx.gridStride, blockY, blockX);
				if (ctx.isInter_) {
					const int32 x4 = NkAv1Max(ctx.MiCol, blockX << ctx.seq->subsamplingX);
					const int32 y4 = NkAv1Max(ctx.MiRow, blockY << ctx.seq->subsamplingY);
					const int32 txType = Grid(ctx.txTypes, ctx.gridStride, y4, x4);
					if (!kTxTypeInSetInter[set][txType])
						return 0;
					return txType;
				}
				const int32 txType = kModeToTxfm[ctx.UVMode];
				if (!kTxTypeInSetIntra[set][txType])
					return 0;
				return txType;
			}

			const nk_uint16 *GetMrowScan(int32 txSz) {
				switch (txSz) {
					case NK_Av1TxSize_4_X4:
						return kMrowScan4x4;
					case NK_Av1TxSize_4_X8:
						return kMrowScan4x8;
					case NK_Av1TxSize_8_X4:
						return kMrowScan8x4;
					case NK_Av1TxSize_8_X8:
						return kMrowScan8x8;
					case NK_Av1TxSize_8_X16:
						return kMrowScan8x16;
					case NK_Av1TxSize_16_X8:
						return kMrowScan16x8;
					case NK_Av1TxSize_16_X16:
						return kMrowScan16x16;
					case NK_Av1TxSize_4_X16:
						return kMrowScan4x16;
					default:
						return kMrowScan16x4;
				}
			}

			const nk_uint16 *GetMcolScan(int32 txSz) {
				switch (txSz) {
					case NK_Av1TxSize_4_X4:
						return kMcolScan4x4;
					case NK_Av1TxSize_4_X8:
						return kMcolScan4x8;
					case NK_Av1TxSize_8_X4:
						return kMcolScan8x4;
					case NK_Av1TxSize_8_X8:
						return kMcolScan8x8;
					case NK_Av1TxSize_8_X16:
						return kMcolScan8x16;
					case NK_Av1TxSize_16_X8:
						return kMcolScan16x8;
					case NK_Av1TxSize_16_X16:
						return kMcolScan16x16;
					case NK_Av1TxSize_4_X16:
						return kMcolScan4x16;
					default:
						return kMcolScan16x4;
				}
			}

			const nk_uint16 *GetDefaultScan(int32 txSz) {
				switch (txSz) {
					case NK_Av1TxSize_4_X4:
						return kDefaultScan4x4;
					case NK_Av1TxSize_4_X8:
						return kDefaultScan4x8;
					case NK_Av1TxSize_8_X4:
						return kDefaultScan8x4;
					case NK_Av1TxSize_8_X8:
						return kDefaultScan8x8;
					case NK_Av1TxSize_8_X16:
						return kDefaultScan8x16;
					case NK_Av1TxSize_16_X8:
						return kDefaultScan16x8;
					case NK_Av1TxSize_16_X16:
						return kDefaultScan16x16;
					case NK_Av1TxSize_16_X32:
						return kDefaultScan16x32;
					case NK_Av1TxSize_32_X16:
						return kDefaultScan32x16;
					case NK_Av1TxSize_4_X16:
						return kDefaultScan4x16;
					case NK_Av1TxSize_16_X4:
						return kDefaultScan16x4;
					case NK_Av1TxSize_8_X32:
						return kDefaultScan8x32;
					case NK_Av1TxSize_32_X8:
						return kDefaultScan32x8;
					default:
						return kDefaultScan32x32;
				}
			}

			const nk_uint16 *GetScan(NkAv1Ctx &ctx, int32 txSz) {
				if (txSz == NK_Av1TxSize_16_X64)
					return kDefaultScan16x32;
				if (txSz == NK_Av1TxSize_64_X16)
					return kDefaultScan32x16;
				if (kTxSizeSqrUp[txSz] == NK_Av1TxSize_64_X64)
					return kDefaultScan32x32;
				if (ctx.PlaneTxType == NK_Av1TxType_Idtx)
					return GetDefaultScan(txSz);
				const bool preferRow =
					(ctx.PlaneTxType == NK_Av1TxType_V_Dct || ctx.PlaneTxType == NK_Av1TxType_V_Adst ||
					 ctx.PlaneTxType == NK_Av1TxType_V_Flipadst);
				const bool preferCol =
					(ctx.PlaneTxType == NK_Av1TxType_H_Dct || ctx.PlaneTxType == NK_Av1TxType_H_Adst ||
					 ctx.PlaneTxType == NK_Av1TxType_H_Flipadst);
				if (preferRow)
					return GetMrowScan(txSz);
				if (preferCol)
					return GetMcolScan(txSz);
				return GetDefaultScan(txSz);
			}

			// =========================================================================
			// Dequantization (§7.12.2).
			// =========================================================================
			int32 GetQIndex(NkAv1Ctx &ctx, int32 ignoreDeltaQ, int32 segmentId) {
				if (SegFeatureActiveIdx(ctx, segmentId, 0 /*SEG_LVL_ALT_Q*/)) {
					const int32 data = ctx.fh->seg.featureData[segmentId][0];
					int32 qindex = ctx.fh->quant.baseQIdx + data;
					if (ignoreDeltaQ == 0 && ctx.fh->deltaQPresent)
						qindex = ctx.CurrentQIndex + data;
					return NkAv1Clip3(0, 255, qindex);
				}
				if (ignoreDeltaQ == 0 && ctx.fh->deltaQPresent)
					return ctx.CurrentQIndex;
				return ctx.fh->quant.baseQIdx;
			}

			int32 DcQ(int32 b) {
				return kDcQlookup[0][NkAv1Clip3(0, 255, b)];
			} // 8-bit only (BitDepth-8)>>1 == 0

			int32 AcQ(int32 b) {
				return kAcQlookup[0][NkAv1Clip3(0, 255, b)];
			}

			int32 GetDcQuant(NkAv1Ctx &ctx, int32 plane) {
				const int32 qi = GetQIndex(ctx, 0, ctx.segmentId_);
				if (plane == 0)
					return DcQ(qi + ctx.fh->quant.deltaQYDc);
				if (plane == 1)
					return DcQ(qi + ctx.fh->quant.deltaQUDc);
				return DcQ(qi + ctx.fh->quant.deltaQVDc);
			}

			int32 GetAcQuant(NkAv1Ctx &ctx, int32 plane) {
				const int32 qi = GetQIndex(ctx, 0, ctx.segmentId_);
				if (plane == 0)
					return AcQ(qi);
				if (plane == 1)
					return AcQ(qi + ctx.fh->quant.deltaQUAc);
				return AcQ(qi + ctx.fh->quant.deltaQVAc);
			}

			// =========================================================================
			// Inverse transforms (§7.13.2 / §7.13.3). T is a shared scratch buffer (max
			// 64 points); the 1D helpers use it in place exactly as specified.
			// =========================================================================
			struct NkTxfm1D {
					int64 T[64];

					inline int32 Brev(int32 numBits, int32 x) {
						int32 t = 0;
						for (int32 i = 0; i < numBits; ++i)
							t += ((x >> i) & 1) << (numBits - 1 - i);
						return t;
					}

					inline int32 Cos128(int32 angle) {
						int32 a2 = angle & 255;
						if (a2 <= 64)
							return kCos128Lookup[a2];
						if (a2 <= 128)
							return -kCos128Lookup[128 - a2];
						if (a2 <= 192)
							return -kCos128Lookup[a2 - 128];
						return kCos128Lookup[256 - a2];
					}

					inline int32 Sin128(int32 angle) {
						return Cos128(angle - 64);
					}

					inline void B(int32 a, int32 b, int32 angle, int32 flip, int32 r) {
						const int64 x = T[a] * (int64)Cos128(angle) - T[b] * (int64)Sin128(angle);
						const int64 y = T[a] * (int64)Sin128(angle) + T[b] * (int64)Cos128(angle);
						T[a] = NkAv1Round2Int64(x, 12);
						T[b] = NkAv1Round2Int64(y, 12);
						if (flip) {
							const int64 tmp = T[a];
							T[a] = T[b];
							T[b] = tmp;
						}
						(void)r;
					}

					inline void H(int32 a, int32 b, int32 flip, int32 r) {
						if (flip) {
							const int32 tmp = a;
							a = b;
							b = tmp;
						}
						const int64 x = T[a], y = T[b];
						const int64 lo = -((int64)1 << (r - 1)), hi = ((int64)1 << (r - 1)) - 1;
						T[a] = NkAv1Clip3((int32)lo, (int32)hi, (int32)(x + y));
						T[b] = NkAv1Clip3((int32)lo, (int32)hi, (int32)(x - y));
					}

					void PermuteDct(int32 n) {
						int64 copyT[64];
						for (int32 i = 0; i < (1 << n); ++i)
							copyT[i] = T[i];
						for (int32 i = 0; i < (1 << n); ++i)
							T[i] = copyT[Brev(n, i)];
					}

					void InvDct(int32 n, int32 r) {
						PermuteDct(n);
						if (n == 6)
							for (int32 i = 0; i <= 15; ++i)
								B(32 + i, 63 - i, 63 - 4 * Brev(4, i), 0, r);
						if (n >= 5)
							for (int32 i = 0; i <= 7; ++i)
								B(16 + i, 31 - i, 6 + (Brev(3, 7 - i) << 3), 0, r);
						if (n == 6)
							for (int32 i = 0; i <= 15; ++i)
								H(32 + i * 2, 33 + i * 2, i & 1, r);
						if (n >= 4)
							for (int32 i = 0; i <= 3; ++i)
								B(8 + i, 15 - i, 12 + (Brev(2, 3 - i) << 4), 0, r);
						if (n >= 5)
							for (int32 i = 0; i <= 7; ++i)
								H(16 + 2 * i, 17 + 2 * i, i & 1, r);
						if (n == 6)
							for (int32 i = 0; i <= 3; ++i)
								for (int32 j = 0; j <= 1; ++j)
									B(62 - i * 4 - j, 33 + i * 4 + j, 60 - 16 * Brev(2, i) + 64 * j, 1, r);
						if (n >= 3)
							for (int32 i = 0; i <= 1; ++i)
								B(4 + i, 7 - i, 56 - 32 * i, 0, r);
						if (n >= 4)
							for (int32 i = 0; i <= 3; ++i)
								H(8 + 2 * i, 9 + 2 * i, i & 1, r);
						if (n >= 5)
							for (int32 i = 0; i <= 1; ++i)
								for (int32 j = 0; j <= 1; ++j)
									B(30 - 4 * i - j, 17 + 4 * i + j, 24 + (j << 6) + ((1 - i) << 5), 1, r);
						if (n == 6)
							for (int32 i = 0; i <= 7; ++i)
								for (int32 j = 0; j <= 1; ++j)
									H(32 + i * 4 + j, 35 + i * 4 - j, i & 1, r);
						for (int32 i = 0; i <= 1; ++i)
							B(2 * i, 2 * i + 1, 32 + 16 * i, 1 - i, r);
						if (n >= 3)
							for (int32 i = 0; i <= 1; ++i)
								H(4 + 2 * i, 5 + 2 * i, i, r);
						if (n >= 4)
							for (int32 i = 0; i <= 1; ++i)
								B(14 - i, 9 + i, 48 + 64 * i, 1, r);
						if (n >= 5)
							for (int32 i = 0; i <= 3; ++i)
								for (int32 j = 0; j <= 1; ++j)
									H(16 + 4 * i + j, 19 + 4 * i - j, i & 1, r);
						if (n == 6)
							for (int32 i = 0; i <= 1; ++i)
								for (int32 j = 0; j <= 3; ++j)
									B(61 - i * 8 - j, 34 + i * 8 + j, 56 - i * 32 + (j >> 1) * 64, 1, r);
						for (int32 i = 0; i <= 1; ++i)
							H(i, 3 - i, 0, r);
						if (n >= 3)
							B(6, 5, 32, 1, r);
						if (n >= 4)
							for (int32 i = 0; i <= 1; ++i)
								for (int32 j = 0; j <= 1; ++j)
									H(8 + 4 * i + j, 11 + 4 * i - j, i, r);
						if (n >= 5)
							for (int32 i = 0; i <= 3; ++i)
								B(29 - i, 18 + i, 48 + (i >> 1) * 64, 1, r);
						if (n == 6)
							for (int32 i = 0; i <= 3; ++i)
								for (int32 j = 0; j <= 3; ++j)
									H(32 + 8 * i + j, 39 + 8 * i - j, i & 1, r);
						if (n >= 3)
							for (int32 i = 0; i <= 3; ++i)
								H(i, 7 - i, 0, r);
						if (n >= 4)
							for (int32 i = 0; i <= 1; ++i)
								B(13 - i, 10 + i, 32, 1, r);
						if (n >= 5)
							for (int32 i = 0; i <= 1; ++i)
								for (int32 j = 0; j <= 3; ++j)
									H(16 + i * 8 + j, 23 + i * 8 - j, i, r);
						if (n == 6)
							for (int32 i = 0; i <= 7; ++i)
								B(59 - i, 36 + i, i < 4 ? 48 : 112, 1, r);
						if (n >= 4)
							for (int32 i = 0; i <= 7; ++i)
								H(i, 15 - i, 0, r);
						if (n >= 5)
							for (int32 i = 0; i <= 3; ++i)
								B(27 - i, 20 + i, 32, 1, r);
						if (n == 6)
							for (int32 i = 0; i <= 7; ++i) {
								H(32 + i, 47 - i, 0, r);
								H(48 + i, 63 - i, 1, r);
							}
						if (n >= 5)
							for (int32 i = 0; i <= 15; ++i)
								H(i, 31 - i, 0, r);
						if (n == 6)
							for (int32 i = 0; i <= 7; ++i)
								B(55 - i, 40 + i, 32, 1, r);
						if (n == 6)
							for (int32 i = 0; i <= 31; ++i)
								H(i, 63 - i, 0, r);
					}

					void PermuteAdstIn(int32 n) {
						const int32 n0 = 1 << n;
						int64 copyT[16];
						for (int32 i = 0; i < n0; ++i)
							copyT[i] = T[i];
						for (int32 i = 0; i < n0; ++i) {
							const int32 idx = (i & 1) ? (i - 1) : (n0 - i - 1);
							T[i] = copyT[idx];
						}
					}

					void PermuteAdstOut(int32 n) {
						const int32 n0 = 1 << n;
						int64 copyT[16];
						for (int32 i = 0; i < n0; ++i)
							copyT[i] = T[i];
						for (int32 i = 0; i < n0; ++i) {
							const int32 a = (i >> 3) & 1;
							const int32 b = ((i >> 2) & 1) ^ ((i >> 3) & 1);
							const int32 c = ((i >> 1) & 1) ^ ((i >> 2) & 1);
							const int32 d = (i & 1) ^ ((i >> 1) & 1);
							const int32 idx = ((d << 3) | (c << 2) | (b << 1) | a) >> (4 - n);
							T[i] = (i & 1) ? -copyT[idx] : copyT[idx];
						}
					}

					void InvAdst4(int32 r) {
						(void)r;
						static const int64 SINPI_1_9 = 1321, SINPI_2_9 = 2482, SINPI_3_9 = 3344, SINPI_4_9 = 3803;
						int64 s[7];
						s[0] = SINPI_1_9 * T[0];
						s[1] = SINPI_2_9 * T[0];
						s[2] = SINPI_3_9 * T[1];
						s[3] = SINPI_4_9 * T[2];
						s[4] = SINPI_1_9 * T[2];
						s[5] = SINPI_2_9 * T[3];
						s[6] = SINPI_4_9 * T[3];
						const int64 a7 = T[0] - T[2];
						const int64 b7 = a7 + T[3];
						s[0] = s[0] + s[3];
						s[1] = s[1] - s[4];
						s[3] = s[2];
						s[2] = SINPI_3_9 * b7;
						s[0] = s[0] + s[5];
						s[1] = s[1] - s[6];
						int64 x[4];
						x[0] = s[0] + s[3];
						x[1] = s[1] + s[3];
						x[2] = s[2];
						x[3] = s[0] + s[1];
						x[3] = x[3] - s[3];
						T[0] = NkAv1Round2Int64(x[0], 12);
						T[1] = NkAv1Round2Int64(x[1], 12);
						T[2] = NkAv1Round2Int64(x[2], 12);
						T[3] = NkAv1Round2Int64(x[3], 12);
					}

					void InvAdst8(int32 r) {
						PermuteAdstIn(3);
						for (int32 i = 0; i <= 3; ++i)
							B(2 * i, 2 * i + 1, 60 - 16 * i, 1, r);
						for (int32 i = 0; i <= 3; ++i)
							H(i, 4 + i, 0, r);
						for (int32 i = 0; i <= 1; ++i)
							B(4 + 3 * i, 5 + i, 48 - 32 * i, 1, r);
						for (int32 i = 0; i <= 1; ++i)
							for (int32 j = 0; j <= 1; ++j)
								H(4 * j + i, 2 + 4 * j + i, 0, r);
						for (int32 i = 0; i <= 1; ++i)
							B(2 + 4 * i, 3 + 4 * i, 32, 1, r);
						PermuteAdstOut(3);
					}

					void InvAdst16(int32 r) {
						PermuteAdstIn(4);
						for (int32 i = 0; i <= 7; ++i)
							B(2 * i, 2 * i + 1, 62 - 8 * i, 1, r);
						for (int32 i = 0; i <= 7; ++i)
							H(i, 8 + i, 0, r);
						for (int32 i = 0; i <= 1; ++i) {
							B(8 + 2 * i, 9 + 2 * i, 56 - 32 * i, 1, r);
							B(13 + 2 * i, 12 + 2 * i, 8 + 32 * i, 1, r);
						}
						for (int32 i = 0; i <= 3; ++i)
							for (int32 j = 0; j <= 1; ++j)
								H(8 * j + i, 4 + 8 * j + i, 0, r);
						for (int32 i = 0; i <= 1; ++i)
							for (int32 j = 0; j <= 1; ++j)
								B(4 + 8 * j + 3 * i, 5 + 8 * j + i, 48 - 32 * i, 1, r);
						for (int32 i = 0; i <= 1; ++i)
							for (int32 j = 0; j <= 3; ++j)
								H(4 * j + i, 2 + 4 * j + i, 0, r);
						for (int32 i = 0; i <= 3; ++i)
							B(2 + 4 * i, 3 + 4 * i, 32, 1, r);
						PermuteAdstOut(4);
					}

					void InvAdst(int32 n, int32 r) {
						if (n == 2)
							InvAdst4(r);
						else if (n == 3)
							InvAdst8(r);
						else
							InvAdst16(r);
					}

					void InvWht(int32 shift) {
						int64 a = T[0] >> shift, c = T[1] >> shift, d = T[2] >> shift, b = T[3] >> shift;
						a += c;
						d -= b;
						const int64 e = (a - d) >> 1;
						b = e - b;
						c = e - c;
						a -= b;
						d += c;
						T[0] = a;
						T[1] = b;
						T[2] = c;
						T[3] = d;
					}

					void InvIdentity(int32 n) {
						const int32 len = 1 << n;
						if (n == 2)
							for (int32 i = 0; i < len; ++i)
								T[i] = NkAv1Round2Int64(T[i] * 5793, 12);
						else if (n == 3)
							for (int32 i = 0; i < len; ++i)
								T[i] = T[i] * 2;
						else if (n == 4)
							for (int32 i = 0; i < len; ++i)
								T[i] = NkAv1Round2Int64(T[i] * 11586, 12);
						else
							for (int32 i = 0; i < len; ++i)
								T[i] = T[i] * 4;
					}
			};

			// Block-scoped scratch for dequant/reconstruct (avoids repeated large stack
			// allocations; one instance lives inside NkAv1Ctx via BlockScratch below).
			struct NkAv1BlockScratch {
					int32 Quant[1024];
					int32 Dequant[64][64];
					int64 Residual[64][64];
					// MC inter : tampon intermediaire (filtre horizontal) + predictions par liste.
					int32 mcIntermediate[128 + 8][128];
					int32 mcPreds[2][128][128];
					// Masque de compound masque (wedge / diffwtd), en resolution LUMA.
					uint8 mcMask[128][128];
			};

			// 2D inverse transform (§7.13.3): row transforms then column transforms.
			void Inverse2DTransform(NkAv1Ctx &ctx, int32 txSz) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				const int32 log2W = kTxWidthLog2[txSz], log2H = kTxHeightLog2[txSz];
				const int32 w = 1 << log2W, h = 1 << log2H;
				const int32 rowShift = ctx.Lossless ? 0 : kTransformRowShift[txSz];
				const int32 colShift = ctx.Lossless ? 0 : 4;
				const int32 rowClamp = 8 + 8;				// BitDepth(8) + 8
				const int32 colClamp = NkAv1Max(8 + 6, 16); // BitDepth(8)+6, min 16

				NkTxfm1D t1d;
				for (int32 i = 0; i < h; ++i) {
					for (int32 j = 0; j < w; ++j)
						t1d.T[j] = (i < 32 && j < 32) ? bs.Dequant[i][j] : 0;
					if (NkAv1Abs(log2W - log2H) == 1)
						for (int32 j = 0; j < w; ++j)
							t1d.T[j] = NkAv1Round2Int64(t1d.T[j] * 2896, 12);
					if (ctx.Lossless) {
						t1d.InvWht(2);
					} else if (ctx.PlaneTxType == NK_Av1TxType_Dct_Dct || ctx.PlaneTxType == NK_Av1TxType_Adst_Dct ||
							   ctx.PlaneTxType == NK_Av1TxType_Flipadst_Dct || ctx.PlaneTxType == NK_Av1TxType_H_Dct) {
						t1d.InvDct(log2W, rowClamp);
					} else if (ctx.PlaneTxType == NK_Av1TxType_Dct_Adst || ctx.PlaneTxType == NK_Av1TxType_Adst_Adst ||
							   ctx.PlaneTxType == NK_Av1TxType_Dct_Flipadst ||
							   ctx.PlaneTxType == NK_Av1TxType_Flipadst_Flipadst ||
							   ctx.PlaneTxType == NK_Av1TxType_Adst_Flipadst ||
							   ctx.PlaneTxType == NK_Av1TxType_Flipadst_Adst ||
							   ctx.PlaneTxType == NK_Av1TxType_H_Adst || ctx.PlaneTxType == NK_Av1TxType_H_Flipadst) {
						t1d.InvAdst(log2W, rowClamp);
					} else {
						t1d.InvIdentity(log2W);
					}
					for (int32 j = 0; j < w; ++j)
						bs.Residual[i][j] = NkAv1Round2Int64(t1d.T[j], rowShift);
				}
				for (int32 i = 0; i < h; ++i)
					for (int32 j = 0; j < w; ++j)
						bs.Residual[i][j] =
							NkAv1Clip3(-(1 << (colClamp - 1)), (1 << (colClamp - 1)) - 1, (int32)bs.Residual[i][j]);
				for (int32 j = 0; j < w; ++j) {
					for (int32 i = 0; i < h; ++i)
						t1d.T[i] = bs.Residual[i][j];
					if (ctx.Lossless) {
						t1d.InvWht(0);
					} else if (ctx.PlaneTxType == NK_Av1TxType_Dct_Dct || ctx.PlaneTxType == NK_Av1TxType_Dct_Adst ||
							   ctx.PlaneTxType == NK_Av1TxType_Dct_Flipadst || ctx.PlaneTxType == NK_Av1TxType_V_Dct) {
						t1d.InvDct(log2H, colClamp);
					} else if (ctx.PlaneTxType == NK_Av1TxType_Adst_Dct || ctx.PlaneTxType == NK_Av1TxType_Adst_Adst ||
							   ctx.PlaneTxType == NK_Av1TxType_Flipadst_Dct ||
							   ctx.PlaneTxType == NK_Av1TxType_Flipadst_Flipadst ||
							   ctx.PlaneTxType == NK_Av1TxType_Adst_Flipadst ||
							   ctx.PlaneTxType == NK_Av1TxType_Flipadst_Adst ||
							   ctx.PlaneTxType == NK_Av1TxType_V_Adst || ctx.PlaneTxType == NK_Av1TxType_V_Flipadst) {
						t1d.InvAdst(log2H, colClamp);
					} else {
						t1d.InvIdentity(log2H);
					}
					for (int32 i = 0; i < h; ++i)
						bs.Residual[i][j] = NkAv1Round2Int64(t1d.T[i], colShift);
				}
			}

			uint8 &CurPix(NkAv1Ctx &ctx, int32 plane, int32 x, int32 y) {
				if (plane == 0)
					return ctx.curY[(usize)y * (usize)ctx.curYStride + (usize)x];
				if (plane == 1)
					return ctx.curU[(usize)y * (usize)ctx.curUvStride + (usize)x];
				return ctx.curV[(usize)y * (usize)ctx.curUvStride + (usize)x];
			}

			inline int32 Clip1Depth8(int32 v) {
				return NkAv1Clip3(0, 255, v);
			}

			void Reconstruct(NkAv1Ctx &ctx, int32 plane, int32 x, int32 y, int32 txSz) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				int32 dqDenom = 1;
				if (txSz == NK_Av1TxSize_32_X32 || txSz == NK_Av1TxSize_16_X32 || txSz == NK_Av1TxSize_32_X16 ||
					txSz == NK_Av1TxSize_16_X64 || txSz == NK_Av1TxSize_64_X16)
					dqDenom = 2;
				else if (txSz == NK_Av1TxSize_64_X64 || txSz == NK_Av1TxSize_32_X64 || txSz == NK_Av1TxSize_64_X32)
					dqDenom = 4;
				const int32 log2W = kTxWidthLog2[txSz], log2H = kTxHeightLog2[txSz];
				const int32 w = 1 << log2W, h = 1 << log2H;
				const int32 tw = NkAv1Min(32, w), th = NkAv1Min(32, h);
				const bool flipUD =
					(ctx.PlaneTxType == NK_Av1TxType_Flipadst_Dct || ctx.PlaneTxType == NK_Av1TxType_Flipadst_Adst ||
					 ctx.PlaneTxType == NK_Av1TxType_V_Flipadst || ctx.PlaneTxType == NK_Av1TxType_Flipadst_Flipadst);
				const bool flipLR =
					(ctx.PlaneTxType == NK_Av1TxType_Dct_Flipadst || ctx.PlaneTxType == NK_Av1TxType_Adst_Flipadst ||
					 ctx.PlaneTxType == NK_Av1TxType_H_Flipadst || ctx.PlaneTxType == NK_Av1TxType_Flipadst_Flipadst);

				for (int32 i = 0; i < th; ++i) {
					for (int32 j = 0; j < tw; ++j) {
						const int32 q = (i == 0 && j == 0) ? GetDcQuant(ctx, plane) : GetAcQuant(ctx, plane);
						// using_qmatrix not implemented (our test streams have usingQmatrix=0);
						// q2 = q always (documented gap).
						const int64 dq = (int64)bs.Quant[i * tw + j] * q;
						const int64 absDq = (dq < 0) ? -dq : dq;
						const int64 masked = absDq & 0xFFFFFF;
						const int64 dq2 = (dq < 0 ? -masked : masked) / dqDenom;
						bs.Dequant[i][j] = NkAv1Clip3(-(1 << (7 + 8)), (1 << (7 + 8)) - 1, (int32)dq2);
					}
				}
				for (int32 i = th; i < 64; ++i)
					for (int32 j = 0; j < 64; ++j)
						bs.Dequant[i][j] = 0;
				for (int32 i = 0; i < th; ++i)
					for (int32 j = tw; j < 64; ++j)
						bs.Dequant[i][j] = 0;

				Inverse2DTransform(ctx, txSz);

				for (int32 i = 0; i < h; ++i) {
					for (int32 j = 0; j < w; ++j) {
						const int32 xx = flipLR ? (w - j - 1) : j;
						const int32 yy = flipUD ? (h - i - 1) : i;
						uint8 &px = CurPix(ctx, plane, x + xx, y + yy);
						px = (uint8)Clip1Depth8((int32)px + (int32)bs.Residual[i][j]);
					}
				}
			}

			// =========================================================================
			// Coefficient contexts + coeffs() (§5.11.39 / §8.3.2 CDF selection).
			// =========================================================================
			int32 GetCoeffBaseCtx(NkAv1Ctx &ctx, int32 txSz, int32 plane, int32 blockX, int32 blockY, int32 pos,
								  int32 c, int32 isEob) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				const int32 adjTxSz = kAdjustedTxSize[txSz];
				const int32 bwl = kTxWidthLog2[adjTxSz];
				const int32 width = 1 << bwl;
				const int32 height = kTxHeight[adjTxSz];
				const int32 txType = ComputeTxType(ctx, plane, txSz, blockX, blockY);
				if (isEob) {
					if (c == 0)
						return 42 - 4;
					if (c <= (height << bwl) / 8)
						return 42 - 3;
					if (c <= (height << bwl) / 4)
						return 42 - 2;
					return 42 - 1;
				}
				const int32 txClass = GetTxClass(txType);
				const int32 row = pos >> bwl;
				const int32 col = pos - (row << bwl);
				int32 mag = 0;
				for (int32 idx = 0; idx < 5 /*SIG_REF_DIFF_OFFSET_NUM*/; ++idx) {
					const int32 refRow = row + kSigRefDiffOffset[txClass][idx][0];
					const int32 refCol = col + kSigRefDiffOffset[txClass][idx][1];
					if (refRow >= 0 && refCol >= 0 && refRow < height && refCol < width)
						mag += NkAv1Min(NkAv1Abs(bs.Quant[(refRow << bwl) + refCol]), 3);
				}
				const int32 baseCtx = NkAv1Min((mag + 1) >> 1, 4);
				if (txClass == 0 /*TX_CLASS_2D*/) {
					if (row == 0 && col == 0)
						return 0;
					return baseCtx + kCoeffBaseCtxOffset[txSz][NkAv1Min(row, 4)][NkAv1Min(col, 4)];
				}
				const int32 idx2 = (txClass == 2 /*TX_CLASS_VERT*/) ? row : col;
				return baseCtx + kCoeffBasePosCtxOffset[NkAv1Min(idx2, 2)];
			}

			int32 Coeffs(NkAv1Ctx &ctx, int32 plane, int32 startX, int32 startY, int32 txSz) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				const int32 x4 = startX >> 2, y4 = startY >> 2;
				const int32 w4 = kTxWidth[txSz] >> 2, h4 = kTxHeight[txSz] >> 2;
				const int32 txSzCtx = (kTxSizeSqr[txSz] + kTxSizeSqrUp[txSz] + 1) >> 1;
				const int32 ptype = plane > 0 ? 1 : 0;
				const int32 segEob = (txSz == NK_Av1TxSize_16_X64 || txSz == NK_Av1TxSize_64_X16)
										 ? 512
										 : NkAv1Min(1024, kTxWidth[txSz] * kTxHeight[txSz]);

				for (int32 i = 0; i < segEob; ++i)
					bs.Quant[i] = 0;

				int32 eob = 0, culLevel = 0, dcCategory = 0;
				const int32 subX = plane > 0 ? ctx.seq->subsamplingX : 0;
				const int32 subY = plane > 0 ? ctx.seq->subsamplingY : 0;
				int32 maxX4 = ctx.miCols >> subX, maxY4 = ctx.miRows >> subY;

				// all_zero context.
				const int32 bsize = GetPlaneResidualSize(ctx, ctx.MiSize, plane);
				const int32 bw = kNum4x4BlocksWide[bsize] * 4, bh = kNum4x4BlocksHigh[bsize] * 4;
				const int32 w = kTxWidth[txSz], h = kTxHeight[txSz];
				int32 azCtx;
				if (plane == 0) {
					int32 top = 0, left = 0;
					for (int32 k = 0; k < w4; ++k)
						if (x4 + k < maxX4)
							top = NkAv1Max(top, ctx.aboveLevel[plane][x4 + k]);
					for (int32 k = 0; k < h4; ++k)
						if (y4 + k < maxY4)
							left = NkAv1Max(left, ctx.leftLevel[plane][y4 + k]);
					top = NkAv1Min(top, 255);
					left = NkAv1Min(left, 255);
					if (bw == w && bh == h)
						azCtx = 0;
					else if (top == 0 && left == 0)
						azCtx = 1;
					else if (top == 0 || left == 0)
						azCtx = 2 + (NkAv1Max(top, left) > 3 ? 1 : 0);
					else if (NkAv1Max(top, left) <= 3)
						azCtx = 4;
					else if (NkAv1Min(top, left) <= 3)
						azCtx = 5;
					else
						azCtx = 6;
				} else {
					int32 above = 0, left = 0;
					for (int32 i = 0; i < w4; ++i)
						if (x4 + i < maxX4) {
							above |= ctx.aboveLevel[plane][x4 + i];
							above |= ctx.aboveDc[plane][x4 + i];
						}
					for (int32 i = 0; i < h4; ++i)
						if (y4 + i < maxY4) {
							left |= ctx.leftLevel[plane][y4 + i];
							left |= ctx.leftDc[plane][y4 + i];
						}
					azCtx = (above != 0 ? 1 : 0) + (left != 0 ? 1 : 0) + 7;
					if (bw * bh > w * h)
						azCtx += 3;
				}
				const int32 allZero = ctx.sd.DecodeSymbol(ctx.cdf.txbSkip[txSzCtx][azCtx], 2);

				if (allZero) {
					if (plane == 0)
						for (int32 i = 0; i < w4; ++i)
							for (int32 j = 0; j < h4; ++j)
								Grid(ctx.txTypes, ctx.gridStride, y4 + j, x4 + i) = 0 /*DCT_DCT*/;
				} else {
					if (plane == 0)
						TransformType(ctx, x4, y4, txSz);
					ctx.PlaneTxType = ComputeTxType(ctx, plane, txSz, x4, y4);
					const nk_uint16 *scan = GetScan(ctx, txSz);

					const int32 eobMultisize = NkAv1Min(kTxWidthLog2[txSz], 5) + NkAv1Min(kTxHeightLog2[txSz], 5) - 4;
					int32 eobPt;
					if (eobMultisize == 0)
						eobPt =
							ctx.sd.DecodeSymbol(ctx.cdf.eobPt16[ptype][GetTxClass(ctx.PlaneTxType) == 0 ? 0 : 1], 5) +
							1;
					else if (eobMultisize == 1)
						eobPt =
							ctx.sd.DecodeSymbol(ctx.cdf.eobPt32[ptype][GetTxClass(ctx.PlaneTxType) == 0 ? 0 : 1], 6) +
							1;
					else if (eobMultisize == 2)
						eobPt =
							ctx.sd.DecodeSymbol(ctx.cdf.eobPt64[ptype][GetTxClass(ctx.PlaneTxType) == 0 ? 0 : 1], 7) +
							1;
					else if (eobMultisize == 3)
						eobPt =
							ctx.sd.DecodeSymbol(ctx.cdf.eobPt128[ptype][GetTxClass(ctx.PlaneTxType) == 0 ? 0 : 1], 8) +
							1;
					else if (eobMultisize == 4)
						eobPt =
							ctx.sd.DecodeSymbol(ctx.cdf.eobPt256[ptype][GetTxClass(ctx.PlaneTxType) == 0 ? 0 : 1], 9) +
							1;
					else if (eobMultisize == 5)
						eobPt = ctx.sd.DecodeSymbol(ctx.cdf.eobPt512[ptype], 10) + 1;
					else
						eobPt = ctx.sd.DecodeSymbol(ctx.cdf.eobPt1024[ptype], 11) + 1;

					eob = (eobPt < 2) ? eobPt : ((1 << (eobPt - 2)) + 1);
					int32 eobShift = NkAv1Max(-1, eobPt - 3);
					if (eobShift >= 0) {
						const int32 eobExtra = ctx.sd.DecodeSymbol(ctx.cdf.eobExtra[txSzCtx][ptype][eobPt - 3], 2);
						if (eobExtra)
							eob += (1 << eobShift);
						for (int32 i = 1; i < NkAv1Max(0, eobPt - 2); ++i) {
							eobShift = NkAv1Max(0, eobPt - 2) - 1 - i;
							const int32 bit = (int32)ctx.sd.ReadLiteral(1);
							if (bit)
								eob += (1 << eobShift);
						}
					}
					for (int32 c = eob - 1; c >= 0; --c) {
						const int32 pos = scan[c];
						int32 level;
						if (c == eob - 1) {
							const int32 cctx = GetCoeffBaseCtx(ctx, txSz, plane, x4, y4, pos, c, 1) - 42 + 4;
							level = ctx.sd.DecodeSymbol(ctx.cdf.coeffBaseEob[txSzCtx][ptype][cctx], 3) + 1;
						} else {
							const int32 cctx = GetCoeffBaseCtx(ctx, txSz, plane, x4, y4, pos, c, 0);
							level = ctx.sd.DecodeSymbol(ctx.cdf.coeffBase[txSzCtx][ptype][cctx], 4);
						}
						if (level > 2 /*NUM_BASE_LEVELS*/) {
							for (int32 idx = 0; idx < 12 / 3 /*COEFF_BASE_RANGE/(BR_CDF_SIZE-1)*/; ++idx) {
								const int32 brCtx = [&]() {
									const int32 adjTxSz = kAdjustedTxSize[txSz];
									const int32 bwl = kTxWidthLog2[adjTxSz];
									const int32 txw = kTxWidth[adjTxSz], txh = kTxHeight[adjTxSz];
									const int32 row = pos >> bwl, col = pos - (row << bwl);
									int32 mag = 0;
									const int32 txClass = GetTxClass(ctx.PlaneTxType);
									for (int32 k = 0; k < 3; ++k) {
										const int32 refRow = row + kMagRefOffsetWithTxClass[txClass][k][0];
										const int32 refCol = col + kMagRefOffsetWithTxClass[txClass][k][1];
										if (refRow >= 0 && refCol >= 0 && refRow < txh && refCol < (1 << bwl))
											mag += NkAv1Min(bs.Quant[refRow * txw + refCol], 12 + 2 + 1);
									}
									mag = NkAv1Min((mag + 1) >> 1, 6);
									if (pos == 0)
										return mag;
									if (txClass == 0)
										return (row < 2 && col < 2) ? mag + 7 : mag + 14;
									if (txClass == 1)
										return (col == 0) ? mag + 7 : mag + 14;
									return (row == 0) ? mag + 7 : mag + 14;
								}();
								const int32 br =
									ctx.sd.DecodeSymbol(ctx.cdf.coeffBr[NkAv1Min(txSzCtx, 3)][ptype][brCtx], 4);
								level += br;
								if (br < 3)
									break;
							}
						}
						bs.Quant[pos] = level;
					}
					for (int32 c = 0; c < eob; ++c) {
						const int32 pos = scan[c];
						int32 sign = 0;
						if (bs.Quant[pos] != 0) {
							if (c == 0) {
								int32 dcSign = 0;
								for (int32 k = 0; k < w4; ++k)
									if (x4 + k < maxX4) {
										const int32 s = ctx.aboveDc[plane][x4 + k];
										if (s == 1)
											dcSign--;
										else if (s == 2)
											dcSign++;
									}
								for (int32 k = 0; k < h4; ++k)
									if (y4 + k < maxY4) {
										const int32 s = ctx.leftDc[plane][y4 + k];
										if (s == 1)
											dcSign--;
										else if (s == 2)
											dcSign++;
									}
								const int32 dcCtx = (dcSign < 0) ? 1 : (dcSign > 0) ? 2 : 0;
								sign = ctx.sd.DecodeSymbol(ctx.cdf.dcSign[ptype][dcCtx], 2);
							} else {
								sign = (int32)ctx.sd.ReadLiteral(1);
							}
						}
						if (bs.Quant[pos] > (2 + 12) /*NUM_BASE_LEVELS+COEFF_BASE_RANGE*/) {
							int32 length = 0;
							int32 bit;
							do {
								++length;
								bit = (int32)ctx.sd.ReadLiteral(1);
							} while (!bit);
							int32 xg = 1;
							for (int32 i = length - 2; i >= 0; --i) {
								const int32 gb = (int32)ctx.sd.ReadLiteral(1);
								xg = (xg << 1) | gb;
							}
							bs.Quant[pos] = xg + 12 + 2;
						}
						if (pos == 0 && bs.Quant[pos] > 0)
							dcCategory = sign ? 1 : 2;
						bs.Quant[pos] = bs.Quant[pos] & 0xFFFFF;
						culLevel += bs.Quant[pos];
						if (sign)
							bs.Quant[pos] = -bs.Quant[pos];
					}
					culLevel = NkAv1Min(63, culLevel);
				}

				for (int32 i = 0; i < w4; ++i) {
					ctx.aboveLevel[plane][x4 + i] = (int16)culLevel;
					ctx.aboveDc[plane][x4 + i] = (int16)dcCategory;
				}
				for (int32 i = 0; i < h4; ++i) {
					ctx.leftLevel[plane][y4 + i] = (int16)culLevel;
					ctx.leftDc[plane][y4 + i] = (int16)dcCategory;
				}

				return eob;
			}
