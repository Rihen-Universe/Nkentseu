/**
 * @file NkVp9DecoderInter.inl
 * @brief Décodeur VP9, briques 6c et 6 : compensation de mouvement non mise à l'échelle (vpx_convolve,
 *        vp9_reconinter), vecteurs candidats, segmentation temporelle, contextes de prédiction, lecture des
 *        modes, références et vecteurs des blocs inter.
 * @note Morceau de NkVp9Decoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// =================================================================
			// BRIQUE 6c — COMPENSATION DE MOUVEMENT (port fidèle vpx_convolve.c +
			// vp9_reconinter.c, cas NON-SCALÉ uniquement : x_step_q4=y_step_q4=16).
			// =================================================================

			inline uint8 ClipPixelU8(int32 v) {
				return (uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
			}

			inline int32 RoundPow2(int32 v, int32 n) {
				return (v + (1 << (n - 1))) >> n;
			}

			// vpx_convolve8_c (non scalé) : horizontal puis vertical, 8 taps Q7.
			void Vp9Convolve8(const uint8 *src, int32 srcStride, uint8 *dst, int32 dstStride, const int16 kernel[16][8],
							  int32 x0q4, int32 y0q4, int32 w, int32 h, bool avgMode) {
				uint8 temp[64 * 80];
				const int32 interH = (((h - 1) * 16 + y0q4) >> 4) + 8;
				const uint8 *s = src - srcStride * 3 - 3;
				for (int32 y = 0; y < interH; ++y) {
					int32 xq4 = x0q4;
					for (int32 x = 0; x < w; ++x) {
						const uint8 *sx = s + (xq4 >> 4);
						const int16 *f = kernel[xq4 & 15];
						int32 sum = 0;
						for (int32 k = 0; k < 8; ++k)
							sum += sx[k] * f[k];
						temp[y * 64 + x] = ClipPixelU8(RoundPow2(sum, 7));
						xq4 += 16;
					}
					s += srcStride;
				}
				for (int32 x = 0; x < w; ++x) {
					int32 yq4 = y0q4;
					for (int32 y = 0; y < h; ++y) {
						const uint8 *ty = temp + (yq4 >> 4) * 64 + x;
						const int16 *f = kernel[yq4 & 15];
						int32 sum = 0;
						for (int32 k = 0; k < 8; ++k)
							sum += ty[k * 64] * f[k];
						const uint8 v = ClipPixelU8(RoundPow2(sum, 7));
						dst[y * dstStride + x] = avgMode ? (uint8)((dst[y * dstStride + x] + v + 1) >> 1) : v;
						yq4 += 16;
					}
				}
			}

			int32 RoundMvCompQ2(int32 v) {
				return (v < 0 ? v - 1 : v + 1) / 2;
			}

			int32 RoundMvCompQ4(int32 v) {
				return (v < 0 ? v - 2 : v + 2) / 4;
			}

			// average_split_mvs (reconinter.c) : MV chroma sous-échantillonnée depuis
			// les MV des sous-blocs 4x4 luma couverts.
			NkSimpleMv AverageSplitMvs(const NkMiCell &mi, int32 ref, int32 block, int32 ssx, int32 ssy) {
				const int32 ssIdx = ((ssx > 0) ? 2 : 0) | ((ssy > 0) ? 1 : 0);
				switch (ssIdx) {
					case 0:
						return mi.bmiMv[block][ref];
					case 1:
						return NkSimpleMv{(int16)RoundMvCompQ2(mi.bmiMv[block][ref].row + mi.bmiMv[block + 2][ref].row),
										(int16)RoundMvCompQ2(mi.bmiMv[block][ref].col + mi.bmiMv[block + 2][ref].col)};
					case 2:
						return NkSimpleMv{(int16)RoundMvCompQ2(mi.bmiMv[block][ref].row + mi.bmiMv[block + 1][ref].row),
										(int16)RoundMvCompQ2(mi.bmiMv[block][ref].col + mi.bmiMv[block + 1][ref].col)};
					default: {
						int32 r = 0, c = 0;
						for (int32 k = 0; k < 4; ++k) {
							r += mi.bmiMv[k][ref].row;
							c += mi.bmiMv[k][ref].col;
						}
						return NkSimpleMv{(int16)RoundMvCompQ4(r), (int16)RoundMvCompQ4(c)};
					}
				}
			}

			// build_inter_predictors (une région rectangulaire d'UN plan, UN sous-bloc
			// si sbType<8x8). `x,y,w,h` en pixels du PLAN ; `dst` déjà positionné.
			void PredictInterRegion(const NkFrameParseState &st, int32 plane, int32 bw, int32 bh, int32 x, int32 y,
									int32 w, int32 h, int32 block, uint8 *dst, int32 dstStride) {
				const NkMiCell &mi = st.cur;
				const bool isCompound = mi.HasSecondRef();
				const int32 ssx = plane ? st.hdr->subsamplingX : 0;
				const int32 ssy = plane ? st.hdr->subsamplingY : 0;
				// Origine GLOBALE (dans le plan) du bloc courant — `x,y` ci-dessus ne sont
				// que des offsets LOCAUX au bloc (0 pour un bloc entier, 4*sous-bloc pour
				// sbType<8x8). Sans cette addition, la lecture référence restait bloquée
				// à l'origine (0,0) du plan de référence pour TOUT bloc (fonctionnait par
				// coïncidence en (0,0), corrompait tout le reste — bug diagnostiqué en
				// comparant la prédiction MV=0 au pixel de la trame clé référencée).
				const int32 blockX = (-st.mbToLeftEdge) >> (3 + ssx);
				const int32 blockY = (-st.mbToTopEdge) >> (3 + ssy);
				for (int32 ref = 0; ref < (isCompound ? 2 : 1); ++ref) {
					const NkSimpleMv mv =
						(mi.sbType < kBlock8x8) ? AverageSplitMvs(mi, ref, block, ssx, ssy) : mi.mv[ref];
					// clamp_mv_to_umv_border_sb : MV → Q4 (échelle luma/chroma) + clamp UMV.
					NkSimpleMv mvQ4{(int16)(mv.row * (1 << (1 - ssy))), (int16)(mv.col * (1 << (1 - ssx)))};
					constexpr int32 kInterpExtend = 4;
					const int32 spelLeft = (kInterpExtend + bw) << 4, spelRight = spelLeft - 16;
					const int32 spelTop = (kInterpExtend + bh) << 4, spelBottom = spelTop - 16;
					mvQ4.col = (int16)ClampI(mvQ4.col, st.mbToLeftEdge * (1 << (1 - ssx)) - spelLeft,
											 st.mbToRightEdge * (1 << (1 - ssx)) + spelRight);
					mvQ4.row = (int16)ClampI(mvQ4.row, st.mbToTopEdge * (1 << (1 - ssy)) - spelTop,
											 st.mbToBottomEdge * (1 << (1 - ssy)) + spelBottom);
					const int32 subpelX = mvQ4.col & 15, subpelY = mvQ4.row & 15;
					const uint8 *refPlane = st.refPlanes[mi.refFrame[ref] - 1][plane];
					const int32 refStride = st.refStride[mi.refFrame[ref] - 1][plane];
					const uint8 *pre = refPlane + (usize)(blockY + y) * (usize)refStride + (usize)(blockX + x);
					pre += (mvQ4.row >> 4) * refStride + (mvQ4.col >> 4);
					Vp9Convolve8(pre, refStride, dst, dstStride, kVp9FilterKernels[mi.interpFilter], subpelX, subpelY,
								 w, h, ref == 1);
				}
			}

			// build_inter_predictors_for_planes : dispatch par plan, sous-blocs 4x4 si
			// sbType<8x8 (chaque sous-bloc peut avoir un MV distinct).
			void PredictInter(const NkFrameParseState &st, int32 plane, uint8 *dst, int32 dstStride) {
				const NkMiCell &mi = st.cur;
				const int32 ssx = plane ? st.hdr->subsamplingX : 0;
				const int32 ssy = plane ? st.hdr->subsamplingY : 0;
				const int32 num4w = st.n4w[plane], num4h = st.n4h[plane];
				const int32 bw = 4 * num4w, bh = 4 * num4h;
				if (mi.sbType < kBlock8x8) {
					int32 i = 0;
					for (int32 yy = 0; yy < num4h; ++yy)
						for (int32 xx = 0; xx < num4w; ++xx)
							PredictInterRegion(st, plane, bw, bh, 4 * xx, 4 * yy, 4, 4, i++,
											   dst + 4 * yy * dstStride + 4 * xx, dstStride);
				} else {
					PredictInterRegion(st, plane, bw, bh, 0, 0, bw, bh, 0, dst, dstStride);
				}
				(void)ssx;
				(void)ssy;
			}

			void DecodeLeafBlock(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 miRow, int32 miCol, int32 bsize,
								 int32 bwl, int32 bhl) {
				const NkVp9FrameHeader &hdr = *st.hdr;
				const NkVp9FrameContext &fc = *st.fc;
				const int32 bw = 1 << (bwl - 1); // unités mi
				const int32 bh = 1 << (bhl - 1);
				const int32 xMis = IMin(bw, st.miCols - miCol);
				const int32 yMis = IMin(bh, st.miRows - miRow);
				++st.stats->blocks;

				// set_mi_row_col : voisins + distances aux bords (unités 1/8 pel).
				st.aboveMi = (miRow > 0) ? &st.mi[(miRow - 1) * st.miCols + miCol] : nullptr;
				st.leftMi = (miCol > st.tileMiColStart) ? &st.mi[miRow * st.miCols + miCol - 1] : nullptr;
				st.mbToRightEdge = (st.miCols - bw - miCol) * 8 * 8;
				st.mbToBottomEdge = (st.miRows - bh - miRow) * 8 * 8;
				st.mbToLeftEdge = -(miCol * 8) * 8;
				st.mbToTopEdge = -(miRow * 8) * 8;
				// set_plane_n4 + set_skip_context.
				for (int32 p = 0; p < 3; ++p) {
					const int32 ssx = p ? hdr.subsamplingX : 0;
					const int32 ssy = p ? hdr.subsamplingY : 0;
					st.n4w[p] = (bw << 1) >> ssx;
					st.n4h[p] = (bh << 1) >> ssy;
					st.aboveOff[p] = (miCol * 2) >> ssx;
					st.leftOff[p] = ((miRow * 2) & 15) >> ssy;
				}

				NkMiCell &cell = st.cur;
				cell = NkMiCell{};
				cell.sbType = (uint8)bsize;

				if (st.isInterFrame) {
					// --- read_inter_frame_mode_info (brique 6) ---
					ReadInterFrameModeInfo(bd, st, miRow, miCol, xMis, yMis);
				} else {
					// --- read_intra_frame_mode_info (trame clé) ---
					// Segment id (prédiction temporelle depuis la carte précédente possible
					// même sur une trame clé si segUpdateMap est faux — read_intra_segment_id).
					cell.segId = (uint8)ReadIntraSegmentId(bd, st, miRow, miCol, xMis, yMis);
					// Skip.
					const bool segSkip = hdr.segEnabled && hdr.segFeatureEnabled[cell.segId][3];
					if (segSkip) {
						cell.skip = 1;
					} else {
						const int32 aSkip = st.aboveMi ? st.aboveMi->skip : 0;
						const int32 lSkip = st.leftMi ? st.leftMi->skip : 0;
						cell.skip = (uint8)bd.GetBool(fc.skipProbs[aSkip + lSkip]);
						if (cell.skip)
							++st.stats->skipBlocks;
					}
					// tx_size.
					const int32 maxTx = (int32)kVp9MaxTxsizeLookup[bsize];
					const int32 txModeBiggest[5] = {0, 1, 2, 3, 3};
					const int32 txMode = st.txMode;
					if (txMode == 4 && bsize >= kBlock8x8) {
						cell.txSize = (uint8)ReadTxSize(bd, st, maxTx);
					} else {
						cell.txSize = (uint8)IMin(maxTx, txModeBiggest[txMode]);
					}
					// Modes intra kf (arbres à voisins).
					switch (bsize) {
						case 0: // BLOCK_4X4 : 4 sous-modes
							for (int32 i = 0; i < 4; ++i)
								cell.bmi[i] = (uint8)bd.GetTree(kVp9IntraModeTree,
																kVp9KfYModeProb[AboveBlockMode(cell, st.aboveMi, i)]
																			   [LeftBlockMode(cell, st.leftMi, i)]);
							cell.mode = cell.bmi[3];
							break;
						case 1: // BLOCK_4X8
							cell.bmi[0] = cell.bmi[2] = (uint8)bd.GetTree(
								kVp9IntraModeTree, kVp9KfYModeProb[AboveBlockMode(cell, st.aboveMi, 0)]
																  [LeftBlockMode(cell, st.leftMi, 0)]);
							cell.bmi[1] = cell.bmi[3] = cell.mode = (uint8)bd.GetTree(
								kVp9IntraModeTree, kVp9KfYModeProb[AboveBlockMode(cell, st.aboveMi, 1)]
																  [LeftBlockMode(cell, st.leftMi, 1)]);
							break;
						case 2: // BLOCK_8X4
							cell.bmi[0] = cell.bmi[1] = (uint8)bd.GetTree(
								kVp9IntraModeTree, kVp9KfYModeProb[AboveBlockMode(cell, st.aboveMi, 0)]
																  [LeftBlockMode(cell, st.leftMi, 0)]);
							cell.bmi[2] = cell.bmi[3] = cell.mode = (uint8)bd.GetTree(
								kVp9IntraModeTree, kVp9KfYModeProb[AboveBlockMode(cell, st.aboveMi, 2)]
																  [LeftBlockMode(cell, st.leftMi, 2)]);
							break;
						default:
							cell.mode = (uint8)bd.GetTree(kVp9IntraModeTree,
														  kVp9KfYModeProb[AboveBlockMode(cell, st.aboveMi, 0)]
																		 [LeftBlockMode(cell, st.leftMi, 0)]);
							cell.bmi[0] = cell.bmi[1] = cell.bmi[2] = cell.bmi[3] = cell.mode;
							break;
					}
					cell.uvMode = (uint8)bd.GetTree(kVp9IntraModeTree, kVp9KfUvModeProb[cell.mode]);
					cell.refFrame[0] = 0; // INTRA_FRAME
					cell.refFrame[1] = -1;
				}

				// Propagation de la cellule sur l'emprise (voisinage des blocs suivants).
				for (int32 y = 0; y < yMis; ++y)
					for (int32 x = 0; x < xMis; ++x)
						st.mi[(miRow + y) * st.miCols + (miCol + x)] = cell;

				// --- Résidus + reconstruction ---
				if (cell.skip) {
					// dec_reset_skip_context : contextes A/L à zéro sur l'emprise.
					for (int32 p = 0; p < 3; ++p) {
						for (int32 i = 0; i < st.n4w[p]; ++i)
							st.aboveEntCtx[p][st.aboveOff[p] + i] = 0;
						for (int32 i = 0; i < st.n4h[p]; ++i)
							st.leftEntCtx[p][st.leftOff[p] + i] = 0;
					}
				}
				const int64 eobBefore = st.stats->eobTotal;
				if (cell.IsInter()) {
					// Compensation de mouvement : une fois par plan (pas par bloc de
					// transformée), AVANT le résidu — contrairement à l'intra.
					if (st.planes[0] != nullptr) {
						for (int32 p = 0; p < 3; ++p) {
							const int32 ssx = p ? hdr.subsamplingX : 0;
							const int32 ssy = p ? hdr.subsamplingY : 0;
							const int32 px = (-st.mbToLeftEdge) >> (3 + ssx);
							const int32 py = (-st.mbToTopEdge) >> (3 + ssy);
							uint8 *dst = st.planes[p] + (usize)py * (usize)st.planeStride[p] + px;
							PredictInter(st, p, dst, st.planeStride[p]);
						}
					}
					DecodeBlockTokens(bd, st, cell.skip != 0, true);
					// decode_block (vp9_decodeframe.c) : un bloc inter NON-skip >=8x8 dont
					// TOUS les résidus sont nuls (eobtotal==0) devient skip=1 A POSTERIORI
					// — pas pour l'entropie (déjà lue), mais pour le LOOP FILTER et surtout
					// pour le CONTEXTE skip des voisins SUIVANTS (vp9_get_skip_context lit
					// mi.skip depuis la grille). Sans cette mise à jour, le contexte skip
					// diverge dès le premier bloc concerné et désynchronise tout le reste
					// du tile (bug diagnostiqué via trace croisée avec vpxdec instrumenté).
					if (!cell.skip && cell.sbType >= kBlock8x8 && st.stats->eobTotal == eobBefore) {
						cell.skip = 1;
						for (int32 y = 0; y < yMis; ++y)
							for (int32 x = 0; x < xMis; ++x)
								st.mi[(miRow + y) * st.miCols + (miCol + x)].skip = 1;
					}
				} else {
					// La prédiction intra a toujours lieu ; les tokens seulement si !skip.
					DecodeBlockTokens(bd, st, cell.skip != 0, false);
				}
			}

			// =================================================================
			// BRIQUE 6 — MODES INTER + VECTEURS DE MOUVEMENT (port fidèle de
			// vp9_decodemv.c + vp9_mvref_common.c + vp9_pred_common.c).
			// =================================================================

			constexpr int32 kMvBorder = 16 << 3;	// MV_BORDER
			constexpr int32 kMvRefThresh = 64;		// use_mv_hp
			constexpr int32 kMvUpp = (1 << 14) - 1; // MV_UPP
			constexpr int32 kMvLow = -(1 << 14);	// MV_LOW

			int32 ClampI(int32 v, int32 lo, int32 hi) {
				return v < lo ? lo : (v > hi ? hi : v);
			}

			bool UseMvHp(const NkSimpleMv &ref) {
				return (ref.row < kMvRefThresh && ref.row > -kMvRefThresh) &&
					   (ref.col < kMvRefThresh && ref.col > -kMvRefThresh);
			}

			void ClampMvRef(NkSimpleMv &mv, const NkFrameParseState &st) {
				mv.col = (int16)ClampI(mv.col, st.mbToLeftEdge - kMvBorder, st.mbToRightEdge + kMvBorder);
				mv.row = (int16)ClampI(mv.row, st.mbToTopEdge - kMvBorder, st.mbToBottomEdge + kMvBorder);
			}

			// idx_n_column_to_subblock (mvref_common.c) : sous-bloc source des 2
			// voisins immédiats (dessus/gauche) selon block_idx et search_col==0.
			const int32 kIdxNColumnToSubblock[4][2] = {{1, 2}, {1, 3}, {3, 2}, {3, 3}};

			// get_sub_block_mv : MV du voisin, en tenant compte des sous-blocs 4x4.
			NkSimpleMv GetSubBlockMv(const NkMiCell &cand, int32 which, int32 searchCol, int32 block) {
				if (block >= 0 && cand.sbType < kBlock8x8)
					return cand.bmiMv[kIdxNColumnToSubblock[block][searchCol == 0 ? 1 : 0]][which];
				return cand.mv[which];
			}

			// scale_mv : inverse le signe si le sign bias diffère entre la réf du
			// candidat et la réf recherchée.
			NkSimpleMv ScaleMv(const NkMiCell &mi, int32 ref, int32 thisRefFrame, const int32 *signBias) {
				NkSimpleMv mv = mi.mv[ref];
				if (signBias[mi.refFrame[ref]] != signBias[thisRefFrame]) {
					mv.row = (int16)(-mv.row);
					mv.col = (int16)(-mv.col);
				}
				return mv;
			}

			bool IsInsideTile(const NkFrameParseState &st, int32 miRow, int32 miCol, int32 posRow, int32 posCol) {
				return !(miRow + posRow < 0 || miCol + posCol < st.tileMiColStart || miRow + posRow >= st.miRows ||
						 miCol + posCol >= st.tileMiColEnd);
			}

			// ADD_MV_REF_LIST / _EB : ajoute mv à la liste si absent ; renvoie true si on
			// doit s'arrêter (2e MV trouvée, ou early_break sur la 1re).
			bool AddMvRefList(const NkSimpleMv &mv, int32 &refmvCount, NkSimpleMv mvList[2], bool earlyBreak) {
				if (refmvCount) {
					if (mv != mvList[0]) {
						mvList[refmvCount] = mv;
						++refmvCount;
						return true;
					}
					return false;
				}
				mvList[refmvCount++] = mv;
				return earlyBreak;
			}

			// dec_find_mv_refs (vp9_decodemv.c) : recherche des MV candidats pour un
			// bloc/référence donnés. `block` >= 0 pour les sous-blocs 4x4 (sub8x8),
			// -1 pour un bloc >=8x8. Renvoie refmvCount (1 sauf NEARMV : 2).
			int32 DecFindMvRefs(const NkFrameParseState &st, int32 mode, int32 refFrame, const int8 mvRefSearch[8][2],
								NkSimpleMv mvList[2], int32 miRow, int32 miCol, int32 block) {
				int32 refmvCount = 0;
				bool differentRefFound = false;
				const bool earlyBreak = (mode != 11); // NEARMV=11 (NEARESTMV=10,ZEROMV=12,NEWMV=13)
				mvList[0] = NkSimpleMv{};
				mvList[1] = NkSimpleMv{};

				int32 i = 0;
				if (block >= 0) {
					for (; i < 2; ++i) {
						const int32 pr = mvRefSearch[i][0], pc = mvRefSearch[i][1];
						if (!IsInsideTile(st, miRow, miCol, pr, pc))
							continue;
						const NkMiCell &cand = st.mi[(miRow + pr) * st.miCols + (miCol + pc)];
						differentRefFound = true;
						if (cand.refFrame[0] == refFrame) {
							if (AddMvRefList(GetSubBlockMv(cand, 0, pc, block), refmvCount, mvList, earlyBreak))
								goto Done;
						} else if (cand.refFrame[1] == refFrame) {
							if (AddMvRefList(GetSubBlockMv(cand, 1, pc, block), refmvCount, mvList, earlyBreak))
								goto Done;
						}
					}
				}
				for (; i < 8; ++i) {
					const int32 pr = mvRefSearch[i][0], pc = mvRefSearch[i][1];
					if (!IsInsideTile(st, miRow, miCol, pr, pc))
						continue;
					const NkMiCell &cand = st.mi[(miRow + pr) * st.miCols + (miCol + pc)];
					differentRefFound = true;
					if (cand.refFrame[0] == refFrame) {
						if (AddMvRefList(cand.mv[0], refmvCount, mvList, earlyBreak))
							goto Done;
					} else if (cand.refFrame[1] == refFrame) {
						if (AddMvRefList(cand.mv[1], refmvCount, mvList, earlyBreak))
							goto Done;
					}
				}
				if (st.usePrevFrameMvs && st.prevMvs) {
					const NkVp9MvRef &pm = st.prevMvs[miRow * st.miCols + miCol];
					if (pm.refFrame[0] == refFrame) {
						if (AddMvRefList(NkSimpleMv{pm.mvRow[0], pm.mvCol[0]}, refmvCount, mvList, earlyBreak))
							goto Done;
					} else if (pm.refFrame[1] == refFrame) {
						if (AddMvRefList(NkSimpleMv{pm.mvRow[1], pm.mvCol[1]}, refmvCount, mvList, earlyBreak))
							goto Done;
					}
				}
				if (differentRefFound) {
					for (i = 0; i < 8; ++i) {
						const int32 pr = mvRefSearch[i][0], pc = mvRefSearch[i][1];
						if (!IsInsideTile(st, miRow, miCol, pr, pc))
							continue;
						const NkMiCell &cand = st.mi[(miRow + pr) * st.miCols + (miCol + pc)];
						if (!cand.IsInter())
							continue;
						if (cand.refFrame[0] != refFrame) {
							if (AddMvRefList(ScaleMv(cand, 0, refFrame, st.signBias), refmvCount, mvList, earlyBreak))
								goto Done;
						}
						if (cand.HasSecondRef() && cand.refFrame[1] != refFrame && cand.mv[1] != cand.mv[0]) {
							if (AddMvRefList(ScaleMv(cand, 1, refFrame, st.signBias), refmvCount, mvList, earlyBreak))
								goto Done;
						}
					}
				}
				if (st.usePrevFrameMvs && st.prevMvs) {
					const NkVp9MvRef &pm = st.prevMvs[miRow * st.miCols + miCol];
					if (pm.refFrame[0] != refFrame && pm.refFrame[0] > 0) {
						NkSimpleMv mv{pm.mvRow[0], pm.mvCol[0]};
						if (st.signBias[pm.refFrame[0]] != st.signBias[refFrame]) {
							mv.row = (int16)(-mv.row);
							mv.col = (int16)(-mv.col);
						}
						if (AddMvRefList(mv, refmvCount, mvList, earlyBreak))
							goto Done;
					}
					if (pm.refFrame[1] > 0 && pm.refFrame[1] != refFrame &&
						!(pm.mvRow[1] == pm.mvRow[0] && pm.mvCol[1] == pm.mvCol[0])) {
						NkSimpleMv mv{pm.mvRow[1], pm.mvCol[1]};
						if (st.signBias[pm.refFrame[1]] != st.signBias[refFrame]) {
							mv.row = (int16)(-mv.row);
							mv.col = (int16)(-mv.col);
						}
						if (AddMvRefList(mv, refmvCount, mvList, earlyBreak))
							goto Done;
					}
				}
				refmvCount = (mode == 11) ? 2 : 1; // NEARMV : 2 candidats, sinon 1 (nearestmv)
			Done:
				for (i = 0; i < refmvCount; ++i)
					ClampMvRef(mvList[i], st);
				return refmvCount;
			}

			// append_sub8x8_mvs_for_idx : MV candidate pour un sous-bloc <8x8 donné.
			void AppendSub8x8Mvs(const NkFrameParseState &st, const int8 mvRefSearch[8][2], int32 bMode, int32 block,
								 int32 ref, int32 miRow, int32 miCol, NkSimpleMv &bestSub8x8) {
				const NkMiCell &mi = st.cur;
				NkSimpleMv mvList[2];
				if (block == 0) {
					const int32 n = DecFindMvRefs(st, bMode, mi.refFrame[ref], mvRefSearch, mvList, miRow, miCol, 0);
					bestSub8x8 = mvList[n - 1];
				} else if (block == 1 || block == 2) {
					if (bMode == 10) { // NEARESTMV
						bestSub8x8 = mi.bmiMv[0][ref];
					} else {
						DecFindMvRefs(st, bMode, mi.refFrame[ref], mvRefSearch, mvList, miRow, miCol, block);
						bestSub8x8 = NkSimpleMv{};
						for (int32 n = 0; n < 2; ++n)
							if (mi.bmiMv[0][ref] != mvList[n]) {
								bestSub8x8 = mvList[n];
								break;
							}
					}
				} else { // block == 3
					if (bMode == 10) {
						bestSub8x8 = mi.bmiMv[2][ref];
					} else {
						bestSub8x8 = NkSimpleMv{};
						if (mi.bmiMv[2][ref] != mi.bmiMv[1][ref]) {
							bestSub8x8 = mi.bmiMv[1][ref];
						} else if (mi.bmiMv[2][ref] != mi.bmiMv[0][ref]) {
							bestSub8x8 = mi.bmiMv[0][ref];
						} else {
							DecFindMvRefs(st, bMode, mi.refFrame[ref], mvRefSearch, mvList, miRow, miCol, 3);
							for (int32 n = 0; n < 2; ++n)
								if (mi.bmiMv[2][ref] != mvList[n]) {
									bestSub8x8 = mvList[n];
									break;
								}
						}
					}
				}
			}

			// --- Segmentation temporelle (§ carte de segments persistante inter-trames) ---

			// vp9_get_pred_context_seg_id : somme des flags seg_id_predicted des voisins
			// above/left (0, 1 ou 2) — contexte de la proba de réutilisation temporelle.
			int32 GetPredContextSegId(const NkMiCell *above, const NkMiCell *left) {
				const int32 a = above ? above->segIdPredicted : 0;
				const int32 l = left ? left->segIdPredicted : 0;
				return a + l;
			}

			// dec_get_segment_id : MIN du segment_id sur l'emprise x_mis*y_mis du bloc,
			// lu dans la carte de la trame PRÉCÉDENTE (0 si indisponible).
			int32 DecGetSegmentId(const NkFrameParseState &st, int32 miRow, int32 miCol, int32 xMis, int32 yMis) {
				if (!st.lastSegMap)
					return 0;
				int32 segId = 7; // MAX_SEGMENTS-1 ; minimisé ci-dessous
				for (int32 y = 0; y < yMis; ++y)
					for (int32 x = 0; x < xMis; ++x)
						segId = IMin(segId, (int32)st.lastSegMap[(miRow + y) * st.miCols + (miCol + x)]);
				return segId;
			}

			// set_segment_id : écriture UNIFORME de segId sur l'emprise, dans la carte COURANTE.
			void SetSegmentId(NkFrameParseState &st, int32 miRow, int32 miCol, int32 xMis, int32 yMis, int32 segId) {
				if (!st.currentSegMap)
					return;
				for (int32 y = 0; y < yMis; ++y)
					for (int32 x = 0; x < xMis; ++x)
						st.currentSegMap[(miRow + y) * st.miCols + (miCol + x)] = (uint8)segId;
			}

			// copy_segment_id (cas !update_map) : recopie last→current cellule par cellule
			// sur l'emprise (0 si last indisponible) — AUCUN bit lu dans le bitstream.
			void CopySegmentId(NkFrameParseState &st, int32 miRow, int32 miCol, int32 xMis, int32 yMis) {
				if (!st.currentSegMap)
					return;
				for (int32 y = 0; y < yMis; ++y) {
					for (int32 x = 0; x < xMis; ++x) {
						const usize idx = (usize)(miRow + y) * (usize)st.miCols + (usize)(miCol + x);
						st.currentSegMap[idx] = st.lastSegMap ? st.lastSegMap[idx] : 0;
					}
				}
			}

			// read_intra_segment_id : trame clé/intra-only — pas de prédiction temporelle
			// (toujours 0 si !update_map, sinon lecture directe de l'arbre).
			int32 ReadIntraSegmentId(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 miRow, int32 miCol, int32 xMis,
									 int32 yMis) {
				const NkVp9FrameHeader &hdr = *st.hdr;
				if (!hdr.segEnabled)
					return 0;
				if (!hdr.segUpdateMap) {
					CopySegmentId(st, miRow, miCol, xMis, yMis);
					return 0;
				}
				const int32 segId = bd.GetTree(kVp9SegmentTree, hdr.segTreeProbs);
				SetSegmentId(st, miRow, miCol, xMis, yMis, segId);
				return segId;
			}

			// read_inter_segment_id : trame inter — prédiction temporelle optionnelle
			// (1 bit "réutiliser le segment prédit" avant de retomber sur l'arbre complet).
			int32 ReadInterSegmentId(NkVp8BoolDecoder &bd, NkFrameParseState &st, NkMiCell &mi, int32 miRow, int32 miCol,
									 int32 xMis, int32 yMis) {
				const NkVp9FrameHeader &hdr = *st.hdr;
				if (!hdr.segEnabled)
					return 0;
				const int32 predictedSegId = DecGetSegmentId(st, miRow, miCol, xMis, yMis);
				if (!hdr.segUpdateMap) {
					CopySegmentId(st, miRow, miCol, xMis, yMis);
					return predictedSegId;
				}
				int32 segId;
				if (hdr.segTemporalUpdate) {
					const int32 ctx = GetPredContextSegId(st.aboveMi, st.leftMi);
					mi.segIdPredicted = (uint8)bd.GetBool(hdr.segPredProbs[ctx]);
					segId = mi.segIdPredicted ? predictedSegId : (int32)bd.GetTree(kVp9SegmentTree, hdr.segTreeProbs);
				} else {
					segId = (int32)bd.GetTree(kVp9SegmentTree, hdr.segTreeProbs);
				}
				SetSegmentId(st, miRow, miCol, xMis, yMis, segId);
				return segId;
			}

			// --- Contextes de prédiction (vp9_pred_common.h/.c) ---

			int32 GetIntraInterContext(const NkMiCell *above, const NkMiCell *left) {
				const bool hasAbove = above != nullptr, hasLeft = left != nullptr;
				if (hasAbove && hasLeft) {
					const bool aIntra = !above->IsInter(), lIntra = !left->IsInter();
					return (lIntra && aIntra) ? 3 : (lIntra || aIntra ? 1 : 0);
				}
				if (hasAbove || hasLeft)
					return 2 * (!(hasAbove ? above : left)->IsInter() ? 1 : 0);
				return 0;
			}

			int32 GetSwitchableInterpContext(const NkMiCell *above, const NkMiCell *left) {
				const int32 leftType = left ? left->interpFilter : 3;
				const int32 aboveType = above ? above->interpFilter : 3;
				if (leftType == aboveType)
					return leftType;
				if (leftType == 3)
					return aboveType;
				if (aboveType == 3)
					return leftType;
				return 3;
			}

			int32 GetReferenceModeContext(const NkFrameParseState &st) {
				const NkMiCell *a = st.aboveMi, *l = st.leftMi;
				const bool hasA = a != nullptr, hasL = l != nullptr;
				if (hasA && hasL) {
					if (!a->HasSecondRef() && !l->HasSecondRef())
						return (a->refFrame[0] == st.compFixedRef) ^ (l->refFrame[0] == st.compFixedRef);
					if (!a->HasSecondRef())
						return 2 + ((a->refFrame[0] == st.compFixedRef || !a->IsInter()) ? 1 : 0);
					if (!l->HasSecondRef())
						return 2 + ((l->refFrame[0] == st.compFixedRef || !l->IsInter()) ? 1 : 0);
					return 4;
				}
				if (hasA || hasL) {
					const NkMiCell *e = hasA ? a : l;
					return e->HasSecondRef() ? 3 : (e->refFrame[0] == st.compFixedRef ? 1 : 0);
				}
				return 1;
			}

			int32 GetPredContextCompRefP(const NkFrameParseState &st) {
				const NkMiCell *a = st.aboveMi, *l = st.leftMi;
				const bool hasA = a != nullptr, hasL = l != nullptr;
				const int32 fixRefIdx = st.signBias[st.compFixedRef];
				const int32 varRefIdx = fixRefIdx ? 0 : 1;
				if (hasA && hasL) {
					const bool aIntra = !a->IsInter(), lIntra = !l->IsInter();
					if (aIntra && lIntra)
						return 2;
					if (aIntra || lIntra) {
						const NkMiCell *e = aIntra ? l : a;
						if (!e->HasSecondRef())
							return 1 + 2 * (e->refFrame[0] != st.compVarRef[1] ? 1 : 0);
						return 1 + 2 * (e->refFrame[varRefIdx] != st.compVarRef[1] ? 1 : 0);
					}
					const bool lSg = !l->HasSecondRef(), aSg = !a->HasSecondRef();
					const int32 vrfa = aSg ? a->refFrame[0] : a->refFrame[varRefIdx];
					const int32 vrfl = lSg ? l->refFrame[0] : l->refFrame[varRefIdx];
					if (vrfa == vrfl && st.compVarRef[1] == vrfa)
						return 0;
					if (lSg && aSg) {
						if ((vrfa == st.compFixedRef && vrfl == st.compVarRef[0]) ||
							(vrfl == st.compFixedRef && vrfa == st.compVarRef[0]))
							return 4;
						return (vrfa == vrfl) ? 3 : 1;
					}
					if (lSg || aSg) {
						const int32 vrfc = lSg ? vrfa : vrfl;
						const int32 rfs = aSg ? vrfa : vrfl;
						if (vrfc == st.compVarRef[1] && rfs != st.compVarRef[1])
							return 1;
						if (rfs == st.compVarRef[1] && vrfc != st.compVarRef[1])
							return 2;
						return 4;
					}
					return (vrfa == vrfl) ? 4 : 2;
				}
				if (hasA || hasL) {
					const NkMiCell *e = hasA ? a : l;
					if (!e->IsInter())
						return 2;
					if (e->HasSecondRef())
						return 4 * (e->refFrame[varRefIdx] != st.compVarRef[1] ? 1 : 0);
					return 3 * (e->refFrame[0] != st.compVarRef[1] ? 1 : 0);
				}
				return 2;
			}

			int32 GetPredContextSingleRefP1(const NkMiCell *above, const NkMiCell *left) {
				const bool hasA = above != nullptr, hasL = left != nullptr;
				const int32 kLast = 1;
				if (hasA && hasL) {
					const bool aI = !above->IsInter(), lI = !left->IsInter();
					if (aI && lI)
						return 2;
					if (aI || lI) {
						const NkMiCell *e = aI ? left : above;
						if (!e->HasSecondRef())
							return 4 * (e->refFrame[0] == kLast ? 1 : 0);
						return 1 + ((e->refFrame[0] == kLast || e->refFrame[1] == kLast) ? 1 : 0);
					}
					const bool aSec = above->HasSecondRef(), lSec = left->HasSecondRef();
					if (aSec && lSec) {
						return 1 + ((above->refFrame[0] == kLast || above->refFrame[1] == kLast ||
									 left->refFrame[0] == kLast || left->refFrame[1] == kLast)
										? 1
										: 0);
					}
					if (aSec || lSec) {
						const int32 rfs = !aSec ? above->refFrame[0] : left->refFrame[0];
						const int32 crf1 = aSec ? above->refFrame[0] : left->refFrame[0];
						const int32 crf2 = aSec ? above->refFrame[1] : left->refFrame[1];
						if (rfs == kLast)
							return 3 + ((crf1 == kLast || crf2 == kLast) ? 1 : 0);
						return (crf1 == kLast || crf2 == kLast) ? 1 : 0;
					}
					return 2 * (above->refFrame[0] == kLast ? 1 : 0) + 2 * (left->refFrame[0] == kLast ? 1 : 0);
				}
				if (hasA || hasL) {
					const NkMiCell *e = hasA ? above : left;
					if (!e->IsInter())
						return 2;
					if (!e->HasSecondRef())
						return 4 * (e->refFrame[0] == kLast ? 1 : 0);
					return 1 + ((e->refFrame[0] == kLast || e->refFrame[1] == kLast) ? 1 : 0);
				}
				return 2;
			}

			int32 GetPredContextSingleRefP2(const NkMiCell *above, const NkMiCell *left) {
				const bool hasA = above != nullptr, hasL = left != nullptr;
				const int32 kLast = 1, kGolden = 2, kAltref = 3;
				if (hasA && hasL) {
					const bool aI = !above->IsInter(), lI = !left->IsInter();
					if (aI && lI)
						return 2;
					if (aI || lI) {
						const NkMiCell *e = aI ? left : above;
						if (!e->HasSecondRef()) {
							if (e->refFrame[0] == kLast)
								return 3;
							return 4 * (e->refFrame[0] == kGolden ? 1 : 0);
						}
						return 1 + 2 * ((e->refFrame[0] == kGolden || e->refFrame[1] == kGolden) ? 1 : 0);
					}
					const bool aSec = above->HasSecondRef(), lSec = left->HasSecondRef();
					const int32 a0 = above->refFrame[0], a1 = above->refFrame[1];
					const int32 l0 = left->refFrame[0], l1 = left->refFrame[1];
					if (aSec && lSec) {
						if (a0 == l0 && a1 == l1)
							return 3 * ((a0 == kGolden || a1 == kGolden || l0 == kGolden || l1 == kGolden) ? 1 : 0);
						return 2;
					}
					if (aSec || lSec) {
						const int32 rfs = !aSec ? a0 : l0;
						const int32 crf1 = aSec ? a0 : l0;
						const int32 crf2 = aSec ? a1 : l1;
						if (rfs == kGolden)
							return 3 + ((crf1 == kGolden || crf2 == kGolden) ? 1 : 0);
						if (rfs == kAltref)
							return (crf1 == kGolden || crf2 == kGolden) ? 1 : 0;
						return 1 + 2 * ((crf1 == kGolden || crf2 == kGolden) ? 1 : 0);
					}
					if (a0 == kLast && l0 == kLast)
						return 3;
					if (a0 == kLast || l0 == kLast) {
						const int32 edge0 = (a0 == kLast) ? l0 : a0;
						return 4 * (edge0 == kGolden ? 1 : 0);
					}
					return 2 * (a0 == kGolden ? 1 : 0) + 2 * (l0 == kGolden ? 1 : 0);
				}
				if (hasA || hasL) {
					const NkMiCell *e = hasA ? above : left;
					if (!e->IsInter() || (e->refFrame[0] == kLast && !e->HasSecondRef()))
						return 2;
					if (!e->HasSecondRef())
						return 4 * (e->refFrame[0] == kGolden ? 1 : 0);
					return 3 * ((e->refFrame[0] == kGolden || e->refFrame[1] == kGolden) ? 1 : 0);
				}
				return 2;
			}

			// --- Lecture des modes/MV/refs (vp9_decodemv.c) ---

			int32 ReadInterMode(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 ctx) {
				const int32 idx = bd.GetTree(kVp9InterModeTree, st.fc->interModeProbs[ctx]);
				if (st.counts)
					++st.counts->interMode[ctx][idx];
				return 10 + idx; // NEARESTMV=10
			}

			void ReadRefFrames(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 segId, int8 refFrame[2]) {
				if (st.hdr->segEnabled && st.hdr->segFeatureEnabled[segId][2]) { // SEG_LVL_REF_FRAME
					refFrame[0] = (int8)st.hdr->segFeatureData[segId][2];
					refFrame[1] = -1;
					return;
				}
				int32 mode = st.referenceMode;
				if (mode == NK_Vp9ReferenceMode_Select) {
					const int32 rmCtx = GetReferenceModeContext(st);
					mode = bd.GetBool(st.fc->compInterProb[rmCtx]);
					if (st.counts)
						++st.counts->compInter[rmCtx][mode];
				}
				if (mode == NK_Vp9ReferenceMode_Compound_Reference) {
					const int32 idx = st.signBias[st.compFixedRef];
					const int32 ctx = GetPredContextCompRefP(st);
					const int32 bit = bd.GetBool(st.fc->compRefProb[ctx]);
					if (st.counts)
						++st.counts->compRef[ctx][bit];
					refFrame[idx] = (int8)st.compFixedRef;
					refFrame[idx ? 0 : 1] = (int8)st.compVarRef[bit];
				} else {
					const int32 ctx0 = GetPredContextSingleRefP1(st.aboveMi, st.leftMi);
					const int32 bit0 = bd.GetBool(st.fc->singleRefProb[ctx0][0]);
					if (st.counts)
						++st.counts->singleRef[ctx0][0][bit0];
					if (bit0) {
						const int32 ctx1 = GetPredContextSingleRefP2(st.aboveMi, st.leftMi);
						const int32 bit1 = bd.GetBool(st.fc->singleRefProb[ctx1][1]);
						if (st.counts)
							++st.counts->singleRef[ctx1][1][bit1];
						refFrame[0] = (int8)(bit1 ? 3 : 2); // ALTREF : GOLDEN
					} else {
						refFrame[0] = 1; // LAST
					}
					refFrame[1] = -1;
				}
			}

			int32 ReadIsInterBlock(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 segId) {
				if (st.hdr->segEnabled && st.hdr->segFeatureEnabled[segId][2])
					return st.hdr->segFeatureData[segId][2] != 0; // != INTRA_FRAME(0)
				const int32 ctx = GetIntraInterContext(st.aboveMi, st.leftMi);
				const int32 isInter = bd.GetBool(st.fc->intraInterProb[ctx]);
				if (st.counts)
					++st.counts->intraInter[ctx][isInter];
				return isInter;
			}

			int32 ReadSwitchableInterpFilter(NkVp8BoolDecoder &bd, NkFrameParseState &st) {
				const int32 ctx = GetSwitchableInterpContext(st.aboveMi, st.leftMi);
				const int32 type = bd.GetTree(kVp9SwitchableInterpTree, st.fc->switchableInterpProb[ctx]);
				if (st.counts)
					++st.counts->switchableInterp[ctx][type];
				return type;
			}

			int32 ReadMvComponent(NkVp8BoolDecoder &bd, const NkVp9NmvComponent &c, bool useHp,
								  NkVp9NmvComponentCounts *cc) {
				const int32 sign = bd.GetBool(c.sign);
				const int32 cls = bd.GetTree(kVp9MvClassTree, c.classes);
				const bool class0 = (cls == 0);
				int32 d, mag;
				if (class0) {
					d = bd.GetBool(c.class0[0]);
					mag = 0;
				} else {
					const int32 n = cls + 1 - 1; // MV_CLASS + CLASS0_BITS - 1 = cls
					d = 0;
					for (int32 i = 0; i < n; ++i) {
						const int32 bit = bd.GetBool(c.bits[i]);
						d |= bit << i;
						if (cc)
							++cc->bits[i][bit];
					}
					mag = 2 << (cls + 2); // CLASS0_SIZE << (cls+2)
				}
				const int32 fr = bd.GetTree(kVp9MvFrTree, class0 ? c.class0Fr[d] : c.fr);
				const int32 hp = useHp ? bd.GetBool(class0 ? c.class0Hp : c.hp) : 1;
				if (cc) {
					++cc->sign[sign];
					++cc->classes[cls];
					if (class0) {
						++cc->class0[d];
						++cc->class0Fr[d][fr];
						if (useHp)
							++cc->class0Hp[hp];
					} else {
						++cc->fr[fr];
						if (useHp)
							++cc->hp[hp];
					}
				}
				mag += ((d << 3) | (fr << 1) | hp) + 1;
				return sign ? -mag : mag;
			}

			void ReadMv(NkVp8BoolDecoder &bd, NkFrameParseState &st, NkSimpleMv &mv, const NkSimpleMv &ref, bool allowHp) {
				const NkVp9FrameContext &fc = *st.fc;
				const int32 joint = bd.GetTree(kVp9MvJointTree, fc.nmvJoints);
				if (st.counts)
					++st.counts->mvJoints[joint];
				const bool useHp = allowHp && UseMvHp(ref);
				int32 dr = 0, dc = 0;
				if (joint == 2 || joint == 3) // HZVNZ, HNZVNZ : composante verticale
					dr = ReadMvComponent(bd, fc.nmvComps[0], useHp, st.counts ? &st.counts->mvComps[0] : nullptr);
				if (joint == 1 || joint == 3) // HNZVZ, HNZVNZ : composante horizontale
					dc = ReadMvComponent(bd, fc.nmvComps[1], useHp, st.counts ? &st.counts->mvComps[1] : nullptr);
				mv.row = (int16)(ref.row + dr);
				mv.col = (int16)(ref.col + dc);
			}

			bool IsMvValid(const NkSimpleMv &mv) {
				return mv.row > kMvLow && mv.row < kMvUpp && mv.col > kMvLow && mv.col < kMvUpp;
			}

			// assign_mv : NEWMV lit un delta ; NEAR(EST)MV recopie le candidat ; ZEROMV = 0.
			bool AssignMv(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 mode, NkSimpleMv mv[2], NkSimpleMv refMv[2],
						  NkSimpleMv nearNearestMv[2], bool isCompound, bool allowHp) {
				switch (mode) {
					case 13: // NEWMV
						for (int32 i = 0; i < (isCompound ? 2 : 1); ++i) {
							ReadMv(bd, st, mv[i], refMv[i], allowHp);
							if (!IsMvValid(mv[i]))
								return false;
						}
						return true;
					case 11: // NEARMV
					case 10: // NEARESTMV
						mv[0] = nearNearestMv[0];
						mv[1] = nearNearestMv[1];
						return true;
					case 12: // ZEROMV
						mv[0] = NkSimpleMv{};
						mv[1] = NkSimpleMv{};
						return true;
					default:
						return false;
				}
			}

			// get_mode_context (decodemv.c) : contexte inter_mode depuis les 2 voisins
			// immédiats (mode_2_counter/counter_to_context, tables extraites).
			int32 GetModeContext(const NkFrameParseState &st, const int8 mvRefSearch[8][2], int32 miRow, int32 miCol) {
				int32 counter = 0;
				for (int32 i = 0; i < 2; ++i) {
					const int32 pr = mvRefSearch[i][0], pc = mvRefSearch[i][1];
					if (!IsInsideTile(st, miRow, miCol, pr, pc))
						continue;
					const NkMiCell &cand = st.mi[(miRow + pr) * st.miCols + (miCol + pc)];
					counter += kVp9Mode2Counter[cand.mode];
				}
				return kVp9CounterToContext[counter];
			}

			// read_inter_block_mode_info : modes + MV d'un bloc inter (>=8x8 et sub8x8).
			void ReadInterBlockModeInfo(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 miRow, int32 miCol) {
				NkMiCell &mi = st.cur;
				const bool allowHp = st.allowHighPrecisionMv;
				NkSimpleMv bestRefMvs[2];
				ReadRefFrames(bd, st, mi.segId, mi.refFrame);
				const bool isCompound = mi.HasSecondRef();
				const int8(*mvRefSearch)[2] = kVp9MvRefBlocks[mi.sbType];
				const int32 interModeCtx = GetModeContext(st, mvRefSearch, miRow, miCol);

				const bool segSkip = st.hdr->segEnabled && st.hdr->segFeatureEnabled[mi.segId][3];
				if (segSkip) {
					mi.mode = 12; // ZEROMV
				} else if (mi.sbType >= kBlock8x8) {
					mi.mode = (uint8)ReadInterMode(bd, st, interModeCtx);
				}

				mi.interpFilter =
					(st.interpFilterHdr == 4) ? (uint8)ReadSwitchableInterpFilter(bd, st) : (uint8)st.interpFilterHdr;

				if (mi.sbType < kBlock8x8) {
					int32 bModeLast = 0;
					bool gotMvRefsForNew = false;
					NkSimpleMv bestSub8x8[2] = {NkSimpleMv{}, NkSimpleMv{}};
					// Dimensions du bloc en unités 4x4 (BLOCK_4X4=0 : 1x1, BLOCK_4X8=1 : 1
					// col × 2 rangées, BLOCK_8X4=2 : 2 col × 1 rangée).
					const int32 num4x4w = (mi.sbType == 2) ? 2 : 1;
					const int32 num4x4h = (mi.sbType == 1) ? 2 : 1;
					for (int32 idy = 0; idy < 2; idy += num4x4h) {
						for (int32 idx = 0; idx < 2; idx += num4x4w) {
							const int32 j = idy * 2 + idx;
							const int32 bMode = ReadInterMode(bd, st, interModeCtx);
							bModeLast = bMode;
							if (bMode == 10 || bMode == 11) { // NEARESTMV/NEARMV
								for (int32 ref = 0; ref < (isCompound ? 2 : 1); ++ref)
									AppendSub8x8Mvs(st, mvRefSearch, bMode, j, ref, miRow, miCol, bestSub8x8[ref]);
							} else if (bMode == 13 && !gotMvRefsForNew) { // NEWMV
								for (int32 ref = 0; ref < (isCompound ? 2 : 1); ++ref) {
									NkSimpleMv tmp[2];
									DecFindMvRefs(st, 13, mi.refFrame[ref], mvRefSearch, tmp, miRow, miCol, -1);
									// lower_mv_precision.
									if (!(allowHp && UseMvHp(tmp[0]))) {
										if (tmp[0].row & 1)
											tmp[0].row += (tmp[0].row > 0 ? -1 : 1);
										if (tmp[0].col & 1)
											tmp[0].col += (tmp[0].col > 0 ? -1 : 1);
									}
									bestRefMvs[ref] = tmp[0];
								}
								gotMvRefsForNew = true;
							}
							NkSimpleMv mvOut[2];
							if (!AssignMv(bd, st, bMode, mvOut, bestRefMvs, bestSub8x8, isCompound, allowHp)) {
								mvOut[0] = NkSimpleMv{};
								mvOut[1] = NkSimpleMv{};
							}
							mi.bmiMv[j][0] = mvOut[0];
							mi.bmiMv[j][1] = mvOut[1];
							mi.bmi[j] = (uint8)bMode;
							if (num4x4h == 2) {
								mi.bmiMv[j + 2][0] = mvOut[0];
								mi.bmiMv[j + 2][1] = mvOut[1];
								mi.bmi[j + 2] = (uint8)bMode;
							}
							if (num4x4w == 2) {
								mi.bmiMv[j + 1][0] = mvOut[0];
								mi.bmiMv[j + 1][1] = mvOut[1];
								mi.bmi[j + 1] = (uint8)bMode;
							}
						}
					}
					mi.mode = (uint8)bModeLast;
					mi.mv[0] = mi.bmiMv[3][0];
					mi.mv[1] = mi.bmiMv[3][1];
				} else {
					if (mi.mode != 12) { // != ZEROMV
						for (int32 ref = 0; ref < (isCompound ? 2 : 1); ++ref) {
							NkSimpleMv tmp[2];
							const int32 n =
								DecFindMvRefs(st, mi.mode, mi.refFrame[ref], mvRefSearch, tmp, miRow, miCol, -1);
							NkSimpleMv &best = tmp[n - 1];
							if (!(allowHp && UseMvHp(best))) {
								if (best.row & 1)
									best.row += (best.row > 0 ? -1 : 1);
								if (best.col & 1)
									best.col += (best.col > 0 ? -1 : 1);
							}
							bestRefMvs[ref] = best;
						}
					}
					NkSimpleMv mvOut[2];
					if (!AssignMv(bd, st, mi.mode, mvOut, bestRefMvs, bestRefMvs, isCompound, allowHp)) {
						mvOut[0] = NkSimpleMv{};
						mvOut[1] = NkSimpleMv{};
					}
					mi.mv[0] = mvOut[0];
					mi.mv[1] = mvOut[1];
				}
			}
