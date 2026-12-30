/**
 * @file NkVp9DecoderIntraFilter.inl
 * @brief Décodeur VP9, briques 4 et 5 : prédiction intra et reconstruction (intrapred, vp9_reconintra), puis
 *        filtre de boucle (loopfilter, vp9_loopfilter).
 * @note Morceau de NkVp9Decoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// =================================================================
			// BRIQUE 4 — prédiction intra + reconstruction (port fidèle de
			// vpx_dsp/intrapred.c + vp9_reconintra.c).
			// =================================================================

			inline uint8 Avg2(int32 a, int32 b) {
				return (uint8)((a + b + 1) >> 1);
			}

			inline uint8 Avg3(int32 a, int32 b, int32 c) {
				return (uint8)((a + 2 * b + c + 2) >> 2);
			}

			inline uint8 ClipPixel(int32 v) {
				return (uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
			}

			// Prédicteurs génériques (bs = 4/8/16/32).
			void PredV(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *left) {
				(void)left;
				for (int32 r = 0; r < bs; ++r, dst += stride)
					for (int32 c = 0; c < bs; ++c)
						dst[c] = above[c];
			}

			void PredH(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *left) {
				(void)above;
				for (int32 r = 0; r < bs; ++r, dst += stride)
					for (int32 c = 0; c < bs; ++c)
						dst[c] = left[r];
			}

			void PredTm(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *left) {
				const int32 topLeft = above[-1];
				for (int32 r = 0; r < bs; ++r, dst += stride)
					for (int32 c = 0; c < bs; ++c)
						dst[c] = ClipPixel(left[r] + above[c] - topLeft);
			}

			void PredDc128(uint8 *dst, int32 stride, int32 bs, const uint8 *, const uint8 *) {
				for (int32 r = 0; r < bs; ++r, dst += stride)
					for (int32 c = 0; c < bs; ++c)
						dst[c] = 128;
			}

			void PredDcLeft(uint8 *dst, int32 stride, int32 bs, const uint8 *, const uint8 *left) {
				int32 sum = 0;
				for (int32 i = 0; i < bs; ++i)
					sum += left[i];
				const uint8 dc = (uint8)((sum + (bs >> 1)) / bs);
				for (int32 r = 0; r < bs; ++r, dst += stride)
					for (int32 c = 0; c < bs; ++c)
						dst[c] = dc;
			}

			void PredDcTop(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *) {
				int32 sum = 0;
				for (int32 i = 0; i < bs; ++i)
					sum += above[i];
				const uint8 dc = (uint8)((sum + (bs >> 1)) / bs);
				for (int32 r = 0; r < bs; ++r, dst += stride)
					for (int32 c = 0; c < bs; ++c)
						dst[c] = dc;
			}

			void PredDc(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *left) {
				int32 sum = 0;
				for (int32 i = 0; i < bs; ++i)
					sum += above[i] + left[i];
				const uint8 dc = (uint8)((sum + bs) / (2 * bs));
				for (int32 r = 0; r < bs; ++r, dst += stride)
					for (int32 c = 0; c < bs; ++c)
						dst[c] = dc;
			}

			void PredD45(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *left) {
				(void)left;
				const uint8 aboveRight = above[bs - 1];
				uint8 *row0 = dst;
				for (int32 x = 0; x < bs - 1; ++x)
					dst[x] = Avg3(above[x], above[x + 1], above[x + 2]);
				dst[bs - 1] = aboveRight;
				dst += stride;
				for (int32 x = 1, size = bs - 2; x < bs; ++x, --size) {
					for (int32 i = 0; i < size; ++i)
						dst[i] = row0[x + i];
					for (int32 i = 0; i < x + 1; ++i)
						dst[size + i] = aboveRight;
					dst += stride;
				}
			}

			void PredD63(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *left) {
				(void)left;
				for (int32 c = 0; c < bs; ++c) {
					dst[c] = Avg2(above[c], above[c + 1]);
					dst[stride + c] = Avg3(above[c], above[c + 1], above[c + 2]);
				}
				for (int32 r = 2, size = bs - 2; r < bs; r += 2, --size) {
					for (int32 i = 0; i < size; ++i)
						dst[(r + 0) * stride + i] = dst[(r >> 1) + i];
					for (int32 i = size; i < bs; ++i)
						dst[(r + 0) * stride + i] = above[bs - 1];
					for (int32 i = 0; i < size; ++i)
						dst[(r + 1) * stride + i] = dst[stride + (r >> 1) + i];
					for (int32 i = size; i < bs; ++i)
						dst[(r + 1) * stride + i] = above[bs - 1];
				}
			}

			void PredD117(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *left) {
				// 1re rangée.
				for (int32 c = 0; c < bs; ++c)
					dst[c] = Avg2(above[c - 1], above[c]);
				dst += stride;
				// 2e rangée.
				dst[0] = Avg3(left[0], above[-1], above[0]);
				for (int32 c = 1; c < bs; ++c)
					dst[c] = Avg3(above[c - 2], above[c - 1], above[c]);
				dst += stride;
				// Reste de la 1re colonne.
				dst[0] = Avg3(above[-1], left[0], left[1]);
				for (int32 r = 3; r < bs; ++r)
					dst[(r - 2) * stride] = Avg3(left[r - 3], left[r - 2], left[r - 1]);
				// Reste du bloc.
				for (int32 r = 2; r < bs; ++r) {
					for (int32 c = 1; c < bs; ++c)
						dst[c] = dst[-2 * stride + c - 1];
					dst += stride;
				}
			}

			void PredD135(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *left) {
				uint8 border[32 + 32 - 1]; // bordure externe, du bas-gauche au haut-droit
				for (int32 i = 0; i < bs - 2; ++i)
					border[i] = Avg3(left[bs - 3 - i], left[bs - 2 - i], left[bs - 1 - i]);
				border[bs - 2] = Avg3(above[-1], left[0], left[1]);
				border[bs - 1] = Avg3(left[0], above[-1], above[0]);
				border[bs - 0] = Avg3(above[-1], above[0], above[1]);
				for (int32 i = 0; i < bs - 2; ++i)
					border[bs + 1 + i] = Avg3(above[i], above[i + 1], above[i + 2]);
				for (int32 i = 0; i < bs; ++i)
					for (int32 c = 0; c < bs; ++c)
						dst[i * stride + c] = border[bs - 1 - i + c];
			}

			void PredD153(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *left) {
				dst[0] = Avg2(above[-1], left[0]);
				for (int32 r = 1; r < bs; ++r)
					dst[r * stride] = Avg2(left[r - 1], left[r]);
				++dst;
				dst[0] = Avg3(left[0], above[-1], above[0]);
				dst[stride] = Avg3(above[-1], left[0], left[1]);
				for (int32 r = 2; r < bs; ++r)
					dst[r * stride] = Avg3(left[r - 2], left[r - 1], left[r]);
				++dst;
				for (int32 c = 0; c < bs - 2; ++c)
					dst[c] = Avg3(above[c - 1], above[c], above[c + 1]);
				dst += stride;
				for (int32 r = 1; r < bs; ++r) {
					for (int32 c = 0; c < bs - 2; ++c)
						dst[c] = dst[-stride + c - 2];
					dst += stride;
				}
			}

			void PredD207(uint8 *dst, int32 stride, int32 bs, const uint8 *above, const uint8 *left) {
				(void)above;
				// 1re colonne.
				for (int32 r = 0; r < bs - 1; ++r)
					dst[r * stride] = Avg2(left[r], left[r + 1]);
				dst[(bs - 1) * stride] = left[bs - 1];
				++dst;
				// 2e colonne.
				for (int32 r = 0; r < bs - 2; ++r)
					dst[r * stride] = Avg3(left[r], left[r + 1], left[r + 2]);
				dst[(bs - 2) * stride] = Avg3(left[bs - 2], left[bs - 1], left[bs - 1]);
				dst[(bs - 1) * stride] = left[bs - 1];
				++dst;
				// Reste de la dernière rangée.
				for (int32 c = 0; c < bs - 2; ++c)
					dst[(bs - 1) * stride + c] = left[bs - 1];
				for (int32 r = bs - 2; r >= 0; --r)
					for (int32 c = 0; c < bs - 2; ++c)
						dst[r * stride + c] = dst[(r + 1) * stride + c - 2];
			}

			// --- Variantes 4x4 DÉDIÉES des modes directionnels (intrapred.c) : les
			// coins utilisent l'above-right RÉEL (E..H) au lieu de la réplication du
			// générique (« differs from vp8 »). Sans elles : coins faux en 4x4.
#define NK_DST(x, y) dst[(x) + (y) * stride]

			void PredD207Block4x4(uint8 *dst, int32 stride, const uint8 *above, const uint8 *left) {
				const int32 I = left[0], J = left[1], K = left[2], L = left[3];
				(void)above;
				NK_DST(0, 0) = Avg2(I, J);
				NK_DST(2, 0) = NK_DST(0, 1) = Avg2(J, K);
				NK_DST(2, 1) = NK_DST(0, 2) = Avg2(K, L);
				NK_DST(1, 0) = Avg3(I, J, K);
				NK_DST(3, 0) = NK_DST(1, 1) = Avg3(J, K, L);
				NK_DST(3, 1) = NK_DST(1, 2) = Avg3(K, L, L);
				NK_DST(3, 2) = NK_DST(2, 2) = NK_DST(0, 3) = NK_DST(1, 3) = NK_DST(2, 3) = NK_DST(3, 3) = (uint8)L;
			}

			void PredD63Block4x4(uint8 *dst, int32 stride, const uint8 *above, const uint8 *left) {
				const int32 A = above[0], B = above[1], C = above[2], D = above[3];
				const int32 E = above[4], F = above[5], G = above[6];
				(void)left;
				NK_DST(0, 0) = Avg2(A, B);
				NK_DST(1, 0) = NK_DST(0, 2) = Avg2(B, C);
				NK_DST(2, 0) = NK_DST(1, 2) = Avg2(C, D);
				NK_DST(3, 0) = NK_DST(2, 2) = Avg2(D, E);
				NK_DST(3, 2) = Avg2(E, F);
				NK_DST(0, 1) = Avg3(A, B, C);
				NK_DST(1, 1) = NK_DST(0, 3) = Avg3(B, C, D);
				NK_DST(2, 1) = NK_DST(1, 3) = Avg3(C, D, E);
				NK_DST(3, 1) = NK_DST(2, 3) = Avg3(D, E, F);
				NK_DST(3, 3) = Avg3(E, F, G);
			}

			void PredD45Block4x4(uint8 *dst, int32 stride, const uint8 *above, const uint8 *left) {
				const int32 A = above[0], B = above[1], C = above[2], D = above[3];
				const int32 E = above[4], F = above[5], G = above[6], H = above[7];
				(void)left;
				NK_DST(0, 0) = Avg3(A, B, C);
				NK_DST(1, 0) = NK_DST(0, 1) = Avg3(B, C, D);
				NK_DST(2, 0) = NK_DST(1, 1) = NK_DST(0, 2) = Avg3(C, D, E);
				NK_DST(3, 0) = NK_DST(2, 1) = NK_DST(1, 2) = NK_DST(0, 3) = Avg3(D, E, F);
				NK_DST(3, 1) = NK_DST(2, 2) = NK_DST(1, 3) = Avg3(E, F, G);
				NK_DST(3, 2) = NK_DST(2, 3) = Avg3(F, G, H);
				NK_DST(3, 3) = (uint8)H;
			}

			void PredD117Block4x4(uint8 *dst, int32 stride, const uint8 *above, const uint8 *left) {
				const int32 I = left[0], J = left[1], K = left[2];
				const int32 X = above[-1], A = above[0], B = above[1], C = above[2], D = above[3];
				NK_DST(0, 0) = NK_DST(1, 2) = Avg2(X, A);
				NK_DST(1, 0) = NK_DST(2, 2) = Avg2(A, B);
				NK_DST(2, 0) = NK_DST(3, 2) = Avg2(B, C);
				NK_DST(3, 0) = Avg2(C, D);
				NK_DST(0, 3) = Avg3(K, J, I);
				NK_DST(0, 2) = Avg3(J, I, X);
				NK_DST(0, 1) = NK_DST(1, 3) = Avg3(I, X, A);
				NK_DST(1, 1) = NK_DST(2, 3) = Avg3(X, A, B);
				NK_DST(2, 1) = NK_DST(3, 3) = Avg3(A, B, C);
				NK_DST(3, 1) = Avg3(B, C, D);
			}

			void PredD135Block4x4(uint8 *dst, int32 stride, const uint8 *above, const uint8 *left) {
				const int32 I = left[0], J = left[1], K = left[2], L = left[3];
				const int32 X = above[-1], A = above[0], B = above[1], C = above[2], D = above[3];
				NK_DST(0, 3) = Avg3(J, K, L);
				NK_DST(1, 3) = NK_DST(0, 2) = Avg3(I, J, K);
				NK_DST(2, 3) = NK_DST(1, 2) = NK_DST(0, 1) = Avg3(X, I, J);
				NK_DST(3, 3) = NK_DST(2, 2) = NK_DST(1, 1) = NK_DST(0, 0) = Avg3(A, X, I);
				NK_DST(3, 2) = NK_DST(2, 1) = NK_DST(1, 0) = Avg3(B, A, X);
				NK_DST(3, 1) = NK_DST(2, 0) = Avg3(C, B, A);
				NK_DST(3, 0) = Avg3(D, C, B);
			}

			void PredD153Block4x4(uint8 *dst, int32 stride, const uint8 *above, const uint8 *left) {
				const int32 I = left[0], J = left[1], K = left[2], L = left[3];
				const int32 X = above[-1], A = above[0], B = above[1], C = above[2];
				NK_DST(0, 0) = NK_DST(2, 1) = Avg2(I, X);
				NK_DST(0, 1) = NK_DST(2, 2) = Avg2(J, I);
				NK_DST(0, 2) = NK_DST(2, 3) = Avg2(K, J);
				NK_DST(0, 3) = Avg2(L, K);
				NK_DST(3, 0) = Avg3(A, B, C);
				NK_DST(2, 0) = Avg3(X, A, B);
				NK_DST(1, 0) = NK_DST(3, 1) = Avg3(I, X, A);
				NK_DST(1, 1) = NK_DST(3, 2) = Avg3(J, I, X);
				NK_DST(1, 2) = NK_DST(3, 3) = Avg3(K, J, I);
				NK_DST(1, 3) = Avg3(L, K, J);
			}

#undef NK_DST

			// Besoins de bords par mode : {left, above, aboveRight}.
			const uint8 kNeedLeft[10] = {1, 0, 1, 0, 1, 1, 1, 1, 0, 1};
			const uint8 kNeedAbove[10] = {1, 1, 0, 0, 1, 1, 1, 0, 0, 1};
			const uint8 kNeedAboveRight[10] = {0, 0, 0, 1, 0, 0, 0, 0, 1, 0};

			// build_intra_predictors (vp9_reconintra.c, port fidèle — motif 127/129).
			void PredictIntra(const NkFrameParseState &st, int32 plane, int32 mode, int32 txSize, uint8 *dst,
							  int32 stride, int32 aoff, int32 loff, int32 frameW, int32 frameH, bool haveTop,
							  bool haveLeft, bool haveRight) {
				uint8 leftCol[32];
				uint8 aboveData[64 + 16];
				uint8 *aboveRow = aboveData + 16;
				const uint8 *constAboveRow = aboveRow;
				const int32 bs = 4 << txSize;
				const int32 ssx = plane ? st.hdr->subsamplingX : 0;
				const int32 ssy = plane ? st.hdr->subsamplingY : 0;
				const int32 x0 = ((-st.mbToLeftEdge) >> (3 + ssx)) + aoff * 4;
				const int32 y0 = ((-st.mbToTopEdge) >> (3 + ssy)) + loff * 4;
				const uint8 *ref = dst;

				if (kNeedLeft[mode]) {
					if (haveLeft) {
						if (st.mbToBottomEdge < 0 && y0 + bs > frameH) {
							const int32 extend = frameH - y0;
							int32 i = 0;
							for (; i < extend; ++i)
								leftCol[i] = ref[i * stride - 1];
							for (; i < bs; ++i)
								leftCol[i] = ref[(extend - 1) * stride - 1];
						} else {
							for (int32 i = 0; i < bs; ++i)
								leftCol[i] = ref[i * stride - 1];
						}
					} else {
						for (int32 i = 0; i < bs; ++i)
							leftCol[i] = 129;
					}
				}

				if (kNeedAbove[mode]) {
					if (haveTop) {
						const uint8 *aboveRef = ref - stride;
						if (st.mbToRightEdge < 0 && x0 + bs > frameW) {
							if (x0 <= frameW) {
								const int32 r = frameW - x0;
								for (int32 i = 0; i < r; ++i)
									aboveRow[i] = aboveRef[i];
								for (int32 i = r; i < bs; ++i)
									aboveRow[i] = aboveRow[r - 1];
							}
						} else {
							for (int32 i = 0; i < bs; ++i)
								aboveRow[i] = aboveRef[i];
						}
						aboveRow[-1] = haveLeft ? aboveRef[-1] : 129;
					} else {
						for (int32 i = 0; i < bs; ++i)
							aboveRow[i] = 127;
						aboveRow[-1] = 127;
					}
				}

				if (kNeedAboveRight[mode]) {
					if (haveTop) {
						const uint8 *aboveRef = ref - stride;
						if (st.mbToRightEdge < 0) {
							// chemin lent : extension au bord de l'image
							if (x0 + 2 * bs <= frameW) {
								if (haveRight && bs == 4) {
									for (int32 i = 0; i < 2 * bs; ++i)
										aboveRow[i] = aboveRef[i];
								} else {
									for (int32 i = 0; i < bs; ++i)
										aboveRow[i] = aboveRef[i];
									for (int32 i = 0; i < bs; ++i)
										aboveRow[bs + i] = aboveRow[bs - 1];
								}
							} else if (x0 + bs <= frameW) {
								const int32 r = frameW - x0;
								if (haveRight && bs == 4) {
									for (int32 i = 0; i < r; ++i)
										aboveRow[i] = aboveRef[i];
									for (int32 i = r; i < 2 * bs; ++i)
										aboveRow[i] = aboveRow[r - 1];
								} else {
									for (int32 i = 0; i < bs; ++i)
										aboveRow[i] = aboveRef[i];
									for (int32 i = 0; i < bs; ++i)
										aboveRow[bs + i] = aboveRow[bs - 1];
								}
							} else if (x0 <= frameW) {
								const int32 r = frameW - x0;
								for (int32 i = 0; i < r; ++i)
									aboveRow[i] = aboveRef[i];
								for (int32 i = r; i < 2 * bs; ++i)
									aboveRow[i] = aboveRow[r - 1];
							}
						} else {
							// chemin rapide
							for (int32 i = 0; i < bs; ++i)
								aboveRow[i] = aboveRef[i];
							if (bs == 4 && haveRight)
								for (int32 i = 0; i < bs; ++i)
									aboveRow[bs + i] = aboveRef[bs + i];
							else
								for (int32 i = 0; i < bs; ++i)
									aboveRow[bs + i] = aboveRow[bs - 1];
						}
						aboveRow[-1] = haveLeft ? aboveRef[-1] : 129;
					} else {
						for (int32 i = 0; i < 2 * bs; ++i)
							aboveRow[i] = 127;
						aboveRow[-1] = 127;
					}
				}

				// Dispatch.
				if (mode == 0) { // DC : 4 variantes selon la disponibilité
					if (haveLeft && haveTop)
						PredDc(dst, stride, bs, constAboveRow, leftCol);
					else if (haveLeft)
						PredDcLeft(dst, stride, bs, constAboveRow, leftCol);
					else if (haveTop)
						PredDcTop(dst, stride, bs, constAboveRow, leftCol);
					else
						PredDc128(dst, stride, bs, constAboveRow, leftCol);
				} else if (bs == 4 && mode >= 3 && mode <= 8) {
					// Variantes 4x4 dédiées des modes directionnels.
					typedef void (*Pred4Fn)(uint8 *, int32, const uint8 *, const uint8 *);
					static const Pred4Fn kPred4[6] = {PredD45Block4x4,	PredD135Block4x4, PredD117Block4x4,
													  PredD153Block4x4, PredD207Block4x4, PredD63Block4x4};
					kPred4[mode - 3](dst, stride, constAboveRow, leftCol);
				} else {
					typedef void (*PredFn)(uint8 *, int32, int32, const uint8 *, const uint8 *);
					static const PredFn kPred[10] = {nullptr,  PredV,	 PredH,	   PredD45, PredD135,
													 PredD117, PredD153, PredD207, PredD63, PredTm};
					kPred[mode](dst, stride, bs, constAboveRow, leftCol);
				}
			}

			// =================================================================
			// BRIQUE 5 — LOOP FILTER (port fidèle vpx_dsp/loopfilter.c +
			// vp9_loopfilter.c chemin générique filter_block_plane_non420).
			// =================================================================

			inline int8 SignedCharClamp(int32 t) {
				return (int8)(t < -128 ? -128 : (t > 127 ? 127 : t));
			}

			inline int32 IAbs(int32 v) {
				return v < 0 ? -v : v;
			}

			// Faut-il filtrer du tout ? (~0 oui, 0 non)
			int8 LfFilterMask(uint8 limit, uint8 blimit, uint8 p3, uint8 p2, uint8 p1, uint8 p0, uint8 q0, uint8 q1,
							  uint8 q2, uint8 q3) {
				int8 mask = 0;
				mask |= (int8)((IAbs(p3 - p2) > limit) * -1);
				mask |= (int8)((IAbs(p2 - p1) > limit) * -1);
				mask |= (int8)((IAbs(p1 - p0) > limit) * -1);
				mask |= (int8)((IAbs(q1 - q0) > limit) * -1);
				mask |= (int8)((IAbs(q2 - q1) > limit) * -1);
				mask |= (int8)((IAbs(q3 - q2) > limit) * -1);
				mask |= (int8)((IAbs(p0 - q0) * 2 + IAbs(p1 - q1) / 2 > blimit) * -1);
				return (int8)~mask;
			}

			int8 LfFlatMask4(uint8 thresh, uint8 p3, uint8 p2, uint8 p1, uint8 p0, uint8 q0, uint8 q1, uint8 q2,
							 uint8 q3) {
				int8 mask = 0;
				mask |= (int8)((IAbs(p1 - p0) > thresh) * -1);
				mask |= (int8)((IAbs(q1 - q0) > thresh) * -1);
				mask |= (int8)((IAbs(p2 - p0) > thresh) * -1);
				mask |= (int8)((IAbs(q2 - q0) > thresh) * -1);
				mask |= (int8)((IAbs(p3 - p0) > thresh) * -1);
				mask |= (int8)((IAbs(q3 - q0) > thresh) * -1);
				return (int8)~mask;
			}

			int8 LfFlatMask5(uint8 thresh, uint8 p4, uint8 p3, uint8 p2, uint8 p1, uint8 p0, uint8 q0, uint8 q1,
							 uint8 q2, uint8 q3, uint8 q4) {
				int8 mask = (int8)~LfFlatMask4(thresh, p3, p2, p1, p0, q0, q1, q2, q3);
				mask |= (int8)((IAbs(p4 - p0) > thresh) * -1);
				mask |= (int8)((IAbs(q4 - q0) > thresh) * -1);
				return (int8)~mask;
			}

			int8 LfHevMask(uint8 thresh, uint8 p1, uint8 p0, uint8 q0, uint8 q1) {
				int8 hev = 0;
				hev |= (int8)((IAbs(p1 - p0) > thresh) * -1);
				hev |= (int8)((IAbs(q1 - q0) > thresh) * -1);
				return hev;
			}

			void LfFilter4(int8 mask, uint8 thresh, uint8 *op1, uint8 *op0, uint8 *oq0, uint8 *oq1) {
				const int8 ps1 = (int8)(*op1 ^ 0x80);
				const int8 ps0 = (int8)(*op0 ^ 0x80);
				const int8 qs0 = (int8)(*oq0 ^ 0x80);
				const int8 qs1 = (int8)(*oq1 ^ 0x80);
				const int8 hev = LfHevMask(thresh, *op1, *op0, *oq0, *oq1);
				// taps externes seulement en forte variance (hev)
				int8 filter = (int8)(SignedCharClamp(ps1 - qs1) & hev);
				filter = (int8)(SignedCharClamp(filter + 3 * (qs0 - ps0)) & mask);
				// arrondi asymétrique +4/+3
				const int8 filter1 = (int8)(SignedCharClamp(filter + 4) >> 3);
				const int8 filter2 = (int8)(SignedCharClamp(filter + 3) >> 3);
				*oq0 = (uint8)(SignedCharClamp(qs0 - filter1) ^ 0x80);
				*op0 = (uint8)(SignedCharClamp(ps0 + filter2) ^ 0x80);
				filter = (int8)(((filter1 + 1) >> 1) & (int8)~hev);
				*oq1 = (uint8)(SignedCharClamp(qs1 - filter) ^ 0x80);
				*op1 = (uint8)(SignedCharClamp(ps1 + filter) ^ 0x80);
			}

			void LfFilter8(int8 mask, uint8 thresh, int8 flat, uint8 *op3, uint8 *op2, uint8 *op1, uint8 *op0,
						   uint8 *oq0, uint8 *oq1, uint8 *oq2, uint8 *oq3) {
				if (flat && mask) {
					const uint8 p3 = *op3, p2 = *op2, p1 = *op1, p0 = *op0;
					const uint8 q0 = *oq0, q1 = *oq1, q2 = *oq2, q3 = *oq3;
					// filtre 7 taps [1,1,1,2,1,1,1]
					*op2 = (uint8)((p3 + p3 + p3 + 2 * p2 + p1 + p0 + q0 + 4) >> 3);
					*op1 = (uint8)((p3 + p3 + p2 + 2 * p1 + p0 + q0 + q1 + 4) >> 3);
					*op0 = (uint8)((p3 + p2 + p1 + 2 * p0 + q0 + q1 + q2 + 4) >> 3);
					*oq0 = (uint8)((p2 + p1 + p0 + 2 * q0 + q1 + q2 + q3 + 4) >> 3);
					*oq1 = (uint8)((p1 + p0 + q0 + 2 * q1 + q2 + q3 + q3 + 4) >> 3);
					*oq2 = (uint8)((p0 + q0 + q1 + 2 * q2 + q3 + q3 + q3 + 4) >> 3);
				} else {
					LfFilter4(mask, thresh, op1, op0, oq0, oq1);
				}
			}

			void LfFilter16(int8 mask, uint8 thresh, int8 flat, int8 flat2, uint8 *op7, uint8 *op6, uint8 *op5,
							uint8 *op4, uint8 *op3, uint8 *op2, uint8 *op1, uint8 *op0, uint8 *oq0, uint8 *oq1,
							uint8 *oq2, uint8 *oq3, uint8 *oq4, uint8 *oq5, uint8 *oq6, uint8 *oq7) {
				if (flat2 && flat && mask) {
					const uint8 p7 = *op7, p6 = *op6, p5 = *op5, p4 = *op4, p3 = *op3, p2 = *op2, p1 = *op1, p0 = *op0;
					const uint8 q0 = *oq0, q1 = *oq1, q2 = *oq2, q3 = *oq3, q4 = *oq4, q5 = *oq5, q6 = *oq6, q7 = *oq7;
					// filtre 15 taps [1×7, 2, 1×7]
					*op6 = (uint8)((p7 * 7 + p6 * 2 + p5 + p4 + p3 + p2 + p1 + p0 + q0 + 8) >> 4);
					*op5 = (uint8)((p7 * 6 + p6 + p5 * 2 + p4 + p3 + p2 + p1 + p0 + q0 + q1 + 8) >> 4);
					*op4 = (uint8)((p7 * 5 + p6 + p5 + p4 * 2 + p3 + p2 + p1 + p0 + q0 + q1 + q2 + 8) >> 4);
					*op3 = (uint8)((p7 * 4 + p6 + p5 + p4 + p3 * 2 + p2 + p1 + p0 + q0 + q1 + q2 + q3 + 8) >> 4);
					*op2 = (uint8)((p7 * 3 + p6 + p5 + p4 + p3 + p2 * 2 + p1 + p0 + q0 + q1 + q2 + q3 + q4 + 8) >> 4);
					*op1 =
						(uint8)((p7 * 2 + p6 + p5 + p4 + p3 + p2 + p1 * 2 + p0 + q0 + q1 + q2 + q3 + q4 + q5 + 8) >> 4);
					*op0 = (uint8)((p7 + p6 + p5 + p4 + p3 + p2 + p1 + p0 * 2 + q0 + q1 + q2 + q3 + q4 + q5 + q6 + 8) >>
								   4);
					*oq0 = (uint8)((p6 + p5 + p4 + p3 + p2 + p1 + p0 + q0 * 2 + q1 + q2 + q3 + q4 + q5 + q6 + q7 + 8) >>
								   4);
					*oq1 =
						(uint8)((p5 + p4 + p3 + p2 + p1 + p0 + q0 + q1 * 2 + q2 + q3 + q4 + q5 + q6 + q7 * 2 + 8) >> 4);
					*oq2 = (uint8)((p4 + p3 + p2 + p1 + p0 + q0 + q1 + q2 * 2 + q3 + q4 + q5 + q6 + q7 * 3 + 8) >> 4);
					*oq3 = (uint8)((p3 + p2 + p1 + p0 + q0 + q1 + q2 + q3 * 2 + q4 + q5 + q6 + q7 * 4 + 8) >> 4);
					*oq4 = (uint8)((p2 + p1 + p0 + q0 + q1 + q2 + q3 + q4 * 2 + q5 + q6 + q7 * 5 + 8) >> 4);
					*oq5 = (uint8)((p1 + p0 + q0 + q1 + q2 + q3 + q4 + q5 * 2 + q6 + q7 * 6 + 8) >> 4);
					*oq6 = (uint8)((p0 + q0 + q1 + q2 + q3 + q4 + q5 + q6 * 2 + q7 * 7 + 8) >> 4);
				} else {
					LfFilter8(mask, thresh, flat, op3, op2, op1, op0, oq0, oq1, oq2, oq3);
				}
			}

			// Arête HORIZONTALE (pixels au-dessus/en-dessous), sur `count` colonnes.
			void LpfHorizontal(uint8 *s, int32 pitch, uint8 blimit, uint8 limit, uint8 thresh,
							   int32 kind /*0=4taps,1=8taps,2=16taps*/, int32 count) {
				for (int32 i = 0; i < count; ++i) {
					const uint8 p3 = s[-4 * pitch], p2 = s[-3 * pitch], p1 = s[-2 * pitch], p0 = s[-pitch];
					const uint8 q0 = s[0], q1 = s[1 * pitch], q2 = s[2 * pitch], q3 = s[3 * pitch];
					const int8 mask = LfFilterMask(limit, blimit, p3, p2, p1, p0, q0, q1, q2, q3);
					if (kind == 0) {
						LfFilter4(mask, thresh, s - 2 * pitch, s - 1 * pitch, s, s + 1 * pitch);
					} else if (kind == 1) {
						const int8 flat = LfFlatMask4(1, p3, p2, p1, p0, q0, q1, q2, q3);
						LfFilter8(mask, thresh, flat, s - 4 * pitch, s - 3 * pitch, s - 2 * pitch, s - 1 * pitch, s,
								  s + 1 * pitch, s + 2 * pitch, s + 3 * pitch);
					} else {
						const int8 flat = LfFlatMask4(1, p3, p2, p1, p0, q0, q1, q2, q3);
						const int8 flat2 = LfFlatMask5(1, s[-8 * pitch], s[-7 * pitch], s[-6 * pitch], s[-5 * pitch],
													   p0, q0, s[4 * pitch], s[5 * pitch], s[6 * pitch], s[7 * pitch]);
						LfFilter16(mask, thresh, flat, flat2, s - 8 * pitch, s - 7 * pitch, s - 6 * pitch,
								   s - 5 * pitch, s - 4 * pitch, s - 3 * pitch, s - 2 * pitch, s - 1 * pitch, s,
								   s + 1 * pitch, s + 2 * pitch, s + 3 * pitch, s + 4 * pitch, s + 5 * pitch,
								   s + 6 * pitch, s + 7 * pitch);
					}
					++s;
				}
			}

			// Arête VERTICALE (pixels à gauche/droite), sur `count` rangées.
			void LpfVertical(uint8 *s, int32 pitch, uint8 blimit, uint8 limit, uint8 thresh, int32 kind, int32 count) {
				for (int32 i = 0; i < count; ++i) {
					const uint8 p3 = s[-4], p2 = s[-3], p1 = s[-2], p0 = s[-1];
					const uint8 q0 = s[0], q1 = s[1], q2 = s[2], q3 = s[3];
					const int8 mask = LfFilterMask(limit, blimit, p3, p2, p1, p0, q0, q1, q2, q3);
					if (kind == 0) {
						LfFilter4(mask, thresh, s - 2, s - 1, s, s + 1);
					} else if (kind == 1) {
						const int8 flat = LfFlatMask4(1, p3, p2, p1, p0, q0, q1, q2, q3);
						LfFilter8(mask, thresh, flat, s - 4, s - 3, s - 2, s - 1, s, s + 1, s + 2, s + 3);
					} else {
						const int8 flat = LfFlatMask4(1, p3, p2, p1, p0, q0, q1, q2, q3);
						const int8 flat2 = LfFlatMask5(1, s[-8], s[-7], s[-6], s[-5], p0, q0, s[4], s[5], s[6], s[7]);
						LfFilter16(mask, thresh, flat, flat2, s - 8, s - 7, s - 6, s - 5, s - 4, s - 3, s - 2, s - 1, s,
								   s + 1, s + 2, s + 3, s + 4, s + 5, s + 6, s + 7);
					}
					s += pitch;
				}
			}

			// Seuils par niveau 0..63 (update_sharpness + hev_thr = lvl>>4).
			struct NkLfThresholds {
					uint8 mblim[64], lim[64], hev[64];

					void Build(int32 sharpness) {
						for (int32 lvl = 0; lvl <= 63; ++lvl) {
							int32 blockInsideLimit = lvl >> ((sharpness > 0) + (sharpness > 4));
							if (sharpness > 0 && blockInsideLimit > 9 - sharpness)
								blockInsideLimit = 9 - sharpness;
							if (blockInsideLimit < 1)
								blockInsideLimit = 1;
							lim[lvl] = (uint8)blockInsideLimit;
							mblim[lvl] = (uint8)(2 * (lvl + 2) + blockInsideLimit);
							hev[lvl] = (uint8)(lvl >> 4);
						}
					}
			};

			// filter_selectively_vert : arêtes verticales d'une rangée mi (8 unités 8x8).
			void FilterSelectivelyVert(uint8 *s, int32 pitch, uint32 m16, uint32 m8, uint32 m4, uint32 m4i,
									   const NkLfThresholds &thr, const uint8 *lfl) {
				for (uint32 mask = m16 | m8 | m4 | m4i; mask; mask >>= 1) {
					const uint8 lvl = *lfl;
					if (mask & 1) {
						if (m16 & 1)
							LpfVertical(s, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 2, 8);
						else if (m8 & 1)
							LpfVertical(s, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 1, 8);
						else if (m4 & 1)
							LpfVertical(s, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 0, 8);
					}
					if (m4i & 1)
						LpfVertical(s + 4, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 0, 8);
					s += 8;
					lfl += 1;
					m16 >>= 1;
					m8 >>= 1;
					m4 >>= 1;
					m4i >>= 1;
				}
			}

			// filter_selectively_horiz : arêtes horizontales (les « duals » = même
			// résultat que 2 appels adjacents ; count=2 quand 2 bits consécutifs).
			void FilterSelectivelyHoriz(uint8 *s, int32 pitch, uint32 m16, uint32 m8, uint32 m4, uint32 m4i,
										const NkLfThresholds &thr, const uint8 *lfl) {
				int32 count;
				for (uint32 mask = m16 | m8 | m4 | m4i; mask; mask >>= count) {
					count = 1;
					if (mask & 1) {
						const uint8 lvl = *lfl;
						if (m16 & 1) {
							if ((m16 & 3) == 3) {
								LpfHorizontal(s, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 2, 16);
								count = 2;
							} else {
								LpfHorizontal(s, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 2, 8);
							}
						} else if (m8 & 1) {
							if ((m8 & 3) == 3) {
								const uint8 ln = *(lfl + 1);
								LpfHorizontal(s, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 1, 8);
								LpfHorizontal(s + 8, pitch, thr.mblim[ln], thr.lim[ln], thr.hev[ln], 1, 8);
								if ((m4i & 3) == 3) {
									LpfHorizontal(s + 4 * pitch, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 0,
												  8);
									LpfHorizontal(s + 8 + 4 * pitch, pitch, thr.mblim[ln], thr.lim[ln], thr.hev[ln], 0,
												  8);
								} else {
									if (m4i & 1)
										LpfHorizontal(s + 4 * pitch, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl],
													  0, 8);
									else if (m4i & 2)
										LpfHorizontal(s + 8 + 4 * pitch, pitch, thr.mblim[ln], thr.lim[ln], thr.hev[ln],
													  0, 8);
								}
								count = 2;
							} else {
								LpfHorizontal(s, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 1, 8);
								if (m4i & 1)
									LpfHorizontal(s + 4 * pitch, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 0,
												  8);
							}
						} else if (m4 & 1) {
							if ((m4 & 3) == 3) {
								const uint8 ln = *(lfl + 1);
								LpfHorizontal(s, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 0, 8);
								LpfHorizontal(s + 8, pitch, thr.mblim[ln], thr.lim[ln], thr.hev[ln], 0, 8);
								if ((m4i & 3) == 3) {
									LpfHorizontal(s + 4 * pitch, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 0,
												  8);
									LpfHorizontal(s + 8 + 4 * pitch, pitch, thr.mblim[ln], thr.lim[ln], thr.hev[ln], 0,
												  8);
								} else {
									if (m4i & 1)
										LpfHorizontal(s + 4 * pitch, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl],
													  0, 8);
									else if (m4i & 2)
										LpfHorizontal(s + 8 + 4 * pitch, pitch, thr.mblim[ln], thr.lim[ln], thr.hev[ln],
													  0, 8);
								}
								count = 2;
							} else {
								LpfHorizontal(s, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 0, 8);
								if (m4i & 1)
									LpfHorizontal(s + 4 * pitch, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 0,
												  8);
							}
						} else {
							LpfHorizontal(s + 4 * pitch, pitch, thr.mblim[lvl], thr.lim[lvl], thr.hev[lvl], 0, 8);
						}
					}
					s += 8 * count;
					lfl += count;
					m16 >>= count;
					m8 >>= count;
					m4 >>= count;
					m4i >>= count;
				}
			}

			// mode_lf_lut (loopfilter.c) : 0 pour les 10 modes intra + ZEROMV, 1 pour
			// NEARESTMV/NEARMV/NEWMV (modes 10,11,13).
			const uint8 kModeLfLut[14] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1};

			// vp9_filter_block_plane_non420 : masques à la volée par superbloc, un plane.
			// `lvlTable[seg][refFrame][modeLfLut]` : niveau par bloc (constant pour les
			// trames clés puisque refFrame=INTRA_FRAME(0)/mode intra→lut=0 partout).
			void FilterBlockPlane(const NkFrameParseState &st, int32 plane, const uint8 lvlTable[8][4][2],
								  const NkLfThresholds &thr, int32 miRow, int32 miCol) {
				const NkVp9FrameHeader &hdr = *st.hdr;
				const int32 ssx = plane ? hdr.subsamplingX : 0;
				const int32 ssy = plane ? hdr.subsamplingY : 0;
				const int32 rowStep = 1 << ssy;
				const int32 colStep = 1 << ssx;
				const int32 stride = st.planeStride[plane];
				uint8 *const dst0 =
					st.planes[plane] + (usize)((miRow * 8) >> ssy) * (usize)stride + ((miCol * 8) >> ssx);
				uint8 *dst = dst0;
				uint32 mask16[8] = {0}, mask8[8] = {0}, mask4[8] = {0}, mask4i[8] = {0};
				uint8 lfl[64] = {0};

				for (int32 r = 0; r < 8 && miRow + r < st.miRows; r += rowStep) {
					uint32 m16c = 0, m8c = 0, m4c = 0;
					for (int32 c = 0; c < 8 && miCol + c < st.miCols; c += colStep) {
						const NkMiCell &mi = st.mi[(miRow + r) * st.miCols + (miCol + c)];
						const int32 sbType = mi.sbType;
						const bool skipThis = mi.skip != 0 && mi.IsInter();
						const int32 blockEdgeLeft =
							(kVp9Num4x4BlocksWide[sbType] > 1) ? !(c & (kVp9Num8x8BlocksWide[sbType] - 1)) : 1;
						const bool skipThisC = skipThis && !blockEdgeLeft;
						const int32 blockEdgeAbove =
							(kVp9Num4x4BlocksHigh[sbType] > 1) ? !(r & (kVp9Num8x8BlocksHigh[sbType] - 1)) : 1;
						const bool skipThisR = skipThis && !blockEdgeAbove;
						// tx du plane (uv : min avec le max du bloc sous-échantillonné)
						int32 txSize = mi.txSize;
						if (plane) {
							const int32 pbs = kVp9SsSizeLookup[sbType][ssx][ssy];
							txSize = IMin(txSize, (int32)kVp9MaxTxsizeLookup[pbs]);
						}
						const bool skipBorder4x4C = ssx && (miCol + c == st.miCols - 1);
						const bool skipBorder4x4R = ssy && (miRow + r == st.miRows - 1);

						const uint8 level = lvlTable[mi.segId][mi.refFrame[0]][kModeLfLut[mi.mode]];
						lfl[(r << 3) + (c >> ssx)] = level;
						if (!level)
							continue;

						const uint32 bit = 1u << (c >> ssx);
						if (txSize == 3) {
							if (!skipThisC && ((c >> ssx) & 3) == 0) {
								if (!skipBorder4x4C)
									m16c |= bit;
								else
									m8c |= bit;
							}
							if (!skipThisR && ((r >> ssy) & 3) == 0) {
								if (!skipBorder4x4R)
									mask16[r] |= bit;
								else
									mask8[r] |= bit;
							}
						} else if (txSize == 2) {
							if (!skipThisC && ((c >> ssx) & 1) == 0) {
								if (!skipBorder4x4C)
									m16c |= bit;
								else
									m8c |= bit;
							}
							if (!skipThisR && ((r >> ssy) & 1) == 0) {
								if (!skipBorder4x4R)
									mask16[r] |= bit;
								else
									mask8[r] |= bit;
							}
						} else {
							// arêtes 8x8 forcées sur les frontières 32
							if (!skipThisC) {
								if (txSize == 1 || ((c >> ssx) & 3) == 0)
									m8c |= bit;
								else
									m4c |= bit;
							}
							if (!skipThisR) {
								if (txSize == 1 || ((r >> ssy) & 3) == 0)
									mask8[r] |= bit;
								else
									mask4[r] |= bit;
							}
							if (!skipThis && txSize < 1 && !skipBorder4x4C)
								mask4i[r] |= bit;
						}
					}
					// Pas de filtrage sur la toute première colonne de l'image.
					const uint32 borderMask = ~((miCol == 0) ? 1u : 0u);
					FilterSelectivelyVert(dst, stride, m16c & borderMask, m8c & borderMask, m4c & borderMask, mask4i[r],
										  thr, &lfl[r << 3]);
					dst += 8 * stride;
				}

				// Passe horizontale.
				dst = dst0;
				for (int32 r = 0; r < 8 && miRow + r < st.miRows; r += rowStep) {
					const bool skipBorder4x4R = ssy && (miRow + r == st.miRows - 1);
					const uint32 m4ir = skipBorder4x4R ? 0 : mask4i[r];
					uint32 m16r, m8r, m4r;
					if (miRow + r == 0) {
						m16r = m8r = m4r = 0;
					} else {
						m16r = mask16[r];
						m8r = mask8[r];
						m4r = mask4[r];
					}
					FilterSelectivelyHoriz(dst, stride, m16r, m8r, m4r, m4ir, thr, &lfl[r << 3]);
					dst += 8 * stride;
				}
			}

			// vp9_loop_filter_frame_init : niveaux par [segment][ref_frame][mode_lf_lut].
			// Trame clé : seul [s][INTRA_FRAME=0][0] est jamais lu (mode intra → lut=0).
			void BuildLfLevels(const NkVp9FrameHeader &hdr, uint8 lvlTable[8][4][2]) {
				const int32 scale = 1 << (hdr.lfLevel >> 5);
				auto Clamp63 = [](int32 v) {
					// Borne entre 0 et 63.
					return v < 0 ? 0 : (v > 63 ? 63 : v);
				};
				for (int32 s = 0; s < 8; ++s) {
					int32 lvlSeg = hdr.lfLevel;
					if (hdr.segEnabled && hdr.segFeatureEnabled[s][1]) { // ALT_LF
						const int32 data = hdr.segFeatureData[s][1];
						lvlSeg = Clamp63(hdr.segAbsDelta ? data : hdr.lfLevel + data);
					}
					if (!hdr.lfDeltaEnabled) {
						for (int32 r = 0; r < 4; ++r)
							for (int32 m = 0; m < 2; ++m)
								lvlTable[s][r][m] = (uint8)lvlSeg;
						continue;
					}
					lvlTable[s][0][0] = (uint8)Clamp63(lvlSeg + hdr.lfRefDeltas[0] * scale); // INTRA_FRAME
					lvlTable[s][0][1] = lvlTable[s][0][0];
					for (int32 ref = 1; ref < 4; ++ref)
						for (int32 m = 0; m < 2; ++m)
							lvlTable[s][ref][m] =
								(uint8)Clamp63(lvlSeg + hdr.lfRefDeltas[ref] * scale + hdr.lfModeDeltas[m] * scale);
				}
			}

			// vp9_loop_filter_rows : superbloc par superbloc, les 3 planes.
			void LoopFilterFrame(const NkFrameParseState &st) {
				const NkVp9FrameHeader &hdr = *st.hdr;
				if (hdr.lfLevel == 0)
					return;
				NkLfThresholds thr;
				thr.Build(hdr.lfSharpness);
				uint8 lvlTable[8][4][2];
				BuildLfLevels(hdr, lvlTable);
				for (int32 miRow = 0; miRow < st.miRows; miRow += 8)
					for (int32 miCol = 0; miCol < st.miCols; miCol += 8)
						for (int32 plane = 0; plane < 3; ++plane)
							FilterBlockPlane(st, plane, lvlTable, thr, miRow, miCol);
			}

			// read_partition : arbre complet ou lecture partielle aux bords.
			int32 ReadPartition(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 miRow, int32 miCol, bool hasRows,
								bool hasCols, int32 bsl) {
				// dec_partition_plane_context.
				const int32 above = (st.aboveSegCtx[miCol] >> bsl) & 1;
				const int32 left = (st.leftSegCtx[miRow & 7] >> bsl) & 1;
				const int32 ctx = (left * 2 + above) + bsl * 4; // PARTITION_PLOFFSET = 4
				const uint8 *probs = st.isInterFrame ? st.fc->partitionProb[ctx] : kVp9KfPartitionProbs[ctx];
				int32 p;
				if (hasRows && hasCols)
					p = bd.GetTree(kVp9PartitionTree, probs);
				else if (!hasRows && hasCols)
					p = bd.GetBool(probs[1]) ? 3 : 1; // SPLIT : HORZ
				else if (hasRows && !hasCols)
					p = bd.GetBool(probs[2]) ? 3 : 2; // SPLIT : VERT
				else
					p = 3; // SPLIT forcé (aucun bit lu)
				if (st.counts)
					++st.counts->partition[ctx][p];
				return p;
			}

			// decode_partition récursif (n4x4_l2 : 64x64 → 4).
			void DecodePartition(NkVp8BoolDecoder &bd, NkFrameParseState &st, int32 miRow, int32 miCol, int32 bsize,
								 int32 n4x4l2) {
				if (miRow >= st.miRows || miCol >= st.miCols)
					return;
				const int32 n8x8l2 = n4x4l2 - 1;
				const int32 num8x8 = 1 << n8x8l2;
				const int32 hbs = num8x8 >> 1;
				const bool hasRows = (miRow + hbs) < st.miRows;
				const bool hasCols = (miCol + hbs) < st.miCols;
				const int32 partition = ReadPartition(bd, st, miRow, miCol, hasRows, hasCols, n8x8l2);
				const int32 subsize = (int32)kVp9SubsizeLookup[partition][bsize];
				if (hbs == 0) {
					// Bloc 8x8 : les sous-tailles < 8x8 restent UN bloc feuille.
					DecodeLeafBlock(bd, st, miRow, miCol, subsize, 1, 1);
				} else {
					switch (partition) {
						case 0: // NONE
							DecodeLeafBlock(bd, st, miRow, miCol, subsize, n4x4l2, n4x4l2);
							break;
						case 1: // HORZ
							DecodeLeafBlock(bd, st, miRow, miCol, subsize, n4x4l2, n8x8l2);
							if (hasRows)
								DecodeLeafBlock(bd, st, miRow + hbs, miCol, subsize, n4x4l2, n8x8l2);
							break;
						case 2: // VERT
							DecodeLeafBlock(bd, st, miRow, miCol, subsize, n8x8l2, n4x4l2);
							if (hasCols)
								DecodeLeafBlock(bd, st, miRow, miCol + hbs, subsize, n8x8l2, n4x4l2);
							break;
						default: // SPLIT
							DecodePartition(bd, st, miRow, miCol, subsize, n8x8l2);
							DecodePartition(bd, st, miRow, miCol + hbs, subsize, n8x8l2);
							DecodePartition(bd, st, miRow + hbs, miCol, subsize, n8x8l2);
							DecodePartition(bd, st, miRow + hbs, miCol + hbs, subsize, n8x8l2);
							break;
					}
				}
				// dec_update_partition_context (8x8 : toujours ; sinon si pas SPLIT).
				// memset(above+miCol, ., num8x8) / memset(left+(miRow&7), ., num8x8) —
				// above est alloué aligné superbloc (jamais de débordement) ; la
				// récursion aligne miRow sur num8x8 donc (miRow&7)+num8x8 <= 8.
				if (bsize >= kBlock8x8 && (bsize == kBlock8x8 || partition != 3)) {
					for (int32 i = 0; i < num8x8; ++i) {
						st.aboveSegCtx[miCol + i] = kVp9PartitionCtxAbove[subsize];
						st.leftSegCtx[(miRow & 7) + i] = kVp9PartitionCtxLeft[subsize];
					}
				}
			}
