/**
 * @file NkHevcCtuInter.inl
 * @brief NkCtuParser du décodeur HEVC : prédiction des vecteurs (AMVP, §8.5.3.2), compensation de mouvement
 *        (uni et bi), prediction_unit (§7.3.8.6), coding_unit (§7.3.8.5) et coding_quadtree (§7.3.8.4).
 * @note Morceau de NkHevcCtu.cpp (découpé le 30/12/2026), inclus à sa place DANS la structure NkCtuParser
 *       (fonctions membres, espace de noms anonyme de nkentseu::media) ; il ne se compile pas seul et ne
 *       s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

					// ---- AMVP par liste (§8.5.3.2.6/7, ffmpeg ff_hevc_luma_mv_mvp_mode) :
					// chaque voisin peut fournir le candidat via SA liste L0 OU L1 (test des
					// deux via MpMx/MpMxLt). Ordre exact : A0-exact-l0,A0-exact-l1,A1-exact-
					// l0,A1-exact-l1 ; A0-scaled..A1-scaled ; groupe B exact ; scaled B
					// seulement si !isScaledFlagL0 (+ promotion mxB->mxA). Candidat temporel
					// AMVP (§8.5.3.2.8) si < 2. `listX`/`refIdxLx` = liste et référence cible.
					// MP_MX : voisin dispose de la liste `predIdx` ET son POC == targetPoc.
					bool MpMx(const MvField &c, int32 predIdx, int32 targetPoc, int32 &mx, int32 &my) const {
						if (!c.avail || !(c.predFlag & (1 << predIdx)))
							return false;
						if (RefPocL(predIdx, c.refIdx[predIdx]) != targetPoc)
							return false;
						mx = c.mvx[predIdx];
						my = c.mvy[predIdx];
						return true;
					}

					// MP_MX_LT : voisin dispose de la liste `predIdx` (n'importe quelle réf) ->
					// MV mis à l'échelle vers targetPoc (dist_scale, court-terme uniquement).
					bool MpMxLt(const MvField &c, int32 predIdx, int32 curPoc, int32 targetPoc, int32 &mx,
								int32 &my) const {
						if (!c.avail || !(c.predFlag & (1 << predIdx)))
							return false;
						const int32 nx = c.mvx[predIdx], ny = c.mvy[predIdx];
						const int32 neighborPoc = RefPocL(predIdx, c.refIdx[predIdx]);
						if (neighborPoc == targetPoc) {
							mx = nx;
							my = ny;
							return true;
						}
						int32 td = curPoc - neighborPoc;
						if (td == 0)
							td = 1;
						const int32 tb = curPoc - targetPoc;
						ScaleMv(nx, ny, td, tb, mx, my);
						return true;
					}

					// ---- Candidat temporel bi-liste (§8.5.3.2.8/9, ffmpeg
					// derive_temporal_colocated_mvs + check_mvset + mv_scale). colPic =
					// (collocatedFromL0 ? refsL0 : refsL1)[collocatedRefIdx]. Position bas-
					// droite du PU d'abord (repliée si hors CTB/image), sinon centre. Le champ
					// colocalisé stocke le POC de CHAQUE liste (mvColRefPocL0/L1). `listX` =
					// liste cible, `targetRefIdx` = réf cible vers laquelle mettre à l'échelle.
					struct ColMv {
							uint8 predFlag = 0;
							int32 mvx[2] = {0, 0}, mvy[2] = {0, 0}, refPoc[2] = {0, 0};
					};

					static bool SampleColField(const NkHevcFrame *colPic, int32 xCol, int32 yCol, ColMv &out) {
						const int32 px = xCol >> 2, py = yCol >> 2;
						if (px < 0 || py < 0 || px >= colPic->mvColPuWidth || py >= colPic->mvColPuHeight)
							return false;
						const usize idx = (usize)(py * colPic->mvColPuWidth + px);
						out.predFlag = colPic->mvColPredFlag[idx];
						out.mvx[0] = colPic->mvColX[idx];
						out.mvy[0] = colPic->mvColY[idx];
						out.refPoc[0] = colPic->mvColRefPocL0[idx];
						out.mvx[1] = colPic->mvColL1X[idx];
						out.mvy[1] = colPic->mvColL1Y[idx];
						out.refPoc[1] = colPic->mvColRefPocL1[idx];
						return true;
					}

					// check_mvset + mv_scale (court-terme : cur_lt==col_lt==0).
					bool CheckMvSet(int32 mvx, int32 mvy, int32 colPoc, int32 colRefPoc, int32 listX,
									int32 targetRefIdx, int32 &outX, int32 &outY) const {
						const int32 colPocDiff = colPoc - colRefPoc;
						const int32 targetPoc = RefPocL(listX, targetRefIdx);
						const int32 curPocDiff = frame->poc - targetPoc;
						if (colPocDiff == curPocDiff || colPocDiff == 0) {
							outX = mvx;
							outY = mvy;
						} else {
							ScaleMv(mvx, mvy, colPocDiff, curPocDiff, outX, outY);
						}
						return true;
					}

					// derive_temporal_colocated_mvs : sélectionne la liste du bloc colocalisé
					// selon son predFlag et check_diffpicount (low-delay).
					bool DeriveColMv(const ColMv &tc, int32 colPoc, int32 listX, int32 targetRefIdx, int32 &outX,
									 int32 &outY) const {
						if (tc.predFlag == 0)
							return false; // intra
						int32 useList;
						if (!(tc.predFlag & 1))
							useList = 1; // L1 seul
						else if (tc.predFlag == 1)
							useList = 0; // L0 seul
						else {
							// BI : check_diffpicount — une réf des listes courantes a-t-elle un
							// POC > POC courant ? (sinon low-delay).
							int32 checkDiff = 0;
							for (int32 j = 0; j < 2; ++j) {
								const NkHevcFrame *const *lst = (j == 0) ? refsL0 : refsL1;
								const int32 nn = (j == 0) ? numRefsL0 : numRefsL1;
								for (int32 i = 0; i < nn; ++i)
									if (lst && lst[i] && lst[i]->poc > frame->poc) {
										++checkDiff;
										break;
									}
							}
							if (checkDiff == 0)
								useList = (listX == 0) ? 0 : 1;
							else
								useList = (!sh->collocatedFromL0) ? 0 : 1;
						}
						return CheckMvSet(tc.mvx[useList], tc.mvy[useList], colPoc, tc.refPoc[useList], listX,
										  targetRefIdx, outX, outY);
					}

					bool DeriveTemporalColocatedMv(int32 x0, int32 y0, int32 nPbW, int32 nPbH, int32 listX,
												   int32 targetRefIdx, int32 &outX, int32 &outY) const {
						if (!sh->sliceTemporalMvpEnabled)
							return false;
						const NkHevcFrame *const *colList = sh->collocatedFromL0 ? refsL0 : refsL1;
						const int32 colN = sh->collocatedFromL0 ? numRefsL0 : numRefsL1;
						const int32 ci = sh->collocatedRefIdx;
						if (ci < 0 || ci >= colN || !colList || !colList[ci])
							return false;
						const NkHevcFrame *colPic = colList[ci];
						if (colPic->mvColPredFlag.IsEmpty() || colPic->mvColPuWidth != minPuWidth ||
							colPic->mvColPuHeight != minPuHeight)
							return false; // colPic intra (I) ou résolution différente
						const int32 colPoc = colPic->poc;
						ColMv tc;
						bool have = false;
						const int32 xColBr = x0 + nPbW, yColBr = y0 + nPbH;
						if (((yColBr >> ctbLog2) == (y0 >> ctbLog2)) && yColBr < picH && xColBr < picW) {
							const int32 xColPb = (xColBr >> 4) << 4, yColPb = (yColBr >> 4) << 4;
							if (SampleColField(colPic, xColPb, yColPb, tc))
								have = DeriveColMv(tc, colPoc, listX, targetRefIdx, outX, outY);
						}
						if (!have) {
							const int32 xColCtr = x0 + (nPbW >> 1), yColCtr = y0 + (nPbH >> 1);
							const int32 xColPb = (xColCtr >> 4) << 4, yColPb = (yColCtr >> 4) << 4;
							if (SampleColField(colPic, xColPb, yColPb, tc))
								have = DeriveColMv(tc, colPoc, listX, targetRefIdx, outX, outY);
						}
						return have;
					}

					void DeriveAmvpLx(int32 x0, int32 y0, int32 nPbW, int32 nPbH, int32 listX, int32 refIdxLx,
									  int32 (&mvpX)[2], int32 (&mvpY)[2]) {
						const int32 curPoc = frame->poc;
						const int32 targetPoc = RefPocL(listX, refIdxLx);
						const int32 pL0 = listX, pL1 = 1 - listX;

						const MvField a0 = GetCand(
							x0 - 1, y0 + nPbH, CandBottomLeft(x0, y0, nPbH) && SameTileLuma(x0, y0, x0 - 1, y0 + nPbH));
						const MvField a1 =
							GetCand(x0 - 1, y0 + nPbH - 1, CandLeft(x0) && SameTileLuma(x0, y0, x0 - 1, y0 + nPbH - 1));
						const bool isScaledFlagL0 = a0.avail || a1.avail;

						bool availA = false;
						int32 ax = 0, ay = 0;
						if (a0.avail)
							availA = MpMx(a0, pL0, targetPoc, ax, ay) || MpMx(a0, pL1, targetPoc, ax, ay);
						if (!availA && a1.avail)
							availA = MpMx(a1, pL0, targetPoc, ax, ay) || MpMx(a1, pL1, targetPoc, ax, ay);
						if (!availA && a0.avail)
							availA = MpMxLt(a0, pL0, curPoc, targetPoc, ax, ay) ||
									 MpMxLt(a0, pL1, curPoc, targetPoc, ax, ay);
						if (!availA && a1.avail)
							availA = MpMxLt(a1, pL0, curPoc, targetPoc, ax, ay) ||
									 MpMxLt(a1, pL1, curPoc, targetPoc, ax, ay);

						const MvField b0 = GetCand(
							x0 + nPbW, y0 - 1, CandUpRight(x0, y0, nPbW) && SameTileLuma(x0, y0, x0 + nPbW, y0 - 1));
						const MvField b1 =
							GetCand(x0 + nPbW - 1, y0 - 1, CandUp(y0) && SameTileLuma(x0, y0, x0 + nPbW - 1, y0 - 1));
						const MvField b2 =
							GetCand(x0 - 1, y0 - 1, CandUpLeft(x0, y0) && SameTileLuma(x0, y0, x0 - 1, y0 - 1));
						bool availB = false;
						int32 bx = 0, by = 0;
						if (b0.avail)
							availB = MpMx(b0, pL0, targetPoc, bx, by) || MpMx(b0, pL1, targetPoc, bx, by);
						if (!availB && b1.avail)
							availB = MpMx(b1, pL0, targetPoc, bx, by) || MpMx(b1, pL1, targetPoc, bx, by);
						if (!availB && b2.avail)
							availB = MpMx(b2, pL0, targetPoc, bx, by) || MpMx(b2, pL1, targetPoc, bx, by);

						if (!isScaledFlagL0) {
							if (availB) {
								availA = true;
								ax = bx;
								ay = by;
							}
							availB = false;
							if (b0.avail)
								availB = MpMxLt(b0, pL0, curPoc, targetPoc, bx, by) ||
										 MpMxLt(b0, pL1, curPoc, targetPoc, bx, by);
							if (!availB && b1.avail)
								availB = MpMxLt(b1, pL0, curPoc, targetPoc, bx, by) ||
										 MpMxLt(b1, pL1, curPoc, targetPoc, bx, by);
							if (!availB && b2.avail)
								availB = MpMxLt(b2, pL0, curPoc, targetPoc, bx, by) ||
										 MpMxLt(b2, pL1, curPoc, targetPoc, bx, by);
						}

						int32 n = 0;
						if (availA) {
							mvpX[n] = ax;
							mvpY[n] = ay;
							++n;
						}
						if (availB && !(availA && ax == bx && ay == by)) {
							mvpX[n] = bx;
							mvpY[n] = by;
							++n;
						}
						if (n < 2) {
							int32 tx = 0, ty = 0;
							if (DeriveTemporalColocatedMv(x0, y0, nPbW, nPbH, listX, refIdxLx, tx, ty)) {
								mvpX[n] = tx;
								mvpY[n] = ty;
								++n;
							}
						}
						while (n < 2) {
							mvpX[n] = 0;
							mvpY[n] = 0;
							++n;
						}
					}

					// ---- Finalisation d'un échantillon MC UNI (§8.5.3.3.3/8.5.3.3.4.2) —
					// `raw` = pixel source direct (isDirect) OU sortie du dernier filtre
					// (H, V, ou V-du-HV déjà >>6) ; pondération explicite si présente
					// (WeightedActive : P->weightedPred, B->weightedBipred), avec les
					// poids/offsets de la LISTE et du refIdx effectifs.
					int32 FinalizeSample(int32 raw, bool isDirect, bool isLuma, int32 chromaIdx, int32 listX,
										 int32 refIdx) {
						const int32 mx = isLuma ? maxVal : (1 << sps->bitDepthChroma) - 1;
						if (!WeightedActive()) {
							if (isDirect)
								return raw;
							const int32 shift = 14 - bitDepth;
							const int32 offset = shift > 0 ? (1 << (shift - 1)) : 0;
							return Clip3i(0, mx, (raw + offset) >> shift);
						}
						const int32 denom = isLuma ? sh->lumaLog2WeightDenom : sh->chromaLog2WeightDenom;
						int32 wx, ox;
						if (listX == 0) {
							wx = isLuma ? sh->lumaWeightL0[refIdx] : sh->chromaWeightL0[refIdx][chromaIdx];
							ox = isLuma ? sh->lumaOffsetL0[refIdx] : sh->chromaOffsetL0[refIdx][chromaIdx];
						} else {
							wx = isLuma ? sh->lumaWeightL1[refIdx] : sh->chromaWeightL1[refIdx][chromaIdx];
							ox = isLuma ? sh->lumaOffsetL1[refIdx] : sh->chromaOffsetL1[refIdx][chromaIdx];
						}
						const int32 shift = denom + 14 - bitDepth;
						const int32 offset = shift > 0 ? (1 << (shift - 1)) : 0;
						const int32 v = isDirect ? (raw << (14 - bitDepth)) : raw;
						return Clip3i(0, mx, ((v * wx + offset) >> shift) + ox);
					}

					// Marque la zone PU comme reconstruite (§8.4.4.2.1 : une slice P/B mélange
					// CU intra et inter ; sans ce marquage, un voisin inter serait vu comme
					// absent par une CU intra adjacente -> substitution/padding erronés).
					void MarkRecon(int32 x0, int32 y0, int32 w, int32 h) {
						for (int32 j = 0; j < h; j += 4)
							for (int32 i = 0; i < w; i += 4) {
								const int32 px = (x0 + i) >> 2, py = (y0 + j) >> 2;
								if (px < minPuWidth && py < minPuHeight)
									lumaRecon[(usize)(py * minPuWidth + px)] = 1;
							}
						const int32 cw4 = ((picW >> 1) + 3) >> 2, ch4 = ((picH >> 1) + 3) >> 2;
						const int32 cx0b = x0 >> 1, cy0b = y0 >> 1, cwb = w >> 1, chb = h >> 1;
						for (int32 j = 0; j < chb; j += 4)
							for (int32 i = 0; i < cwb; i += 4) {
								const int32 px = (cx0b + i) >> 2, py = (cy0b + j) >> 2;
								if (px < cw4 && py < ch4)
									chromaRecon[(usize)(py * cw4 + px)] = 1;
							}
					}

					// ---- Interpolation MC -> intermédiaire 14 bits (§8.5.4.2, DSP put_hevc_*
					// SANS finalisation) : (0,0)->src<<6 ; H->Σhf·src ; V->Σvf·src ;
					// HV->(Σvf·tmp)>>6 (tmp = passe horizontale). Luma qpel 8 taps (mv&3,
					// mv>>2, centre -3) ; chroma epel 4 taps (mv&7, mv>>3, centre -1, 4:2:0).
					// Écrit `out[j*outStride+i]` (int16) pour j∈[0,h), i∈[0,w). Générique
					// bit-depth (§8.5.4.2) : pel <<(14-bd) ; H/V et 1re passe HV >>(bd-8)=shift1
					// (bd=8 -> shifts nuls). shift1=Min(4,bd-8) mais bd∈{8,10,12} -> bd-8.
					void ComputeInterp(const NkVector<nk_uint16> &refPlane, int32 planeW, int32 planeH, int32 baseX,
									   int32 baseY, int32 mvx, int32 mvy, int32 w, int32 h, bool isLuma, int16 *out,
									   int32 outStride) const {
						const int32 mask = isLuma ? 3 : 7;
						const int32 ish = isLuma ? 2 : 3;
						const int32 taps = isLuma ? 8 : 4;
						const int32 ctr = isLuma ? 3 : 1;
						const int32 shift1 = bitDepth - 8;
						const int32 shiftP = 14 - bitDepth;
						const int32 xFrac = mvx & mask, yFrac = mvy & mask;
						const int32 xInt = baseX + (mvx >> ish), yInt = baseY + (mvy >> ish);
						const int8 *hf = isLuma ? kHevcQpelFilters[xFrac] : kHevcEpelFilters[xFrac];
						const int8 *vf = isLuma ? kHevcQpelFilters[yFrac] : kHevcEpelFilters[yFrac];
						const nk_uint16 *srcBase = refPlane.Data();
						// Corps unique (arithmetique BIT-EXACTE) ; `S` fournit l'echantillon.
						// Interieur -> indexation directe sans clamp (vectorisable) ; bord -> clamp.
						auto body = [&](auto S) {
							if (xFrac == 0 && yFrac == 0) {
								for (int32 j = 0; j < h; ++j)
									for (int32 i = 0; i < w; ++i)
										out[j * outStride + i] = (int16)(S(xInt + i, yInt + j) << shiftP);
							} else if (yFrac == 0) {
								for (int32 j = 0; j < h; ++j)
									for (int32 i = 0; i < w; ++i) {
										int32 sum = 0;
										for (int32 k = 0; k < taps; ++k)
											sum += hf[k] * S(xInt + i + k - ctr, yInt + j);
										out[j * outStride + i] = (int16)(sum >> shift1);
									}
							} else if (xFrac == 0) {
								for (int32 j = 0; j < h; ++j)
									for (int32 i = 0; i < w; ++i) {
										int32 sum = 0;
										for (int32 k = 0; k < taps; ++k)
											sum += vf[k] * S(xInt + i, yInt + j + k - ctr);
										out[j * outStride + i] = (int16)(sum >> shift1);
									}
							} else {
								int32 tmp[(64 + 7) * 64];
								const int32 ts = 64;
								for (int32 j = 0; j < h + taps - 1; ++j)
									for (int32 i = 0; i < w; ++i) {
										int32 sum = 0;
										for (int32 k = 0; k < taps; ++k)
											sum += hf[k] * S(xInt + i + k - ctr, yInt + j - ctr);
										tmp[j * ts + i] = sum >> shift1;
									}
								for (int32 j = 0; j < h; ++j)
									for (int32 i = 0; i < w; ++i) {
										int32 sum = 0;
										for (int32 k = 0; k < taps; ++k)
											sum += vf[k] * tmp[(j + k) * ts + i];
										out[j * outStride + i] = (int16)(sum >> 6);
									}
							}
						};
						const bool interior = xInt - ctr >= 0 && yInt - ctr >= 0 &&
											  xInt + w + taps - 1 - ctr <= planeW &&
											  yInt + h + taps - 1 - ctr <= planeH;
						// Fenêtre intérieure -> chemin SIMD sur accès direct (mêmes valeurs
						// bit-exactes que `body` ci-dessus, cf. commentaire SIMD en tête de
						// fichier) ; bord -> chemin générique clampé inchangé (scalaire).
						if (interior && !(xFrac == 0 && yFrac == 0)) {
							int32 sums[kMcMaxDim * kMcMaxDim];
							if (yFrac == 0)
								McFilterHInterior(srcBase, planeW, xInt, yInt, w, h, hf, taps, ctr, shift1, sums);
							else if (xFrac == 0)
								McFilterVInterior(srcBase, planeW, xInt, yInt, w, h, vf, taps, ctr, shift1, sums);
							else
								McFilterHVInterior(srcBase, planeW, xInt, yInt, w, h, hf, vf, taps, ctr, shift1, sums);
							for (int32 j = 0; j < h; ++j)
								for (int32 i = 0; i < w; ++i)
									out[j * outStride + i] = (int16)sums[j * w + i];
						} else if (interior)
							body([srcBase, planeW](int32 xx, int32 yy) -> int32 {
								return srcBase[(usize)yy * planeW + xx];
							});
						else
							body([&](int32 xx, int32 yy) -> int32 {
								const int32 cx = Clip3i(0, planeW - 1, xx);
								const int32 cy = Clip3i(0, planeH - 1, yy);
								return srcBase[(usize)(cy * planeW + cx)];
							});
					}

					// ---- Compensation de mouvement UNI (§8.5.3.3.3, luma qpel 8 taps + chroma
					// epel 4 taps 4:2:0). `listX`/`refIdx` = liste et référence effectives
					// (L0 ou L1). Échantillonnage hors-image = étendu par bord (clamp,
					// équivalent emulated_edge_mc). Pondération explicite -> FinalizeSample.
					void ApplyMotionCompensation(int32 x0, int32 y0, int32 w, int32 h, int32 mvx, int32 mvy,
												 int32 listX, int32 refIdx) {
						const NkHevcFrame *const *refs = (listX == 0) ? refsL0 : refsL1;
						const int32 nRefs = (listX == 0) ? numRefsL0 : numRefsL1;
						if (refIdx < 0 || refIdx >= nRefs || !refs || !refs[refIdx])
							return;
						const NkHevcFrame *ref0 = refs[refIdx];
						const int32 shift1 = bitDepth - 8; // 1re/seule passe filtre (§8.5.4.2)
						// ---- Luma ----
						{
							const int32 xFrac = mvx & 3, yFrac = mvy & 3;
							const int32 xInt = x0 + (mvx >> 2), yInt = y0 + (mvy >> 2);
							const int8 *hf = kHevcQpelFilters[xFrac];
							const int8 *vf = kHevcQpelFilters[yFrac];
							nk_uint16 *dst = frame->y.Data();
							const int32 stride = frame->lumaW;
							const nk_uint16 *srcBase = ref0->y.Data();
							const int32 rw = ref0->lumaW, rh = ref0->lumaH;
							// Corps unique (arithmetique BIT-EXACTE preservee) ; `fetch` fournit
							// l'echantillon source. Deux instanciations : chemin interieur SANS
							// clamp (indexation directe -> vectorisable) et bord AVEC clamp.
							auto doLuma = [&](auto fetch) {
								if (xFrac == 0 && yFrac == 0) {
									for (int32 j = 0; j < h; ++j)
										for (int32 i = 0; i < w; ++i)
											dst[(y0 + j) * stride + (x0 + i)] = (nk_uint16)FinalizeSample(
												fetch(xInt + i, yInt + j), true, true, 0, listX, refIdx);
								} else if (yFrac == 0) {
									for (int32 j = 0; j < h; ++j)
										for (int32 i = 0; i < w; ++i) {
											int32 sum = 0;
											for (int32 k = 0; k < 8; ++k)
												sum += hf[k] * fetch(xInt + i + k - 3, yInt + j);
											dst[(y0 + j) * stride + (x0 + i)] =
												(nk_uint16)FinalizeSample(sum >> shift1, false, true, 0, listX, refIdx);
										}
								} else if (xFrac == 0) {
									for (int32 j = 0; j < h; ++j)
										for (int32 i = 0; i < w; ++i) {
											int32 sum = 0;
											for (int32 k = 0; k < 8; ++k)
												sum += vf[k] * fetch(xInt + i, yInt + j + k - 3);
											dst[(y0 + j) * stride + (x0 + i)] =
												(nk_uint16)FinalizeSample(sum >> shift1, false, true, 0, listX, refIdx);
										}
								} else {
									int32 tmp[(64 + 7) * 64];
									for (int32 j = 0; j < h + 7; ++j)
										for (int32 i = 0; i < w; ++i) {
											int32 sum = 0;
											for (int32 k = 0; k < 8; ++k)
												sum += hf[k] * fetch(xInt + i + k - 3, yInt + j - 3);
											tmp[j * 64 + i] = sum >> shift1;
										}
									for (int32 j = 0; j < h; ++j)
										for (int32 i = 0; i < w; ++i) {
											int32 sum = 0;
											for (int32 k = 0; k < 8; ++k)
												sum += vf[k] * tmp[(j + k) * 64 + i];
											dst[(y0 + j) * stride + (x0 + i)] =
												(nk_uint16)FinalizeSample(sum >> 6, false, true, 0, listX, refIdx);
										}
								}
							};
							// Fenetre source luma requise (conservatrice, couvre les 4 sous-cas) :
							// x in [xInt-3, xInt+w+3], y in [yInt-3, yInt+h+3].
							const bool interior = xInt >= 3 && yInt >= 3 && xInt + w + 4 <= rw && yInt + h + 4 <= rh;
							if (interior && !(xFrac == 0 && yFrac == 0)) {
								int32 sums[kMcMaxDim * kMcMaxDim];
								if (yFrac == 0)
									McFilterHInterior(srcBase, rw, xInt, yInt, w, h, hf, 8, 3, shift1, sums);
								else if (xFrac == 0)
									McFilterVInterior(srcBase, rw, xInt, yInt, w, h, vf, 8, 3, shift1, sums);
								else
									McFilterHVInterior(srcBase, rw, xInt, yInt, w, h, hf, vf, 8, 3, shift1, sums);
								for (int32 j = 0; j < h; ++j)
									for (int32 i = 0; i < w; ++i)
										dst[(y0 + j) * stride + (x0 + i)] =
											(nk_uint16)FinalizeSample(sums[j * w + i], false, true, 0, listX, refIdx);
							} else if (interior)
								doLuma([srcBase, rw](int32 xx, int32 yy) -> int32 {
									return srcBase[(usize)yy * rw + xx];
								});
							else
								doLuma([&](int32 xx, int32 yy) -> int32 {
									const int32 cx = Clip3i(0, rw - 1, xx);
									const int32 cy = Clip3i(0, rh - 1, yy);
									return srcBase[(usize)(cy * rw + cx)];
								});
						}
						// ---- Chroma (Cb=1, Cr=2) ----
						for (int32 cIdx = 1; cIdx <= 2; ++cIdx) {
							const int32 cx0 = x0 >> 1, cy0 = y0 >> 1, cw = w >> 1, ch = h >> 1;
							const int32 xFrac = mvx & 7, yFrac = mvy & 7;
							const int32 xInt = cx0 + (mvx >> 3), yInt = cy0 + (mvy >> 3);
							const int8 *hf = kHevcEpelFilters[xFrac];
							const int8 *vf = kHevcEpelFilters[yFrac];
							const NkVector<nk_uint16> &refPlane = (cIdx == 1) ? ref0->cb : ref0->cr;
							nk_uint16 *dst = (cIdx == 1) ? frame->cb.Data() : frame->cr.Data();
							const int32 stride = frame->chromaW;
							const int32 ci = cIdx - 1;
							const nk_uint16 *srcBase = refPlane.Data();
							const int32 rw = ref0->chromaW, rh = ref0->chromaH;
							auto doChroma = [&](auto fetch) {
								if (xFrac == 0 && yFrac == 0) {
									for (int32 j = 0; j < ch; ++j)
										for (int32 i = 0; i < cw; ++i)
											dst[(cy0 + j) * stride + (cx0 + i)] = (nk_uint16)FinalizeSample(
												fetch(xInt + i, yInt + j), true, false, ci, listX, refIdx);
								} else if (yFrac == 0) {
									for (int32 j = 0; j < ch; ++j)
										for (int32 i = 0; i < cw; ++i) {
											int32 sum = 0;
											for (int32 k = 0; k < 4; ++k)
												sum += hf[k] * fetch(xInt + i + k - 1, yInt + j);
											dst[(cy0 + j) * stride + (cx0 + i)] = (nk_uint16)FinalizeSample(
												sum >> shift1, false, false, ci, listX, refIdx);
										}
								} else if (xFrac == 0) {
									for (int32 j = 0; j < ch; ++j)
										for (int32 i = 0; i < cw; ++i) {
											int32 sum = 0;
											for (int32 k = 0; k < 4; ++k)
												sum += vf[k] * fetch(xInt + i, yInt + j + k - 1);
											dst[(cy0 + j) * stride + (cx0 + i)] = (nk_uint16)FinalizeSample(
												sum >> shift1, false, false, ci, listX, refIdx);
										}
								} else {
									int32 tmp[(32 + 3) * 32];
									for (int32 j = 0; j < ch + 3; ++j)
										for (int32 i = 0; i < cw; ++i) {
											int32 sum = 0;
											for (int32 k = 0; k < 4; ++k)
												sum += hf[k] * fetch(xInt + i + k - 1, yInt + j - 1);
											tmp[j * 32 + i] = sum >> shift1;
										}
									for (int32 j = 0; j < ch; ++j)
										for (int32 i = 0; i < cw; ++i) {
											int32 sum = 0;
											for (int32 k = 0; k < 4; ++k)
												sum += vf[k] * tmp[(j + k) * 32 + i];
											dst[(cy0 + j) * stride + (cx0 + i)] =
												(nk_uint16)FinalizeSample(sum >> 6, false, false, ci, listX, refIdx);
										}
								}
							};
							// Fenetre chroma requise : x in [xInt-1, xInt+cw+1], y in [yInt-1, yInt+ch+1].
							const bool interior = xInt >= 1 && yInt >= 1 && xInt + cw + 2 <= rw && yInt + ch + 2 <= rh;
							if (interior && !(xFrac == 0 && yFrac == 0)) {
								int32 sums[kMcMaxDim * kMcMaxDim];
								if (yFrac == 0)
									McFilterHInterior(srcBase, rw, xInt, yInt, cw, ch, hf, 4, 1, shift1, sums);
								else if (xFrac == 0)
									McFilterVInterior(srcBase, rw, xInt, yInt, cw, ch, vf, 4, 1, shift1, sums);
								else
									McFilterHVInterior(srcBase, rw, xInt, yInt, cw, ch, hf, vf, 4, 1, shift1, sums);
								for (int32 j = 0; j < ch; ++j)
									for (int32 i = 0; i < cw; ++i)
										dst[(cy0 + j) * stride + (cx0 + i)] = (nk_uint16)FinalizeSample(
											sums[j * cw + i], false, false, ci, listX, refIdx);
							} else if (interior)
								doChroma([srcBase, rw](int32 xx, int32 yy) -> int32 {
									return srcBase[(usize)yy * rw + xx];
								});
							else
								doChroma([&](int32 xx, int32 yy) -> int32 {
									const int32 cx = Clip3i(0, rw - 1, xx);
									const int32 cy = Clip3i(0, rh - 1, yy);
									return srcBase[(usize)(cy * rw + cx)];
								});
						}
						MarkRecon(x0, y0, w, h);
					}

					// ---- Compensation de mouvement BI (§8.5.3.3.4) : deux intermédiaires
					// L0/L1 combinés. Non pondéré : (predL0+predL1+64)>>7. Pondéré
					// (weighted_bipred) : (predL0·w0+predL1·w1+((o0+o1+1)<<log2Wd))>>(log2Wd+1),
					// log2Wd = denom+14-bd (8 bits : o<<(bd-8) = o).
					void ApplyMotionCompensationBi(int32 x0, int32 y0, int32 w, int32 h, int32 refL0, int32 mvx0,
												   int32 mvy0, int32 refL1, int32 mvx1, int32 mvy1) {
						if (refL0 < 0 || refL0 >= numRefsL0 || !refsL0 || !refsL0[refL0])
							return;
						if (refL1 < 0 || refL1 >= numRefsL1 || !refsL1 || !refsL1[refL1])
							return;
						const NkHevcFrame *r0 = refsL0[refL0];
						const NkHevcFrame *r1 = refsL1[refL1];
						const bool weighted = WeightedActive();
						// ---- Luma ----
						{
							int16 iL0[64 * 64], iL1[64 * 64];
							ComputeInterp(r0->y, r0->lumaW, r0->lumaH, x0, y0, mvx0, mvy0, w, h, true, iL0, w);
							ComputeInterp(r1->y, r1->lumaW, r1->lumaH, x0, y0, mvx1, mvy1, w, h, true, iL1, w);
							nk_uint16 *dst = frame->y.Data();
							const int32 stride = frame->lumaW;
							if (!weighted) {
								const int32 shift2 = 15 - bitDepth;
								const int32 off2 = 1 << (shift2 - 1);
								for (int32 j = 0; j < h; ++j)
									for (int32 i = 0; i < w; ++i)
										dst[(y0 + j) * stride + (x0 + i)] = (nk_uint16)Clip3i(
											0, maxVal, (iL0[j * w + i] + iL1[j * w + i] + off2) >> shift2);
							} else {
								const int32 denom = sh->lumaLog2WeightDenom;
								const int32 log2Wd = denom + 14 - bitDepth;
								const int32 w0 = sh->lumaWeightL0[refL0], w1 = sh->lumaWeightL1[refL1];
								const int32 o0 = sh->lumaOffsetL0[refL0], o1 = sh->lumaOffsetL1[refL1];
								const int32 add = (o0 + o1 + 1) << log2Wd;
								for (int32 j = 0; j < h; ++j)
									for (int32 i = 0; i < w; ++i)
										dst[(y0 + j) * stride + (x0 + i)] = (nk_uint16)Clip3i(
											0, maxVal,
											(iL0[j * w + i] * w0 + iL1[j * w + i] * w1 + add) >> (log2Wd + 1));
							}
						}
						// ---- Chroma (Cb=1, Cr=2) ----
						const int32 maxC = (1 << sps->bitDepthChroma) - 1;
						const int32 cx0 = x0 >> 1, cy0 = y0 >> 1, cw = w >> 1, ch = h >> 1;
						for (int32 cIdx = 1; cIdx <= 2; ++cIdx) {
							const int32 ci = cIdx - 1;
							const NkVector<nk_uint16> &p0 = (cIdx == 1) ? r0->cb : r0->cr;
							const NkVector<nk_uint16> &p1 = (cIdx == 1) ? r1->cb : r1->cr;
							int16 iC0[32 * 32], iC1[32 * 32];
							ComputeInterp(p0, r0->chromaW, r0->chromaH, cx0, cy0, mvx0, mvy0, cw, ch, false, iC0, cw);
							ComputeInterp(p1, r1->chromaW, r1->chromaH, cx0, cy0, mvx1, mvy1, cw, ch, false, iC1, cw);
							nk_uint16 *dst = (cIdx == 1) ? frame->cb.Data() : frame->cr.Data();
							const int32 stride = frame->chromaW;
							if (!weighted) {
								const int32 shift2 = 15 - bitDepth;
								const int32 off2 = 1 << (shift2 - 1);
								for (int32 j = 0; j < ch; ++j)
									for (int32 i = 0; i < cw; ++i)
										dst[(cy0 + j) * stride + (cx0 + i)] = (nk_uint16)Clip3i(
											0, maxC, (iC0[j * cw + i] + iC1[j * cw + i] + off2) >> shift2);
							} else {
								const int32 denom = sh->chromaLog2WeightDenom;
								const int32 log2Wd = denom + 14 - bitDepth;
								const int32 w0 = sh->chromaWeightL0[refL0][ci];
								const int32 w1 = sh->chromaWeightL1[refL1][ci];
								const int32 o0 = sh->chromaOffsetL0[refL0][ci];
								const int32 o1 = sh->chromaOffsetL1[refL1][ci];
								const int32 add = (o0 + o1 + 1) << log2Wd;
								for (int32 j = 0; j < ch; ++j)
									for (int32 i = 0; i < cw; ++i)
										dst[(cy0 + j) * stride + (cx0 + i)] = (nk_uint16)Clip3i(
											0, maxC,
											(iC0[j * cw + i] * w0 + iC1[j * cw + i] * w1 + add) >> (log2Wd + 1));
							}
						}
						MarkRecon(x0, y0, w, h);
					}

					// Aiguillage MC selon predFlag (§8.5.3.3.2) : L0 -> uni L0, L1 -> uni L1,
					// BI -> bi.
					void ApplyMc(int32 x0, int32 y0, int32 w, int32 h, const MvField &f) {
						if (f.predFlag == 1)
							ApplyMotionCompensation(x0, y0, w, h, f.mvx[0], f.mvy[0], 0, f.refIdx[0]);
						else if (f.predFlag == 2)
							ApplyMotionCompensation(x0, y0, w, h, f.mvx[1], f.mvy[1], 1, f.refIdx[1]);
						else if (f.predFlag == 3)
							ApplyMotionCompensationBi(x0, y0, w, h, f.refIdx[0], f.mvx[0], f.mvy[0], f.refIdx[1],
													  f.mvx[1], f.mvy[1]);
					}

					// prediction_unit() (§7.3.8.6/7) — parse CABAC identique brique 8 +
					// (brique 10, si frame != nullptr donc P mono-référence — jamais vrai
					// pour B, cf. garde-fou appelant) résolution du MV (fusion ou
					// AMVP+mvd) + application immédiate de la MC sur le rectangle PU
					// (le résidu, ajouté ensuite par transform_tree, vient PAR-DESSUS —
					// même mécanisme que PredictIntra+ReconstructResidual). Retourne
					// `merge_flag` (ou true si skip, merge inféré — §7.3.8.6).
					bool ParsePredictionUnit(int32 x0, int32 y0, int32 pw, int32 ph, int32 depth, int32 partIdx,
											 bool isSkip) {
						bool mergeFlag = isSkip;
						if (!isSkip)
							mergeFlag = Bin(NK_HevcCtxIdx_Merge_Flag) != 0;
						MvField mvf;
						bool haveMv = false;
						if (mergeFlag) {
							int32 idx = 0;
							if (sh->maxNumMergeCand > 1) {
								idx = (int32)Bin(NK_HevcCtxIdx_Merge_Idx);
								if (idx != 0)
									while (idx < sh->maxNumMergeCand - 1 && Bypass())
										++idx;
							}
							if (frame) {
								MvField list[5];
								int32 numCand;
								// §8.5.3.2.1 : quand Log2ParMrgLevel > 2 et nCbS == 8, TOUS les
								// PU du CU 8x8 partagent la MÊME liste de fusion, dérivée comme
								// pour le PU 2Nx2N couvrant le CU (xCb, yCb, 8, 8, partIdx=0).
								if (pps->log2ParallelMergeLevel > 2 && curCuLog2 == 3)
									DeriveMergeCandidates(curCuX, curCuY, 8, 8, 0, kPart2Nx2N, list, numCand);
								else
									DeriveMergeCandidates(x0, y0, pw, ph, partIdx, curPartMode, list, numCand);
								const int32 useIdx = Min32(idx, numCand - 1);
								mvf = list[useIdx];
								// Règle 8x4/4x8 (§8.5.3.2.2) : bi interdit -> forcé L0.
								if (mvf.predFlag == 3 && (pw + ph) == 12)
									mvf.predFlag = 1;
								haveMv = true;
							}
							if (frame && haveMv) {
								StoreMv(x0, y0, pw, ph, mvf);
								ApplyMc(x0, y0, pw, ph, mvf);
							}
							return true;
						}
						int32 interPredIdc = 0; // 0=L0, 1=L1, 2=BI (NkHevcSliceType NK_HevcSliceType_B)
						if (sh->sliceType == NK_HevcSliceType_B) {
							if (pw + ph == 12)
								interPredIdc = (int32)Bin(NK_HevcCtxIdx_Inter_Pred_Idc + 4);
							else if (Bin(NK_HevcCtxIdx_Inter_Pred_Idc + depth))
								interPredIdc = 2;
							else
								interPredIdc = (int32)Bin(NK_HevcCtxIdx_Inter_Pred_Idc + 4);
						}
						int32 refIdxL0Dec = 0, refIdxL1Dec = 0;
						int32 mvdX0 = 0, mvdY0 = 0, mvdX1 = 0, mvdY1 = 0;
						int32 mvpFlag0 = 0, mvpFlag1 = 0;
						if (interPredIdc != 1) { // L0 présent
							refIdxL0Dec = DecodeRefIdx(sh->numRefIdxL0Active);
							DecodeMvd(mvdX0, mvdY0);
							mvpFlag0 = (int32)Bin(NK_HevcCtxIdx_Mvp_LX_Flag);
						}
						if (interPredIdc != 0) { // L1 présent
							refIdxL1Dec = DecodeRefIdx(sh->numRefIdxL1Active);
							if (!(sh->mvdL1Zero && interPredIdc == 2))
								DecodeMvd(mvdX1, mvdY1); // sinon mvd L1 = (0,0)
							mvpFlag1 = (int32)Bin(NK_HevcCtxIdx_Mvp_LX_Flag);
						}
						if (frame) {
							mvf.predFlag = (uint8)((interPredIdc == 0) ? 1 : (interPredIdc == 1) ? 2 : 3);
							if (interPredIdc != 1) { // L0
								int32 mvpX[2], mvpY[2];
								DeriveAmvpLx(x0, y0, pw, ph, 0, refIdxL0Dec, mvpX, mvpY);
								mvf.mvx[0] = mvpX[mvpFlag0] + mvdX0;
								mvf.mvy[0] = mvpY[mvpFlag0] + mvdY0;
								mvf.refIdx[0] = refIdxL0Dec;
							}
							if (interPredIdc != 0) { // L1
								int32 mvpX[2], mvpY[2];
								DeriveAmvpLx(x0, y0, pw, ph, 1, refIdxL1Dec, mvpX, mvpY);
								mvf.mvx[1] = mvpX[mvpFlag1] + mvdX1;
								mvf.mvy[1] = mvpY[mvpFlag1] + mvdY1;
								mvf.refIdx[1] = refIdxL1Dec;
							}
							mvf.avail = true;
							haveMv = true;
						}
						if (frame && haveMv) {
							StoreMv(x0, y0, pw, ph, mvf);
							ApplyMc(x0, y0, pw, ph, mvf);
						}
						return false;
					}

					// ---- coding_unit (§7.3.8.5) — commun I/P/B (brique 8 : parse
					// structurel des CU inter — skip/merge/AMVP/mvd — SANS dérivation de
					// MV ni reconstruction ; validé comme la brique 5 CTU intra, via la
					// synchronisation CABAC). ---------------------------------------------
					void ParseCodingUnit(int32 x0, int32 y0, int32 log2CbSize, int32 depth) {
						if (!okFlag)
							return;
						++stats->cuCount;
						curCuX = x0;
						curCuY = y0;
						curCuLog2 = log2CbSize;
						cuTransquantBypass = false;
						if (pps->transquantBypassEnabled)
							cuTransquantBypass = Bin(NK_HevcCtxIdx_Cu_Transquant_Bypass) != 0;

						const int32 xCb = x0 >> minCbLog2, yCb = y0 >> minCbLog2;
						const int32 nMinCu = (1 << log2CbSize) >> minCbLog2;
						bool skipFlag = false;
						if (sh->sliceType != NK_HevcSliceType_I) {
							int32 inc = 0;
							if (x0 > 0 && SameTileLuma(x0, y0, x0 - 1, y0))
								inc += skipFlagMap[(usize)(yCb * minCbWidth + xCb - 1)];
							if (y0 > 0 && SameTileLuma(x0, y0, x0, y0 - 1))
								inc += skipFlagMap[(usize)((yCb - 1) * minCbWidth + xCb)];
							skipFlag = Bin(NK_HevcCtxIdx_Skip_Flag + inc) != 0;
						}
						for (int32 j = 0; j < nMinCu; ++j)
							for (int32 i = 0; i < nMinCu; ++i) {
								const int32 px = xCb + i, py = yCb + j;
								if (px < minCbWidth && py < minCbHeight)
									skipFlagMap[(usize)(py * minCbWidth + px)] = skipFlag ? 1 : 0;
							}

						intraSplit = false;
						cuIsIntra = true;
						int32 partMode = kPart2Nx2N;
						bool rqtRootCbf = true;

						if (skipFlag) {
							cuIsIntra = false;
							curPartMode = partMode; // kPart2Nx2N — cf. note ci-dessous
							const int32 cb = 1 << log2CbSize;
							ParsePredictionUnit(x0, y0, cb, cb, depth, 0, true);
							rqtRootCbf = false; // un CU skip n'a JAMAIS de résidu
						} else {
							if (sh->sliceType != NK_HevcSliceType_I)
								cuIsIntra = Bin(NK_HevcCtxIdx_Pred_Mode_Flag) != 0; // 1 = MODE_INTRA
							if (!cuIsIntra || log2CbSize == minCbLog2)
								partMode = DecodePartMode(log2CbSize);
							intraSplit = (partMode == kPartNxN && cuIsIntra);
							// ⭐ curPartMode DOIT être à jour AVANT la boucle des PU
							// ci-dessous (DeriveMergeCandidates, via ParsePredictionUnit,
							// lit ce membre pour les exclusions A1/B1 §8.5.3.2.3) — la
							// version précédente l'assignait APRÈS la boucle, lisant donc
							// le partMode du CU PRÉCÉDENT pour toute CU non-2Nx2N.
							curPartMode = partMode;

							// pcm_flag (§7.3.8.5) : CU intra 2Nx2N dans les bornes de taille PCM.
							bool pcmFlag = false;
							if (cuIsIntra && partMode == kPart2Nx2N && sps->pcmEnabled &&
								log2CbSize >= sps->log2MinPcmCbSize && log2CbSize <= sps->log2MaxPcmCbSize) {
								pcmFlag = Terminate() != 0; // décodé via le bin de terminaison
							}
							if (pcmFlag) {
								DecodePcm(x0, y0, log2CbSize);
								rqtRootCbf = false; // aucun transform_tree pour un bloc I_PCM
							} else if (cuIsIntra) {
								const int32 nParts = intraSplit ? 4 : 1;
								const int32 pbSize = (1 << log2CbSize) >> (intraSplit ? 1 : 0);
								bool prevFlag[4] = {false, false, false, false};
								int32 mpmIdx[4] = {0, 0, 0, 0};
								int32 rem[4] = {0, 0, 0, 0};
								for (int32 p = 0; p < nParts; ++p)
									prevFlag[p] = Bin(NK_HevcCtxIdx_Prev_Intra_Luma_Pred) != 0;
								for (int32 p = 0; p < nParts; ++p) {
									if (prevFlag[p]) {
										int32 v = 0;
										while (v < 2 && Bypass())
											++v;
										mpmIdx[p] = v;
									} else {
										rem[p] = (int32)BypassBits(5);
									}
								}
								for (int32 p = 0; p < nParts; ++p) {
									const int32 xPb = x0 + (p & 1) * pbSize;
									const int32 yPb = y0 + (p >> 1) * pbSize;
									const int32 mode = DeriveIntraMode(xPb, yPb, prevFlag[p], mpmIdx[p], rem[p]);
									curIntraModeY[p] = mode;
									StoreModes(xPb, yPb, pbSize, mode);
								}
								// intra_chroma_pred_mode (4:2:0 : un seul pour le CU).
								if (Bin(NK_HevcCtxIdx_Intra_Chroma_Pred_Mode) == 0) {
									curIntraModeC = curIntraModeY[0]; // DM
								} else {
									static const int32 kChromaModes[4] = {0, 26, 10, 1};
									const int32 idx = (int32)BypassBits(2);
									curIntraModeC = kChromaModes[idx];
									if (curIntraModeC == curIntraModeY[0])
										curIntraModeC = 34;
								}
							} else {
								// Géométrie des PU selon part_mode (§7.4.9.5) — seule la
								// somme largeur+hauteur importe (contexte inter_pred_idc),
								// et le nombre de PU (1 pour 2Nx2N, sinon 2 ou 4 pour NxN).
								struct PuRect {
										int32 x, y, w, h;
								};

								PuRect pu[4];
								int32 nPu = 0;
								const int32 cb = 1 << log2CbSize;
								switch (partMode) {
									case kPart2Nx2N:
										nPu = 1;
										pu[0] = {0, 0, cb, cb};
										break;
									case kPart2NxN:
										nPu = 2;
										pu[0] = {0, 0, cb, cb / 2};
										pu[1] = {0, cb / 2, cb, cb / 2};
										break;
									case kPartNx2N:
										nPu = 2;
										pu[0] = {0, 0, cb / 2, cb};
										pu[1] = {cb / 2, 0, cb / 2, cb};
										break;
									case kPart2NxnU:
										nPu = 2;
										pu[0] = {0, 0, cb, cb / 4};
										pu[1] = {0, cb / 4, cb, cb * 3 / 4};
										break;
									case kPart2NxnD:
										nPu = 2;
										pu[0] = {0, 0, cb, cb * 3 / 4};
										pu[1] = {0, cb * 3 / 4, cb, cb / 4};
										break;
									case kPartnLx2N:
										nPu = 2;
										pu[0] = {0, 0, cb / 4, cb};
										pu[1] = {cb / 4, 0, cb * 3 / 4, cb};
										break;
									case kPartnRx2N:
										nPu = 2;
										pu[0] = {0, 0, cb * 3 / 4, cb};
										pu[1] = {cb * 3 / 4, 0, cb / 4, cb};
										break;
									case kPartNxN:
										nPu = 4;
										pu[0] = {0, 0, cb / 2, cb / 2};
										pu[1] = {cb / 2, 0, cb / 2, cb / 2};
										pu[2] = {0, cb / 2, cb / 2, cb / 2};
										pu[3] = {cb / 2, cb / 2, cb / 2, cb / 2};
										break;
								}
								bool firstMerge = false;
								for (int32 i = 0; i < nPu; ++i) {
									const bool m = ParsePredictionUnit(x0 + pu[i].x, y0 + pu[i].y, pu[i].w, pu[i].h,
																	   depth, i, false);
									if (i == 0)
										firstMerge = m;
								}
								if (!(partMode == kPart2Nx2N && firstMerge))
									rqtRootCbf = Bin(NK_HevcCtxIdx_No_Residual_Data) != 0;
								// (sinon rqtRootCbf reste à sa valeur par défaut TRUE, inférée
								// sans lecture de bit — §7.4.9.8.)
							}
						}

						if (rqtRootCbf) {
							ParseTransformTree(x0, y0, x0, y0, log2CbSize, 0, 0, 0, false, false);
						} else if (frame && !sh->deblockingFilterDisabled) {
							// CU skip / CU inter sans résidu (pas de transform_tree, donc pas
							// de feuille) : la BS des arêtes du CU se dérive ici (§8.7.2.4,
							// cbf_luma implicitement 0 pour tout le CU).
							DeriveDeblockBs(x0, y0, log2CbSize);
						}

						// QP final du CU -> carte de voisinage + qPY_PREV du prochain groupe
						// (calculé même pour un CU skip/inter sans résidu, §8.6.1).
						if (frame) {
							const int32 qpY = CurrentQpY();
							lastCuQpY = qpY;
							for (int32 j = 0; j < nMinCu; ++j)
								for (int32 i = 0; i < nMinCu; ++i) {
									const int32 px = xCb + i, py = yCb + j;
									if (px < minCbWidth && py < minCbHeight)
										qpMap[(usize)(py * minCbWidth + px)] = (int8)qpY;
								}
						}
					}

					// ---- coding_quadtree (§7.3.8.4) -----------------------------------
					void ParseCodingQuadtree(int32 x0, int32 y0, int32 log2CbSize, int32 depth) {
						if (!okFlag)
							return;
						const int32 size = 1 << log2CbSize;
						bool split;
						if (x0 + size <= picW && y0 + size <= picH && log2CbSize > minCbLog2) {
							int32 inc = 0;
							const int32 xCb = x0 >> minCbLog2, yCb = y0 >> minCbLog2;
							if (x0 > 0 && SameTileLuma(x0, y0, x0 - 1, y0) &&
								ctDepth[(usize)(yCb * minCbWidth + xCb - 1)] > depth)
								++inc;
							if (y0 > 0 && SameTileLuma(x0, y0, x0, y0 - 1) &&
								ctDepth[(usize)((yCb - 1) * minCbWidth + xCb)] > depth)
								++inc;
							split = Bin(NK_HevcCtxIdx_Split_Cu_Flag + inc) != 0;
						} else {
							split = log2CbSize > minCbLog2; // hors image : split forcé si possible
						}
						if (pps->cuQpDeltaEnabled && log2CbSize >= log2MinCuQpDeltaSize)
							StartQuantGroup(x0, y0); // nouveau groupe de quantification
						if (split) {
							const int32 h = size >> 1;
							if (x0 < picW && y0 < picH)
								ParseCodingQuadtree(x0, y0, log2CbSize - 1, depth + 1);
							if (x0 + h < picW && y0 < picH)
								ParseCodingQuadtree(x0 + h, y0, log2CbSize - 1, depth + 1);
							if (x0 < picW && y0 + h < picH)
								ParseCodingQuadtree(x0, y0 + h, log2CbSize - 1, depth + 1);
							if (x0 + h < picW && y0 + h < picH)
								ParseCodingQuadtree(x0 + h, y0 + h, log2CbSize - 1, depth + 1);
							return;
						}
						// Feuille : mémorise la profondeur pour le contexte des voisins.
						const int32 xCb = x0 >> minCbLog2, yCb = y0 >> minCbLog2;
						const int32 nMin = size >> minCbLog2;
						for (int32 j = 0; j < nMin; ++j)
							for (int32 i = 0; i < nMin; ++i) {
								const int32 px = xCb + i, py = yCb + j;
								if (px < minCbWidth && py < minCbHeight)
									ctDepth[(usize)(py * minCbWidth + px)] = (uint8)depth;
							}
						ParseCodingUnit(x0, y0, log2CbSize, depth);
					}
