/**
 * @file NkAv1DecoderInterMv.inl
 * @brief Décodeur AV1 : constantes et accesseurs du mode inter, et processus de prédiction des vecteurs de
 *        mouvement (§7.9 et §7.10 de la norme AOMedia).
 * @note Morceau de NkAv1Decoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// =========================================================================
			// INTER : constantes, accesseurs et processus §7.9/§7.10 (prediction de MV),
			// §5.11.x (syntaxe de bloc inter), §7.11.3 (compensation de mouvement).
			// Transcrits depuis la spec AOMedia, comme le pipeline intra.
			// =========================================================================
			// Types de trame de reference (§6.10.24) et modes Y inter (§6.10.23).
			constexpr int32 kRefNone = -1, kRefIntra = 0, kRefLast = 1, kRefLast2 = 2, kRefLast3 = 3, kRefGolden = 4,
							kRefBwd = 5, kRefAltRef2 = 6, kRefAltRef = 7;

			enum NkAv1InterYMode : int32 {
				NK_Av1InterYMode_Nearest_Mv = 14,
				NK_Av1InterYMode_Near_Mv = 15,
				NK_Av1InterYMode_Global_Mv = 16,
				NK_Av1InterYMode_New_Mv = 17,
				NK_Av1InterYMode_Nearest_Nearest_Mv = 18,
				NK_Av1InterYMode_Near_Near_Mv = 19,
				NK_Av1InterYMode_Nearest_New_Mv = 20,
				NK_Av1InterYMode_New_Nearest_Mv = 21,
				NK_Av1InterYMode_Near_New_Mv = 22,
				NK_Av1InterYMode_New_Near_Mv = 23,
				NK_Av1InterYMode_Global_Global_Mv = 24,
				NK_Av1InterYMode_New_New_Mv = 25
			};

			constexpr int32 kMvBorder = 128;
			constexpr int32 kRefCatLevel = 640;
			constexpr int32 kMaxFrameDistance = 31;
			constexpr int32 kGmIdentity = 0, kGmTranslation = 1, kGmRotzoom = 2, kGmAffine = 3;
			constexpr int32 kWarpedModelPrecBits = 16;
			constexpr int32 kCompoundAverage = 0, kCompoundDistance = 1, kCompoundDiffwtd = 2, kCompoundWedge = 3,
							kCompoundIntra = 4;
			constexpr int32 kMotionSimple = 0, kMotionObmc = 1, kMotionLocalwarp = 2;

			inline int32 BlockWidthOf(int32 sz) {
				return kNum4x4BlocksWide[sz] * 4;
			}

			inline int32 BlockHeightOf(int32 sz) {
				return kNum4x4BlocksHigh[sz] * 4;
			}

			inline int16 *MvsAt(NkAv1Ctx &ctx, int32 r, int32 c) {
				return &ctx.mvsGrid[((usize)r * (usize)ctx.gridStride + (usize)c) * 4];
			}

			inline int16 *MfMvAt(NkAv1Ctx &ctx, int32 ref, int32 y8, int32 x8) {
				return &ctx.motionFieldMvs[(((usize)(ref - 1) * (usize)ctx.mfH8 + (usize)y8) * (usize)ctx.mfW8 +
											(usize)x8) *
										   2];
			}

			inline int64 NkAv1Round2Signed64(int64 x, int32 n) {
				return x >= 0 ? NkAv1Round2Int64(x, n) : -NkAv1Round2Int64(-x, n);
			}

			// get_relative_dist (§5.9.3).
			inline int32 GetRelativeDist(const NkAv1SequenceHeader &seq, int32 a, int32 b) {
				if (!seq.enableOrderHint)
					return 0;
				int32 diff = a - b;
				const int32 m = 1 << (seq.orderHintBits - 1);
				diff = (diff & (m - 1)) - (diff & m);
				return diff;
			}

			// Slot DPB pour un type de reference (LAST..ALTREF).
			inline const NkAv1RefSlot *SlotFor(NkAv1Ctx &ctx, int32 refFrame) {
				if (!ctx.state || refFrame < kRefLast || refFrame > kRefAltRef)
					return nullptr;
				const int32 idx = ctx.fh->refFrameIdx[refFrame - kRefLast];
				if (idx < 0 || idx >= 8)
					return nullptr;
				return &ctx.state->refs[idx];
			}

			// is_scaled (§5.11.27).
			inline bool IsScaledRef(NkAv1Ctx &ctx, int32 refFrame) {
				const NkAv1RefSlot *slot = SlotFor(ctx, refFrame);
				if (!slot || !slot->valid)
					return false;
				const int32 xScale =
					(int32)(((int64)slot->upscaledWidth << 14) + (ctx.fh->frameWidth / 2)) / ctx.fh->frameWidth;
				const int32 yScale =
					(int32)(((int64)slot->frameHeight << 14) + (ctx.fh->frameHeight / 2)) / ctx.fh->frameHeight;
				return xScale != (1 << 14) || yScale != (1 << 14);
			}

			// Lower precision process (§7.10.2.10).
			void LowerMvPrecision(NkAv1Ctx &ctx, int32 *candMv) {
				if (ctx.allowHighPrecisionMv)
					return;
				for (int32 i = 0; i < 2; ++i) {
					if (ctx.forceIntegerMv) {
						const int32 a = NkAv1Abs(candMv[i]);
						const int32 aInt = (a + 3) >> 3;
						candMv[i] = (candMv[i] > 0) ? (aInt << 3) : -(aInt << 3);
					} else {
						if (candMv[i] & 1) {
							if (candMv[i] > 0)
								candMv[i]--;
							else
								candMv[i]++;
						}
					}
				}
			}

			// Setup global MV process (§7.10.2.1).
			void SetupGlobalMv(NkAv1Ctx &ctx, int32 refList, int32 *mv) {
				const int32 ref = ctx.refFrame[refList];
				int32 typ = kGmIdentity;
				if (ref != kRefIntra)
					typ = ctx.fh->gmType[ref];
				const int32 bw = BlockWidthOf(ctx.MiSize), bh = BlockHeightOf(ctx.MiSize);
				if (ref == kRefIntra || typ == kGmIdentity) {
					mv[0] = 0;
					mv[1] = 0;
				} else if (typ == kGmTranslation) {
					mv[0] = ctx.fh->gmParams[ref][0] >> (kWarpedModelPrecBits - 3);
					mv[1] = ctx.fh->gmParams[ref][1] >> (kWarpedModelPrecBits - 3);
				} else {
					const int32 x = ctx.MiCol * 4 + bw / 2 - 1;
					const int32 y = ctx.MiRow * 4 + bh / 2 - 1;
					const int64 xc = (int64)(ctx.fh->gmParams[ref][2] - (1 << kWarpedModelPrecBits)) * x +
									 (int64)ctx.fh->gmParams[ref][3] * y + ctx.fh->gmParams[ref][0];
					const int64 yc = (int64)ctx.fh->gmParams[ref][4] * x +
									 (int64)(ctx.fh->gmParams[ref][5] - (1 << kWarpedModelPrecBits)) * y +
									 ctx.fh->gmParams[ref][1];
					if (ctx.allowHighPrecisionMv) {
						mv[0] = (int32)NkAv1Round2Signed64(yc, kWarpedModelPrecBits - 3);
						mv[1] = (int32)NkAv1Round2Signed64(xc, kWarpedModelPrecBits - 3);
					} else {
						mv[0] = (int32)NkAv1Round2Signed64(yc, kWarpedModelPrecBits - 2) * 2;
						mv[1] = (int32)NkAv1Round2Signed64(xc, kWarpedModelPrecBits - 2) * 2;
					}
				}
				LowerMvPrecision(ctx, mv);
			}

			inline bool HasNewmvMode(int32 mode) {
				return mode == NK_Av1InterYMode_New_Mv || mode == NK_Av1InterYMode_New_New_Mv ||
					   mode == NK_Av1InterYMode_Near_New_Mv || mode == NK_Av1InterYMode_New_Near_Mv ||
					   mode == NK_Av1InterYMode_Nearest_New_Mv || mode == NK_Av1InterYMode_New_Nearest_Mv;
			}

			// Search stack process (§7.10.2.8).
			void SearchStack(NkAv1Ctx &ctx, int32 mvRow, int32 mvCol, int32 candList, int32 weight) {
				const int32 candMode = Grid(ctx.yModes, ctx.gridStride, mvRow, mvCol);
				const int32 candSize = Grid(ctx.miSizes, ctx.gridStride, mvRow, mvCol);
				const bool large = NkAv1Min(BlockWidthOf(candSize), BlockHeightOf(candSize)) >= 8;
				int32 candMv[2];
				if ((candMode == NK_Av1InterYMode_Global_Mv || candMode == NK_Av1InterYMode_Global_Global_Mv) &&
					ctx.fh->gmType[ctx.refFrame[0]] > kGmTranslation && large) {
					candMv[0] = ctx.globalMvs[0][0];
					candMv[1] = ctx.globalMvs[0][1];
				} else {
					const int16 *m = MvsAt(ctx, mvRow, mvCol);
					candMv[0] = m[candList * 2 + 0];
					candMv[1] = m[candList * 2 + 1];
				}
				LowerMvPrecision(ctx, candMv);
				if (HasNewmvMode(candMode))
					++ctx.newMvCount;
				ctx.foundMatch = 1;
				for (int32 idx = 0; idx < ctx.numMvFound; ++idx) {
					if (candMv[0] == ctx.refStackMv[idx][0][0] && candMv[1] == ctx.refStackMv[idx][0][1]) {
						ctx.weightStack[idx] += weight;
						return;
					}
				}
				if (ctx.numMvFound < 8) {
					ctx.refStackMv[ctx.numMvFound][0][0] = candMv[0];
					ctx.refStackMv[ctx.numMvFound][0][1] = candMv[1];
					ctx.weightStack[ctx.numMvFound] = weight;
					++ctx.numMvFound;
				}
			}

			// Compound search stack process (§7.10.2.9).
			void CompoundSearchStack(NkAv1Ctx &ctx, int32 mvRow, int32 mvCol, int32 weight) {
				const int16 *m = MvsAt(ctx, mvRow, mvCol);
				int32 candMvs[2][2] = {{m[0], m[1]}, {m[2], m[3]}};
				const int32 candMode = Grid(ctx.yModes, ctx.gridStride, mvRow, mvCol);
				if (candMode == NK_Av1InterYMode_Global_Global_Mv) {
					for (int32 refList = 0; refList < 2; ++refList) {
						if (ctx.fh->gmType[ctx.refFrame[refList]] > kGmTranslation) {
							candMvs[refList][0] = ctx.globalMvs[refList][0];
							candMvs[refList][1] = ctx.globalMvs[refList][1];
						}
					}
				}
				LowerMvPrecision(ctx, candMvs[0]);
				LowerMvPrecision(ctx, candMvs[1]);
				ctx.foundMatch = 1;
				for (int32 idx = 0; idx < ctx.numMvFound; ++idx) {
					if (candMvs[0][0] == ctx.refStackMv[idx][0][0] && candMvs[0][1] == ctx.refStackMv[idx][0][1] &&
						candMvs[1][0] == ctx.refStackMv[idx][1][0] && candMvs[1][1] == ctx.refStackMv[idx][1][1]) {
						ctx.weightStack[idx] += weight;
						if (HasNewmvMode(candMode))
							++ctx.newMvCount;
						return;
					}
				}
				if (ctx.numMvFound < 8) {
					for (int32 i = 0; i < 2; ++i) {
						ctx.refStackMv[ctx.numMvFound][i][0] = candMvs[i][0];
						ctx.refStackMv[ctx.numMvFound][i][1] = candMvs[i][1];
					}
					ctx.weightStack[ctx.numMvFound] = weight;
					++ctx.numMvFound;
				}
				if (HasNewmvMode(candMode))
					++ctx.newMvCount;
			}

			// Add reference motion vector process (§7.10.2.7).
			void AddRefMvCandidate(NkAv1Ctx &ctx, int32 mvRow, int32 mvCol, bool isCompound, int32 weight) {
				if (!Grid(ctx.isInters, ctx.gridStride, mvRow, mvCol))
					return;
				if (!isCompound) {
					for (int32 candList = 0; candList < 2; ++candList) {
						const int32 candRef = (candList == 0)
												  ? (int32)Grid(ctx.refFrames0, ctx.gridStride, mvRow, mvCol)
												  : (int32)Grid(ctx.refFrames1, ctx.gridStride, mvRow, mvCol);
						if (candRef == ctx.refFrame[0])
							SearchStack(ctx, mvRow, mvCol, candList, weight);
					}
				} else {
					if ((int32)Grid(ctx.refFrames0, ctx.gridStride, mvRow, mvCol) == ctx.refFrame[0] &&
						(int32)Grid(ctx.refFrames1, ctx.gridStride, mvRow, mvCol) == ctx.refFrame[1])
						CompoundSearchStack(ctx, mvRow, mvCol, weight);
				}
			}

			// Scan row process (§7.10.2.2).
			void ScanRow(NkAv1Ctx &ctx, int32 deltaRow, bool isCompound) {
				const int32 bw4 = kNum4x4BlocksWide[ctx.MiSize];
				const int32 end4 = NkAv1Min(NkAv1Min(bw4, ctx.miCols - ctx.MiCol), 16);
				int32 deltaCol = 0;
				const bool useStep16 = bw4 >= 16;
				if (NkAv1Abs(deltaRow) > 1) {
					deltaRow += ctx.MiRow & 1;
					deltaCol = 1 - (ctx.MiCol & 1);
				}
				int32 i = 0;
				while (i < end4) {
					const int32 mvRow = ctx.MiRow + deltaRow;
					const int32 mvCol = ctx.MiCol + deltaCol + i;
					if (!IsInside(ctx, mvRow, mvCol))
						break;
					int32 len =
						NkAv1Min(bw4, (int32)kNum4x4BlocksWide[(int32)Grid(ctx.miSizes, ctx.gridStride, mvRow, mvCol)]);
					if (NkAv1Abs(deltaRow) > 1)
						len = NkAv1Max(2, len);
					if (useStep16)
						len = NkAv1Max(4, len);
					AddRefMvCandidate(ctx, mvRow, mvCol, isCompound, len * 2);
					i += len;
				}
			}

			// Scan col process (§7.10.2.3).
			void ScanCol(NkAv1Ctx &ctx, int32 deltaCol, bool isCompound) {
				const int32 bh4 = kNum4x4BlocksHigh[ctx.MiSize];
				const int32 end4 = NkAv1Min(NkAv1Min(bh4, ctx.miRows - ctx.MiRow), 16);
				int32 deltaRow = 0;
				const bool useStep16 = bh4 >= 16;
				if (NkAv1Abs(deltaCol) > 1) {
					deltaRow = 1 - (ctx.MiRow & 1);
					deltaCol += ctx.MiCol & 1;
				}
				int32 i = 0;
				while (i < end4) {
					const int32 mvRow = ctx.MiRow + deltaRow + i;
					const int32 mvCol = ctx.MiCol + deltaCol;
					if (!IsInside(ctx, mvRow, mvCol))
						break;
					int32 len =
						NkAv1Min(bh4, (int32)kNum4x4BlocksHigh[(int32)Grid(ctx.miSizes, ctx.gridStride, mvRow, mvCol)]);
					if (NkAv1Abs(deltaCol) > 1)
						len = NkAv1Max(2, len);
					if (useStep16)
						len = NkAv1Max(4, len);
					AddRefMvCandidate(ctx, mvRow, mvCol, isCompound, len * 2);
					i += len;
				}
			}

			// Scan point process (§7.10.2.4).
			void ScanPoint(NkAv1Ctx &ctx, int32 deltaRow, int32 deltaCol, bool isCompound) {
				const int32 mvRow = ctx.MiRow + deltaRow;
				const int32 mvCol = ctx.MiCol + deltaCol;
				if (IsInside(ctx, mvRow, mvCol) && ctx.refWritten[(usize)mvRow * (usize)ctx.gridStride + (usize)mvCol])
					AddRefMvCandidate(ctx, mvRow, mvCol, isCompound, 4);
			}

			// Temporal sample process (§7.10.2.6).
			void AddTplRefMv(NkAv1Ctx &ctx, int32 deltaRow, int32 deltaCol, bool isCompound) {
				const int32 mvRow = (ctx.MiRow + deltaRow) | 1;
				const int32 mvCol = (ctx.MiCol + deltaCol) | 1;
				if (!IsInside(ctx, mvRow, mvCol))
					return;
				const int32 x8 = mvCol >> 1;
				const int32 y8 = mvRow >> 1;
				if (deltaRow == 0 && deltaCol == 0)
					ctx.zeroMvContext = 1;
				if (!isCompound) {
					const int16 *src = MfMvAt(ctx, ctx.refFrame[0], y8, x8);
					int32 candMv[2] = {src[0], src[1]};
					if (candMv[0] == (int32)(int16)(-(1 << 15)))
						return;
					LowerMvPrecision(ctx, candMv);
					if (deltaRow == 0 && deltaCol == 0) {
						if (NkAv1Abs(candMv[0] - ctx.globalMvs[0][0]) >= 16 ||
							NkAv1Abs(candMv[1] - ctx.globalMvs[0][1]) >= 16)
							ctx.zeroMvContext = 1;
						else
							ctx.zeroMvContext = 0;
					}
					int32 idx;
					for (idx = 0; idx < ctx.numMvFound; ++idx) {
						if (candMv[0] == ctx.refStackMv[idx][0][0] && candMv[1] == ctx.refStackMv[idx][0][1])
							break;
					}
					if (idx < ctx.numMvFound) {
						ctx.weightStack[idx] += 2;
					} else if (ctx.numMvFound < 8) {
						ctx.refStackMv[ctx.numMvFound][0][0] = candMv[0];
						ctx.refStackMv[ctx.numMvFound][0][1] = candMv[1];
						ctx.weightStack[ctx.numMvFound] = 2;
						++ctx.numMvFound;
					}
				} else {
					const int16 *src0 = MfMvAt(ctx, ctx.refFrame[0], y8, x8);
					int32 candMv0[2] = {src0[0], src0[1]};
					if (candMv0[0] == (int32)(int16)(-(1 << 15)))
						return;
					const int16 *src1 = MfMvAt(ctx, ctx.refFrame[1], y8, x8);
					int32 candMv1[2] = {src1[0], src1[1]};
					if (candMv1[0] == (int32)(int16)(-(1 << 15)))
						return;
					LowerMvPrecision(ctx, candMv0);
					LowerMvPrecision(ctx, candMv1);
					if (deltaRow == 0 && deltaCol == 0) {
						if (NkAv1Abs(candMv0[0] - ctx.globalMvs[0][0]) >= 16 ||
							NkAv1Abs(candMv0[1] - ctx.globalMvs[0][1]) >= 16 ||
							NkAv1Abs(candMv1[0] - ctx.globalMvs[1][0]) >= 16 ||
							NkAv1Abs(candMv1[1] - ctx.globalMvs[1][1]) >= 16)
							ctx.zeroMvContext = 1;
						else
							ctx.zeroMvContext = 0;
					}
					int32 idx;
					for (idx = 0; idx < ctx.numMvFound; ++idx) {
						if (candMv0[0] == ctx.refStackMv[idx][0][0] && candMv0[1] == ctx.refStackMv[idx][0][1] &&
							candMv1[0] == ctx.refStackMv[idx][1][0] && candMv1[1] == ctx.refStackMv[idx][1][1])
							break;
					}
					if (idx < ctx.numMvFound) {
						ctx.weightStack[idx] += 2;
					} else if (ctx.numMvFound < 8) {
						ctx.refStackMv[ctx.numMvFound][0][0] = candMv0[0];
						ctx.refStackMv[ctx.numMvFound][0][1] = candMv0[1];
						ctx.refStackMv[ctx.numMvFound][1][0] = candMv1[0];
						ctx.refStackMv[ctx.numMvFound][1][1] = candMv1[1];
						ctx.weightStack[ctx.numMvFound] = 2;
						++ctx.numMvFound;
					}
				}
			}

			// Temporal scan process (§7.10.2.5).
			void TemporalScan(NkAv1Ctx &ctx, bool isCompound) {
				const int32 bw4 = kNum4x4BlocksWide[ctx.MiSize];
				const int32 bh4 = kNum4x4BlocksHigh[ctx.MiSize];
				const int32 stepW4 = (bw4 >= 16) ? 4 : 2;
				const int32 stepH4 = (bh4 >= 16) ? 4 : 2;
				for (int32 deltaRow = 0; deltaRow < NkAv1Min(bh4, 16); deltaRow += stepH4)
					for (int32 deltaCol = 0; deltaCol < NkAv1Min(bw4, 16); deltaCol += stepW4)
						AddTplRefMv(ctx, deltaRow, deltaCol, isCompound);
				const bool allowExtension = (bh4 >= kNum4x4BlocksHigh[3 /*BLOCK_8X8*/]) &&
											(bh4 < kNum4x4BlocksHigh[12 /*BLOCK_64X64*/]) &&
											(bw4 >= kNum4x4BlocksWide[3]) && (bw4 < kNum4x4BlocksWide[12]);
				if (allowExtension) {
					const int32 tplSamplePos[3][2] = {{bh4, -2}, {bh4, bw4}, {bh4 - 2, bw4}};
					for (int32 i = 0; i < 3; ++i) {
						const int32 deltaRow = tplSamplePos[i][0];
						const int32 deltaCol = tplSamplePos[i][1];
						const int32 row = (ctx.MiRow & 15) + deltaRow;
						const int32 col = (ctx.MiCol & 15) + deltaCol;
						if (row >= 0 && row < 16 && col >= 0 && col < 16)
							AddTplRefMv(ctx, deltaRow, deltaCol, isCompound);
					}
				}
			}

			// Sorting process (§7.10.2.11) : tri stable a bulles comme la spec.
			void SortStack(NkAv1Ctx &ctx, int32 start, int32 end, bool isCompound) {
				while (end > start) {
					int32 newEnd = start;
					for (int32 idx = start + 1; idx < end; ++idx) {
						if (ctx.weightStack[idx - 1] < ctx.weightStack[idx]) {
							const int32 tw = ctx.weightStack[idx - 1];
							ctx.weightStack[idx - 1] = ctx.weightStack[idx];
							ctx.weightStack[idx] = tw;
							for (int32 list = 0; list < 1 + (isCompound ? 1 : 0); ++list) {
								for (int32 comp = 0; comp < 2; ++comp) {
									const int32 tv = ctx.refStackMv[idx - 1][list][comp];
									ctx.refStackMv[idx - 1][list][comp] = ctx.refStackMv[idx][list][comp];
									ctx.refStackMv[idx][list][comp] = tv;
								}
							}
							newEnd = idx;
						}
					}
					end = newEnd;
				}
			}

			// Add extra MV candidate process (§7.10.2.13).
			void AddExtraMvCandidate(NkAv1Ctx &ctx, int32 mvRow, int32 mvCol, bool isCompound, int32 refIdMvs[2][2][2],
									 int32 refIdCount[2], int32 refDiffMvs[2][2][2], int32 refDiffCount[2]) {
				if (isCompound) {
					for (int32 candList = 0; candList < 2; ++candList) {
						const int32 candRef = (candList == 0)
												  ? (int32)Grid(ctx.refFrames0, ctx.gridStride, mvRow, mvCol)
												  : (int32)Grid(ctx.refFrames1, ctx.gridStride, mvRow, mvCol);
						if (candRef > kRefIntra) {
							for (int32 list = 0; list < 2; ++list) {
								const int16 *m = MvsAt(ctx, mvRow, mvCol);
								int32 candMv[2] = {m[candList * 2 + 0], m[candList * 2 + 1]};
								if (candRef == ctx.refFrame[list] && refIdCount[list] < 2) {
									refIdMvs[list][refIdCount[list]][0] = candMv[0];
									refIdMvs[list][refIdCount[list]][1] = candMv[1];
									++refIdCount[list];
								} else if (refDiffCount[list] < 2) {
									if (ctx.fh->refFrameSignBias[candRef] !=
										ctx.fh->refFrameSignBias[ctx.refFrame[list]]) {
										candMv[0] *= -1;
										candMv[1] *= -1;
									}
									refDiffMvs[list][refDiffCount[list]][0] = candMv[0];
									refDiffMvs[list][refDiffCount[list]][1] = candMv[1];
									++refDiffCount[list];
								}
							}
						}
					}
				} else {
					for (int32 candList = 0; candList < 2; ++candList) {
						const int32 candRef = (candList == 0)
												  ? (int32)Grid(ctx.refFrames0, ctx.gridStride, mvRow, mvCol)
												  : (int32)Grid(ctx.refFrames1, ctx.gridStride, mvRow, mvCol);
						if (candRef > kRefIntra) {
							const int16 *m = MvsAt(ctx, mvRow, mvCol);
							int32 candMv[2] = {m[candList * 2 + 0], m[candList * 2 + 1]};
							if (ctx.fh->refFrameSignBias[candRef] != ctx.fh->refFrameSignBias[ctx.refFrame[0]]) {
								candMv[0] *= -1;
								candMv[1] *= -1;
							}
							int32 idx;
							for (idx = 0; idx < ctx.numMvFound; ++idx) {
								if (candMv[0] == ctx.refStackMv[idx][0][0] && candMv[1] == ctx.refStackMv[idx][0][1])
									break;
							}
							if (idx == ctx.numMvFound) {
								ctx.refStackMv[idx][0][0] = candMv[0];
								ctx.refStackMv[idx][0][1] = candMv[1];
								ctx.weightStack[idx] = 2;
								++ctx.numMvFound;
							}
						}
					}
				}
			}

			// Extra search process (§7.10.2.12).
			void ExtraSearch(NkAv1Ctx &ctx, bool isCompound) {
				int32 refIdMvs[2][2][2], refIdCount[2] = {0, 0};
				int32 refDiffMvs[2][2][2], refDiffCount[2] = {0, 0};
				int32 w4 = NkAv1Min(16, (int32)kNum4x4BlocksWide[ctx.MiSize]);
				int32 h4 = NkAv1Min(16, (int32)kNum4x4BlocksHigh[ctx.MiSize]);
				w4 = NkAv1Min(w4, ctx.miCols - ctx.MiCol);
				h4 = NkAv1Min(h4, ctx.miRows - ctx.MiRow);
				const int32 num4x4 = NkAv1Min(w4, h4);
				for (int32 pass = 0; pass < 2; ++pass) {
					int32 idx = 0;
					while (idx < num4x4 && ctx.numMvFound < 2) {
						int32 mvRow, mvCol;
						if (pass == 0) {
							mvRow = ctx.MiRow - 1;
							mvCol = ctx.MiCol + idx;
						} else {
							mvRow = ctx.MiRow + idx;
							mvCol = ctx.MiCol - 1;
						}
						if (!IsInside(ctx, mvRow, mvCol))
							break;
						AddExtraMvCandidate(ctx, mvRow, mvCol, isCompound, refIdMvs, refIdCount, refDiffMvs,
											refDiffCount);
						if (pass == 0)
							idx += kNum4x4BlocksWide[(int32)Grid(ctx.miSizes, ctx.gridStride, mvRow, mvCol)];
						else
							idx += kNum4x4BlocksHigh[(int32)Grid(ctx.miSizes, ctx.gridStride, mvRow, mvCol)];
					}
				}
				if (isCompound) {
					int32 combinedMvs[2][2][2];
					for (int32 list = 0; list < 2; ++list) {
						int32 compCount = 0;
						for (int32 idx = 0; idx < refIdCount[list]; ++idx) {
							combinedMvs[compCount][list][0] = refIdMvs[list][idx][0];
							combinedMvs[compCount][list][1] = refIdMvs[list][idx][1];
							++compCount;
						}
						for (int32 idx = 0; idx < refDiffCount[list] && compCount < 2; ++idx) {
							combinedMvs[compCount][list][0] = refDiffMvs[list][idx][0];
							combinedMvs[compCount][list][1] = refDiffMvs[list][idx][1];
							++compCount;
						}
						while (compCount < 2) {
							combinedMvs[compCount][list][0] = ctx.globalMvs[list][0];
							combinedMvs[compCount][list][1] = ctx.globalMvs[list][1];
							++compCount;
						}
					}
					if (ctx.numMvFound == 1) {
						if (combinedMvs[0][0][0] == ctx.refStackMv[0][0][0] &&
							combinedMvs[0][0][1] == ctx.refStackMv[0][0][1] &&
							combinedMvs[0][1][0] == ctx.refStackMv[0][1][0] &&
							combinedMvs[0][1][1] == ctx.refStackMv[0][1][1]) {
							ctx.refStackMv[ctx.numMvFound][0][0] = combinedMvs[1][0][0];
							ctx.refStackMv[ctx.numMvFound][0][1] = combinedMvs[1][0][1];
							ctx.refStackMv[ctx.numMvFound][1][0] = combinedMvs[1][1][0];
							ctx.refStackMv[ctx.numMvFound][1][1] = combinedMvs[1][1][1];
						} else {
							ctx.refStackMv[ctx.numMvFound][0][0] = combinedMvs[0][0][0];
							ctx.refStackMv[ctx.numMvFound][0][1] = combinedMvs[0][0][1];
							ctx.refStackMv[ctx.numMvFound][1][0] = combinedMvs[0][1][0];
							ctx.refStackMv[ctx.numMvFound][1][1] = combinedMvs[0][1][1];
						}
						ctx.weightStack[ctx.numMvFound] = 2;
						++ctx.numMvFound;
					} else {
						for (int32 idx = 0; idx < 2; ++idx) {
							ctx.refStackMv[ctx.numMvFound][0][0] = combinedMvs[idx][0][0];
							ctx.refStackMv[ctx.numMvFound][0][1] = combinedMvs[idx][0][1];
							ctx.refStackMv[ctx.numMvFound][1][0] = combinedMvs[idx][1][0];
							ctx.refStackMv[ctx.numMvFound][1][1] = combinedMvs[idx][1][1];
							ctx.weightStack[ctx.numMvFound] = 2;
							++ctx.numMvFound;
						}
					}
				} else {
					for (int32 idx = ctx.numMvFound; idx < 2; ++idx) {
						ctx.refStackMv[idx][0][0] = ctx.globalMvs[0][0];
						ctx.refStackMv[idx][0][1] = ctx.globalMvs[0][1];
					}
				}
			}

			// clamp_mv_row / clamp_mv_col (§5.11.53/54).
			inline int32 ClampMvRow(NkAv1Ctx &ctx, int32 mvec, int32 border) {
				const int32 bh4 = kNum4x4BlocksHigh[ctx.MiSize];
				const int32 mbToTopEdge = -((ctx.MiRow * 4) * 8);
				const int32 mbToBottomEdge = ((ctx.miRows - bh4 - ctx.MiRow) * 4) * 8;
				return NkAv1Clip3(mbToTopEdge - border, mbToBottomEdge + border, mvec);
			}

			inline int32 ClampMvCol(NkAv1Ctx &ctx, int32 mvec, int32 border) {
				const int32 bw4 = kNum4x4BlocksWide[ctx.MiSize];
				const int32 mbToLeftEdge = -((ctx.MiCol * 4) * 8);
				const int32 mbToRightEdge = ((ctx.miCols - bw4 - ctx.MiCol) * 4) * 8;
				return NkAv1Clip3(mbToLeftEdge - border, mbToRightEdge + border, mvec);
			}

			// Context and clamping process (§7.10.2.14).
			void ContextAndClamping(NkAv1Ctx &ctx, bool isCompound, int32 numNew) {
				const int32 bw = BlockWidthOf(ctx.MiSize), bh = BlockHeightOf(ctx.MiSize);
				const int32 numLists = isCompound ? 2 : 1;
				for (int32 idx = 0; idx < ctx.numMvFound; ++idx) {
					int32 z = 0;
					if (idx + 1 < ctx.numMvFound) {
						const int32 w0 = ctx.weightStack[idx];
						const int32 w1 = ctx.weightStack[idx + 1];
						if (w0 >= kRefCatLevel) {
							if (w1 < kRefCatLevel)
								z = 1;
						} else {
							z = 2;
						}
					}
					ctx.drlCtxStack[idx] = z;
				}
				for (int32 list = 0; list < numLists; ++list) {
					for (int32 idx = 0; idx < ctx.numMvFound; ++idx) {
						ctx.refStackMv[idx][list][0] =
							ClampMvRow(ctx, ctx.refStackMv[idx][list][0], kMvBorder + bh * 8);
						ctx.refStackMv[idx][list][1] =
							ClampMvCol(ctx, ctx.refStackMv[idx][list][1], kMvBorder + bw * 8);
					}
				}
				if (ctx.closeMatches == 0) {
					ctx.newMvContext = NkAv1Min(ctx.totalMatches, 1);
					ctx.refMvContext = ctx.totalMatches;
				} else if (ctx.closeMatches == 1) {
					ctx.newMvContext = 3 - NkAv1Min(numNew, 1);
					ctx.refMvContext = 2 + ctx.totalMatches;
				} else {
					ctx.newMvContext = 5 - NkAv1Min(numNew, 1);
					ctx.refMvContext = 5;
				}
			}

			// Find MV stack process (§7.10.2).
			void FindMvStack(NkAv1Ctx &ctx, bool isCompound) {
				const int32 bw4 = kNum4x4BlocksWide[ctx.MiSize];
				const int32 bh4 = kNum4x4BlocksHigh[ctx.MiSize];
				ctx.numMvFound = 0;
				ctx.newMvCount = 0;
				SetupGlobalMv(ctx, 0, ctx.globalMvs[0]);
				if (isCompound)
					SetupGlobalMv(ctx, 1, ctx.globalMvs[1]);
				ctx.foundMatch = 0;
				ScanRow(ctx, -1, isCompound);
				int32 foundAboveMatch = ctx.foundMatch;
				ctx.foundMatch = 0;
				ScanCol(ctx, -1, isCompound);
				int32 foundLeftMatch = ctx.foundMatch;
				ctx.foundMatch = 0;
				if (NkAv1Max(bw4, bh4) <= 16)
					ScanPoint(ctx, -1, bw4, isCompound);
				if (ctx.foundMatch)
					foundAboveMatch = 1;
				ctx.closeMatches = foundAboveMatch + foundLeftMatch;
				const int32 numNearest = ctx.numMvFound;
				const int32 numNew = ctx.newMvCount;
				if (numNearest > 0) {
					for (int32 idx = 0; idx < numNearest; ++idx)
						ctx.weightStack[idx] += kRefCatLevel;
				}
				ctx.zeroMvContext = 0;
				if (ctx.useRefFrameMvsFrame)
					TemporalScan(ctx, isCompound);
				ctx.foundMatch = 0;
				ScanPoint(ctx, -1, -1, isCompound);
				if (ctx.foundMatch)
					foundAboveMatch = 1;
				ctx.foundMatch = 0;
				ScanRow(ctx, -3, isCompound);
				if (ctx.foundMatch)
					foundAboveMatch = 1;
				ctx.foundMatch = 0;
				ScanCol(ctx, -3, isCompound);
				if (ctx.foundMatch)
					foundLeftMatch = 1;
				ctx.foundMatch = 0;
				if (bh4 > 1) {
					ScanRow(ctx, -5, isCompound);
					if (ctx.foundMatch)
						foundAboveMatch = 1;
					ctx.foundMatch = 0;
				}
				if (bw4 > 1) {
					ScanCol(ctx, -5, isCompound);
					if (ctx.foundMatch)
						foundLeftMatch = 1;
					ctx.foundMatch = 0;
				}
				ctx.totalMatches = foundAboveMatch + foundLeftMatch;
				SortStack(ctx, 0, numNearest, isCompound);
				SortStack(ctx, numNearest, ctx.numMvFound, isCompound);
				if (ctx.numMvFound < 2)
					ExtraSearch(ctx, isCompound);
				ContextAndClamping(ctx, isCompound, numNew);
			}

			// Has overlappable candidates process (§7.10.3).
			bool HasOverlappableCandidates(NkAv1Ctx &ctx) {
				if (ctx.AvailU) {
					const int32 w4 = kNum4x4BlocksWide[ctx.MiSize];
					for (int32 x4 = ctx.MiCol; x4 < NkAv1Min(ctx.miCols, ctx.MiCol + w4); x4 += 2) {
						if ((int32)Grid(ctx.refFrames0, ctx.gridStride, ctx.MiRow - 1, x4 | 1) > kRefIntra)
							return true;
					}
				}
				if (ctx.AvailL) {
					const int32 h4 = kNum4x4BlocksHigh[ctx.MiSize];
					for (int32 y4 = ctx.MiRow; y4 < NkAv1Min(ctx.miRows, ctx.MiRow + h4); y4 += 2) {
						if ((int32)Grid(ctx.refFrames0, ctx.gridStride, y4 | 1, ctx.MiCol - 1) > kRefIntra)
							return true;
					}
				}
				return false;
			}

			// Find warp samples process (§7.10.4) : on ne garde que NumSamples (le warp
			// local lui-meme est refuse proprement s'il est SELECTIONNE ; mais le COMPTE
			// influence quel element de syntaxe est lu dans read_motion_mode).
			void AddWarpSample(NkAv1Ctx &ctx, int32 deltaRow, int32 deltaCol) {
				if (ctx.numSamplesScanned >= 8 /*LEAST_SQUARES_SAMPLES_MAX*/)
					return;
				const int32 mvRow = ctx.MiRow + deltaRow;
				const int32 mvCol = ctx.MiCol + deltaCol;
				if (!IsInside(ctx, mvRow, mvCol))
					return;
				if (!ctx.refWritten[(usize)mvRow * (usize)ctx.gridStride + (usize)mvCol])
					return;
				if ((int32)Grid(ctx.refFrames0, ctx.gridStride, mvRow, mvCol) != ctx.refFrame[0])
					return;
				if ((int32)Grid(ctx.refFrames1, ctx.gridStride, mvRow, mvCol) != kRefNone)
					return;
				const int32 candSz = Grid(ctx.miSizes, ctx.gridStride, mvRow, mvCol);
				const int32 candW4 = kNum4x4BlocksWide[candSz];
				const int32 candH4 = kNum4x4BlocksHigh[candSz];
				const int32 candRow = mvRow & ~(candH4 - 1);
				const int32 candCol = mvCol & ~(candW4 - 1);
				const int32 threshold =
					NkAv1Clip3(16, 112, NkAv1Max(BlockWidthOf(ctx.MiSize), BlockHeightOf(ctx.MiSize)));
				const int16 *m = MvsAt(ctx, candRow, candCol);
				const int32 mvDiffRow = NkAv1Abs((int32)m[0] - ctx.mvBlk[0][0]);
				const int32 mvDiffCol = NkAv1Abs((int32)m[1] - ctx.mvBlk[0][1]);
				const bool valid = (mvDiffRow + mvDiffCol) <= threshold;
				const int32 midY = candRow * 4 + candH4 * 2 - 1;
				const int32 midX = candCol * 4 + candW4 * 2 - 1;
				int32 cand[4];
				cand[0] = midY * 8;
				cand[1] = midX * 8;
				cand[2] = midY * 8 + (int32)m[0];
				cand[3] = midX * 8 + (int32)m[1];
				++ctx.numSamplesScanned;
				if (!valid && ctx.numSamplesScanned > 1)
					return;
				for (int32 j = 0; j < 4; ++j)
					ctx.candList[ctx.numSamples][j] = cand[j];
				if (valid)
					++ctx.numSamples;
			}

			void FindWarpSamples(NkAv1Ctx &ctx) {
				ctx.numSamples = 0;
				ctx.numSamplesScanned = 0;
				const int32 w4 = kNum4x4BlocksWide[ctx.MiSize];
				const int32 h4 = kNum4x4BlocksHigh[ctx.MiSize];
				int32 doTopLeft = 1, doTopRight = 1;
				if (ctx.AvailU) {
					const int32 srcSize = Grid(ctx.miSizes, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol);
					const int32 srcW = kNum4x4BlocksWide[srcSize];
					if (w4 <= srcW) {
						const int32 colOffset = -(ctx.MiCol & (srcW - 1));
						if (colOffset < 0)
							doTopLeft = 0;
						if (colOffset + srcW > w4)
							doTopRight = 0;
						AddWarpSample(ctx, -1, 0);
					} else {
						int32 miStep;
						for (int32 i = 0; i < NkAv1Min(w4, ctx.miCols - ctx.MiCol); i += miStep) {
							const int32 srcSize2 = Grid(ctx.miSizes, ctx.gridStride, ctx.MiRow - 1, ctx.MiCol + i);
							const int32 srcW2 = kNum4x4BlocksWide[srcSize2];
							miStep = NkAv1Min(w4, srcW2);
							AddWarpSample(ctx, -1, i);
						}
					}
				}
				if (ctx.AvailL) {
					const int32 srcSize = Grid(ctx.miSizes, ctx.gridStride, ctx.MiRow, ctx.MiCol - 1);
					const int32 srcH = kNum4x4BlocksHigh[srcSize];
					if (h4 <= srcH) {
						const int32 rowOffset = -(ctx.MiRow & (srcH - 1));
						if (rowOffset < 0)
							doTopLeft = 0;
						AddWarpSample(ctx, 0, -1);
					} else {
						int32 miStep;
						for (int32 i = 0; i < NkAv1Min(h4, ctx.miRows - ctx.MiRow); i += miStep) {
							const int32 srcSize2 = Grid(ctx.miSizes, ctx.gridStride, ctx.MiRow + i, ctx.MiCol - 1);
							const int32 srcH2 = kNum4x4BlocksHigh[srcSize2];
							miStep = NkAv1Min(h4, srcH2);
							AddWarpSample(ctx, i, -1);
						}
					}
				}
				if (doTopLeft)
					AddWarpSample(ctx, -1, -1);
				if (doTopRight) {
					if (NkAv1Max(w4, h4) <= 16)
						AddWarpSample(ctx, -1, w4);
				}
				if (ctx.numSamples == 0 && ctx.numSamplesScanned > 0)
					ctx.numSamples = 1;
			}
