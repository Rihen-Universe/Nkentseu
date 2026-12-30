/**
 * @file NkHevcCtuIntraFilters.inl
 * @brief NkCtuParser du décodeur HEVC : disponibilité des échantillons, prédiction intra (§8.4.4.2),
 *        reconstruction du résidu, PCM, force des bords et filtre de déblocage (§8.7.2), SAO (§8.7.3).
 * @note Morceau de NkHevcCtu.cpp (découpé le 30/12/2026), inclus à sa place DANS la structure NkCtuParser
 *       (fonctions membres, espace de noms anonyme de nkentseu::media) ; il ne se compile pas seul et ne
 *       s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

					// ---- Prédiction intra (§8.4.4.2) ----------------------------------
					bool SampleAvailLuma(int32 x, int32 y) const {
						if (x < 0 || y < 0 || x >= picW || y >= picH)
							return false;
						if (tilesOn && TileIdAtLuma(x, y) != curTileId)
							return false; // §6.4.1 : jamais de prédiction à travers une tuile
						return lumaRecon[(usize)((y >> 2) * minPuWidth + (x >> 2))] != 0;
					}

					bool SampleAvailChroma(int32 x, int32 y) const {
						const int32 cw = picW >> 1, ch = picH >> 1;
						if (x < 0 || y < 0 || x >= cw || y >= ch)
							return false;
						if (tilesOn && TileIdAtLuma(x << 1, y << 1) != curTileId)
							return false; // coordonnées chroma 4:2:0 -> luma
						return chromaRecon[(usize)((y >> 2) * ((cw + 3) >> 2) + (x >> 2))] != 0;
					}

					void PredictIntra(int32 cIdx, int32 x0, int32 y0, int32 log2Size, int32 mode) {
						const int32 n = 1 << log2Size;
						nk_uint16 *plane;
						int32 stride, w, h;
						if (cIdx == 0) {
							plane = frame->y.Data();
							stride = frame->lumaW;
							w = picW;
							h = picH;
						} else {
							plane = (cIdx == 1) ? frame->cb.Data() : frame->cr.Data();
							stride = frame->chromaW;
							w = picW >> 1;
							h = picH >> 1;
						}
						// Référence : left[-1..2n-1], top[-1..2n-1] (offset +1 dans les buffers).
						int32 leftBuf[2 * 32 + 1], topBuf[2 * 32 + 1];
						bool leftAv[2 * 32 + 1], topAv[2 * 32 + 1];
						int32 *left = leftBuf + 1, *top = topBuf + 1;
						bool *lAv = leftAv + 1, *tAv = topAv + 1;
						const int32 half = 1 << (bitDepth - 1);
						auto avail = [&](int32 px, int32 py) {
							return (cIdx == 0) ? SampleAvailLuma(px, py) : SampleAvailChroma(px, py);
						};
						for (int32 i = -1; i < 2 * n; ++i) {
							const int32 py = y0 + i;
							lAv[i] = avail(x0 - 1, py);
							left[i] = lAv[i] ? (int32)plane[py * stride + (x0 - 1)] : 0;
						}
						for (int32 i = 0; i < 2 * n; ++i) {
							const int32 px = x0 + i;
							tAv[i] = avail(px, y0 - 1);
							top[i] = tAv[i] ? (int32)plane[(y0 - 1) * stride + px] : 0;
						}
						tAv[-1] = lAv[-1];
						top[-1] = left[-1];
						// Substitution (§8.4.4.2.2) : ordre de scan bas-gauche -> coin -> droite.
						bool any = false;
						for (int32 i = -1; i < 2 * n && !any; ++i)
							any = lAv[i];
						for (int32 i = 0; i < 2 * n && !any; ++i)
							any = tAv[i];
						if (!any) {
							for (int32 i = -1; i < 2 * n; ++i) {
								left[i] = half;
								top[i] = half;
							}
						} else {
							// premier échantillon du scan : left[2n-1] ; s'il manque, prendre le
							// premier disponible dans l'ordre du scan.
							if (!lAv[2 * n - 1]) {
								int32 v = half;
								bool found = false;
								for (int32 i = 2 * n - 2; i >= -1 && !found; --i)
									if (lAv[i]) {
										v = left[i];
										found = true;
									}
								for (int32 i = 0; i < 2 * n && !found; ++i)
									if (tAv[i]) {
										v = top[i];
										found = true;
									}
								left[2 * n - 1] = v;
								lAv[2 * n - 1] = true;
							}
							for (int32 i = 2 * n - 2; i >= -1; --i)
								if (!lAv[i]) {
									left[i] = left[i + 1];
									lAv[i] = true;
								}
							top[-1] = left[-1];
							tAv[-1] = true;
							for (int32 i = 0; i < 2 * n; ++i)
								if (!tAv[i]) {
									top[i] = top[i - 1];
									tAv[i] = true;
								}
						}
						// Lissage (§8.4.4.2.3) — luma seulement en 4:2:0.
						int32 fLeft[2 * 32 + 1], fTop[2 * 32 + 1];
						int32 *lf = fLeft + 1, *tf = fTop + 1;
						if (cIdx == 0 && mode != 1 && n != 4) {
							static const int32 kThresh[3] = {7, 1, 0};
							const int32 minDist = Min32(Abs32(mode - 26), Abs32(mode - 10));
							if (minDist > kThresh[log2Size - 3]) {
								const int32 bilinThr = 1 << (bitDepth - 5);
								if (sps->strongIntraSmoothingEnabled && log2Size == 5 &&
									Abs32(top[-1] + top[63] - 2 * top[31]) < bilinThr &&
									Abs32(left[-1] + left[63] - 2 * left[31]) < bilinThr) {
									// Lissage fort bilinéaire (§8.4.4.2.3).
									lf[-1] = left[-1];
									tf[-1] = top[-1];
									for (int32 i = 0; i < 63; ++i) {
										tf[i] = ((63 - i) * top[-1] + (i + 1) * top[63] + 32) >> 6;
										lf[i] = ((63 - i) * left[-1] + (i + 1) * left[63] + 32) >> 6;
									}
									tf[63] = top[63];
									lf[63] = left[63];
								} else {
									lf[-1] = (left[0] + 2 * left[-1] + top[0] + 2) >> 2;
									tf[-1] = lf[-1];
									for (int32 i = 0; i < 2 * n - 1; ++i) {
										lf[i] = (left[i + 1] + 2 * left[i] + left[i - 1] + 2) >> 2;
										tf[i] = (top[i + 1] + 2 * top[i] + top[i - 1] + 2) >> 2;
									}
									lf[2 * n - 1] = left[2 * n - 1];
									tf[2 * n - 1] = top[2 * n - 1];
								}
								left = lf;
								top = tf;
							}
						}
						nk_uint16 *dst = plane + y0 * stride + x0;
						if (mode == 0) { // Planar (§8.4.4.2.4)
							for (int32 y = 0; y < n; ++y)
								for (int32 x = 0; x < n; ++x)
									dst[y * stride + x] = (nk_uint16)(((n - 1 - x) * left[y] + (x + 1) * top[n] +
																	   (n - 1 - y) * top[x] + (y + 1) * left[n] + n) >>
																	  (log2Size + 1));
						} else if (mode == 1) { // DC (§8.4.4.2.5)
							int32 dc = n;
							for (int32 i = 0; i < n; ++i)
								dc += left[i] + top[i];
							dc >>= (log2Size + 1);
							for (int32 y = 0; y < n; ++y)
								for (int32 x = 0; x < n; ++x)
									dst[y * stride + x] = (nk_uint16)dc;
							if (cIdx == 0 && n < 32) {
								dst[0] = (nk_uint16)((left[0] + 2 * dc + top[0] + 2) >> 2);
								for (int32 x = 1; x < n; ++x)
									dst[x] = (nk_uint16)((top[x] + 3 * dc + 2) >> 2);
								for (int32 y = 1; y < n; ++y)
									dst[y * stride] = (nk_uint16)((left[y] + 3 * dc + 2) >> 2);
							}
						} else { // Angulaire (§8.4.4.2.6) — port direct de la référence.
							static const int32 kAngle[33] = {32, 26,  21,  17,	13,	 9,	  5,   2,	0,	 -2,  -5,
															 -9, -13, -17, -21, -26, -32, -26, -21, -17, -13, -9,
															 -5, -2,  0,   2,	5,	 9,	  13,  17,	21,	 26,  32};
							static const int32 kInvAngle[15] = {-4096, -1638, -910, -630, -482, -390,  -315, -256,
																-315,  -390,  -482, -630, -910, -1638, -4096};
							const int32 angle = kAngle[mode - 2];
							int32 refArr[3 * 32 + 4];
							int32 *refTmp = refArr + n + 1;
							const int32 lastIdx = (n * angle) >> 5;
							if (mode >= 18) {
								const int32 *ref = top - 1;
								if (angle < 0 && lastIdx < -1) {
									for (int32 x = 0; x <= n; ++x)
										refTmp[x] = top[x - 1];
									for (int32 x = lastIdx; x <= -1; ++x)
										refTmp[x] = left[-1 + ((x * kInvAngle[mode - 11] + 128) >> 8)];
									ref = refTmp;
								}
								for (int32 y = 0; y < n; ++y) {
									const int32 idx = ((y + 1) * angle) >> 5;
									const int32 fact = ((y + 1) * angle) & 31;
									for (int32 x = 0; x < n; ++x)
										dst[y * stride + x] = fact ? (nk_uint16)(((32 - fact) * ref[x + idx + 1] +
																				  fact * ref[x + idx + 2] + 16) >>
																				 5)
																   : (nk_uint16)ref[x + idx + 1];
								}
								if (mode == 26 && cIdx == 0 && n < 32)
									for (int32 y = 0; y < n; ++y)
										dst[y * stride] =
											(nk_uint16)Clip3i(0, maxVal, top[0] + ((left[y] - left[-1]) >> 1));
							} else {
								const int32 *ref = left - 1;
								if (angle < 0 && lastIdx < -1) {
									for (int32 x = 0; x <= n; ++x)
										refTmp[x] = left[x - 1];
									for (int32 x = lastIdx; x <= -1; ++x)
										refTmp[x] = top[-1 + ((x * kInvAngle[mode - 11] + 128) >> 8)];
									ref = refTmp;
								}
								for (int32 x = 0; x < n; ++x) {
									const int32 idx = ((x + 1) * angle) >> 5;
									const int32 fact = ((x + 1) * angle) & 31;
									for (int32 y = 0; y < n; ++y)
										dst[y * stride + x] = fact ? (nk_uint16)(((32 - fact) * ref[y + idx + 1] +
																				  fact * ref[y + idx + 2] + 16) >>
																				 5)
																   : (nk_uint16)ref[y + idx + 1];
								}
								if (mode == 10 && cIdx == 0 && n < 32)
									for (int32 x = 0; x < n; ++x)
										dst[x] = (nk_uint16)Clip3i(0, maxVal, left[0] + ((top[x] - top[-1]) >> 1));
							}
						}
					}

					// Déquant + transformée inverse + addition dans le plan.
					void ReconstructResidual(int32 cIdx, int32 x0, int32 y0, int32 log2Size, bool transformSkip) {
						const int32 n = 1 << log2Size;
						const int32 qpY = CurrentQpY();
						const int32 qp = (cIdx == 0) ? qpY + qpBdOffsetY : ChromaQp(qpY, cIdx);
						const int32 bd = (cIdx == 0) ? bitDepth : sps->bitDepthChroma;
						const int32 bdShift = bd + log2Size - 5;
						const nk_int64 scale = (nk_int64)kLevelScale[qp % 6] << (qp / 6);
						int32 d[32 * 32];
						if (cuTransquantBypass) {
							for (int32 i = 0; i < n * n; ++i)
								d[i] = coeffBuf[i];
						} else {
							const nk_int64 add = (nk_int64)1 << (bdShift - 1);
							for (int32 i = 0; i < n * n; ++i)
								d[i] = ClipInt16((int32)(((nk_int64)coeffBuf[i] * scale * 16 + add) >> bdShift));
						}
						int32 res[32 * 32];
						if (cuTransquantBypass) {
							for (int32 i = 0; i < n * n; ++i)
								res[i] = d[i];
						} else if (transformSkip) {
							// §8.6.4.2 : pas de transformée — mise à l'échelle directe.
							const int32 s = 15 - bd - log2Size;
							for (int32 i = 0; i < n * n; ++i)
								res[i] = (s > 0) ? ((d[i] << 7) + (1 << (s + 6))) >> (s + 7)
												 : (d[i] << 7) >> 7; // s==0 pour bd=13+ seulement
							// NB : équivalent à ffmpeg (dequant shift 15-bd-log2 après <<7).
							if (s > 0)
								for (int32 i = 0; i < n * n; ++i)
									res[i] = Clip3i(-32768, 32767, res[i]);
						} else {
							// DST 4x4 (§8.6.4.2) : luma 4x4 des CU INTRA uniquement — un TU
							// luma 4x4 INTER se transforme en DCT (x265 n'émet jamais de TU
							// inter 4x4, le bug restait invisible ; exercé par les flux HM).
							const bool dst4 = (cIdx == 0 && log2Size == 2 && cuIsIntra);
							InverseTransform(d, res, n, bd, dst4);
						}
						nk_uint16 *plane;
						int32 stride;
						if (cIdx == 0) {
							plane = frame->y.Data();
							stride = frame->lumaW;
						} else {
							plane = (cIdx == 1) ? frame->cb.Data() : frame->cr.Data();
							stride = frame->chromaW;
						}
						const int32 mv = (cIdx == 0) ? maxVal : (1 << sps->bitDepthChroma) - 1;
						for (int32 y = 0; y < n; ++y)
							for (int32 x = 0; x < n; ++x) {
								nk_uint16 &px = plane[(y0 + y) * stride + (x0 + x)];
								px = (nk_uint16)Clip3i(0, mv, (int32)px + res[y * n + x]);
							}
					}

					// ---- I_PCM (§7.3.8.5 pcm_sample + §8.4.4.1) -----------------------
					// Le bin pcm_flag (terminate) a laissé notre moteur bit-à-bit EXACTEMENT
					// après le flush arithmétique (cf. I_PCM H.264 validé) : on aligne à
					// l'octet (pcm_alignment_zero_bit), on lit les échantillons bruts
					// (pcmBitDepth bits, MSB-first), on reconstruit sample<<(bd-pcmBd), puis on
					// RÉ-INITIALISE CABAC à l'octet suivant (les contextes SURVIVENT, §9.3.1).
					void DecodePcm(int32 x0, int32 y0, int32 log2CbSize) {
						const int32 nY = 1 << log2CbSize;
						const int32 subW = (sps->chromaFormatIdc == 1 || sps->chromaFormatIdc == 2) ? 1 : 0;
						const int32 subH = (sps->chromaFormatIdc == 1) ? 1 : 0;
						const int32 nCx = nY >> subW, nCy = nY >> subH;
						const int32 bdY = bitDepth, bdC = sps->bitDepthChroma;
						const int32 pbY = sps->pcmBitDepthLuma, pbC = sps->pcmBitDepthChroma;
						usize pos = eng.bytePos;
						if (eng.bitPos != 0)
							++pos; // pcm_alignment_zero_bit(s) -> octet suivant
						const uint8 *bas = eng.data;
						const usize sz = eng.size;
						usize bit = pos * 8; // curseur de bit ABSOLU dans le RBSP dé-émulé
						auto readBits = [&](int32 nb) -> int32 {
							int32 v = 0;
							for (int32 k = 0; k < nb; ++k) {
								const usize by = bit >> 3;
								const int32 shb = 7 - (int32)(bit & 7);
								const int32 b = (by < sz) ? ((bas[by] >> shb) & 1) : 0;
								v = (v << 1) | b;
								++bit;
							}
							return v;
						};
						// Luma (nY×nY).
						for (int32 y = 0; y < nY; ++y)
							for (int32 x = 0; x < nY; ++x) {
								const int32 s = readBits(pbY);
								if (frame)
									frame->y[(usize)((y0 + y) * frame->lumaW + (x0 + x))] =
										(nk_uint16)(s << (bdY - pbY));
							}
						// Chroma Cb puis Cr (si ChromaArrayType != 0).
						if (sps->chromaFormatIdc != 0 && !sps->separateColourPlane) {
							const int32 cx0 = x0 >> subW, cy0 = y0 >> subH;
							for (int32 pl = 0; pl < 2; ++pl) {
								nk_uint16 *dst = frame ? ((pl == 0) ? frame->cb.Data() : frame->cr.Data()) : nullptr;
								const int32 stride = frame ? frame->chromaW : 0;
								for (int32 y = 0; y < nCy; ++y)
									for (int32 x = 0; x < nCx; ++x) {
										const int32 s = readBits(pbC);
										if (frame)
											dst[(usize)((cy0 + y) * stride + (cx0 + x))] =
												(nk_uint16)(s << (bdC - pbC));
									}
							}
						}
						// Ré-init CABAC à l'octet suivant la dernière donnée PCM.
						const usize endByte = (bit + 7) >> 3; // = pos + ceil(totalBits/8)
						eng.InitEngine(eng.data, eng.size, endByte);
						if (frame) {
							MarkLumaRecon(x0, y0, nY);
							if (sps->chromaFormatIdc != 0 && !sps->separateColourPlane)
								MarkChromaRecon(x0 >> subW, y0 >> subH, nCx);
						}
					}

					// Marque cbf_luma=1 sur tous les min-TU 4×4 d'un TU luma (§8.7.2.4,
					// consommé par la dérivation de BS ci-dessous — condition bs=1).
					void MarkCbfLuma(int32 x0, int32 y0, int32 n) {
						for (int32 j = 0; j < n; j += 4)
							for (int32 i = 0; i < n; i += 4) {
								const int32 x4 = (x0 + i) >> 2, y4 = (y0 + j) >> 2;
								if (x4 < w4L && y4 < (picH >> 2))
									cbfLuma4[(usize)(y4 * w4L + x4)] = 1;
							}
					}

					void MarkLumaRecon(int32 x0, int32 y0, int32 n) {
						for (int32 j = 0; j < n; j += 4)
							for (int32 i = 0; i < n; i += 4) {
								const int32 px = (x0 + i) >> 2, py = (y0 + j) >> 2;
								if (px < minPuWidth && py < minPuHeight)
									lumaRecon[(usize)(py * minPuWidth + px)] = 1;
							}
					}

					void MarkChromaRecon(int32 x0, int32 y0, int32 n) {
						const int32 cw4 = ((picW >> 1) + 3) >> 2;
						const int32 ch4 = ((picH >> 1) + 3) >> 2;
						for (int32 j = 0; j < n; j += 4)
							for (int32 i = 0; i < n; i += 4) {
								const int32 px = (x0 + i) >> 2, py = (y0 + j) >> 2;
								if (px < cw4 && py < ch4)
									chromaRecon[(usize)(py * cw4 + px)] = 1;
							}
					}

					// ---- Boundary Strength §8.7.2.4 (transcription ffmpeg boundary_strength
					// + ff_hevc_deblocking_boundary_strengths) ---------------------------
					struct MvField; // défini plus bas (champ de MV par bloc 4×4)

					// POC de l'image référencée par la liste `li` d'un MvField (via les
					// listes résolues de CETTE slice — voisin et courant partagent les mêmes
					// listes en mono-slice, cf. ffmpeg neigh_refPicList == cur refPicList).
					// Valeur distincte "impossible" si l'index est hors-liste (sécurité).
					int32 RefPoc(const MvField &f, int32 li) const {
						const NkHevcFrame *const *refs = (li == 0) ? refsL0 : refsL1;
						const int32 num = (li == 0) ? numRefsL0 : numRefsL1;
						const int32 ri = f.refIdx[li];
						if (ri >= 0 && ri < num && refs && refs[ri])
							return refs[ri]->poc;
						return 0x40000000; // POC impossible -> "références différentes"
					}

					// boundary_strength(curr, neigh) — les DEUX côtés sont INTER (le cas
					// intra bs=2 et le cas cbf bs=1 sont traités par l'appelant). Compare les
					// POC POINTÉS (pas les refIdx) : bit-exact même si un POC est dupliqué
					// dans la liste. mv en 1/4-pel : seuil de différence = 4 (=1 pixel luma).
					int32 BoundaryStrengthMv(const MvField &curr, const MvField &neigh) const {
						if (curr.predFlag == 3 && neigh.predFlag == 3) {
							const int32 cP0 = RefPoc(curr, 0), cP1 = RefPoc(curr, 1);
							const int32 nP0 = RefPoc(neigh, 0), nP1 = RefPoc(neigh, 1);
							if (cP0 == nP0 && cP0 == cP1 && nP0 == nP1) {
								// mêmes L0 et L1 des deux côtés -> double comparaison croisée.
								const bool a =
									Abs32(neigh.mvx[0] - curr.mvx[0]) >= 4 || Abs32(neigh.mvy[0] - curr.mvy[0]) >= 4 ||
									Abs32(neigh.mvx[1] - curr.mvx[1]) >= 4 || Abs32(neigh.mvy[1] - curr.mvy[1]) >= 4;
								const bool b =
									Abs32(neigh.mvx[1] - curr.mvx[0]) >= 4 || Abs32(neigh.mvy[1] - curr.mvy[0]) >= 4 ||
									Abs32(neigh.mvx[0] - curr.mvx[1]) >= 4 || Abs32(neigh.mvy[0] - curr.mvy[1]) >= 4;
								return (a && b) ? 1 : 0;
							} else if (nP0 == cP0 && nP1 == cP1) {
								return (Abs32(neigh.mvx[0] - curr.mvx[0]) >= 4 ||
										Abs32(neigh.mvy[0] - curr.mvy[0]) >= 4 ||
										Abs32(neigh.mvx[1] - curr.mvx[1]) >= 4 ||
										Abs32(neigh.mvy[1] - curr.mvy[1]) >= 4)
										   ? 1
										   : 0;
							} else if (nP1 == cP0 && nP0 == cP1) {
								return (Abs32(neigh.mvx[1] - curr.mvx[0]) >= 4 ||
										Abs32(neigh.mvy[1] - curr.mvy[0]) >= 4 ||
										Abs32(neigh.mvx[0] - curr.mvx[1]) >= 4 ||
										Abs32(neigh.mvy[0] - curr.mvy[1]) >= 4)
										   ? 1
										   : 0;
							}
							return 1;
						}
						if (curr.predFlag != 3 && neigh.predFlag != 3) {
							int32 Ax, Ay, refA, Bx, By, refB;
							if (curr.predFlag & 1) {
								Ax = curr.mvx[0];
								Ay = curr.mvy[0];
								refA = RefPoc(curr, 0);
							} else {
								Ax = curr.mvx[1];
								Ay = curr.mvy[1];
								refA = RefPoc(curr, 1);
							}
							if (neigh.predFlag & 1) {
								Bx = neigh.mvx[0];
								By = neigh.mvy[0];
								refB = RefPoc(neigh, 0);
							} else {
								Bx = neigh.mvx[1];
								By = neigh.mvy[1];
								refB = RefPoc(neigh, 1);
							}
							if (refA == refB)
								return (Abs32(Ax - Bx) >= 4 || Abs32(Ay - By) >= 4) ? 1 : 0;
							return 1;
						}
						return 1; // exactement un côté bi
					}

					// Dérive la BS des arêtes GAUCHE et HAUTE (8-alignées) d'un bloc TU/CU +
					// des frontières PU INTERNES (TU inter plus large qu'un PU). Appelée aux
					// feuilles de transform_tree ET sur CU skip / CU inter sans résidu.
					// L'écriture se fait sur la grille 4×4 luma (bsVert/bsHoriz). Un côté
					// INTRA se lit predFlag==0 (jamais écrit par StoreMv) ; cbfLuma4 déjà posé.
					void DeriveDeblockBs(int32 x0, int32 y0, int32 log2Size) {
						const int32 size = 1 << log2Size;
						// log2 de la granularité PU = grille MV 4×4 -> 2.
						const int32 log2MinPu = 2;
						const bool isIntra = GetMvField(x0, y0).predFlag == 0;

						// Arête HAUTE (frontière TU horizontale).
						if (y0 > 0 && !(y0 & 7)) {
							for (int32 i = 0; i < size; i += 4) {
								const MvField top = GetMvField(x0 + i, y0 - 1);
								const MvField cur = GetMvField(x0 + i, y0);
								const int32 xt = (x0 + i) >> 2;
								int32 bs;
								if (cur.predFlag == 0 || top.predFlag == 0)
									bs = 2;
								else if (cbfLuma4[(usize)((y0 >> 2) * w4L + xt)] ||
										 cbfLuma4[(usize)(((y0 - 1) >> 2) * w4L + xt)])
									bs = 1;
								else
									bs = BoundaryStrengthMv(cur, top);
								bsHoriz[(usize)((y0 >> 2) * w4L + xt)] = (uint8)bs;
							}
						}
						// Arête GAUCHE (frontière TU verticale).
						if (x0 > 0 && !(x0 & 7)) {
							for (int32 i = 0; i < size; i += 4) {
								const MvField left = GetMvField(x0 - 1, y0 + i);
								const MvField cur = GetMvField(x0, y0 + i);
								const int32 yt = (y0 + i) >> 2;
								int32 bs;
								if (cur.predFlag == 0 || left.predFlag == 0)
									bs = 2;
								else if (cbfLuma4[(usize)(yt * w4L + (x0 >> 2))] ||
										 cbfLuma4[(usize)(yt * w4L + ((x0 - 1) >> 2))])
									bs = 1;
								else
									bs = BoundaryStrengthMv(cur, left);
								bsVert[(usize)(yt * w4L + (x0 >> 2))] = (uint8)bs;
							}
						}
						// Frontières PU internes (TU inter, taille > min PU) — pas de test cbf.
						if (log2Size > log2MinPu && !isIntra) {
							for (int32 j = 8; j < size; j += 8)
								for (int32 i = 0; i < size; i += 4) {
									const MvField top = GetMvField(x0 + i, y0 + j - 1);
									const MvField cur = GetMvField(x0 + i, y0 + j);
									const int32 bs = BoundaryStrengthMv(cur, top);
									bsHoriz[(usize)(((y0 + j) >> 2) * w4L + ((x0 + i) >> 2))] = (uint8)bs;
								}
							for (int32 j = 0; j < size; j += 4)
								for (int32 i = 8; i < size; i += 8) {
									const MvField left = GetMvField(x0 + i - 1, y0 + j);
									const MvField cur = GetMvField(x0 + i, y0 + j);
									const int32 bs = BoundaryStrengthMv(cur, left);
									bsVert[(usize)(((y0 + j) >> 2) * w4L + ((x0 + i) >> 2))] = (uint8)bs;
								}
						}
					}

					// ---- Déblocage (§8.7.2) — luma : BS 1 ou 2 ; chroma : BS 2 seulement ---
					int32 QpAt(int32 lx, int32 ly) const {
						return qpMap[(usize)((ly >> minCbLog2) * minCbWidth + (lx >> minCbLog2))];
					}

					// Filtre un segment de 4 lignes/colonnes LUMA. `vert` : arête verticale
					// en x=xE (P à gauche), sinon horizontale en y=yE (P au-dessus). `bs` =
					// Boundary Strength (1 ou 2) : tc = kTcTable[qp + 2*(bs-1) + tcOff]
					// (TC_CALC §8.7.2.5.3). beta indépendant de bs. Décision strong/weak
					// inchangée (par seuils beta/tc, identique intra/inter).
					void LumaDeblockSeg(bool vert, int32 xE, int32 yE, int32 bs) {
						nk_uint16 *Y = frame->y.Data();
						const int32 stride = frame->lumaW;
						const int32 betaOff = sh->sliceBetaOffsetDiv2 * 2;
						const int32 tcOff = sh->sliceTcOffsetDiv2 * 2;
						const int32 qpP = vert ? QpAt(xE - 1, yE) : QpAt(xE, yE - 1);
						const int32 qpQ = QpAt(xE, yE);
						const int32 qp = (qpP + qpQ + 1) >> 1;
						const int32 beta = (int32)kBetaTable[Clip3i(0, 51, qp + betaOff)] << (bitDepth - 8);
						const int32 tc = (int32)kTcTable[Clip3i(0, 53, qp + 2 * (bs - 1) + tcOff)] << (bitDepth - 8);
						if (beta == 0)
							return;
						// Accès : s(i, d) = échantillon à distance i de l'arête (négatif = P),
						// ligne d du segment.
						auto S = [&](int32 i, int32 d) -> nk_uint16 & {
							return vert ? Y[(yE + d) * stride + (xE + i)] : Y[(yE + i) * stride + (xE + d)];
						};
						const int32 p0r0 = S(-1, 0), p1r0 = S(-2, 0), p2r0 = S(-3, 0);
						const int32 q0r0 = S(0, 0), q1r0 = S(1, 0), q2r0 = S(2, 0);
						const int32 p0r3 = S(-1, 3), p1r3 = S(-2, 3), p2r3 = S(-3, 3);
						const int32 q0r3 = S(0, 3), q1r3 = S(1, 3), q2r3 = S(2, 3);
						const int32 dp0 = Abs32(p2r0 - 2 * p1r0 + p0r0);
						const int32 dq0 = Abs32(q2r0 - 2 * q1r0 + q0r0);
						const int32 dp3 = Abs32(p2r3 - 2 * p1r3 + p0r3);
						const int32 dq3 = Abs32(q2r3 - 2 * q1r3 + q0r3);
						const int32 d0 = dp0 + dq0, d3 = dp3 + dq3;
						if (d0 + d3 >= beta)
							return;
						const int32 tc25 = (tc * 5 + 1) >> 1;
						const bool strong =
							(Abs32((int32)S(-4, 0) - p0r0) + Abs32(q0r0 - (int32)S(3, 0)) < (beta >> 3)) &&
							Abs32(p0r0 - q0r0) < tc25 &&
							(Abs32((int32)S(-4, 3) - p0r3) + Abs32(q0r3 - (int32)S(3, 3)) < (beta >> 3)) &&
							Abs32(p0r3 - q0r3) < tc25 && (d0 << 1) < (beta >> 2) && (d3 << 1) < (beta >> 2);
						if (strong) {
							const int32 tc2 = tc << 1;
							for (int32 d = 0; d < 4; ++d) {
								const int32 p3 = S(-4, d), p2 = S(-3, d), p1 = S(-2, d), p0 = S(-1, d);
								const int32 q0 = S(0, d), q1 = S(1, d), q2 = S(2, d), q3 = S(3, d);
								S(-1, d) =
									(nk_uint16)(p0 + Clip3i(-tc2, tc2,
															((p2 + 2 * p1 + 2 * p0 + 2 * q0 + q1 + 4) >> 3) - p0));
								S(-2, d) = (nk_uint16)(p1 + Clip3i(-tc2, tc2, ((p2 + p1 + p0 + q0 + 2) >> 2) - p1));
								S(-3, d) = (nk_uint16)(p2 + Clip3i(-tc2, tc2,
																   ((2 * p3 + 3 * p2 + p1 + p0 + q0 + 4) >> 3) - p2));
								S(0, d) =
									(nk_uint16)(q0 + Clip3i(-tc2, tc2,
															((p1 + 2 * p0 + 2 * q0 + 2 * q1 + q2 + 4) >> 3) - q0));
								S(1, d) = (nk_uint16)(q1 + Clip3i(-tc2, tc2, ((p0 + q0 + q1 + q2 + 2) >> 2) - q1));
								S(2, d) = (nk_uint16)(q2 + Clip3i(-tc2, tc2,
																  ((2 * q3 + 3 * q2 + q1 + q0 + p0 + 4) >> 3) - q2));
							}
						} else if (tc > 0) {
							const bool ndP = (dp0 + dp3) < ((beta + (beta >> 1)) >> 3);
							const bool ndQ = (dq0 + dq3) < ((beta + (beta >> 1)) >> 3);
							const int32 tcHalf = tc >> 1;
							for (int32 d = 0; d < 4; ++d) {
								const int32 p2 = S(-3, d), p1 = S(-2, d), p0 = S(-1, d);
								const int32 q0 = S(0, d), q1 = S(1, d), q2 = S(2, d);
								int32 delta = (9 * (q0 - p0) - 3 * (q1 - p1) + 8) >> 4;
								if (Abs32(delta) >= 10 * tc)
									continue;
								delta = Clip3i(-tc, tc, delta);
								S(-1, d) = (nk_uint16)Clip3i(0, maxVal, p0 + delta);
								S(0, d) = (nk_uint16)Clip3i(0, maxVal, q0 - delta);
								if (ndP) {
									const int32 dp1 = Clip3i(-tcHalf, tcHalf, (((p2 + p0 + 1) >> 1) - p1 + delta) >> 1);
									S(-2, d) = (nk_uint16)Clip3i(0, maxVal, p1 + dp1);
								}
								if (ndQ) {
									const int32 dq1 = Clip3i(-tcHalf, tcHalf, (((q2 + q0 + 1) >> 1) - q1 - delta) >> 1);
									S(1, d) = (nk_uint16)Clip3i(0, maxVal, q1 + dq1);
								}
							}
						}
					}

					// Filtre un segment de 4 lignes/colonnes CHROMA (BS=2, §8.7.2.5.5).
					// Le QP vient des blocs LUMA co-localisés ; offset chroma = PPS seulement
					// (l'offset de slice ne s'applique PAS au déblocage).
					void ChromaDeblockSeg(bool vert, int32 cIdx, int32 xE, int32 yE) {
						nk_uint16 *C = (cIdx == 1) ? frame->cb.Data() : frame->cr.Data();
						const int32 stride = frame->chromaW;
						const int32 tcOff = sh->sliceTcOffsetDiv2 * 2;
						const int32 lx = xE << 1, ly = yE << 1;
						const int32 qpP = vert ? QpAt(lx - 1, ly) : QpAt(lx, ly - 1);
						const int32 qpQ = QpAt(lx, ly);
						const int32 qpAvg = (qpP + qpQ + 1) >> 1;
						const int32 off = (cIdx == 1) ? pps->ppsCbQpOffset : pps->ppsCrQpOffset;
						const int32 qPi = Clip3i(0, 57, qpAvg + off);
						int32 qPc;
						if (qPi < 30)
							qPc = qPi;
						else if (qPi > 43)
							qPc = qPi - 6;
						else
							qPc = kQpC[qPi - 30];
						const int32 tc = (int32)kTcTable[Clip3i(0, 53, qPc + 2 + tcOff)] << (bitDepth - 8);
						if (tc <= 0)
							return;
						auto S = [&](int32 i, int32 d) -> nk_uint16 & {
							return vert ? C[(yE + d) * stride + (xE + i)] : C[(yE + i) * stride + (xE + d)];
						};
						const int32 mv = (1 << sps->bitDepthChroma) - 1;
						for (int32 d = 0; d < 4; ++d) {
							const int32 p1 = S(-2, d), p0 = S(-1, d);
							const int32 q0 = S(0, d), q1 = S(1, d);
							const int32 delta = Clip3i(-tc, tc, (((q0 - p0) * 4) + p1 - q1 + 4) >> 3);
							S(-1, d) = (nk_uint16)Clip3i(0, mv, p0 + delta);
							S(0, d) = (nk_uint16)Clip3i(0, mv, q0 - delta);
						}
					}

					// Passe VERTICALE (luma + chroma) restreinte à la bande de lignes
					// luma [y0, y1) — appelée en parallèle par bandes : au sein de la
					// passe verticale, deux arêtes distinctes ne partagent AUCUN pixel
					// (arêtes espacées de 8 ; empreinte par arête : écrit x−3..x+2, lit
					// x−4..x+3 — l'arête voisine écrit à ≥ x+5), et deux segments de la
					// même arête à des y différents sont disjoints par construction →
					// tout ordre d'exécution produit le MÊME résultat (déterminisme).
					void DeblockVertBand(int32 y0, int32 y1) {
						const bool skipTileEdges = tilesOn && !lfAcrossTiles;
						// Arêtes verticales luma (x 8-aligné, segment de 4 lignes).
						for (int32 x = 8; x < picW; x += 8) {
							if (skipTileEdges && IsTileColBoundaryLuma(x))
								continue;
							for (int32 y = y0; y < y1; y += 4) {
								const int32 bs = bsVert[(usize)((y >> 2) * w4L + (x >> 2))];
								if (bs)
									LumaDeblockSeg(true, x, y, bs);
							}
						}
						// Arêtes verticales chroma (luma x 16-aligné ; 4 lignes chroma = 8 luma).
						for (int32 x = 16; x < picW; x += 16) {
							if (skipTileEdges && IsTileColBoundaryLuma(x))
								continue;
							for (int32 y = y0; y < y1; y += 8)
								if (bsVert[(usize)((y >> 2) * w4L + (x >> 2))] == 2) {
									ChromaDeblockSeg(true, 1, x >> 1, y >> 1);
									ChromaDeblockSeg(true, 2, x >> 1, y >> 1);
								}
						}
					}

					// Passe HORIZONTALE restreinte aux ARÊTES y ∈ [y0, y1) (y0 multiple
					// de la taille de CTB, donc de 16). Une arête écrit les lignes
					// y−3..y+2 (débordement possible dans la bande du dessus), mais
					// l'arête précédente (y−8) écrit ≤ y−6 et lit ≤ y−5 : aucune ligne
					// n'est touchée par deux tâches → parallèle sûr et déterministe.
					void DeblockHorizBand(int32 y0, int32 y1) {
						const bool skipTileEdges = tilesOn && !lfAcrossTiles;
						// Arêtes horizontales luma (y 8-aligné, segment de 4 colonnes).
						for (int32 y = Max32(y0, 8); y < y1; y += 8) {
							if (skipTileEdges && IsTileRowBoundaryLuma(y))
								continue;
							for (int32 x = 0; x < picW; x += 4) {
								const int32 bs = bsHoriz[(usize)((y >> 2) * w4L + (x >> 2))];
								if (bs)
									LumaDeblockSeg(false, x, y, bs);
							}
						}
						// Arêtes horizontales chroma (luma y 16-aligné ; 4 colonnes chroma = 8 luma).
						for (int32 y = Max32(y0, 16); y < y1; y += 16) {
							if (skipTileEdges && IsTileRowBoundaryLuma(y))
								continue;
							for (int32 x = 0; x < picW; x += 8)
								if (bsHoriz[(usize)((y >> 2) * w4L + (x >> 2))] == 2) {
									ChromaDeblockSeg(false, 1, x >> 1, y >> 1);
									ChromaDeblockSeg(false, 2, x >> 1, y >> 1);
								}
						}
					}

					void DeblockPicture(int32 threadsTotal) {
						// Ordre normatif : TOUTES les arêtes verticales de l'image, PUIS
						// toutes les horizontales (qui lisent les échantillons déjà filtrés
						// verticalement). Luma filtré si BS>=1 (tc dépend de BS) ; chroma
						// filtré UNIQUEMENT si BS==2 (§8.7.2.5.5), à partir des MÊMES cartes
						// de BS luma que la référence ffmpeg (grille 8-chroma = 16-luma).
						// Arêtes de frontière de tuile : PAS filtrées si
						// loop_filter_across_tiles_enabled_flag == 0 (§8.7.2).
						// MULTITHREAD : chaque passe est découpée en bandes d'une rangée de
						// CTB (indépendantes, cf. DeblockVertBand/DeblockHorizBand) ; la
						// BARRIÈRE entre les deux passes est le retour de HevcParallelRun
						// (la passe horizontale lit les pixels filtrés verticalement).
						const int32 bandH = 1 << ctbLog2; // multiple de 16 (CTB 16/32/64)
						const int32 nBands = picHeightInCtbs;
						HevcParallelRun(nBands, threadsTotal, [this, bandH](int32 b) {
							const int32 b0 = b * bandH;
							DeblockVertBand(b0, Min32(b0 + bandH, picH));
						});
						HevcParallelRun(nBands, threadsTotal, [this, bandH](int32 b) {
							const int32 b0 = b * bandH;
							DeblockHorizBand(b0, Min32(b0 + bandH, picH));
						});
					}

					// ---- SAO d'application (§8.7.3) -----------------------------------
					// Entrée = image DÉBLOQUÉE (copie source), sortie écrite dans les plans.
					// `tx0..ty1` : rectangle (exclusif à droite/bas) hors duquel un voisin EO
					// rend l'échantillon NON modifié — bornes de l'image, resserrées aux
					// bornes de la TUILE quand loop_filter_across_tiles=0 (§8.7.3).
					void ApplySaoComponent(int32 cIdx, const nk_uint16 *src, nk_uint16 *dst, int32 stride, int32 w,
										   int32 h, const NkSaoCtb &s, int32 x0, int32 y0, int32 nW, int32 nH, int32 tx0,
										   int32 ty0, int32 tx1, int32 ty1) {
						const int32 bd = (cIdx == 0) ? bitDepth : sps->bitDepthChroma;
						const int32 mv = (1 << bd) - 1;
						if (s.type[cIdx] == 1) { // bande
							int32 table[32] = {0};
							for (int32 k = 0; k < 4; ++k)
								table[(k + s.bandPos[cIdx]) & 31] = s.offset[cIdx][k];
							for (int32 y = y0; y < y0 + nH && y < h; ++y)
								for (int32 x = x0; x < x0 + nW && x < w; ++x) {
									const int32 v = src[y * stride + x];
									dst[y * stride + x] = (nk_uint16)Clip3i(0, mv, v + table[(v >> (bd - 5)) & 31]);
								}
						} else if (s.type[cIdx] == 2) { // contour
							static const int32 kPos[4][2][2] = {
								{{-1, 0}, {1, 0}}, {{0, -1}, {0, 1}}, {{-1, -1}, {1, 1}}, {{1, -1}, {-1, 1}}};
							static const int32 kEdgeIdx[5] = {1, 2, 0, 3, 4};
							const int32 eo = s.eoClass[cIdx];
							const int32 ax = kPos[eo][0][0], ay = kPos[eo][0][1];
							const int32 bx = kPos[eo][1][0], by = kPos[eo][1][1];
							for (int32 y = y0; y < y0 + nH && y < h; ++y)
								for (int32 x = x0; x < x0 + nW && x < w; ++x) {
									// Voisin hors image OU hors tuile (si across-tiles
									// désactivé) -> échantillon non modifié (§8.7.3).
									if (x + ax < tx0 || x + ax >= tx1 || y + ay < ty0 || y + ay >= ty1 ||
										x + bx < tx0 || x + bx >= tx1 || y + by < ty0 || y + by >= ty1)
										continue;
									const int32 c = src[y * stride + x];
									const int32 a = src[(y + ay) * stride + (x + ax)];
									const int32 b = src[(y + by) * stride + (x + bx)];
									const int32 sgnA = (c > a) - (c < a);
									const int32 sgnB = (c > b) - (c < b);
									const int32 m = kEdgeIdx[2 + sgnA + sgnB];
									if (m == 0)
										continue;
									dst[y * stride + x] = (nk_uint16)Clip3i(0, mv, c + s.offset[cIdx][m - 1]);
								}
						}
					}

					// SAO d'UNE rangée de CTB — chaque CTB lit l'instantané PRÉ-SAO
					// (src*) et écrit UNIQUEMENT son rectangle de sortie : les CTB sont
					// indépendants entre eux → parallélisation par rangées triviale et
					// déterministe (aucun partage de pixels de sortie).
					void ApplySaoRow(int32 ry, const nk_uint16 *srcY, const nk_uint16 *srcCb, const nk_uint16 *srcCr) {
						const int32 ctbSize = 1 << ctbLog2;
						const bool clampTile = tilesOn && !lfAcrossTiles;
						for (int32 rx = 0; rx < picWidthInCtbs; ++rx) {
							const NkSaoCtb &s = saoCtb[(usize)(ry * picWidthInCtbs + rx)];
							// Rectangle de disponibilité des voisins EO : l'image, ou la
							// TUILE du CTB si le filtrage inter-tuiles est désactivé.
							int32 tx0 = 0, ty0 = 0, tx1 = picW, ty1 = picH;
							if (clampTile) {
								int32 tc = 0, tr = 0;
								while (tc + 1 < numTileCols && colBd[tc + 1] <= rx)
									++tc;
								while (tr + 1 < numTileRows && rowBd[tr + 1] <= ry)
									++tr;
								tx0 = colBd[tc] << ctbLog2;
								tx1 = Min32(colBd[tc + 1] << ctbLog2, picW);
								ty0 = rowBd[tr] << ctbLog2;
								ty1 = Min32(rowBd[tr + 1] << ctbLog2, picH);
							}
							ApplySaoComponent(0, srcY, frame->y.Data(), frame->lumaW, picW, picH, s, rx * ctbSize,
											  ry * ctbSize, ctbSize, ctbSize, tx0, ty0, tx1, ty1);
							const int32 cs = ctbSize >> 1;
							ApplySaoComponent(1, srcCb, frame->cb.Data(), frame->chromaW, picW >> 1, picH >> 1, s,
											  rx * cs, ry * cs, cs, cs, tx0 >> 1, ty0 >> 1, tx1 >> 1, ty1 >> 1);
							ApplySaoComponent(2, srcCr, frame->cr.Data(), frame->chromaW, picW >> 1, picH >> 1, s,
											  rx * cs, ry * cs, cs, cs, tx0 >> 1, ty0 >> 1, tx1 >> 1, ty1 >> 1);
						}
					}

					void ApplySao(const NkVector<nk_uint16> &srcY, const NkVector<nk_uint16> &srcCb,
								  const NkVector<nk_uint16> &srcCr, int32 threadsTotal) {
						const nk_uint16 *sy = srcY.Data();
						const nk_uint16 *scb = srcCb.Data();
						const nk_uint16 *scr = srcCr.Data();
						HevcParallelRun(picHeightInCtbs, threadsTotal, [this, sy, scb, scr](int32 ry) {
							// Une rangée par tâche.
							ApplySaoRow(ry, sy, scb, scr);
						});
					}
