/**
 * @file NkVp9DecoderKeyframe.inl
 * @brief Décodeur VP9, brique 3 : contenu d'une trame clé (grille MODE_INFO, état de la trame, balayages,
 *        jetons des coefficients, contextes d'entropie, tailles de transformée, modes intra, et l'en-tête
 *        de mode des blocs des trames inter).
 * @note Morceau de NkVp9Decoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// =================================================================
			// BRIQUE 3 — contenu de trame clé (partitions, modes, tokens).
			// =================================================================

			int32 IMin(int32 a, int32 b) {
				return a < b ? a : b;
			}

			constexpr int32 kBlock8x8 = 3; // BLOCK_8X8
			constexpr int32 kBlock64x64 = 12;
			constexpr int32 kMiBlockSize = 8; // unités mi (8x8) par superbloc 64

			// Une cellule de la grille MODE_INFO (par unité mi 8x8). Les blocs plus
			// grands COPIENT leur cellule sur toute leur emprise (équivalent de la
			// propagation de pointeurs de libvpx) — les voisins la consultent.
			// MV entier (1/8 pel) — pas de int_mv 32 bits packé, deux int16 explicites.
			struct NkSimpleMv {
					int16 row = 0, col = 0;

					bool operator==(const NkSimpleMv &o) const {
						return row == o.row && col == o.col;
					}

					bool operator!=(const NkSimpleMv &o) const {
						return !(*this == o);
					}
			};

			struct NkMiCell {
					uint8 sbType = 0; // BLOCK_SIZE
					uint8 skip = 0;
					uint8 txSize = 0;
					uint8 mode = 0; // mode Y (bloc >= 8x8) ou bmi[3]
					uint8 uvMode = 0;
					uint8 segId = 0;
					uint8 segIdPredicted = 0;	 // valide seulement si segTemporalUpdate (voisin pour le contexte)
					uint8 bmi[4] = {0, 0, 0, 0}; // sous-modes 4x4 (ou modes b_mode sub8x8 inter)
					// --- Inter (brique 6) ---
					int8 refFrame[2] = {0, -1}; // 0=INTRA_FRAME (défaut : bloc intra), -1=NONE
					uint8 interpFilter = 3;		// SWITCHABLE_FILTERS (sentinelle "non dispo")
					NkSimpleMv mv[2];				// MV du bloc (>=8x8) par référence
					NkSimpleMv bmiMv[4][2];		// MV par sous-bloc 4x4 (sb_type<8x8) par référence

					bool IsInter() const {
						return refFrame[0] > 0; // > INTRA_FRAME(0)
					}

					bool HasSecondRef() const {
						return refFrame[1] > 0;
					}
			};

			// État de décodage du contenu (une trame).
			struct NkFrameParseState {
					const NkVp9FrameHeader *hdr = nullptr;
					const NkVp9FrameContext *fc = nullptr;
					int32 miCols = 0, miRows = 0;
					int32 sbCols = 0;			  // superblocs (alignement des contextes above)
					NkMiCell *mi = nullptr;		  // grille miRows × miCols
					uint8 *aboveSegCtx = nullptr; // par colonne mi (alignée sb) — contexte de PARTITION
					uint8 leftSegCtx[8] = {0};	  // par rangée mi dans le SB — contexte de PARTITION
					// Carte de SEGMENTATION (segment_id par unité mi, miRows*miCols) — sans
					// rapport avec aboveSegCtx/leftSegCtx ci-dessus (contexte de partition).
					uint8 *currentSegMap = nullptr; // écrite pendant CETTE trame (set_segment_id)
					const uint8 *lastSegMap =
						nullptr; // lue depuis la trame PRÉCÉDENTE (dec_get_segment_id) ; nullptr = indisponible (→ 0)
					uint8 *aboveEntCtx[3] = {nullptr, nullptr, nullptr}; // par plane, 2/mi
					uint8 leftEntCtx[3][16] = {{0}};					 // par plane, unités 4x4 dans le SB
					// Tile courante.
					int32 tileMiColStart = 0, tileMiColEnd = 0;
					int32 txMode = 0; // du header compressé (TX_MODE_SELECT = 4)
					// Reconstruction (brique 4) — nullptr = parse seul (brique 3).
					uint8 *planes[3] = {nullptr, nullptr, nullptr};
					int32 planeStride[3] = {0, 0, 0};
					int32 planeW[3] = {0, 0, 0}, planeH[3] = {0, 0, 0};
					int32 mbToLeftEdge = 0, mbToTopEdge = 0; // 1/8 pel (négatifs)
					int16 yDequant[8][2] = {{0}}, uvDequant[8][2] = {{0}};
					// Bloc courant.
					NkMiCell cur;
					const NkMiCell *aboveMi = nullptr;
					const NkMiCell *leftMi = nullptr;
					int32 mbToRightEdge = 0, mbToBottomEdge = 0; // en 1/8 pel (×8)
					int32 n4w[3] = {0}, n4h[3] = {0};			 // unités 4x4 du bloc par plane
					int32 aboveOff[3] = {0}, leftOff[3] = {0};	 // offsets contextes entropie
					NkVp9Decoder::NkTileParseStats *stats = nullptr;
					// Compteurs d'adaptation backward (nullptr = pas de comptage, ex. brique 3
					// parse-seul via ParseKeyFrameContent).
					NkVp9FrameCounts *counts = nullptr;

					// --- Inter (brique 6) : nullptr/false = trame clé (comportement inchangé). ---
					bool isInterFrame = false;
					int32 signBias[4] = {0, 0, 0, 0}; // indexé MV_REFERENCE_FRAME (0=intra inutilisé)
					int32 compFixedRef = 0, compVarRef[2] = {0, 0};
					int32 referenceMode = 0; // NkVp9ReferenceMode
					bool allowHighPrecisionMv = false;
					int32 interpFilterHdr = 4; // SWITCHABLE par défaut
					// Images de référence DÉJÀ décodées (bordure étendue), indexées par
					// MV_REFERENCE_FRAME - 1 (0=LAST,1=GOLDEN,2=ALTREF). Plans Y/U/V avec
					// marge kBorder de chaque côté (origine réelle = plane + border*stride+border).
					const uint8 *refPlanes[3][3] = {{nullptr}}; // [refIdx][plane]
					int32 refStride[3][3] = {{0}};
					// Grille MV de la trame PRÉCÉDENTE (use_prev_frame_mvs) ; nullptr = inutilisée.
					const NkVp9MvRef *prevMvs = nullptr;
					bool usePrevFrameMvs = false;
			};

			constexpr int32 kMcBorder = 96; // marge des plans de référence (>= 16 (UMV) + 64 (bloc max))

			// Scans/voisins par (txSize, txType→variante) : 0=default, 1=row, 2=col.
			void GetScan(int32 txSize, int32 txType, const int16 **scan, const int16 **nb) {
				// tx_type → variante (vp9_scan_orders) : DCT_DCT→def, ADST_DCT→row,
				// DCT_ADST→col, ADST_ADST→def ; 32x32 : toujours default.
				const int32 variant = (txSize == 3) ? 0 : ((txType == 1) ? 1 : (txType == 2) ? 2 : 0);
				switch (txSize) {
					case 0:
						*scan = (variant == 1) ? kVp9RowScan4x4 : (variant == 2) ? kVp9ColScan4x4 : kVp9DefaultScan4x4;
						*nb = (variant == 1)   ? kVp9RowScan4x4Neighbors
							  : (variant == 2) ? kVp9ColScan4x4Neighbors
											   : kVp9DefaultScan4x4Neighbors;
						break;
					case 1:
						*scan = (variant == 1) ? kVp9RowScan8x8 : (variant == 2) ? kVp9ColScan8x8 : kVp9DefaultScan8x8;
						*nb = (variant == 1)   ? kVp9RowScan8x8Neighbors
							  : (variant == 2) ? kVp9ColScan8x8Neighbors
											   : kVp9DefaultScan8x8Neighbors;
						break;
					case 2:
						*scan = (variant == 1)	 ? kVp9RowScan16x16
								: (variant == 2) ? kVp9ColScan16x16
												 : kVp9DefaultScan16x16;
						*nb = (variant == 1)   ? kVp9RowScan16x16Neighbors
							  : (variant == 2) ? kVp9ColScan16x16Neighbors
											   : kVp9DefaultScan16x16Neighbors;
						break;
					default:
						*scan = kVp9DefaultScan32x32;
						*nb = kVp9DefaultScan32x32Neighbors;
						break;
				}
			}

			// read_coeff : n bits pondérés par probas.
			int32 ReadCoeff(NkVp8BoolDecoder &bd, const uint8 *probs, int32 n) {
				int32 val = 0;
				for (int32 i = 0; i < n; ++i)
					val = (val << 1) | bd.GetBool(probs[i]);
				return val;
			}

			// decode_coefs (vp9_detokenize.c) : décode les tokens d'UN bloc de
			// transformée et écrit les coefficients DÉQUANTIFIÉS dans `dqcoeff`
			// (ordre du scan). dq = {DC, AC} ; dqShift = 1 pour les 32x32. Renvoie l'EOB.
			int32 DecodeCoefs(NkVp8BoolDecoder &bd, const NkVp9FrameContext &fc, int32 planeType, int32 txSize,
							  int32 ctx, const int16 *scan, const int16 *nb, const int16 *dq, int16 *dqcoeff,
							  int32 refIdx, NkVp9FrameCounts *counts) {
				const int32 maxEob = 16 << (txSize << 1);
				const int32 dqShift = (txSize == 3) ? 1 : 0;
				const uint8(*coefProbs)[6][3] = fc.coefProbs[txSize][planeType][refIdx]; // 0=intra,1=inter
				uint32(*coefCounts)[6][4] = counts ? counts->coef[txSize][planeType][refIdx] : nullptr;
				uint32(*eobCounts)[6] = counts ? counts->eobBranch[txSize][planeType][refIdx] : nullptr;
				uint8 tokenCache[32 * 32];
				const uint8 *bandTranslate = (txSize == 0) ? kVp9CoefbandTrans4x4 : kVp9CoefbandTrans8x8Plus;
				int32 dqv = dq[0];
				int32 c = 0;
				while (c < maxEob) {
					int32 band = (int32)bandTranslate[c];
					const uint8 *prob = coefProbs[band][ctx];
					if (eobCounts)
						++eobCounts[band][ctx];
					if (!bd.GetBool(prob[0])) { // EOB
						if (coefCounts)
							++coefCounts[band][ctx][3]; // EOB_MODEL_TOKEN
						break;
					}
					// Suite de zéros.
					while (!bd.GetBool(prob[1])) {
						if (coefCounts)
							++coefCounts[band][ctx][0]; // ZERO_TOKEN
						tokenCache[scan[c]] = 0;
						dqv = dq[1];
						++c;
						if (c >= maxEob)
							return c; // zéros jusqu'au bout (pas de token EOB)
						ctx = (1 + tokenCache[nb[2 * c]] + tokenCache[nb[2 * c + 1]]) >> 1;
						band = (int32)bandTranslate[c];
						prob = coefProbs[band][ctx];
					}
					// Valeur.
					int32 v;
					if (bd.GetBool(prob[2])) {
						if (coefCounts)
							++coefCounts[band][ctx][2]; // TWO_TOKEN
						const uint8 *p = kVp9Pareto8Full[prob[2] - 1];
						int32 val;
						if (bd.GetBool(p[0])) {
							if (bd.GetBool(p[3])) {
								tokenCache[scan[c]] = 5;
								if (bd.GetBool(p[5])) {
									if (bd.GetBool(p[7]))
										val = 67 + ReadCoeff(bd, kVp9Cat6Prob, 14); // CAT6
									else
										val = 35 + ReadCoeff(bd, kVp9Cat5Prob, 5); // CAT5
								} else if (bd.GetBool(p[6])) {
									val = 19 + ReadCoeff(bd, kVp9Cat4Prob, 4); // CAT4
								} else {
									val = 11 + ReadCoeff(bd, kVp9Cat3Prob, 3); // CAT3
								}
							} else {
								tokenCache[scan[c]] = 4;
								if (bd.GetBool(p[4]))
									val = 7 + ReadCoeff(bd, kVp9Cat2Prob, 2); // CAT2
								else
									val = 5 + ReadCoeff(bd, kVp9Cat1Prob, 1); // CAT1
							}
							v = (val * dqv) >> dqShift;
						} else {
							if (bd.GetBool(p[1])) {
								tokenCache[scan[c]] = 3;
								v = ((3 + bd.GetBool(p[2])) * dqv) >> dqShift; // THREE/FOUR
							} else {
								tokenCache[scan[c]] = 2; // TWO
								v = (2 * dqv) >> dqShift;
							}
						}
					} else {
						if (coefCounts)
							++coefCounts[band][ctx][1]; // ONE_TOKEN
						tokenCache[scan[c]] = 1;		// ONE
						v = dqv >> dqShift;
					}
					dqcoeff[scan[c]] = (int16)(bd.GetFlag() ? -v : v); // signe
					++c;
					if (c < maxEob)
						ctx = (1 + tokenCache[nb[2 * c]] + tokenCache[nb[2 * c + 1]]) >> 1;
					dqv = dq[1];
				}
				return c;
			}

			// get_entropy_context : combinaison des contextes above/left du bloc tx.
			int32 GetEntropyContext(int32 txSize, const uint8 *a, const uint8 *l) {
				const int32 n = 1 << txSize;
				int32 aec = 0, lec = 0;
				for (int32 i = 0; i < n; ++i) {
					aec |= a[i];
					lec |= l[i];
				}
				return (aec != 0) + (lec != 0);
			}

			// vp9_set_contexts : propage has_eob dans les contextes A/L, avec clip aux
			// bords de l'image (les unités au-delà reçoivent 0).
			void SetEntropyContexts(NkFrameParseState &st, int32 plane, int32 txSize, int32 hasEob, int32 aoff,
									int32 loff, int32 ssx, int32 ssy) {
				uint8 *a = st.aboveEntCtx[plane] + st.aboveOff[plane] + aoff;
				uint8 *l = st.leftEntCtx[plane] + st.leftOff[plane] + loff;
				const int32 n = 1 << txSize;
				if (st.mbToRightEdge < 0) {
					const int32 blocksWide = st.n4w[plane] + (st.mbToRightEdge >> (5 + ssx));
					int32 aboveN = n;
					if (aboveN + aoff > blocksWide)
						aboveN = blocksWide - aoff;
					for (int32 i = 0; i < aboveN; ++i)
						a[i] = (uint8)hasEob;
					for (int32 i = aboveN; i < n; ++i)
						a[i] = 0;
				} else {
					for (int32 i = 0; i < n; ++i)
						a[i] = (uint8)hasEob;
				}
				if (st.mbToBottomEdge < 0) {
					const int32 blocksHigh = st.n4h[plane] + (st.mbToBottomEdge >> (5 + ssy));
					int32 leftN = n;
					if (leftN + loff > blocksHigh)
						leftN = blocksHigh - loff;
					for (int32 i = 0; i < leftN; ++i)
						l[i] = (uint8)hasEob;
					for (int32 i = leftN; i < n; ++i)
						l[i] = 0;
				} else {
					for (int32 i = 0; i < n; ++i)
						l[i] = (uint8)hasEob;
				}
			}

			// Modes des voisins pour les arbres kf (vp9_above/left_block_mode).
			uint8 AboveBlockMode(const NkMiCell &cur, const NkMiCell *above, int32 b) {
				if (b == 0 || b == 1) {
					if (above == nullptr)
						return 0; // DC_PRED
					return (above->sbType < kBlock8x8) ? above->bmi[b + 2] : above->mode;
				}
				return cur.bmi[b - 2];
			}

			uint8 LeftBlockMode(const NkMiCell &cur, const NkMiCell *left, int32 b) {
				if (b == 0 || b == 2) {
					if (left == nullptr)
						return 0; // DC_PRED
					return (left->sbType < kBlock8x8) ? left->bmi[b + 1] : left->mode;
				}
				return cur.bmi[b - 1];
			}

			// read_selected_tx_size + contexte (get_tx_size_context).
			int32 ReadTxSize(NkVp8BoolDecoder &bd, const NkFrameParseState &st, int32 maxTxSize) {
				// Contexte : tx des voisins non-skip, sinon maxTxSize.
				const bool hasAbove = st.aboveMi != nullptr;
				const bool hasLeft = st.leftMi != nullptr;
				int32 aCtx = (hasAbove && !st.aboveMi->skip) ? st.aboveMi->txSize : maxTxSize;
				int32 lCtx = (hasLeft && !st.leftMi->skip) ? st.leftMi->txSize : maxTxSize;
				if (!hasLeft)
					lCtx = aCtx;
				if (!hasAbove)
					aCtx = lCtx;
				const int32 ctx = (aCtx + lCtx) > maxTxSize ? 1 : 0;
				const uint8 *probs = (maxTxSize == 1)	? st.fc->txProbs8[ctx]
									 : (maxTxSize == 2) ? st.fc->txProbs16[ctx]
														: st.fc->txProbs32[ctx];
				int32 txSize = bd.GetBool(probs[0]);
				if (txSize != 0 && maxTxSize >= 2) {
					txSize += bd.GetBool(probs[1]);
					if (txSize != 1 && maxTxSize >= 3)
						txSize += bd.GetBool(probs[2]);
				}
				if (st.counts) {
					if (maxTxSize == 1)
						++st.counts->txP8x8[ctx][txSize];
					else if (maxTxSize == 2)
						++st.counts->txP16x16[ctx][txSize];
					else
						++st.counts->txP32x32[ctx][txSize];
				}
				return txSize;
			}

			// (défini plus bas, avec les prédicteurs)
			void PredictIntra(const NkFrameParseState &st, int32 plane, int32 mode, int32 txSize, uint8 *dst,
							  int32 stride, int32 aoff, int32 loff, int32 frameW, int32 frameH, bool haveTop,
							  bool haveLeft, bool haveRight);

			// Blocs de transformée d'un bloc de prédiction : prédiction intra (si
			// reconstruction active) + tokens + transformée inverse ajoutée.
			// `skip` : pas de résidus — prédiction seule. `isInter` : le bloc est déjà
			// prédit par compensation de mouvement (appelant) — ne pas appeler
			// PredictIntra ; tx_type toujours DCT_DCT ; coefProbs[ref=1].
			void DecodeBlockTokens(NkVp8BoolDecoder &bd, NkFrameParseState &st, bool skip, bool isInter = false) {
				const NkVp9FrameHeader &hdr = *st.hdr;
				const bool recon = (st.planes[0] != nullptr);
				int16 dqcoeff[32 * 32];
				for (int32 plane = 0; plane < 3; ++plane) {
					const int32 ssx = plane ? hdr.subsamplingX : 0;
					const int32 ssy = plane ? hdr.subsamplingY : 0;
					int32 txSize;
					if (plane == 0) {
						txSize = st.cur.txSize;
					} else {
						// get_uv_tx_size : min(tx luma, max tx du bloc plane).
						const int32 planeBsize = kVp9SsSizeLookup[st.cur.sbType][ssx][ssy];
						txSize = IMin((int32)st.cur.txSize, (int32)kVp9MaxTxsizeLookup[planeBsize]);
					}
					if (hdr.lossless)
						txSize = 0;
					const int32 step = 1 << txSize;
					const int32 num4w = st.n4w[plane];
					const int32 num4h = st.n4h[plane];
					const int32 maxW = num4w + ((st.mbToRightEdge >= 0) ? 0 : (st.mbToRightEdge >> (5 + ssx)));
					const int32 maxH = num4h + ((st.mbToBottomEdge >= 0) ? 0 : (st.mbToBottomEdge >> (5 + ssy)));
					// n4wl : log2 des unités 4x4 du bloc (largeur) pour have_right.
					int32 n4wl = 0;
					while ((1 << n4wl) < num4w)
						++n4wl;
					const int16 *dq = plane ? st.uvDequant[st.cur.segId] : st.yDequant[st.cur.segId];
					for (int32 row = 0; row < maxH; row += step) {
						for (int32 col = 0; col < maxW; col += step) {
							// Mode du bloc tx (luma <8x8 : sous-mode ; sinon mode/uv).
							const uint8 mode =
								(plane == 0)
									? ((st.cur.sbType < kBlock8x8) ? st.cur.bmi[(row << 1) + col] : st.cur.mode)
									: st.cur.uvMode;
							uint8 *dst = nullptr;
							if (recon) {
								const int32 px = (((-st.mbToLeftEdge) >> (3 + ssx)) + col * 4);
								const int32 py = (((-st.mbToTopEdge) >> (3 + ssy)) + row * 4);
								dst = st.planes[plane] + (usize)py * (usize)st.planeStride[plane] + px;
								if (!isInter) {
									const bool haveTop = (row != 0) || (st.aboveMi != nullptr);
									const bool haveLeft = (col != 0) || (st.leftMi != nullptr);
									const bool haveRight = (col + step) < (1 << n4wl);
									PredictIntra(st, plane, mode, txSize, dst, st.planeStride[plane], col, row,
												 st.planeW[plane], st.planeH[plane], haveTop, haveLeft, haveRight);
								}
							}
							if (skip)
								continue;
							// Type de transformée : DCT_DCT pour l'inter, sinon selon le mode intra.
							int32 txType = 0; // DCT_DCT
							if (plane == 0 && !hdr.lossless && !isInter)
								txType = (int32)kVp9IntraModeToTxType[mode];
							const int16 *scan = nullptr, *nb = nullptr;
							GetScan(txSize, txType, &scan, &nb);
							const int32 ctx =
								GetEntropyContext(txSize, st.aboveEntCtx[plane] + st.aboveOff[plane] + col,
												  st.leftEntCtx[plane] + st.leftOff[plane] + row);
							if (recon) {
								const int32 n = 16 << (txSize << 1);
								for (int32 i = 0; i < n; ++i)
									dqcoeff[i] = 0;
							}
							const int32 eob = DecodeCoefs(bd, *st.fc, plane ? 1 : 0, txSize, ctx, scan, nb, dq, dqcoeff,
														  isInter ? 1 : 0, st.counts);
							st.stats->eobTotal += eob;
							if (recon && eob > 0) {
								if (hdr.lossless) {
									NkVp9Itxfm::Iwht4x4Add(dqcoeff, dst, st.planeStride[plane]);
								} else {
									switch (txSize) {
										case 0:
											NkVp9Itxfm::Iht4x4Add(dqcoeff, dst, st.planeStride[plane], txType);
											break;
										case 1:
											NkVp9Itxfm::Iht8x8Add(dqcoeff, dst, st.planeStride[plane], txType);
											break;
										case 2:
											NkVp9Itxfm::Iht16x16Add(dqcoeff, dst, st.planeStride[plane], txType);
											break;
										default:
											NkVp9Itxfm::Idct32x32Add(dqcoeff, dst, st.planeStride[plane]);
											break;
									}
								}
							}
							SetEntropyContexts(st, plane, txSize, eob > 0, col, row, ssx, ssy);
						}
					}
				}
			}

			// Déclarations anticipées (définies plus bas, brique 6 modes/MV) — utilisées
			// par ReadInterFrameModeInfo/PredictInterRegion définis avant dans le fichier.
			int32 ClampI(int32 v, int32 lo, int32 hi);
			int32 ReadIsInterBlock(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 segId);
			void ReadInterBlockModeInfo(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 miRow, int32 miCol);
			int32 ReadIntraSegmentId(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 miRow, int32 miCol, int32 xMis,
									 int32 yMis);
			int32 ReadInterSegmentId(NkVp8BoolDecoder &bd, NkFrameParseState &st, NkMiCell &mi, int32 miRow, int32 miCol,
									 int32 xMis, int32 yMis);

			// read_intra_block_mode_info (non-kf) : modes intra dans une trame INTER —
			// contexte size_group_lookup (pas d'arbre à voisins comme en kf).
			void ReadIntraBlockModeInfoNonKf(NkVp8BoolDecoder &bd, NkFrameParseState &st) {
				NkMiCell &mi = st.cur;
				const NkVp9FrameContext &fc = *st.fc;
				switch (mi.sbType) {
					case 0: // BLOCK_4X4
						for (int32 i = 0; i < 4; ++i) {
							mi.bmi[i] = (uint8)bd.GetTree(kVp9IntraModeTree, fc.yModeProb[0]);
							if (st.counts)
								++st.counts->yMode[0][mi.bmi[i]];
						}
						mi.mode = mi.bmi[3];
						break;
					case 1: // BLOCK_4X8
						mi.bmi[0] = mi.bmi[2] = (uint8)bd.GetTree(kVp9IntraModeTree, fc.yModeProb[0]);
						if (st.counts)
							++st.counts->yMode[0][mi.bmi[0]];
						mi.bmi[1] = mi.bmi[3] = mi.mode = (uint8)bd.GetTree(kVp9IntraModeTree, fc.yModeProb[0]);
						if (st.counts)
							++st.counts->yMode[0][mi.mode];
						break;
					case 2: // BLOCK_8X4
						mi.bmi[0] = mi.bmi[1] = (uint8)bd.GetTree(kVp9IntraModeTree, fc.yModeProb[0]);
						if (st.counts)
							++st.counts->yMode[0][mi.bmi[0]];
						mi.bmi[2] = mi.bmi[3] = mi.mode = (uint8)bd.GetTree(kVp9IntraModeTree, fc.yModeProb[0]);
						if (st.counts)
							++st.counts->yMode[0][mi.mode];
						break;
					default: {
						const int32 sg = kVp9SizeGroupLookup[mi.sbType];
						mi.mode = (uint8)bd.GetTree(kVp9IntraModeTree, fc.yModeProb[sg]);
						if (st.counts)
							++st.counts->yMode[sg][mi.mode];
						mi.bmi[0] = mi.bmi[1] = mi.bmi[2] = mi.bmi[3] = mi.mode;
						break;
					}
				}
				mi.uvMode = (uint8)bd.GetTree(kVp9IntraModeTree, fc.uvModeProb[mi.mode]);
				if (st.counts)
					++st.counts->uvMode[mi.mode][mi.uvMode];
				mi.interpFilter = 3; // SWITCHABLE_FILTERS (sentinelle)
				mi.refFrame[0] = 0;	 // INTRA_FRAME
				mi.refFrame[1] = -1; // NO_REF_FRAME
			}

			// read_inter_frame_mode_info : segment id + skip + is_inter + tx_size, puis
			// délègue au chemin intra (non-kf) ou inter selon read_is_inter_block.
			void ReadInterFrameModeInfo(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 miRow, int32 miCol, int32 xMis,
										int32 yMis) {
				const NkVp9FrameHeader &hdr = *st.hdr;
				NkMiCell &mi = st.cur;
				// Segment id : prédiction temporelle depuis la carte de la trame précédente
				// (read_inter_segment_id — voir ReadInterSegmentId).
				mi.segId = (uint8)ReadInterSegmentId(bd, st, mi, miRow, miCol, xMis, yMis);
				// Skip.
				const bool segSkip = hdr.segEnabled && hdr.segFeatureEnabled[mi.segId][3];
				if (segSkip) {
					mi.skip = 1;
				} else {
					const int32 aSkip = st.aboveMi ? st.aboveMi->skip : 0;
					const int32 lSkip = st.leftMi ? st.leftMi->skip : 0;
					const int32 skipCtx = aSkip + lSkip;
					mi.skip = (uint8)bd.GetBool(st.fc->skipProbs[skipCtx]);
					if (st.counts)
						++st.counts->skip[skipCtx][mi.skip];
					if (mi.skip)
						++st.stats->skipBlocks;
				}
				const int32 isInterBlock = ReadIsInterBlock(bd, st, mi.segId);
				// tx_size : select_tx_size si (!skip || !inter_block).
				const int32 maxTx = (int32)kVp9MaxTxsizeLookup[mi.sbType];
				const int32 txModeBiggest[5] = {0, 1, 2, 3, 3};
				if (st.txMode == 4 && mi.sbType >= kBlock8x8 && (!mi.skip || !isInterBlock)) {
					mi.txSize = (uint8)ReadTxSize(bd, st, maxTx);
				} else {
					mi.txSize = (uint8)IMin(maxTx, txModeBiggest[st.txMode]);
				}
				if (isInterBlock)
					ReadInterBlockModeInfo(bd, st, miRow, miCol);
				else
					ReadIntraBlockModeInfoNonKf(bd, st);
			}
