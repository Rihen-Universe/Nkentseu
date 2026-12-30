/**
 * @file NkAv1DecoderFilters.inl
 * @brief Décodeur AV1 : décodage d'une tuile (§5.11.2 et §5.11.3), filtre de boucle, CDEF et champ de
 *        mouvement.
 * @note Morceau de NkAv1Decoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// =========================================================================
			// decode_tile / frame-level driver (§5.11.2 / §5.11.3).
			// =========================================================================
			void ClearAboveContext(NkAv1Ctx &ctx) {
				for (int32 p = 0; p < 3; ++p) {
					for (usize i = 0; i < ctx.aboveLevel[p].Size(); ++i) {
						ctx.aboveLevel[p][i] = 0;
						ctx.aboveDc[p][i] = 0;
					}
				}
				for (usize i = 0; i < ctx.segPredAbove.Size(); ++i)
					ctx.segPredAbove[i] = 0;
			}

			void ClearLeftContext(NkAv1Ctx &ctx) {
				for (int32 p = 0; p < 3; ++p) {
					for (usize i = 0; i < ctx.leftLevel[p].Size(); ++i) {
						ctx.leftLevel[p][i] = 0;
						ctx.leftDc[p][i] = 0;
					}
				}
				for (usize i = 0; i < ctx.segPredLeft.Size(); ++i)
					ctx.segPredLeft[i] = 0;
			}

			// Decodes ONE tile's worth of superblocks. `tileData`/`tileSize` = the
			// compressed data for this tile (from NkAv1TileEntry). Returns false on any
			// unimplemented/unsupported feature encountered (palette, intrabc, ...).
			bool DecodeTile(NkAv1Ctx &ctx, const uint8 *tileData, usize tileSize) {
				ctx.sd.Init(tileData, tileSize, ctx.fh->disableCdfUpdate);
				ctx.ReadDeltas = false;
				for (int32 i = 0; i < 4; ++i)
					ctx.DeltaLF[i] = 0;
				ctx.CurrentQIndex = ctx.fh->quant.baseQIdx;
				ClearAboveContext(ctx);
				const int32 sbSize4 = ctx.sbSize4;
				for (int32 r = ctx.miRowStart; r < ctx.miRowEnd; r += sbSize4) {
					ClearLeftContext(ctx);
					for (int32 c = ctx.miColStart; c < ctx.miColEnd; c += sbSize4) {
						ctx.ReadDeltas = ctx.fh->deltaQPresent;
						ClearCdef(ctx, r, c);
						ClearBlockDecodedFlags(ctx, r, c, sbSize4);
						// read_lr() -- loop restoration disabled in our test streams
						// (usesLr==false), so no per-SB restoration symbols to read.
						// Documented gap: not implemented for usesLr==true.
						if (ctx.fh->lr.usesLr) {
							ctx.ok = false;
							ctx.err = "loop restoration (non implementee)";
							return false;
						}
						DecodePartition(ctx, r, c, ctx.sbSize);
						if (!ctx.ok)
							return false;
					}
				}
				return ctx.ok;
			}

			// =========================================================================
			// Loop filter / deblocking process (§7.14). Key-frame-only simplification:
			// RefFrames[.][.][0] is always INTRA_FRAME so isIntra is always true and
			// modeType is always 0 (no NEARESTMV/GLOBALMV inter cases exist).
			// =========================================================================
			int32 FilterSizeProcess(int32 txSz, int32 prevTxSz, int32 pass, int32 plane) {
				const int32 baseSize = (pass == 0) ? NkAv1Min(kTxWidth[prevTxSz], kTxWidth[txSz])
												   : NkAv1Min(kTxHeight[prevTxSz], kTxHeight[txSz]);
				return (plane == 0) ? NkAv1Min(16, baseSize) : NkAv1Min(8, baseSize);
			}

			int32 AdaptiveFilterStrengthSelection(NkAv1Ctx &ctx, int32 segment, int32 ref, int32 modeType,
												  int32 deltaLF, int32 plane, int32 pass) {
				const int32 i = (plane == 0) ? pass : (plane + 1);
				int32 lvlSeg = NkAv1Clip3(0, 63, deltaLF + ctx.fh->lf.level[i]);
				const int32 feature = 1 /*SEG_LVL_ALT_LF_Y_V*/ + i;
				if (SegFeatureActiveIdx(ctx, segment, feature)) {
					lvlSeg = ctx.fh->seg.featureData[segment][feature] + lvlSeg;
					lvlSeg = NkAv1Clip3(0, 63, lvlSeg);
				}
				if (ctx.fh->lf.deltaEnabled) {
					const int32 nShift = lvlSeg >> 5;
					if (ref == 0 /*INTRA_FRAME*/) {
						lvlSeg = lvlSeg + (ctx.fh->lf.refDeltas[0] << nShift);
					} else {
						lvlSeg = lvlSeg + (ctx.fh->lf.refDeltas[ref] << nShift) +
								 (ctx.fh->lf.modeDeltas[modeType] << nShift);
					}
					lvlSeg = NkAv1Clip3(0, 63, lvlSeg);
				}
				return lvlSeg;
			}

			void AdaptiveFilterStrength(NkAv1Ctx &ctx, int32 row, int32 col, int32 plane, int32 pass, int32 &lvl,
										int32 &limit, int32 &blimit, int32 &thresh) {
				const int32 segment = Grid(ctx.segmentIds, ctx.gridStride, row, col);
				const int32 ref = Grid(ctx.refFrames0, ctx.gridStride, row, col);
				const int32 mode = Grid(ctx.yModes, ctx.gridStride, row, col);
				const int32 modeType = (mode >= NK_Av1InterYMode_Nearest_Mv && mode != NK_Av1InterYMode_Global_Mv &&
										mode != NK_Av1InterYMode_Global_Global_Mv)
										   ? 1
										   : 0;
				int32 deltaLF;
				if (!ctx.fh->deltaLfMulti) {
					deltaLF = Grid(ctx.deltaLfGrid[0], ctx.gridStride, row, col);
				} else {
					const int32 idx = (plane == 0) ? pass : (plane + 1);
					deltaLF = Grid(ctx.deltaLfGrid[idx], ctx.gridStride, row, col);
				}
				lvl = AdaptiveFilterStrengthSelection(ctx, segment, ref, modeType, deltaLF, plane, pass);
				const int32 sharpness = ctx.fh->lf.sharpness;
				const int32 shift = (sharpness > 4) ? 2 : (sharpness > 0) ? 1 : 0;
				limit = (sharpness > 0) ? NkAv1Clip3(1, 9 - sharpness, lvl >> shift) : NkAv1Max(1, lvl >> shift);
				blimit = 2 * (lvl + 2) + limit;
				thresh = lvl >> 4;
			}

			inline int32 Filter4Clamp(int32 v) {
				return NkAv1Clip3(-128, 127, v);
			}

			void NarrowFilter(NkAv1Ctx &ctx, int32 hevMask, int32 x, int32 y, int32 plane, int32 dx, int32 dy) {
				const int32 q0 = CurPix(ctx, plane, x, y);
				const int32 q1 = CurPix(ctx, plane, x + dx, y + dy);
				const int32 p0 = CurPix(ctx, plane, x - dx, y - dy);
				const int32 p1 = CurPix(ctx, plane, x - 2 * dx, y - 2 * dy);
				const int32 ps1 = p1 - 128, ps0 = p0 - 128, qs0 = q0 - 128, qs1 = q1 - 128;
				int32 filter = hevMask ? Filter4Clamp(ps1 - qs1) : 0;
				filter = Filter4Clamp(filter + 3 * (qs0 - ps0));
				const int32 filter1 = Filter4Clamp(filter + 4) >> 3;
				const int32 filter2 = Filter4Clamp(filter + 3) >> 3;
				CurPix(ctx, plane, x, y) = (uint8)(Filter4Clamp(qs0 - filter1) + 128);
				CurPix(ctx, plane, x - dx, y - dy) = (uint8)(Filter4Clamp(ps0 + filter2) + 128);
				if (!hevMask) {
					const int32 f = NkAv1Round2(filter1, 1);
					CurPix(ctx, plane, x + dx, y + dy) = (uint8)(Filter4Clamp(qs1 - f) + 128);
					CurPix(ctx, plane, x - 2 * dx, y - 2 * dy) = (uint8)(Filter4Clamp(ps1 + f) + 128);
				}
			}

			void WideFilter(NkAv1Ctx &ctx, int32 x, int32 y, int32 plane, int32 dx, int32 dy, int32 log2Size) {
				const int32 n = (log2Size == 4) ? 6 : (plane == 0) ? 3 : 2;
				const int32 n2 = (log2Size == 3 && plane == 0) ? 0 : 1;
				int32 F[13]; // indices -n..n-1, n<=6 -> up to 12 slots, bias +6
				for (int32 i = -n; i < n; ++i) {
					int32 t = 0;
					for (int32 j = -n; j <= n; ++j) {
						const int32 p = NkAv1Clip3(-(n + 1), n, i + j);
						const int32 tap = (NkAv1Abs(j) <= n2) ? 2 : 1;
						t += (int32)CurPix(ctx, plane, x + p * dx, y + p * dy) * tap;
					}
					F[i + 6] = NkAv1Round2(t, log2Size);
				}
				for (int32 i = -n; i < n; ++i)
					CurPix(ctx, plane, x + i * dx, y + i * dy) = (uint8)F[i + 6];
			}

			void SampleFilteringProcess(NkAv1Ctx &ctx, int32 x, int32 y, int32 plane, int32 limit, int32 blimit,
										int32 thresh, int32 dx, int32 dy, int32 filterSize) {
				auto px = [&](int32 k) {
					// Pixel voisin dans la direction filtrée.
					return (int32)CurPix(ctx, plane, x + k * dx, y + k * dy);
				};
				const int32 q0 = px(0), q1 = px(1), q2 = px(2), q3 = px(3);
				const int32 p0 = px(-1), p1 = px(-2), p2 = px(-3), p3 = px(-4);

				int32 hevMask = 0;
				hevMask |= (NkAv1Abs(p1 - p0) > thresh) ? 1 : 0;
				hevMask |= (NkAv1Abs(q1 - q0) > thresh) ? 1 : 0;

				const int32 filterLen = (filterSize == 4) ? 4 : (plane != 0) ? 6 : (filterSize == 8) ? 8 : 16;

				int32 mask = 0;
				mask |= (NkAv1Abs(p1 - p0) > limit) ? 1 : 0;
				mask |= (NkAv1Abs(q1 - q0) > limit) ? 1 : 0;
				mask |= (NkAv1Abs(p0 - q0) * 2 + NkAv1Abs(p1 - q1) / 2 > blimit) ? 1 : 0;
				if (filterLen >= 6) {
					mask |= (NkAv1Abs(p2 - p1) > limit) ? 1 : 0;
					mask |= (NkAv1Abs(q2 - q1) > limit) ? 1 : 0;
				}
				if (filterLen >= 8) {
					mask |= (NkAv1Abs(p3 - p2) > limit) ? 1 : 0;
					mask |= (NkAv1Abs(q3 - q2) > limit) ? 1 : 0;
				}
				const int32 filterMask = (mask == 0) ? 1 : 0;
				if (!filterMask)
					return;

				int32 flatMask = 1;
				if (filterSize >= 8) {
					int32 m2 = 0;
					m2 |= (NkAv1Abs(p1 - p0) > 1) ? 1 : 0;
					m2 |= (NkAv1Abs(q1 - q0) > 1) ? 1 : 0;
					m2 |= (NkAv1Abs(p2 - p0) > 1) ? 1 : 0;
					m2 |= (NkAv1Abs(q2 - q0) > 1) ? 1 : 0;
					if (filterLen >= 8) {
						m2 |= (NkAv1Abs(p3 - p0) > 1) ? 1 : 0;
						m2 |= (NkAv1Abs(q3 - q0) > 1) ? 1 : 0;
					}
					flatMask = (m2 == 0) ? 1 : 0;
				}

				if (filterSize == 4 || !flatMask) {
					NarrowFilter(ctx, hevMask, x, y, plane, dx, dy);
					return;
				}

				int32 flatMask2 = 1;
				if (filterSize >= 16) {
					const int32 q4 = px(4), q5 = px(5), q6 = px(6);
					const int32 p4 = px(-5), p5 = px(-6), p6 = px(-7);
					int32 m2 = 0;
					m2 |= (NkAv1Abs(p6 - p0) > 1) ? 1 : 0;
					m2 |= (NkAv1Abs(q6 - q0) > 1) ? 1 : 0;
					m2 |= (NkAv1Abs(p5 - p0) > 1) ? 1 : 0;
					m2 |= (NkAv1Abs(q5 - q0) > 1) ? 1 : 0;
					m2 |= (NkAv1Abs(p4 - p0) > 1) ? 1 : 0;
					m2 |= (NkAv1Abs(q4 - q0) > 1) ? 1 : 0;
					flatMask2 = (m2 == 0) ? 1 : 0;
				}

				if (filterSize == 8 || !flatMask2)
					WideFilter(ctx, x, y, plane, dx, dy, 3);
				else
					WideFilter(ctx, x, y, plane, dx, dy, 4);
			}

			void LoopFilterEdge(NkAv1Ctx &ctx, int32 plane, int32 pass, int32 row, int32 col) {
				const int32 subX = plane > 0 ? ctx.seq->subsamplingX : 0;
				const int32 subY = plane > 0 ? ctx.seq->subsamplingY : 0;
				const int32 dx = (pass == 0) ? 1 : 0;
				const int32 dy = (pass == 0) ? 0 : 1;
				const int32 x = col * 4, y = row * 4;
				row = row | subY;
				col = col | subX;
				bool onScreen = true;
				if (x >= ctx.fh->frameWidth)
					onScreen = false;
				else if (y >= ctx.fh->frameHeight)
					onScreen = false;
				else if (pass == 0 && x == 0)
					onScreen = false;
				else if (pass == 1 && y == 0)
					onScreen = false;
				if (!onScreen)
					return;

				const int32 xP = x >> subX, yP = y >> subY;
				const int32 prevRow = row - (dy << subY);
				const int32 prevCol = col - (dx << subX);
				const int32 miSize = Grid(ctx.miSizes, ctx.gridStride, row, col);
				const int32 txSz = Grid(ctx.loopfilterTxSizes[plane], ctx.gridStride, row >> subY, col >> subX);
				const int32 planeSize = GetPlaneResidualSize(ctx, miSize, plane);
				const bool skip = Grid(ctx.skips, ctx.gridStride, row, col) != 0;
				const bool isIntra = (int32)Grid(ctx.refFrames0, ctx.gridStride, row, col) <= kRefIntra;
				const int32 prevTxSz =
					Grid(ctx.loopfilterTxSizes[plane], ctx.gridStride, prevRow >> subY, prevCol >> subX);

				bool isBlockEdge = false;
				if (pass == 0) {
					if (xP % (kNum4x4BlocksWide[planeSize] * 4) == 0)
						isBlockEdge = true;
				} else {
					if (yP % (kNum4x4BlocksHigh[planeSize] * 4) == 0)
						isBlockEdge = true;
				}

				bool isTxEdge = false;
				if (pass == 0) {
					if (xP % kTxWidth[txSz] == 0)
						isTxEdge = true;
				} else {
					if (yP % kTxHeight[txSz] == 0)
						isTxEdge = true;
				}

				if (!isTxEdge)
					return;
				const bool applyFilter =
					isBlockEdge || !skip || isIntra; // isIntra always true here -> always true when isTxEdge

				const int32 filterSize = FilterSizeProcess(txSz, prevTxSz, pass, plane);
				int32 lvl, limit, blimit, thresh;
				AdaptiveFilterStrength(ctx, row, col, plane, pass, lvl, limit, blimit, thresh);
				if (lvl == 0)
					AdaptiveFilterStrength(ctx, prevRow, prevCol, plane, pass, lvl, limit, blimit, thresh);

				if (!applyFilter || lvl == 0)
					return;
				for (int32 i = 0; i < 4 /*MI_SIZE*/; ++i)
					SampleFilteringProcess(ctx, xP + dy * i, yP + dx * i, plane, limit, blimit, thresh, dx, dy,
										   filterSize);
			}

			void LoopFilterFrame(NkAv1Ctx &ctx) {
				const int32 numPlanes = ctx.seq->mono ? 1 : 3;
				for (int32 plane = 0; plane < numPlanes; ++plane) {
					if (plane != 0 && ctx.fh->lf.level[1 + plane] == 0)
						continue;
					for (int32 pass = 0; pass < 2; ++pass) {
						const int32 rowStep = (plane == 0) ? 1 : (1 << ctx.seq->subsamplingY);
						const int32 colStep = (plane == 0) ? 1 : (1 << ctx.seq->subsamplingX);
						for (int32 row = 0; row < ctx.miRows; row += rowStep)
							for (int32 col = 0; col < ctx.miCols; col += colStep)
								LoopFilterEdge(ctx, plane, pass, row, col);
					}
				}
			}

			// =========================================================================
			// CDEF (§7.15) : filtrage directionnel par blocs 8x8, from-scratch.
			// =========================================================================
			struct NkAv1CdefRegion {
					int32 rowStart, rowEnd, colStart, colEnd;
			};

			// is_inside_filter_region (§5.11.55) : la region CDEF est la TRAME entiere
			// (0..MiCols/MiRows), pas la tile.
			NkAv1CdefRegion CdefRegionFor(NkAv1Ctx &ctx, int32 r, int32 c) {
				NkAv1CdefRegion reg;
				reg.rowStart = 0;
				reg.rowEnd = ctx.miRows;
				reg.colStart = 0;
				reg.colEnd = ctx.miCols;
				(void)r;
				(void)c;
				return reg;
			}

			inline int32 CdefConstrain(int32 diff, int32 threshold, int32 damping) {
				if (!threshold)
					return 0;
				const int32 dampingAdj = NkAv1Max(0, damping - NkAv1FloorLog2((uint32)threshold));
				const int32 sign = (diff < 0) ? -1 : 1;
				return sign * NkAv1Clip3(0, NkAv1Abs(diff), threshold - (NkAv1Abs(diff) >> dampingAdj));
			}

			// Echantillon source (plans non filtres) avec test de region (cdef_get_at).
			inline int32 CdefGetAt(NkAv1Ctx &ctx, const NkVector<uint8> *src[3], int32 plane, int32 x, int32 y,
								   int32 subX, int32 subY, const NkAv1CdefRegion &reg, bool &avail) {
				const int32 candidateR = (y << subY) >> 2;
				const int32 candidateC = (x << subX) >> 2;
				if (candidateR < reg.rowStart || candidateR >= reg.rowEnd || candidateC < reg.colStart ||
					candidateC >= reg.colEnd) {
					avail = false;
					return 0;
				}
				avail = true;
				const int32 stride = (plane == 0) ? ctx.curYStride : ctx.curUvStride;
				return (*src[plane])[(usize)y * (usize)stride + (usize)x];
			}

			// CDEF direction process (§7.15.2) : sur les plans luma NON filtres.
			void CdefDirection(NkAv1Ctx &ctx, const NkVector<uint8> &srcY, int32 r, int32 c, int32 &yDir, int32 &var) {
				static const int32 kCdefDivTable[9] = {0, 840, 420, 280, 210, 168, 140, 120, 105};
				int32 cost[8];
				int32 partial[8][15];
				for (int32 i = 0; i < 8; ++i) {
					cost[i] = 0;
					for (int32 j = 0; j < 15; ++j)
						partial[i][j] = 0;
				}
				int32 bestCost = 0;
				yDir = 0;
				const int32 x0 = c << 2;
				const int32 y0 = r << 2;
				for (int32 i = 0; i < 8; ++i) {
					for (int32 j = 0; j < 8; ++j) {
						const int32 x = (int32)srcY[(usize)(y0 + i) * (usize)ctx.curYStride + (usize)(x0 + j)] - 128;
						partial[0][i + j] += x;
						partial[1][i + j / 2] += x;
						partial[2][i] += x;
						partial[3][3 + i - j / 2] += x;
						partial[4][7 + i - j] += x;
						partial[5][3 - i / 2 + j] += x;
						partial[6][j] += x;
						partial[7][i / 2 + j] += x;
					}
				}
				for (int32 i = 0; i < 8; ++i) {
					cost[2] += partial[2][i] * partial[2][i];
					cost[6] += partial[6][i] * partial[6][i];
				}
				cost[2] *= kCdefDivTable[8];
				cost[6] *= kCdefDivTable[8];
				for (int32 i = 0; i < 7; ++i) {
					cost[0] += (partial[0][i] * partial[0][i] + partial[0][14 - i] * partial[0][14 - i]) *
							   kCdefDivTable[i + 1];
					cost[4] += (partial[4][i] * partial[4][i] + partial[4][14 - i] * partial[4][14 - i]) *
							   kCdefDivTable[i + 1];
				}
				cost[0] += partial[0][7] * partial[0][7] * kCdefDivTable[8];
				cost[4] += partial[4][7] * partial[4][7] * kCdefDivTable[8];
				for (int32 i = 1; i < 8; i += 2) {
					for (int32 j = 0; j < 4 + 1; ++j)
						cost[i] += partial[i][3 + j] * partial[i][3 + j];
					cost[i] *= kCdefDivTable[8];
					for (int32 j = 0; j < 4 - 1; ++j)
						cost[i] += (partial[i][j] * partial[i][j] + partial[i][10 - j] * partial[i][10 - j]) *
								   kCdefDivTable[2 * j + 2];
				}
				for (int32 i = 0; i < 8; ++i) {
					if (cost[i] > bestCost) {
						bestCost = cost[i];
						yDir = i;
					}
				}
				var = (bestCost - cost[(yDir + 4) & 7]) >> 10;
			}

			// CDEF filter process (§7.15.3) : lit src (non filtre), ecrit dst.
			void CdefFilterPlane(NkAv1Ctx &ctx, const NkVector<uint8> *src[3], NkVector<uint8> *dst[3], int32 plane,
								 int32 r, int32 c, int32 priStr, int32 secStr, int32 damping, int32 dir) {
				static const int32 kCdefPriTaps[2][2] = {{4, 2}, {3, 3}};
				static const int32 kCdefSecTaps[2][2] = {{2, 1}, {2, 1}};
				const NkAv1CdefRegion reg = CdefRegionFor(ctx, r, c);
				const int32 subX = (plane > 0) ? ctx.seq->subsamplingX : 0;
				const int32 subY = (plane > 0) ? ctx.seq->subsamplingY : 0;
				const int32 x0 = (c * 4) >> subX;
				const int32 y0 = (r * 4) >> subY;
				const int32 w = 8 >> subX;
				const int32 h = 8 >> subY;
				const int32 stride = (plane == 0) ? ctx.curYStride : ctx.curUvStride;
				for (int32 i = 0; i < h; ++i) {
					for (int32 j = 0; j < w; ++j) {
						int32 sum = 0;
						const int32 x = (*src[plane])[(usize)(y0 + i) * (usize)stride + (usize)(x0 + j)];
						int32 mx = x, mn = x;
						for (int32 k = 0; k < 2; ++k) {
							for (int32 sign = -1; sign <= 1; sign += 2) {
								bool avail = false;
								const int32 py = y0 + i + sign * kCdefDirections[dir][k][0];
								const int32 px = x0 + j + sign * kCdefDirections[dir][k][1];
								const int32 p = CdefGetAt(ctx, src, plane, px, py, subX, subY, reg, avail);
								if (avail) {
									sum += kCdefPriTaps[(priStr >> 0) & 1][k] * CdefConstrain(p - x, priStr, damping);
									mx = NkAv1Max(p, mx);
									mn = NkAv1Min(p, mn);
								}
								for (int32 dirOff = -2; dirOff <= 2; dirOff += 4) {
									bool avail2 = false;
									const int32 sy = y0 + i + sign * kCdefDirections[(dir + dirOff) & 7][k][0];
									const int32 sx = x0 + j + sign * kCdefDirections[(dir + dirOff) & 7][k][1];
									const int32 s = CdefGetAt(ctx, src, plane, sx, sy, subX, subY, reg, avail2);
									if (avail2) {
										sum +=
											kCdefSecTaps[(priStr >> 0) & 1][k] * CdefConstrain(s - x, secStr, damping);
										mx = NkAv1Max(s, mx);
										mn = NkAv1Min(s, mn);
									}
								}
							}
						}
						(*dst[plane])[(usize)(y0 + i) * (usize)stride + (usize)(x0 + j)] =
							(uint8)NkAv1Clip3(mn, mx, x + ((8 + sum - (sum < 0 ? 1 : 0)) >> 4));
					}
				}
			}

			// CDEF frame process (§7.15).
			void CdefApplyFrame(NkAv1Ctx &ctx) {
				if (!ctx.seq->enableCdef || ctx.fh->codedLossless || ctx.fh->allowIntrabc)
					return;
				// src = copie des plans reconstruits (CurrFrame) ; dst = plans courants.
				NkVector<uint8> srcY, srcU, srcV;
				srcY = ctx.curY;
				srcU = ctx.curU;
				srcV = ctx.curV;
				const NkVector<uint8> *src[3] = {&srcY, &srcU, &srcV};
				NkVector<uint8> *dst[3] = {&ctx.curY, &ctx.curU, &ctx.curV};
				const int32 cdefDamping = ctx.fh->cdef.dampingMinus3 + 3;
				const int32 step4 = kNum4x4BlocksWide[3 /*BLOCK_8X8*/];
				const int32 cdefSize4 = kNum4x4BlocksWide[12 /*BLOCK_64X64*/];
				const int32 cdefMask4 = ~(cdefSize4 - 1);
				static const int32 kCdefUvDir[2][2][8] = {{{0, 1, 2, 3, 4, 5, 6, 7}, {1, 2, 2, 2, 3, 4, 6, 0}},
														  {{7, 0, 2, 4, 5, 6, 6, 6}, {0, 1, 2, 3, 4, 5, 6, 7}}};
				for (int32 r = 0; r < ctx.miRows; r += step4) {
					for (int32 c = 0; c < ctx.miCols; c += step4) {
						const int32 baseR = r & cdefMask4;
						const int32 baseC = c & cdefMask4;
						const int32 idx = Grid(ctx.cdefIdxGrid, ctx.gridStride, baseR, baseC);
						if (idx == -1)
							continue; // copie deja en place
						const bool skipB =
							Grid(ctx.skips, ctx.gridStride, r, c) && Grid(ctx.skips, ctx.gridStride, r + 1, c) &&
							Grid(ctx.skips, ctx.gridStride, r, c + 1) && Grid(ctx.skips, ctx.gridStride, r + 1, c + 1);
						if (skipB)
							continue;
						int32 yDir = 0, var = 0;
						CdefDirection(ctx, srcY, r, c, yDir, var);
						int32 priStr = ctx.fh->cdef.yPriStrength[idx]; // coeffShift = 0 (8-bit)
						int32 secStr = ctx.fh->cdef.ySecStrength[idx];
						int32 dir = (priStr == 0) ? 0 : yDir;
						const int32 varStr = (var >> 6) ? NkAv1Min(NkAv1FloorLog2((uint32)(var >> 6)), 12) : 0;
						priStr = var ? (priStr * (4 + varStr) + 8) >> 4 : 0;
						int32 damping = cdefDamping;
						CdefFilterPlane(ctx, src, dst, 0, r, c, priStr, secStr, damping, dir);
						if (!ctx.seq->mono) {
							priStr = ctx.fh->cdef.uvPriStrength[idx];
							secStr = ctx.fh->cdef.uvSecStrength[idx];
							dir = (priStr == 0) ? 0 : kCdefUvDir[ctx.seq->subsamplingX][ctx.seq->subsamplingY][yDir];
							damping = cdefDamping - 1;
							CdefFilterPlane(ctx, src, dst, 1, r, c, priStr, secStr, damping, dir);
							CdefFilterPlane(ctx, src, dst, 2, r, c, priStr, secStr, damping, dir);
						}
					}
				}
			}

			// =========================================================================
			// Champ de MV temporel (§7.9 motion field estimation) + stockage (§7.19).
			// =========================================================================
			void GetMvProjection(const int32 *mv, int32 numerator, int32 denominator, int32 *projMv) {
				const int32 clippedDenominator = NkAv1Min(kMaxFrameDistance, denominator);
				const int32 clippedNumerator = NkAv1Clip3(-kMaxFrameDistance, kMaxFrameDistance, numerator);
				for (int32 i = 0; i < 2; ++i) {
					const int64 scaled =
						NkAv1Round2Signed64((int64)mv[i] * clippedNumerator * kDivMult[clippedDenominator], 14);
					projMv[i] = NkAv1Clip3(-(1 << 14) + 1, (1 << 14) - 1, (int32)scaled);
				}
			}

			bool GetBlockPosition(NkAv1Ctx &ctx, int32 x8, int32 y8, int32 dstSign, const int32 *projMv, int32 &posX8,
								  int32 &posY8) {
				bool posValid = true;
				auto project = [&](int32 v8, int32 delta, int32 max8, int32 maxOff8) -> int32 {
					const int32 base8 = (v8 >> 3) << 3;
					int32 offset8;
					if (delta >= 0)
						offset8 = delta >> (3 + 1 + 2 /*MI_SIZE_LOG2*/);
					else
						offset8 = -((-delta) >> (3 + 1 + 2));
					v8 += dstSign * offset8;
					if (v8 < 0 || v8 >= max8 || v8 < base8 - maxOff8 || v8 >= base8 + 8 + maxOff8)
						posValid = false;
					return v8;
				};
				posY8 = project(y8, projMv[0], ctx.miRows >> 1, 0 /*MAX_OFFSET_HEIGHT*/);
				posX8 = project(x8, projMv[1], ctx.miCols >> 1, 8 /*MAX_OFFSET_WIDTH*/);
				return posValid;
			}

			// Projection process (§7.9.2). Renvoie true si la source etait utilisable.
			bool MotionFieldProjection(NkAv1Ctx &ctx, int32 src, int32 dstSign) {
				const int32 srcIdx = ctx.fh->refFrameIdx[src - kRefLast];
				if (srcIdx < 0)
					return false;
				const NkAv1RefSlot &slot = ctx.state->refs[srcIdx];
				const int32 w8 = ctx.mfW8, h8 = ctx.mfH8;
				if (!slot.valid || slot.miRows != ctx.miRows || slot.miCols != ctx.miCols ||
					slot.frameType == NK_Av1FrameType_Intra_Only_Frame || slot.frameType == NK_Av1FrameType_Key_Frame)
					return false;
				if (slot.savedRefFrames.Size() == 0)
					return false;
				for (int32 y8 = 0; y8 < h8; ++y8) {
					for (int32 x8 = 0; x8 < w8; ++x8) {
						const int32 row = 2 * y8 + 1;
						const int32 col = 2 * x8 + 1;
						const int32 srcRef = slot.savedRefFrames[(usize)row * (usize)slot.miCols + (usize)col];
						if (srcRef > kRefIntra) {
							const int32 refToCur =
								GetRelativeDist(*ctx.seq, ctx.fh->orderHints[src], ctx.fh->orderHint);
							const int32 refOffset =
								GetRelativeDist(*ctx.seq, ctx.fh->orderHints[src], slot.savedOrderHints[srcRef]);
							bool posValid = NkAv1Abs(refToCur) <= kMaxFrameDistance &&
											NkAv1Abs(refOffset) <= kMaxFrameDistance && refOffset > 0;
							if (posValid) {
								const int16 *sm = &slot.savedMvs[((usize)row * (usize)slot.miCols + (usize)col) * 2];
								const int32 mv[2] = {sm[0], sm[1]};
								int32 projMv[2];
								GetMvProjection(mv, refToCur * dstSign, refOffset, projMv);
								int32 posX8 = 0, posY8 = 0;
								posValid = GetBlockPosition(ctx, x8, y8, dstSign, projMv, posX8, posY8);
								if (posValid) {
									for (int32 dst = kRefLast; dst <= kRefAltRef; ++dst) {
										const int32 refToDst =
											GetRelativeDist(*ctx.seq, ctx.fh->orderHint, ctx.fh->orderHints[dst]);
										int32 projMv2[2];
										GetMvProjection(mv, refToDst, refOffset, projMv2);
										int16 *dstMv = MfMvAt(ctx, dst, posY8, posX8);
										dstMv[0] = (int16)projMv2[0];
										dstMv[1] = (int16)projMv2[1];
									}
								}
							}
						}
					}
				}
				return true;
			}

			// Motion field estimation process (§7.9.1).
			void MotionFieldEstimation(NkAv1Ctx &ctx) {
				ctx.mfW8 = ctx.miCols >> 1;
				ctx.mfH8 = ctx.miRows >> 1;
				ctx.motionFieldMvs.Resize((usize)7 * (usize)ctx.mfH8 * (usize)ctx.mfW8 * 2);
				for (usize i = 0; i < ctx.motionFieldMvs.Size(); ++i)
					ctx.motionFieldMvs[i] = (int16)(-(1 << 15));
				const int32 lastIdx = ctx.fh->refFrameIdx[0];
				const int32 curGoldOrderHint = ctx.fh->orderHints[kRefGolden];
				const int32 lastAltOrderHint =
					(lastIdx >= 0) ? ctx.state->refs[lastIdx].savedOrderHints[kRefAltRef] : 0;
				const bool useLast = lastAltOrderHint != curGoldOrderHint;
				if (useLast)
					MotionFieldProjection(ctx, kRefLast, -1);
				int32 refStamp = 3 /*MFMV_STACK_SIZE*/ - 2;
				const bool useBwd = GetRelativeDist(*ctx.seq, ctx.fh->orderHints[kRefBwd], ctx.fh->orderHint) > 0;
				if (useBwd) {
					if (MotionFieldProjection(ctx, kRefBwd, 1))
						--refStamp;
				}
				const bool useAlt2 = GetRelativeDist(*ctx.seq, ctx.fh->orderHints[kRefAltRef2], ctx.fh->orderHint) > 0;
				if (useAlt2) {
					if (MotionFieldProjection(ctx, kRefAltRef2, 1))
						--refStamp;
				}
				const bool useAlt = GetRelativeDist(*ctx.seq, ctx.fh->orderHints[kRefAltRef], ctx.fh->orderHint) > 0;
				if (useAlt && refStamp >= 0) {
					if (MotionFieldProjection(ctx, kRefAltRef, 1))
						--refStamp;
				}
				if (refStamp >= 0)
					MotionFieldProjection(ctx, kRefLast2, -1);
			}

			// Motion field motion vector storage process (§7.19) : prepare MfRefFrames/MfMvs.
			void ComputeMfStorage(NkAv1Ctx &ctx, NkVector<int8> &mfRef, NkVector<int16> &mfMv) {
				const int32 miRows = ctx.miRows, miCols = ctx.miCols;
				mfRef.Resize((usize)miRows * (usize)miCols);
				mfMv.Resize((usize)miRows * (usize)miCols * 2);
				for (int32 row = 0; row < miRows; ++row) {
					for (int32 col = 0; col < miCols; ++col) {
						const usize cell = (usize)row * (usize)miCols + (usize)col;
						mfRef[cell] = (int8)kRefNone;
						mfMv[cell * 2 + 0] = 0;
						mfMv[cell * 2 + 1] = 0;
						for (int32 list = 0; list < 2; ++list) {
							const int32 r2 = (list == 0) ? (int32)Grid(ctx.refFrames0, ctx.gridStride, row, col)
														 : (int32)Grid(ctx.refFrames1, ctx.gridStride, row, col);
							if (r2 > kRefIntra) {
								const int32 refIdx = ctx.fh->refFrameIdx[r2 - kRefLast];
								if (refIdx < 0)
									continue;
								const int32 dist = GetRelativeDist(
									*ctx.seq, ctx.state ? ctx.state->refs[refIdx].orderHint : 0, ctx.fh->orderHint);
								if (dist < 0) {
									const int16 *m = MvsAt(ctx, row, col);
									const int32 mvRow = m[list * 2 + 0];
									const int32 mvCol = m[list * 2 + 1];
									if (NkAv1Abs(mvRow) <= 4095 /*REFMVS_LIMIT*/ && NkAv1Abs(mvCol) <= 4095) {
										mfRef[cell] = (int8)r2;
										mfMv[cell * 2 + 0] = (int16)mvRow;
										mfMv[cell * 2 + 1] = (int16)mvCol;
									}
								}
							}
						}
					}
				}
			}
