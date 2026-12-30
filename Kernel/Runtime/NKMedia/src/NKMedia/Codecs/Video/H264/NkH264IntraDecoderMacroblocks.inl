/**
 * @file NkH264IntraDecoderMacroblocks.inl
 * @brief Décodeur H.264 : macroblocs en CABAC (résidu et prédiction chroma, I4x4, I8x8, PCM, I16x16, prédiction
 *        directe spatiale des B, compensation des partitions, macroblocs P et B).
 * @note Morceau de NkH264IntraDecoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// Chroma CABAC : prediction (4 modes) + residus DC(cat3)/AC(cat4).
			// Residu chroma CABAC (DC + AC) pour une prediction cPred donnee (intra OU inter).
			// `cbfDef` = valeur cbf a prendre pour un voisin INDISPONIBLE : 1 si le MB courant est intra,
			// 0 s'il est inter (la reference derive ce defaut du TYPE DU MB COURANT, pas du voisin).
			// `chromaMode` : mode de prédiction chroma du MB (0..3) pour le cumul DPCM du transform
			// bypass §8.5.15 (1=H, 2=V) ; -1 pour un MB inter (jamais de cumul).
			void DecodeChromaResidualCabac(NkDecCtx &c, NkCabacMb &cab, int32 mbX, int32 mbY, int32 cbpChroma,
										   const uint8 cPred[2][64], int32 cbfDef, int32 chromaMode = -1) {
				const int32 cpx = mbX * 8, cpy = mbY * 8;
				const int32 mbIdx = mbY * cab.mbW + mbX;
				const int32 qpC = NkH264Transform::ChromaQp(Clamp(c.qp + c.chromaQpOffset, 0, 51));
				// Scaling lists chroma : cbfDef == 1 <=> MB courant intra (listes 1/2), sinon inter (4/5).
				const int32 wCb = cbfDef ? 1 : 4, wCr = cbfDef ? 2 : 5;
				// DC chroma (cat 3, 4 coeffs 2x2 par composante).
				int32 cDcRec[2][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
				if (cbpChroma & 3) {
					for (int32 comp = 0; comp < 2; ++comp) {
						const int32 cbfA =
							(mbX > 0) ? ((cab.chromaDcCodedMb[(uint64)(mbIdx - 1)] >> comp) & 1) : cbfDef;
						const int32 cbfB =
							(mbY > 0) ? ((cab.chromaDcCodedMb[(uint64)(mbIdx - cab.mbW)] >> comp) & 1) : cbfDef;
						int32 dcRaster[4] = {0, 0, 0, 0};
						const int32 nz = DecodeResidualCabac(cab, 3, cbfA, cbfB, 2, dcRaster);
						if (nz > 0) {
							cab.chromaDcCodedMb[(uint64)mbIdx] |= (1 << comp);
							if (c.TsBypass()) { // lossless : les niveaux SONT les DC (ni Hadamard ni scale)
								for (int32 i = 0; i < 4; ++i)
									cDcRec[comp][i] = dcRaster[i];
							} else {
								int32 gdc[4];
								NkH264Transform::Hadamard2x2(dcRaster, gdc);
								NkH264Transform::DequantChromaDC(gdc, cDcRec[comp], qpC, c.W00(comp == 0 ? wCb : wCr));
							}
						}
					}
				}
				// AC chroma (cat 4) + reconstruction.
				const int32 cbx0 = mbX * 2, cby0 = mbY * 2;
				const bool byp = c.TsBypass();
				for (int32 comp = 0; comp < 2; ++comp) {
					int32 *cnz = (comp == 0) ? c.chromaNz0 : c.chromaNz1;
					uint8 *rec = (comp == 0) ? c.Cb : c.Cr;
					int32 resC[64]; // bypass : résidu du MB chroma ENTIER (le cumul DPCM traverse le 8x8)
					for (int32 blk = 0; blk < 4; ++blk) {
						const int32 bx4 = (blk & 1) * 4, by4 = (blk >> 1) * 4;
						const int32 bx = cbx0 + (blk & 1), by = cby0 + (blk >> 1);
						int32 acRaster[16] = {0};
						int32 tc = 0;
						if (cbpChroma & 2) {
							const int32 cbfA = (bx > 0) ? (cnz[by * c.cnzW + (bx - 1)] > 0 ? 1 : 0) : cbfDef;
							const int32 cbfB = (by > 0) ? (cnz[(by - 1) * c.cnzW + bx] > 0 ? 1 : 0) : cbfDef;
							tc = DecodeResidualCabac(cab, 4, cbfA, cbfB, 1, acRaster);
						}
						cnz[by * c.cnzW + bx] = tc;
						if (byp) { // lossless : niveaux directs (DC en 0), assemblés pour le cumul 8x8
							for (int32 k = 0; k < 16; ++k)
								resC[(by4 + k / 4) * 8 + bx4 + (k & 3)] = (cbpChroma & 2) ? acRaster[k] : 0;
							resC[by4 * 8 + bx4] = (cbpChroma & 3) ? cDcRec[comp][blk] : 0;
							continue;
						}
						int32 deq[16];
						int32 resRec[16];
						NkH264Transform::Dequant4x4(acRaster, deq, qpC, c.wsl4[comp == 0 ? wCb : wCr]);
						if (!(cbpChroma & 2))
							for (int32 k = 1; k < 16; ++k)
								deq[k] = 0;
						deq[0] = (cbpChroma & 3) ? cDcRec[comp][blk] : 0;
						NkH264Transform::Inverse4x4(deq, resRec);
						for (int32 r = 0; r < 4; ++r)
							for (int32 col = 0; col < 4; ++col) {
								const int32 p = cPred[comp][(by4 + r) * 8 + (bx4 + col)];
								rec[(usize)(cpy + by4 + r) * c.chromaW + cpx + bx4 + col] =
									ClampU8(p + resRec[r * 4 + col]);
							}
					}
					if (byp) {
						if (chromaMode == 2) { // vertical : cumul par colonne sur les 8 lignes
							for (int32 col = 0; col < 8; ++col)
								for (int32 r = 1; r < 8; ++r)
									resC[r * 8 + col] += resC[(r - 1) * 8 + col];
						} else if (chromaMode == 1) { // horizontal : cumul par ligne
							for (int32 r = 0; r < 8; ++r)
								for (int32 col = 1; col < 8; ++col)
									resC[r * 8 + col] += resC[r * 8 + col - 1];
						}
						for (int32 r = 0; r < 8; ++r)
							for (int32 col = 0; col < 8; ++col)
								rec[(usize)(cpy + r) * c.chromaW + cpx + col] =
									ClampU8((int32)cPred[comp][r * 8 + col] + resC[r * 8 + col]);
					}
				}
			}

			// Chroma d'un MB INTRA en CABAC : prediction 8x8 (4 modes) puis residu (defaut cbf voisin = 1).
			void DecodeChromaCabac(NkDecCtx &c, NkCabacMb &cab, int32 mbX, int32 mbY, int32 chromaMode, int32 cbpChroma) {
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
				DecodeChromaResidualCabac(c, cab, mbX, mbY, cbpChroma, cPred, 1, chromaMode);
			}

			// Macrobloc I_4x4 en CABAC (miroir de DecodeMbI4x4 ; entropie CABAC).
			bool DecodeMbCabacI4x4(NkDecCtx &c, NkCabacMb &cab, int32 mbX, int32 mbY) {
				const int32 px = mbX * 16, py = mbY * 16;
				const bool availTop = mbY > 0, availLeft = mbX > 0;
				const bool availTrMb = (mbY > 0) && (mbX < c.mbW - 1);
				const int32 mbIdx = mbY * cab.mbW + mbX;

				int32 mode4[16];
				for (int32 blk = 0; blk < 16; ++blk) {
					int32 x4, y4;
					LumaBlk(blk, x4, y4);
					const int32 bx = mbX * 4 + x4 / 4, by = mbY * 4 + y4 / 4;
					int32 predMode;
					if (bx == 0 || by == 0)
						predMode = 2;
					else {
						const int32 a = c.i4mode[by * c.nzW + (bx - 1)];
						const int32 b = c.i4mode[(by - 1) * c.nzW + bx];
						predMode = a < b ? a : b;
					}
					mode4[blk] = DecodeIntra4x4ModeCabac(cab, predMode);
					c.i4mode[by * c.nzW + bx] = mode4[blk];
				}

				const int32 chromaMode = DecodeChromaModeCabac(cab, mbX, mbY);
				const int32 lumaCbp = DecodeCbpLumaCabac(cab, mbX, mbY);
				const int32 cbpChroma = DecodeCbpChromaCabac(cab, mbX, mbY);
				// Grilles voisines (I_NxN).
				cab.mbTypeClass[(uint64)mbIdx] = 0;
				cab.cbpLumaMb[(uint64)mbIdx] = lumaCbp;
				cab.cbpChromaMb[(uint64)mbIdx] = cbpChroma;
				cab.chromaModeMb[(uint64)mbIdx] = chromaMode;
				if (lumaCbp || cbpChroma)
					c.qp = (c.qp + DecodeMbQpDeltaCabac(cab) + 52) % 52;
				else
					cab.prevQpDeltaNonZero = 0;

				for (int32 blk = 0; blk < 16; ++blk) {
					int32 x4, y4;
					LumaBlk(blk, x4, y4);
					const int32 X = px + x4, Y = py + y4;
					const bool avt = (y4 > 0) || availTop;
					const bool avl = (x4 > 0) || availLeft;
					const bool avtl = avt && avl;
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
						const int32 cbfA = (bx > 0) ? (c.lumaNz[by * c.nzW + (bx - 1)] > 0 ? 1 : 0) : 1;
						const int32 cbfB = (by > 0) ? (c.lumaNz[(by - 1) * c.nzW + bx] > 0 ? 1 : 0) : 1;
						tc = DecodeResidualCabac(cab, 2, cbfA, cbfB, 0, raster);
					}
					c.lumaNz[by * c.nzW + bx] = tc;
					int32 deq[16], resRec[16];
					if (c.TsBypass()) {
						// Lossless §8.5.15 : les niveaux SONT les résidus (ni déquant ni IDCT) ; en mode
						// vertical (0) / horizontal (1), le résidu se CUMULE dans la direction de prédiction
						// (chaque ligne/colonne est prédite de la précédente RECONSTRUITE — DPCM).
						for (int32 i = 0; i < 16; ++i)
							resRec[i] = raster[i];
						if (mode4[blk] == 0) {
							for (int32 col = 0; col < 4; ++col)
								for (int32 r = 1; r < 4; ++r)
									resRec[r * 4 + col] += resRec[(r - 1) * 4 + col];
						} else if (mode4[blk] == 1) {
							for (int32 r = 0; r < 4; ++r)
								for (int32 col = 1; col < 4; ++col)
									resRec[r * 4 + col] += resRec[r * 4 + col - 1];
						}
					} else {
						NkH264Transform::Dequant4x4(raster, deq, c.qp, c.wsl4[0]);
						NkH264Transform::Inverse4x4(deq, resRec);
					}
					for (int32 r = 0; r < 4; ++r)
						for (int32 col = 0; col < 4; ++col)
							c.Y[(usize)(Y + r) * c.lumaW + X + col] = ClampU8(pred[r * 4 + col] + resRec[r * 4 + col]);
				}

				DecodeChromaCabac(c, cab, mbX, mbY, chromaMode, cbpChroma);
				return true;
			}

			// Macrobloc I_8x8 en CABAC (profil High). Comme I_4x4 mais 4 blocs 8x8 : prédiction Intra_8x8
			// (9 modes + filtrage des références), résidu 8x8 (ctxBlockCat 5), transformée inverse 8x8.
			// transform_size_8x8_flag a DÉJÀ été décodé et vaut 1 (par l'appelant DecodeMbCabacINxN).
			bool DecodeMbCabacI8x8(NkDecCtx &c, NkCabacMb &cab, int32 mbX, int32 mbY) {
				if (c.TsBypass())
					return false; // lossless 8x8 (cumul DPCM 8x8) non géré — échec propre
				const int32 px = mbX * 16, py = mbY * 16;
				const bool availTop = mbY > 0, availLeft = mbX > 0;
				const bool availTrMb = (mbY > 0) && (mbX < c.mbW - 1);
				const int32 mbIdx = mbY * cab.mbW + mbX;

				// Modes des 4 blocs 8x8 (prédits depuis les voisins, grille i4mode répliquée par 2x2).
				int32 mode8[4];
				for (int32 i8 = 0; i8 < 4; ++i8) {
					const int32 bx = mbX * 4 + (i8 & 1) * 2, by = mbY * 4 + (i8 >> 1) * 2;
					int32 predMode;
					if (bx == 0 || by == 0)
						predMode = 2;
					else {
						const int32 a = c.i4mode[by * c.nzW + (bx - 1)];
						const int32 b = c.i4mode[(by - 1) * c.nzW + bx];
						predMode = a < b ? a : b;
					}
					mode8[i8] = DecodeIntra4x4ModeCabac(cab, predMode); // prev/rem partagent les ctx 68/69
					// Réplique le mode sur les 4 cellules 4x4 couvertes (pour la prédiction des voisins).
					for (int32 dy = 0; dy < 2; ++dy)
						for (int32 dx = 0; dx < 2; ++dx)
							c.i4mode[(by + dy) * c.nzW + (bx + dx)] = mode8[i8];
				}

				const int32 chromaMode = DecodeChromaModeCabac(cab, mbX, mbY);
				const int32 lumaCbp = DecodeCbpLumaCabac(cab, mbX, mbY);
				const int32 cbpChroma = DecodeCbpChromaCabac(cab, mbX, mbY);
				cab.mbTypeClass[(uint64)mbIdx] = 0;
				cab.cbpLumaMb[(uint64)mbIdx] = lumaCbp;
				cab.cbpChromaMb[(uint64)mbIdx] = cbpChroma;
				cab.chromaModeMb[(uint64)mbIdx] = chromaMode;
				if (lumaCbp || cbpChroma)
					c.qp = (c.qp + DecodeMbQpDeltaCabac(cab) + 52) % 52;
				else
					cab.prevQpDeltaNonZero = 0;

				for (int32 i8 = 0; i8 < 4; ++i8) {
					const int32 bx8 = (i8 & 1) * 8, by8 = (i8 >> 1) * 8;
					const int32 X = px + bx8, Y = py + by8;
					const bool avt = (by8 > 0) || availTop;
					const bool avl = (bx8 > 0) || availLeft;
					const bool avtl = avt && avl;
					// Disponibilité du haut-droit de ce bloc 8x8 (Predict8x8 étend top[7] sinon).
					bool avtr;
					switch (i8) {
						case 0:
							avtr = availTop;
							break; // rangée au-dessus du MB
						case 1:
							avtr = availTrMb;
							break; // MB en haut à droite
						case 2:
							avtr = true;
							break; // bloc 1 (déjà reconstruit)
						default:
							avtr = false;
							break; // MB de droite, non décodé
					}
					int32 top0[16], left0[8], tl;
					for (int32 i = 0; i < 8; ++i)
						top0[i] = avt ? (int32)c.Y[(usize)(Y - 1) * c.lumaW + X + i] : 0;
					for (int32 i = 8; i < 16; ++i)
						top0[i] = (avt && avtr) ? (int32)c.Y[(usize)(Y - 1) * c.lumaW + X + i] : top0[7];
					for (int32 j = 0; j < 8; ++j)
						left0[j] = avl ? (int32)c.Y[(usize)(Y + j) * c.lumaW + X - 1] : 0;
					tl = avtl ? (int32)c.Y[(usize)(Y - 1) * c.lumaW + X - 1] : 0;

					uint8 pred[64];
					Predict8x8(mode8[i8], top0, tl, left0, avt, avl, avtr, pred);

					const int32 bx4 = mbX * 4 + (i8 & 1) * 2, by4 = mbY * 4 + (i8 >> 1) * 2;
					int32 raster[64] = {0};
					int32 tc = 0;
					if (lumaCbp & (1 << i8)) // pas de coded_block_flag en 4:2:0 (inféré à 1)
						tc = DecodeResidualCabac8x8(cab, raster);
					// Réplique le nnz du 8x8 sur les 4 cellules 4x4 (contexte cbf des voisins + déblocage).
					for (int32 dy = 0; dy < 2; ++dy)
						for (int32 dx = 0; dx < 2; ++dx)
							c.lumaNz[(by4 + dy) * c.nzW + (bx4 + dx)] = tc;
					int32 deq[64], resRec[64];
					NkH264Transform::Dequant8x8(raster, deq, c.qp, c.wsl8[0]);
					NkH264Transform::Inverse8x8(deq, resRec);
					for (int32 r = 0; r < 8; ++r)
						for (int32 col = 0; col < 8; ++col)
							c.Y[(usize)(Y + r) * c.lumaW + X + col] =
								ClampU8((int32)pred[r * 8 + col] + resRec[r * 8 + col]);
				}

				DecodeChromaCabac(c, cab, mbX, mbY, chromaMode, cbpChroma);
				return true;
			}

			// Macrobloc I_PCM en CABAC (§7.3.5 + §9.3.1) : échantillons BRUTS non compressés.
			// Le bin terminate (déjà décodé par DecodeMbTypeIntraCabac) laisse bytePos/bitPos de notre
			// moteur bit-à-bit EXACTEMENT après le flush arithmétique de l'encodeur (NOTE §9.3.3.2.4 :
			// le dernier bit inséré dans codIOffset est le dernier bit du codeword — pas de lookahead à
			// compenser, contrairement à ffmpeg qui recule son pointeur selon l'état de `low`).
			// On aligne à l'octet (pcm_alignment_zero_bit), on copie 256+64+64 octets, puis on
			// RÉ-INITIALISE le moteur CABAC à l'octet suivant (§9.3.1.2) — les contextes, eux, survivent.
			bool DecodeMbCabacIPcm(NkDecCtx &c, NkCabacMb &cab, int32 mbX, int32 mbY) {
				NkCabacEngine &e = cab.e;
				usize pos = e.bytePos;
				if (e.bitPos != 0)
					++pos; // pcm_alignment_zero_bit(s) jusqu'à l'octet suivant
				if (pos + 384 > e.size)
					return false; // flux tronqué
				const uint8 *p = e.data + pos;
				const int32 px = mbX * 16, py = mbY * 16;
				for (int32 y = 0; y < 16; ++y)
					for (int32 x = 0; x < 16; ++x)
						c.Y[(usize)(py + y) * c.lumaW + px + x] = *p++;
				const int32 cx = mbX * 8, cy = mbY * 8;
				for (int32 y = 0; y < 8; ++y)
					for (int32 x = 0; x < 8; ++x)
						c.Cb[(usize)(cy + y) * c.chromaW + cx + x] = *p++;
				for (int32 y = 0; y < 8; ++y)
					for (int32 x = 0; x < 8; ++x)
						c.Cr[(usize)(cy + y) * c.chromaW + cx + x] = *p++;
				pos += 384;
				e.InitEngine(e.data, e.size, pos);
				// Grilles voisines — conventions de la référence : TOUT est "codé" (nnz=16, cbp plein),
				// pas I_NxN (classe 1), mode chroma 0, transformée 4x4.
				const int32 mbIdx = mbY * cab.mbW + mbX;
				cab.mbTypeClass[(uint64)mbIdx] = 1;
				cab.cbpLumaMb[(uint64)mbIdx] = 0xF;
				cab.cbpChromaMb[(uint64)mbIdx] = 2;
				cab.chromaModeMb[(uint64)mbIdx] = 0;
				cab.lumaDcCodedMb[(uint64)mbIdx] = 1;
				cab.chromaDcCodedMb[(uint64)mbIdx] = 3;
				cab.mbSkipMb[(uint64)mbIdx] = 0;
				cab.mbDirectMb[(uint64)mbIdx] = 0;
				cab.transform8x8Mb[(uint64)mbIdx] = 0;
				cab.prevQpDeltaNonZero = 0;
				if (c.transform8x8Mb)
					c.transform8x8Mb[mbIdx] = 0;
				for (int32 y = 0; y < 4; ++y)
					for (int32 x = 0; x < 4; ++x) {
						c.lumaNz[(mbY * 4 + y) * c.nzW + mbX * 4 + x] = 16;
						c.i4mode[(mbY * 4 + y) * c.nzW + mbX * 4 + x] = 2; // DC pour la prédiction voisine
					}
				for (int32 y = 0; y < 2; ++y)
					for (int32 x = 0; x < 2; ++x) {
						c.chromaNz0[(mbY * 2 + y) * c.cnzW + mbX * 2 + x] = 16;
						c.chromaNz1[(mbY * 2 + y) * c.cnzW + mbX * 2 + x] = 16;
					}
				return true;
			}

			// Dispatch I_NxN CABAC : décode transform_size_8x8_flag (si activé au PPS) puis route vers
			// le chemin 4x4 (transformée entière) ou 8x8 (profil High).
			bool DecodeMbCabacINxN(NkDecCtx &c, NkCabacMb &cab, int32 mbX, int32 mbY) {
				const int32 mbIdx = mbY * cab.mbW + mbX;
				int32 t8 = 0;
				if (c.transform8x8Mode)
					t8 = DecodeTransform8x8FlagCabac(cab, mbX, mbY);
				cab.transform8x8Mb[(uint64)mbIdx] = t8;
				if (c.transform8x8Mb)
					c.transform8x8Mb[mbIdx] = (uint8)t8; // règle de déblocage High (arêtes internes 4x4)
				return t8 ? DecodeMbCabacI8x8(c, cab, mbX, mbY) : DecodeMbCabacI4x4(c, cab, mbX, mbY);
			}

			// Macrobloc I_16x16 en CABAC (miroir de DecodeMbI16x16).
			bool DecodeMbCabacI16x16(NkDecCtx &c, NkCabacMb &cab, int32 mbX, int32 mbY, int32 mbType) {
				const int32 px = mbX * 16, py = mbY * 16;
				const int32 predMode = (mbType - 1) % 4;
				const int32 cbpChroma = ((mbType - 1) / 4) % 3;
				const int32 cbpLuma = ((mbType - 1) >= 12) ? 15 : 0;
				const bool availTop = mbY > 0, availLeft = mbX > 0;
				const int32 mbIdx = mbY * cab.mbW + mbX;

				int32 top[16], left[16], tl = 128;
				for (int32 i = 0; i < 16; ++i) {
					top[i] = availTop ? c.Y[(usize)(py - 1) * c.lumaW + px + i] : 0;
					left[i] = availLeft ? c.Y[(usize)(py + i) * c.lumaW + px - 1] : 0;
				}
				if (availTop && availLeft)
					tl = c.Y[(usize)(py - 1) * c.lumaW + px - 1];
				uint8 pred[256];
				Predict16x16(predMode, top, left, tl, availTop, availLeft, pred);

				const int32 chromaMode = DecodeChromaModeCabac(cab, mbX, mbY);
				c.qp = (c.qp + DecodeMbQpDeltaCabac(cab) + 52) % 52; // toujours present en I_16x16
				// Grilles voisines (classe 1 = I_16x16).
				cab.mbTypeClass[(uint64)mbIdx] = 1;
				cab.cbpLumaMb[(uint64)mbIdx] = cbpLuma;
				cab.cbpChromaMb[(uint64)mbIdx] = cbpChroma;
				cab.chromaModeMb[(uint64)mbIdx] = chromaMode;

				const int32 bx0 = mbX * 4, by0 = mbY * 4;
				// DC luma (cat 0).
				int32 dcRec[16] = {0};
				{
					const int32 cbfA = (mbX > 0) ? cab.lumaDcCodedMb[(uint64)(mbIdx - 1)] : 1;
					const int32 cbfB = (mbY > 0) ? cab.lumaDcCodedMb[(uint64)(mbIdx - cab.mbW)] : 1;
					int32 dcLvl[16] = {0};
					const int32 nz = DecodeResidualCabac(cab, 0, cbfA, cbfB, 0, dcLvl);
					if (nz > 0)
						cab.lumaDcCodedMb[(uint64)mbIdx] = 1;
					if (c.TsBypass()) { // lossless : les niveaux SONT les DC (ni Hadamard ni scale)
						for (int32 i = 0; i < 16; ++i)
							dcRec[i] = dcLvl[i];
					} else {
						int32 gDc[16];
						NkH264Transform::HadamardInverse4x4(dcLvl, gDc);
						NkH264Transform::DequantDC(gDc, dcRec, 16, c.qp, c.W00(0));
					}
				}

				// AC luma (cat 1) + reconstruction. En bypass (§8.5.15) le cumul DPCM V/H opère sur le
				// résidu du MB ENTIER (chaque ligne/colonne prédite de la précédente reconstruite) :
				// on assemble d'abord les 256 résidus, on cumule, puis on ajoute la prédiction.
				const bool byp = c.TsBypass();
				int32 res16[256];
				for (int32 blk = 0; blk < 16; ++blk) {
					int32 x4, y4;
					LumaBlk(blk, x4, y4);
					const int32 bx = bx0 + x4 / 4, by = by0 + y4 / 4;
					int32 acRaster[16] = {0};
					int32 tc = 0;
					if (cbpLuma) {
						const int32 cbfA = (bx > 0) ? (c.lumaNz[by * c.nzW + (bx - 1)] > 0 ? 1 : 0) : 1;
						const int32 cbfB = (by > 0) ? (c.lumaNz[(by - 1) * c.nzW + bx] > 0 ? 1 : 0) : 1;
						tc = DecodeResidualCabac(cab, 1, cbfA, cbfB, 1, acRaster);
					}
					c.lumaNz[by * c.nzW + bx] = tc;
					if (byp) { // résidu direct : AC (jamais de coeff en 0) + DC en position 0 du bloc
						for (int32 k = 0; k < 16; ++k)
							res16[(y4 + k / 4) * 16 + x4 + (k & 3)] = cbpLuma ? acRaster[k] : 0;
						res16[y4 * 16 + x4] = dcRec[(y4 / 4) * 4 + (x4 / 4)];
						continue;
					}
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
				if (byp) {
					if (predMode == 0) { // vertical : cumul par colonne sur les 16 lignes
						for (int32 col = 0; col < 16; ++col)
							for (int32 r = 1; r < 16; ++r)
								res16[r * 16 + col] += res16[(r - 1) * 16 + col];
					} else if (predMode == 1) { // horizontal : cumul par ligne
						for (int32 r = 0; r < 16; ++r)
							for (int32 col = 1; col < 16; ++col)
								res16[r * 16 + col] += res16[r * 16 + col - 1];
					}
					for (int32 r = 0; r < 16; ++r)
						for (int32 col = 0; col < 16; ++col)
							c.Y[(usize)(py + r) * c.lumaW + px + col] =
								ClampU8((int32)pred[r * 16 + col] + res16[r * 16 + col]);
				}

				DecodeChromaCabac(c, cab, mbX, mbY, chromaMode, cbpChroma);
				return true;
			}

			// ── B_Direct SPATIAL (§8.4.1.2.2) ─────────────────────────────────────────
			// Rien n'est code : le mouvement se DEDUIT. Deux ingredients :
			//  1) refs/MV pris des VOISINS du MB courant (comme une prediction de MV classique) ;
			//  2) l'image CO-LOCALISEE (RefPicList1[0]) : si le bloc y est "immobile" (reference 0 et
			//     |MV| <= 1), on FORCE la MV a 0 pour la liste dont la reference vaut 0 ("col_zero").
			// Sorties : ref[2] (-1 = liste inutilisee), mv[2][2], zero8[4] = col_zero par 8x8.
			void PredDirectSpatial(const NkDecCtx &c, int32 mbX, int32 mbY, int32 ref[2], int32 mv[2][2], bool zero8[4]) {
				const int32 bx = mbX * 4, by = mbY * 4;
				// 1) ref = min des voisins A (gauche), B (haut), C (haut-droite, sinon haut-gauche).
				for (int32 l = 0; l < 2; ++l) {
					const NkRefList &L = c.L[l];
					bool avA, avB, avC;
					int32 rA, rB, rC, ax, ay, bxx, byy, cx, cy;
					GetMv4(c, L, bx - 1, by, avA, rA, ax, ay);
					GetMv4(c, L, bx, by - 1, avB, rB, bxx, byy);
					GetMv4(c, L, bx + 4, by - 1, avC, rC, cx, cy);
					if (!avC) // C indisponible -> D (haut-gauche)
						GetMv4(c, L, bx - 1, by - 1, avC, rC, cx, cy);
					// Le minimum se prend en NON SIGNE (astuce de la reference) : toute reference >= 0
					// l'emporte sur les indisponibles/intra (negatives), qui deviennent enormes.
					const uint32 uA = (uint32)rA, uB = (uint32)rB, uC = (uint32)rC;
					uint32 um = uA < uB ? uA : uB;
					um = um < uC ? um : uC;
					const int32 r = (int32)um;
					if (r >= 0) {
						ref[l] = r;
						const int32 match = (rA == r ? 1 : 0) + (rB == r ? 1 : 0) + (rC == r ? 1 : 0);
						if (match > 1) { // cas courant : mediane des trois
							mv[l][0] = Med3(ax, bxx, cx);
							mv[l][1] = Med3(ay, byy, cy);
						} else if (rA == r) {
							mv[l][0] = ax;
							mv[l][1] = ay;
						} else if (rB == r) {
							mv[l][0] = bxx;
							mv[l][1] = byy;
						} else {
							mv[l][0] = cx;
							mv[l][1] = cy;
						}
					} else {
						ref[l] = -1;
						mv[l][0] = mv[l][1] = 0;
					}
				}
				// Aucun voisin utilisable sur AUCUNE liste -> bi-prediction sur la reference 0, MV nulle.
				if (ref[0] < 0 && ref[1] < 0) {
					ref[0] = ref[1] = 0;
					mv[0][0] = mv[0][1] = mv[1][0] = mv[1][1] = 0;
				}
				// 2) col_zero : le bloc co-localise est-il "immobile" ? Granularite = tout le MB si la
				//    co-localisee est 16x16/intra, sinon par 8x8.
				for (int32 i = 0; i < 4; ++i)
					zero8[i] = false;
				if (!c.colL0Ref)
					return; // pas de co-localisee exploitable
				const int32 mbIdx = mbY * c.mbW + mbX;
				const bool whole = c.col16x16OrIntra && c.col16x16OrIntra[mbIdx] != 0;
				for (int32 i8 = 0; i8 < 4; ++i8) {
					// direct_8x8_inference : la MV de la co-localisee s'echantillonne au COIN du 8x8.
					const int32 sx = whole ? bx : (bx + (i8 & 1) * 3);
					const int32 sy = whole ? by : (by + (i8 >> 1) * 3);
					const int32 ci = sy * c.nzW + sx;
					const int32 r0 = c.colL0Ref[ci], r1 = c.colL1Ref[ci];
					if (!(r0 < 0 && r1 < 0)) { // co-localisee INTRA -> jamais "immobile"
						int32 cmx = 0, cmy = 0;
						bool cand = false;
						if (r0 == 0) {
							cmx = c.colL0x[ci];
							cmy = c.colL0y[ci];
							cand = true;
						} else if (r0 < 0 && r1 == 0) {
							// N'utilise pas L0 mais L1 avec la reference 0.
							cmx = c.colL1x[ci];
							cmy = c.colL1y[ci];
							cand = true;
						}
						if (cand && cmx >= -1 && cmx <= 1 && cmy >= -1 && cmy <= 1)
							zero8[i8] = true;
					}
					if (whole) { // un seul test : il vaut pour tout le MB
						zero8[1] = zero8[2] = zero8[3] = zero8[0];
						break;
					}
				}
			}

			// Predit UNE partition d'un MB B dans predY/cPred : depuis L0 seule, L1 seule, ou les DEUX
			// (bi-prediction). (bx4,by4) = coin en blocs 4x4 dans le MB ; pw4/ph4 = taille en 4x4.
			// Regles de ponderation (§8.4.2.3, verifiees sur la reference) :
			//   - mono-liste : ponderation EXPLICITE seulement (l'implicite ne s'applique pas) ;
			//   - bi-predite : UNE formule combinant les deux poids — jamais deux ponderations
			//     successives — d'ou le passage de applyWeight=false a la MC.
			void McPartB(const NkDecCtx &c, int32 mbX, int32 mbY, int32 bx4, int32 by4, int32 pw4, int32 ph4, bool useL0,
						 bool useL1, int32 ri0, int32 ri1, int32 mvx0, int32 mvy0, int32 mvx1, int32 mvy1,
						 uint8 predY[256], uint8 cPred[2][64]) {
				const int32 px = mbX * 16, py = mbY * 16, cpx = mbX * 8, cpy = mbY * 8;
				const int32 dx = px + bx4 * 4, dy = py + by4 * 4;
				const int32 ox = bx4 * 4, oy = by4 * 4, w = pw4 * 4, h = ph4 * 4;
				const int32 cdx = cpx + bx4 * 2, cdy = cpy + by4 * 2;
				const int32 cox = bx4 * 2, coy = by4 * 2, cw = pw4 * 2, ch = ph4 * 2;

				if (useL0 && !useL1) {
					McLumaRect(c, c.L[0], dx, dy, ox, oy, w, h, mvx0, mvy0, predY, ri0);
					McChromaRect(c, c.L[0], 0, cdx, cdy, cox, coy, cw, ch, mvx0, mvy0, cPred[0], ri0);
					McChromaRect(c, c.L[0], 1, cdx, cdy, cox, coy, cw, ch, mvx0, mvy0, cPred[1], ri0);
					return;
				}
				if (useL1 && !useL0) {
					McLumaRect(c, c.L[1], dx, dy, ox, oy, w, h, mvx1, mvy1, predY, ri1);
					McChromaRect(c, c.L[1], 0, cdx, cdy, cox, coy, cw, ch, mvx1, mvy1, cPred[0], ri1);
					McChromaRect(c, c.L[1], 1, cdx, cdy, cox, coy, cw, ch, mvx1, mvy1, cPred[1], ri1);
					return;
				}
				// ── Bi-prediction : les deux predictions BRUTES puis une seule combinaison ──
				uint8 p0Y[256], p1Y[256], p0C[2][64], p1C[2][64];
				McLumaRect(c, c.L[0], dx, dy, ox, oy, w, h, mvx0, mvy0, p0Y, ri0, false);
				McLumaRect(c, c.L[1], dx, dy, ox, oy, w, h, mvx1, mvy1, p1Y, ri1, false);
				for (int32 comp = 0; comp < 2; ++comp) {
					McChromaRect(c, c.L[0], comp, cdx, cdy, cox, coy, cw, ch, mvx0, mvy0, p0C[comp], ri0, false);
					McChromaRect(c, c.L[1], comp, cdx, cdy, cox, coy, cw, ch, mvx1, mvy1, p1C[comp], ri1, false);
				}
				int32 w0 = 1, w1 = 1, o0 = 0, o1 = 0, logWD = 0;
				bool weighted = false;
				if (c.biPredMode == 1) { // explicite
					weighted = true;
				} else if (c.biPredMode == 2) { // implicite
					w0 = c.implicitW0[ri0][ri1];
					w1 = 64 - w0;
					logWD = 5;
					weighted = (w0 != 32); // 32/32 == moyenne simple : inutile de ponderer
				}
				for (int32 y = 0; y < h; ++y)
					for (int32 x = 0; x < w; ++x) {
						const int32 i = (oy + y) * 16 + (ox + x);
						const int32 a = p0Y[i], b = p1Y[i];
						if (!weighted)
							predY[i] = (uint8)((a + b + 1) >> 1);
						else if (c.biPredMode == 1)
							predY[i] =
								(uint8)ApplyBiWeight(a, b, c.L[0].lumaWeight[ri0], c.L[1].lumaWeight[ri1],
													 c.L[0].lumaOffset[ri0], c.L[1].lumaOffset[ri1], c.lumaLog2Denom);
						else
							predY[i] = (uint8)ApplyBiWeight(a, b, w0, w1, o0, o1, logWD);
					}
				for (int32 comp = 0; comp < 2; ++comp)
					for (int32 y = 0; y < ch; ++y)
						for (int32 x = 0; x < cw; ++x) {
							const int32 i = (coy + y) * 8 + (cox + x);
							const int32 a = p0C[comp][i], b = p1C[comp][i];
							if (!weighted)
								cPred[comp][i] = (uint8)((a + b + 1) >> 1);
							else if (c.biPredMode == 1)
								cPred[comp][i] = (uint8)ApplyBiWeight(
									a, b, c.L[0].chromaWeight[ri0][comp], c.L[1].chromaWeight[ri1][comp],
									c.L[0].chromaOffset[ri0][comp], c.L[1].chromaOffset[ri1][comp], c.chromaLog2Denom);
							else
								cPred[comp][i] = (uint8)ApplyBiWeight(a, b, w0, w1, o0, o1, logWD);
						}
			}

			// Applique un mouvement DIRECT (deja deduit) sur un rectangle 8x8 du MB et compense.
			// `zero` = col_zero : la MV est forcee a 0 pour la liste dont la reference vaut 0.
			void ApplyDirect8x8(const NkDecCtx &c, int32 mbX, int32 mbY, int32 i8, const int32 ref[2],
								const int32 mv[2][2], bool zero, uint8 predY[256], uint8 cPred[2][64]) {
				const int32 sbx = (i8 & 1) * 2, sby = (i8 >> 1) * 2;
				int32 m[2][2] = {{mv[0][0], mv[0][1]}, {mv[1][0], mv[1][1]}};
				if (zero) {
					for (int32 l = 0; l < 2; ++l)
						if (ref[l] == 0) // la reference 0 "colle" a la co-localisee immobile
							m[l][0] = m[l][1] = 0;
				}
				const bool u0 = (ref[0] >= 0), u1 = (ref[1] >= 0);
				const int32 r0 = u0 ? ref[0] : 0, r1 = u1 ? ref[1] : 0;
				McPartB(c, mbX, mbY, sbx, sby, 2, 2, u0, u1, r0, r1, m[0][0], m[0][1], m[1][0], m[1][1], predY, cPred);
				StoreMv4(c, c.L[0], mbX * 4 + sbx, mbY * 4 + sby, 2, 2, m[0][0], m[0][1], u0 ? ref[0] : -1);
				StoreMv4(c, c.L[1], mbX * 4 + sbx, mbY * 4 + sby, 2, 2, m[1][0], m[1][1], u1 ? ref[1] : -1);
			}

			// Remet a zero la grille |mvd| d'un MB (skip ou intra : la reference y met 0 pour les voisins).
			void ClearMvdGrid(const NkDecCtx &c, const NkRefList &L, int32 mbX, int32 mbY) {
				for (int32 y = 0; y < 4; ++y)
					for (int32 x = 0; x < 4; ++x) {
						const int32 i = (mbY * 4 + y) * c.nzW + (mbX * 4 + x);
						L.mvdx4[i] = 0;
						L.mvdy4[i] = 0;
					}
			}

			// Ecrit |mvd| sur le rectangle d'une partition (grille 4x4).
			void StoreMvd4(const NkDecCtx &c, const NkRefList &L, int32 bx, int32 by, int32 pw, int32 ph, int32 ax,
						   int32 ay) {
				for (int32 y = by; y < by + ph; ++y)
					for (int32 x = bx; x < bx + pw; ++x) {
						L.mvdx4[y * c.nzW + x] = ax;
						L.mvdy4[y * c.nzW + x] = ay;
					}
			}

			// Macrobloc INTER P en CABAC (miroir de DecodeMbInterP ; entropie CABAC).
			// mbType : 0=P_L0_16x16, 1=P_16x8, 2=P_8x16, 3=P_8x8.
			bool DecodeMbCabacP(NkDecCtx &c, NkCabacMb &cab, int32 mbX, int32 mbY, int32 mbType) {
				const NkRefList &L = c.L[0]; // P : une seule liste de references

				const int32 px = mbX * 16, py = mbY * 16, cpx = mbX * 8, cpy = mbY * 8;
				const int32 gbx = mbX * 4, gby = mbY * 4;
				const int32 mbIdx = mbY * cab.mbW + mbX;
				uint8 predY[256], cPred[2][64];

				// Compense une partition (bx4,by4 = coin 4x4 ; pw4/ph4 = taille 4x4) + stocke MV/refIdx/|mvd|.
				auto doPart = [&](int32 bx4, int32 by4, int32 pw4, int32 ph4, int32 mvx, int32 mvy, int32 ri, int32 ax,
								  int32 ay) {
					McLumaRect(c, L, px + bx4 * 4, py + by4 * 4, bx4 * 4, by4 * 4, pw4 * 4, ph4 * 4, mvx, mvy, predY,
							   ri);
					McChromaRect(c, L, 0, cpx + bx4 * 2, cpy + by4 * 2, bx4 * 2, by4 * 2, pw4 * 2, ph4 * 2, mvx, mvy,
								 cPred[0], ri);
					McChromaRect(c, L, 1, cpx + bx4 * 2, cpy + by4 * 2, bx4 * 2, by4 * 2, pw4 * 2, ph4 * 2, mvx, mvy,
								 cPred[1], ri);
					StoreMv4(c, L, gbx + bx4, gby + by4, pw4, ph4, mvx, mvy, ri);
					StoreMvd4(c, L, gbx + bx4, gby + by4, pw4, ph4, ax, ay);
				};

				// ref_idx_l0 : non code (donc 0) si une seule reference active.
				const bool readRef = (L.numRefActive > 1);

				// Lit les 2 composantes du mvd. amvd = |mvd_A| + |mvd_B| lus dans la grille 4x4 AVANT
				// d'ecrire cette partition (les sous-blocs d'un meme MB se voisinent entre eux).
				bool bad = false;
				auto readMvd = [&](int32 bx, int32 by, int32 &dx, int32 &dy, int32 &ax, int32 &ay) {
					const int32 ax0 = (bx > 0) ? L.mvdx4[by * c.nzW + (bx - 1)] : 0;
					const int32 ax1 = (by > 0) ? L.mvdx4[(by - 1) * c.nzW + bx] : 0;
					const int32 ay0 = (bx > 0) ? L.mvdy4[by * c.nzW + (bx - 1)] : 0;
					const int32 ay1 = (by > 0) ? L.mvdy4[(by - 1) * c.nzW + bx] : 0;
					dx = DecodeMvdCabac(cab, kCtxMvd0, ax0 + ax1, ax);
					dy = DecodeMvdCabac(cab, kCtxMvd1, ay0 + ay1, ay);
					if (dx == kMvdOverflow || dy == kMvdOverflow)
						bad = true;
				};

				// noSubMbPartSizeLessThan8x8Flag : autorise la transformée 8x8 (profil High) seulement si
				// aucune sous-partition n'est < 8x8. Vrai sauf en P_8x8 avec au moins un sous-type != 8x8.
				bool noSub8 = true;
				if (mbType == 0) { // P_L0_16x16 : 1 ref_idx puis 1 mvd
					const int32 ri = readRef ? DecodeRefIdxCabac(cab, c, L, gbx, gby) : 0;
					if (ri < 0)
						return false;
					StoreRef4(c, L, gbx, gby, 4, 4, ri);
					int32 pmx, pmy;
					PredMvPart(c, L, gbx, gby, 4, 0, 0, ri, pmx, pmy);
					int32 dx, dy, ax, ay;
					readMvd(gbx, gby, dx, dy, ax, ay);
					if (bad)
						return false;
					doPart(0, 0, 4, 4, pmx + dx, pmy + dy, ri, ax, ay);
				} else if (mbType == 1 || mbType == 2) { // P_16x8 / P_8x16 : les 2 ref_idx AVANT les 2 mvd
					const bool horiz = (mbType == 1);
					int32 ri[2];
					for (int32 part = 0; part < 2; ++part) {
						const int32 bx4 = horiz ? 0 : part * 2, by4 = horiz ? part * 2 : 0;
						// ⚠️ La grille ref DOIT etre remplie entre les deux lectures : la partition 1 voit
						// la partition 0 comme voisine pour son ctxIdxInc.
						ri[part] = readRef ? DecodeRefIdxCabac(cab, c, L, gbx + bx4, gby + by4) : 0;
						if (ri[part] < 0)
							return false;
						StoreRef4(c, L, gbx + bx4, gby + by4, horiz ? 4 : 2, horiz ? 2 : 4, ri[part]);
					}
					for (int32 part = 0; part < 2; ++part) {
						const int32 bx4 = horiz ? 0 : part * 2, by4 = horiz ? part * 2 : 0;
						int32 pmx, pmy;
						PredMvPart(c, L, gbx + bx4, gby + by4, horiz ? 4 : 2, horiz ? 1 : 2, part, ri[part], pmx, pmy);
						int32 dx, dy, ax, ay;
						readMvd(gbx + bx4, gby + by4, dx, dy, ax, ay);
						if (bad)
							return false;
						doPart(bx4, by4, horiz ? 4 : 2, horiz ? 2 : 4, pmx + dx, pmy + dy, ri[part], ax, ay);
					}
				} else { // P_8x8
					int32 subType[4];
					for (int32 b = 0; b < 4; ++b) {
						subType[b] = DecodeSubMbTypePCabac(cab);
						if (subType[b] != 0) // 8x4/4x8/4x4 -> sous-partition < 8x8
							noSub8 = false;
					}
					int32 ri[4] = {0, 0, 0, 0};
					for (int32 b = 0; b < 4; ++b) {
						const int32 sbx = (b & 1) * 2, sby = (b >> 1) * 2;
						ri[b] = readRef ? DecodeRefIdxCabac(cab, c, L, gbx + sbx, gby + sby) : 0;
						if (ri[b] < 0)
							return false;
						StoreRef4(c, L, gbx + sbx, gby + sby, 2, 2, ri[b]);
					}
					for (int32 b = 0; b < 4; ++b) {
						const int32 sbx = (b & 1) * 2, sby = (b >> 1) * 2;
						int32 pmx, pmy, dx, dy, ax, ay;
						if (subType[b] == 0) { // 8x8
							PredMvPart(c, L, gbx + sbx, gby + sby, 2, 3, 0, ri[b], pmx, pmy);
							readMvd(gbx + sbx, gby + sby, dx, dy, ax, ay);
							if (bad)
								return false;
							doPart(sbx, sby, 2, 2, pmx + dx, pmy + dy, ri[b], ax, ay);
						} else if (subType[b] == 1) { // 8x4
							for (int32 sp = 0; sp < 2; ++sp) {
								PredMvPart(c, L, gbx + sbx, gby + sby + sp, 2, 3, 0, ri[b], pmx, pmy);
								readMvd(gbx + sbx, gby + sby + sp, dx, dy, ax, ay);
								if (bad)
									return false;
								doPart(sbx, sby + sp, 2, 1, pmx + dx, pmy + dy, ri[b], ax, ay);
							}
						} else if (subType[b] == 2) { // 4x8
							for (int32 sp = 0; sp < 2; ++sp) {
								PredMvPart(c, L, gbx + sbx + sp, gby + sby, 1, 3, 0, ri[b], pmx, pmy);
								readMvd(gbx + sbx + sp, gby + sby, dx, dy, ax, ay);
								if (bad)
									return false;
								doPart(sbx + sp, sby, 1, 2, pmx + dx, pmy + dy, ri[b], ax, ay);
							}
						} else { // 4x4
							for (int32 sp = 0; sp < 4; ++sp) {
								const int32 pbx = sbx + (sp & 1), pby = sby + (sp >> 1);
								PredMvPart(c, L, gbx + pbx, gby + pby, 1, 3, 0, ri[b], pmx, pmy);
								readMvd(gbx + pbx, gby + pby, dx, dy, ax, ay);
								if (bad)
									return false;
								doPart(pbx, pby, 1, 1, pmx + dx, pmy + dy, ri[b], ax, ay);
							}
						}
					}
				}

				// cbp puis mb_qp_delta.
				const int32 lumaCbp = DecodeCbpLumaCabac(cab, mbX, mbY);
				const int32 cbpChroma = DecodeCbpChromaCabac(cab, mbX, mbY);
				cab.mbTypeClass[(uint64)mbIdx] = 1; // inter -> classe 1 (comme I_16x16 pour le ctx mb_type)
				cab.cbpLumaMb[(uint64)mbIdx] = lumaCbp;
				cab.cbpChromaMb[(uint64)mbIdx] = cbpChroma;
				cab.chromaModeMb[(uint64)mbIdx] = 0;
				cab.mbSkipMb[(uint64)mbIdx] = 0;
				// ⚠️ Une B lira CETTE image comme co-localisee : la forme conditionne la granularite de
				// son test "bloc immobile". P_L0_16x16 -> 16x16 ; les autres partitions -> pas 16x16.
				c.mb16x16OrIntra[mbIdx] = (mbType == 0) ? 1 : 0;
				// transform_size_8x8_flag (inter, profil High) : APRES le CBP, si CBPLuma>0 et aucune
				// sous-partition < 8x8. (§7.3.5 : lu entre coded_block_pattern et mb_qp_delta.)
				int32 t8 = 0;
				if (c.transform8x8Mode && lumaCbp > 0 && noSub8)
					t8 = DecodeTransform8x8FlagCabac(cab, mbX, mbY);
				cab.transform8x8Mb[(uint64)mbIdx] = t8;
				if (c.transform8x8Mb)
					c.transform8x8Mb[mbIdx] = (uint8)t8;
				if (lumaCbp || cbpChroma)
					c.qp = (c.qp + DecodeMbQpDeltaCabac(cab) + 52) % 52;
				else
					cab.prevQpDeltaNonZero = 0;

				// Residu luma (cat 2). ⚠️ MB inter -> defaut cbf d'un voisin INDISPONIBLE = 0 (pas 1).
				const int32 bx0 = mbX * 4, by0 = mbY * 4;
				if (t8) {
					// Transformée 8x8 : 4 blocs 8x8, résidu ajouté à la prédiction compensée.
					for (int32 i8 = 0; i8 < 4; ++i8) {
						const int32 bx8 = (i8 & 1) * 8, by8 = (i8 >> 1) * 8;
						const int32 bx4 = bx0 + (i8 & 1) * 2, by4 = by0 + (i8 >> 1) * 2;
						int32 raster[64] = {0};
						int32 tc = 0;
						if (lumaCbp & (1 << i8)) // pas de coded_block_flag en 4:2:0 (inféré à 1)
							tc = DecodeResidualCabac8x8(cab, raster);
						for (int32 dy = 0; dy < 2; ++dy)
							for (int32 dx = 0; dx < 2; ++dx)
								c.lumaNz[(by4 + dy) * c.nzW + (bx4 + dx)] = tc;
						int32 deq[64], resRec[64];
						if (c.TsBypass()) { // lossless inter : résidu direct (pas de cumul en inter)
							for (int32 i = 0; i < 64; ++i)
								resRec[i] = raster[i];
						} else {
							NkH264Transform::Dequant8x8(raster, deq, c.qp, c.wsl8[1]);
							NkH264Transform::Inverse8x8(deq, resRec);
						}
						for (int32 r = 0; r < 8; ++r)
							for (int32 col = 0; col < 8; ++col)
								c.Y[(usize)(py + by8 + r) * c.lumaW + px + bx8 + col] =
									ClampU8((int32)predY[(by8 + r) * 16 + (bx8 + col)] + resRec[r * 8 + col]);
					}
				} else {
					for (int32 blk = 0; blk < 16; ++blk) {
						int32 x4, y4;
						LumaBlk(blk, x4, y4);
						const int32 bx = bx0 + x4 / 4, by = by0 + y4 / 4;
						int32 raster[16] = {0};
						int32 tc = 0;
						if (lumaCbp & (1 << (blk >> 2))) {
							const int32 cbfA = (bx > 0) ? (c.lumaNz[by * c.nzW + (bx - 1)] > 0 ? 1 : 0) : 0;
							const int32 cbfB = (by > 0) ? (c.lumaNz[(by - 1) * c.nzW + bx] > 0 ? 1 : 0) : 0;
							tc = DecodeResidualCabac(cab, 2, cbfA, cbfB, 0, raster);
						}
						c.lumaNz[by * c.nzW + bx] = tc;
						int32 deq[16], resRec[16];
						if (c.TsBypass()) { // lossless inter : résidu direct (pas de cumul en inter)
							for (int32 i = 0; i < 16; ++i)
								resRec[i] = raster[i];
						} else {
							NkH264Transform::Dequant4x4(raster, deq, c.qp, c.wsl4[3]);
							NkH264Transform::Inverse4x4(deq, resRec);
						}
						for (int32 r = 0; r < 4; ++r)
							for (int32 col = 0; col < 4; ++col)
								c.Y[(usize)(py + y4 + r) * c.lumaW + px + x4 + col] =
									ClampU8(predY[(y4 + r) * 16 + (x4 + col)] + resRec[r * 4 + col]);
					}
				}

				DecodeChromaResidualCabac(c, cab, mbX, mbY, cbpChroma, cPred, 0); // inter -> defaut cbf = 0
				return true;
			}

			// Macrobloc INTER B en CABAC. mbType 0..22 (0 = B_Direct_16x16, 22 = B_8x8).
			// `skip` : B_Skip = B_Direct_16x16 sans aucun residu.
			bool DecodeMbCabacB(NkDecCtx &c, NkCabacMb &cab, int32 mbX, int32 mbY, int32 mbType, bool skip) {
				const int32 px = mbX * 16, py = mbY * 16;
				const int32 gbx = mbX * 4, gby = mbY * 4;
				const int32 mbIdx = mbY * cab.mbW + mbX;
				uint8 predY[256], cPred[2][64];
				const NkBPartInfo info = skip ? BMbTypeInfo(0) : BMbTypeInfo(mbType);
				// noSubMbPartSizeLessThan8x8Flag (autorise la transformée 8x8 inter, profil High).
				bool noSub8 = true;

				// Les grilles |mvd| ne servent qu'aux partitions codees : le Direct n'en code aucune.
				ClearMvdGrid(c, c.L[0], mbX, mbY);
				ClearMvdGrid(c, c.L[1], mbX, mbY);
				// ⚠️ Init du champ de mouvement du MB courant a "non utilise" (ref=-1, mv=0) pour LES
				// DEUX listes. Sinon, dans un B_8x8, un sous-bloc qui n'utilise pas une liste garde le
				// ref4/mv4 PERIME du MB precedent a cette position -> la prediction MV d'un sous-bloc
				// VOISIN (meme MB) qui interroge cette liste lit une valeur fausse -> MV finale fausse.
				for (int32 l = 0; l < 2; ++l)
					for (int32 y = 0; y < 4; ++y)
						for (int32 x = 0; x < 4; ++x) {
							const int32 gi = (gby + y) * c.nzW + (gbx + x);
							c.L[l].ref4[gi] = -1;
							c.L[l].mvx4[gi] = 0;
							c.L[l].mvy4[gi] = 0;
						}

				// direct4 : marque les blocs Direct AVANT de lire les ref_idx (leur contexte exclut un
				// voisin Direct). Tout le MB si B_Skip/Direct_16x16 ; sinon rien (les sous-blocs Direct
				// d'un B_8x8 sont marques plus bas, une fois les sub_mb_type connus).
				if (c.direct4)
					for (int32 y = 0; y < 4; ++y)
						for (int32 x = 0; x < 4; ++x)
							c.direct4[(gby + y) * c.nzW + (gbx + x)] = info.direct ? 1 : 0;

				if (info.direct) { // B_Skip / B_Direct_16x16 : tout le MB est deduit
					int32 dref[2], dmv[2][2];
					bool zero8[4];
					PredDirectSpatial(c, mbX, mbY, dref, dmv, zero8);
					for (int32 i8 = 0; i8 < 4; ++i8)
						ApplyDirect8x8(c, mbX, mbY, i8, dref, dmv, zero8[i8], predY, cPred);
				} else if (mbType == 22) { // B_8x8 : chaque 8x8 a son sub_mb_type
					int32 sub[4];
					for (int32 b = 0; b < 4; ++b)
						sub[b] = DecodeSubMbTypeBCabac(cab);
					NkBPartInfo si[4];
					for (int32 b = 0; b < 4; ++b) {
						si[b] = BSubMbTypeInfo(sub[b]);
						// §7.4.5.2 : un sous-bloc non-Direct de plus d'une partition -> < 8x8 ; un
						// B_Direct_8x8 impose < 8x8 SAUF si direct_8x8_inference_flag.
						if (si[b].direct) {
							if (!c.directInference)
								noSub8 = false;
						} else if (si[b].nParts > 1)
							noSub8 = false;
					}
					// Marque les sous-blocs Direct AVANT les ref_idx (contexte des voisins internes).
					if (c.direct4)
						for (int32 b = 0; b < 4; ++b) {
							const int32 sbx = (b & 1) * 2, sby = (b >> 1) * 2;
							for (int32 y = 0; y < 2; ++y)
								for (int32 x = 0; x < 2; ++x)
									c.direct4[(gby + sby + y) * c.nzW + (gbx + sbx + x)] = si[b].direct ? 1 : 0;
						}
					// Tous les ref_idx (L0 puis L1) AVANT tous les mvd — ordre de la reference.
					// Sous-blocs Direct calcules + stockes + compenses ICI, AVANT ref/mvd (comme la reference
					// ff_h264_pred_direct_motion qui precede les ref_idx). Sinon un sous-bloc CODE ayant un
					// voisin Direct dans le meme MB predirait sa MV sur un champ de mouvement encore vide.
					{
						bool anyDirect = false;
						for (int32 b = 0; b < 4; ++b)
							anyDirect = anyDirect || si[b].direct;
						if (anyDirect) {
							int32 dref[2], dmv[2][2];
							bool zero8[4];
							PredDirectSpatial(c, mbX, mbY, dref, dmv, zero8);
							for (int32 b = 0; b < 4; ++b)
								if (si[b].direct)
									ApplyDirect8x8(c, mbX, mbY, b, dref, dmv, zero8[b], predY, cPred);
						}
					}
					int32 ri[2][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
					for (int32 l = 0; l < 2; ++l)
						for (int32 b = 0; b < 4; ++b) {
							const bool use = (l == 0) ? si[b].l0[0] : si[b].l1[0];
							const int32 sbx = (b & 1) * 2, sby = (b >> 1) * 2;
							if (si[b].direct || !use) {
								ri[l][b] = -1;
								continue;
							}
							ri[l][b] = (c.L[l].numRefActive > 1)
										   ? DecodeRefIdxCabac(cab, c, c.L[l], gbx + sbx, gby + sby, true)
										   : 0;
							if (ri[l][b] < 0)
								return false;
							StoreRef4(c, c.L[l], gbx + sbx, gby + sby, 2, 2, ri[l][b]);
						}
					// Position (en blocs 4x4, dans le MB) de la sous-partition sp d'un 8x8.
					auto subOff = [&](int32 b, int32 sp, const NkBPartInfo &sinf, int32 &ox, int32 &oy) {
						ox = (b & 1) * 2;
						oy = (b >> 1) * 2;
						if (sinf.nParts == 2) {
							if (sinf.ph == 1)
								oy += sp; // 8x4
							else
								ox += sp; // 4x8
						} else if (sinf.nParts == 4) {
							ox += (sp & 1);
							oy += (sp >> 1);
						}
					};
					// mvd LISTE-EXTERNE (toute la L0 puis toute la L1), block puis sous-partition, en
					// SAUTANT les blocs Direct -- exactement l'ordre de la reference (sinon desync).
					int32 mvSub[2][4][4][2] = {{{{0}}}}; // [list][block][subpart][xy]
					for (int32 l = 0; l < 2; ++l)
						for (int32 b = 0; b < 4; ++b) {
							if (si[b].direct)
								continue;
							const bool use = (l == 0) ? si[b].l0[0] : si[b].l1[0];
							if (!use)
								continue;
							for (int32 sp = 0; sp < si[b].nParts; ++sp) {
								int32 ox, oy;
								subOff(b, sp, si[b], ox, oy);
								int32 pmx, pmy;
								PredMvPart(c, c.L[l], gbx + ox, gby + oy, si[b].pw, 3, 0, ri[l][b], pmx, pmy);
								const int32 ax0 = (gbx + ox > 0) ? c.L[l].mvdx4[(gby + oy) * c.nzW + gbx + ox - 1] : 0;
								const int32 ax1 = (gby + oy > 0) ? c.L[l].mvdx4[(gby + oy - 1) * c.nzW + gbx + ox] : 0;
								const int32 ay0 = (gbx + ox > 0) ? c.L[l].mvdy4[(gby + oy) * c.nzW + gbx + ox - 1] : 0;
								const int32 ay1 = (gby + oy > 0) ? c.L[l].mvdy4[(gby + oy - 1) * c.nzW + gbx + ox] : 0;
								int32 ax, ay;
								const int32 dx = DecodeMvdCabac(cab, kCtxMvd0, ax0 + ax1, ax);
								const int32 dy = DecodeMvdCabac(cab, kCtxMvd1, ay0 + ay1, ay);
								if (dx == kMvdOverflow || dy == kMvdOverflow)
									return false;
								mvSub[l][b][sp][0] = pmx + dx;
								mvSub[l][b][sp][1] = pmy + dy;
								StoreMvd4(c, c.L[l], gbx + ox, gby + oy, si[b].pw, si[b].ph, ax, ay);
								StoreMv4(c, c.L[l], gbx + ox, gby + oy, si[b].pw, si[b].ph, mvSub[l][b][sp][0],
										 mvSub[l][b][sp][1], ri[l][b]);
							}
						}
					// Compensation (2e passage) : SEULEMENT les sous-blocs codes (les Direct ont deja
					// ete compenses plus haut, avant ref/mvd).
					for (int32 b = 0; b < 4; ++b) {
						if (si[b].direct)
							continue;
						for (int32 sp = 0; sp < si[b].nParts; ++sp) {
							int32 ox, oy;
							subOff(b, sp, si[b], ox, oy);
							McPartB(c, mbX, mbY, ox, oy, si[b].pw, si[b].ph, si[b].l0[0], si[b].l1[0],
									si[b].l0[0] ? ri[0][b] : 0, si[b].l1[0] ? ri[1][b] : 0, mvSub[0][b][sp][0],
									mvSub[0][b][sp][1], mvSub[1][b][sp][0], mvSub[1][b][sp][1], predY, cPred);
						}
					}
				} else { // 16x16 / 16x8 / 8x16, avec une direction par partition
					const int32 nP = info.nParts;
					const int32 shape = (nP == 1) ? 0 : (info.ph == 2 ? 1 : 2); // 0=16x16,1=16x8,2=8x16
					int32 ri[2][2] = {{0, 0}, {0, 0}};
					for (int32 l = 0; l < 2; ++l)
						for (int32 p = 0; p < nP; ++p) {
							const bool use = (l == 0) ? info.l0[p] : info.l1[p];
							const int32 ox = (shape == 2) ? p * 2 : 0, oy = (shape == 1) ? p * 2 : 0;
							if (!use) {
								ri[l][p] = -1;
								StoreRef4(c, c.L[l], gbx + ox, gby + oy, info.pw, info.ph, -1);
								continue;
							}
							ri[l][p] = (c.L[l].numRefActive > 1)
										   ? DecodeRefIdxCabac(cab, c, c.L[l], gbx + ox, gby + oy, true)
										   : 0;
							if (ri[l][p] < 0)
								return false;
							StoreRef4(c, c.L[l], gbx + ox, gby + oy, info.pw, info.ph, ri[l][p]);
						}
					// ⚠️ ORDRE : les mvd se lisent LISTE-EXTERNE (toute la L0 puis toute la L1), comme la
					// reference — PAS partition-externe. Sinon desync des que 2 partitions/listes ont un
					// mvd non nul. La MV de chaque partition est stockee des sa lecture (prediction des
					// suivantes de la MEME liste), la compensation se fait dans un 2e passage.
					int32 mvPart[2][2][2] = {{{0, 0}, {0, 0}}, {{0, 0}, {0, 0}}}; // [list][part][xy]
					for (int32 l = 0; l < 2; ++l)
						for (int32 p = 0; p < nP; ++p) {
							const bool use = (l == 0) ? info.l0[p] : info.l1[p];
							if (!use)
								continue;
							const int32 ox = (shape == 2) ? p * 2 : 0, oy = (shape == 1) ? p * 2 : 0;
							int32 pmx, pmy;
							PredMvPart(c, c.L[l], gbx + ox, gby + oy, info.pw, shape, p, ri[l][p], pmx, pmy);
							const int32 ax0 = (gbx + ox > 0) ? c.L[l].mvdx4[(gby + oy) * c.nzW + gbx + ox - 1] : 0;
							const int32 ax1 = (gby + oy > 0) ? c.L[l].mvdx4[(gby + oy - 1) * c.nzW + gbx + ox] : 0;
							const int32 ay0 = (gbx + ox > 0) ? c.L[l].mvdy4[(gby + oy) * c.nzW + gbx + ox - 1] : 0;
							const int32 ay1 = (gby + oy > 0) ? c.L[l].mvdy4[(gby + oy - 1) * c.nzW + gbx + ox] : 0;
							int32 ax, ay;
							const int32 dx = DecodeMvdCabac(cab, kCtxMvd0, ax0 + ax1, ax);
							const int32 dy = DecodeMvdCabac(cab, kCtxMvd1, ay0 + ay1, ay);
							if (dx == kMvdOverflow || dy == kMvdOverflow)
								return false;
							mvPart[l][p][0] = pmx + dx;
							mvPart[l][p][1] = pmy + dy;
							StoreMvd4(c, c.L[l], gbx + ox, gby + oy, info.pw, info.ph, ax, ay);
							StoreMv4(c, c.L[l], gbx + ox, gby + oy, info.pw, info.ph, mvPart[l][p][0], mvPart[l][p][1],
									 ri[l][p]);
						}
					for (int32 p = 0; p < nP; ++p) {
						const int32 ox = (shape == 2) ? p * 2 : 0, oy = (shape == 1) ? p * 2 : 0;
						McPartB(c, mbX, mbY, ox, oy, info.pw, info.ph, info.l0[p], info.l1[p],
								info.l0[p] ? ri[0][p] : 0, info.l1[p] ? ri[1][p] : 0, mvPart[0][p][0], mvPart[0][p][1],
								mvPart[1][p][0], mvPart[1][p][1], predY, cPred);
					}
				}

				// Grilles voisines. Un B_Direct/B_Skip compte comme "Direct" pour le ctx de mb_type.
				cab.mbTypeClass[(uint64)mbIdx] = 1;
				cab.chromaModeMb[(uint64)mbIdx] = 0;
				cab.mbSkipMb[(uint64)mbIdx] = skip ? 1 : 0;
				cab.mbDirectMb[(uint64)mbIdx] = info.direct ? 1 : 0;
				c.mb16x16OrIntra[mbIdx] = (info.nParts == 1) ? 1 : 0;

				if (skip) { // B_Skip : aucun residu, aucun cbp, aucun mb_qp_delta
					cab.cbpLumaMb[(uint64)mbIdx] = 0;
					cab.cbpChromaMb[(uint64)mbIdx] = 0;
					cab.lumaDcCodedMb[(uint64)mbIdx] = 0;
					cab.chromaDcCodedMb[(uint64)mbIdx] = 0;
					cab.prevQpDeltaNonZero = 0;
					for (int32 y = 0; y < 4; ++y)
						for (int32 x = 0; x < 4; ++x)
							c.lumaNz[(mbY * 4 + y) * c.nzW + (mbX * 4 + x)] = 0;
					for (int32 y = 0; y < 2; ++y)
						for (int32 x = 0; x < 2; ++x) {
							c.chromaNz0[(mbY * 2 + y) * c.cnzW + (mbX * 2 + x)] = 0;
							c.chromaNz1[(mbY * 2 + y) * c.cnzW + (mbX * 2 + x)] = 0;
						}
					for (int32 y = 0; y < 16; ++y)
						for (int32 x = 0; x < 16; ++x)
							c.Y[(usize)(py + y) * c.lumaW + px + x] = predY[y * 16 + x];
					for (int32 comp = 0; comp < 2; ++comp) {
						uint8 *rec = (comp == 0) ? c.Cb : c.Cr;
						for (int32 y = 0; y < 8; ++y)
							for (int32 x = 0; x < 8; ++x)
								rec[(usize)(mbY * 8 + y) * c.chromaW + mbX * 8 + x] = cPred[comp][y * 8 + x];
					}
					return true;
				}

				const int32 lumaCbp = DecodeCbpLumaCabac(cab, mbX, mbY);
				const int32 cbpChroma = DecodeCbpChromaCabac(cab, mbX, mbY);
				cab.cbpLumaMb[(uint64)mbIdx] = lumaCbp;
				cab.cbpChromaMb[(uint64)mbIdx] = cbpChroma;
				// transform_size_8x8_flag (inter B, profil High) : après le CBP. Condition B-specifique
				// (§7.3.5) : mb_type != B_Direct_16x16 OU direct_8x8_inference_flag.
				int32 t8 = 0;
				if (c.transform8x8Mode && lumaCbp > 0 && noSub8 && (!info.direct || c.directInference))
					t8 = DecodeTransform8x8FlagCabac(cab, mbX, mbY);
				cab.transform8x8Mb[(uint64)mbIdx] = t8;
				if (c.transform8x8Mb)
					c.transform8x8Mb[mbIdx] = (uint8)t8;
				if (lumaCbp || cbpChroma)
					c.qp = (c.qp + DecodeMbQpDeltaCabac(cab) + 52) % 52;
				else
					cab.prevQpDeltaNonZero = 0;

				// Residu luma (cat 2). MB inter -> defaut cbf d'un voisin INDISPONIBLE = 0.
				const int32 bx0 = mbX * 4, by0 = mbY * 4;
				if (t8) {
					for (int32 i8 = 0; i8 < 4; ++i8) {
						const int32 bx8 = (i8 & 1) * 8, by8 = (i8 >> 1) * 8;
						const int32 bx4 = bx0 + (i8 & 1) * 2, by4 = by0 + (i8 >> 1) * 2;
						int32 raster[64] = {0};
						int32 tc = 0;
						if (lumaCbp & (1 << i8)) // pas de coded_block_flag en 4:2:0 (inféré à 1)
							tc = DecodeResidualCabac8x8(cab, raster);
						for (int32 dy = 0; dy < 2; ++dy)
							for (int32 dx = 0; dx < 2; ++dx)
								c.lumaNz[(by4 + dy) * c.nzW + (bx4 + dx)] = tc;
						int32 deq[64], resRec[64];
						if (c.TsBypass()) { // lossless inter : résidu direct (pas de cumul en inter)
							for (int32 i = 0; i < 64; ++i)
								resRec[i] = raster[i];
						} else {
							NkH264Transform::Dequant8x8(raster, deq, c.qp, c.wsl8[1]);
							NkH264Transform::Inverse8x8(deq, resRec);
						}
						for (int32 r = 0; r < 8; ++r)
							for (int32 col = 0; col < 8; ++col)
								c.Y[(usize)(py + by8 + r) * c.lumaW + px + bx8 + col] =
									ClampU8((int32)predY[(by8 + r) * 16 + (bx8 + col)] + resRec[r * 8 + col]);
					}
				} else {
					for (int32 blk = 0; blk < 16; ++blk) {
						int32 x4, y4;
						LumaBlk(blk, x4, y4);
						const int32 bx = bx0 + x4 / 4, by = by0 + y4 / 4;
						int32 raster[16] = {0};
						int32 tc = 0;
						if (lumaCbp & (1 << (blk >> 2))) {
							const int32 cbfA = (bx > 0) ? (c.lumaNz[by * c.nzW + (bx - 1)] > 0 ? 1 : 0) : 0;
							const int32 cbfB = (by > 0) ? (c.lumaNz[(by - 1) * c.nzW + bx] > 0 ? 1 : 0) : 0;
							tc = DecodeResidualCabac(cab, 2, cbfA, cbfB, 0, raster);
						}
						c.lumaNz[by * c.nzW + bx] = tc;
						int32 deq[16], resRec[16];
						if (c.TsBypass()) { // lossless inter : résidu direct (pas de cumul en inter)
							for (int32 i = 0; i < 16; ++i)
								resRec[i] = raster[i];
						} else {
							NkH264Transform::Dequant4x4(raster, deq, c.qp, c.wsl4[3]);
							NkH264Transform::Inverse4x4(deq, resRec);
						}
						for (int32 r = 0; r < 4; ++r)
							for (int32 col = 0; col < 4; ++col)
								c.Y[(usize)(py + y4 + r) * c.lumaW + px + x4 + col] =
									ClampU8(predY[(y4 + r) * 16 + (x4 + col)] + resRec[r * 4 + col]);
					}
				}
				DecodeChromaResidualCabac(c, cab, mbX, mbY, cbpChroma, cPred, 0);
				return true;
			}
