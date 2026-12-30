/**
 * @file NkAv1DecoderSyntax.inl
 * @brief Décodeur AV1 : syntaxe des blocs (decode_partition et decode_block, §5.11.4), informations de mode,
 *        segments, CDEF, images de référence et lecture des vecteurs de mouvement.
 * @note Morceau de NkAv1Decoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// =========================================================================
			// decode_partition / decode_block (§5.11.4)
			// =========================================================================
			void DecodePartition(NkAv1Ctx &ctx, int32 r, int32 c, int32 bSize) {
				if (!ctx.ok)
					return; // erreur/refus en amont : ne pas continuer (le 1er motif prime)
				if (r >= ctx.miRows || c >= ctx.miCols)
					return;
				const bool availU = IsInside(ctx, r - 1, c);
				const bool availL = IsInside(ctx, r, c - 1);
				const int32 num4x4 = kNum4x4BlocksWide[bSize];
				const int32 half4x4 = num4x4 >> 1;
				const int32 quarter4x4 = half4x4 >> 1;
				const bool hasRows = (r + half4x4) < ctx.miRows;
				const bool hasCols = (c + half4x4) < ctx.miCols;
				int32 partition;

				// ctx derivation shared by partition / split_or_horz / split_or_vert.
				const int32 bsl = kMiWidthLog2[bSize];
				const int32 above =
					(availU && (kMiWidthLog2[(int32)Grid(ctx.miSizes, ctx.gridStride, r - 1, c)] < bsl)) ? 1 : 0;
				const int32 left =
					(availL && (kMiHeightLog2[(int32)Grid(ctx.miSizes, ctx.gridStride, r, c - 1)] < bsl)) ? 1 : 0;
				const int32 partCtx = left * 2 + above;

				const uint16 *baseCdf = nullptr;
				int32 partN = 0;
				if (bsl == 1) {
					baseCdf = ctx.cdf.partitionW8[partCtx];
					partN = 4;
				} else if (bsl == 2) {
					baseCdf = ctx.cdf.partitionW16[partCtx];
					partN = 10;
				} else if (bsl == 3) {
					baseCdf = ctx.cdf.partitionW32[partCtx];
					partN = 10;
				} else if (bsl == 4) {
					baseCdf = ctx.cdf.partitionW64[partCtx];
					partN = 10;
				} else {
					baseCdf = ctx.cdf.partitionW128[partCtx];
					partN = 8;
				}

				if (bSize < 3 /*BLOCK_8X8*/) {
					partition = NK_Av1Partition_None;
				} else if (hasRows && hasCols) {
					uint16 *mutableCdf = (bsl == 1)	  ? ctx.cdf.partitionW8[partCtx]
										 : (bsl == 2) ? ctx.cdf.partitionW16[partCtx]
										 : (bsl == 3) ? ctx.cdf.partitionW32[partCtx]
										 : (bsl == 4) ? ctx.cdf.partitionW64[partCtx]
													  : ctx.cdf.partitionW128[partCtx];
					partition = ctx.sd.DecodeSymbol(mutableCdf, partN);
				} else if (hasCols) {
					// split_or_horz : derive a 2-symbol cdf from partitionCdf (non-adaptive, discarded after use).
					uint16 tmp[3];
					int32 psum = (baseCdf[NK_Av1Partition_Vert] - baseCdf[NK_Av1Partition_Vert - 1]) +
								 (baseCdf[NK_Av1Partition_Split] - baseCdf[NK_Av1Partition_Split - 1]) +
								 (baseCdf[NK_Av1Partition_Horz_A] - baseCdf[NK_Av1Partition_Horz_A - 1]) +
								 (baseCdf[NK_Av1Partition_Vert_A] - baseCdf[NK_Av1Partition_Vert_A - 1]) +
								 (baseCdf[NK_Av1Partition_Vert_B] - baseCdf[NK_Av1Partition_Vert_B - 1]);
					if (bSize != 15 /*BLOCK_128X128*/)
						psum += (baseCdf[NK_Av1Partition_Vert_4] - baseCdf[NK_Av1Partition_Vert_4 - 1]);
					tmp[0] = (uint16)((1 << 15) - psum);
					tmp[1] = (uint16)(1 << 15);
					tmp[2] = 0;
					const int32 splitOrHorz = ctx.sd.DecodeSymbolNoAdapt(tmp, 2);
					partition = splitOrHorz ? NK_Av1Partition_Split : NK_Av1Partition_Horz;
				} else if (hasRows) {
					uint16 tmp[3];
					int32 psum = (baseCdf[NK_Av1Partition_Horz] - baseCdf[NK_Av1Partition_Horz - 1]) +
								 (baseCdf[NK_Av1Partition_Split] - baseCdf[NK_Av1Partition_Split - 1]) +
								 (baseCdf[NK_Av1Partition_Horz_A] - baseCdf[NK_Av1Partition_Horz_A - 1]) +
								 (baseCdf[NK_Av1Partition_Horz_B] - baseCdf[NK_Av1Partition_Horz_B - 1]) +
								 (baseCdf[NK_Av1Partition_Vert_A] - baseCdf[NK_Av1Partition_Vert_A - 1]);
					if (bSize != 15)
						psum += (baseCdf[NK_Av1Partition_Horz_4] - baseCdf[NK_Av1Partition_Horz_4 - 1]);
					tmp[0] = (uint16)((1 << 15) - psum);
					tmp[1] = (uint16)(1 << 15);
					tmp[2] = 0;
					const int32 splitOrVert = ctx.sd.DecodeSymbolNoAdapt(tmp, 2);
					partition = splitOrVert ? NK_Av1Partition_Split : NK_Av1Partition_Vert;
				} else {
					partition = NK_Av1Partition_Split;
				}

				const int32 subSize = kPartitionSubsize[partition][bSize];
				const int32 splitSize = kPartitionSubsize[NK_Av1Partition_Split][bSize];

				if (partition == NK_Av1Partition_None) {
					DecodeBlock(ctx, r, c, subSize);
				} else if (partition == NK_Av1Partition_Horz) {
					DecodeBlock(ctx, r, c, subSize);
					if (hasRows)
						DecodeBlock(ctx, r + half4x4, c, subSize);
				} else if (partition == NK_Av1Partition_Vert) {
					DecodeBlock(ctx, r, c, subSize);
					if (hasCols)
						DecodeBlock(ctx, r, c + half4x4, subSize);
				} else if (partition == NK_Av1Partition_Split) {
					DecodePartition(ctx, r, c, subSize);
					DecodePartition(ctx, r, c + half4x4, subSize);
					DecodePartition(ctx, r + half4x4, c, subSize);
					DecodePartition(ctx, r + half4x4, c + half4x4, subSize);
				} else if (partition == NK_Av1Partition_Horz_A) {
					DecodeBlock(ctx, r, c, splitSize);
					DecodeBlock(ctx, r, c + half4x4, splitSize);
					DecodeBlock(ctx, r + half4x4, c, subSize);
				} else if (partition == NK_Av1Partition_Horz_B) {
					DecodeBlock(ctx, r, c, subSize);
					DecodeBlock(ctx, r + half4x4, c, splitSize);
					DecodeBlock(ctx, r + half4x4, c + half4x4, splitSize);
				} else if (partition == NK_Av1Partition_Vert_A) {
					DecodeBlock(ctx, r, c, splitSize);
					DecodeBlock(ctx, r + half4x4, c, splitSize);
					DecodeBlock(ctx, r, c + half4x4, subSize);
				} else if (partition == NK_Av1Partition_Vert_B) {
					DecodeBlock(ctx, r, c, subSize);
					DecodeBlock(ctx, r, c + half4x4, splitSize);
					DecodeBlock(ctx, r + half4x4, c + half4x4, splitSize);
				} else if (partition == NK_Av1Partition_Horz_4) {
					DecodeBlock(ctx, r + quarter4x4 * 0, c, subSize);
					DecodeBlock(ctx, r + quarter4x4 * 1, c, subSize);
					DecodeBlock(ctx, r + quarter4x4 * 2, c, subSize);
					if (r + quarter4x4 * 3 < ctx.miRows)
						DecodeBlock(ctx, r + quarter4x4 * 3, c, subSize);
				} else { // PARTITION_VERT_4
					DecodeBlock(ctx, r, c + quarter4x4 * 0, subSize);
					DecodeBlock(ctx, r, c + quarter4x4 * 1, subSize);
					DecodeBlock(ctx, r, c + quarter4x4 * 2, subSize);
					if (c + quarter4x4 * 3 < ctx.miCols)
						DecodeBlock(ctx, r, c + quarter4x4 * 3, subSize);
				}
			}

			void DecodeBlock(NkAv1Ctx &ctx, int32 r, int32 c, int32 subSize) {
				if (!ctx.ok)
					return;
				ctx.MiRow = r;
				ctx.MiCol = c;
				ctx.MiSize = subSize;
				const int32 bw4 = kNum4x4BlocksWide[subSize];
				const int32 bh4 = kNum4x4BlocksHigh[subSize];
				const int32 ssx = ctx.seq->subsamplingX, ssy = ctx.seq->subsamplingY;
				if (bh4 == 1 && ssy && (r & 1) == 0)
					ctx.HasChroma = false;
				else if (bw4 == 1 && ssx && (c & 1) == 0)
					ctx.HasChroma = false;
				else
					ctx.HasChroma = !ctx.seq->mono;
				ctx.AvailU = IsInside(ctx, r - 1, c);
				ctx.AvailL = IsInside(ctx, r, c - 1);
				ctx.AvailUChroma = ctx.AvailU;
				ctx.AvailLChroma = ctx.AvailL;
				if (ctx.HasChroma) {
					if (ssy && bh4 == 1)
						ctx.AvailUChroma = IsInside(ctx, r - 2, c);
					if (ssx && bw4 == 1)
						ctx.AvailLChroma = IsInside(ctx, r, c - 2);
				} else {
					ctx.AvailUChroma = false;
					ctx.AvailLChroma = false;
				}

				ModeInfo(ctx);
				if (!ctx.ok)
					return;
				// palette_tokens() -- palette unsupported (allow_screen_content_tools path
				// bails out earlier in ModeInfo/IntraFrameModeInfo if palette is selected).
				ReadBlockTxSize(ctx);

				if (ctx.skip_)
					ResetBlockContext(ctx, bw4, bh4);
				const bool blkIsCompound = ctx.refFrame[1] > 0 /*INTRA_FRAME*/;

				for (int32 y = 0; y < bh4; ++y) {
					for (int32 x = 0; x < bw4; ++x) {
						Grid(ctx.yModes, ctx.gridStride, r + y, c + x) = (int8)ctx.YMode;
						if (ctx.refFrame[0] == 0 /*INTRA_FRAME*/ && ctx.HasChroma)
							Grid(ctx.uvModes, ctx.gridStride, r + y, c + x) = (int8)ctx.UVMode;
						Grid(ctx.miSizes, ctx.gridStride, r + y, c + x) = (int8)subSize;
						Grid(ctx.refFrames0, ctx.gridStride, r + y, c + x) = (int8)ctx.refFrame[0];
						Grid(ctx.refFrames1, ctx.gridStride, r + y, c + x) = (int8)ctx.refFrame[1];
						ctx.refWritten[(usize)(r + y) * (usize)ctx.gridStride + (usize)(c + x)] = 1;
						if (ctx.isInter_) {
							Grid(ctx.compGroupIdxs, ctx.gridStride, r + y, c + x) = (int8)ctx.compGroupIdx_;
							Grid(ctx.compoundIdxs, ctx.gridStride, r + y, c + x) = (int8)ctx.compoundIdx_;
							Grid(ctx.interpFilters0, ctx.gridStride, r + y, c + x) = (int8)ctx.interpFilterBlk[0];
							Grid(ctx.interpFilters1, ctx.gridStride, r + y, c + x) = (int8)ctx.interpFilterBlk[1];
							int16 *m = MvsAt(ctx, r + y, c + x);
							for (int32 refList = 0; refList < 1 + (blkIsCompound ? 1 : 0); ++refList) {
								m[refList * 2 + 0] = (int16)ctx.mvBlk[refList][0];
								m[refList * 2 + 1] = (int16)ctx.mvBlk[refList][1];
							}
						}
					}
				}

				// compute_prediction() : pour les blocs INTER, la prediction se fait ici,
				// AVANT residual(). Pour l'intra, predict_intra reste invoque par
				// transform_block (comme la spec).
				if (ctx.isInter_) {
					ComputePrediction(ctx);
					if (!ctx.ok)
						return;
				}
				Residual(ctx);

				for (int32 y = 0; y < bh4; ++y) {
					for (int32 x = 0; x < bw4; ++x) {
						Grid(ctx.isInters, ctx.gridStride, r + y, c + x) = (int8)(ctx.isInter_ ? 1 : 0);
						Grid(ctx.skipModes, ctx.gridStride, r + y, c + x) = (int8)(ctx.skipMode_ ? 1 : 0);
						Grid(ctx.skips, ctx.gridStride, r + y, c + x) = (int8)ctx.skip_;
						Grid(ctx.segmentIds, ctx.gridStride, r + y, c + x) = (int8)ctx.segmentId_;
						for (int32 i = 0; i < 4; ++i)
							Grid(ctx.deltaLfGrid[i], ctx.gridStride, r + y, c + x) = (int8)ctx.DeltaLF[i];
						// TxSizes grid already filled per-tx-block in ReadBlockTxSize (InterTxSizes use).
					}
				}
			}

			// =========================================================================
			// mode_info / intra_frame_mode_info + sub-syntax (§5.11.7 .. §5.11.18)
			// =========================================================================
			int32 NegDeinterleave(int32 diff, int32 ref, int32 mx) {
				if (!ref)
					return diff;
				if (ref >= (mx - 1))
					return mx - diff - 1;
				if (2 * ref < mx) {
					if (diff <= 2 * ref) {
						if (diff & 1)
							return ref + ((diff + 1) >> 1);
						return ref - (diff >> 1);
					}
					return diff;
				}
				if (diff <= 2 * (mx - ref - 1)) {
					if (diff & 1)
						return ref + ((diff + 1) >> 1);
					return ref - (diff >> 1);
				}
				return mx - (diff + 1);
			}

			bool SegFeatureActiveIdx(NkAv1Ctx &ctx, int32 idx, int32 feature) {
				return ctx.fh->seg.enabled && ctx.fh->seg.featureEnabled[idx][feature];
			}

			bool SegFeatureActive(NkAv1Ctx &ctx, int32 feature) {
				return SegFeatureActiveIdx(ctx, ctx.segmentId_, feature);
			}

			void ReadSegmentId(NkAv1Ctx &ctx) {
				int32 prevUL = -1, prevU = -1, prevL = -1;
				if (ctx.AvailU && ctx.AvailL)
					prevUL = Grid(ctx.segmentIds, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol - 1);
				if (ctx.AvailU)
					prevU = Grid(ctx.segmentIds, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol);
				if (ctx.AvailL)
					prevL = Grid(ctx.segmentIds, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1);
				int32 pred;
				if (prevU == -1)
					pred = (prevL == -1) ? 0 : prevL;
				else if (prevL == -1)
					pred = prevU;
				else
					pred = (prevUL == prevU) ? prevU : prevL;
				if (ctx.skip_) {
					ctx.segmentId_ = pred;
					return;
				}
				int32 segCtx;
				if (prevUL < 0)
					segCtx = 0;
				else if ((prevUL == prevU) && (prevUL == prevL))
					segCtx = 2;
				else if ((prevUL == prevU) || (prevUL == prevL) || (prevU == prevL))
					segCtx = 1;
				else
					segCtx = 0;
				const int32 seg = ctx.sd.DecodeSymbol(ctx.cdf.segmentId[segCtx], 8);
				ctx.segmentId_ = NegDeinterleave(seg, pred, ctx.fh->seg.lastActiveSegId + 1);
			}

			void IntraSegmentId(NkAv1Ctx &ctx) {
				if (ctx.fh->seg.enabled)
					ReadSegmentId(ctx);
				else
					ctx.segmentId_ = 0;
				ctx.Lossless = ctx.fh->losslessArray[ctx.segmentId_];
			}

			void ReadSkip(NkAv1Ctx &ctx) {
				if (ctx.fh->seg.preSkipSegidPresent && SegFeatureActive(ctx, 6 /*SEG_LVL_SKIP*/)) {
					ctx.skip_ = true;
					return;
				}
				int32 sctx = 0;
				if (ctx.AvailU)
					sctx += Grid(ctx.skips, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol);
				if (ctx.AvailL)
					sctx += Grid(ctx.skips, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1);
				ctx.skip_ = ctx.sd.DecodeSymbol(ctx.cdf.skip[sctx], 2) != 0;
			}

			void ReadDeltaQIndex(NkAv1Ctx &ctx) {
				const int32 sbSize = ctx.seq->use128x128Superblock ? 15 : 12;
				if (ctx.MiSize == sbSize && ctx.skip_)
					return;
				if (ctx.ReadDeltas) {
					int32 deltaQAbs = ctx.sd.DecodeSymbol(ctx.cdf.deltaQ, 4);
					if (deltaQAbs == 3 /*DELTA_Q_SMALL*/) {
						const int32 remBits = (int32)ctx.sd.ReadLiteral(3) + 1;
						const int32 absBits = (int32)ctx.sd.ReadLiteral(remBits);
						deltaQAbs = absBits + (1 << remBits) + 1;
					}
					if (deltaQAbs) {
						const int32 signBit = (int32)ctx.sd.ReadLiteral(1);
						const int32 reduced = signBit ? -deltaQAbs : deltaQAbs;
						ctx.CurrentQIndex = NkAv1Clip3(1, 255, ctx.CurrentQIndex + (reduced << ctx.fh->deltaQRes));
					}
				}
			}

			void ReadDeltaLf(NkAv1Ctx &ctx) {
				const int32 sbSize = ctx.seq->use128x128Superblock ? 15 : 12;
				if (ctx.MiSize == sbSize && ctx.skip_)
					return;
				if (ctx.ReadDeltas && ctx.fh->deltaLfPresent) {
					int32 frameLfCount = 1;
					if (ctx.fh->deltaLfMulti)
						frameLfCount = (!ctx.seq->mono) ? 4 : 2;
					for (int32 i = 0; i < frameLfCount; ++i) {
						int32 deltaLfAbs = ctx.fh->deltaLfMulti ? ctx.sd.DecodeSymbol(ctx.cdf.deltaLfMulti[i], 4)
																: ctx.sd.DecodeSymbol(ctx.cdf.deltaLf, 4);
						if (deltaLfAbs == 3 /*DELTA_LF_SMALL*/) {
							const int32 remBits = (int32)ctx.sd.ReadLiteral(3) + 1;
							const int32 absBits = (int32)ctx.sd.ReadLiteral(remBits);
							deltaLfAbs = absBits + (1 << remBits) + 1;
						}
						if (deltaLfAbs) {
							const int32 signBit = (int32)ctx.sd.ReadLiteral(1);
							const int32 reduced = signBit ? -deltaLfAbs : deltaLfAbs;
							ctx.DeltaLF[i] = NkAv1Clip3(-63, 63, ctx.DeltaLF[i] + (reduced << ctx.fh->deltaLfRes));
						}
					}
				}
			}

			void IntraAngleInfoY(NkAv1Ctx &ctx) {
				ctx.AngleDeltaY = 0;
				if (ctx.MiSize >= 3 /*BLOCK_8X8*/ && IsDirectionalMode(ctx.YMode)) {
					const int32 v = ctx.sd.DecodeSymbol(ctx.cdf.angleDelta[ctx.YMode - NK_Av1YMode_V], 7);
					ctx.AngleDeltaY = v - 3;
				}
			}

			void IntraAngleInfoUV(NkAv1Ctx &ctx) {
				ctx.AngleDeltaUV = 0;
				if (ctx.MiSize >= 3 && IsDirectionalMode(ctx.UVMode)) {
					const int32 v = ctx.sd.DecodeSymbol(ctx.cdf.angleDelta[ctx.UVMode - NK_Av1YMode_V], 7);
					ctx.AngleDeltaUV = v - 3;
				}
			}

			void ReadCflAlphas(NkAv1Ctx &ctx) {
				const int32 signs = ctx.sd.DecodeSymbol(ctx.cdf.cflSign, 8);
				const int32 signU = (signs + 1) / 3;
				const int32 signV = (signs + 1) % 3;
				if (signU != 0 /*CFL_SIGN_ZERO*/) {
					const int32 actx = (signU - 1) * 3 + signV;
					const int32 u = ctx.sd.DecodeSymbol(ctx.cdf.cflAlpha[actx], 16);
					ctx.CflAlphaU = 1 + u;
					if (signU == 1 /*CFL_SIGN_NEG*/)
						ctx.CflAlphaU = -ctx.CflAlphaU;
				} else {
					ctx.CflAlphaU = 0;
				}
				if (signV != 0) {
					const int32 actx = (signV - 1) * 3 + signU;
					const int32 v = ctx.sd.DecodeSymbol(ctx.cdf.cflAlpha[actx], 16);
					ctx.CflAlphaV = 1 + v;
					if (signV == 1)
						ctx.CflAlphaV = -ctx.CflAlphaV;
				} else {
					ctx.CflAlphaV = 0;
				}
			}

			void FilterIntraModeInfo(NkAv1Ctx &ctx) {
				ctx.useFilterIntra = false;
				const int32 bw = kNum4x4BlocksWide[ctx.MiSize] * 4, bh = kNum4x4BlocksHigh[ctx.MiSize] * 4;
				if (ctx.seq->enableFilterIntra && ctx.YMode == NK_Av1YMode_Dc && ctx.PaletteSizeY == 0 &&
					NkAv1Max(bw, bh) <= 32) {
					ctx.useFilterIntra = ctx.sd.DecodeSymbol(ctx.cdf.filterIntra[ctx.MiSize], 2) != 0;
					if (ctx.useFilterIntra)
						ctx.filterIntraMode_ = ctx.sd.DecodeSymbol(ctx.cdf.filterIntraMode, 5);
				}
			}

			void IntraFrameModeInfo(NkAv1Ctx &ctx) {
				ctx.skip_ = false;
				ctx.skipMode_ = false;
				ctx.isInter_ = false;
				ctx.refFrame[0] = 0 /*INTRA_FRAME*/;
				ctx.refFrame[1] = -1 /*NONE*/;
				if (ctx.fh->seg.preSkipSegidPresent)
					IntraSegmentId(ctx);
				ReadSkip(ctx);
				if (!ctx.fh->seg.preSkipSegidPresent)
					IntraSegmentId(ctx);
				ReadCdef(ctx);
				ReadDeltaQIndex(ctx);
				ReadDeltaLf(ctx);
				ctx.ReadDeltas = false;

				ctx.useIntrabc = false;
				if (ctx.fh->allowIntrabc) {
					ctx.useIntrabc = ctx.sd.DecodeSymbol(ctx.cdf.intrabc, 2) != 0;
				}
				if (ctx.useIntrabc) {
					// Intra block copy not implemented (not exercised by our intra-only
					// still-image test streams; allow_intrabc is false for them).
					ctx.ok = false;
					ctx.err = "intra block copy selectionne (non implemente)";
					return;
				}
				const int32 abovemode =
					kIntraModeContext[ctx.AvailU ? (int32)Grid(ctx.yModes, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol)
												 : NK_Av1YMode_Dc];
				const int32 leftmode =
					kIntraModeContext[ctx.AvailL ? (int32)Grid(ctx.yModes, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1)
												 : NK_Av1YMode_Dc];
				ctx.YMode = ctx.sd.DecodeSymbol(ctx.cdf.intraFrameYMode[abovemode][leftmode], 13);
				IntraAngleInfoY(ctx);
				if (ctx.HasChroma) {
					const bool cflAllowed =
						(ctx.Lossless && GetPlaneResidualSize(ctx, ctx.MiSize, 1) == 0 /*BLOCK_4X4*/) ||
						(!ctx.Lossless &&
						 NkAv1Max(kNum4x4BlocksWide[ctx.MiSize] * 4, kNum4x4BlocksHigh[ctx.MiSize] * 4) <= 32);
					if (cflAllowed)
						ctx.UVMode = ctx.sd.DecodeSymbol(ctx.cdf.uvModeCflAllowed[ctx.YMode], 14);
					else
						ctx.UVMode = ctx.sd.DecodeSymbol(ctx.cdf.uvModeCflNotAllowed[ctx.YMode], 13);
					if (ctx.UVMode == NK_Av1YMode_UV_Cfl)
						ReadCflAlphas(ctx);
					IntraAngleInfoUV(ctx);
				}
				ctx.PaletteSizeY = 0;
				ctx.PaletteSizeUV = 0;
				const int32 bw = kNum4x4BlocksWide[ctx.MiSize] * 4, bh = kNum4x4BlocksHigh[ctx.MiSize] * 4;
				if (ctx.MiSize >= 3 /*BLOCK_8X8*/ && bw <= 64 && bh <= 64 && ctx.fh->allowScreenContentTools) {
					// palette_mode_info() (§5.11.46). Full palette COLOR decoding (cache
					// merge, delta-coded palette entries, per-pixel color index reading)
					// is NOT implemented -- documented gap. But has_palette_y/has_palette_uv
					// themselves ARE read (their CDF only needs neighbouring PaletteSizes,
					// which are provably 0 here since we bail out whenever palette is truly
					// selected -- so the "no palette used anywhere yet" invariant holds for
					// every block reached). Bailing only when a block actually selects
					// palette keeps the (very common, non-screen-content) has_palette_y==0
					// path fully bit-exact instead of over-conservatively giving up frame-wide.
					const int32 bsizeCtx = kMiWidthLog2[ctx.MiSize] + kMiHeightLog2[ctx.MiSize] - 2;
					if (ctx.YMode == NK_Av1YMode_Dc) {
						const int32 hasPaletteY = ctx.sd.DecodeSymbol(ctx.cdf.paletteYMode[bsizeCtx][0], 2);
						if (hasPaletteY) {
							ctx.ok = false;
							ctx.err = "palette Y selectionnee (non implementee)";
							return;
						}
					}
					if (ctx.HasChroma && ctx.UVMode == NK_Av1YMode_Dc) {
						const int32 hasPaletteUv = ctx.sd.DecodeSymbol(ctx.cdf.paletteUvMode[0], 2);
						if (hasPaletteUv) {
							ctx.ok = false;
							ctx.err = "palette UV selectionnee (non implementee)";
							return;
						}
					}
				}
				FilterIntraModeInfo(ctx);
			}

			// =========================================================================
			// INTER : syntaxe de bloc (§5.11.15 .. §5.11.30).
			// =========================================================================
			// read_cdef (§5.11.56) : index CDEF par bloc 64x64, lu en literal L(cdef_bits).
			void ClearCdef(NkAv1Ctx &ctx, int32 r, int32 c) {
				Grid(ctx.cdefIdxGrid, ctx.gridStride, r, c) = -1;
				if (ctx.seq->use128x128Superblock) {
					const int32 cdefSize4 = kNum4x4BlocksWide[12 /*BLOCK_64X64*/];
					Grid(ctx.cdefIdxGrid, ctx.gridStride, r, c + cdefSize4) = -1;
					Grid(ctx.cdefIdxGrid, ctx.gridStride, r + cdefSize4, c) = -1;
					Grid(ctx.cdefIdxGrid, ctx.gridStride, r + cdefSize4, c + cdefSize4) = -1;
				}
			}

			void ReadCdef(NkAv1Ctx &ctx) {
				if (ctx.skip_ || ctx.fh->codedLossless || !ctx.seq->enableCdef || ctx.fh->allowIntrabc)
					return;
				const int32 cdefSize4 = kNum4x4BlocksWide[12 /*BLOCK_64X64*/];
				const int32 cdefMask4 = ~(cdefSize4 - 1);
				const int32 r = ctx.MiRow & cdefMask4;
				const int32 c = ctx.MiCol & cdefMask4;
				if (Grid(ctx.cdefIdxGrid, ctx.gridStride, r, c) == -1) {
					const int32 v = (int32)ctx.sd.ReadLiteral(ctx.fh->cdef.bits);
					const int32 w4 = kNum4x4BlocksWide[ctx.MiSize];
					const int32 h4 = kNum4x4BlocksHigh[ctx.MiSize];
					for (int32 i = r; i < r + h4; i += cdefSize4)
						for (int32 j = c; j < c + w4; j += cdefSize4)
							Grid(ctx.cdefIdxGrid, ctx.gridStride, i, j) = (int8)v;
				}
			}

			// count_refs / ref_count_ctx (§9, CDF selection comp_ref).
			int32 CountRefs(NkAv1Ctx &ctx, int32 frameType) {
				int32 cRefs = 0;
				if (ctx.AvailU) {
					if (ctx.aboveRefFrame[0] == frameType)
						++cRefs;
					if (ctx.aboveRefFrame[1] == frameType)
						++cRefs;
				}
				if (ctx.AvailL) {
					if (ctx.leftRefFrame[0] == frameType)
						++cRefs;
					if (ctx.leftRefFrame[1] == frameType)
						++cRefs;
				}
				return cRefs;
			}

			inline int32 RefCountCtx(int32 counts0, int32 counts1) {
				if (counts0 < counts1)
					return 0;
				if (counts0 == counts1)
					return 1;
				return 2;
			}

			inline bool CheckBackward(int32 refFrame) {
				return refFrame >= kRefBwd && refFrame <= kRefAltRef;
			}

			inline bool IsSamedirRefPair(int32 ref0, int32 ref1) {
				return (ref0 >= kRefBwd) == (ref1 >= kRefBwd);
			}

			// read_skip_mode (§5.11.11).
			void ReadSkipMode(NkAv1Ctx &ctx) {
				if (SegFeatureActive(ctx, 6 /*SEG_LVL_SKIP*/) || SegFeatureActive(ctx, 5 /*SEG_LVL_REF_FRAME*/) ||
					SegFeatureActive(ctx, 7 /*SEG_LVL_GLOBALMV*/) || !ctx.skipModePresent ||
					BlockWidthOf(ctx.MiSize) < 8 || BlockHeightOf(ctx.MiSize) < 8) {
					ctx.skipMode_ = false;
				} else {
					int32 sctx = 0;
					if (ctx.AvailU)
						sctx += Grid(ctx.skipModes, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol);
					if (ctx.AvailL)
						sctx += Grid(ctx.skipModes, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1);
					ctx.skipMode_ = ctx.sd.DecodeSymbol(ctx.cdf.skipMode[sctx], 2) != 0;
				}
			}

			// get_segment_id (§5.11.22) : min de PrevSegmentIds sur la zone visible du bloc.
			int32 GetSegmentIdPred(NkAv1Ctx &ctx) {
				const int32 bw4 = kNum4x4BlocksWide[ctx.MiSize];
				const int32 bh4 = kNum4x4BlocksHigh[ctx.MiSize];
				const int32 xMis = NkAv1Min(ctx.miCols - ctx.MiCol, bw4);
				const int32 yMis = NkAv1Min(ctx.miRows - ctx.MiRow, bh4);
				int32 seg = 7;
				if (ctx.prevSegmentIds.Size() == 0)
					return 0;
				for (int32 y = 0; y < yMis; ++y)
					for (int32 x = 0; x < xMis; ++x)
						seg = NkAv1Min(seg,
									   (int32)Grid(ctx.prevSegmentIds, ctx.gridStride, ctx.MiRow + y, ctx.MiCol + x));
				return seg;
			}

			// inter_segment_id (§5.11.19).
			void InterSegmentId(NkAv1Ctx &ctx, int32 preSkip) {
				if (!ctx.fh->seg.enabled) {
					ctx.segmentId_ = 0;
					return;
				}
				const int32 predictedSegmentId = GetSegmentIdPred(ctx);
				if (ctx.fh->seg.updateMap) {
					if (preSkip && !ctx.fh->seg.preSkipSegidPresent) {
						ctx.segmentId_ = 0;
						return;
					}
					if (!preSkip) {
						if (ctx.skip_) {
							for (int32 i = 0; i < kNum4x4BlocksWide[ctx.MiSize]; ++i)
								Grid(ctx.segPredAbove, ctx.gridStride, 0, ctx.MiCol + i) = 0;
							for (int32 i = 0; i < kNum4x4BlocksHigh[ctx.MiSize]; ++i)
								Grid(ctx.segPredLeft, ctx.gridStride, 0, ctx.MiRow + i) = 0;
							ReadSegmentId(ctx);
							return;
						}
					}
					if (ctx.fh->seg.temporalUpdate) {
						const int32 sctx = (int32)Grid(ctx.segPredLeft, ctx.gridStride, 0, ctx.MiRow) +
										   (int32)Grid(ctx.segPredAbove, ctx.gridStride, 0, ctx.MiCol);
						const int32 segIdPredicted = ctx.sd.DecodeSymbol(ctx.cdf.segIdPredicted[sctx], 2);
						if (segIdPredicted)
							ctx.segmentId_ = predictedSegmentId;
						else
							ReadSegmentId(ctx);
						for (int32 i = 0; i < kNum4x4BlocksWide[ctx.MiSize]; ++i)
							Grid(ctx.segPredAbove, ctx.gridStride, 0, ctx.MiCol + i) = (int8)segIdPredicted;
						for (int32 i = 0; i < kNum4x4BlocksHigh[ctx.MiSize]; ++i)
							Grid(ctx.segPredLeft, ctx.gridStride, 0, ctx.MiRow + i) = (int8)segIdPredicted;
					} else {
						ReadSegmentId(ctx);
					}
				} else {
					ctx.segmentId_ = predictedSegmentId;
				}
			}

			// read_is_inter (§5.11.20).
			void ReadIsInter(NkAv1Ctx &ctx) {
				if (ctx.skipMode_) {
					ctx.isInter_ = true;
				} else if (SegFeatureActive(ctx, 5 /*SEG_LVL_REF_FRAME*/)) {
					ctx.isInter_ = ctx.fh->seg.featureData[ctx.segmentId_][5] != kRefIntra;
				} else if (SegFeatureActive(ctx, 7 /*SEG_LVL_GLOBALMV*/)) {
					ctx.isInter_ = true;
				} else {
					int32 ictx;
					if (ctx.AvailU && ctx.AvailL)
						ictx = (ctx.leftIntra && ctx.aboveIntra) ? 3 : ((ctx.leftIntra || ctx.aboveIntra) ? 1 : 0);
					else if (ctx.AvailU || ctx.AvailL)
						ictx = 2 * (ctx.AvailU ? (ctx.aboveIntra ? 1 : 0) : (ctx.leftIntra ? 1 : 0));
					else
						ictx = 0;
					ctx.isInter_ = ctx.sd.DecodeSymbol(ctx.cdf.isInter[ictx], 2) != 0;
				}
			}

			// read_ref_frames (§5.11.25).
			void ReadRefFrames(NkAv1Ctx &ctx) {
				if (ctx.skipMode_) {
					ctx.refFrame[0] = ctx.skipModeFrame[0];
					ctx.refFrame[1] = ctx.skipModeFrame[1];
					return;
				}
				if (SegFeatureActive(ctx, 5 /*SEG_LVL_REF_FRAME*/)) {
					ctx.refFrame[0] = ctx.fh->seg.featureData[ctx.segmentId_][5];
					ctx.refFrame[1] = kRefNone;
					return;
				}
				if (SegFeatureActive(ctx, 6 /*SEG_LVL_SKIP*/) || SegFeatureActive(ctx, 7 /*SEG_LVL_GLOBALMV*/)) {
					ctx.refFrame[0] = kRefLast;
					ctx.refFrame[1] = kRefNone;
					return;
				}
				const int32 bw4 = kNum4x4BlocksWide[ctx.MiSize];
				const int32 bh4 = kNum4x4BlocksHigh[ctx.MiSize];
				int32 compMode = 0; // SINGLE_REFERENCE
				if (ctx.referenceSelect && NkAv1Min(bw4, bh4) >= 2) {
					int32 cctx;
					if (ctx.AvailU && ctx.AvailL) {
						if (ctx.aboveSingle && ctx.leftSingle)
							cctx = (CheckBackward(ctx.aboveRefFrame[0]) ? 1 : 0) ^
								   (CheckBackward(ctx.leftRefFrame[0]) ? 1 : 0);
						else if (ctx.aboveSingle)
							cctx = 2 + ((CheckBackward(ctx.aboveRefFrame[0]) || ctx.aboveIntra) ? 1 : 0);
						else if (ctx.leftSingle)
							cctx = 2 + ((CheckBackward(ctx.leftRefFrame[0]) || ctx.leftIntra) ? 1 : 0);
						else
							cctx = 4;
					} else if (ctx.AvailU) {
						cctx = ctx.aboveSingle ? (CheckBackward(ctx.aboveRefFrame[0]) ? 1 : 0) : 3;
					} else if (ctx.AvailL) {
						cctx = ctx.leftSingle ? (CheckBackward(ctx.leftRefFrame[0]) ? 1 : 0) : 3;
					} else {
						cctx = 1;
					}
					compMode = ctx.sd.DecodeSymbol(ctx.cdf.compMode[cctx], 2);
				}
				if (compMode == 1 /*COMPOUND_REFERENCE*/) {
					// comp_ref_type ctx (§9).
					int32 rctx;
					{
						const bool aboveCompInter = ctx.AvailU && !ctx.aboveIntra && !ctx.aboveSingle;
						const bool leftCompInter = ctx.AvailL && !ctx.leftIntra && !ctx.leftSingle;
						const bool aboveUniComp =
							aboveCompInter && IsSamedirRefPair(ctx.aboveRefFrame[0], ctx.aboveRefFrame[1]);
						const bool leftUniComp =
							leftCompInter && IsSamedirRefPair(ctx.leftRefFrame[0], ctx.leftRefFrame[1]);
						if (ctx.AvailU && !ctx.aboveIntra && ctx.AvailL && !ctx.leftIntra) {
							const int32 samedir = IsSamedirRefPair(ctx.aboveRefFrame[0], ctx.leftRefFrame[0]) ? 1 : 0;
							if (!aboveCompInter && !leftCompInter) {
								rctx = 1 + 2 * samedir;
							} else if (!aboveCompInter) {
								rctx = !leftUniComp ? 1 : 3 + samedir;
							} else if (!leftCompInter) {
								rctx = !aboveUniComp ? 1 : 3 + samedir;
							} else {
								if (!aboveUniComp && !leftUniComp)
									rctx = 0;
								else if (!aboveUniComp || !leftUniComp)
									rctx = 2;
								else
									rctx = 3 + (((ctx.aboveRefFrame[0] == kRefBwd) == (ctx.leftRefFrame[0] == kRefBwd))
													? 1
													: 0);
							}
						} else if (ctx.AvailU && ctx.AvailL) {
							if (aboveCompInter)
								rctx = 1 + 2 * (aboveUniComp ? 1 : 0);
							else if (leftCompInter)
								rctx = 1 + 2 * (leftUniComp ? 1 : 0);
							else
								rctx = 2;
						} else if (aboveCompInter) {
							rctx = 4 * (aboveUniComp ? 1 : 0);
						} else if (leftCompInter) {
							rctx = 4 * (leftUniComp ? 1 : 0);
						} else {
							rctx = 2;
						}
					}
					const int32 compRefType = ctx.sd.DecodeSymbol(ctx.cdf.compRefType[rctx], 2);
					if (compRefType == 0 /*UNIDIR_COMP_REFERENCE*/) {
						// uni_comp_ref : ctx = single_ref_p1 ctx.
						int32 uctx;
						{
							int32 fwdCount = CountRefs(ctx, kRefLast) + CountRefs(ctx, kRefLast2) +
											 CountRefs(ctx, kRefLast3) + CountRefs(ctx, kRefGolden);
							int32 bwdCount =
								CountRefs(ctx, kRefBwd) + CountRefs(ctx, kRefAltRef2) + CountRefs(ctx, kRefAltRef);
							uctx = RefCountCtx(fwdCount, bwdCount);
						}
						const int32 uniCompRef = ctx.sd.DecodeSymbol(ctx.cdf.uniCompRef[uctx][0], 2);
						if (uniCompRef) {
							ctx.refFrame[0] = kRefBwd;
							ctx.refFrame[1] = kRefAltRef;
						} else {
							const int32 p1ctx = RefCountCtx(CountRefs(ctx, kRefLast2),
															CountRefs(ctx, kRefLast3) + CountRefs(ctx, kRefGolden));
							const int32 uniCompRefP1 = ctx.sd.DecodeSymbol(ctx.cdf.uniCompRef[p1ctx][1], 2);
							if (uniCompRefP1) {
								const int32 p2ctx = RefCountCtx(CountRefs(ctx, kRefLast3), CountRefs(ctx, kRefGolden));
								const int32 uniCompRefP2 = ctx.sd.DecodeSymbol(ctx.cdf.uniCompRef[p2ctx][2], 2);
								if (uniCompRefP2) {
									ctx.refFrame[0] = kRefLast;
									ctx.refFrame[1] = kRefGolden;
								} else {
									ctx.refFrame[0] = kRefLast;
									ctx.refFrame[1] = kRefLast3;
								}
							} else {
								ctx.refFrame[0] = kRefLast;
								ctx.refFrame[1] = kRefLast2;
							}
						}
					} else {
						const int32 crctx = RefCountCtx(CountRefs(ctx, kRefLast) + CountRefs(ctx, kRefLast2),
														CountRefs(ctx, kRefLast3) + CountRefs(ctx, kRefGolden));
						const int32 compRef = ctx.sd.DecodeSymbol(ctx.cdf.compRef[crctx][0], 2);
						if (compRef == 0) {
							const int32 p1ctx = RefCountCtx(CountRefs(ctx, kRefLast), CountRefs(ctx, kRefLast2));
							const int32 compRefP1 = ctx.sd.DecodeSymbol(ctx.cdf.compRef[p1ctx][1], 2);
							ctx.refFrame[0] = compRefP1 ? kRefLast2 : kRefLast;
						} else {
							const int32 p2ctx = RefCountCtx(CountRefs(ctx, kRefLast3), CountRefs(ctx, kRefGolden));
							const int32 compRefP2 = ctx.sd.DecodeSymbol(ctx.cdf.compRef[p2ctx][2], 2);
							ctx.refFrame[0] = compRefP2 ? kRefGolden : kRefLast3;
						}
						const int32 bctx = RefCountCtx(CountRefs(ctx, kRefBwd) + CountRefs(ctx, kRefAltRef2),
													   CountRefs(ctx, kRefAltRef));
						const int32 compBwdref = ctx.sd.DecodeSymbol(ctx.cdf.compBwdRef[bctx][0], 2);
						if (compBwdref == 0) {
							const int32 b1ctx = RefCountCtx(CountRefs(ctx, kRefBwd), CountRefs(ctx, kRefAltRef2));
							const int32 compBwdrefP1 = ctx.sd.DecodeSymbol(ctx.cdf.compBwdRef[b1ctx][1], 2);
							ctx.refFrame[1] = compBwdrefP1 ? kRefAltRef2 : kRefBwd;
						} else {
							ctx.refFrame[1] = kRefAltRef;
						}
					}
				} else {
					// single reference.
					const int32 s1ctx =
						RefCountCtx(CountRefs(ctx, kRefLast) + CountRefs(ctx, kRefLast2) + CountRefs(ctx, kRefLast3) +
										CountRefs(ctx, kRefGolden),
									CountRefs(ctx, kRefBwd) + CountRefs(ctx, kRefAltRef2) + CountRefs(ctx, kRefAltRef));
					const int32 singleRefP1 = ctx.sd.DecodeSymbol(ctx.cdf.singleRef[s1ctx][0], 2);
					if (singleRefP1) {
						const int32 s2ctx = RefCountCtx(CountRefs(ctx, kRefBwd) + CountRefs(ctx, kRefAltRef2),
														CountRefs(ctx, kRefAltRef));
						const int32 singleRefP2 = ctx.sd.DecodeSymbol(ctx.cdf.singleRef[s2ctx][1], 2);
						if (singleRefP2 == 0) {
							const int32 s6ctx = RefCountCtx(CountRefs(ctx, kRefBwd), CountRefs(ctx, kRefAltRef2));
							const int32 singleRefP6 = ctx.sd.DecodeSymbol(ctx.cdf.singleRef[s6ctx][5], 2);
							ctx.refFrame[0] = singleRefP6 ? kRefAltRef2 : kRefBwd;
						} else {
							ctx.refFrame[0] = kRefAltRef;
						}
					} else {
						const int32 s3ctx = RefCountCtx(CountRefs(ctx, kRefLast) + CountRefs(ctx, kRefLast2),
														CountRefs(ctx, kRefLast3) + CountRefs(ctx, kRefGolden));
						const int32 singleRefP3 = ctx.sd.DecodeSymbol(ctx.cdf.singleRef[s3ctx][2], 2);
						if (singleRefP3) {
							const int32 s5ctx = RefCountCtx(CountRefs(ctx, kRefLast3), CountRefs(ctx, kRefGolden));
							const int32 singleRefP5 = ctx.sd.DecodeSymbol(ctx.cdf.singleRef[s5ctx][4], 2);
							ctx.refFrame[0] = singleRefP5 ? kRefGolden : kRefLast3;
						} else {
							const int32 s4ctx = RefCountCtx(CountRefs(ctx, kRefLast), CountRefs(ctx, kRefLast2));
							const int32 singleRefP4 = ctx.sd.DecodeSymbol(ctx.cdf.singleRef[s4ctx][3], 2);
							ctx.refFrame[0] = singleRefP4 ? kRefLast2 : kRefLast;
						}
					}
					ctx.refFrame[1] = kRefNone;
				}
			}

			// get_mode (§5.11.30).
			int32 GetMode(NkAv1Ctx &ctx, int32 refList) {
				int32 compMode;
				if (refList == 0) {
					if (ctx.YMode < NK_Av1InterYMode_Nearest_Nearest_Mv)
						compMode = ctx.YMode;
					else if (ctx.YMode == NK_Av1InterYMode_New_New_Mv || ctx.YMode == NK_Av1InterYMode_New_Nearest_Mv ||
							 ctx.YMode == NK_Av1InterYMode_New_Near_Mv)
						compMode = NK_Av1InterYMode_New_Mv;
					else if (ctx.YMode == NK_Av1InterYMode_Nearest_Nearest_Mv ||
							 ctx.YMode == NK_Av1InterYMode_Nearest_New_Mv)
						compMode = NK_Av1InterYMode_Nearest_Mv;
					else if (ctx.YMode == NK_Av1InterYMode_Near_Near_Mv || ctx.YMode == NK_Av1InterYMode_Near_New_Mv)
						compMode = NK_Av1InterYMode_Near_Mv;
					else
						compMode = NK_Av1InterYMode_Global_Mv;
				} else {
					if (ctx.YMode == NK_Av1InterYMode_New_New_Mv || ctx.YMode == NK_Av1InterYMode_Nearest_New_Mv ||
						ctx.YMode == NK_Av1InterYMode_Near_New_Mv)
						compMode = NK_Av1InterYMode_New_Mv;
					else if (ctx.YMode == NK_Av1InterYMode_Nearest_Nearest_Mv ||
							 ctx.YMode == NK_Av1InterYMode_New_Nearest_Mv)
						compMode = NK_Av1InterYMode_Nearest_Mv;
					else if (ctx.YMode == NK_Av1InterYMode_Near_Near_Mv || ctx.YMode == NK_Av1InterYMode_New_Near_Mv)
						compMode = NK_Av1InterYMode_Near_Mv;
					else
						compMode = NK_Av1InterYMode_Global_Mv;
				}
				return compMode;
			}

			// read_mv_component (§5.11.32).
			int32 ReadMvComponent(NkAv1Ctx &ctx, int32 comp) {
				const int32 mvCtx = 0; // MV_INTRABC_CONTEXT jamais (intrabc refuse)
				const int32 mvSign = ctx.sd.DecodeSymbol(ctx.cdf.mvSign[mvCtx][comp], 2);
				const int32 mvClass = ctx.sd.DecodeSymbol(ctx.cdf.mvClass[mvCtx][comp], 11);
				int32 mag;
				if (mvClass == 0 /*MV_CLASS_0*/) {
					const int32 mvClass0Bit = ctx.sd.DecodeSymbol(ctx.cdf.mvClass0Bit[mvCtx][comp], 2);
					int32 mvClass0Fr;
					if (ctx.forceIntegerMv)
						mvClass0Fr = 3;
					else
						mvClass0Fr = ctx.sd.DecodeSymbol(ctx.cdf.mvClass0Fr[mvCtx][comp][mvClass0Bit], 4);
					int32 mvClass0Hp;
					if (ctx.allowHighPrecisionMv)
						mvClass0Hp = ctx.sd.DecodeSymbol(ctx.cdf.mvClass0Hp[mvCtx][comp], 2);
					else
						mvClass0Hp = 1;
					mag = ((mvClass0Bit << 3) | (mvClass0Fr << 1) | mvClass0Hp) + 1;
				} else {
					int32 d = 0;
					for (int32 i = 0; i < mvClass; ++i) {
						const int32 mvBit = ctx.sd.DecodeSymbol(ctx.cdf.mvBit[mvCtx][comp][i], 2);
						d |= mvBit << i;
					}
					mag = 2 /*CLASS0_SIZE*/ << (mvClass + 2);
					int32 mvFr;
					if (ctx.forceIntegerMv)
						mvFr = 3;
					else
						mvFr = ctx.sd.DecodeSymbol(ctx.cdf.mvFr[mvCtx][comp], 4);
					int32 mvHp;
					if (ctx.allowHighPrecisionMv)
						mvHp = ctx.sd.DecodeSymbol(ctx.cdf.mvHp[mvCtx][comp], 2);
					else
						mvHp = 1;
					mag += ((d << 3) | (mvFr << 1) | mvHp) + 1;
				}
				return mvSign ? -mag : mag;
			}

			// read_mv (§5.11.31).
			void ReadMvBlk(NkAv1Ctx &ctx, int32 refList) {
				int32 diffMv[2] = {0, 0};
				const int32 mvCtx = 0;
				const int32 mvJoint = ctx.sd.DecodeSymbol(ctx.cdf.mvJoint[mvCtx], 4);
				if (mvJoint == 2 /*MV_JOINT_HZVNZ*/ || mvJoint == 3 /*MV_JOINT_HNZVNZ*/)
					diffMv[0] = ReadMvComponent(ctx, 0);
				if (mvJoint == 1 /*MV_JOINT_HNZVZ*/ || mvJoint == 3)
					diffMv[1] = ReadMvComponent(ctx, 1);
				ctx.mvBlk[refList][0] = ctx.predMv[refList][0] + diffMv[0];
				ctx.mvBlk[refList][1] = ctx.predMv[refList][1] + diffMv[1];
			}

			// assign_mv (§5.11.26).
			void AssignMv(NkAv1Ctx &ctx, bool isCompound) {
				for (int32 i = 0; i < 1 + (isCompound ? 1 : 0); ++i) {
					const int32 compMode = GetMode(ctx, i);
					if (compMode == NK_Av1InterYMode_Global_Mv) {
						ctx.predMv[i][0] = ctx.globalMvs[i][0];
						ctx.predMv[i][1] = ctx.globalMvs[i][1];
					} else {
						int32 pos = (compMode == NK_Av1InterYMode_Nearest_Mv) ? 0 : ctx.refMvIdx_;
						if (compMode == NK_Av1InterYMode_New_Mv && ctx.numMvFound <= 1)
							pos = 0;
						ctx.predMv[i][0] = ctx.refStackMv[pos][i][0];
						ctx.predMv[i][1] = ctx.refStackMv[pos][i][1];
					}
					if (compMode == NK_Av1InterYMode_New_Mv) {
						ReadMvBlk(ctx, i);
					} else {
						ctx.mvBlk[i][0] = ctx.predMv[i][0];
						ctx.mvBlk[i][1] = ctx.predMv[i][1];
					}
				}
			}

			// read_interintra_mode (§5.11.28).
			void ReadInterIntraMode(NkAv1Ctx &ctx, bool isCompound) {
				ctx.interIntraBlk = 0;
				ctx.wedgeInterIntraBlk = 0;
				if (!ctx.skipMode_ && ctx.enableInterintraCompound && !isCompound && ctx.MiSize >= 3 /*BLOCK_8X8*/ &&
					ctx.MiSize <= 9 /*BLOCK_32X32*/) {
					const int32 grp = kSizeGroup[ctx.MiSize] - 1;
					ctx.interIntraBlk = ctx.sd.DecodeSymbol(ctx.cdf.interIntra[grp], 2);
					if (ctx.interIntraBlk) {
						ctx.interIntraModeBlk = ctx.sd.DecodeSymbol(ctx.cdf.interIntraMode[grp], 4);
						ctx.refFrame[1] = kRefIntra;
						ctx.AngleDeltaY = 0;
						ctx.AngleDeltaUV = 0;
						ctx.useFilterIntra = false;
						ctx.wedgeInterIntraBlk = ctx.sd.DecodeSymbol(ctx.cdf.wedgeInterIntra[ctx.MiSize], 2);
						if (ctx.wedgeInterIntraBlk) {
							ctx.wedgeIndexBlk = ctx.sd.DecodeSymbol(ctx.cdf.wedgeIndex[ctx.MiSize], 16);
							ctx.wedgeSignBlk = 0;
						}
					}
				}
			}

			// read_motion_mode (§5.11.27). OBMC / warp local non implementes -> refus si
			// SELECTIONNES (mais la lecture du symbole est faite exactement comme la spec).
			void ReadMotionMode(NkAv1Ctx &ctx, bool isCompound) {
				if (ctx.skipMode_) {
					ctx.motionModeBlk = kMotionSimple;
					return;
				}
				if (!ctx.isMotionModeSwitchable) {
					ctx.motionModeBlk = kMotionSimple;
					return;
				}
				if (NkAv1Min(BlockWidthOf(ctx.MiSize), BlockHeightOf(ctx.MiSize)) < 8) {
					ctx.motionModeBlk = kMotionSimple;
					return;
				}
				if (!ctx.forceIntegerMv &&
					(ctx.YMode == NK_Av1InterYMode_Global_Mv || ctx.YMode == NK_Av1InterYMode_Global_Global_Mv)) {
					if (ctx.fh->gmType[ctx.refFrame[0]] > kGmTranslation) {
						ctx.motionModeBlk = kMotionSimple;
						return;
					}
				}
				if (isCompound || ctx.refFrame[1] == kRefIntra || !HasOverlappableCandidates(ctx)) {
					ctx.motionModeBlk = kMotionSimple;
					return;
				}
				FindWarpSamples(ctx);
				if (ctx.forceIntegerMv || ctx.numSamples == 0 || !ctx.allowWarpedMotion ||
					IsScaledRef(ctx, ctx.refFrame[0])) {
					const int32 useObmc = ctx.sd.DecodeSymbol(ctx.cdf.useObmc[ctx.MiSize], 2);
					ctx.motionModeBlk = useObmc ? kMotionObmc : kMotionSimple;
				} else {
					ctx.motionModeBlk = ctx.sd.DecodeSymbol(ctx.cdf.motionMode[ctx.MiSize], 3);
				}
			}

			// read_compound_type (§5.11.29). Compound masque (wedge/diffwtd) non
			// implemente -> refus si comp_group_idx == 1.
			void ReadCompoundType(NkAv1Ctx &ctx, bool isCompound) {
				ctx.compGroupIdx_ = 0;
				ctx.compoundIdx_ = 1;
				if (ctx.skipMode_) {
					ctx.compoundTypeBlk = kCompoundAverage;
					return;
				}
				if (isCompound) {
					if (ctx.enableMaskedCompound) {
						int32 gctx = 0;
						if (ctx.AvailU) {
							if (!ctx.aboveSingle)
								gctx += Grid(ctx.compGroupIdxs, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol);
							else if (ctx.aboveRefFrame[0] == kRefAltRef)
								gctx += 3;
						}
						if (ctx.AvailL) {
							if (!ctx.leftSingle)
								gctx += Grid(ctx.compGroupIdxs, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1);
							else if (ctx.leftRefFrame[0] == kRefAltRef)
								gctx += 3;
						}
						gctx = NkAv1Min(5, gctx);
						ctx.compGroupIdx_ = ctx.sd.DecodeSymbol(ctx.cdf.compGroupIdx[gctx], 2);
					}
					if (ctx.compGroupIdx_ == 0) {
						if (ctx.enableJntComp) {
							int32 ictx;
							{
								const int32 fwd = NkAv1Abs(
									GetRelativeDist(*ctx.seq, ctx.fh->orderHints[ctx.refFrame[0]], ctx.fh->orderHint));
								const int32 bck = NkAv1Abs(
									GetRelativeDist(*ctx.seq, ctx.fh->orderHints[ctx.refFrame[1]], ctx.fh->orderHint));
								ictx = (fwd == bck) ? 3 : 0;
								if (ctx.AvailU) {
									if (!ctx.aboveSingle)
										ictx += Grid(ctx.compoundIdxs, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol);
									else if (ctx.aboveRefFrame[0] == kRefAltRef)
										++ictx;
								}
								if (ctx.AvailL) {
									if (!ctx.leftSingle)
										ictx += Grid(ctx.compoundIdxs, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1);
									else if (ctx.leftRefFrame[0] == kRefAltRef)
										++ictx;
								}
							}
							ctx.compoundIdx_ = ctx.sd.DecodeSymbol(ctx.cdf.compoundIdx[ictx], 2);
							ctx.compoundTypeBlk = ctx.compoundIdx_ ? kCompoundAverage : kCompoundDistance;
						} else {
							ctx.compoundTypeBlk = kCompoundAverage;
						}
					} else {
						const int32 n = kWedgeBits[ctx.MiSize];
						if (n == 0) {
							ctx.compoundTypeBlk = kCompoundDiffwtd;
						} else {
							const int32 ct = ctx.sd.DecodeSymbol(ctx.cdf.compoundType[ctx.MiSize], 2);
							ctx.compoundTypeBlk = (ct == 0) ? kCompoundWedge : kCompoundDiffwtd;
						}
					}
					if (ctx.compoundTypeBlk == kCompoundWedge) {
						ctx.wedgeIndexBlk = ctx.sd.DecodeSymbol(ctx.cdf.wedgeIndex[ctx.MiSize], 16);
						ctx.wedgeSignBlk = (int32)ctx.sd.ReadLiteral(1);
					} else if (ctx.compoundTypeBlk == kCompoundDiffwtd) {
						ctx.maskTypeBlk = (int32)ctx.sd.ReadLiteral(1);
					}
				} else {
					if (ctx.interIntraBlk)
						ctx.compoundTypeBlk = ctx.wedgeInterIntraBlk ? kCompoundWedge : kCompoundIntra;
					else
						ctx.compoundTypeBlk = kCompoundAverage;
				}
			}

			// needs_interp_filter (§5.11.24).
			bool NeedsInterpFilter(NkAv1Ctx &ctx) {
				const bool large = NkAv1Min(BlockWidthOf(ctx.MiSize), BlockHeightOf(ctx.MiSize)) >= 8;
				if (ctx.skipMode_ || ctx.motionModeBlk == kMotionLocalwarp)
					return false;
				if (large && ctx.YMode == NK_Av1InterYMode_Global_Mv)
					return ctx.fh->gmType[ctx.refFrame[0]] == kGmTranslation;
				if (large && ctx.YMode == NK_Av1InterYMode_Global_Global_Mv)
					return ctx.fh->gmType[ctx.refFrame[0]] == kGmTranslation ||
						   ctx.fh->gmType[ctx.refFrame[1]] == kGmTranslation;
				return true;
			}

			// Contexte interp_filter (§9).
			int32 InterpFilterCtx(NkAv1Ctx &ctx, int32 dir) {
				int32 fctx = ((dir & 1) * 2 + (ctx.refFrame[1] > kRefIntra ? 1 : 0)) * 4;
				int32 leftType = 3, aboveType = 3;
				if (ctx.AvailL) {
					if ((int32)Grid(ctx.refFrames0, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1) == ctx.refFrame[0] ||
						(int32)Grid(ctx.refFrames1, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1) == ctx.refFrame[0])
						leftType = (dir == 0) ? Grid(ctx.interpFilters0, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1)
											  : Grid(ctx.interpFilters1, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1);
				}
				if (ctx.AvailU) {
					if ((int32)Grid(ctx.refFrames0, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol) == ctx.refFrame[0] ||
						(int32)Grid(ctx.refFrames1, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol) == ctx.refFrame[0])
						aboveType = (dir == 0) ? Grid(ctx.interpFilters0, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol)
											   : Grid(ctx.interpFilters1, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol);
				}
				if (leftType == aboveType)
					fctx += leftType;
				else if (leftType == 3)
					fctx += aboveType;
				else if (aboveType == 3)
					fctx += leftType;
				else
					fctx += 3;
				return fctx;
			}

			inline bool HasNearmv(NkAv1Ctx &ctx) {
				return ctx.YMode == NK_Av1InterYMode_Near_Mv || ctx.YMode == NK_Av1InterYMode_Near_Near_Mv ||
					   ctx.YMode == NK_Av1InterYMode_Near_New_Mv || ctx.YMode == NK_Av1InterYMode_New_Near_Mv;
			}

			// inter_block_mode_info (§5.11.23).
			void InterBlockModeInfo(NkAv1Ctx &ctx) {
				ctx.PaletteSizeY = 0;
				ctx.PaletteSizeUV = 0;
				ReadRefFrames(ctx);
				const bool isCompound = ctx.refFrame[1] > kRefIntra;
				FindMvStack(ctx, isCompound);
				if (ctx.skipMode_) {
					ctx.YMode = NK_Av1InterYMode_Nearest_Nearest_Mv;
				} else if (SegFeatureActive(ctx, 6 /*SEG_LVL_SKIP*/) || SegFeatureActive(ctx, 7 /*SEG_LVL_GLOBALMV*/)) {
					ctx.YMode = NK_Av1InterYMode_Global_Mv;
				} else if (isCompound) {
					const int32 cmctx = kCompoundModeCtxMap[ctx.refMvContext >> 1][NkAv1Min(ctx.newMvContext, 4)];
					const int32 compoundMode = ctx.sd.DecodeSymbol(ctx.cdf.compoundMode[cmctx], 8);
					ctx.YMode = NK_Av1InterYMode_Nearest_Nearest_Mv + compoundMode;
				} else {
					const int32 newMv = ctx.sd.DecodeSymbol(ctx.cdf.newMv[ctx.newMvContext], 2);
					if (newMv == 0) {
						ctx.YMode = NK_Av1InterYMode_New_Mv;
					} else {
						const int32 zeroMv = ctx.sd.DecodeSymbol(ctx.cdf.zeroMv[ctx.zeroMvContext], 2);
						if (zeroMv == 0) {
							ctx.YMode = NK_Av1InterYMode_Global_Mv;
						} else {
							const int32 refMv = ctx.sd.DecodeSymbol(ctx.cdf.refMv[ctx.refMvContext], 2);
							ctx.YMode = (refMv == 0) ? NK_Av1InterYMode_Nearest_Mv : NK_Av1InterYMode_Near_Mv;
						}
					}
				}
				ctx.refMvIdx_ = 0;
				if (ctx.YMode == NK_Av1InterYMode_New_Mv || ctx.YMode == NK_Av1InterYMode_New_New_Mv) {
					for (int32 idx = 0; idx < 2; ++idx) {
						if (ctx.numMvFound > idx + 1) {
							const int32 drlMode = ctx.sd.DecodeSymbol(ctx.cdf.drlMode[ctx.drlCtxStack[idx]], 2);
							if (drlMode == 0) {
								ctx.refMvIdx_ = idx;
								break;
							}
							ctx.refMvIdx_ = idx + 1;
						}
					}
				} else if (HasNearmv(ctx)) {
					ctx.refMvIdx_ = 1;
					for (int32 idx = 1; idx < 3; ++idx) {
						if (ctx.numMvFound > idx + 1) {
							const int32 drlMode = ctx.sd.DecodeSymbol(ctx.cdf.drlMode[ctx.drlCtxStack[idx]], 2);
							if (drlMode == 0) {
								ctx.refMvIdx_ = idx;
								break;
							}
							ctx.refMvIdx_ = idx + 1;
						}
					}
				}
				AssignMv(ctx, isCompound);
				ReadInterIntraMode(ctx, isCompound);
				if (!ctx.ok)
					return;
				ReadMotionMode(ctx, isCompound);
				if (!ctx.ok)
					return;
				ReadCompoundType(ctx, isCompound);
				if (!ctx.ok)
					return;
				if (ctx.interpFilterFrame == 3 /*SWITCHABLE*/) {
					for (int32 dir = 0; dir < (ctx.enableDualFilter ? 2 : 1); ++dir) {
						if (NeedsInterpFilter(ctx))
							ctx.interpFilterBlk[dir] =
								ctx.sd.DecodeSymbol(ctx.cdf.interpFilter[InterpFilterCtx(ctx, dir)], 3);
						else
							ctx.interpFilterBlk[dir] = 0; // EIGHTTAP
					}
					if (!ctx.enableDualFilter)
						ctx.interpFilterBlk[1] = ctx.interpFilterBlk[0];
				} else {
					ctx.interpFilterBlk[0] = ctx.interpFilterFrame;
					ctx.interpFilterBlk[1] = ctx.interpFilterFrame;
				}
			}

			// intra_block_mode_info (§5.11.22) : bloc INTRA dans une trame inter.
			void IntraBlockModeInfo(NkAv1Ctx &ctx) {
				ctx.refFrame[0] = kRefIntra;
				ctx.refFrame[1] = kRefNone;
				ctx.YMode = ctx.sd.DecodeSymbol(ctx.cdf.yMode[kSizeGroup[ctx.MiSize]], 13);
				IntraAngleInfoY(ctx);
				if (ctx.HasChroma) {
					const bool cflAllowed =
						(ctx.Lossless && GetPlaneResidualSize(ctx, ctx.MiSize, 1) == 0 /*BLOCK_4X4*/) ||
						(!ctx.Lossless && NkAv1Max(BlockWidthOf(ctx.MiSize), BlockHeightOf(ctx.MiSize)) <= 32);
					if (cflAllowed)
						ctx.UVMode = ctx.sd.DecodeSymbol(ctx.cdf.uvModeCflAllowed[ctx.YMode], 14);
					else
						ctx.UVMode = ctx.sd.DecodeSymbol(ctx.cdf.uvModeCflNotAllowed[ctx.YMode], 13);
					if (ctx.UVMode == NK_Av1YMode_UV_Cfl)
						ReadCflAlphas(ctx);
					IntraAngleInfoUV(ctx);
				}
				ctx.PaletteSizeY = 0;
				ctx.PaletteSizeUV = 0;
				const int32 bw = BlockWidthOf(ctx.MiSize), bh = BlockHeightOf(ctx.MiSize);
				if (ctx.MiSize >= 3 /*BLOCK_8X8*/ && bw <= 64 && bh <= 64 && ctx.fh->allowScreenContentTools) {
					const int32 bsizeCtx = kMiWidthLog2[ctx.MiSize] + kMiHeightLog2[ctx.MiSize] - 2;
					if (ctx.YMode == NK_Av1YMode_Dc) {
						const int32 hasPaletteY = ctx.sd.DecodeSymbol(ctx.cdf.paletteYMode[bsizeCtx][0], 2);
						if (hasPaletteY) {
							ctx.ok = false;
							ctx.err = "palette selectionnee (non implementee)";
							return;
						}
					}
					if (ctx.HasChroma && ctx.UVMode == NK_Av1YMode_Dc) {
						const int32 hasPaletteUv = ctx.sd.DecodeSymbol(ctx.cdf.paletteUvMode[0], 2);
						if (hasPaletteUv) {
							ctx.ok = false;
							ctx.err = "palette UV selectionnee (non implementee)";
							return;
						}
					}
				}
				FilterIntraModeInfo(ctx);
			}

			// inter_frame_mode_info (§5.11.18).
			void InterFrameModeInfo(NkAv1Ctx &ctx) {
				ctx.useIntrabc = false;
				ctx.leftRefFrame[0] =
					ctx.AvailL ? (int32)Grid(ctx.refFrames0, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1) : kRefIntra;
				ctx.aboveRefFrame[0] =
					ctx.AvailU ? (int32)Grid(ctx.refFrames0, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol) : kRefIntra;
				ctx.leftRefFrame[1] =
					ctx.AvailL ? (int32)Grid(ctx.refFrames1, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1) : kRefNone;
				ctx.aboveRefFrame[1] =
					ctx.AvailU ? (int32)Grid(ctx.refFrames1, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol) : kRefNone;
				ctx.leftIntra = ctx.leftRefFrame[0] <= kRefIntra;
				ctx.aboveIntra = ctx.aboveRefFrame[0] <= kRefIntra;
				ctx.leftSingle = ctx.leftRefFrame[1] <= kRefIntra;
				ctx.aboveSingle = ctx.aboveRefFrame[1] <= kRefIntra;
				ctx.skip_ = false;
				InterSegmentId(ctx, 1);
				ReadSkipMode(ctx);
				if (ctx.skipMode_)
					ctx.skip_ = true;
				else
					ReadSkip(ctx);
				if (!ctx.fh->seg.preSkipSegidPresent)
					InterSegmentId(ctx, 0);
				ctx.Lossless = ctx.fh->losslessArray[ctx.segmentId_];
				ReadCdef(ctx);
				ReadDeltaQIndex(ctx);
				ReadDeltaLf(ctx);
				ctx.ReadDeltas = false;
				ReadIsInter(ctx);
				if (ctx.isInter_)
					InterBlockModeInfo(ctx);
				else
					IntraBlockModeInfo(ctx);
			}

			void ModeInfo(NkAv1Ctx &ctx) {
				if (ctx.frameIsIntra)
					IntraFrameModeInfo(ctx);
				else
					InterFrameModeInfo(ctx);
			}
