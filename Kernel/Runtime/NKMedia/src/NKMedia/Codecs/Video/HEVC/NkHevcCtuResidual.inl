/**
 * @file NkHevcCtuResidual.inl
 * @brief NkCtuParser du décodeur HEVC : residual_coding (§7.3.8.11), arbre de transformation, part_mode,
 *        ref_idx et liste des candidats de fusion.
 * @note Morceau de NkHevcCtu.cpp (découpé le 30/12/2026), inclus à sa place DANS la structure NkCtuParser
 *       (fonctions membres, espace de noms anonyme de nkentseu::media) ; il ne se compile pas seul et ne
 *       s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

					// ---- residual_coding (§7.3.8.11) ----------------------------------
					int32 CoeffAbsLevelRemaining(int32 riceParam) {
						int32 prefix = 0;
						while (prefix < 31 && Bypass())
							++prefix;
						if (prefix < 3)
							return (prefix << riceParam) + (int32)BypassBits(riceParam);
						if (prefix >= 31 || (prefix - 3 + riceParam) > 22) {
							okFlag = false;
							return 0;
						}
						const int32 k = prefix - 3 + riceParam;
						return (((1 << (prefix - 3)) + 3 - 1) << riceParam) + (int32)BypassBits(k);
					}

					// Parse les coefficients du TU dans coeffBuf (signés) puis reconstruit
					// si frame actif. (x0,y0) = coordonnées dans le plan de cIdx.
					void ParseResidual(int32 x0, int32 y0, int32 log2TrafoSize, int32 cIdx, int32 predModeIntra) {
						const NkScanTables &sc = Scans();
						++stats->tuCount;
						const int32 nSize = 1 << log2TrafoSize;
						if (frame)
							for (int32 i = 0; i < nSize * nSize; ++i)
								coeffBuf[i] = 0;

						bool transformSkip = false;
						if (pps->transformSkipEnabled && log2TrafoSize == 2 && !cuTransquantBypass)
							transformSkip = Bin(NK_HevcCtxIdx_Transform_Skip + (cIdx ? 1 : 0)) != 0;

						// scanIdx (§7.4.9.11) — intra seulement ici.
						int32 scanIdx = kScanDiag;
						if (log2TrafoSize == 2 || (log2TrafoSize == 3 && cIdx == 0)) {
							if (predModeIntra >= 6 && predModeIntra <= 14)
								scanIdx = kScanVert;
							else if (predModeIntra >= 22 && predModeIntra <= 30)
								scanIdx = kScanHoriz;
						}

						// last_sig_coeff prefixes (TR contextés) + suffixes (bypass).
						const int32 maxPre = (log2TrafoSize << 1) - 1;
						int32 ctxOffset, ctxShift;
						if (cIdx == 0) {
							ctxOffset = 3 * (log2TrafoSize - 2) + ((log2TrafoSize - 1) >> 2);
							ctxShift = (log2TrafoSize + 1) >> 2;
						} else {
							ctxOffset = 15;
							ctxShift = log2TrafoSize - 2;
						}
						int32 lastX = 0, lastY = 0;
						while (lastX < maxPre &&
							   Bin(NK_HevcCtxIdx_Last_Sig_Coeff_X_Prefix + ctxOffset + (lastX >> ctxShift)))
							++lastX;
						while (lastY < maxPre &&
							   Bin(NK_HevcCtxIdx_Last_Sig_Coeff_Y_Prefix + ctxOffset + (lastY >> ctxShift)))
							++lastY;
						if (lastX > 3) {
							const int32 nbits = (lastX >> 1) - 1;
							lastX = (1 << nbits) * (2 + (lastX & 1)) + (int32)BypassBits(nbits);
						}
						if (lastY > 3) {
							const int32 nbits = (lastY >> 1) - 1;
							lastY = (1 << nbits) * (2 + (lastY & 1)) + (int32)BypassBits(nbits);
						}
						if (scanIdx == kScanVert) {
							const int32 t = lastX;
							lastX = lastY;
							lastY = t;
						}

						// Sélection des scans + index composé du dernier coefficient.
						const uint8 *scanXOff, *scanYOff, *scanXCg, *scanYCg;
						int32 numCoeff;
						const int32 xCgLast = lastX >> 2, yCgLast = lastY >> 2;
						if (scanIdx == kScanDiag) {
							scanXOff = sc.diag4x4X;
							scanYOff = sc.diag4x4Y;
							numCoeff = sc.diag4x4Inv[lastY & 3][lastX & 3];
							if (log2TrafoSize == 2) {
								static const uint8 one[1] = {0};
								scanXCg = one;
								scanYCg = one;
							} else if (log2TrafoSize == 3) {
								numCoeff += sc.diag2x2Inv[yCgLast][xCgLast] << 4;
								scanXCg = sc.diag2x2X;
								scanYCg = sc.diag2x2Y;
							} else if (log2TrafoSize == 4) {
								numCoeff += sc.diag4x4Inv[yCgLast][xCgLast] << 4;
								scanXCg = sc.diag4x4X;
								scanYCg = sc.diag4x4Y;
							} else {
								numCoeff += sc.diag8x8Inv[yCgLast][xCgLast] << 4;
								scanXCg = sc.diag8x8X;
								scanYCg = sc.diag8x8Y;
							}
						} else if (scanIdx == kScanHoriz) {
							scanXOff = sc.rasterX;
							scanYOff = sc.rasterY;
							scanXCg = sc.horiz2x2X;
							scanYCg = sc.horiz2x2Y;
							numCoeff = HorizComposedIdx(lastY, lastX);
						} else { // vertical = horizontal transposé
							scanXOff = sc.rasterY;
							scanYOff = sc.rasterX;
							scanXCg = sc.horiz2x2Y;
							scanYCg = sc.horiz2x2X;
							numCoeff = HorizComposedIdx(lastX, lastY);
						}
						++numCoeff;
						const int32 numLastSubset = (numCoeff - 1) >> 4;

						uint8 sbFlag[8][8] = {{0}};
						int32 greater1Ctx = 1;

						for (int32 i = numLastSubset; i >= 0; --i) {
							const int32 xCg = scanXCg[i], yCg = scanYCg[i];
							int32 implicitNonZero = 0;
							uint8 sigIdx[16];
							int32 nbSig = 0;
							const int32 offset = i << 4;

							if (i < numLastSubset && i > 0) {
								int32 ctxCg = 0;
								if (xCg < (1 << (log2TrafoSize - 2)) - 1)
									ctxCg += sbFlag[xCg + 1][yCg];
								if (yCg < (1 << (log2TrafoSize - 2)) - 1)
									ctxCg += sbFlag[xCg][yCg + 1];
								sbFlag[xCg][yCg] =
									(uint8)Bin(NK_HevcCtxIdx_Sig_Coeff_Group_Flag + Min32(ctxCg, 1) + (cIdx ? 2 : 0));
								implicitNonZero = 1;
							} else {
								sbFlag[xCg][yCg] =
									(uint8)((xCg == xCgLast && yCg == yCgLast) || (xCg == 0 && yCg == 0));
							}

							const int32 lastScanPos = numCoeff - offset - 1;
							int32 nEnd;
							if (i == numLastSubset) {
								nEnd = lastScanPos - 1;
								sigIdx[0] = (uint8)lastScanPos;
								nbSig = 1;
							} else {
								nEnd = 15;
							}

							int32 prevCsbf = 0;
							if (xCg < ((1 << log2TrafoSize) - 1) >> 2)
								prevCsbf = sbFlag[xCg + 1][yCg] ? 1 : 0;
							if (yCg < ((1 << log2TrafoSize) - 1) >> 2)
								prevCsbf += sbFlag[xCg][yCg + 1] ? 2 : 0;

							if (sbFlag[xCg][yCg] && nEnd >= 0) {
								// sig_coeff_flag — même dérivation que la référence ffmpeg.
								const uint8 *map;
								int32 scfOffset = (cIdx != 0) ? 27 : 0;
								if (log2TrafoSize == 2) {
									map = &kSigCtxIdxMap[scanIdx][0];
								} else {
									map = &kSigCtxIdxMap[scanIdx][(prevCsbf + 1) << 4];
									if (cIdx == 0) {
										if (xCg > 0 || yCg > 0)
											scfOffset += 3;
										if (log2TrafoSize == 3)
											scfOffset += (scanIdx == kScanDiag) ? 9 : 15;
										else
											scfOffset += 21;
									} else {
										scfOffset += (log2TrafoSize == 3) ? 9 : 12;
									}
								}
								const int32 nb0 = nbSig;
								for (int32 n = nEnd; n > 0; --n) {
									const int32 sig = (int32)Bin(NK_HevcCtxIdx_Sig_Coeff_Flag + map[n] + scfOffset);
									sigIdx[nbSig] = (uint8)n;
									nbSig += sig;
								}
								if (nbSig != nb0)
									implicitNonZero = 0;
								if (implicitNonZero == 0) {
									int32 dcOffset;
									if (i == 0)
										dcOffset = (cIdx == 0) ? 0 : 27;
									else
										dcOffset = 2 + scfOffset;
									sigIdx[nbSig] = 0;
									nbSig += (int32)Bin(NK_HevcCtxIdx_Sig_Coeff_Flag + dcOffset);
								} else {
									sigIdx[nbSig] = 0;
									++nbSig;
								}
							}

							if (nbSig <= 0)
								continue;
							stats->nonZeroCoeffs += nbSig;

							// greater1 (max 8), greater2 (1er greater1), signes, restes Rice.
							int32 ctxSet = (i > 0 && cIdx == 0) ? 2 : 0;
							if (i != numLastSubset && greater1Ctx == 0)
								++ctxSet;
							greater1Ctx = 1;
							uint8 g1[8] = {0, 0, 0, 0, 0, 0, 0, 0};
							int32 firstG1 = -1;
							const int32 nG1 = Min32(nbSig, 8);
							for (int32 m = 0; m < nG1; ++m) {
								const int32 inc = (ctxSet << 2) + greater1Ctx + (cIdx ? 16 : 0);
								const int32 flag = (int32)Bin(NK_HevcCtxIdx_Coeff_Abs_Greater_1 + inc);
								g1[m] = (uint8)flag;
								if (flag) {
									if (firstG1 < 0)
										firstG1 = m;
									greater1Ctx = 0;
								} else if (greater1Ctx >= 1 && greater1Ctx < 3) {
									++greater1Ctx;
								}
							}
							const int32 lastNzPos = sigIdx[0];
							const int32 firstNzPos = sigIdx[nbSig - 1];
							const bool signHidden = !cuTransquantBypass && (lastNzPos - firstNzPos >= 4);
							if (firstG1 >= 0)
								g1[firstG1] = (uint8)(g1[firstG1] +
													  Bin(NK_HevcCtxIdx_Coeff_Abs_Greater_2 + ctxSet + (cIdx ? 4 : 0)));
							const bool hide = pps->signDataHiding && signHidden;
							const int32 nbSigns = hide ? (nbSig - 1) : nbSig;
							const uint32 signBits = BypassBits(nbSigns);

							int32 riceParam = 0;
							int32 sumAbs = 0;
							for (int32 m = 0; m < nbSig; ++m) {
								nk_int64 level;
								if (m < 8) {
									level = 1 + g1[m];
									const nk_int64 escape = (m == firstG1) ? 3 : 2;
									if (level == escape) {
										level += CoeffAbsLevelRemaining(riceParam);
										if (level > (3 << riceParam))
											riceParam = Min32(riceParam + 1, 4);
									}
								} else {
									level = 1 + CoeffAbsLevelRemaining(riceParam);
									if (level > (3 << riceParam))
										riceParam = Min32(riceParam + 1, 4);
								}
								if (!okFlag)
									return;
								sumAbs += (int32)level;
								nk_int64 signedLevel = level;
								if (m < nbSigns && ((signBits >> (nbSigns - 1 - m)) & 1u))
									signedLevel = -signedLevel;
								if (hide && m == nbSig - 1 && (sumAbs & 1))
									signedLevel = -signedLevel; // signe caché = parité de la somme
								if (frame) {
									const int32 nPos = sigIdx[m];
									const int32 xC = (xCg << 2) + scanXOff[nPos];
									const int32 yC = (yCg << 2) + scanYOff[nPos];
									coeffBuf[yC * nSize + xC] = (int32)Clip3i(-32768, 32767, (int32)signedLevel);
								}
							}
						}

						if (frame)
							ReconstructResidual(cIdx, x0, y0, log2TrafoSize, transformSkip);
					}

					// ---- transform_tree / transform_unit (§7.3.8.8/10) ----------------
					void ParseTransformTree(int32 x0, int32 y0, int32 xBase, int32 yBase, int32 log2Size, int32 depth,
											int32 blkIdx, int32 pbIdx, bool parentCbfCb, bool parentCbfCr) {
						if (!okFlag)
							return;
						bool split;
						// §7.4.9.8 : max_trafo_depth vient de max_transform_hierarchy_depth_
						// INTRA (+1 si intra_split_flag) OU _INTER selon CuPredMode — PAS
						// toujours la variante intra (bug corrigé : les deux valeurs peuvent
						// différer, même si elles coïncident souvent à 0 chez x265).
						const int32 maxDepth =
							cuIsIntra ? (maxTrafoDepthIntra + (intraSplit ? 1 : 0)) : maxTrafoDepthInter;
						if (log2Size <= maxTbLog2 && log2Size > minTbLog2 && depth < maxDepth &&
							!(intraSplit && depth == 0)) {
							split = Bin(NK_HevcCtxIdx_Split_Transform + 5 - log2Size) != 0;
						} else {
							// inter_split (référence ffmpeg hls_transform_tree) : quand la
							// profondeur inter max est 0 et le CU inter n'est PAS 2Nx2N, le
							// split à la profondeur 0 est FORCÉ (pour aligner l'arbre de
							// transformées sur les limites de PU) — AUCUN bit lu pour ce cas.
							const bool interSplit =
								!cuIsIntra && maxTrafoDepthInter == 0 && curPartMode != kPart2Nx2N && depth == 0;
							split = (log2Size > maxTbLog2) || (intraSplit && depth == 0) || interSplit;
						}
						bool cbfCb = parentCbfCb, cbfCr = parentCbfCr;
						if (log2Size > 2) { // 4:2:0
							if (depth == 0 || parentCbfCb)
								cbfCb = Bin(NK_HevcCtxIdx_Cbf_Cb_CR + depth) != 0;
							else
								cbfCb = false;
							if (depth == 0 || parentCbfCr)
								cbfCr = Bin(NK_HevcCtxIdx_Cbf_Cb_CR + depth) != 0;
							else
								cbfCr = false;
						}
						if (split) {
							const int32 h = 1 << (log2Size - 1);
							const bool pbSplitLevel = intraSplit && depth == 0;
							ParseTransformTree(x0, y0, x0, y0, log2Size - 1, depth + 1, 0, pbSplitLevel ? 0 : pbIdx,
											   cbfCb, cbfCr);
							ParseTransformTree(x0 + h, y0, x0, y0, log2Size - 1, depth + 1, 1, pbSplitLevel ? 1 : pbIdx,
											   cbfCb, cbfCr);
							ParseTransformTree(x0, y0 + h, x0, y0, log2Size - 1, depth + 1, 2, pbSplitLevel ? 2 : pbIdx,
											   cbfCb, cbfCr);
							ParseTransformTree(x0 + h, y0 + h, x0, y0, log2Size - 1, depth + 1, 3,
											   pbSplitLevel ? 3 : pbIdx, cbfCb, cbfCr);
							return;
						}
						// Feuille : cbf_luma — INFÉRÉ à 1 (PAS lu) pour un CU INTER à la
						// profondeur 0 SANS cbf chroma (§7.3.8.8 : le résidu luma est alors
						// implicitement présent, cf. hls_transform_unit de la référence).
						bool cbfLuma = true;
						if (cuIsIntra || depth != 0 || cbfCb || cbfCr)
							cbfLuma = Bin(NK_HevcCtxIdx_Cbf_Luma + (depth == 0 ? 1 : 0)) != 0;
						if ((cbfLuma || cbfCb || cbfCr) && pps->cuQpDeltaEnabled && !isCuQpDeltaCoded) {
							// cu_qp_delta_abs : préfixe TR contexté (bin0 ctx+0, suite ctx+1,
							// cMax 5) + suffixe EG0 bypass, puis signe bypass si non nul.
							int32 prefix = 0, inc = 0;
							while (prefix < 5 && Bin(NK_HevcCtxIdx_Cu_Qp_Delta + inc)) {
								++prefix;
								inc = 1;
							}
							int32 v = prefix;
							if (prefix >= 5) {
								int32 k = 0;
								int32 suffix = 0;
								while (k < 7 && Bypass()) {
									suffix += 1 << k;
									++k;
								}
								if (k == 7) {
									okFlag = false;
									return;
								}
								int32 kk = k;
								while (kk--)
									suffix += (int32)Bypass() << kk;
								v += suffix;
							}
							if (v != 0 && Bypass())
								v = -v; // cu_qp_delta_sign_flag
							cuQpDeltaVal = v;
							isCuQpDeltaCoded = true;
							++stats->qpDeltaCount;
						}
						// Mode intra luma du bloc courant (partition couvrante) — -1 pour un
						// CU INTER (brique 8) : force le scan résidus en diagonal (§7.4.9.11,
						// la sélection horiz/vert selon le mode intra ne s'applique QUE si
						// CuPredMode == MODE_INTRA), et interdit toute prédiction intra tant
						// que la reconstruction inter (MC) n'est pas implémentée.
						const int32 lumaMode = cuIsIntra ? curIntraModeY[intraSplit ? pbIdx : 0] : -1;
						const int32 chromaMode = cuIsIntra ? curIntraModeC : -1;
						// Reconstruction luma : prédiction TOUJOURS (intra seulement pour
						// l'instant), résidu si cbf (parse — reconstruit seulement si frame).
						if (frame && cuIsIntra)
							PredictIntra(0, x0, y0, log2Size, lumaMode);
						if (cbfLuma)
							ParseResidual(x0, y0, log2Size, 0, lumaMode);
						if (frame && cuIsIntra)
							MarkLumaRecon(x0, y0, 1 << log2Size);
						// Chroma (4:2:0).
						if (log2Size > 2) {
							const int32 cx = x0 >> 1, cy = y0 >> 1;
							if (frame && cuIsIntra)
								PredictIntra(1, cx, cy, log2Size - 1, chromaMode);
							if (cbfCb)
								ParseResidual(cx, cy, log2Size - 1, 1, chromaMode);
							if (frame && cuIsIntra)
								PredictIntra(2, cx, cy, log2Size - 1, chromaMode);
							if (cbfCr)
								ParseResidual(cx, cy, log2Size - 1, 2, chromaMode);
							if (frame && cuIsIntra)
								MarkChromaRecon(cx, cy, 1 << (log2Size - 1));
						} else if (blkIdx == 3) {
							const int32 cx = xBase >> 1, cy = yBase >> 1;
							if (frame && cuIsIntra)
								PredictIntra(1, cx, cy, 2, chromaMode);
							if (parentCbfCb)
								ParseResidual(cx, cy, 2, 1, chromaMode);
							if (frame && cuIsIntra)
								PredictIntra(2, cx, cy, 2, chromaMode);
							if (parentCbfCr)
								ParseResidual(cx, cy, 2, 2, chromaMode);
							if (frame && cuIsIntra)
								MarkChromaRecon(cx, cy, 4);
						}
						// Déblocage §8.7.2.4 : marque cbf_luma du TU puis dérive la BS de ses
						// arêtes (intra ET inter). L'ordre importe (la BS lit cbf_luma).
						if (frame && !sh->deblockingFilterDisabled) {
							if (cbfLuma)
								MarkCbfLuma(x0, y0, 1 << log2Size);
							DeriveDeblockBs(x0, y0, log2Size);
						}
					}

					// ---- part_mode (§9.3.3.7 — CU inter, cf. ff_hevc_part_mode_decode) -
					int32 DecodePartMode(int32 log2CbSize) {
						if (Bin(NK_HevcCtxIdx_Part_Mode + 0))
							return kPart2Nx2N;
						if (log2CbSize == minCbLog2) {
							if (cuIsIntra)
								return kPartNxN;
							if (Bin(NK_HevcCtxIdx_Part_Mode + 1))
								return kPart2NxN;
							if (log2CbSize == 3)
								return kPartNx2N;
							if (Bin(NK_HevcCtxIdx_Part_Mode + 2))
								return kPartNx2N;
							return kPartNxN;
						}
						if (!sps->ampEnabled) {
							if (Bin(NK_HevcCtxIdx_Part_Mode + 1))
								return kPart2NxN;
							return kPartNx2N;
						}
						if (Bin(NK_HevcCtxIdx_Part_Mode + 1)) {
							if (Bin(NK_HevcCtxIdx_Part_Mode + 3))
								return kPart2NxN;
							return Bypass() ? kPart2NxnD : kPart2NxnU;
						}
						if (Bin(NK_HevcCtxIdx_Part_Mode + 3))
							return kPartNx2N;
						return Bypass() ? kPartnRx2N : kPartnLx2N;
					}

					// ref_idx_lx (§9.3.3.13) — ffmpeg n'utilise QU'UN SEUL jeu de contextes
					// (REF_IDX_L0_OFFSET) pour L0 ET L1 (vérifié dans la référence :
					// ff_hevc_ref_idx_lx_decode ne reçoit jamais l'offset L1) — reproduit
					// à l'identique pour rester bit-exact (les contextes ref_idx_l1
					// existent dans la table mais ne sont JAMAIS référencés).
					int32 DecodeRefIdx(int32 numRefIdxActive) {
						int32 i = 0;
						const int32 maxV = numRefIdxActive - 1;
						const int32 maxCtx = Min32(maxV, 2);
						while (i < maxCtx && Bin(NK_HevcCtxIdx_Ref_Idx_L0 + i))
							++i;
						if (i == 2)
							while (i < maxV && Bypass())
								++i;
						return i;
					}

					// mvd_coding() (§7.3.8.9/9.3.3.9) — EGk (k=1) : préfixe unaire bypass
					// (k part de 1, incrémenté tant qu'un bit=1 est lu) puis k bits de
					// suffixe puis signe. Valeur = (1<<k) + suffixe (dérivé par
					// concordance de consommation de bits avec la brique 8, qui ne
					// lisait que la structure) — retourne la valeur SIGNÉE complète
					// (brique 10 : nécessaire à la résolution du MV).
					int32 DecodeMvdComponent(int32 gt0, int32 gt1) {
						if (!gt0)
							return 0;
						if (!gt1)
							return Bypass() ? -1 : 1;
						int32 k = 1;
						while (k < 31 && Bypass())
							++k;
						uint32 suffix = 0;
						for (int32 b = 0; b < k; ++b)
							suffix = (suffix << 1) | Bypass();
						const int32 mag = (int32)((1u << k) + suffix);
						return Bypass() ? -mag : mag;
					}

					void DecodeMvd(int32 &dx, int32 &dy) {
						const int32 gt0x = (int32)Bin(NK_HevcCtxIdx_Abs_Mvd_Greater_0 + 0);
						const int32 gt0y = (int32)Bin(NK_HevcCtxIdx_Abs_Mvd_Greater_0 + 0);
						const int32 gt1x = gt0x ? (int32)Bin(NK_HevcCtxIdx_Abs_Mvd_Greater_1 + 1) : 0;
						const int32 gt1y = gt0y ? (int32)Bin(NK_HevcCtxIdx_Abs_Mvd_Greater_1 + 1) : 0;
						dx = DecodeMvdComponent(gt0x, gt1x);
						dy = DecodeMvdComponent(gt0y, gt1y);
					}

					// ---- Champ de MV par bloc 4x4 (voisinage merge/AMVP) — bi-liste ----
					// MvField complet (POD, copié par valeur, ffmpeg struct MvField) :
					// `avail` = position/bloc disponible (inter) ; `predFlag` bit0=L0,
					// bit1=L1 (3=BI) ; mv/refIdx par liste.
					struct MvField {
							bool avail = false;
							uint8 predFlag = 0;
							int32 mvx[2] = {0, 0}, mvy[2] = {0, 0};
							int32 refIdx[2] = {0, 0};
					};

					void StoreMv(int32 x0, int32 y0, int32 w, int32 h, const MvField &f) {
						for (int32 j = 0; j < h; j += 4)
							for (int32 i = 0; i < w; i += 4) {
								const int32 px = (x0 + i) >> 2, py = (y0 + j) >> 2;
								const usize idx = (usize)(py * minPuWidth + px);
								mvL0x[idx] = (int16)f.mvx[0];
								mvL0y[idx] = (int16)f.mvy[0];
								mvL1x[idx] = (int16)f.mvx[1];
								mvL1y[idx] = (int16)f.mvy[1];
								refIdxL0[idx] = (int8)f.refIdx[0];
								refIdxL1[idx] = (int8)f.refIdx[1];
								predFlag[idx] = f.predFlag;
								mvValid[idx] = 1;
							}
					}

					MvField GetMvField(int32 x, int32 y) const {
						MvField f;
						const usize idx = (usize)((y >> 2) * minPuWidth + (x >> 2));
						if (!mvValid[idx] || predFlag[idx] == 0)
							return f; // intra / indisponible
						f.avail = true;
						f.predFlag = predFlag[idx];
						f.mvx[0] = mvL0x[idx];
						f.mvy[0] = mvL0y[idx];
						f.refIdx[0] = refIdxL0[idx];
						f.mvx[1] = mvL1x[idx];
						f.mvy[1] = mvL1y[idx];
						f.refIdx[1] = refIdxL1[idx];
						return f;
					}

					// ---- Voisinage inter (§6.4.1, simplifié tuile unique/slice unique) -
					bool CandLeft(int32 x0) const {
						return x0 > 0;
					}

					bool CandUp(int32 y0) const {
						return y0 > 0;
					}

					bool CandUpLeft(int32 x0, int32 y0) const {
						return x0 > 0 && y0 > 0;
					}

					// cand_up_right_sap : dépend de l'alignement CTB (§6.4.1) — EXACT (pas
					// une approximation) pour le cas mono-tuile/mono-slice : quand le PU
					// touche le bord droit de son CTB, le voisin est le CTB diagonal
					// (déjà décodé ssi rangée précédente ET colonne suivante existent, et
					// le PU est en haut de son propre CTB) ; sinon simple cand_up.
					// ⚠️ Le voisin (x0+nPbW, y0-1) doit d'abord être DANS L'IMAGE (§6.4.1,
					// tout candidat hors image est indisponible) — un CU forcé-scindé par
					// la fenêtre d'image (dernière colonne de CTU partielle) peut avoir son
					// bord droit EXACTEMENT sur `picW` sans que x0b+nPbW touche le bord de
					// CTB (le CU est plus petit que le CTB à cause du split forcé, pas d'un
					// split volontaire) : la branche générique retournait alors `y0>0` sans
					// vérifier `x0+nPbW<picW`, un voisin hors image passait pour disponible.
					bool CandUpRight(int32 x0, int32 y0, int32 nPbW) const {
						if (x0 + nPbW >= picW || y0 <= 0)
							return false;
						const int32 ctb = 1 << ctbLog2;
						const int32 x0b = x0 & (ctb - 1), y0b = y0 & (ctb - 1);
						const int32 rx = x0 >> ctbLog2, ry = y0 >> ctbLog2;
						if (x0b + nPbW == ctb) {
							const bool ctbUpRight = (ry > 0) && (rx + 1 < picWidthInCtbs);
							return ctbUpRight && (y0b == 0);
						}
						return true;
					}

					bool CandBottomLeft(int32 x0, int32 y0, int32 nPbH) const {
						if (y0 + nPbH >= picH)
							return false;
						return x0 > 0;
					}

					bool IsDiffMer(int32 x0, int32 y0, int32 xN, int32 yN) const {
						const int32 pl = pps->log2ParallelMergeLevel;
						return ((x0 >> pl) != (xN >> pl)) || ((y0 >> pl) != (yN >> pl));
					}

					MvField GetCand(int32 xN, int32 yN, bool posOk) const {
						if (!posOk)
							return MvField{};
						return GetMvField(xN, yN);
					}

					// compare_mv_ref_idx (§8.5.3.2.3, ffmpeg mvs.c) — élagage merge : deux
					// MvField égaux si même predFlag ET (par liste active) mêmes refIdx+MV.
					// Comparaison sur refIdx BRUT (toutes les cand viennent de la trame
					// courante -> mêmes listes L0/L1, donc refIdx == POC équivalents).
					static bool CompareMvRefIdx(const MvField &a, const MvField &b) {
						if (!a.avail || !b.avail || a.predFlag != b.predFlag)
							return false;
						if (a.predFlag == 3)
							return a.refIdx[0] == b.refIdx[0] && a.mvx[0] == b.mvx[0] && a.mvy[0] == b.mvy[0] &&
								   a.refIdx[1] == b.refIdx[1] && a.mvx[1] == b.mvx[1] && a.mvy[1] == b.mvy[1];
						if (a.predFlag == 1)
							return a.refIdx[0] == b.refIdx[0] && a.mvx[0] == b.mvx[0] && a.mvy[0] == b.mvy[0];
						if (a.predFlag == 2)
							return a.refIdx[1] == b.refIdx[1] && a.mvx[1] == b.mvx[1] && a.mvy[1] == b.mvy[1];
						return false;
					}

					// POC de la référence refPicList[listX].list[refIdx] (§8.3.4).
					int32 RefPocL(int32 listX, int32 refIdx) const {
						if (listX == 0)
							return (refIdx >= 0 && refIdx < numRefsL0 && refsL0[refIdx]) ? refsL0[refIdx]->poc : 0;
						return (refIdx >= 0 && refIdx < numRefsL1 && refsL1[refIdx]) ? refsL1[refIdx]->poc : 0;
					}

					// Régime de pondération actif (§8.5.3.3.4.2/3) : P -> weighted_pred_flag,
					// B -> weighted_bipred_flag.
					bool WeightedActive() const {
						return (sh->sliceType == NK_HevcSliceType_P && pps->weightedPred) ||
							   (sh->sliceType == NK_HevcSliceType_B && pps->weightedBipred);
					}

					// mv_scale (ffmpeg mvs.c) — reproduit à l'identique : clip td/tb sur 8
					// bits, scaleFactor sur 12 bits SIGNÉS ([-2048,2047], PAS [-4096,4095]),
					// arrondi par (t+127+(t<0))>>8 (équivalent à l'arrondi signé usuel mais
					// c'est CETTE forme précise qui est normative bit-exacte).
					void ScaleMv(int32 mvx, int32 mvy, int32 td, int32 tb, int32 &outX, int32 &outY) const {
						td = Clip3i(-128, 127, td);
						tb = Clip3i(-128, 127, tb);
						const int32 tx = (16384 + Abs32(td / 2)) / td;
						const int32 scaleFactor = Clip3i(-2048, 2047, (tb * tx + 32) >> 6);
						auto scaleOne = [&](int32 v) -> int32 {
							const int32 t = scaleFactor * v;
							const int32 r = (t + 127 + (t < 0 ? 1 : 0)) >> 8;
							return Clip3i(-32768, 32767, r);
						};
						outX = scaleOne(mvx);
						outY = scaleOne(mvy);
					}

					// ---- Fusion spatiale + temporelle + combinée bi (§8.5.3.2.2, ffmpeg
					// derive_spatial_merge_candidates) — produit MvField[5]. Ordre spatial
					// A1,B1,B0,A0,B2 (exclusions de partition §8.5.3.2.3 + élagage
					// CompareMvRefIdx paires B1~A1,B0~B1,A0~A1,B2~{A1,B1}), puis temporel
					// (deux passes L0/L1), puis candidats combinés bi (B), puis nuls bi.
					void DeriveMergeCandidates(int32 x0, int32 y0, int32 nPbW, int32 nPbH, int32 partIdx,
											   int32 partMode, MvField (&list)[5], int32 &numCand) {
						const bool isB = (sh->sliceType == NK_HevcSliceType_B);
						const bool a1Excl = (partIdx == 1) &&
											(partMode == kPartNx2N || partMode == kPartnLx2N || partMode == kPartnRx2N);
						const bool b1Excl = (partIdx == 1) &&
											(partMode == kPart2NxN || partMode == kPart2NxnU || partMode == kPart2NxnD);
						// §8.5.3.2.3 : l'exclusion MER (même région d'estimation de fusion,
						// Log2ParMrgLevel) s'applique aux CINQ voisins spatiaux — A1/B1
						// compris (sans effet au niveau 2 par défaut, les PU étant alignés
						// sur 4 : décisif dès log2_parallel_merge_level > 2, cf. PMERGE).
						const MvField a1 = a1Excl ? MvField{}
												  : GetCand(x0 - 1, y0 + nPbH - 1,
															CandLeft(x0) && IsDiffMer(x0, y0, x0 - 1, y0 + nPbH - 1) &&
																SameTileLuma(x0, y0, x0 - 1, y0 + nPbH - 1));
						const MvField b1 = b1Excl ? MvField{}
												  : GetCand(x0 + nPbW - 1, y0 - 1,
															CandUp(y0) && IsDiffMer(x0, y0, x0 + nPbW - 1, y0 - 1) &&
																SameTileLuma(x0, y0, x0 + nPbW - 1, y0 - 1));
						const MvField b0 = GetCand(x0 + nPbW, y0 - 1,
												   CandUpRight(x0, y0, nPbW) && IsDiffMer(x0, y0, x0 + nPbW, y0 - 1) &&
													   SameTileLuma(x0, y0, x0 + nPbW, y0 - 1));
						const MvField a0 =
							GetCand(x0 - 1, y0 + nPbH,
									CandBottomLeft(x0, y0, nPbH) && IsDiffMer(x0, y0, x0 - 1, y0 + nPbH) &&
										SameTileLuma(x0, y0, x0 - 1, y0 + nPbH));
						const MvField b2 = GetCand(x0 - 1, y0 - 1,
												   CandUpLeft(x0, y0) && IsDiffMer(x0, y0, x0 - 1, y0 - 1) &&
													   SameTileLuma(x0, y0, x0 - 1, y0 - 1));

						numCand = 0;
						if (a1.avail)
							list[numCand++] = a1;
						if (b1.avail && !CompareMvRefIdx(b1, a1))
							list[numCand++] = b1;
						if (b0.avail && !CompareMvRefIdx(b0, b1))
							list[numCand++] = b0;
						if (a0.avail && !CompareMvRefIdx(a0, a1))
							list[numCand++] = a0;
						if (numCand != 4 && b2.avail && !CompareMvRefIdx(b2, a1) && !CompareMvRefIdx(b2, b1))
							list[numCand++] = b2;
						// Candidat temporel (§8.5.3.2.9) — deux passes X=0 puis X=1 (refIdx=0),
						// predFlag = availL0 | (availL1 << 1).
						if (sh->sliceTemporalMvpEnabled && numCand < sh->maxNumMergeCand) {
							int32 l0x = 0, l0y = 0, l1x = 0, l1y = 0;
							const bool aL0 = DeriveTemporalColocatedMv(x0, y0, nPbW, nPbH, 0, 0, l0x, l0y);
							const bool aL1 =
								isB ? DeriveTemporalColocatedMv(x0, y0, nPbW, nPbH, 1, 0, l1x, l1y) : false;
							if (aL0 || aL1) {
								MvField &c = list[numCand];
								c = MvField{};
								c.avail = true;
								c.predFlag = (uint8)((aL0 ? 1 : 0) | (aL1 ? 2 : 0));
								c.mvx[0] = l0x;
								c.mvy[0] = l0y;
								c.mvx[1] = l1x;
								c.mvy[1] = l1y;
								++numCand;
							}
						}
						const int32 numOrig = numCand;
						// Candidats de fusion bi combinés (§8.5.3.2.4, B uniquement).
						if (isB && numOrig > 1 && numOrig < sh->maxNumMergeCand) {
							for (int32 comb = 0; numCand < sh->maxNumMergeCand && comb < numOrig * (numOrig - 1);
								 ++comb) {
								const int32 l0i = kHevcL0L1CandIdx[comb][0];
								const int32 l1i = kHevcL0L1CandIdx[comb][1];
								const MvField &l0c = list[l0i];
								const MvField &l1c = list[l1i];
								if ((l0c.predFlag & 1) && (l1c.predFlag & 2) &&
									(RefPocL(0, l0c.refIdx[0]) != RefPocL(1, l1c.refIdx[1]) ||
									 l0c.mvx[0] != l1c.mvx[1] || l0c.mvy[0] != l1c.mvy[1])) {
									MvField &c = list[numCand];
									c = MvField{};
									c.avail = true;
									c.predFlag = 3;
									c.refIdx[0] = l0c.refIdx[0];
									c.refIdx[1] = l1c.refIdx[1];
									c.mvx[0] = l0c.mvx[0];
									c.mvy[0] = l0c.mvy[0];
									c.mvx[1] = l1c.mvx[1];
									c.mvy[1] = l1c.mvy[1];
									++numCand;
								}
							}
						}
						// Candidats nuls (§8.5.3.2.5) : predFlag L0 (P) ou BI (B), refIdx cyclé.
						const int32 nbRefs = isB ? Min32(numRefsL0, numRefsL1) : numRefsL0;
						int32 zeroIdx = 0;
						while (numCand < sh->maxNumMergeCand) {
							MvField &c = list[numCand];
							c = MvField{};
							c.avail = true;
							c.predFlag = (uint8)(isB ? 3 : 1);
							c.refIdx[0] = (zeroIdx < nbRefs) ? zeroIdx : 0;
							c.refIdx[1] = (zeroIdx < nbRefs) ? zeroIdx : 0;
							++numCand;
							++zeroIdx;
						}
					}
