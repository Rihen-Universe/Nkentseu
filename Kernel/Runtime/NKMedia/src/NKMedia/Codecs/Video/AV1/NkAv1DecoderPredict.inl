/**
 * @file NkAv1DecoderPredict.inl
 * @brief Décodeur AV1 : prédiction intra (§7.11.2), reconstruction des blocs, arbre de transformées,
 *        compensation de mouvement, OBMC et masques de prédiction composée.
 * @note Morceau de NkAv1Decoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// =========================================================================
			// Intra prediction (§7.11.2). AboveRow/LeftCol use offset arrays (index -2
			// valid) implemented as fixed local buffers with a +2 bias.
			// =========================================================================
			inline int32 GetFilterType(NkAv1Ctx &ctx, int32 plane) {
				bool aboveSmooth = false, leftSmooth = false;
				auto isSmooth = [&](int32 row, int32 col, int32 pl) -> bool {
					int32 mode;
					if (pl == 0) {
						mode = Grid(ctx.yModes, ctx.gridStride, row, col);
					} else {
						if ((int32)Grid(ctx.refFrames0, ctx.gridStride, row, col) > 0 /*INTRA_FRAME*/)
							return false; // voisin inter : pas un mode intra smooth (§7.11.2.7)
						mode = Grid(ctx.uvModes, ctx.gridStride, row, col);
					}
					return mode == NK_Av1YMode_Smooth || mode == NK_Av1YMode_Smooth_V || mode == NK_Av1YMode_Smooth_H;
				};
				if (plane == 0 ? ctx.AvailU : ctx.AvailUChroma) {
					int32 r = ctx.MiRow - 1, c = ctx.MiCol;
					if (plane > 0) {
						if (ctx.seq->subsamplingX && !(ctx.MiCol & 1))
							++c;
						if (ctx.seq->subsamplingY && (ctx.MiRow & 1))
							--r;
					}
					aboveSmooth = isSmooth(r, c, plane);
				}
				if (plane == 0 ? ctx.AvailL : ctx.AvailLChroma) {
					int32 r = ctx.MiRow, c = ctx.MiCol - 1;
					if (plane > 0) {
						if (ctx.seq->subsamplingX && (ctx.MiCol & 1))
							--c;
						if (ctx.seq->subsamplingY && !(ctx.MiRow & 1))
							++r;
					}
					leftSmooth = isSmooth(r, c, plane);
				}
				return (aboveSmooth || leftSmooth) ? 1 : 0;
			}

			void PredictIntra(NkAv1Ctx &ctx, int32 plane, int32 x, int32 y, bool haveLeft, bool haveAbove,
							  bool haveAboveRight, bool haveBelowLeft, int32 mode, int32 log2W, int32 log2H) {
				const int32 w = 1 << log2W, h = 1 << log2H;
				int32 maxX = (ctx.miCols * 4) - 1, maxY = (ctx.miRows * 4) - 1;
				if (plane > 0) {
					maxX = ((ctx.miCols * 4) >> ctx.seq->subsamplingX) - 1;
					maxY = ((ctx.miRows * 4) >> ctx.seq->subsamplingY) - 1;
				}
				// AboveRow[-2..w+h-1], LeftCol[-2..w+h-1] via +2 bias buffers (upsample needs -2).
				static const int32 kBias = 2;
				int32 aboveBuf[4 + 64 + 64], leftBuf[4 + 64 + 64];
				int32 *AboveRow = aboveBuf + kBias;
				int32 *LeftCol = leftBuf + kBias;

				if (!haveAbove && haveLeft) {
					const int32 v = CurPix(ctx, plane, x - 1, y);
					for (int32 i = 0; i < w + h; ++i)
						AboveRow[i] = v;
				} else if (!haveAbove && !haveLeft) {
					for (int32 i = 0; i < w + h; ++i)
						AboveRow[i] = (1 << (8 - 1)) - 1;
				} else {
					const int32 aboveLimit = NkAv1Min(maxX, x + (haveAboveRight ? 2 * w : w) - 1);
					for (int32 i = 0; i < w + h; ++i)
						AboveRow[i] = CurPix(ctx, plane, NkAv1Min(aboveLimit, x + i), y - 1);
				}
				if (!haveLeft && haveAbove) {
					const int32 v = CurPix(ctx, plane, x, y - 1);
					for (int32 i = 0; i < w + h; ++i)
						LeftCol[i] = v;
				} else if (!haveLeft && !haveAbove) {
					for (int32 i = 0; i < w + h; ++i)
						LeftCol[i] = (1 << (8 - 1)) + 1;
				} else {
					const int32 leftLimit = NkAv1Min(maxY, y + (haveBelowLeft ? 2 * h : h) - 1);
					for (int32 i = 0; i < w + h; ++i)
						LeftCol[i] = CurPix(ctx, plane, x - 1, NkAv1Min(leftLimit, y + i));
				}
				if (haveAbove && haveLeft)
					AboveRow[-1] = CurPix(ctx, plane, x - 1, y - 1);
				else if (haveAbove)
					AboveRow[-1] = CurPix(ctx, plane, x, y - 1);
				else if (haveLeft)
					AboveRow[-1] = CurPix(ctx, plane, x - 1, y);
				else
					AboveRow[-1] = 1 << (8 - 1);
				LeftCol[-1] = AboveRow[-1];

				int32 pred[64][64];

				if (plane == 0 && ctx.useFilterIntra) {
					const int32 w4 = w >> 2, h2 = h >> 1;
					for (int32 i2 = 0; i2 < h2; ++i2) {
						for (int32 j4 = 0; j4 < w4; ++j4) {
							int32 p[7];
							for (int32 i = 0; i < 7; ++i) {
								if (i < 5) {
									if (i2 == 0)
										p[i] = AboveRow[(j4 << 2) + i - 1];
									else if (j4 == 0 && i == 0)
										p[i] = LeftCol[(i2 << 1) - 1];
									else
										p[i] = pred[(i2 << 1) - 1][(j4 << 2) + i - 1];
								} else {
									if (j4 == 0)
										p[i] = LeftCol[(i2 << 1) + i - 5];
									else
										p[i] = pred[(i2 << 1) + i - 5][(j4 << 2) - 1];
								}
							}
							for (int32 i1 = 0; i1 <= 1; ++i1) {
								for (int32 j1 = 0; j1 <= 3; ++j1) {
									int32 pr = 0;
									for (int32 i = 0; i < 7; ++i)
										pr += kIntraFilterTaps[ctx.filterIntraMode_][(i1 << 2) + j1][i] * p[i];
									pred[(i2 << 1) + i1][(j4 << 2) + j1] =
										Clip1Depth8(NkAv1Round2Signed(pr, 4 /*INTRA_FILTER_SCALE_BITS*/));
								}
							}
						}
					}
				} else if (IsDirectionalMode(mode)) {
					const int32 angleDelta = (plane == 0) ? ctx.AngleDeltaY : ctx.AngleDeltaUV;
					const int32 pAngle = kModeToAngle[mode] + angleDelta * 3 /*ANGLE_STEP*/;
					int32 upsampleAbove = 0, upsampleLeft = 0;
					if (ctx.seq->enableIntraEdgeFilter) {
						if (pAngle != 90 && pAngle != 180) {
							if (pAngle > 90 && pAngle < 180 && (w + h) >= 24) {
								const int32 s = LeftCol[0] * 5 + AboveRow[-1] * 6 + AboveRow[0] * 5;
								const int32 v = NkAv1Round2(s, 4);
								LeftCol[-1] = v;
								AboveRow[-1] = v;
							}
							const int32 filterType = GetFilterType(ctx, plane);
							if (haveAbove) {
								const int32 d = NkAv1Abs(pAngle - 90);
								const int32 blkWh = w + h;
								int32 strength = 0;
								if (filterType == 0) {
									if (blkWh <= 8) {
										if (d >= 56)
											strength = 1;
									} else if (blkWh <= 12) {
										if (d >= 40)
											strength = 1;
									} else if (blkWh <= 16) {
										if (d >= 40)
											strength = 1;
									} else if (blkWh <= 24) {
										if (d >= 8)
											strength = 1;
										if (d >= 16)
											strength = 2;
										if (d >= 32)
											strength = 3;
									} else if (blkWh <= 32) {
										strength = 1;
										if (d >= 4)
											strength = 2;
										if (d >= 32)
											strength = 3;
									} else
										strength = 3;
								} else {
									if (blkWh <= 8) {
										if (d >= 40)
											strength = 1;
										if (d >= 64)
											strength = 2;
									} else if (blkWh <= 16) {
										if (d >= 20)
											strength = 1;
										if (d >= 48)
											strength = 2;
									} else if (blkWh <= 24) {
										if (d >= 4)
											strength = 3;
									} else
										strength = 3;
								}
								const int32 numPx = NkAv1Min(w, maxX - x + 1) + (pAngle < 90 ? h : 0) + 1;
								if (strength) {
									int32 edge[130];
									for (int32 i = 0; i < numPx; ++i)
										edge[i] = AboveRow[i - 1];
									for (int32 i = 1; i < numPx; ++i) {
										int32 s2 = 0;
										for (int32 j = 0; j < 5 /*INTRA_EDGE_TAPS*/; ++j) {
											const int32 k = NkAv1Clip3(0, numPx - 1, i - 2 + j);
											s2 += kIntraEdgeKernel[strength - 1][j] * edge[k];
										}
										AboveRow[i - 1] = (s2 + 8) >> 4;
									}
								}
							}
							if (haveLeft) {
								const int32 d = NkAv1Abs(pAngle - 180);
								const int32 blkWh = w + h;
								int32 strength = 0;
								const int32 filterType2 = filterType;
								if (filterType2 == 0) {
									if (blkWh <= 8) {
										if (d >= 56)
											strength = 1;
									} else if (blkWh <= 12) {
										if (d >= 40)
											strength = 1;
									} else if (blkWh <= 16) {
										if (d >= 40)
											strength = 1;
									} else if (blkWh <= 24) {
										if (d >= 8)
											strength = 1;
										if (d >= 16)
											strength = 2;
										if (d >= 32)
											strength = 3;
									} else if (blkWh <= 32) {
										strength = 1;
										if (d >= 4)
											strength = 2;
										if (d >= 32)
											strength = 3;
									} else
										strength = 3;
								} else {
									if (blkWh <= 8) {
										if (d >= 40)
											strength = 1;
										if (d >= 64)
											strength = 2;
									} else if (blkWh <= 16) {
										if (d >= 20)
											strength = 1;
										if (d >= 48)
											strength = 2;
									} else if (blkWh <= 24) {
										if (d >= 4)
											strength = 3;
									} else
										strength = 3;
								}
								const int32 numPx = NkAv1Min(h, maxY - y + 1) + (pAngle > 180 ? w : 0) + 1;
								if (strength) {
									int32 edge[130];
									for (int32 i = 0; i < numPx; ++i)
										edge[i] = LeftCol[i - 1];
									for (int32 i = 1; i < numPx; ++i) {
										int32 s2 = 0;
										for (int32 j = 0; j < 5; ++j) {
											const int32 k = NkAv1Clip3(0, numPx - 1, i - 2 + j);
											s2 += kIntraEdgeKernel[strength - 1][j] * edge[k];
										}
										LeftCol[i - 1] = (s2 + 8) >> 4;
									}
								}
							}
						}
						// upsample selection.
						auto selectUpsample = [&](int32 delta) -> int32 {
							const int32 d = NkAv1Abs(delta);
							const int32 blkWh = w + h;
							if (d <= 0 || d >= 40)
								return 0;
							const int32 filterType = GetFilterType(ctx, plane);
							if (filterType == 0)
								return blkWh <= 16 ? 1 : 0;
							return blkWh <= 8 ? 1 : 0;
						};
						upsampleAbove = selectUpsample(pAngle - 90);
						{
							const int32 numPx = w + (pAngle < 90 ? h : 0);
							if (upsampleAbove) {
								int32 dup[71];
								dup[0] = AboveRow[-1];
								for (int32 i = -1; i < numPx; ++i)
									dup[i + 2] = AboveRow[i];
								dup[numPx + 2] = AboveRow[numPx - 1];
								AboveRow[-2] = dup[0];
								for (int32 i = 0; i < numPx; ++i) {
									int32 s2 = -dup[i] + 9 * dup[i + 1] + 9 * dup[i + 2] - dup[i + 3];
									s2 = Clip1Depth8(NkAv1Round2(s2, 4));
									AboveRow[2 * i - 1] = s2;
									AboveRow[2 * i] = dup[i + 2];
								}
							}
						}
						upsampleLeft = selectUpsample(pAngle - 180);
						{
							const int32 numPx = h + (pAngle > 180 ? w : 0);
							if (upsampleLeft) {
								int32 dup[71];
								dup[0] = LeftCol[-1];
								for (int32 i = -1; i < numPx; ++i)
									dup[i + 2] = LeftCol[i];
								dup[numPx + 2] = LeftCol[numPx - 1];
								LeftCol[-2] = dup[0];
								for (int32 i = 0; i < numPx; ++i) {
									int32 s2 = -dup[i] + 9 * dup[i + 1] + 9 * dup[i + 2] - dup[i + 3];
									s2 = Clip1Depth8(NkAv1Round2(s2, 4));
									LeftCol[2 * i - 1] = s2;
									LeftCol[2 * i] = dup[i + 2];
								}
							}
						}
					}
					int32 dx = 0, dy = 0;
					if (pAngle < 90)
						dx = kDrIntraDerivative[pAngle];
					else if (pAngle > 90 && pAngle < 180)
						dx = kDrIntraDerivative[180 - pAngle];
					if (pAngle > 90 && pAngle < 180)
						dy = kDrIntraDerivative[pAngle - 90];
					else if (pAngle > 180)
						dy = kDrIntraDerivative[270 - pAngle];

					if (pAngle < 90) {
						for (int32 i = 0; i < h; ++i) {
							for (int32 j = 0; j < w; ++j) {
								const int32 idx = (i + 1) * dx;
								const int32 base = (idx >> (6 - upsampleAbove)) + (j << upsampleAbove);
								const int32 shift = ((idx << upsampleAbove) >> 1) & 0x1F;
								const int32 maxBaseX = (w + h - 1) << upsampleAbove;
								if (base < maxBaseX)
									pred[i][j] =
										NkAv1Round2(AboveRow[base] * (32 - shift) + AboveRow[base + 1] * shift, 5);
								else
									pred[i][j] = AboveRow[maxBaseX];
							}
						}
					} else if (pAngle > 90 && pAngle < 180) {
						for (int32 i = 0; i < h; ++i) {
							for (int32 j = 0; j < w; ++j) {
								int32 idx = (j << 6) - (i + 1) * dx;
								int32 base = idx >> (6 - upsampleAbove);
								if (base >= -(1 << upsampleAbove)) {
									const int32 shift = ((idx << upsampleAbove) >> 1) & 0x1F;
									pred[i][j] =
										NkAv1Round2(AboveRow[base] * (32 - shift) + AboveRow[base + 1] * shift, 5);
								} else {
									idx = (i << 6) - (j + 1) * dy;
									base = idx >> (6 - upsampleLeft);
									const int32 shift = ((idx << upsampleLeft) >> 1) & 0x1F;
									pred[i][j] =
										NkAv1Round2(LeftCol[base] * (32 - shift) + LeftCol[base + 1] * shift, 5);
								}
							}
						}
					} else if (pAngle > 180) {
						for (int32 i = 0; i < h; ++i) {
							for (int32 j = 0; j < w; ++j) {
								const int32 idx = (j + 1) * dy;
								const int32 base = (idx >> (6 - upsampleLeft)) + (i << upsampleLeft);
								const int32 shift = ((idx << upsampleLeft) >> 1) & 0x1F;
								pred[i][j] = NkAv1Round2(LeftCol[base] * (32 - shift) + LeftCol[base + 1] * shift, 5);
							}
						}
					} else if (pAngle == 90) {
						for (int32 i = 0; i < h; ++i)
							for (int32 j = 0; j < w; ++j)
								pred[i][j] = AboveRow[j];
					} else { // pAngle == 180
						for (int32 i = 0; i < h; ++i)
							for (int32 j = 0; j < w; ++j)
								pred[i][j] = LeftCol[i];
					}
				} else if (mode == NK_Av1YMode_Smooth || mode == NK_Av1YMode_Smooth_V || mode == NK_Av1YMode_Smooth_H) {
					const nk_int16 *wX = (log2W == 2)	? kSmWeightsTx4x4
										 : (log2W == 3) ? kSmWeightsTx8x8
										 : (log2W == 4) ? kSmWeightsTx16x16
										 : (log2W == 5) ? kSmWeightsTx32x32
														: kSmWeightsTx64x64;
					const nk_int16 *wY = (log2H == 2)	? kSmWeightsTx4x4
										 : (log2H == 3) ? kSmWeightsTx8x8
										 : (log2H == 4) ? kSmWeightsTx16x16
										 : (log2H == 5) ? kSmWeightsTx32x32
														: kSmWeightsTx64x64;
					if (mode == NK_Av1YMode_Smooth) {
						for (int32 i = 0; i < h; ++i)
							for (int32 j = 0; j < w; ++j) {
								const int32 sp = wY[i] * AboveRow[j] + (256 - wY[i]) * LeftCol[h - 1] +
												 wX[j] * LeftCol[i] + (256 - wX[j]) * AboveRow[w - 1];
								pred[i][j] = NkAv1Round2(sp, 9);
							}
					} else if (mode == NK_Av1YMode_Smooth_V) {
						for (int32 i = 0; i < h; ++i)
							for (int32 j = 0; j < w; ++j) {
								const int32 sp = wY[i] * AboveRow[j] + (256 - wY[i]) * LeftCol[h - 1];
								pred[i][j] = NkAv1Round2(sp, 8);
							}
					} else {
						for (int32 i = 0; i < h; ++i)
							for (int32 j = 0; j < w; ++j) {
								const int32 sp = wX[j] * LeftCol[i] + (256 - wX[j]) * AboveRow[w - 1];
								pred[i][j] = NkAv1Round2(sp, 8);
							}
					}
				} else if (mode == NK_Av1YMode_Dc) {
					int32 avg;
					if (haveLeft && haveAbove) {
						int32 sum = 0;
						for (int32 k = 0; k < h; ++k)
							sum += LeftCol[k];
						for (int32 k = 0; k < w; ++k)
							sum += AboveRow[k];
						sum += (w + h) >> 1;
						avg = sum / (w + h);
					} else if (haveLeft) {
						int32 sum = 0;
						for (int32 k = 0; k < h; ++k)
							sum += LeftCol[k];
						avg = Clip1Depth8((sum + (h >> 1)) >> log2H);
					} else if (haveAbove) {
						int32 sum = 0;
						for (int32 k = 0; k < w; ++k)
							sum += AboveRow[k];
						avg = Clip1Depth8((sum + (w >> 1)) >> log2W);
					} else {
						avg = 1 << (8 - 1);
					}
					for (int32 i = 0; i < h; ++i)
						for (int32 j = 0; j < w; ++j)
							pred[i][j] = avg;
				} else { // PAETH
					for (int32 i = 0; i < h; ++i) {
						for (int32 j = 0; j < w; ++j) {
							const int32 base = AboveRow[j] + LeftCol[i] - AboveRow[-1];
							const int32 pLeft = NkAv1Abs(base - LeftCol[i]);
							const int32 pTop = NkAv1Abs(base - AboveRow[j]);
							const int32 pTopLeft = NkAv1Abs(base - AboveRow[-1]);
							if (pLeft <= pTop && pLeft <= pTopLeft)
								pred[i][j] = LeftCol[i];
							else if (pTop <= pTopLeft)
								pred[i][j] = AboveRow[j];
							else
								pred[i][j] = AboveRow[-1];
						}
					}
				}

				for (int32 i = 0; i < h; ++i)
					for (int32 j = 0; j < w; ++j)
						CurPix(ctx, plane, x + j, y + i) = (uint8)pred[i][j];
			}

			void PredictChromaFromLuma(NkAv1Ctx &ctx, int32 plane, int32 startX, int32 startY, int32 txSz) {
				const int32 w = kTxWidth[txSz], h = kTxHeight[txSz];
				const int32 subX = ctx.seq->subsamplingX, subY = ctx.seq->subsamplingY;
				// Luma average (§7.11.5): subsampled reconstructed luma samples with 3 fractional bits.
				int32 lumaAvgSum = 0;
				int32 L[32][32];
				for (int32 i = 0; i < h; ++i) {
					int32 lumaY = (startY + i) << subY;
					lumaY = NkAv1Min(lumaY, ctx.MaxLumaH - (1 << subY));
					for (int32 j = 0; j < w; ++j) {
						int32 lumaX = (startX + j) << subX;
						lumaX = NkAv1Min(lumaX, ctx.MaxLumaW - (1 << subX));
						int32 t = 0;
						for (int32 dy = 0; dy <= subY; ++dy)
							for (int32 dx = 0; dx <= subX; ++dx)
								t += (int32)CurPix(ctx, 0, lumaX + dx, lumaY + dy);
						const int32 v = t << (3 - subX - subY);
						L[i][j] = v;
						lumaAvgSum += v;
					}
				}
				const int32 lumaAvg = NkAv1Round2(lumaAvgSum, kTxWidthLog2[txSz] + kTxHeightLog2[txSz]);
				const int32 alpha = (plane == 1) ? ctx.CflAlphaU : ctx.CflAlphaV;
				for (int32 i = 0; i < h; ++i) {
					for (int32 j = 0; j < w; ++j) {
						const int32 dc = CurPix(ctx, plane, startX + j, startY + i);
						const int32 scaledLuma = NkAv1Round2Signed(alpha * (L[i][j] - lumaAvg), 6);
						CurPix(ctx, plane, startX + j, startY + i) = (uint8)Clip1Depth8(dc + scaledLuma);
					}
				}
			}

			// -----------------------------------------------------------------------
			// BlockDecoded[plane][y][x], y,x in [-1, sbSize4>>sub]. Stored with a fixed
			// +1 bias in a 34x34 (max sbSize4=32) per-plane buffer.
			// -----------------------------------------------------------------------
			inline uint8 &BD(NkAv1Ctx &ctx, int32 plane, int32 y, int32 x) {
				return ctx.blockDecoded[plane][(usize)(y + 1) * 34 + (usize)(x + 1)];
			}

			void ClearBlockDecodedFlags(NkAv1Ctx &ctx, int32 r, int32 c, int32 sbSize4) {
				const int32 numPlanes = ctx.seq->mono ? 1 : 3;
				for (int32 plane = 0; plane < numPlanes; ++plane) {
					const int32 subX = plane > 0 ? ctx.seq->subsamplingX : 0;
					const int32 subY = plane > 0 ? ctx.seq->subsamplingY : 0;
					const int32 sbWidth4 = (ctx.miColEnd - c) >> subX;
					const int32 sbHeight4 = (ctx.miRowEnd - r) >> subY;
					for (int32 y = -1; y <= (sbSize4 >> subY); ++y) {
						for (int32 x = -1; x <= (sbSize4 >> subX); ++x) {
							if (y < 0 && x < sbWidth4)
								BD(ctx, plane, y, x) = 1;
							else if (x < 0 && y < sbHeight4)
								BD(ctx, plane, y, x) = 1;
							else
								BD(ctx, plane, y, x) = 0;
						}
					}
					BD(ctx, plane, sbSize4 >> subY, -1) = 0;
				}
			}

			void ResetBlockContext(NkAv1Ctx &ctx, int32 bw4, int32 bh4) {
				const int32 planes = 1 + 2 * (ctx.HasChroma ? 1 : 0);
				for (int32 plane = 0; plane < planes; ++plane) {
					const int32 subX = plane > 0 ? ctx.seq->subsamplingX : 0;
					const int32 subY = plane > 0 ? ctx.seq->subsamplingY : 0;
					for (int32 i = (ctx.MiCol >> subX); i < ((ctx.MiCol + bw4) >> subX); ++i) {
						ctx.aboveLevel[plane][i] = 0;
						ctx.aboveDc[plane][i] = 0;
					}
					for (int32 i = (ctx.MiRow >> subY); i < ((ctx.MiRow + bh4) >> subY); ++i) {
						ctx.leftLevel[plane][i] = 0;
						ctx.leftDc[plane][i] = 0;
					}
				}
			}

			void TransformBlock(NkAv1Ctx &ctx, int32 plane, int32 baseX, int32 baseY, int32 txSz, int32 x, int32 y) {
				const int32 startX = baseX + 4 * x;
				const int32 startY = baseY + 4 * y;
				const int32 subX = plane > 0 ? ctx.seq->subsamplingX : 0;
				const int32 subY = plane > 0 ? ctx.seq->subsamplingY : 0;
				const int32 row = (startY << subY) >> 2 /*MI_SIZE_LOG2*/;
				const int32 col = (startX << subX) >> 2;
				const int32 sbMask = ctx.seq->use128x128Superblock ? 31 : 15;
				const int32 subBlockMiRow = row & sbMask;
				const int32 subBlockMiCol = col & sbMask;
				const int32 stepX = kTxWidth[txSz] >> 2;
				const int32 stepY = kTxHeight[txSz] >> 2;
				const int32 maxX = (ctx.miCols * 4) >> subX;
				const int32 maxY = (ctx.miRows * 4) >> subY;
				if (startX >= maxX || startY >= maxY)
					return;

				if (!ctx.isInter_) {
					if ((plane == 0 && ctx.PaletteSizeY) || (plane != 0 && ctx.PaletteSizeUV)) {
						// Palette prediction unsupported -- guarded upstream (ModeInfo bails
						// out honestly before reaching here when palette would be selected).
						ctx.ok = false;
						ctx.err = "palette (non implementee)";
						return;
					}
					const bool isCfl = (plane > 0 && ctx.UVMode == NK_Av1YMode_UV_Cfl);
					const int32 mode = (plane == 0) ? ctx.YMode : (isCfl ? NK_Av1YMode_Dc : ctx.UVMode);
					const int32 log2W = kTxWidthLog2[txSz], log2H = kTxHeightLog2[txSz];
					const bool haveLeft = (plane == 0 ? ctx.AvailL : ctx.AvailLChroma) || x > 0;
					const bool haveAbove = (plane == 0 ? ctx.AvailU : ctx.AvailUChroma) || y > 0;
					const bool haveAboveRight =
						BD(ctx, plane, (subBlockMiRow >> subY) - 1, (subBlockMiCol >> subX) + stepX) != 0;
					const bool haveBelowLeft =
						BD(ctx, plane, (subBlockMiRow >> subY) + stepY, (subBlockMiCol >> subX) - 1) != 0;
					PredictIntra(ctx, plane, startX, startY, haveLeft, haveAbove, haveAboveRight, haveBelowLeft, mode,
								 log2W, log2H);
					if (isCfl)
						PredictChromaFromLuma(ctx, plane, startX, startY, txSz);
					if (plane == 0) {
						ctx.MaxLumaW = startX + stepX * 4;
						ctx.MaxLumaH = startY + stepY * 4;
					}
				}

				if (!ctx.skip_) {
					const int32 eob = Coeffs(ctx, plane, startX, startY, txSz);
					if (eob > 0)
						Reconstruct(ctx, plane, startX, startY, txSz);
				}
				for (int32 i = 0; i < stepY; ++i) {
					for (int32 j = 0; j < stepX; ++j) {
						BD(ctx, plane, (subBlockMiRow >> subY) + i, (subBlockMiCol >> subX) + j) = 1;
						Grid(ctx.loopfilterTxSizes[plane], ctx.gridStride, (row >> subY) + i, (col >> subX) + j) =
							(int8)txSz;
					}
				}
			}

			void Residual(NkAv1Ctx &ctx) {
				const int32 sbMask = ctx.seq->use128x128Superblock ? 31 : 15;
				const int32 blockW = kNum4x4BlocksWide[ctx.MiSize] * 4, blockH = kNum4x4BlocksHigh[ctx.MiSize] * 4;
				const int32 widthChunks = NkAv1Max(1, blockW >> 6);
				const int32 heightChunks = NkAv1Max(1, blockH >> 6);
				const int32 miSizeChunk = (widthChunks > 1 || heightChunks > 1) ? 12 /*BLOCK_64X64*/ : ctx.MiSize;
				(void)sbMask;
				for (int32 chunkY = 0; chunkY < heightChunks; ++chunkY) {
					for (int32 chunkX = 0; chunkX < widthChunks; ++chunkX) {
						const int32 miRowChunk = ctx.MiRow + (chunkY << 4);
						const int32 miColChunk = ctx.MiCol + (chunkX << 4);
						const int32 planes = 1 + (ctx.HasChroma ? 2 : 0);
						for (int32 plane = 0; plane < planes; ++plane) {
							const int32 txSz = ctx.Lossless ? NK_Av1TxSize_4_X4 : GetTxSize(ctx, plane, ctx.TxSize_);
							const int32 stepX = kTxWidth[txSz] >> 2, stepY = kTxHeight[txSz] >> 2;
							const int32 planeSz = GetPlaneResidualSize(ctx, miSizeChunk, plane);
							const int32 num4x4W = kNum4x4BlocksWide[planeSz], num4x4H = kNum4x4BlocksHigh[planeSz];
							const int32 subX = plane > 0 ? ctx.seq->subsamplingX : 0;
							const int32 subY = plane > 0 ? ctx.seq->subsamplingY : 0;
							if (ctx.isInter_ && !ctx.Lossless && plane == 0) {
								const int32 baseX = (miColChunk >> subX) * 4;
								const int32 baseY = (miRowChunk >> subY) * 4;
								TransformTree(ctx, baseX, baseY, num4x4W * 4, num4x4H * 4);
							} else {
								const int32 baseXBlock = (ctx.MiCol >> subX) * 4;
								const int32 baseYBlock = (ctx.MiRow >> subY) * 4;
								for (int32 y = 0; y < num4x4H; y += stepY)
									for (int32 x = 0; x < num4x4W; x += stepX)
										TransformBlock(ctx, plane, baseXBlock, baseYBlock, txSz,
													   x + ((chunkX << 4) >> subX), y + ((chunkY << 4) >> subY));
							}
						}
						(void)miColChunk;
						(void)miRowChunk;
					}
				}
			}

			// =========================================================================
			// transform_tree (§5.11.37) : parcours des blocs de transformee inter (luma).
			// =========================================================================
			void TransformTree(NkAv1Ctx &ctx, int32 startX, int32 startY, int32 w, int32 h) {
				const int32 maxX = ctx.miCols * 4;
				const int32 maxY = ctx.miRows * 4;
				if (startX >= maxX || startY >= maxY)
					return;
				const int32 row = startY >> 2;
				const int32 col = startX >> 2;
				const int32 lumaTxSz = Grid(ctx.txSizesGrid, ctx.gridStride, row, col);
				const int32 lumaW = kTxWidth[lumaTxSz];
				const int32 lumaH = kTxHeight[lumaTxSz];
				if (w <= lumaW && h <= lumaH) {
					const int32 txSz = FindTxSize(w, h);
					TransformBlock(ctx, 0, startX, startY, txSz, 0, 0);
				} else {
					if (w > h) {
						TransformTree(ctx, startX, startY, w / 2, h);
						TransformTree(ctx, startX + w / 2, startY, w / 2, h);
					} else if (w < h) {
						TransformTree(ctx, startX, startY, w, h / 2);
						TransformTree(ctx, startX, startY + h / 2, w, h / 2);
					} else {
						TransformTree(ctx, startX, startY, w / 2, h / 2);
						TransformTree(ctx, startX + w / 2, startY, w / 2, h / 2);
						TransformTree(ctx, startX, startY + h / 2, w / 2, h / 2);
						TransformTree(ctx, startX + w / 2, startY + h / 2, w / 2, h / 2);
					}
				}
			}

			// =========================================================================
			// Compensation de mouvement (§7.11.3) : single ref + compound
			// average/distance. Warp (local/global), OBMC, interintra, masques : refuses
			// en amont.
			// =========================================================================
			// Echantillon de reference avec clamping aux bords (§7.11.3.4).
			inline int32 RefPixAt(const NkAv1RefSlot &slot, int32 plane, int32 x, int32 y, int32 lastX, int32 lastY) {
				x = NkAv1Clip3(0, lastX, x);
				y = NkAv1Clip3(0, lastY, y);
				if (plane == 0)
					return slot.y[(usize)y * (usize)slot.yStride + (usize)x];
				if (plane == 1)
					return slot.u[(usize)y * (usize)slot.uvStride + (usize)x];
				return slot.v[(usize)y * (usize)slot.uvStride + (usize)x];
			}

			// Motion vector scaling process (§7.11.3.3).
			void MotionVectorScaling(NkAv1Ctx &ctx, int32 plane, const NkAv1RefSlot &slot, int32 x, int32 y,
									 const int32 *mv, int32 &startX, int32 &startY, int32 &stepX, int32 &stepY) {
				const int32 xScale =
					(int32)((((int64)slot.upscaledWidth << 14) + (ctx.fh->frameWidth / 2)) / ctx.fh->frameWidth);
				const int32 yScale =
					(int32)((((int64)slot.frameHeight << 14) + (ctx.fh->frameHeight / 2)) / ctx.fh->frameHeight);
				const int32 subX = (plane == 0) ? 0 : ctx.seq->subsamplingX;
				const int32 subY = (plane == 0) ? 0 : ctx.seq->subsamplingY;
				const int32 halfSample = 1 << (4 /*SUBPEL_BITS*/ - 1);
				const int32 origX = (x << 4) + ((2 * mv[1]) >> subX) + halfSample;
				const int32 origY = (y << 4) + ((2 * mv[0]) >> subY) + halfSample;
				const int64 baseX = (int64)origX * xScale - ((int64)halfSample << 14 /*REF_SCALE_SHIFT*/);
				const int64 baseY = (int64)origY * yScale - ((int64)halfSample << 14);
				const int32 off = (1 << (10 /*SCALE_SUBPEL_BITS*/ - 4)) / 2;
				startX = (int32)NkAv1Round2Signed64(baseX, 14 + 4 - 10) + off;
				startY = (int32)NkAv1Round2Signed64(baseY, 14 + 4 - 10) + off;
				stepX = (int32)NkAv1Round2Signed64(xScale, 14 - 10);
				stepY = (int32)NkAv1Round2Signed64(yScale, 14 - 10);
			}

			// Block inter prediction process (§7.11.3.4). Ecrit dans scratch->mcPreds[refList].
			void BlockInterPredict(NkAv1Ctx &ctx, int32 plane, const NkAv1RefSlot &slot, int32 x, int32 y, int32 xStep,
								   int32 yStep, int32 w, int32 h, int32 candRow, int32 candCol, int32 refList,
								   int32 interRound0, int32 interRound1) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				const int32 subX = (plane == 0) ? 0 : ctx.seq->subsamplingX;
				const int32 subY = (plane == 0) ? 0 : ctx.seq->subsamplingY;
				const int32 lastX = ((slot.upscaledWidth + subX) >> subX) - 1;
				const int32 lastY = ((slot.frameHeight + subY) >> subY) - 1;
				const int32 intermediateHeight = (((h - 1) * yStep + (1 << 10) - 1) >> 10) + 8;

				int32 interpFilterH = (int32)Grid(ctx.interpFilters1, ctx.gridStride, candRow, candCol);
				if (w <= 4) {
					if (interpFilterH == 0 /*EIGHTTAP*/ || interpFilterH == 2 /*EIGHTTAP_SHARP*/)
						interpFilterH = 4;
					else if (interpFilterH == 1 /*EIGHTTAP_SMOOTH*/)
						interpFilterH = 5;
				}
				for (int32 r = 0; r < intermediateHeight; ++r) {
					for (int32 c = 0; c < w; ++c) {
						int32 s = 0;
						const int32 p = x + xStep * c;
						for (int32 t = 0; t < 8; ++t)
							s += kSubpelFilters[interpFilterH][(p >> 6) & 15][t] *
								 RefPixAt(slot, plane, (p >> 10) + t - 3, (y >> 10) + r - 3, lastX, lastY);
						bs.mcIntermediate[r][c] = NkAv1Round2(s, interRound0);
					}
				}
				int32 interpFilterV = (int32)Grid(ctx.interpFilters0, ctx.gridStride, candRow, candCol);
				if (h <= 4) {
					if (interpFilterV == 0 || interpFilterV == 2)
						interpFilterV = 4;
					else if (interpFilterV == 1)
						interpFilterV = 5;
				}
				for (int32 r = 0; r < h; ++r) {
					for (int32 c = 0; c < w; ++c) {
						int32 s = 0;
						const int32 p = (y & 1023) + yStep * r;
						for (int32 t = 0; t < 8; ++t)
							s += kSubpelFilters[interpFilterV][(p >> 6) & 15][t] * bs.mcIntermediate[(p >> 10) + t][c];
						bs.mcPreds[refList][r][c] = NkAv1Round2(s, interRound1);
					}
				}
			}

			// Resolve divisor process (§7.11.3.7).
			void ResolveDivisor(int64 d, int32 &divShift, int32 &divFactor) {
				const int64 ad = d < 0 ? -d : d;
				int32 n = 0;
				{
					int64 t = ad;
					while (t != 0) {
						t >>= 1;
						++n;
					}
					--n; // FloorLog2
				}
				const int64 e = ad - ((int64)1 << n);
				int64 f;
				if (n > 8 /*DIV_LUT_BITS*/)
					f = NkAv1Round2Int64(e, n - 8);
				else
					f = e << (8 - n);
				divShift = n + 14 /*DIV_LUT_PREC_BITS*/;
				divFactor = (d < 0) ? -(int32)kDivLut[f] : (int32)kDivLut[f];
			}

			// Setup shear process (§7.11.3.6).
			bool SetupShear(const int32 *warpParams, int32 &alpha, int32 &beta, int32 &gamma, int32 &delta) {
				const int32 alpha0 = NkAv1Clip3(-32768, 32767, warpParams[2] - (1 << kWarpedModelPrecBits));
				const int32 beta0 = NkAv1Clip3(-32768, 32767, warpParams[3]);
				int32 divShift, divFactor;
				ResolveDivisor(warpParams[2], divShift, divFactor);
				const int64 v = (int64)warpParams[4] << kWarpedModelPrecBits;
				const int32 gamma0 = NkAv1Clip3(-32768, 32767, (int32)NkAv1Round2Signed64(v * divFactor, divShift));
				const int64 w = (int64)warpParams[3] * warpParams[4];
				const int32 delta0 = NkAv1Clip3(-32768, 32767,
												warpParams[5] - (int32)NkAv1Round2Signed64(w * divFactor, divShift) -
													(1 << kWarpedModelPrecBits));
				alpha = (int32)NkAv1Round2Signed64(alpha0, 6 /*WARP_PARAM_REDUCE_BITS*/) << 6;
				beta = (int32)NkAv1Round2Signed64(beta0, 6) << 6;
				gamma = (int32)NkAv1Round2Signed64(gamma0, 6) << 6;
				delta = (int32)NkAv1Round2Signed64(delta0, 6) << 6;
				if (4 * NkAv1Abs(alpha) + 7 * NkAv1Abs(beta) >= (1 << kWarpedModelPrecBits))
					return false;
				if (4 * NkAv1Abs(gamma) + 4 * NkAv1Abs(delta) >= (1 << kWarpedModelPrecBits))
					return false;
				return true;
			}

			// Warp estimation process (§7.11.3.8) : moindres carres sur CandList.
			void WarpEstimation(NkAv1Ctx &ctx) {
				int64 A[2][2] = {{0, 0}, {0, 0}};
				int64 Bx[2] = {0, 0};
				int64 By[2] = {0, 0};
				const int32 w4 = kNum4x4BlocksWide[ctx.MiSize];
				const int32 h4 = kNum4x4BlocksHigh[ctx.MiSize];
				const int32 midY = ctx.MiRow * 4 + h4 * 2 - 1;
				const int32 midX = ctx.MiCol * 4 + w4 * 2 - 1;
				const int32 suy = midY * 8;
				const int32 sux = midX * 8;
				const int32 duy = suy + ctx.mvBlk[0][0];
				const int32 dux = sux + ctx.mvBlk[0][1];
				auto lsProduct = [](int64 a, int64 b) -> int64 {
					// Produit LS de la transformée sans perte.
					return ((a * b) >> 2) + (a + b);
				};
				for (int32 i = 0; i < ctx.numSamples; ++i) {
					const int32 sy = ctx.candList[i][0] - suy;
					const int32 sx = ctx.candList[i][1] - sux;
					const int32 dy = ctx.candList[i][2] - duy;
					const int32 dx = ctx.candList[i][3] - dux;
					if (NkAv1Abs(sx - dx) < 256 /*LS_MV_MAX*/ && NkAv1Abs(sy - dy) < 256) {
						A[0][0] += lsProduct(sx, sx) + 8;
						A[0][1] += lsProduct(sx, sy) + 4;
						A[1][1] += lsProduct(sy, sy) + 8;
						Bx[0] += lsProduct(sx, dx) + 8;
						Bx[1] += lsProduct(sy, dx) + 4;
						By[0] += lsProduct(sx, dy) + 4;
						By[1] += lsProduct(sy, dy) + 8;
					}
				}
				const int64 det = A[0][0] * A[1][1] - A[0][1] * A[0][1];
				ctx.localValid = det != 0;
				if (det == 0)
					return;
				int32 divShift, divFactor;
				ResolveDivisor(det, divShift, divFactor);
				divShift -= kWarpedModelPrecBits;
				if (divShift < 0) {
					divFactor = divFactor << (-divShift);
					divShift = 0;
				}
				auto nondiag = [&](int64 v) -> int32 {
					return NkAv1Clip3(-(1 << 13) + 1, (1 << 13) - 1,
									  (int32)NkAv1Round2Signed64(v * divFactor, divShift));
				};
				auto diag = [&](int64 v) -> int32 {
					return NkAv1Clip3((1 << kWarpedModelPrecBits) - (1 << 13) + 1,
									  (1 << kWarpedModelPrecBits) + (1 << 13) - 1,
									  (int32)NkAv1Round2Signed64(v * divFactor, divShift));
				};
				ctx.localWarpParams[2] = diag(A[1][1] * Bx[0] - A[0][1] * Bx[1]);
				ctx.localWarpParams[3] = nondiag(-A[0][1] * Bx[0] + A[0][0] * Bx[1]);
				ctx.localWarpParams[4] = nondiag(A[1][1] * By[0] - A[0][1] * By[1]);
				ctx.localWarpParams[5] = diag(-A[0][1] * By[0] + A[0][0] * By[1]);
				const int32 mvx = ctx.mvBlk[0][1];
				const int32 mvy = ctx.mvBlk[0][0];
				const int64 vx = (int64)mvx * (1 << (kWarpedModelPrecBits - 3)) -
								 ((int64)midX * (ctx.localWarpParams[2] - (1 << kWarpedModelPrecBits)) +
								  (int64)midY * ctx.localWarpParams[3]);
				const int64 vy = (int64)mvy * (1 << (kWarpedModelPrecBits - 3)) -
								 ((int64)midX * ctx.localWarpParams[4] +
								  (int64)midY * (ctx.localWarpParams[5] - (1 << kWarpedModelPrecBits)));
				ctx.localWarpParams[0] = (int32)NkAv1Clip3(-(1 << 23), (1 << 23) - 1, (int32)vx);
				ctx.localWarpParams[1] = (int32)NkAv1Clip3(-(1 << 23), (1 << 23) - 1, (int32)vy);
			}

			// Block warp process (§7.11.3.5) : remplit un pave 8x8 (clippe) de mcPreds[refList].
			void BlockWarp(NkAv1Ctx &ctx, int32 useWarp, int32 plane, int32 refList, int32 x, int32 y, int32 i8,
						   int32 j8, int32 w, int32 h, int32 interRound0, int32 interRound1) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				const int32 refFrame = ctx.refFrame[refList];
				const NkAv1RefSlot *slot = SlotFor(ctx, refFrame);
				if (!slot || !slot->valid) {
					ctx.ok = false;
					ctx.err = "reference DPB invalide (warp)";
					return;
				}
				const int32 subX = (plane == 0) ? 0 : ctx.seq->subsamplingX;
				const int32 subY = (plane == 0) ? 0 : ctx.seq->subsamplingY;
				const int32 lastX = ((slot->upscaledWidth + subX) >> subX) - 1;
				const int32 lastY = ((slot->frameHeight + subY) >> subY) - 1;
				const int32 srcX = (x + j8 * 8 + 4) << subX;
				const int32 srcY = (y + i8 * 8 + 4) << subY;
				const int32 *warpParams = (useWarp == 1) ? ctx.localWarpParams : ctx.fh->gmParams[refFrame];
				const int64 dstX = (int64)warpParams[2] * srcX + (int64)warpParams[3] * srcY + warpParams[0];
				const int64 dstY = (int64)warpParams[4] * srcX + (int64)warpParams[5] * srcY + warpParams[1];
				int32 alpha, beta, gamma, delta;
				SetupShear(warpParams, alpha, beta, gamma, delta); // warpValid toujours 1 ici
				const int64 x4 = dstX >> subX;
				const int64 y4 = dstY >> subY;
				const int32 ix4 = (int32)(x4 >> kWarpedModelPrecBits);
				const int32 sx4 = (int32)(x4 & ((1 << kWarpedModelPrecBits) - 1));
				const int32 iy4 = (int32)(y4 >> kWarpedModelPrecBits);
				const int32 sy4 = (int32)(y4 & ((1 << kWarpedModelPrecBits) - 1));
				int32 intermediate[15][8];
				for (int32 i1 = -7; i1 < 8; ++i1) {
					for (int32 i2 = -4; i2 < 4; ++i2) {
						const int32 sx = sx4 + alpha * i2 + beta * i1;
						const int32 offs =
							NkAv1Round2(sx, 10 /*WARPEDDIFF_PREC_BITS*/) + 64 /*WARPEDPIXEL_PREC_SHIFTS*/;
						int32 s = 0;
						for (int32 i3 = 0; i3 < 8; ++i3)
							s += kWarpedFilters[offs][i3] *
								 RefPixAt(*slot, plane, ix4 + i2 - 3 + i3, iy4 + i1, lastX, lastY);
						intermediate[i1 + 7][i2 + 4] = NkAv1Round2(s, interRound0);
					}
				}
				for (int32 i1 = -4; i1 < NkAv1Min(4, h - i8 * 8 - 4); ++i1) {
					for (int32 i2 = -4; i2 < NkAv1Min(4, w - j8 * 8 - 4); ++i2) {
						const int32 sy = sy4 + gamma * i2 + delta * i1;
						const int32 offs = NkAv1Round2(sy, 10) + 64;
						int32 s = 0;
						for (int32 i3 = 0; i3 < 8; ++i3)
							s += kWarpedFilters[offs][i3] * intermediate[i1 + i3 + 4][i2 + 4];
						bs.mcPreds[refList][i8 * 8 + i1 + 4][j8 * 8 + i2 + 4] = NkAv1Round2(s, interRound1);
					}
				}
			}

			// =========================================================================
			// OBMC : compensation de mouvement chevauchee (§7.11.3.9) + melange (§7.11.3.10).
			// =========================================================================
			inline const int32 *GetObmcMask(int32 length) {
				static const int32 kObmcMask2[2] = {45, 64};
				static const int32 kObmcMask4[4] = {39, 50, 59, 64};
				static const int32 kObmcMask8[8] = {36, 42, 48, 53, 57, 61, 64, 64};
				static const int32 kObmcMask16[16] = {34, 37, 40, 43, 46, 49, 52, 54, 56, 58, 60, 61, 64, 64, 64, 64};
				static const int32 kObmcMask32[32] = {33, 35, 36, 38, 40, 41, 43, 44, 45, 47, 48, 50, 51, 52, 53, 55,
													  56, 57, 58, 59, 60, 60, 61, 62, 64, 64, 64, 64, 64, 64, 64, 64};
				if (length == 2)
					return kObmcMask2;
				if (length == 4)
					return kObmcMask4;
				if (length == 8)
					return kObmcMask8;
				if (length == 16)
					return kObmcMask16;
				return kObmcMask32;
			}

			// predict_overlap : prediction du voisin + melange dans CurrFrame.
			void ObmcPredictOverlap(NkAv1Ctx &ctx, int32 plane, int32 candRow, int32 candCol, int32 x4, int32 y4,
									int32 predW, int32 predH, int32 pass, const int32 *mask) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				const int32 subX = (plane == 0) ? 0 : ctx.seq->subsamplingX;
				const int32 subY = (plane == 0) ? 0 : ctx.seq->subsamplingY;
				const int16 *m = MvsAt(ctx, candRow, candCol);
				const int32 mv[2] = {m[0], m[1]};
				const int32 candRef = Grid(ctx.refFrames0, ctx.gridStride, candRow, candCol);
				const NkAv1RefSlot *slot = SlotFor(ctx, candRef);
				if (!slot || !slot->valid) {
					ctx.ok = false;
					ctx.err = "reference DPB invalide (OBMC)";
					return;
				}
				const int32 predX = (x4 * 4) >> subX;
				const int32 predY = (y4 * 4) >> subY;
				int32 startX, startY, stepX, stepY;
				MotionVectorScaling(ctx, plane, *slot, predX, predY, mv, startX, startY, stepX, stepY);
				// obmcPred stocke dans mcPreds[1] (OBMC = single ref, la liste 1 est libre).
				// Arrondis single-ref (InterRound1 = 11 en 8-bit).
				BlockInterPredict(ctx, plane, *slot, startX, startY, stepX, stepY, predW, predH, candRow, candCol, 1, 3,
								  11);
				for (int32 i = 0; i < predH; ++i) {
					for (int32 j = 0; j < predW; ++j) {
						const int32 obmcPx = Clip1Depth8(bs.mcPreds[1][i][j]);
						const int32 mval = (pass == 0) ? mask[i] : mask[j];
						uint8 &dst = CurPix(ctx, plane, predX + j, predY + i);
						dst = (uint8)NkAv1Round2(mval * (int32)dst + (64 - mval) * obmcPx, 6);
					}
				}
			}

			// Overlapped motion compensation process (§7.11.3.9).
			void OverlappedMotionCompensation(NkAv1Ctx &ctx, int32 plane, int32 w, int32 h) {
				const int32 subX = (plane == 0) ? 0 : ctx.seq->subsamplingX;
				const int32 subY = (plane == 0) ? 0 : ctx.seq->subsamplingY;
				if (ctx.AvailU) {
					if (GetPlaneResidualSize(ctx, ctx.MiSize, plane) >= 3 /*BLOCK_8X8*/) {
						const int32 pass = 0;
						const int32 w4 = kNum4x4BlocksWide[ctx.MiSize];
						int32 x4 = ctx.MiCol;
						const int32 y4 = ctx.MiRow;
						int32 nCount = 0;
						const int32 nLimit = NkAv1Min(4, (int32)kMiWidthLog2[ctx.MiSize]);
						while (nCount < nLimit && x4 < NkAv1Min(ctx.miCols, ctx.MiCol + w4)) {
							const int32 candRow = ctx.MiRow - 1;
							const int32 candCol = x4 | 1;
							const int32 candSz = Grid(ctx.miSizes, ctx.gridStride, candRow, candCol);
							const int32 step4 = NkAv1Clip3(2, 16, (int32)kNum4x4BlocksWide[candSz]);
							if ((int32)Grid(ctx.refFrames0, ctx.gridStride, candRow, candCol) > kRefIntra) {
								++nCount;
								const int32 predW = NkAv1Min(w, (step4 * 4) >> subX);
								const int32 predH = NkAv1Min(h >> 1, 32 >> subY);
								const int32 *mask = GetObmcMask(predH);
								ObmcPredictOverlap(ctx, plane, candRow, candCol, x4, y4, predW, predH, pass, mask);
								if (!ctx.ok)
									return;
							}
							x4 += step4;
						}
					}
				}
				if (ctx.AvailL) {
					const int32 pass = 1;
					const int32 h4 = kNum4x4BlocksHigh[ctx.MiSize];
					const int32 x4 = ctx.MiCol;
					int32 y4 = ctx.MiRow;
					int32 nCount = 0;
					const int32 nLimit = NkAv1Min(4, (int32)kMiHeightLog2[ctx.MiSize]);
					while (nCount < nLimit && y4 < NkAv1Min(ctx.miRows, ctx.MiRow + h4)) {
						const int32 candCol = ctx.MiCol - 1;
						const int32 candRow = y4 | 1;
						const int32 candSz = Grid(ctx.miSizes, ctx.gridStride, candRow, candCol);
						const int32 step4 = NkAv1Clip3(2, 16, (int32)kNum4x4BlocksHigh[candSz]);
						if ((int32)Grid(ctx.refFrames0, ctx.gridStride, candRow, candCol) > kRefIntra) {
							++nCount;
							const int32 predW = NkAv1Min(w >> 1, 32 >> subX);
							const int32 predH = NkAv1Min(h, (step4 * 4) >> subY);
							const int32 *mask = GetObmcMask(predW);
							ObmcPredictOverlap(ctx, plane, candRow, candCol, x4, y4, predW, predH, pass, mask);
							if (!ctx.ok)
								return;
						}
						y4 += step4;
					}
				}
			}

			// =========================================================================
			// Compound masque (§7.11.3.11 wedge mask / §7.11.3.12 difference weight mask /
			// §7.11.3.14 mask blend).
			// =========================================================================
			constexpr int32 kMaskMasterSize = 64;
			// MasterMask[dir][i][j] : construit une fois (initialise_wedge_mask_table, 1re partie).
			static uint8 gWedgeMasterMask[6][kMaskMasterSize][kMaskMasterSize];
			static bool gWedgeMasterInit = false;

			void InitWedgeMasterMask() {
				if (gWedgeMasterInit)
					return;
				const int32 w = kMaskMasterSize, h = kMaskMasterSize;
				for (int32 j = 0; j < w; ++j) {
					int32 shift = kMaskMasterSize / 4;
					for (int32 i = 0; i < h; i += 2) {
						gWedgeMasterMask[3 /*WEDGE_OBLIQUE63*/][i][j] =
							(uint8)kWedgeMasterObliqueEven[NkAv1Clip3(0, kMaskMasterSize - 1, j - shift)];
						shift -= 1;
						gWedgeMasterMask[3][i + 1][j] =
							(uint8)kWedgeMasterObliqueOdd[NkAv1Clip3(0, kMaskMasterSize - 1, j - shift)];
						gWedgeMasterMask[1 /*WEDGE_VERTICAL*/][i][j] = (uint8)kWedgeMasterVertical[j];
						gWedgeMasterMask[1][i + 1][j] = (uint8)kWedgeMasterVertical[j];
					}
				}
				for (int32 i = 0; i < h; ++i) {
					for (int32 j = 0; j < w; ++j) {
						const int32 msk = gWedgeMasterMask[3][i][j];
						gWedgeMasterMask[2 /*WEDGE_OBLIQUE27*/][j][i] = (uint8)msk;
						gWedgeMasterMask[4 /*WEDGE_OBLIQUE117*/][i][w - 1 - j] = (uint8)(64 - msk);
						gWedgeMasterMask[5 /*WEDGE_OBLIQUE153*/][w - 1 - j][i] = (uint8)(64 - msk);
						gWedgeMasterMask[0 /*WEDGE_HORIZONTAL*/][j][i] = gWedgeMasterMask[1][i][j];
					}
				}
				gWedgeMasterInit = true;
			}

			inline int32 WedgeBlockShape(int32 bsize) {
				const int32 w4 = kNum4x4BlocksWide[bsize];
				const int32 h4 = kNum4x4BlocksHigh[bsize];
				if (h4 > w4)
					return 0;
				if (h4 < w4)
					return 1;
				return 2;
			}

			// Wedge mask process (§7.11.3.11) : remplit scratch->mcMask (resolution luma).
			void WedgeMaskProcess(NkAv1Ctx &ctx, int32 w, int32 h) {
				InitWedgeMasterMask();
				NkAv1BlockScratch &bs = *ctx.scratch;
				const int32 shape = WedgeBlockShape(ctx.MiSize);
				const int32 dir = kWedgeCodebook[shape][ctx.wedgeIndexBlk][0];
				const int32 xoff = kMaskMasterSize / 2 - ((kWedgeCodebook[shape][ctx.wedgeIndexBlk][1] * w) >> 3);
				const int32 yoff = kMaskMasterSize / 2 - ((kWedgeCodebook[shape][ctx.wedgeIndexBlk][2] * h) >> 3);
				// flipSign (initialise_wedge_mask_table, 2e partie) : calcule a la volee.
				int32 sum = 0;
				for (int32 i = 0; i < w; ++i)
					sum += gWedgeMasterMask[dir][yoff][xoff + i];
				for (int32 i = 1; i < h; ++i)
					sum += gWedgeMasterMask[dir][yoff + i][xoff];
				const int32 avg = (sum + (w + h - 1) / 2) / (w + h - 1);
				const int32 flipSign = (avg < 32) ? 1 : 0;
				for (int32 i = 0; i < h; ++i)
					for (int32 j = 0; j < w; ++j) {
						const int32 m = gWedgeMasterMask[dir][yoff + i][xoff + j];
						bs.mcMask[i][j] = (uint8)((ctx.wedgeSignBlk == flipSign) ? m : 64 - m);
					}
			}

			// Difference weight mask process (§7.11.3.12) : depuis les preds LUMA.
			void DiffWtdMaskProcess(NkAv1Ctx &ctx, int32 w, int32 h, int32 interPostRound) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				for (int32 i = 0; i < h; ++i)
					for (int32 j = 0; j < w; ++j) {
						int32 diff = NkAv1Abs(bs.mcPreds[0][i][j] - bs.mcPreds[1][i][j]);
						diff = NkAv1Round2(diff, interPostRound); // BitDepth-8 == 0
						const int32 m = NkAv1Clip3(0, 64, 38 + diff / 16);
						bs.mcMask[i][j] = (uint8)(ctx.maskTypeBlk ? 64 - m : m);
					}
			}

			// Intra mode variant mask process (§7.11.3.13) : dims du PLAN courant.
			void IntraVariantMask(NkAv1Ctx &ctx, int32 w, int32 h) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				const int32 sizeScale = 128 /*MAX_SB_SIZE*/ / NkAv1Max(h, w);
				for (int32 i = 0; i < h; ++i)
					for (int32 j = 0; j < w; ++j) {
						int32 m;
						if (ctx.interIntraModeBlk == 1 /*II_V_PRED*/)
							m = kIiWeights1d[i * sizeScale];
						else if (ctx.interIntraModeBlk == 2 /*II_H_PRED*/)
							m = kIiWeights1d[j * sizeScale];
						else if (ctx.interIntraModeBlk == 3 /*II_SMOOTH_PRED*/)
							m = kIiWeights1d[NkAv1Min(i, j) * sizeScale];
						else
							m = 32;
						bs.mcMask[i][j] = (uint8)m;
					}
			}

			// Mask blend process (§7.11.3.14) : compound masque ET inter-intra.
			void MaskBlend(NkAv1Ctx &ctx, int32 plane, int32 dstX, int32 dstY, int32 w, int32 h, int32 interPostRound,
						   bool interIntra) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				const int32 subX = (plane == 0) ? 0 : ctx.seq->subsamplingX;
				const int32 subY = (plane == 0) ? 0 : ctx.seq->subsamplingY;
				for (int32 y = 0; y < h; ++y) {
					for (int32 x = 0; x < w; ++x) {
						int32 m;
						if ((!subX && !subY) || (interIntra && !ctx.wedgeInterIntraBlk)) {
							m = bs.mcMask[y][x];
						} else if (subX && !subY) {
							m = NkAv1Round2((int32)bs.mcMask[y][2 * x] + bs.mcMask[y][2 * x + 1], 1);
						} else {
							m = NkAv1Round2((int32)bs.mcMask[2 * y][2 * x] + bs.mcMask[2 * y][2 * x + 1] +
												bs.mcMask[2 * y + 1][2 * x] + bs.mcMask[2 * y + 1][2 * x + 1],
											2);
						}
						if (interIntra) {
							const int32 pred0 = Clip1Depth8(NkAv1Round2(bs.mcPreds[0][y][x], interPostRound));
							const int32 pred1 = CurPix(ctx, plane, dstX + x, dstY + y);
							CurPix(ctx, plane, dstX + x, dstY + y) =
								(uint8)NkAv1Round2(m * pred1 + (64 - m) * pred0, 6);
						} else {
							const int32 pred0 = bs.mcPreds[0][y][x];
							const int32 pred1 = bs.mcPreds[1][y][x];
							CurPix(ctx, plane, dstX + x, dstY + y) =
								(uint8)Clip1Depth8(NkAv1Round2(m * pred0 + (64 - m) * pred1, 6 + interPostRound));
						}
					}
				}
			}

			// Distance weights process (§7.11.3.15).
			void DistanceWeights(NkAv1Ctx &ctx, int32 candRow, int32 candCol, int32 &fwdWeight, int32 &bckWeight) {
				int32 dist[2];
				for (int32 refList = 0; refList < 2; ++refList) {
					const int32 rf = (refList == 0) ? (int32)Grid(ctx.refFrames0, ctx.gridStride, candRow, candCol)
													: (int32)Grid(ctx.refFrames1, ctx.gridStride, candRow, candCol);
					const int32 hint = ctx.fh->orderHints[rf];
					dist[refList] =
						NkAv1Clip3(0, kMaxFrameDistance, NkAv1Abs(GetRelativeDist(*ctx.seq, hint, ctx.fh->orderHint)));
				}
				const int32 d0 = dist[1];
				const int32 d1 = dist[0];
				const int32 order = (d0 <= d1) ? 1 : 0;
				int32 i;
				if (d0 == 0 || d1 == 0) {
					i = 3;
				} else {
					for (i = 0; i < 3; ++i) {
						const int32 c0 = kQuantDistWeight[i][order];
						const int32 c1 = kQuantDistWeight[i][1 - order];
						if (order) {
							if (d0 * c0 > d1 * c1)
								break;
						} else {
							if (d0 * c0 < d1 * c1)
								break;
						}
					}
				}
				fwdWeight = kQuantDistLookup[i][order];
				bckWeight = kQuantDistLookup[i][1 - order];
			}

			// predict_inter (§7.11.3.1).
			void PredictInter(NkAv1Ctx &ctx, int32 plane, int32 x, int32 y, int32 w, int32 h, int32 candRow,
							  int32 candCol) {
				NkAv1BlockScratch &bs = *ctx.scratch;
				const bool isCompound = (int32)Grid(ctx.refFrames1, ctx.gridStride, candRow, candCol) > kRefIntra;
				// Rounding variables (§7.11.3.2), BitDepth = 8.
				const int32 interRound0 = 3;
				const int32 interRound1 = isCompound ? 7 : 11;
				const int32 interPostRound = 2 * 7 /*FILTER_BITS*/ - (interRound0 + interRound1);

				// Warp local : estimation + validation (§7.11.3.1 etapes 2-3, plane 0).
				if (plane == 0 && ctx.motionModeBlk == kMotionLocalwarp)
					WarpEstimation(ctx);
				if (plane == 0 && ctx.motionModeBlk == kMotionLocalwarp && ctx.localValid) {
					int32 a2, b2, g2, d2;
					ctx.localValid = SetupShear(ctx.localWarpParams, a2, b2, g2, d2);
				}
				for (int32 refList = 0; refList < 1 + (isCompound ? 1 : 0); ++refList) {
					const int32 refFrame = (refList == 0)
											   ? (int32)Grid(ctx.refFrames0, ctx.gridStride, candRow, candCol)
											   : (int32)Grid(ctx.refFrames1, ctx.gridStride, candRow, candCol);
					bool globalValid = false;
					if ((ctx.YMode == NK_Av1InterYMode_Global_Mv || ctx.YMode == NK_Av1InterYMode_Global_Global_Mv) &&
						ctx.fh->gmType[refFrame] > kGmTranslation) {
						int32 a2, b2, g2, d2;
						globalValid = SetupShear(ctx.fh->gmParams[refFrame], a2, b2, g2, d2);
					}
					// useWarp (§7.11.3.1 etape 7) : 1 = warp local, 2 = warp global.
					int32 useWarp = 0;
					if (w < 8 || h < 8)
						useWarp = 0;
					else if (ctx.forceIntegerMv)
						useWarp = 0;
					else if (ctx.motionModeBlk == kMotionLocalwarp && ctx.localValid)
						useWarp = 1;
					else if ((ctx.YMode == NK_Av1InterYMode_Global_Mv ||
							  ctx.YMode == NK_Av1InterYMode_Global_Global_Mv) &&
							 ctx.fh->gmType[refFrame] > kGmTranslation && !IsScaledRef(ctx, refFrame) && globalValid)
						useWarp = 2;
					const NkAv1RefSlot *slot = SlotFor(ctx, refFrame);
					if (!slot || !slot->valid) {
						ctx.ok = false;
						ctx.err = "reference DPB invalide";
						return;
					}
					const int16 *m = MvsAt(ctx, candRow, candCol);
					const int32 mv[2] = {m[refList * 2 + 0], m[refList * 2 + 1]};
					int32 startX, startY, stepX, stepY;
					MotionVectorScaling(ctx, plane, *slot, x, y, mv, startX, startY, stepX, stepY);
					if (useWarp != 0) {
						for (int32 i8 = 0; i8 <= (h - 1) >> 3; ++i8)
							for (int32 j8 = 0; j8 <= (w - 1) >> 3; ++j8) {
								BlockWarp(ctx, useWarp, plane, refList, x, y, i8, j8, w, h, interRound0, interRound1);
								if (!ctx.ok)
									return;
							}
					} else {
						BlockInterPredict(ctx, plane, *slot, startX, startY, stepX, stepY, w, h, candRow, candCol,
										  refList, interRound0, interRound1);
					}
				}
				// Preparation du masque (§7.11.3.1) : wedge/diffwtd calcules sur le plan LUMA,
				// masque intra-variant sur le plan COURANT.
				const bool isInterIntra = ctx.isInter_ && ctx.refFrame[1] == kRefIntra;
				if (ctx.compoundTypeBlk == kCompoundWedge && plane == 0)
					WedgeMaskProcess(ctx, w, h);
				else if (ctx.compoundTypeBlk == kCompoundIntra)
					IntraVariantMask(ctx, w, h);
				else if (ctx.compoundTypeBlk == kCompoundDiffwtd && plane == 0)
					DiffWtdMaskProcess(ctx, w, h, interPostRound);

				if (isInterIntra) {
					// Melange inter + intra (la prediction intra est deja dans CurrFrame).
					MaskBlend(ctx, plane, x, y, w, h, interPostRound, true);
				} else if (!isCompound) {
					for (int32 i = 0; i < h; ++i)
						for (int32 j = 0; j < w; ++j)
							CurPix(ctx, plane, x + j, y + i) = (uint8)Clip1Depth8(bs.mcPreds[0][i][j]);
				} else if (ctx.compoundTypeBlk == kCompoundAverage) {
					for (int32 i = 0; i < h; ++i)
						for (int32 j = 0; j < w; ++j)
							CurPix(ctx, plane, x + j, y + i) = (uint8)Clip1Depth8(
								NkAv1Round2(bs.mcPreds[0][i][j] + bs.mcPreds[1][i][j], 1 + interPostRound));
				} else if (ctx.compoundTypeBlk == kCompoundDistance) {
					int32 fwdWeight, bckWeight;
					DistanceWeights(ctx, candRow, candCol, fwdWeight, bckWeight);
					for (int32 i = 0; i < h; ++i)
						for (int32 j = 0; j < w; ++j)
							CurPix(ctx, plane, x + j, y + i) = (uint8)Clip1Depth8(NkAv1Round2(
								fwdWeight * bs.mcPreds[0][i][j] + bckWeight * bs.mcPreds[1][i][j], 4 + interPostRound));
				} else {
					// COMPOUND_WEDGE / COMPOUND_DIFFWTD : melange par masque (§7.11.3.14).
					MaskBlend(ctx, plane, x, y, w, h, interPostRound, false);
				}

				// OBMC (§7.11.3.9) : melange avec les predictions des voisins.
				if (ctx.motionModeBlk == kMotionObmc)
					OverlappedMotionCompensation(ctx, plane, w, h);
			}

			// compute_prediction (§5.11.33) : chemin inter, y compris inter-intra.
			void ComputePrediction(NkAv1Ctx &ctx) {
				const int32 sbMask = ctx.seq->use128x128Superblock ? 31 : 15;
				const int32 subBlockMiRow = ctx.MiRow & sbMask;
				const int32 subBlockMiCol = ctx.MiCol & sbMask;
				for (int32 plane = 0; plane < 1 + (ctx.HasChroma ? 2 : 0); ++plane) {
					const int32 planeSz = GetPlaneResidualSize(ctx, ctx.MiSize, plane);
					const int32 num4x4W = kNum4x4BlocksWide[planeSz];
					const int32 num4x4H = kNum4x4BlocksHigh[planeSz];
					const int32 subX = (plane > 0) ? ctx.seq->subsamplingX : 0;
					const int32 subY = (plane > 0) ? ctx.seq->subsamplingY : 0;
					const int32 baseX = (ctx.MiCol >> subX) * 4;
					const int32 baseY = (ctx.MiRow >> subY) * 4;
					// Inter-intra : la prediction INTRA du bloc est generee d'abord (§5.11.33).
					if (ctx.isInter_ && ctx.refFrame[1] == kRefIntra) {
						int32 mode;
						if (ctx.interIntraModeBlk == 0 /*II_DC_PRED*/)
							mode = NK_Av1YMode_Dc;
						else if (ctx.interIntraModeBlk == 1 /*II_V_PRED*/)
							mode = NK_Av1YMode_V;
						else if (ctx.interIntraModeBlk == 2 /*II_H_PRED*/)
							mode = NK_Av1YMode_H;
						else
							mode = NK_Av1YMode_Smooth;
						const int32 log2W = 2 + kMiWidthLog2[planeSz];
						const int32 log2H = 2 + kMiHeightLog2[planeSz];
						PredictIntra(
							ctx, plane, baseX, baseY, plane == 0 ? ctx.AvailL : ctx.AvailLChroma,
							plane == 0 ? ctx.AvailU : ctx.AvailUChroma,
							BD(ctx, plane, (subBlockMiRow >> subY) - 1, (subBlockMiCol >> subX) + num4x4W) != 0,
							BD(ctx, plane, (subBlockMiRow >> subY) + num4x4H, (subBlockMiCol >> subX) - 1) != 0, mode,
							log2W, log2H);
					}
					int32 candRow = (ctx.MiRow >> subY) << subY;
					int32 candCol = (ctx.MiCol >> subX) << subX;
					int32 predW = BlockWidthOf(ctx.MiSize) >> subX;
					int32 predH = BlockHeightOf(ctx.MiSize) >> subY;
					int32 someUseIntra = 0;
					for (int32 r2 = 0; r2 < (num4x4H << subY); ++r2)
						for (int32 c2 = 0; c2 < (num4x4W << subX); ++c2)
							if ((int32)Grid(ctx.refFrames0, ctx.gridStride, candRow + r2, candCol + c2) == kRefIntra)
								someUseIntra = 1;
					if (someUseIntra) {
						predW = num4x4W * 4;
						predH = num4x4H * 4;
						candRow = ctx.MiRow;
						candCol = ctx.MiCol;
					}
					int32 r2 = 0;
					for (int32 y = 0; y < num4x4H * 4; y += predH) {
						int32 c2 = 0;
						for (int32 x = 0; x < num4x4W * 4; x += predW) {
							PredictInter(ctx, plane, baseX + x, baseY + y, predW, predH, candRow + r2, candCol + c2);
							if (!ctx.ok)
								return;
							++c2;
						}
						++r2;
					}
				}
			}
