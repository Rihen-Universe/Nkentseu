/**
 * @file NkH264IntraDecoderPredict.inl
 * @brief Décodeur H.264 : bornes, prédiction intra (4x4, 8x8, 16x16, chroma), contexte de décodage, prédiction
 *        pondérée, compensation de mouvement luma et chroma, vecteurs prédits et de saut, résidu chroma et
 *        macroblocs intra I4x4 et I16x16 en CAVLC.
 * @note Morceau de NkH264IntraDecoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			inline int32 Clamp(int32 v, int32 lo, int32 hi) {
				return v < lo ? lo : (v > hi ? hi : v);
			}

			inline uint8 ClampU8(int32 v) {
				return (uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
			}

			// Balayage zig-zag 4x4 (position raster pour chaque indice de scan) — même que l'encodeur.
			const int32 kZigZag[16] = {0, 1, 4, 8, 5, 2, 3, 6, 9, 12, 13, 10, 7, 11, 14, 15};

			// Balayage zig-zag 8x8 (profil High) — position raster (row-major) pour chaque indice de scan.
			const int32 kZigZag8x8[64] = {0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
										  12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
										  35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
										  58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

			inline void LumaBlk(int32 blkIdx, int32 &x4, int32 &y4) {
				const int32 b8 = blkIdx >> 2, b4 = blkIdx & 3;
				x4 = (b8 & 1) * 8 + (b4 & 1) * 4;
				y4 = (b8 >> 1) * 8 + (b4 >> 1) * 4;
			}

			inline int32 PredictNc(int32 nA, int32 nB) {
				if (nA >= 0 && nB >= 0)
					return (nA + nB + 1) >> 1;
				if (nA >= 0)
					return nA;
				if (nB >= 0)
					return nB;
				return 0;
			}

			const int32 kTrAvail[16] = {1, 1, 2, 0, 1, 3, 2, 0, 2, 2, 2, 0, 2, 0, 2, 0};

			const int32 kCbpIntra[48] = {47, 31, 15, 0,	 23, 27, 29, 30, 7,	 11, 13, 14, 39, 43, 45, 46,
										 16, 3,	 5,	 10, 12, 19, 21, 26, 28, 35, 37, 42, 44, 1,	 2,	 4,
										 8,	 17, 18, 20, 24, 6,	 9,	 22, 25, 32, 33, 34, 36, 40, 38, 41};

			const int32 kCbpInter[48] = {0,	 16, 1,	 2,	 4,	 8,	 32, 3,	 5,	 10, 12, 15, 47, 7,	 11, 13,
										 14, 6,	 9,	 31, 35, 37, 42, 44, 33, 34, 36, 40, 39, 43, 45, 46,
										 17, 18, 20, 24, 19, 21, 26, 28, 23, 27, 29, 30, 22, 25, 38, 41};

			// Inverse-zigzag d'un bloc complet (16 coeffs, scan -> raster).
			inline void InvScan16(const int32 scan[16], int32 raster[16]) {
				for (int32 i = 0; i < 16; ++i)
					raster[kZigZag[i]] = scan[i];
			}

			// --- Prédiction Intra_4x4 (§8.3.1.2), 9 modes — copie exacte de l'encodeur ---
			void Predict4x4(int32 mode, const int32 t[8], const int32 l[4], int32 tl, bool avt, bool avl,
							uint8 pred[16]) {
				auto T = [&](int32 i) -> int32 {
					// Voisin du dessus, coin compris.
					return i < 0 ? tl : t[i];
				};
				auto L = [&](int32 j) -> int32 {
					// Voisin de gauche, coin compris.
					return j < 0 ? tl : l[j];
				};
				auto P = [&](int32 y, int32 x, int32 v) {
					// Écrit un pixel prédit, borné.
					pred[y * 4 + x] = ClampU8(v);
				};
				switch (mode) {
					case 0:
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x)
								P(y, x, t[x]);
						break;
					case 1:
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x)
								P(y, x, l[y]);
						break;
					case 2: {
						int32 dc;
						if (avt && avl)
							dc = (t[0] + t[1] + t[2] + t[3] + l[0] + l[1] + l[2] + l[3] + 4) >> 3;
						else if (avt)
							dc = (t[0] + t[1] + t[2] + t[3] + 2) >> 2;
						else if (avl)
							dc = (l[0] + l[1] + l[2] + l[3] + 2) >> 2;
						else
							dc = 128;
						for (int32 i = 0; i < 16; ++i)
							pred[i] = ClampU8(dc);
						break;
					}
					case 3:
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x) {
								const int32 i = x + y;
								P(y, x,
								  (x == 3 && y == 3) ? (t[6] + 3 * t[7] + 2) >> 2
													 : (t[i] + 2 * t[i + 1] + t[i + 2] + 2) >> 2);
							}
						break;
					case 4:
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x) {
								if (x > y)
									P(y, x, (T(x - y - 2) + 2 * T(x - y - 1) + T(x - y) + 2) >> 2);
								else if (x < y)
									P(y, x, (L(y - x - 2) + 2 * L(y - x - 1) + L(y - x) + 2) >> 2);
								else
									P(y, x, (t[0] + 2 * tl + l[0] + 2) >> 2);
							}
						break;
					case 5:
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x) {
								const int32 z = 2 * x - y, h = x - (y >> 1);
								if (z >= 0 && (z & 1) == 0)
									P(y, x, (T(h - 1) + T(h) + 1) >> 1);
								else if (z >= 0)
									P(y, x, (T(h - 2) + 2 * T(h - 1) + T(h) + 2) >> 2);
								else if (z == -1)
									P(y, x, (L(0) + 2 * tl + T(0) + 2) >> 2);
								else
									P(y, x, (L(y - 1) + 2 * L(y - 2) + L(y - 3) + 2) >> 2);
							}
						break;
					case 6:
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x) {
								const int32 z = 2 * y - x, h = y - (x >> 1);
								if (z >= 0 && (z & 1) == 0)
									P(y, x, (L(h - 1) + L(h) + 1) >> 1);
								else if (z >= 0)
									P(y, x, (L(h - 2) + 2 * L(h - 1) + L(h) + 2) >> 2);
								else if (z == -1)
									P(y, x, (L(0) + 2 * tl + T(0) + 2) >> 2);
								else
									P(y, x, (T(x - 1) + 2 * T(x - 2) + T(x - 3) + 2) >> 2);
							}
						break;
					case 7:
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x) {
								const int32 h = x + (y >> 1);
								if ((y & 1) == 0)
									P(y, x, (t[h] + t[h + 1] + 1) >> 1);
								else
									P(y, x, (t[h] + 2 * t[h + 1] + t[h + 2] + 2) >> 2);
							}
						break;
					default:
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x) {
								const int32 z = x + 2 * y, h = y + (x >> 1);
								if (z < 5 && (z & 1) == 0)
									P(y, x, (L(h) + L(h + 1) + 1) >> 1);
								else if (z < 5)
									P(y, x, (L(h) + 2 * L(h + 1) + L(h + 2) + 2) >> 2);
								else if (z == 5)
									P(y, x, (l[2] + 3 * l[3] + 2) >> 2);
								else
									P(y, x, l[3]);
							}
						break;
				}
			}

			// --- Prédiction Intra_16x16 (§8.3.3), 4 modes -> pred[256] ---
			void Predict16x16(int32 mode, const int32 top[16], const int32 left[16], int32 tl, bool avt, bool avl,
							  uint8 pred[256]) {
				if (mode == 0) { // Vertical
					for (int32 y = 0; y < 16; ++y)
						for (int32 x = 0; x < 16; ++x)
							pred[y * 16 + x] = (uint8)top[x];
				} else if (mode == 1) { // Horizontal
					for (int32 y = 0; y < 16; ++y)
						for (int32 x = 0; x < 16; ++x)
							pred[y * 16 + x] = (uint8)left[y];
				} else if (mode == 2) { // DC
					int32 s = 0, dc;
					if (avt && avl) {
						for (int32 i = 0; i < 16; ++i)
							s += top[i] + left[i];
						dc = (s + 16) >> 5;
					} else if (avt) {
						for (int32 i = 0; i < 16; ++i)
							s += top[i];
						dc = (s + 8) >> 4;
					} else if (avl) {
						for (int32 i = 0; i < 16; ++i)
							s += left[i];
						dc = (s + 8) >> 4;
					} else
						dc = 128;
					for (int32 i = 0; i < 256; ++i)
						pred[i] = ClampU8(dc);
				} else { // Plane (top[-1] = tl : pour x=7 -> top[6-7] = top[-1] = tl)
					int32 H = 0, V = 0;
					for (int32 x = 0; x < 8; ++x) {
						const int32 a = top[8 + x];
						const int32 b = (6 - x >= 0) ? top[6 - x] : tl;
						H += (x + 1) * (a - b);
					}
					for (int32 y = 0; y < 8; ++y) {
						const int32 a = left[8 + y];
						const int32 b = (6 - y >= 0) ? left[6 - y] : tl;
						V += (y + 1) * (a - b);
					}
					const int32 a = 16 * (top[15] + left[15]);
					const int32 b = (5 * H + 32) >> 6;
					const int32 c = (5 * V + 32) >> 6;
					for (int32 y = 0; y < 16; ++y)
						for (int32 x = 0; x < 16; ++x)
							pred[y * 16 + x] = ClampU8((a + b * (x - 7) + c * (y - 7) + 16) >> 5);
				}
			}

			// --- Prédiction chroma 8x8 (§8.3.4), 4 modes -> pred[64] ---
			void PredictChroma8x8(int32 mode, const int32 top[8], const int32 left[8], int32 tl, bool avt, bool avl,
								  uint8 pred[64]) {
				if (mode == 1) { // Horizontal
					for (int32 y = 0; y < 8; ++y)
						for (int32 x = 0; x < 8; ++x)
							pred[y * 8 + x] = (uint8)left[y];
					return;
				}
				if (mode == 2) { // Vertical
					for (int32 y = 0; y < 8; ++y)
						for (int32 x = 0; x < 8; ++x)
							pred[y * 8 + x] = (uint8)top[x];
					return;
				}
				if (mode == 3) { // Plane
					int32 H = 0, V = 0;
					for (int32 x = 0; x < 4; ++x) {
						const int32 a = top[4 + x];
						const int32 b = (2 - x >= 0) ? top[2 - x] : tl;
						H += (x + 1) * (a - b);
					}
					for (int32 y = 0; y < 4; ++y) {
						const int32 a = left[4 + y];
						const int32 b = (2 - y >= 0) ? left[2 - y] : tl;
						V += (y + 1) * (a - b);
					}
					const int32 a = 16 * (top[7] + left[7]);
					const int32 b = (17 * H + 16) >> 5;
					const int32 c = (17 * V + 16) >> 5;
					for (int32 y = 0; y < 8; ++y)
						for (int32 x = 0; x < 8; ++x)
							pred[y * 8 + x] = ClampU8((a + b * (x - 3) + c * (y - 3) + 16) >> 5);
					return;
				}
				// mode 0 : DC par quadrant (4x4) — même formule que l'encodeur.
				const int32 sTL = top[0] + top[1] + top[2] + top[3], sTR = top[4] + top[5] + top[6] + top[7];
				const int32 sLT = left[0] + left[1] + left[2] + left[3], sLB = left[4] + left[5] + left[6] + left[7];
				int32 q[4];
				q[0] = (avt && avl) ? (sTL + sLT + 4) >> 3 : avt ? (sTL + 2) >> 2 : avl ? (sLT + 2) >> 2 : 128;
				q[1] = avt ? (sTR + 2) >> 2 : avl ? (sLT + 2) >> 2 : 128;
				q[2] = avl ? (sLB + 2) >> 2 : avt ? (sTL + 2) >> 2 : 128;
				q[3] = (avt && avl) ? (sTR + sLB + 4) >> 3 : avt ? (sTR + 2) >> 2 : avl ? (sLB + 2) >> 2 : 128;
				for (int32 y = 0; y < 8; ++y)
					for (int32 x = 0; x < 8; ++x)
						pred[y * 8 + x] = ClampU8(q[(x < 4 ? 0 : 1) + (y < 4 ? 0 : 2)]);
			}

			// --- Prediction Intra_8x8 (8.3.2), 9 modes + filtrage des references (8.3.2.2.1) ---
			// Entree : top[16] (p[0..15][-1]), tl (coin), left[8]. avtr = top-right dispo (top[8..15]).
			void Predict8x8(int32 mode, const int32 top0[16], int32 tlIn, const int32 left0[8], bool avt, bool avl,
							bool avtr, uint8 pred[64]) {
				// Filtrage low-pass des references (8.3.2.2.1). Si top-right absent, on etend top[7].
				int32 tp[16], lf[8], tl;
				int32 rawT[16];
				for (int32 x = 0; x < 16; ++x)
					rawT[x] = (x < 8) ? top0[x] : (avtr ? top0[x] : top0[7]);
				// Coin filtre.
				if (avt && avl)
					tl = (rawT[0] + 2 * tlIn + left0[0] + 2) >> 2;
				else if (avt)
					tl = (3 * tlIn + rawT[0] + 2) >> 2;
				else if (avl)
					tl = (3 * tlIn + left0[0] + 2) >> 2;
				else
					tl = tlIn;
				// Top filtre.
				if (avt) {
					tp[0] = avl ? ((tlIn + 2 * rawT[0] + rawT[1] + 2) >> 2) : ((3 * rawT[0] + rawT[1] + 2) >> 2);
					for (int32 x = 1; x < 15; ++x)
						tp[x] = (rawT[x - 1] + 2 * rawT[x] + rawT[x + 1] + 2) >> 2;
					tp[15] = (rawT[14] + 3 * rawT[15] + 2) >> 2;
				}
				// Left filtre.
				if (avl) {
					lf[0] = avt ? ((tlIn + 2 * left0[0] + left0[1] + 2) >> 2) : ((3 * left0[0] + left0[1] + 2) >> 2);
					for (int32 y = 1; y < 7; ++y)
						lf[y] = (left0[y - 1] + 2 * left0[y] + left0[y + 1] + 2) >> 2;
					lf[7] = (left0[6] + 3 * left0[7] + 2) >> 2;
				}
				auto TP = [&](int32 i) -> int32 {
					// Voisin du dessus, coin compris.
					return i < 0 ? tl : tp[i];
				};
				auto LF = [&](int32 j) -> int32 {
					// Voisin de gauche, coin compris.
					return j < 0 ? tl : lf[j];
				};
				auto P = [&](int32 y, int32 x, int32 v) {
					// Écrit un pixel prédit, borné.
					pred[y * 8 + x] = ClampU8(v);
				};
				switch (mode) {
					case 0: // Vertical
						for (int32 y = 0; y < 8; ++y)
							for (int32 x = 0; x < 8; ++x)
								P(y, x, tp[x]);
						break;
					case 1: // Horizontal
						for (int32 y = 0; y < 8; ++y)
							for (int32 x = 0; x < 8; ++x)
								P(y, x, lf[y]);
						break;
					case 2: { // DC
						int32 dc;
						if (avt && avl) {
							int32 s = 0;
							for (int32 k = 0; k < 8; ++k)
								s += tp[k] + lf[k];
							dc = (s + 8) >> 4;
						} else if (avt) {
							int32 s = 0;
							for (int32 k = 0; k < 8; ++k)
								s += tp[k];
							dc = (s + 4) >> 3;
						} else if (avl) {
							int32 s = 0;
							for (int32 k = 0; k < 8; ++k)
								s += lf[k];
							dc = (s + 4) >> 3;
						} else
							dc = 128;
						for (int32 i = 0; i < 64; ++i)
							pred[i] = ClampU8(dc);
						break;
					}
					case 3: // Diagonal Down-Left
						for (int32 y = 0; y < 8; ++y)
							for (int32 x = 0; x < 8; ++x) {
								const int32 i = x + y;
								P(y, x,
								  (x == 7 && y == 7) ? (tp[14] + 3 * tp[15] + 2) >> 2
													 : (tp[i] + 2 * tp[i + 1] + tp[i + 2] + 2) >> 2);
							}
						break;
					case 4: // Diagonal Down-Right
						for (int32 y = 0; y < 8; ++y)
							for (int32 x = 0; x < 8; ++x) {
								if (x > y)
									P(y, x, (TP(x - y - 2) + 2 * TP(x - y - 1) + TP(x - y) + 2) >> 2);
								else if (x < y)
									P(y, x, (LF(y - x - 2) + 2 * LF(y - x - 1) + LF(y - x) + 2) >> 2);
								else
									P(y, x, (tp[0] + 2 * tl + lf[0] + 2) >> 2);
							}
						break;
					case 5: // Vertical-Right
						for (int32 y = 0; y < 8; ++y)
							for (int32 x = 0; x < 8; ++x) {
								const int32 z = 2 * x - y, h = x - (y >> 1);
								if (z >= 0 && (z & 1) == 0)
									P(y, x, (TP(h - 1) + TP(h) + 1) >> 1);
								else if (z >= 0)
									P(y, x, (TP(h - 2) + 2 * TP(h - 1) + TP(h) + 2) >> 2);
								else if (z == -1)
									P(y, x, (lf[0] + 2 * tl + tp[0] + 2) >> 2);
								else
									P(y, x, (LF(y - 2 * x - 1) + 2 * LF(y - 2 * x - 2) + LF(y - 2 * x - 3) + 2) >> 2);
							}
						break;
					case 6: // Horizontal-Down
						for (int32 y = 0; y < 8; ++y)
							for (int32 x = 0; x < 8; ++x) {
								const int32 z = 2 * y - x, h = y - (x >> 1);
								if (z >= 0 && (z & 1) == 0)
									P(y, x, (LF(h - 1) + LF(h) + 1) >> 1);
								else if (z >= 0)
									P(y, x, (LF(h - 2) + 2 * LF(h - 1) + LF(h) + 2) >> 2);
								else if (z == -1)
									P(y, x, (lf[0] + 2 * tl + tp[0] + 2) >> 2);
								else
									P(y, x, (TP(x - 2 * y - 1) + 2 * TP(x - 2 * y - 2) + TP(x - 2 * y - 3) + 2) >> 2);
							}
						break;
					case 7: // Vertical-Left
						for (int32 y = 0; y < 8; ++y)
							for (int32 x = 0; x < 8; ++x) {
								const int32 h = x + (y >> 1);
								if ((y & 1) == 0)
									P(y, x, (tp[h] + tp[h + 1] + 1) >> 1);
								else
									P(y, x, (tp[h] + 2 * tp[h + 1] + tp[h + 2] + 2) >> 2);
							}
						break;
					default: // 8 Horizontal-Up
						for (int32 y = 0; y < 8; ++y)
							for (int32 x = 0; x < 8; ++x) {
								const int32 z = x + 2 * y, h = y + (x >> 1);
								if (z < 13 && (z & 1) == 0)
									P(y, x, (LF(h) + LF(h + 1) + 1) >> 1);
								else if (z < 13)
									P(y, x, (LF(h) + 2 * LF(h + 1) + LF(h + 2) + 2) >> 2);
								else if (z == 13)
									P(y, x, (lf[6] + 3 * lf[7] + 2) >> 2);
								else
									P(y, x, lf[7]);
							}
						break;
				}
			}

			// Contexte de décodage d'une image (plans + grilles de voisinage).
			// UNE liste de references (RefPicList0 ou RefPicList1) : les plans, les poids explicites
			// associes a chaque index, et l'etat de mouvement decode CONTRE cette liste.
			// Les P n'utilisent que L[0] ; les B utilisent les deux et moyennent les deux predictions.
			struct NkRefList {
					const uint8 *y[16] = {nullptr};
					const uint8 *cb[16] = {nullptr};
					const uint8 *cr[16] = {nullptr};
					int32 numRefs = 0;		// taille de la liste
					int32 numRefActive = 1; // num_ref_idx_lX_active (PPS default / override slice)
					int32 poc[16] = {0};	// POC de chaque entree (poids IMPLICITES des B)
					// Grilles PAR BLOC 4x4. ref4 : -2 non decode, -1 intra/non utilise, >=0 = index dans
					// cette liste. mvd4 : |mvd| borne a 70 (CABAC, ctxIdxInc de mvd §9.3.3.1.1.7).
					int32 *mvx4 = nullptr, *mvy4 = nullptr, *ref4 = nullptr;
					int32 *mvdx4 = nullptr, *mvdy4 = nullptr;
					// Poids EXPLICITES (§8.4.2.3) par index de reference. Neutres par defaut.
					int32 lumaWeight[16], lumaOffset[16];
					int32 chromaWeight[16][2], chromaOffset[16][2];

					NkRefList() {
						for (int32 i = 0; i < 16; ++i) {
							lumaWeight[i] = 1;
							lumaOffset[i] = 0;
							for (int32 j = 0; j < 2; ++j) {
								chromaWeight[i][j] = 1;
								chromaOffset[i][j] = 0;
							}
						}
					}
			};

			struct NkDecCtx {
					uint8 *Y = nullptr, *Cb = nullptr, *Cr = nullptr;
					int32 lumaW = 0, lumaH = 0, chromaW = 0, chromaH = 0;
					int32 mbW = 0, mbH = 0;
					int32 nzW = 0, cnzW = 0;
					int32 *lumaNz = nullptr, *chromaNz0 = nullptr, *chromaNz1 = nullptr, *i4mode = nullptr;
					int32 qp = 26;
					int32 chromaQpOffset = 0;
					int32 transform8x8Mode = 0; // PPS transform_8x8_mode_flag (profil High)
					int32 directInference = 1;	// SPS direct_8x8_inference_flag (condition transform 8x8 B)
					// Scaling matrices EFFECTIVES (PPS prioritaire, sinon SPS), en raster ; nullptr = plates.
					// 4x4 : [0]=IntraY [1]=IntraCb [2]=IntraCr [3]=InterY [4]=InterCb [5]=InterCr.
					const nk_uint8 *wsl4[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
					const nk_uint8 *wsl8[2] = {nullptr, nullptr}; // 8x8 : [0]=IntraY [1]=InterY

					int32 W00(int32 i) const {
						return wsl4[i] ? (int32)wsl4[i][0] : 16; // weightScale(0,0) pour les DC
					}

					int32 qpprimeBypass = 0; // SPS qpprime_y_zero_transform_bypass_flag

					// Transform bypass §8.5.15 : lossless quand le flag SPS est armé ET QP du MB == 0.
					bool TsBypass() const {
						return qpprimeBypass != 0 && qp == 0;
					}

					// Par MB : 1 si 16x16 ou intra (sauvegarde dans la frame pour le Direct spatial des
					// B ULTERIEURES, qui liront cette image comme co-localisee).
					uint8 *mb16x16OrIntra = nullptr;
					// Par MB : 1 si le MB utilise la transformée 8x8 (profil High). Le déblocage luma NE
					// filtre PAS les arêtes internes 4x4 d'un MB 8x8 (seulement les bords à 8 échantillons).
					uint8 *transform8x8Mb = nullptr;
					// B-slices : 1 si le bloc 4x4 appartient a une partition Direct. Le contexte de
					// ref_idx (§9.3.3.1.1.6) EXCLUT un voisin Direct meme si sa reference est > 0.
					int32 *direct4 = nullptr;
					// Image CO-LOCALISEE (= RefPicList1[0]) : son champ de mouvement + ses formes.
					// Le Direct spatial (§8.4.1.2.2) y teste si le bloc est "immobile".
					const int32 *colL0x = nullptr, *colL0y = nullptr, *colL0Ref = nullptr;
					const int32 *colL1x = nullptr, *colL1y = nullptr, *colL1Ref = nullptr;
					const uint8 *col16x16OrIntra = nullptr;
					// L[0] = RefPicList0 (P et B), L[1] = RefPicList1 (B seulement).
					NkRefList L[2];
					// Ponderation EXPLICITE : active + denominateurs (communs aux deux listes).
					// ⚠️ Ne s'applique JAMAIS a une partition bi-predite : la bi-prediction combine les
					// DEUX poids en une seule formule (§8.4.2.3.2), elle ne pondere pas chaque cote.
					int32 weightedPred = 0;
					int32 lumaLog2Denom = 0, chromaLog2Denom = 0;
					// Ponderation IMPLICITE des B (weighted_bipred_idc == 2, le DEFAUT de x264) : les
					// poids se derivent des distances POC, aucune table n'est transmise. implicitW0
					// = poids de L0 pour le couple (refIdx L0, refIdx L1) ; w1 = 64 - w0 ; denom = 5.
					// ⚠️ N'affecte QUE les partitions bi-predites (une partition mono-liste reste brute).
					int32 biPredMode = 0; // 0 = aucune ponderation, 1 = explicite, 2 = implicite
					int32 implicitW0[16][16];
					// (10/12/2026) TRANCHES MULTIPLES. Un voisin n'est disponible (§6.4.8) que
					// s'il est dans l'image ET dans la tranche courante : l'encodeur maison coupe chaque image
					// en tranches de rangées (une par coeur), et un voisin d'une autre tranche lu comme
					// disponible décale tout (prédiction intra, nC, MV). mbSlice[mb] = numéro de la tranche
					// qui a décodé le MB, -1 s'il ne l'est pas encore ; nullptr = « dans l'image » suffit
					// (chemin CABAC, qui ne décode encore que la première tranche).
					int32 *mbSlice = nullptr;
					int32 curSlice = 0;

					bool MbAvailable(int32 mx, int32 my) const {
						if (mx < 0 || my < 0 || mx >= mbW || my >= mbH)
							return false;
						return !mbSlice || mbSlice[my * mbW + mx] == curSlice;
					}
			};

			// (10/12/2026) nC d'un bloc 4x4 luma (§9.2.1) en coordonnées de blocs (bx, by) du MB (mbX, mbY) :
			// un voisin hors de l'image OU d'une autre tranche est absent (-1). Un seul site pour I4x4,
			// I16x16 (DC et AC) et l'inter P, qui le calculaient chacun avec « bx > 0 ».
			inline int32 NcLuma(const NkDecCtx &c, int32 mbX, int32 mbY, int32 bx, int32 by) {
				const bool dA = (bx > mbX * 4) || c.MbAvailable(mbX - 1, mbY);
				const bool dB = (by > mbY * 4) || c.MbAvailable(mbX, mbY - 1);
				return PredictNc(dA ? c.lumaNz[by * c.nzW + (bx - 1)] : -1, dB ? c.lumaNz[(by - 1) * c.nzW + bx] : -1);
			}

			// §8.4.2.3.2 : applique la ponderation explicite a un echantillon predit.
			//   logWD >= 1 : Clip1(((pred * w + 2^(logWD-1)) >> logWD) + o)
			//   logWD == 0 : Clip1(pred * w + o)
			int32 ApplyWeight(int32 pred, int32 w, int32 o, int32 logWD) {
				const int32 v = (logWD >= 1) ? (((pred * w + (1 << (logWD - 1))) >> logWD) + o) : (pred * w + o);
				return v < 0 ? 0 : (v > 255 ? 255 : v);
			}

			// Sature a un int8 (av_clip_int8 de la reference) : les distances POC des poids implicites.
			int32 ClampI8(int32 v) {
				return v < -128 ? -128 : (v > 127 ? 127 : v);
			}

			// §8.4.2.3.2 (cas bi-predit) : combine les predictions L0 et L1 en UNE formule.
			//   logWD >= 1 : Clip1(((p0*w0 + p1*w1 + 2^logWD) >> (logWD+1)) + ((o0+o1+1) >> 1))
			//   logWD == 0 : Clip1(((p0*w0 + p1*w1 + 1) >> 1) + ((o0+o1+1) >> 1))
			int32 ApplyBiWeight(int32 p0, int32 p1, int32 w0, int32 w1, int32 o0, int32 o1, int32 logWD) {
				const int32 s = p0 * w0 + p1 * w1;
				const int32 v =
					((logWD >= 1) ? ((s + (1 << logWD)) >> (logWD + 1)) : ((s + 1) >> 1)) + ((o0 + o1 + 1) >> 1);
				return v < 0 ? 0 : (v > 255 ? 255 : v);
			}

			// Cœur MC luma quart-pel (§8.4.2.2.1). CLAMP=true : accès bornés (bloc au bord de l'image) ;
			// CLAMP=false : chemin rapide intérieur (l'appelant a prouvé que tout le support 6-tap est
			// dans l'image), l'écrêtage devient un no-op → éliminé à la compilation. Arithmétique
			// STRICTEMENT identique dans les deux cas (bit-exact).
			template <bool CLAMP>
			static void McLumaImpl(const uint8 *ref, int32 W, int32 H, int32 bx, int32 by, int32 fx, int32 fy, int32 w,
								   int32 h, int32 ox, int32 oy, uint8 predY[256], bool doWeight, int32 lw, int32 lo,
								   int32 logWD) {
				auto R = [&](int32 x, int32 y) -> int32 {
					if (CLAMP) {
						x = x < 0 ? 0 : (x >= W ? W - 1 : x);
						y = y < 0 ? 0 : (y >= H ? H - 1 : y);
					}
					return ref[(usize)y * W + x];
				};
				auto Hor = [&](int32 x, int32 y) -> int32 {
					return R(x - 2, y) - 5 * R(x - 1, y) + 20 * R(x, y) + 20 * R(x + 1, y) - 5 * R(x + 2, y) +
						   R(x + 3, y);
				};
				auto Ver = [&](int32 x, int32 y) -> int32 {
					return R(x, y - 2) - 5 * R(x, y - 1) + 20 * R(x, y) + 20 * R(x, y + 1) - 5 * R(x, y + 2) +
						   R(x, y + 3);
				};
				int32 horBuf[21 * 16];
				int32 rowLo = 0;
				if (fx != 0) {
					rowLo = -2;
					const int32 rowHi = h + 2;
					for (int32 r = rowLo; r <= rowHi; ++r)
						for (int32 xx = 0; xx < w; ++xx)
							horBuf[(r - rowLo) * w + xx] = Hor(bx + xx, by + r);
				}
				auto HorC = [&](int32 x, int32 y) -> int32 {
					// Valeur déjà filtrée à l'horizontale.
					return horBuf[(y - by - rowLo) * w + (x - bx)];
				};
				auto Bh = [&](int32 x, int32 y) -> int32 {
					// Demi-pixel horizontal.
					return ClampU8((HorC(x, y) + 16) >> 5);
				};
				auto Hh = [&](int32 x, int32 y) -> int32 {
					// Demi-pixel vertical.
					return ClampU8((Ver(x, y) + 16) >> 5);
				};
				auto Jj = [&](int32 x, int32 y) -> int32 {
					const int32 j1 = HorC(x, y - 2) - 5 * HorC(x, y - 1) + 20 * HorC(x, y) + 20 * HorC(x, y + 1) -
									 5 * HorC(x, y + 2) + HorC(x, y + 3);
					return ClampU8((j1 + 512) >> 10);
				};
				// La sélection de position quart-pel est INVARIANTE sur tout le rectangle : on la hisse
				// hors de la boucle par pixel (un seul cas par appel, boucles serrées vectorisables).
				const int32 pos = fy * 4 + fx;
				for (int32 y = 0; y < h; ++y) {
					uint8 *out = &predY[(oy + y) * 16 + ox];
					const int32 iy = by + y;
					for (int32 x = 0; x < w; ++x) {
						const int32 ix = bx + x;
						int32 v;
						switch (pos) {
							case 0:
								v = R(ix, iy);
								break;
							case 1:
								v = (R(ix, iy) + Bh(ix, iy) + 1) >> 1;
								break;
							case 2:
								v = Bh(ix, iy);
								break;
							case 3:
								v = (Bh(ix, iy) + R(ix + 1, iy) + 1) >> 1;
								break;
							case 4:
								v = (R(ix, iy) + Hh(ix, iy) + 1) >> 1;
								break;
							case 5:
								v = (Bh(ix, iy) + Hh(ix, iy) + 1) >> 1;
								break;
							case 6:
								v = (Bh(ix, iy) + Jj(ix, iy) + 1) >> 1;
								break;
							case 7:
								v = (Bh(ix, iy) + Hh(ix + 1, iy) + 1) >> 1;
								break;
							case 8:
								v = Hh(ix, iy);
								break;
							case 9:
								v = (Hh(ix, iy) + Jj(ix, iy) + 1) >> 1;
								break;
							case 10:
								v = Jj(ix, iy);
								break;
							case 11:
								v = (Jj(ix, iy) + Hh(ix + 1, iy) + 1) >> 1;
								break;
							case 12:
								v = (Hh(ix, iy) + R(ix, iy + 1) + 1) >> 1;
								break;
							case 13:
								v = (Hh(ix, iy) + Bh(ix, iy + 1) + 1) >> 1;
								break;
							case 14:
								v = (Jj(ix, iy) + Bh(ix, iy + 1) + 1) >> 1;
								break;
							default:
								v = (Hh(ix + 1, iy) + Bh(ix, iy + 1) + 1) >> 1;
								break;
						}
						if (doWeight)
							v = ApplyWeight(v, lw, lo, logWD);
						out[x] = (uint8)v;
					}
				}
			}

			// MC luma quart-pel (§8.4.2.2.1) d'un rectangle w×h -> écrit dans predY[16*16] à (ox,oy).
			void McLumaRect(const NkDecCtx &c, const NkRefList &L, int32 dx, int32 dy, int32 ox, int32 oy, int32 w, int32 h,
							int32 mvx, int32 mvy, uint8 predY[256], int32 refIdx = 0, bool applyWeight = true) {
				const int32 W = c.lumaW, H = c.lumaH;
				if (refIdx < 0)
					refIdx = 0;
				if (refIdx >= L.numRefs)
					refIdx = L.numRefs > 0 ? L.numRefs - 1 : 0;
				const uint8 *ref = L.y[refIdx];
				const int32 fx = mvx & 3, fy = mvy & 3;
				const int32 bx = dx + (mvx >> 2), by = dy + (mvy >> 2);
				const bool doWeight = c.weightedPred && applyWeight;
				const int32 lw = L.lumaWeight[refIdx], lo = L.lumaOffset[refIdx], logWD = c.lumaLog2Denom;
				// Support du filtre 6-tap : x ∈ [bx-2, bx+w+2], y ∈ [by-2, by+h+2]. S'il est
				// entièrement dans l'image, l'écrêtage est inutile → chemin rapide sans clamp.
				const bool inside = (bx >= 2 && by >= 2 && bx + w + 2 < W && by + h + 2 < H);
				if (inside)
					McLumaImpl<false>(ref, W, H, bx, by, fx, fy, w, h, ox, oy, predY, doWeight, lw, lo, logWD);
				else
					McLumaImpl<true>(ref, W, H, bx, by, fx, fy, w, h, ox, oy, predY, doWeight, lw, lo, logWD);
			}

			// Cœur MC chroma bilinéaire (§8.4.2.2.2). CLAMP=false : chemin rapide intérieur.
			// Les 4 poids bilinéaires sont invariants sur le rectangle → hissés hors des boucles.
			template <bool CLAMP>
			static void McChromaImpl(const uint8 *ref, int32 W, int32 H, int32 bx0, int32 by0, int32 w00, int32 w10,
									 int32 w01, int32 w11, int32 cw, int32 ch, int32 ox, int32 oy, uint8 cPred[64],
									 bool doWeight, int32 cwgt, int32 coff, int32 logWD) {
#if NKH264_HAS_SSE2
				// Chemin SIMD : intérieur (pas de clamp), sans pondération, largeur 8 (cas dominant :
				// bloc chroma 8×8). Les produits w·octet tiennent dans 16 bits (Σw=64, octet≤255 →
				// Σ≤16320+32<32768) : arithmétique STRICTEMENT identique au scalaire (bit-exact).
				if (!CLAMP && !doWeight && cw == 8 && ox == 0) {
					const __m128i vw00 = _mm_set1_epi16((short)w00), vw10 = _mm_set1_epi16((short)w10);
					const __m128i vw01 = _mm_set1_epi16((short)w01), vw11 = _mm_set1_epi16((short)w11);
					const __m128i v32 = _mm_set1_epi16(32), z = _mm_setzero_si128();
					for (int32 y = 0; y < ch; ++y) {
						const uint8 *r0 = &ref[(usize)(by0 + y) * W + bx0];
						const uint8 *r1 = r0 + W;
						__m128i a = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)r0), z);
						__m128i b = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(r0 + 1)), z);
						__m128i cc = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)r1), z);
						__m128i d = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(r1 + 1)), z);
						__m128i acc = _mm_add_epi16(_mm_mullo_epi16(a, vw00), _mm_mullo_epi16(b, vw10));
						acc = _mm_add_epi16(acc, _mm_mullo_epi16(cc, vw01));
						acc = _mm_add_epi16(acc, _mm_mullo_epi16(d, vw11));
						acc = _mm_srli_epi16(_mm_add_epi16(acc, v32), 6);
						_mm_storel_epi64((__m128i *)&cPred[(oy + y) * 8], _mm_packus_epi16(acc, acc));
					}
					return;
				}
#endif
				auto C = [&](int32 x, int32 y) -> int32 {
					if (CLAMP) {
						x = x < 0 ? 0 : (x >= W ? W - 1 : x);
						y = y < 0 ? 0 : (y >= H ? H - 1 : y);
					}
					return ref[(usize)y * W + x];
				};
				for (int32 y = 0; y < ch; ++y) {
					uint8 *out = &cPred[(oy + y) * 8 + ox];
					const int32 ry = by0 + y;
					for (int32 x = 0; x < cw; ++x) {
						const int32 rx = bx0 + x;
						const int32 A = C(rx, ry), Bb = C(rx + 1, ry), Cc = C(rx, ry + 1), D = C(rx + 1, ry + 1);
						int32 v = (w00 * A + w10 * Bb + w01 * Cc + w11 * D + 32) >> 6;
						if (doWeight)
							v = ApplyWeight(v, cwgt, coff, logWD);
						out[x] = (uint8)v;
					}
				}
			}

			// MC chroma 1/8-pel bilinéaire (§8.4.2.2.2) d'un rectangle cw×ch -> cPred[64] à (ox,oy).
			void McChromaRect(const NkDecCtx &c, const NkRefList &L, int32 comp, int32 dx, int32 dy, int32 ox, int32 oy,
							  int32 cw, int32 ch, int32 mvx, int32 mvy, uint8 cPred[64], int32 refIdx = 0,
							  bool applyWeight = true) {
				if (refIdx < 0)
					refIdx = 0;
				if (refIdx >= L.numRefs)
					refIdx = L.numRefs > 0 ? L.numRefs - 1 : 0;
				const uint8 *ref = (comp == 0) ? L.cb[refIdx] : L.cr[refIdx];
				const int32 W = c.chromaW, H = c.chromaH;
				const int32 fx = mvx & 7, fy = mvy & 7, oxx = mvx >> 3, oyy = mvy >> 3;
				const int32 bx0 = dx + oxx, by0 = dy + oyy;
				const int32 w00 = (8 - fx) * (8 - fy), w10 = fx * (8 - fy), w01 = (8 - fx) * fy, w11 = fx * fy;
				const bool doWeight = c.weightedPred && applyWeight;
				const int32 cwgt = L.chromaWeight[refIdx][comp], coff = L.chromaOffset[refIdx][comp];
				const int32 logWD = c.chromaLog2Denom;
				// Support bilinéaire : x ∈ [bx0, bx0+cw], y ∈ [by0, by0+ch]. Intérieur → sans clamp.
				const bool inside = (bx0 >= 0 && by0 >= 0 && bx0 + cw < W && by0 + ch < H);
				if (inside)
					McChromaImpl<false>(ref, W, H, bx0, by0, w00, w10, w01, w11, cw, ch, ox, oy, cPred, doWeight, cwgt,
										coff, logWD);
				else
					McChromaImpl<true>(ref, W, H, bx0, by0, w00, w10, w01, w11, cw, ch, ox, oy, cPred, doWeight, cwgt,
									   coff, logWD);
			}

			// Voisin 4x4 pour la prédiction de MV : dispo + ref (-1 = intra/hors) + MV.
			void GetMv4(const NkDecCtx &c, const NkRefList &L, int32 x4, int32 y4, bool &avail, int32 &ref, int32 &mx,
						int32 &my) {
				const int32 w4 = c.mbW * 4, h4 = c.mbH * 4;
				// (10/12/2026) ... ou d'une AUTRE tranche (MbAvailable) : sa MV ne prédit rien (§6.4.11.7).
				if (x4 < 0 || y4 < 0 || x4 >= w4 || y4 >= h4 || L.ref4[y4 * c.nzW + x4] == -2 ||
					!c.MbAvailable(x4 >> 2, y4 >> 2)) {
					avail = false;
					ref = -1;
					mx = my = 0;
					return;
				}
				avail = true;
				ref = L.ref4[y4 * c.nzW + x4];
				// Voisin INTRA (ref==-1) : sa MV vaut 0 pour la prediction (H.264 §8.4.1.3.2),
				// PAS la valeur périmée de mvx4/mvy4 (StoreMv4 n'est appelé que pour l'inter).
				if (ref < 0) {
					mx = my = 0;
				} else {
					mx = L.mvx4[y4 * c.nzW + x4];
					my = L.mvy4[y4 * c.nzW + x4];
				}
			}

			// Stocke la MV + l'index de référence d'une partition (grille 4x4). ref4 = refIdx (>=0 inter).
			void StoreMv4(const NkDecCtx &c, const NkRefList &L, int32 bx, int32 by, int32 pw, int32 ph, int32 mvx,
						  int32 mvy, int32 refIdx) {
				for (int32 y = by; y < by + ph; ++y)
					for (int32 x = bx; x < bx + pw; ++x) {
						L.mvx4[y * c.nzW + x] = mvx;
						L.mvy4[y * c.nzW + x] = mvy;
						L.ref4[y * c.nzW + x] = refIdx;
					}
			}

			// Stocke SEULEMENT l'index de reference d'une partition (CABAC : la reference remplit la grille
			// ref des la lecture du ref_idx, AVANT les mvd, car les partitions se voisinent entre elles
			// pour le ctxIdxInc du ref_idx suivant).
			void StoreRef4(const NkDecCtx &c, const NkRefList &L, int32 bx, int32 by, int32 pw, int32 ph, int32 refIdx) {
				for (int32 y = by; y < by + ph; ++y)
					for (int32 x = bx; x < bx + pw; ++x)
						L.ref4[y * c.nzW + x] = refIdx;
			}

			int32 Med3(int32 a, int32 b, int32 cc) {
				const int32 mn = a < b ? (a < cc ? a : cc) : (b < cc ? b : cc);
				const int32 mx = a > b ? (a > cc ? a : cc) : (b > cc ? b : cc);
				return a + b + cc - mn - mx;
			}

			// Prédiction de MV d'une partition (§8.4.1.3). (bx,by) = coin 4x4, pw/ph = taille 4x4,
			// mbType (1=16x8, 2=8x16 -> cas directionnels), part = index. refIdx=0 (baseline ref=1).
			void PredMvPart(const NkDecCtx &c, const NkRefList &L, int32 bx, int32 by, int32 pw, int32 mbType, int32 part,
							int32 refIdx, int32 &pmx, int32 &pmy) {
				bool avA, avB, avC;
				int32 rA, rB, rC, ax, ay, bxx, byy, cx, cy;
				GetMv4(c, L, bx - 1, by, avA, rA, ax, ay);
				GetMv4(c, L, bx, by - 1, avB, rB, bxx, byy);
				GetMv4(c, L, bx + pw, by - 1, avC, rC, cx, cy);
				if (!avC)
					GetMv4(c, L, bx - 1, by - 1, avC, rC, cx, cy); // repli D
				if (mbType == 1) {								   // P_16x8
					if (part == 0 && avB && rB == refIdx) {
						pmx = bxx;
						pmy = byy;
						return;
					}
					if (part == 1 && avA && rA == refIdx) {
						pmx = ax;
						pmy = ay;
						return;
					}
				} else if (mbType == 2) { // P_8x16
					if (part == 0 && avA && rA == refIdx) {
						pmx = ax;
						pmy = ay;
						return;
					}
					if (part == 1 && avC && rC == refIdx) {
						pmx = cx;
						pmy = cy;
						return;
					}
				}
				if (!avB && !avC && avA) { // B et C indispo, A dispo -> B=C=A
					avB = avC = true;
					rB = rC = rA;
					bxx = cx = ax;
					byy = cy = ay;
				}
				const int32 eqA = (avA && rA == refIdx) ? 1 : 0;
				const int32 eqB = (avB && rB == refIdx) ? 1 : 0;
				const int32 eqC = (avC && rC == refIdx) ? 1 : 0;
				if (eqA + eqB + eqC == 1) {
					if (eqA) {
						pmx = ax;
						pmy = ay;
					} else if (eqB) {
						pmx = bxx;
						pmy = byy;
					} else {
						pmx = cx;
						pmy = cy;
					}
					return;
				}
				pmx = Med3(ax, bxx, cx);
				pmy = Med3(ay, byy, cy);
			}

			// P_Skip (§8.4.1.1) : MV nul si A/B manque ou est inter à MV nulle ; sinon médian 16x16.
			void SkipMv(const NkDecCtx &c, int32 mbX, int32 mbY, int32 &smx, int32 &smy) {
				const NkRefList &L = c.L[0]; // P_Skip : toujours la reference 0 de la liste 0
				const int32 bx = mbX * 4, by = mbY * 4;
				bool avA, avB;
				int32 rA, rB, ax, ay, bxx, byy;
				GetMv4(c, L, bx - 1, by, avA, rA, ax, ay);
				GetMv4(c, L, bx, by - 1, avB, rB, bxx, byy);
				if (!avA || !avB || (rA == 0 && ax == 0 && ay == 0) || (rB == 0 && bxx == 0 && byy == 0)) {
					smx = smy = 0;
					return;
				}
				PredMvPart(c, L, bx, by, 4, 0, 0, 0, smx, smy); // P_Skip -> référence 0
			}

			// De-emulation locale (00 00 03 -> 00 00).
			void Deemul(const uint8 *src, usize n, NkVector<nk_uint8> &out) {
				out.Clear();
				for (usize i = 0; i < n; ++i) {
					if (i + 2 < n && src[i] == 0 && src[i + 1] == 0 && src[i + 2] == 3) {
						out.PushBack(0);
						out.PushBack(0);
						i += 2;
					} else
						out.PushBack(src[i]);
				}
			}

			// Décode et reconstruit le résidu chroma (DC + AC) pour une prédiction cPred donnée (intra OU inter).
			// `intra` sélectionne la scaling list chroma (1/2 = intra Cb/Cr, 4/5 = inter Cb/Cr).
			void DecodeChromaResidual(NkDecCtx &c, NkH264BitReader &br, int32 mbX, int32 mbY, int32 cbpChroma,
									  const uint8 cPred[2][64], bool intra) {
				const int32 qpC = NkH264Transform::ChromaQp(Clamp(c.qp + c.chromaQpOffset, 0, 51));
				const int32 cpx = mbX * 8, cpy = mbY * 8;
				const int32 wCb = intra ? 1 : 4, wCr = intra ? 2 : 5;

				// DC chroma (4 coeffs raster 2x2 par composante) si cbp&3.
				int32 cDcRec[2][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
				if (cbpChroma & 3) {
					for (int32 comp = 0; comp < 2; ++comp) {
						int32 dcLvl[4];
						NkH264Cavlc::DecodeResidual(br, dcLvl, 4, -1);
						int32 gdc[4];
						NkH264Transform::Hadamard2x2(dcLvl, gdc);
						NkH264Transform::DequantChromaDC(gdc, cDcRec[comp], qpC, c.W00(comp == 0 ? wCb : wCr));
					}
				}

				// AC chroma + reconstruction.
				const int32 cbx0 = mbX * 2, cby0 = mbY * 2;
				for (int32 comp = 0; comp < 2; ++comp) {
					int32 *cnz = (comp == 0) ? c.chromaNz0 : c.chromaNz1;
					uint8 *rec = (comp == 0) ? c.Cb : c.Cr;
					for (int32 blk = 0; blk < 4; ++blk) {
						const int32 bx4 = (blk & 1) * 4, by4 = (blk >> 1) * 4;
						const int32 bx = cbx0 + (blk & 1), by = cby0 + (blk >> 1);
						int32 acRaster[16] = {0};
						int32 tc = 0;
						if (cbpChroma & 2) {
							// (10/12/2026) Voisin dans le MB (blk impair / du bas) : toujours là ; sinon le MB
							// voisin doit être dans l'image ET la tranche (avant : « bx > 0 »).
							const bool dA = (blk & 1) || c.MbAvailable(mbX - 1, mbY);
							const bool dB = (blk >> 1) || c.MbAvailable(mbX, mbY - 1);
							const int32 nA = dA ? cnz[by * c.cnzW + (bx - 1)] : -1;
							const int32 nB = dB ? cnz[(by - 1) * c.cnzW + bx] : -1;
							const int32 nC = PredictNc(nA, nB);
							int32 acScan[15];
							tc = NkH264Cavlc::DecodeResidual(br, acScan, 15, nC);
							for (int32 k = 1; k < 16; ++k)
								acRaster[kZigZag[k]] = acScan[k - 1];
						}
						cnz[by * c.cnzW + bx] = tc;

						int32 deq[16];
						NkH264Transform::Dequant4x4(acRaster, deq, qpC, c.wsl4[comp == 0 ? wCb : wCr]);
						if (!(cbpChroma & 2))
							for (int32 k = 1; k < 16; ++k)
								deq[k] = 0;
						deq[0] = (cbpChroma & 3) ? cDcRec[comp][blk] : 0;
						int32 resRec[16];
						NkH264Transform::Inverse4x4(deq, resRec);
						for (int32 r = 0; r < 4; ++r)
							for (int32 col = 0; col < 4; ++col) {
								const int32 p = cPred[comp][(by4 + r) * 8 + (bx4 + col)];
								rec[(usize)(cpy + by4 + r) * c.chromaW + cpx + bx4 + col] =
									ClampU8(p + resRec[r * 4 + col]);
							}
					}
				}
			}

			// Chroma INTRA : calcule la prédiction (4 modes) puis décode le résidu.
			void DecodeChroma(NkDecCtx &c, NkH264BitReader &br, int32 mbX, int32 mbY, int32 chromaMode, int32 cbpChroma) {
				const int32 cpx = mbX * 8, cpy = mbY * 8;
				// (10/12/2026) Dans l'image ET dans la tranche (avant : mbY > 0, mbX > 0 ; identique tant
				// que mbSlice est nul, ce qui est le cas du CABAC).
				const bool avt = c.MbAvailable(mbX, mbY - 1), avl = c.MbAvailable(mbX - 1, mbY);
				uint8 cPred[2][64];
				for (int32 comp = 0; comp < 2; ++comp) {
					const uint8 *rec = (comp == 0) ? c.Cb : c.Cr;
					int32 ct[8], cl[8], tl = 128;
					for (int32 i = 0; i < 8; ++i) {
						ct[i] = avt ? rec[(usize)(cpy - 1) * c.chromaW + cpx + i] : 0;
						cl[i] = avl ? rec[(usize)(cpy + i) * c.chromaW + cpx - 1] : 0;
					}
					if (avt && avl)
						tl = rec[(usize)(cpy - 1) * c.chromaW + cpx - 1];
					else if (avt)
						tl = ct[0];
					else if (avl)
						tl = cl[0];
					PredictChroma8x8(chromaMode, ct, cl, tl, avt, avl, cPred[comp]);
				}
				DecodeChromaResidual(c, br, mbX, mbY, cbpChroma, cPred, true);
			}

			// --- Macrobloc I_4x4 ---
			bool DecodeMbI4x4(NkDecCtx &c, NkH264BitReader &br, int32 mbX, int32 mbY) {
				const int32 px = mbX * 16, py = mbY * 16;
				// (10/12/2026) Voisins dans l'image ET dans la tranche (avant : mbY > 0, mbX > 0...).
				const bool availTop = c.MbAvailable(mbX, mbY - 1), availLeft = c.MbAvailable(mbX - 1, mbY);
				const bool availTrMb = c.MbAvailable(mbX + 1, mbY - 1);
				const bool availTlMb = c.MbAvailable(mbX - 1, mbY - 1);

				// mb_pred : 16 modes intra4x4.
				int32 mode4[16];
				for (int32 blk = 0; blk < 16; ++blk) {
					int32 x4, y4;
					LumaBlk(blk, x4, y4);
					const int32 bx = mbX * 4 + x4 / 4, by = mbY * 4 + y4 / 4;
					int32 predMode;
					// dcPredModePredictedFlag (§8.3.1.1) : bloc A ou B absent (hors image ou autre tranche).
					if (!((x4 > 0) || availLeft) || !((y4 > 0) || availTop))
						predMode = 2;
					else {
						const int32 a = c.i4mode[by * c.nzW + (bx - 1)];
						const int32 b = c.i4mode[(by - 1) * c.nzW + bx];
						predMode = a < b ? a : b;
					}
					const uint32 prevFlag = br.U1();
					int32 mode;
					if (prevFlag)
						mode = predMode;
					else {
						const int32 rem = (int32)br.U(3);
						mode = (rem < predMode) ? rem : rem + 1;
					}
					mode4[blk] = mode;
					c.i4mode[by * c.nzW + bx] = mode;
				}

				const int32 chromaMode = (int32)br.UE();
				const int32 codeNum = (int32)br.UE();
				if (codeNum >= 48)
					return false;
				const int32 cbp = kCbpIntra[codeNum];
				const int32 lumaCbp = cbp & 15, cbpChroma = cbp >> 4;
				if (cbp > 0)
					c.qp = (c.qp + br.SE() + 52) % 52;

				// Reconstruction bloc par bloc (prédiction en cascade sur les pixels déjà reconstruits).
				for (int32 blk = 0; blk < 16; ++blk) {
					int32 x4, y4;
					LumaBlk(blk, x4, y4);
					const int32 X = px + x4, Y = py + y4;
					const bool avt = (y4 > 0) || availTop;
					const bool avl = (x4 > 0) || availLeft;
					// (10/12/2026) Le coin du bloc 0 est dans le MB en haut à gauche : il peut manquer alors
					// que le haut et la gauche sont là (tranche qui commence au MB du dessus). Ailleurs,
					// avt && avl reste exact (le coin est dans le MB de gauche, du haut, ou le MB courant).
					const bool avtl = (x4 == 0 && y4 == 0) ? availTlMb : (avt && avl);
					bool avtr;
					switch (kTrAvail[blk]) {
						case 2:
							avtr = true;
							break;
						case 1:
							avtr = availTop;
							break;
						case 3:
							avtr = availTrMb;
							break;
						default:
							avtr = false;
							break;
					}
					int32 t[8], l[4], tl;
					for (int32 i = 0; i < 4; ++i)
						t[i] = avt ? c.Y[(usize)(Y - 1) * c.lumaW + X + i] : 0;
					for (int32 i = 0; i < 4; ++i)
						t[4 + i] = (avt && avtr) ? c.Y[(usize)(Y - 1) * c.lumaW + X + 4 + i] : t[3];
					for (int32 j = 0; j < 4; ++j)
						l[j] = avl ? c.Y[(usize)(Y + j) * c.lumaW + X - 1] : 0;
					tl = avtl ? c.Y[(usize)(Y - 1) * c.lumaW + X - 1] : 0;

					uint8 pred[16];
					Predict4x4(mode4[blk], t, l, tl, avt, avl, pred);

					const int32 bx = mbX * 4 + x4 / 4, by = mbY * 4 + y4 / 4;
					int32 raster[16] = {0};
					int32 tc = 0;
					if (lumaCbp & (1 << (blk >> 2))) {
						const int32 nC = NcLuma(c, mbX, mbY, bx, by); // (10/12/2026) tranche comprise
						int32 scan[16];
						tc = NkH264Cavlc::DecodeResidual(br, scan, 16, nC);
						InvScan16(scan, raster);
					}
					c.lumaNz[by * c.nzW + bx] = tc;

					int32 deq[16], resRec[16];
					NkH264Transform::Dequant4x4(raster, deq, c.qp, c.wsl4[0]);
					NkH264Transform::Inverse4x4(deq, resRec);
					for (int32 r = 0; r < 4; ++r)
						for (int32 col = 0; col < 4; ++col)
							c.Y[(usize)(Y + r) * c.lumaW + X + col] = ClampU8(pred[r * 4 + col] + resRec[r * 4 + col]);
				}

				DecodeChroma(c, br, mbX, mbY, chromaMode, cbpChroma);
				return true;
			}

			// --- Macrobloc I_16x16 ---
			bool DecodeMbI16x16(NkDecCtx &c, NkH264BitReader &br, int32 mbX, int32 mbY, int32 mbType) {
				const int32 px = mbX * 16, py = mbY * 16;
				const int32 predMode = (mbType - 1) % 4;
				const int32 cbpChroma = ((mbType - 1) / 4) % 3;
				const int32 cbpLuma = ((mbType - 1) >= 12) ? 15 : 0;
				// (10/12/2026) Dans l'image ET dans la tranche (avant : mbY > 0, mbX > 0).
				const bool availTop = c.MbAvailable(mbX, mbY - 1), availLeft = c.MbAvailable(mbX - 1, mbY);

				// Prédiction 16x16.
				int32 top[16], left[16], tl = 128;
				for (int32 i = 0; i < 16; ++i) {
					top[i] = availTop ? c.Y[(usize)(py - 1) * c.lumaW + px + i] : 0;
					left[i] = availLeft ? c.Y[(usize)(py + i) * c.lumaW + px - 1] : 0;
				}
				if (availTop && availLeft && c.MbAvailable(mbX - 1, mbY - 1)) // le coin : MB en haut à gauche
					tl = c.Y[(usize)(py - 1) * c.lumaW + px - 1];
				uint8 pred[256];
				Predict16x16(predMode, top, left, tl, availTop, availLeft, pred);

				const int32 chromaMode = (int32)br.UE();
				c.qp = (c.qp + br.SE() + 52) % 52; // mb_qp_delta (toujours présent en I_16x16)

				const int32 bx0 = mbX * 4, by0 = mbY * 4;

				// DC luma (16 coeffs) -> Hadamard inverse -> dequant DC.
				int32 dcRec[16] = {0};
				{
					const int32 nC = NcLuma(c, mbX, mbY, bx0, by0); // (10/12/2026) = availLeft / availTop
					int32 dcScan[16], dcLvl[16];
					NkH264Cavlc::DecodeResidual(br, dcScan, 16, nC);
					InvScan16(dcScan, dcLvl);
					int32 gDc[16];
					NkH264Transform::HadamardInverse4x4(dcLvl, gDc);
					NkH264Transform::DequantDC(gDc, dcRec, 16, c.qp, c.W00(0));
				}

				// AC luma + reconstruction.
				for (int32 blk = 0; blk < 16; ++blk) {
					int32 x4, y4;
					LumaBlk(blk, x4, y4);
					const int32 bx = bx0 + x4 / 4, by = by0 + y4 / 4;
					int32 acRaster[16] = {0};
					int32 tc = 0;
					if (cbpLuma) {
						const int32 nC = NcLuma(c, mbX, mbY, bx, by); // (10/12/2026) tranche comprise
						int32 acScan[15];
						tc = NkH264Cavlc::DecodeResidual(br, acScan, 15, nC);
						for (int32 k = 1; k < 16; ++k)
							acRaster[kZigZag[k]] = acScan[k - 1];
					}
					c.lumaNz[by * c.nzW + bx] = tc;

					int32 deq[16];
					NkH264Transform::Dequant4x4(acRaster, deq, c.qp, c.wsl4[0]);
					if (!cbpLuma)
						for (int32 k = 1; k < 16; ++k)
							deq[k] = 0;
					deq[0] = dcRec[(y4 / 4) * 4 + (x4 / 4)];
					int32 resRec[16];
					NkH264Transform::Inverse4x4(deq, resRec);
					for (int32 r = 0; r < 4; ++r)
						for (int32 col = 0; col < 4; ++col)
							c.Y[(usize)(py + y4 + r) * c.lumaW + px + x4 + col] =
								ClampU8(pred[(y4 + r) * 16 + (x4 + col)] + resRec[r * 4 + col]);
				}

				// Le mode intra4x4 des voisins = DC(2) pour un MB I_16x16.
				for (int32 by = by0; by < by0 + 4; ++by)
					for (int32 bx = bx0; bx < bx0 + 4; ++bx)
						c.i4mode[by * c.nzW + bx] = 2;

				DecodeChroma(c, br, mbX, mbY, chromaMode, cbpChroma);
				return true;
			}
