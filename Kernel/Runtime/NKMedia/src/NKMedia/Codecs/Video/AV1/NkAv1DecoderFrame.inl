/**
 * @file NkAv1DecoderFrame.inl
 * @brief Décodeur AV1 : pilote de trame complet (intra et inter : grilles, tuiles, filtres, champ de
 *        mouvement, mise à jour du DPB, §7.20) et lecture de l'en-tête de trame, avec les paramètres globaux.
 * @note Morceau de NkAv1Decoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// =========================================================================
			// Top-level frame driver (intra + inter) : alloue grilles/plans, decode chaque
			// tile (CDF par tile conformes §5.11.1), applique loop filter + CDEF, stocke
			// le champ de MV et met a jour le DPB (§7.20).
			// =========================================================================
			bool DecodeFrameImplFull(NkAv1DecoderState &st, const NkAv1FrameHeader &fh, const uint8 *tgData,
									 usize tgSize, NkAv1Image *outImage, const char **errOut) {
				const NkAv1SequenceHeader &seq = st.seq;
				const char *err = "";
				if (seq.mono) {
					if (errOut)
						*errOut = "monochrome (non gere)";
					return false;
				}
				if (seq.bitDepth != 8) {
					if (errOut)
						*errOut = "profondeur > 8 bits (non geree)";
					return false;
				}
				if (seq.subsamplingX != 1 || seq.subsamplingY != 1) {
					if (errOut)
						*errOut = "sous-echantillonnage != 4:2:0 (non gere)";
					return false;
				}
				if (fh.allowIntrabc) {
					if (errOut)
						*errOut = "intra block copy (non implemente)";
					return false;
				}
				if (fh.lr.usesLr) {
					if (errOut)
						*errOut = "loop restoration (non implementee)";
					return false;
				}
				if (fh.frameWidth != fh.upscaledWidth) {
					if (errOut)
						*errOut = "superres (non implemente)";
					return false;
				}

				NkVector<NkAv1TileEntry> tiles;
				int32 tgStart = 0, tgEnd = 0;
				if (!NkAv1Decoder::ParseTileGroup(tgData, tgSize, fh, tiles, tgStart, tgEnd)) {
					if (errOut)
						*errOut = "tile group invalide";
					return false;
				}
				if (tiles.Size() != (usize)(fh.tiles.tileCols * fh.tiles.tileRows)) {
					if (errOut)
						*errOut = "tile groups multiples (non geres)";
					return false;
				}

				NkAv1Ctx ctx;
				ctx.seq = &seq;
				ctx.fh = &fh;
				ctx.state = &st;
				ctx.ok = true;
				ctx.err = "";
				ctx.frameIsIntra = fh.frameIsIntra;
				ctx.miCols = fh.miCols;
				ctx.miRows = fh.miRows;
				ctx.sbSize = seq.use128x128Superblock ? 15 /*BLOCK_128X128*/ : 12 /*BLOCK_64X64*/;
				ctx.sbSize4 = kNum4x4BlocksWide[ctx.sbSize];
				const int32 pad = ctx.sbSize4; // safety margin for nominal-block writes at frame edges
				ctx.gridStride = ctx.miCols + pad;
				ctx.gridRows = ctx.miRows + pad;
				const usize gridN = (usize)ctx.gridStride * (usize)ctx.gridRows;
				ctx.yModes.Resize(gridN, 0);
				ctx.uvModes.Resize(gridN, 0);
				ctx.miSizes.Resize(gridN, 0);
				ctx.segmentIds.Resize(gridN, 0);
				ctx.skips.Resize(gridN, 0);
				ctx.txSizesGrid.Resize(gridN, 0);
				ctx.txTypes.Resize(gridN, 0);
				ctx.refFrames0.Resize(gridN, 0);
				ctx.refFrames1.Resize(gridN, (int8)kRefNone);
				ctx.interpFilters0.Resize(gridN, 0);
				ctx.interpFilters1.Resize(gridN, 0);
				ctx.compGroupIdxs.Resize(gridN, 0);
				ctx.compoundIdxs.Resize(gridN, 0);
				ctx.skipModes.Resize(gridN, 0);
				ctx.isInters.Resize(gridN, 0);
				ctx.refWritten.Resize(gridN, 0);
				ctx.mvsGrid.Resize(gridN * 4, 0);
				ctx.segPredAbove.Resize((usize)ctx.gridStride, 0);
				ctx.segPredLeft.Resize((usize)ctx.gridRows, 0);
				ctx.cdefIdxGrid.Resize(gridN, (int8)-1);

				for (int32 p = 0; p < 3; ++p) {
					ctx.aboveLevel[p].Resize((usize)ctx.gridStride, 0);
					ctx.aboveDc[p].Resize((usize)ctx.gridStride, 0);
					ctx.leftLevel[p].Resize((usize)ctx.gridRows, 0);
					ctx.leftDc[p].Resize((usize)ctx.gridRows, 0);
					ctx.blockDecoded[p].Resize(34 * 34, 0);
					ctx.loopfilterTxSizes[p].Resize(gridN, 0);
				}
				for (int32 i = 0; i < 4; ++i)
					ctx.deltaLfGrid[i].Resize(gridN, 0);

				// Parametres de trame utilises au niveau bloc.
				ctx.interpFilterFrame = fh.interpolationFilter;
				ctx.enableDualFilter = seq.enableDualFilter;
				ctx.enableJntComp = seq.enableJntComp;
				ctx.enableMaskedCompound = seq.enableMaskedCompound;
				ctx.enableInterintraCompound = seq.enableInterintraCompound;
				ctx.allowHighPrecisionMv = fh.allowHighPrecisionMv;
				ctx.forceIntegerMv = fh.forceIntegerMv;
				ctx.isMotionModeSwitchable = fh.isMotionModeSwitchable;
				ctx.allowWarpedMotion = fh.allowWarpedMotion;
				ctx.referenceSelect = fh.referenceSelect;
				ctx.skipModePresent = fh.skipModePresent;
				ctx.skipModeFrame[0] = fh.skipModeFrame[0];
				ctx.skipModeFrame[1] = fh.skipModeFrame[1];
				ctx.useRefFrameMvsFrame = fh.useRefFrameMvs;
				ctx.mfW8 = ctx.miCols >> 1;
				ctx.mfH8 = ctx.miRows >> 1;

				// PrevSegmentIds (load_previous_segment_ids, §5.9.2 semantics).
				if (fh.seg.enabled) {
					ctx.prevSegmentIds.Resize(gridN, 0);
					if (fh.primaryRefFrame != kPrimaryRefNone) {
						const int32 prevFrame = fh.refFrameIdx[fh.primaryRefFrame];
						if (prevFrame >= 0 && st.refs[prevFrame].valid && st.refs[prevFrame].miCols == ctx.miCols &&
							st.refs[prevFrame].miRows == ctx.miRows && st.refs[prevFrame].savedSegmentIds.Size() != 0) {
							for (int32 row = 0; row < ctx.miRows; ++row)
								for (int32 col = 0; col < ctx.miCols; ++col)
									Grid(ctx.prevSegmentIds, ctx.gridStride, row, col) =
										st.refs[prevFrame].savedSegmentIds[(usize)row * (usize)ctx.miCols + (usize)col];
						}
					}
				}

				const int32 ssx = seq.subsamplingX, ssy = seq.subsamplingY;
				// Padding : un bloc de transformée dont la position de départ est valide
				// (startX < maxX) peut néanmoins ECRIRE au-delà de miCols*4/miRows*4 quand
				// ces dimensions ne sont pas alignées sur la plus grande taille de tx
				// possible (64 luma / 32 chroma). Sans marge, ces écritures débordent le
				// buffer NkVector -> corruption de tas. On sur-alloue de 64px (luma).
				constexpr int32 kPixelPad = 64;
				ctx.curYStride = ctx.miCols * 4 + kPixelPad;
				const int32 curYH = ctx.miRows * 4 + kPixelPad;
				ctx.curUvW = ctx.curYStride >> ssx;
				ctx.curUvH = curYH >> ssy;
				ctx.curUvStride = ctx.curUvW;
				ctx.curY.Resize((usize)ctx.curYStride * (usize)curYH, 0);
				ctx.curU.Resize((usize)ctx.curUvStride * (usize)ctx.curUvH, 0);
				ctx.curV.Resize((usize)ctx.curUvStride * (usize)ctx.curUvH, 0);

				// CDF d'origine de la trame : defauts (primary_ref_frame == NONE) ou
				// chargees depuis le slot primaire (load_cdfs : compteurs remis a 0).
				NkAv1BlockScratch *scratch = (NkAv1BlockScratch *)memory::NkAlloc(sizeof(NkAv1BlockScratch));
				NkAv1Cdfs *origCdfs = (NkAv1Cdfs *)memory::NkAlloc(sizeof(NkAv1Cdfs));
				NkAv1Cdfs *savedCdfs = (NkAv1Cdfs *)memory::NkAlloc(sizeof(NkAv1Cdfs));
				if (!scratch || !origCdfs || !savedCdfs) {
					if (scratch)
						memory::NkFree(scratch);
					if (origCdfs)
						memory::NkFree(origCdfs);
					if (savedCdfs)
						memory::NkFree(savedCdfs);
					if (errOut)
						*errOut = "allocation";
					return false;
				}
				ctx.scratch = scratch;
				bool decodeOk = true;
				{
					if (fh.primaryRefFrame == kPrimaryRefNone) {
						NkAv1InitCdfs(*origCdfs, fh.quant.baseQIdx);
					} else {
						const int32 prevFrame = fh.refFrameIdx[fh.primaryRefFrame];
						if (prevFrame < 0 || !st.refs[prevFrame].valid) {
							err = "primary ref frame invalide";
							decodeOk = false;
						} else {
							*origCdfs = st.refs[prevFrame].cdfs;
							NkAv1ZeroCdfCounters(*origCdfs);
						}
					}
				}

				// Champ de MV temporel (§7.9) si use_ref_frame_mvs.
				if (decodeOk && !fh.frameIsIntra && fh.useRefFrameMvs)
					MotionFieldEstimation(ctx);

				bool savedAny = false;
				if (decodeOk) {
					for (int32 tRow = 0; tRow < fh.tiles.tileRows && decodeOk; ++tRow) {
						for (int32 tCol = 0; tCol < fh.tiles.tileCols && decodeOk; ++tCol) {
							const int32 tileNum = tRow * fh.tiles.tileCols + tCol;
							const NkAv1TileEntry &te = tiles[(usize)tileNum];
							ctx.miColStart = fh.tiles.miColStarts[tCol];
							ctx.miColEnd = fh.tiles.miColStarts[tCol + 1];
							ctx.miRowStart = fh.tiles.miRowStarts[tRow];
							ctx.miRowEnd = fh.tiles.miRowStarts[tRow + 1];
							ctx.cdf = *origCdfs; // chaque tile repart des CDF de trame (§5.11.1)
							if (!DecodeTile(ctx, tgData + te.offset, te.size)) {
								err = (ctx.err && ctx.err[0]) ? ctx.err : "echec decode tile";
								decodeOk = false;
								break;
							}
							if (!fh.disableFrameEndUpdateCdf && tileNum == fh.tiles.contextUpdateTileId) {
								*savedCdfs = ctx.cdf;
								savedAny = true;
							}
						}
					}
				}

				if (decodeOk) {
					// Post-filtres : deblocage (§7.14) puis CDEF (§7.15). §7.4 : le loop
					// filter n'est invoque QUE si loop_filter_level[0] ou [1] est non nul
					// (les deltas par bloc ne suffisent pas a le declencher).
					if (fh.lf.level[0] != 0 || fh.lf.level[1] != 0)
						LoopFilterFrame(ctx);
					CdefApplyFrame(ctx);

					// decode_frame_wrapup, etape 7 : si seg active sans update de carte, la
					// carte finale est PrevSegmentIds.
					if (fh.seg.enabled && !fh.seg.updateMap && ctx.prevSegmentIds.Size() != 0) {
						for (int32 row = 0; row < ctx.miRows; ++row)
							for (int32 col = 0; col < ctx.miCols; ++col)
								Grid(ctx.segmentIds, ctx.gridStride, row, col) =
									Grid(ctx.prevSegmentIds, ctx.gridStride, row, col);
					}

					// frame_end_update_cdf (§7.4) : CDF finales de la trame.
					const NkAv1Cdfs *frameCdfs = origCdfs;
					if (!fh.disableFrameEndUpdateCdf && savedAny)
						frameCdfs = savedCdfs;

					// Champ de MV a sauvegarder (§7.19).
					NkVector<int8> mfRef;
					NkVector<int16> mfMv;
					ComputeMfStorage(ctx, mfRef, mfMv);

					// Mise a jour du DPB (§7.20).
					for (int32 i = 0; i < kNumRefFrames; ++i) {
						if (!((fh.refreshFrameFlags >> i) & 1))
							continue;
						NkAv1RefSlot &slot = st.refs[i];
						slot.valid = true;
						slot.upscaledWidth = fh.upscaledWidth;
						slot.frameWidth = fh.frameWidth;
						slot.frameHeight = fh.frameHeight;
						slot.renderWidth = fh.renderWidth;
						slot.renderHeight = fh.renderHeight;
						slot.miCols = fh.miCols;
						slot.miRows = fh.miRows;
						slot.frameType = fh.frameType;
						slot.orderHint = fh.orderHint;
						slot.showableFrame = fh.showableFrame;
						for (int32 j = 0; j < 8; ++j)
							slot.savedOrderHints[j] = fh.orderHints[j];
						slot.yStride = fh.upscaledWidth;
						slot.uvW = (fh.upscaledWidth + ssx) >> ssx;
						slot.uvH = (fh.frameHeight + ssy) >> ssy;
						slot.uvStride = slot.uvW;
						slot.y.Resize((usize)slot.yStride * (usize)fh.frameHeight);
						slot.u.Resize((usize)slot.uvStride * (usize)slot.uvH);
						slot.v.Resize((usize)slot.uvStride * (usize)slot.uvH);
						for (int32 y = 0; y < fh.frameHeight; ++y)
							for (int32 x = 0; x < fh.upscaledWidth; ++x)
								slot.y[(usize)y * (usize)slot.yStride + (usize)x] =
									ctx.curY[(usize)y * (usize)ctx.curYStride + (usize)x];
						for (int32 y = 0; y < slot.uvH; ++y)
							for (int32 x = 0; x < slot.uvW; ++x) {
								slot.u[(usize)y * (usize)slot.uvStride + (usize)x] =
									ctx.curU[(usize)y * (usize)ctx.curUvStride + (usize)x];
								slot.v[(usize)y * (usize)slot.uvStride + (usize)x] =
									ctx.curV[(usize)y * (usize)ctx.curUvStride + (usize)x];
							}
						slot.savedRefFrames = mfRef;
						slot.savedMvs = mfMv;
						slot.savedSegmentIds.Resize((usize)fh.miRows * (usize)fh.miCols);
						for (int32 row = 0; row < fh.miRows; ++row)
							for (int32 col = 0; col < fh.miCols; ++col)
								slot.savedSegmentIds[(usize)row * (usize)fh.miCols + (usize)col] =
									Grid(ctx.segmentIds, ctx.gridStride, row, col);
						for (int32 rr = 0; rr < 8; ++rr)
							for (int32 j = 0; j < 6; ++j)
								slot.savedGmParams[rr][j] = fh.gmParams[rr][j];
						for (int32 j = 0; j < 8; ++j)
							slot.lfRefDeltas[j] = fh.lf.refDeltas[j];
						slot.lfModeDeltas[0] = fh.lf.modeDeltas[0];
						slot.lfModeDeltas[1] = fh.lf.modeDeltas[1];
						for (int32 s2 = 0; s2 < 8; ++s2)
							for (int32 j = 0; j < 8; ++j) {
								slot.segFeatureEnabled[s2][j] = fh.seg.featureEnabled[s2][j];
								slot.segFeatureData[s2][j] = fh.seg.featureData[s2][j];
							}
						slot.cdfs = *frameCdfs;
					}

					// Sortie (ordre d'affichage : l'appelant gere show_frame).
					if (outImage) {
						NkAv1Image &out = *outImage;
						const int32 w = fh.upscaledWidth, hgt = fh.frameHeight;
						out.width = w;
						out.height = hgt;
						out.yStride = w;
						out.uvWidth = (w + ssx) >> ssx;
						out.uvHeight = (hgt + ssy) >> ssy;
						out.uvStride = out.uvWidth;
						out.bitDepth = seq.bitDepth;
						out.y.Resize((usize)out.yStride * (usize)hgt);
						out.u.Resize((usize)out.uvStride * (usize)out.uvHeight);
						out.v.Resize((usize)out.uvStride * (usize)out.uvHeight);
						for (int32 y = 0; y < hgt; ++y)
							for (int32 x = 0; x < w; ++x)
								out.y[(usize)y * (usize)out.yStride + (usize)x] =
									ctx.curY[(usize)y * (usize)ctx.curYStride + (usize)x];
						for (int32 y = 0; y < out.uvHeight; ++y)
							for (int32 x = 0; x < out.uvWidth; ++x) {
								out.u[(usize)y * (usize)out.uvStride + (usize)x] =
									ctx.curU[(usize)y * (usize)ctx.curUvStride + (usize)x];
								out.v[(usize)y * (usize)out.uvStride + (usize)x] =
									ctx.curV[(usize)y * (usize)ctx.curUvStride + (usize)x];
							}
					}
				}

				memory::NkFree(scratch);
				memory::NkFree(origCdfs);
				memory::NkFree(savedCdfs);
				if (!decodeOk && errOut)
					*errOut = err;
				return decodeOk;
			}

			// =========================================================================
			// Frame header COMPLET (§5.9) — chemins intra ET inter, avec acces au DPB
			// (RefOrderHint, set_frame_refs, frame_size_with_refs, load_previous,
			// global_motion_params, skip_mode_params).
			// =========================================================================
			inline int32 InverseRecenter(int32 r, int32 v) {
				if (v > 2 * r)
					return v;
				if (v & 1)
					return r - ((v + 1) >> 1);
				return r + (v >> 1);
			}

			int32 DecodeSubexp(NkAv1BitReader &rb, int32 numSyms) {
				int32 i = 0, mk = 0;
				const int32 k = 3;
				while (true) {
					const int32 b2 = i ? (k + i - 1) : k;
					const int32 a = 1 << b2;
					if (numSyms <= mk + 3 * a) {
						return (int32)rb.Ns((uint32)(numSyms - mk)) + mk;
					} else {
						if (rb.Bit()) {
							++i;
							mk += a;
						} else {
							return (int32)rb.F(b2) + mk;
						}
					}
				}
			}

			int32 DecodeUnsignedSubexpWithRef(NkAv1BitReader &rb, int32 mx, int32 r) {
				const int32 v = DecodeSubexp(rb, mx);
				if ((r << 1) <= mx)
					return InverseRecenter(r, v);
				return mx - 1 - InverseRecenter(mx - 1 - r, v);
			}

			int32 DecodeSignedSubexpWithRef(NkAv1BitReader &rb, int32 low, int32 high, int32 r) {
				return DecodeUnsignedSubexpWithRef(rb, high - low, r - low) + low;
			}

			// read_global_param (§5.9.25).
			void ReadGlobalParam(NkAv1BitReader &rb, NkAv1FrameHeader &h, int32 type, int32 ref, int32 idx,
								 const int32 prevGmParams[8][6]) {
				int32 absBits = 12;	 // GM_ABS_ALPHA_BITS
				int32 precBits = 15; // GM_ALPHA_PREC_BITS
				if (idx < 2) {
					if (type == kGmTranslation) {
						absBits = 9 - (h.allowHighPrecisionMv ? 0 : 1);	 // GM_ABS_TRANS_ONLY_BITS
						precBits = 3 - (h.allowHighPrecisionMv ? 0 : 1); // GM_TRANS_ONLY_PREC_BITS
					} else {
						absBits = 12; // GM_ABS_TRANS_BITS
						precBits = 6; // GM_TRANS_PREC_BITS
					}
				}
				const int32 precDiff = kWarpedModelPrecBits - precBits;
				const int32 round = ((idx % 3) == 2) ? (1 << kWarpedModelPrecBits) : 0;
				const int32 sub = ((idx % 3) == 2) ? (1 << precBits) : 0;
				const int32 mx = 1 << absBits;
				const int32 r = (prevGmParams[ref][idx] >> precDiff) - sub;
				h.gmParams[ref][idx] = (DecodeSignedSubexpWithRef(rb, -mx, mx + 1, r) << precDiff) + round;
			}

			// set_frame_refs (§7.8).
			void SetFrameRefs(NkAv1DecoderState &st, NkAv1FrameHeader &h, int32 lastFrameIdx, int32 goldFrameIdx) {
				const NkAv1SequenceHeader &seq = st.seq;
				for (int32 i = 0; i < kRefsPerFrame; ++i)
					h.refFrameIdx[i] = -1;
				h.refFrameIdx[0] = lastFrameIdx;					 // LAST_FRAME
				h.refFrameIdx[kRefGolden - kRefLast] = goldFrameIdx; // GOLDEN_FRAME
				bool usedFrame[8] = {false};
				usedFrame[lastFrameIdx] = true;
				usedFrame[goldFrameIdx] = true;
				const int32 curFrameHint = 1 << (seq.orderHintBits - 1);
				int32 shiftedOrderHints[8];
				for (int32 i = 0; i < 8; ++i)
					shiftedOrderHints[i] = curFrameHint + GetRelativeDist(seq, st.refs[i].orderHint, h.orderHint);
				int32 latestOrderHint = 0, earliestOrderHint = 0;
				auto findLatestBackward = [&]() -> int32 {
					int32 ref = -1;
					for (int32 i = 0; i < 8; ++i) {
						const int32 hint = shiftedOrderHints[i];
						if (!usedFrame[i] && hint >= curFrameHint && (ref < 0 || hint >= latestOrderHint)) {
							ref = i;
							latestOrderHint = hint;
						}
					}
					return ref;
				};
				auto findEarliestBackward = [&]() -> int32 {
					int32 ref = -1;
					for (int32 i = 0; i < 8; ++i) {
						const int32 hint = shiftedOrderHints[i];
						if (!usedFrame[i] && hint >= curFrameHint && (ref < 0 || hint < earliestOrderHint)) {
							ref = i;
							earliestOrderHint = hint;
						}
					}
					return ref;
				};
				auto findLatestForward = [&]() -> int32 {
					int32 ref = -1;
					for (int32 i = 0; i < 8; ++i) {
						const int32 hint = shiftedOrderHints[i];
						if (!usedFrame[i] && hint < curFrameHint && (ref < 0 || hint >= latestOrderHint)) {
							ref = i;
							latestOrderHint = hint;
						}
					}
					return ref;
				};
				int32 ref = findLatestBackward();
				if (ref >= 0) {
					h.refFrameIdx[kRefAltRef - kRefLast] = ref;
					usedFrame[ref] = true;
				}
				ref = findEarliestBackward();
				if (ref >= 0) {
					h.refFrameIdx[kRefBwd - kRefLast] = ref;
					usedFrame[ref] = true;
				}
				ref = findEarliestBackward();
				if (ref >= 0) {
					h.refFrameIdx[kRefAltRef2 - kRefLast] = ref;
					usedFrame[ref] = true;
				}
				const int32 refFrameList[5] = {kRefLast2, kRefLast3, kRefBwd, kRefAltRef2, kRefAltRef};
				for (int32 i = 0; i < 5; ++i) {
					const int32 refFrame = refFrameList[i];
					if (h.refFrameIdx[refFrame - kRefLast] < 0) {
						ref = findLatestForward();
						if (ref >= 0) {
							h.refFrameIdx[refFrame - kRefLast] = ref;
							usedFrame[ref] = true;
						}
					}
				}
				ref = -1;
				for (int32 i = 0; i < 8; ++i) {
					const int32 hint = shiftedOrderHints[i];
					if (ref < 0 || hint < earliestOrderHint) {
						ref = i;
						earliestOrderHint = hint;
					}
				}
				for (int32 i = 0; i < kRefsPerFrame; ++i) {
					if (h.refFrameIdx[i] < 0)
						h.refFrameIdx[i] = ref;
				}
			}

			// uncompressed_header COMPLET (§5.9.2). Peut modifier st (reset des refs pour
			// une keyframe montree, RefValid via ref_order_hint en mode error-resilient).
			bool ParseFrameHeaderFull(const uint8 *data, usize size, NkAv1DecoderState &st, NkAv1FrameHeader &out,
									  const char **errOut) {
				const NkAv1SequenceHeader &seq = st.seq;
				if (!seq.valid)
					return false;
				NkAv1BitReader rb(data, size);
				NkAv1FrameHeader h;
				const int32 allFrames = (1 << kNumRefFrames) - 1;

				int32 idLen = 0;
				if (seq.frameIdNumbersPresent)
					idLen = seq.additionalFrameIdLengthMinus1 + seq.deltaFrameIdLengthMinus2 + 3;

				bool frameIsIntra;
				if (seq.reducedStillPictureHeader) {
					h.showExistingFrame = false;
					h.frameType = NK_Av1FrameType_Key_Frame;
					frameIsIntra = true;
					h.showFrame = true;
					h.showableFrame = false;
				} else {
					h.showExistingFrame = rb.Bit() != 0;
					if (h.showExistingFrame) {
						h.frameToShow = (int32)rb.F(3);
						if (seq.frameIdNumbersPresent)
							rb.F(idLen); // display_frame_id
						h.frameType = st.refs[h.frameToShow].frameType;
						h.refreshFrameFlags = 0;
						if (h.frameType == NK_Av1FrameType_Key_Frame)
							h.refreshFrameFlags = allFrames;
						out = h;
						out.valid = !rb.error;
						return !rb.error;
					}
					h.frameType = (int32)rb.F(2);
					frameIsIntra =
						(h.frameType == NK_Av1FrameType_Key_Frame || h.frameType == NK_Av1FrameType_Intra_Only_Frame);
					h.showFrame = rb.Bit() != 0;
					if (h.showFrame)
						h.showableFrame = (h.frameType != NK_Av1FrameType_Key_Frame);
					else
						h.showableFrame = rb.Bit() != 0;
					if (h.frameType == NK_Av1FrameType_Switch_Frame ||
						(h.frameType == NK_Av1FrameType_Key_Frame && h.showFrame))
						h.errorResilientMode = true;
					else
						h.errorResilientMode = rb.Bit() != 0;
				}
				h.frameIsIntra = frameIsIntra;

				if (h.frameType == NK_Av1FrameType_Key_Frame && h.showFrame) {
					for (int32 i = 0; i < kNumRefFrames; ++i) {
						st.refs[i].valid = false;
						st.refs[i].orderHint = 0;
					}
					for (int32 i = 0; i < 8; ++i)
						h.orderHints[i] = 0;
				}

				h.disableCdfUpdate = rb.Bit() != 0;
				if (seq.seqForceScreenContentTools == kSelectScreenContentTools)
					h.allowScreenContentTools = rb.Bit();
				else
					h.allowScreenContentTools = seq.seqForceScreenContentTools;
				if (h.allowScreenContentTools) {
					if (seq.seqForceIntegerMv == kSelectIntegerMv)
						h.forceIntegerMv = rb.Bit();
					else
						h.forceIntegerMv = seq.seqForceIntegerMv;
				} else {
					h.forceIntegerMv = 0;
				}
				if (frameIsIntra)
					h.forceIntegerMv = 1;

				if (seq.frameIdNumbersPresent)
					h.currentFrameId = (int32)rb.F(idLen);

				if (h.frameType == NK_Av1FrameType_Switch_Frame)
					h.frameSizeOverride = true;
				else if (seq.reducedStillPictureHeader)
					h.frameSizeOverride = false;
				else
					h.frameSizeOverride = rb.Bit() != 0;

				h.orderHint = (int32)rb.F(seq.orderHintBits);

				if (frameIsIntra || h.errorResilientMode)
					h.primaryRefFrame = kPrimaryRefNone;
				else
					h.primaryRefFrame = (int32)rb.F(3);

				// decoder model buffer_removal_time : absent de nos flux (decoder model off).

				if (h.frameType == NK_Av1FrameType_Switch_Frame ||
					(h.frameType == NK_Av1FrameType_Key_Frame && h.showFrame))
					h.refreshFrameFlags = allFrames;
				else
					h.refreshFrameFlags = (int32)rb.F(8);

				if (!frameIsIntra || h.refreshFrameFlags != allFrames) {
					if (h.errorResilientMode && seq.enableOrderHint) {
						for (int32 i = 0; i < kNumRefFrames; ++i) {
							const int32 refOrderHint = (int32)rb.F(seq.orderHintBits);
							if (refOrderHint != st.refs[i].orderHint)
								st.refs[i].valid = false;
						}
					}
				}

				if (frameIsIntra) {
					ParseFrameSize(rb, seq, h);
					ParseRenderSize(rb, h);
					if (h.allowScreenContentTools && h.upscaledWidth == h.frameWidth)
						h.allowIntrabc = rb.Bit() != 0;
				} else {
					int32 frameRefsShortSignaling = 0;
					if (seq.enableOrderHint) {
						frameRefsShortSignaling = rb.Bit();
						if (frameRefsShortSignaling) {
							const int32 lastFrameIdx = (int32)rb.F(3);
							const int32 goldFrameIdx = (int32)rb.F(3);
							SetFrameRefs(st, h, lastFrameIdx, goldFrameIdx);
						}
					}
					for (int32 i = 0; i < kRefsPerFrame; ++i) {
						if (!frameRefsShortSignaling)
							h.refFrameIdx[i] = (int32)rb.F(3);
						if (seq.frameIdNumbersPresent)
							rb.F(seq.deltaFrameIdLengthMinus2 + 2); // delta_frame_id_minus_1
					}
					if (h.frameSizeOverride && !h.errorResilientMode) {
						// frame_size_with_refs (§5.9.7).
						int32 foundRef = 0;
						for (int32 i = 0; i < kRefsPerFrame; ++i) {
							foundRef = rb.Bit();
							if (foundRef == 1) {
								const NkAv1RefSlot &slot = st.refs[h.refFrameIdx[i]];
								h.upscaledWidth = slot.upscaledWidth;
								h.frameWidth = h.upscaledWidth;
								h.frameHeight = slot.frameHeight;
								h.renderWidth = slot.renderWidth;
								h.renderHeight = slot.renderHeight;
								break;
							}
						}
						if (foundRef == 0) {
							ParseFrameSize(rb, seq, h);
							ParseRenderSize(rb, h);
						} else {
							// superres_params + compute_image_size.
							int32 useSuperres = 0;
							if (seq.enableSuperres)
								useSuperres = rb.Bit();
							if (useSuperres) {
								const int32 codedDenom = (int32)rb.F(kSuperresDenomBits);
								h.superresDenom = codedDenom + kSuperresDenomMin;
							} else {
								h.superresDenom = kSuperresNum;
							}
							h.upscaledWidth = h.frameWidth;
							h.frameWidth = (h.upscaledWidth * kSuperresNum + (h.superresDenom / 2)) / h.superresDenom;
							h.miCols = 2 * ((h.frameWidth + 7) >> 3);
							h.miRows = 2 * ((h.frameHeight + 7) >> 3);
						}
					} else {
						ParseFrameSize(rb, seq, h);
						ParseRenderSize(rb, h);
					}
					if (h.forceIntegerMv)
						h.allowHighPrecisionMv = false;
					else
						h.allowHighPrecisionMv = rb.Bit() != 0;
					// read_interpolation_filter (§5.9.10).
					const int32 isFilterSwitchable = rb.Bit();
					h.interpolationFilter = isFilterSwitchable ? 3 /*SWITCHABLE*/ : (int32)rb.F(2);
					h.isMotionModeSwitchable = rb.Bit() != 0;
					if (h.errorResilientMode || !seq.enableRefFrameMvs)
						h.useRefFrameMvs = false;
					else
						h.useRefFrameMvs = rb.Bit() != 0;
					for (int32 i = 0; i < kRefsPerFrame; ++i) {
						const int32 refFrame = kRefLast + i;
						const int32 hint = st.refs[h.refFrameIdx[i]].orderHint;
						h.orderHints[refFrame] = hint;
						if (!seq.enableOrderHint)
							h.refFrameSignBias[refFrame] = false;
						else
							h.refFrameSignBias[refFrame] = GetRelativeDist(seq, hint, h.orderHint) > 0;
					}
				}

				if (seq.reducedStillPictureHeader || h.disableCdfUpdate)
					h.disableFrameEndUpdateCdf = true;
				else
					h.disableFrameEndUpdateCdf = rb.Bit() != 0;

				// setup_past_independence / load_previous (les CDF sont gerees au decodage).
				int32 prevGmParams[8][6];
				for (int32 ref = 0; ref < 8; ++ref)
					for (int32 i = 0; i < 6; ++i)
						prevGmParams[ref][i] = ((i % 3) == 2) ? (1 << kWarpedModelPrecBits) : 0;
				if (h.primaryRefFrame == kPrimaryRefNone) {
					// setup_past_independence : deltas lf par defaut, features seg a 0.
					const int32 defRef[8] = {1, 0, 0, 0, 0, -1, -1, -1};
					// NOTE ordre spec : INTRA=1, LAST..LAST3=0, BWD=0, GOLDEN=-1, ALTREF=-1, ALTREF2=-1
					// (indices : 0=INTRA 1=LAST 2=LAST2 3=LAST3 4=GOLDEN 5=BWD 6=ALTREF2 7=ALTREF)
					h.lf.refDeltas[0] = 1;
					h.lf.refDeltas[kRefLast] = 0;
					h.lf.refDeltas[kRefLast2] = 0;
					h.lf.refDeltas[kRefLast3] = 0;
					h.lf.refDeltas[kRefBwd] = 0;
					h.lf.refDeltas[kRefGolden] = -1;
					h.lf.refDeltas[kRefAltRef] = -1;
					h.lf.refDeltas[kRefAltRef2] = -1;
					h.lf.modeDeltas[0] = 0;
					h.lf.modeDeltas[1] = 0;
					for (int32 i = 0; i < kMaxSegments; ++i)
						for (int32 j = 0; j < kSegLvlMax; ++j) {
							h.seg.featureEnabled[i][j] = false;
							h.seg.featureData[i][j] = 0;
						}
					(void)defRef;
				} else {
					const int32 prevFrame = h.refFrameIdx[h.primaryRefFrame];
					const NkAv1RefSlot &slot = st.refs[prevFrame];
					for (int32 ref = 0; ref < 8; ++ref)
						for (int32 i = 0; i < 6; ++i)
							prevGmParams[ref][i] = slot.savedGmParams[ref][i];
					for (int32 i = 0; i < 8; ++i)
						h.lf.refDeltas[i] = slot.lfRefDeltas[i];
					h.lf.modeDeltas[0] = slot.lfModeDeltas[0];
					h.lf.modeDeltas[1] = slot.lfModeDeltas[1];
					for (int32 i = 0; i < kMaxSegments; ++i)
						for (int32 j = 0; j < kSegLvlMax; ++j) {
							h.seg.featureEnabled[i][j] = slot.segFeatureEnabled[i][j];
							h.seg.featureData[i][j] = slot.segFeatureData[i][j];
						}
				}

				// (motion_field_estimation est faite au decodage.)

				ParseTileInfo(rb, seq, h);
				ParseQuantizationParams(rb, seq, h);
				ParseSegmentationParams(rb, h);
				ComputeLossless(h);
				ParseDeltaQParams(rb, h);
				ParseDeltaLfParams(rb, h);
				ParseLoopFilterParams(rb, seq, h);
				ParseCdefParams(rb, seq, h);
				ParseLrParams(rb, seq, h);

				if (h.codedLossless)
					h.txMode = 0; // ONLY_4X4
				else
					h.txMode = rb.Bit() ? 2 /*SELECT*/ : 1 /*LARGEST*/;

				// frame_reference_mode (§5.9.23).
				if (frameIsIntra)
					h.referenceSelect = 0;
				else
					h.referenceSelect = rb.Bit();

				// skip_mode_params (§5.9.22).
				{
					int32 skipModeAllowed;
					if (frameIsIntra || !h.referenceSelect || !seq.enableOrderHint) {
						skipModeAllowed = 0;
					} else {
						int32 forwardIdx = -1, backwardIdx = -1;
						int32 forwardHint = 0, backwardHint = 0;
						for (int32 i = 0; i < kRefsPerFrame; ++i) {
							const int32 refHint = st.refs[h.refFrameIdx[i]].orderHint;
							if (GetRelativeDist(seq, refHint, h.orderHint) < 0) {
								if (forwardIdx < 0 || GetRelativeDist(seq, refHint, forwardHint) > 0) {
									forwardIdx = i;
									forwardHint = refHint;
								}
							} else if (GetRelativeDist(seq, refHint, h.orderHint) > 0) {
								if (backwardIdx < 0 || GetRelativeDist(seq, refHint, backwardHint) < 0) {
									backwardIdx = i;
									backwardHint = refHint;
								}
							}
						}
						if (forwardIdx < 0) {
							skipModeAllowed = 0;
						} else if (backwardIdx >= 0) {
							skipModeAllowed = 1;
							h.skipModeFrame[0] = kRefLast + NkAv1Min(forwardIdx, backwardIdx);
							h.skipModeFrame[1] = kRefLast + NkAv1Max(forwardIdx, backwardIdx);
						} else {
							int32 secondForwardIdx = -1, secondForwardHint = 0;
							for (int32 i = 0; i < kRefsPerFrame; ++i) {
								const int32 refHint = st.refs[h.refFrameIdx[i]].orderHint;
								if (GetRelativeDist(seq, refHint, forwardHint) < 0) {
									if (secondForwardIdx < 0 || GetRelativeDist(seq, refHint, secondForwardHint) > 0) {
										secondForwardIdx = i;
										secondForwardHint = refHint;
									}
								}
							}
							if (secondForwardIdx < 0) {
								skipModeAllowed = 0;
							} else {
								skipModeAllowed = 1;
								h.skipModeFrame[0] = kRefLast + NkAv1Min(forwardIdx, secondForwardIdx);
								h.skipModeFrame[1] = kRefLast + NkAv1Max(forwardIdx, secondForwardIdx);
							}
						}
					}
					if (skipModeAllowed)
						h.skipModePresent = rb.Bit() != 0;
					else
						h.skipModePresent = false;
				}

				if (frameIsIntra || h.errorResilientMode || !seq.enableWarpedMotion)
					h.allowWarpedMotion = false;
				else
					h.allowWarpedMotion = rb.Bit() != 0;

				h.reducedTxSet = rb.Bit() != 0;

				// global_motion_params (§5.9.24).
				for (int32 ref = 0; ref < 8; ++ref) {
					h.gmType[ref] = kGmIdentity;
					for (int32 i = 0; i < 6; ++i)
						h.gmParams[ref][i] = ((i % 3) == 2) ? (1 << kWarpedModelPrecBits) : 0;
				}
				if (!frameIsIntra) {
					for (int32 ref = kRefLast; ref <= kRefAltRef; ++ref) {
						int32 type = kGmIdentity;
						const int32 isGlobal = rb.Bit();
						if (isGlobal) {
							const int32 isRotZoom = rb.Bit();
							if (isRotZoom) {
								type = kGmRotzoom;
							} else {
								const int32 isTranslation = rb.Bit();
								type = isTranslation ? kGmTranslation : kGmAffine;
							}
						}
						h.gmType[ref] = type;
						if (type >= kGmRotzoom) {
							ReadGlobalParam(rb, h, type, ref, 2, prevGmParams);
							ReadGlobalParam(rb, h, type, ref, 3, prevGmParams);
							if (type == kGmAffine) {
								ReadGlobalParam(rb, h, type, ref, 4, prevGmParams);
								ReadGlobalParam(rb, h, type, ref, 5, prevGmParams);
							} else {
								h.gmParams[ref][4] = -h.gmParams[ref][3];
								h.gmParams[ref][5] = h.gmParams[ref][2];
							}
						}
						if (type >= kGmTranslation) {
							ReadGlobalParam(rb, h, type, ref, 0, prevGmParams);
							ReadGlobalParam(rb, h, type, ref, 1, prevGmParams);
						}
					}
				}

				// film_grain_params : nos flux ont film_grain_params_present = 0. Refus si
				// une trame demande du grain (parse non implemente au-dela du flag).
				if (seq.filmGrainParamsPresent && (h.showFrame || h.showableFrame)) {
					const int32 applyGrain = rb.Bit();
					if (applyGrain) {
						if (errOut)
							*errOut = "film grain (non implemente)";
						return false;
					}
				}

				rb.ByteAlign();
				h.headerEndByte = rb.BytePos();
				if (rb.error)
					return false;
				h.valid = true;
				out = h;
				return true;
			}
