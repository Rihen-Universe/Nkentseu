/**
 * @file NkH264IntraDecoderCabac.inl
 * @brief Décodeur H.264 : macroblocs sautés et inter P en CAVLC, filtre de déblocage, puis les éléments de
 *        syntaxe CABAC (types de macroblocs, modes, CBP, delta de QP, références, mvd, résidus 4x4 et 8x8).
 * @note Morceau de NkH264IntraDecoder.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       anonyme de nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

			// Grilles nz=0 + i4mode=DC d'un MB (skip / inter).
			void ClearMbNz(NkDecCtx &c, int32 mbX, int32 mbY) {
				const int32 bx0 = mbX * 4, by0 = mbY * 4;
				for (int32 by = by0; by < by0 + 4; ++by)
					for (int32 bx = bx0; bx < bx0 + 4; ++bx) {
						c.lumaNz[by * c.nzW + bx] = 0;
						c.i4mode[by * c.nzW + bx] = 2;
					}
				const int32 cbx0 = mbX * 2, cby0 = mbY * 2;
				for (int32 by = cby0; by < cby0 + 2; ++by)
					for (int32 bx = cbx0; bx < cbx0 + 2; ++bx) {
						c.chromaNz0[by * c.cnzW + bx] = 0;
						c.chromaNz1[by * c.cnzW + bx] = 0;
					}
			}

			// --- P_Skip : compensation au MV de skip, aucun résidu ---
			void DecodeMbSkip(NkDecCtx &c, int32 mbX, int32 mbY) {
				const NkRefList &L = c.L[0]; // P : une seule liste de references

				const int32 px = mbX * 16, py = mbY * 16, cpx = mbX * 8, cpy = mbY * 8;
				int32 smx, smy;
				SkipMv(c, mbX, mbY, smx, smy);
				uint8 predY[256], cp[64];
				McLumaRect(c, L, px, py, 0, 0, 16, 16, smx, smy, predY);
				for (int32 y = 0; y < 16; ++y)
					for (int32 x = 0; x < 16; ++x)
						c.Y[(usize)(py + y) * c.lumaW + px + x] = predY[y * 16 + x];
				McChromaRect(c, L, 0, cpx, cpy, 0, 0, 8, 8, smx, smy, cp);
				for (int32 y = 0; y < 8; ++y)
					for (int32 x = 0; x < 8; ++x)
						c.Cb[(usize)(cpy + y) * c.chromaW + cpx + x] = cp[y * 8 + x];
				McChromaRect(c, L, 1, cpx, cpy, 0, 0, 8, 8, smx, smy, cp);
				for (int32 y = 0; y < 8; ++y)
					for (int32 x = 0; x < 8; ++x)
						c.Cr[(usize)(cpy + y) * c.chromaW + cpx + x] = cp[y * 8 + x];
				ClearMbNz(c, mbX, mbY);
				StoreMv4(c, L, mbX * 4, mbY * 4, 4, 4, smx, smy, 0); // P_Skip -> référence 0
			}

			// --- Macrobloc inter P : partitions 16x16 / 16x8 / 8x16 / 8x8(+sous-mb) ---
			bool DecodeMbInterP(NkDecCtx &c, NkH264BitReader &br, int32 mbX, int32 mbY, int32 mbType) {
				const NkRefList &L = c.L[0]; // P : une seule liste de references

				const int32 px = mbX * 16, py = mbY * 16, cpx = mbX * 8, cpy = mbY * 8;
				const int32 gbx = mbX * 4, gby = mbY * 4;
				uint8 predY[256], cPred[2][64];

				// Compense une partition (bx4,by4 = coin 4x4 ; pw4/ph4 = taille 4x4) + stocke MV/refIdx.
				auto doPart = [&](int32 bx4, int32 by4, int32 pw4, int32 ph4, int32 mvx, int32 mvy, int32 ri) {
					McLumaRect(c, L, px + bx4 * 4, py + by4 * 4, bx4 * 4, by4 * 4, pw4 * 4, ph4 * 4, mvx, mvy, predY,
							   ri);
					McChromaRect(c, L, 0, cpx + bx4 * 2, cpy + by4 * 2, bx4 * 2, by4 * 2, pw4 * 2, ph4 * 2, mvx, mvy,
								 cPred[0], ri);
					McChromaRect(c, L, 1, cpx + bx4 * 2, cpy + by4 * 2, bx4 * 2, by4 * 2, pw4 * 2, ph4 * 2, mvx, mvy,
								 cPred[1], ri);
					StoreMv4(c, L, gbx + bx4, gby + by4, pw4, ph4, mvx, mvy, ri);
				};

				// Lit un ref_idx_l0 (te(v)) : range = numRefActive-1. range==0 -> 0 (non codé) ;
				// range==1 -> 1 bit inversé ; range>1 -> ue(v). (H.264 §9.1.1)
				const bool readRef = (L.numRefActive > 1);
				auto readRefIdx = [&]() -> int32 {
					if (!readRef)
						return 0;
					if (L.numRefActive == 2)
						return 1 - (int32)br.U1();
					return (int32)br.UE();
				};

				if (mbType == 0) { // P_L0_16x16 : 1 ref_idx puis 1 mvd
					const int32 ri = readRefIdx();
					int32 pmx, pmy;
					PredMvPart(c, L, gbx, gby, 4, 0, 0, ri, pmx, pmy);
					doPart(0, 0, 4, 4, pmx + br.SE(), pmy + br.SE(), ri);
				} else if (mbType == 1) { // P_L0_L0_16x8 : ref_idx[0..1] puis mvd[0..1]
					const int32 ri0 = readRefIdx(), ri1 = readRefIdx();
					const int32 ri[2] = {ri0, ri1};
					for (int32 part = 0; part < 2; ++part) {
						const int32 by4 = part * 2;
						int32 pmx, pmy;
						PredMvPart(c, L, gbx, gby + by4, 4, 1, part, ri[part], pmx, pmy);
						doPart(0, by4, 4, 2, pmx + br.SE(), pmy + br.SE(), ri[part]);
					}
				} else if (mbType == 2) { // P_L0_L0_8x16 : ref_idx[0..1] puis mvd[0..1]
					const int32 ri0 = readRefIdx(), ri1 = readRefIdx();
					const int32 ri[2] = {ri0, ri1};
					for (int32 part = 0; part < 2; ++part) {
						const int32 bx4 = part * 2;
						int32 pmx, pmy;
						PredMvPart(c, L, gbx + bx4, gby, 2, 2, part, ri[part], pmx, pmy);
						doPart(bx4, 0, 2, 4, pmx + br.SE(), pmy + br.SE(), ri[part]);
					}
				} else { // P_8x8 (3) / P_8x8ref0 (4)
					int32 subType[4];
					for (int32 b = 0; b < 4; ++b)
						subType[b] = (int32)br.UE();
					// ref_idx_l0 : UN par partition 8x8 (ordre : tous avant les MVs). P_8x8ref0 -> toujours 0.
					int32 ri[4] = {0, 0, 0, 0};
					if (mbType == 3)
						for (int32 b = 0; b < 4; ++b)
							ri[b] = readRefIdx();
					for (int32 b = 0; b < 4; ++b) {
						const int32 sbx = (b & 1) * 2, sby = (b >> 1) * 2;
						int32 pmx, pmy;
						if (subType[b] == 0) { // 8x8
							PredMvPart(c, L, gbx + sbx, gby + sby, 2, 3, 0, ri[b], pmx, pmy);
							doPart(sbx, sby, 2, 2, pmx + br.SE(), pmy + br.SE(), ri[b]);
						} else if (subType[b] == 1) { // 8x4
							for (int32 sp = 0; sp < 2; ++sp) {
								PredMvPart(c, L, gbx + sbx, gby + sby + sp, 2, 3, 0, ri[b], pmx, pmy);
								doPart(sbx, sby + sp, 2, 1, pmx + br.SE(), pmy + br.SE(), ri[b]);
							}
						} else if (subType[b] == 2) { // 4x8
							for (int32 sp = 0; sp < 2; ++sp) {
								PredMvPart(c, L, gbx + sbx + sp, gby + sby, 1, 3, 0, ri[b], pmx, pmy);
								doPart(sbx + sp, sby, 1, 2, pmx + br.SE(), pmy + br.SE(), ri[b]);
							}
						} else { // 4x4
							for (int32 sp = 0; sp < 4; ++sp) {
								const int32 pbx = sbx + (sp & 1), pby = sby + (sp >> 1);
								PredMvPart(c, L, gbx + pbx, gby + pby, 1, 3, 0, ri[b], pmx, pmy);
								doPart(pbx, pby, 1, 1, pmx + br.SE(), pmy + br.SE(), ri[b]);
							}
						}
					}
				}

				const int32 codeNum = (int32)br.UE();
				if (codeNum >= 48)
					return false;
				const int32 cbp = kCbpInter[codeNum];
				const int32 lumaCbp = cbp & 15, cbpChroma = cbp >> 4;
				if (cbp > 0)
					c.qp = (c.qp + br.SE() + 52) % 52;
				// ⚠️ Une B pourrait lire cette image comme co-localisee (forme = granularite du test
				// "bloc immobile" de son Direct spatial). P_L0_16x16 -> 16x16 ; les autres -> non.
				if (c.mb16x16OrIntra)
					c.mb16x16OrIntra[mbY * c.mbW + mbX] = (mbType == 0) ? 1 : 0;

				const int32 bx0 = mbX * 4, by0 = mbY * 4;
				for (int32 blk = 0; blk < 16; ++blk) {
					int32 x4, y4;
					LumaBlk(blk, x4, y4);
					const int32 bx = bx0 + x4 / 4, by = by0 + y4 / 4;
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
					NkH264Transform::Dequant4x4(raster, deq, c.qp, c.wsl4[3]);
					NkH264Transform::Inverse4x4(deq, resRec);
					for (int32 r = 0; r < 4; ++r)
						for (int32 col = 0; col < 4; ++col)
							c.Y[(usize)(py + y4 + r) * c.lumaW + px + x4 + col] =
								ClampU8(predY[(y4 + r) * 16 + (x4 + col)] + resRec[r * 4 + col]);
				}

				DecodeChromaResidual(c, br, mbX, mbY, cbpChroma, cPred, false);
				for (int32 by = by0; by < by0 + 4; ++by)
					for (int32 bx = bx0; bx < bx0 + 4; ++bx)
						c.i4mode[by * c.nzW + bx] = 2;
				return true;
			}

			// --- Déblocage (§8.7) : tables + filtres (copie de l'encodeur) ---
			const int32 kAlpha[52] = {0,  0,  0,  0,  0,  0,  0,   0,	0,	 0,	  0,   0,	0,	 0,	  0,   0,  4,  4,
									  5,  6,  7,  8,  9,  10, 12,  13,	15,	 17,  20,  22,	25,	 28,  32,  36, 40, 45,
									  50, 56, 63, 71, 80, 90, 101, 113, 127, 144, 162, 182, 203, 226, 255, 255};
			const int32 kBeta[52] = {0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0, 2,	2,
									 2,	 3,	 3,	 3,	 3,	 4,	 4,	 4,	 6,	 6,	 7,	 7,	 8,	 8,	 9,	 9, 10, 10,
									 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16, 17, 17, 18, 18};
			// Table 8-18 (tc0 par indexA x bS 1..3) — EXTRAITE PROGRAMMATIQUEMENT de la référence
			// (l'ancienne transcription manuelle était décalée d'un cran à partir de indexA~21 :
			// ±1 de tc -> ±1 de delta au clamp -> résidu chroma/luma fin au déblocage).
			const int32 kTc0[52][3] = {
				{0, 0, 0},	 {0, 0, 0},	   {0, 0, 0},	 {0, 0, 0},	  {0, 0, 0},  {0, 0, 0},  {0, 0, 0},   {0, 0, 0},
				{0, 0, 0},	 {0, 0, 0},	   {0, 0, 0},	 {0, 0, 0},	  {0, 0, 0},  {0, 0, 0},  {0, 0, 0},   {0, 0, 0},
				{0, 0, 0},	 {0, 0, 1},	   {0, 0, 1},	 {0, 0, 1},	  {0, 0, 1},  {0, 1, 1},  {0, 1, 1},   {1, 1, 1},
				{1, 1, 1},	 {1, 1, 1},	   {1, 1, 1},	 {1, 1, 2},	  {1, 1, 2},  {1, 1, 2},  {1, 1, 2},   {1, 2, 3},
				{1, 2, 3},	 {2, 2, 3},	   {2, 2, 4},	 {2, 3, 4},	  {2, 3, 4},  {3, 3, 5},  {3, 4, 6},   {3, 4, 6},
				{4, 5, 7},	 {4, 5, 8},	   {4, 6, 9},	 {5, 7, 10},  {6, 8, 11}, {6, 8, 13}, {7, 10, 14}, {8, 11, 16},
				{9, 12, 18}, {10, 13, 20}, {11, 15, 23}, {13, 17, 25}};

			void FiltLuma(uint8 *q, int32 d, int32 alpha, int32 beta, int32 bS, int32 tc0) {
				const int32 p0 = q[-d], p1 = q[-2 * d], p2 = q[-3 * d], p3 = q[-4 * d];
				const int32 Q0 = q[0], Q1 = q[d], Q2 = q[2 * d], Q3 = q[3 * d];
				const int32 dpq = p0 - Q0 < 0 ? Q0 - p0 : p0 - Q0;
				if (dpq >= alpha || (p1 - p0 < 0 ? p0 - p1 : p1 - p0) >= beta ||
					(Q1 - Q0 < 0 ? Q0 - Q1 : Q1 - Q0) >= beta)
					return;
				const int32 ap = p2 - p0 < 0 ? p0 - p2 : p2 - p0;
				const int32 aq = Q2 - Q0 < 0 ? Q0 - Q2 : Q2 - Q0;
				if (bS < 4) {
					const int32 tc = tc0 + (ap < beta ? 1 : 0) + (aq < beta ? 1 : 0);
					const int32 delta = Clamp(((Q0 - p0) * 4 + (p1 - Q1) + 4) >> 3, -tc, tc);
					q[-d] = ClampU8(p0 + delta);
					q[0] = ClampU8(Q0 - delta);
					if (ap < beta)
						q[-2 * d] = (uint8)(p1 + Clamp((p2 + ((p0 + Q0 + 1) >> 1) - 2 * p1) >> 1, -tc0, tc0));
					if (aq < beta)
						q[d] = (uint8)(Q1 + Clamp((Q2 + ((p0 + Q0 + 1) >> 1) - 2 * Q1) >> 1, -tc0, tc0));
				} else {
					const int32 thr = (alpha >> 2) + 2;
					if (ap < beta && dpq < thr) {
						q[-d] = (uint8)((p2 + 2 * p1 + 2 * p0 + 2 * Q0 + Q1 + 4) >> 3);
						q[-2 * d] = (uint8)((p2 + p1 + p0 + Q0 + 2) >> 2);
						q[-3 * d] = (uint8)((2 * p3 + 3 * p2 + p1 + p0 + Q0 + 4) >> 3);
					} else {
						q[-d] = (uint8)((2 * p1 + p0 + Q1 + 2) >> 2);
					}
					if (aq < beta && dpq < thr) {
						q[0] = (uint8)((Q2 + 2 * Q1 + 2 * Q0 + 2 * p0 + p1 + 4) >> 3);
						q[d] = (uint8)((Q2 + Q1 + Q0 + p0 + 2) >> 2);
						q[2 * d] = (uint8)((2 * Q3 + 3 * Q2 + Q1 + Q0 + p0 + 4) >> 3);
					} else {
						q[0] = (uint8)((2 * Q1 + Q0 + p1 + 2) >> 2);
					}
				}
			}

			void FiltChroma(uint8 *q, int32 d, int32 alpha, int32 beta, int32 bS, int32 tc0) {
				const int32 p1 = q[-2 * d], p0 = q[-d], Q0 = q[0], Q1 = q[d];
				if ((p0 - Q0 < 0 ? Q0 - p0 : p0 - Q0) >= alpha || (p1 - p0 < 0 ? p0 - p1 : p1 - p0) >= beta ||
					(Q1 - Q0 < 0 ? Q0 - Q1 : Q1 - Q0) >= beta)
					return;
				if (bS < 4) {
					const int32 tc = tc0 + 1;
					const int32 delta = Clamp(((Q0 - p0) * 4 + (p1 - Q1) + 4) >> 3, -tc, tc);
					q[-d] = ClampU8(p0 + delta);
					q[0] = ClampU8(Q0 - delta);
				} else {
					q[-d] = (uint8)((2 * p1 + p0 + Q1 + 2) >> 2);
					q[0] = (uint8)((2 * Q1 + Q0 + p1 + 2) >> 2);
				}
			}

			// Déblocage §8.7 (intra ET inter) : bS calculé par segment 4x4.
			//   intra impliqué -> 4 (bord MB) / 3 (interne) ; inter -> 2 (coeff nz) / 1 (Δmv≥1pel) / 0.
			// (10/12/2026) mbSlice / sliceDb (facultatifs) : tranche de chaque MB, et par tranche s
			// {idc, alphaOff, betaOff} en sliceDb[3s..3s+2] ; nuls = réglages uniques alphaOff / betaOff.
			void Deblock(NkDecCtx &c, const int32 *mbQp, int32 alphaOff, int32 betaOff, bool isB,
						 const int32 *mbSlice = nullptr, const int32 *sliceDb = nullptr) {
				const int32 mbW = c.mbW, nzW = c.nzW;
				int32 alpha, beta, tc0;
				auto lumaEdge = [&](int32 qPav, int32 bS) {
					const int32 ia = Clamp(qPav + alphaOff, 0, 51), ib = Clamp(qPav + betaOff, 0, 51);
					alpha = kAlpha[ia];
					beta = kBeta[ib];
					tc0 = (bS < 4) ? kTc0[ia][bS - 1] : 0;
				};
				auto chromaQpOf = [&](int32 lumaQp) {
					return NkH264Transform::ChromaQp(Clamp(lumaQp + c.chromaQpOffset, 0, 51));
				};
				// Identifiant d'IMAGE (POC) de la liste l d'un bloc 4x4, ou -1 si la liste est inutilisee.
				// Deux blocs qui referencent la MEME image ont le meme POC, meme via des listes differentes.
				auto pocOf = [&](int32 l, int32 x, int32 y) -> int32 {
					const int32 r = c.L[l].ref4[y * nzW + x];
					return (r >= 0) ? c.L[l].poc[r] : -1;
				};
				// |Δmv| >= 4 (1 pel en quart-pel) entre deux blocs, pour un couple de listes (lq, lp).
				auto mvFar = [&](int32 lq, int32 qx, int32 qy, int32 lp, int32 px, int32 py) -> bool {
					const int32 dx = c.L[lq].mvx4[qy * nzW + qx] - c.L[lp].mvx4[py * nzW + px];
					const int32 dy = c.L[lq].mvy4[qy * nzW + qx] - c.L[lp].mvy4[py * nzW + px];
					return (dx <= -4 || dx >= 4) || (dy <= -4 || dy >= 4);
				};
				// Force de bord entre les blocs 4x4 q(qx,qy) et p(px,py) ; mbB = bord de MB. (§8.7.2.1)
				auto bsOf = [&](int32 qx, int32 qy, int32 px, int32 py, bool mbB) -> int32 {
					// Intra impliqué (une ref < 0 sur les DEUX listes = bloc intra/non decode).
					const bool qInter = c.L[0].ref4[qy * nzW + qx] >= 0 || c.L[1].ref4[qy * nzW + qx] >= 0;
					const bool pInter = c.L[0].ref4[py * nzW + px] >= 0 || c.L[1].ref4[py * nzW + px] >= 0;
					if (!qInter || !pInter)
						return mbB ? 4 : 3;
					if (c.lumaNz[qy * nzW + qx] > 0 || c.lumaNz[py * nzW + px] > 0)
						return 2;
					// Blocs inter, aucun coefficient : comparer refs (par IMAGE) + MV. (miroir de check_mv)
					const int32 q0 = pocOf(0, qx, qy), q1 = pocOf(1, qx, qy);
					const int32 p0 = pocOf(0, px, py), p1 = pocOf(1, px, py);
					// Appariement direct L0<->L0, L1<->L1.
					bool v = (q0 != p0);
					if (!v && q0 != -1)
						v = mvFar(0, qx, qy, 0, px, py);
					if (isB) {
						if (!v)
							v = (q1 != p1) || (q1 != -1 && mvFar(1, qx, qy, 1, px, py));
						if (v) {
							// L'appariement direct diffère : essayer l'appariement CROISE L0<->L1.
							if (q0 != p1 || q1 != p0)
								return 1;
							return (mvFar(0, qx, qy, 1, px, py) || mvFar(1, qx, qy, 0, px, py)) ? 1 : 0;
						}
					}
					return v ? 1 : 0;
				};

				for (int32 mbY = 0; mbY < c.mbH; ++mbY)
					for (int32 mbX = 0; mbX < mbW; ++mbX) {
						const int32 cur = mbY * mbW + mbX;
						// (10/12/2026) Tranches multiples : chaque MB se filtre avec les
						// réglages de SA tranche (§8.7 : disable_deblocking_filter_idc et décalages sont par
						// tranche) ; idc 1 = MB non filtré ; idc 2 = pas de filtre sur un bord de MB qui touche
						// une autre tranche. Sans table (CABAC, tranche unique) : réglages passés en paramètre.
						bool leftEdge = mbX > 0, topEdge = mbY > 0;
						if (mbSlice && sliceDb && mbSlice[cur] >= 0) {
							const int32 s = mbSlice[cur];
							if (sliceDb[3 * s] == 1)
								continue;
							alphaOff = sliceDb[3 * s + 1];
							betaOff = sliceDb[3 * s + 2];
							if (sliceDb[3 * s] == 2) {
								leftEdge = leftEdge && mbSlice[cur - 1] == s;
								topEdge = topEdge && mbSlice[cur - mbW] == s;
							}
						}
						const int32 qpQ = mbQp[cur];
						// MB en transformée 8x8 (profil High) : les arêtes internes 4x4 (e=1,3) ne sont PAS
						// filtrées — il n'y a pas de bord de transformée à x=4/12 ni y=4/12 (§8.7.1).
						const bool c8x8 = c.transform8x8Mb && c.transform8x8Mb[cur];
						// Luma bords verticaux (par segment de 4 lignes).
						for (int32 e = 0; e < 4; ++e) {
							if (e == 0 && !leftEdge)
								continue;
							if (c8x8 && (e & 1))
								continue;
							const int32 x = mbX * 16 + e * 4;
							const int32 qPav = (e == 0) ? ((mbQp[cur - 1] + qpQ + 1) >> 1) : qpQ;
							for (int32 seg = 0; seg < 4; ++seg) {
								const int32 qx = mbX * 4 + e, qy = mbY * 4 + seg;
								const int32 pxx = (e == 0) ? (mbX * 4 - 1) : (mbX * 4 + e - 1);
								const int32 bS = bsOf(qx, qy, pxx, qy, e == 0);
								if (!bS)
									continue;
								lumaEdge(qPav, bS);
								for (int32 r = 0; r < 4; ++r)
									FiltLuma(&c.Y[(usize)(mbY * 16 + seg * 4 + r) * c.lumaW + x], 1, alpha, beta, bS,
											 tc0);
							}
						}
						// Luma bords horizontaux.
						for (int32 e = 0; e < 4; ++e) {
							if (e == 0 && !topEdge)
								continue;
							if (c8x8 && (e & 1))
								continue;
							const int32 y = mbY * 16 + e * 4;
							const int32 qPav = (e == 0) ? ((mbQp[cur - mbW] + qpQ + 1) >> 1) : qpQ;
							for (int32 seg = 0; seg < 4; ++seg) {
								const int32 qx = mbX * 4 + seg, qy = mbY * 4 + e;
								const int32 pyy = (e == 0) ? (mbY * 4 - 1) : (mbY * 4 + e - 1);
								const int32 bS = bsOf(qx, qy, qx, pyy, e == 0);
								if (!bS)
									continue;
								lumaEdge(qPav, bS);
								for (int32 col = 0; col < 4; ++col)
									FiltLuma(&c.Y[(usize)y * c.lumaW + mbX * 16 + seg * 4 + col], c.lumaW, alpha, beta,
											 bS, tc0);
							}
						}
						// Chroma 4:2:0 : bords ec=0/1 (↔ luma e=0/2) ; bS repris du segment luma cr/2.
						// bS/α/β/tc0 sont dérivés de la grille LUMA → IDENTIQUES pour Cb et Cr, et constants
						// sur les 2 lignes chroma d'un segment. Calculés UNE fois par arête (au lieu de
						// 4×), puis appliqués aux deux plans (plans indépendants → même ordre par plan).
						const int32 qpcQ = chromaQpOf(qpQ);
						// Bords verticaux chroma.
						for (int32 ec = 0; ec < 2; ++ec) {
							if (ec == 0 && !leftEdge)
								continue;
							const int32 e = ec * 2, cx = mbX * 8 + ec * 4;
							const int32 qPavC = (ec == 0) ? ((chromaQpOf(mbQp[cur - 1]) + qpcQ + 1) >> 1) : qpcQ;
							const int32 pxx = (e == 0) ? (mbX * 4 - 1) : (mbX * 4 + e - 1);
							for (int32 seg = 0; seg < 4; ++seg) {
								const int32 qx = mbX * 4 + e, qy = mbY * 4 + seg;
								const int32 bS = bsOf(qx, qy, pxx, qy, e == 0);
								if (!bS)
									continue;
								lumaEdge(qPavC, bS);
								for (int32 sub = 0; sub < 2; ++sub) {
									const int32 cr = seg * 2 + sub;
									FiltChroma(&c.Cb[(usize)(mbY * 8 + cr) * c.chromaW + cx], 1, alpha, beta, bS, tc0);
									FiltChroma(&c.Cr[(usize)(mbY * 8 + cr) * c.chromaW + cx], 1, alpha, beta, bS, tc0);
								}
							}
						}
						// Bords horizontaux chroma.
						for (int32 ec = 0; ec < 2; ++ec) {
							if (ec == 0 && !topEdge)
								continue;
							const int32 e = ec * 2, cy = mbY * 8 + ec * 4;
							const int32 qPavC = (ec == 0) ? ((chromaQpOf(mbQp[cur - mbW]) + qpcQ + 1) >> 1) : qpcQ;
							const int32 pyy = (e == 0) ? (mbY * 4 - 1) : (mbY * 4 + e - 1);
							for (int32 seg = 0; seg < 4; ++seg) {
								const int32 qx = mbX * 4 + seg, qy = mbY * 4 + e;
								const int32 bS = bsOf(qx, qy, qx, pyy, e == 0);
								if (!bS)
									continue;
								lumaEdge(qPavC, bS);
								for (int32 sub = 0; sub < 2; ++sub) {
									const int32 cc = seg * 2 + sub;
									FiltChroma(&c.Cb[(usize)cy * c.chromaW + mbX * 8 + cc], c.chromaW, alpha, beta, bS,
											   tc0);
									FiltChroma(&c.Cr[(usize)cy * c.chromaW + mbX * 8 + cc], c.chromaW, alpha, beta, bS,
											   tc0);
								}
							}
						}
					}
			}

			// ═══════════════════════════════════════════════════════════════════════
			// CABAC (profils Main/High) — brique C : couche macrobloc.
			// Réutilise Predict*/Inverse*/DecCtx ; ne remplace QUE l'entropie CAVLC.
			// Offsets ctxIdx = Table 9-11 du standard ; init = kCabacInitI/PB (brique B).
			// ═══════════════════════════════════════════════════════════════════════

			// Table 9-11 : ctxIdxOffset par élément de syntaxe (les indices utiles).
			enum : int32 {
				kCtxMbTypeSI = 0,	   // mb_type (SI) 0..2
				kCtxMbTypeI = 3,	   // mb_type (I) 3..10
				kCtxMbSkipP = 11,	   // mb_skip_flag (P/SP) 11..13
				kCtxMbTypePpre = 14,   // mb_type (P) préfixe 14..16
				kCtxMbTypePsuf = 17,   // mb_type (P) suffixe 17..20
				kCtxSubMbTypeP = 21,   // sub_mb_type (P) 21..23
				kCtxMbSkipB = 24,	   // mb_skip_flag (B) 24..26 (= 11 + 13)
				kCtxMbTypeB = 27,	   // mb_type (B) prefixe 27..35
				kCtxMbTypeBIntra = 32, // mb_type (B) : echappement intra (intraSlice=0)
				kCtxSubMbTypeB = 36,   // sub_mb_type (B) 36..39
				kCtxMvd0 = 40,		   // mvd_l0[][][0] (x) 40..46
				kCtxMvd1 = 47,		   // mvd_l0[][][1] (y) 47..53
				kCtxRefIdx = 54,	   // ref_idx_l0 54..59
				kCtxMbQpDelta = 60,	   // mb_qp_delta 60..63
				kCtxIntraChroma = 64,  // intra_chroma_pred_mode 64..67
				kCtxPrevIntra4 = 68,   // prev_intra4x4_pred_mode_flag 68
				kCtxRemIntra4 = 69,	   // rem_intra4x4_pred_mode 69
				kCtxCbpLuma = 73,	   // coded_block_pattern (luma) 73..76
				kCtxCbpChroma = 77,	   // coded_block_pattern (chroma) 77..84
				kCtxCbf = 85,		   // coded_block_flag 85..104 (+1012.. High)
				kCtxSig = 105,		   // significant_coeff_flag 105..165
				kCtxLast = 166,		   // last_significant_coeff_flag 166..226
				kCtxCoeffAbs = 227,	   // coeff_abs_level_minus1 227..275
				kCtxEndOfSlice = 276,  // end_of_slice_flag (terminaison)
				// ── Profil High (transformée 8x8) ──
				kCtxTransform8x8 = 399, // transform_size_8x8_flag 399..401
				kCtxSig8x8 = 402,		// significant_coeff_flag 8x8 (frame) 402..416 (15 ctx)
				kCtxLast8x8 = 417,		// last_significant_coeff_flag 8x8 (frame) 417..425 (9 ctx)
				kCtxCoeffAbs8x8 = 426,	// coeff_abs_level_minus1 8x8 426..435 (10 ctx)
			};

			// Décodeur CABAC au niveau macrobloc : moteur + 1024 contextes + grilles voisines.
			struct NkCabacMb {
					NkCabacEngine e;
					NkCabacCtx ctx[1024];
					// Grilles voisines (par MB) pour les ctxIdxInc dépendants du voisinage.
					NkVector<int32> mbTypeClass;	 // -1 indispo, 0 I_NxN, 1 I_16x16/inter (par MB)
					NkVector<int32> cbpLumaMb;		 // CodedBlockPatternLuma par MB (4 bits)
					NkVector<int32> cbpChromaMb;	 // CodedBlockPatternChroma par MB
					NkVector<int32> chromaModeMb;	 // intra_chroma_pred_mode par MB
					NkVector<int32> lumaDcCodedMb;	 // cbf luma DC (I_16x16) par MB, pour le contexte cbf DC
					NkVector<int32> chromaDcCodedMb; // cbf chroma DC par MB (bit0=Cb, bit1=Cr)
					NkVector<int32> mbSkipMb;		 // 1 si le MB est P_Skip/B_Skip (ctx de mb_skip_flag)
					NkVector<int32> mbDirectMb;		 // 1 si le MB est B_Direct/B_Skip (ctx du 1er bin mb_type B)
					NkVector<int32> transform8x8Mb;	 // 1 si transform_size_8x8_flag (ctx du flag, §9.3.3.1.1.10)
					int32 mbW = 0;
					int32 prevQpDeltaNonZero = 0;

					void InitSlice(int32 nbMbW, int32 nbMbH, int32 sliceQp, bool isI, int32 cabacInitIdc) {
						mbW = nbMbW;
						const int32 n = nbMbW * nbMbH;
						mbTypeClass.Resize((uint64)n);
						cbpLumaMb.Resize((uint64)n);
						cbpChromaMb.Resize((uint64)n);
						chromaModeMb.Resize((uint64)n);
						lumaDcCodedMb.Resize((uint64)n);
						chromaDcCodedMb.Resize((uint64)n);
						mbSkipMb.Resize((uint64)n);
						mbDirectMb.Resize((uint64)n);
						transform8x8Mb.Resize((uint64)n);
						for (int32 i = 0; i < n; ++i) {
							mbTypeClass[(uint64)i] = -1;
							cbpLumaMb[(uint64)i] = 0;
							cbpChromaMb[(uint64)i] = 0;
							chromaModeMb[(uint64)i] = 0;
							lumaDcCodedMb[(uint64)i] = 0;
							chromaDcCodedMb[(uint64)i] = 0;
							mbSkipMb[(uint64)i] = 0;
							mbDirectMb[(uint64)i] = 0;
							transform8x8Mb[(uint64)i] = 0;
						}
						prevQpDeltaNonZero = 0;
						// Init des 1024 contextes depuis la table normative (I ou variante P/B).
						if (isI)
							NkCabacInitContexts(ctx, kCabacInitI, 1024, sliceQp);
						else
							NkCabacInitContexts(ctx, kCabacInitPB[cabacInitIdc], 1024, sliceQp);
					}

					// Décode un bin régulier au contexte ctxIdxOffset+ctxIdxInc.
					uint32 Bin(int32 ctxIdx) {
						return e.DecodeDecision(ctx[ctxIdx]);
					}

					uint32 Bypass() {
						return e.DecodeBypass();
					}

					uint32 Terminate() {
						return e.DecodeTerminate();
					}

					// Binarisation Unary tronquée (TU) de max cMax, contextes ctxIdxOffset+inc(bin).
					// incFn(binIdx) -> ctxIdxInc. Renvoie la valeur.
					template <typename F> int32 DecodeTU(int32 cMax, F incFn) {
						int32 v = 0;
						while (v < cMax) {
							if (Bin(incFn(v)) == 0)
								break;
							++v;
						}
						return v;
					}

					// Exp-Golomb d'ordre k EN CONTOURNEMENT (suffixe UEGk, §9.3.2.3).
					int32 DecodeBypassEGk(int32 k) {
						int32 value = 0;
						// Préfixe unaire (bits à 1) tant que le seuil est atteint.
						while (Bypass() == 1) {
							value += (1 << k);
							++k;
							if (k > 30)
								break;
						}
						// Suffixe : k bits.
						while (k-- > 0)
							value += (int32)(Bypass() << k);
						return value;
					}

					// Signe en contournement (§9.3.3.2.3) : renvoie +val ou -val selon le bit.
					int32 BypassSign(int32 val) {
						return Bypass() ? -val : val;
					}
			};

			// ── Decodeurs de syntaxe CABAC (miroir exact de la reference H.264) ───────

			// mb_type intra generique. `ctxBase` = 3 (I-slice, intraSlice=1) ou 17 (suffixe intra d'une
			// P-slice, intraSlice=0). ⚠️ Quand intraSlice=0, la reference REUTILISE certains contextes
			// (state[2] deux fois, state[3] deux fois) : ce n'est PAS un simple decalage d'offset.
			int32 DecodeMbTypeIntraCabac(NkCabacMb &cab, int32 ctxBase, int32 intraSlice, int32 mbX, int32 mbY) {
				int32 base = ctxBase;
				if (intraSlice) {
					const int32 idx = mbY * cab.mbW + mbX;
					int32 ctx = 0;
					const int32 clsA = (mbX > 0) ? cab.mbTypeClass[(uint64)(idx - 1)] : -1;
					const int32 clsB = (mbY > 0) ? cab.mbTypeClass[(uint64)(idx - cab.mbW)] : -1;
					if (clsA > 0)
						++ctx; // voisin gauche I_16x16/PCM (pas I_NxN, dispo)
					if (clsB > 0)
						++ctx;
					if (cab.Bin(base + ctx) == 0)
						return 0; // I_NxN
					base += 2;
				} else {
					if (cab.Bin(base) == 0)
						return 0; // I_NxN
				}
				if (cab.Terminate())
					return 25; // I_PCM
				int32 mbType = 1;
				mbType += 12 * (int32)cab.Bin(base + 1);					 // cbp_luma != 0
				if (cab.Bin(base + 2))										 // cbp_chroma present
					mbType += 4 + 4 * (int32)cab.Bin(base + 2 + intraSlice); // cbp_chroma == 2 ? 2 : 1
				mbType += 2 * (int32)cab.Bin(base + 3 + intraSlice);		 // pred mode (bit haut)
				mbType += (int32)cab.Bin(base + 3 + 2 * intraSlice);		 // pred mode (bit bas)
				return mbType;
			}

			// mb_type (I-slice) : 0=I_NxN(I_4x4) ; 1..24=I_16x16 ; 25=I_PCM. (ctxIdxOffset 3)
			int32 DecodeMbTypeICabac(NkCabacMb &cab, int32 mbX, int32 mbY) {
				return DecodeMbTypeIntraCabac(cab, kCtxMbTypeI, 1, mbX, mbY);
			}

			// prev_intra4x4_pred_mode_flag + rem_intra4x4_pred_mode -> mode intra 4x4 final.
			int32 DecodeIntra4x4ModeCabac(NkCabacMb &cab, int32 predMode) {
				if (cab.Bin(kCtxPrevIntra4)) // flag : utilise la prediction
					return predMode;
				int32 mode = (int32)cab.Bin(kCtxRemIntra4);
				mode += 2 * (int32)cab.Bin(kCtxRemIntra4);
				mode += 4 * (int32)cab.Bin(kCtxRemIntra4);
				return mode + (mode >= predMode ? 1 : 0);
			}

			// intra_chroma_pred_mode (0..3). (ctxIdxOffset 64)
			int32 DecodeChromaModeCabac(NkCabacMb &cab, int32 mbX, int32 mbY) {
				const int32 idx = mbY * cab.mbW + mbX;
				int32 ctx = 0;
				if (mbX > 0 && cab.mbTypeClass[(uint64)(idx - 1)] >= 0 && cab.chromaModeMb[(uint64)(idx - 1)] != 0)
					++ctx;
				if (mbY > 0 && cab.mbTypeClass[(uint64)(idx - cab.mbW)] >= 0 &&
					cab.chromaModeMb[(uint64)(idx - cab.mbW)] != 0)
					++ctx;
				if (cab.Bin(kCtxIntraChroma + ctx) == 0)
					return 0;
				if (cab.Bin(kCtxIntraChroma + 3) == 0)
					return 1;
				if (cab.Bin(kCtxIntraChroma + 3) == 0)
					return 2;
				return 3;
			}

			// coded_block_pattern luma (4 bits, un par 8x8). (ctxIdxOffset 73)
			int32 DecodeCbpLumaCabac(NkCabacMb &cab, int32 mbX, int32 mbY) {
				const int32 idx = mbY * cab.mbW + mbX;
				const int32 cbpA =
					(mbX > 0 && cab.mbTypeClass[(uint64)(idx - 1)] >= 0) ? cab.cbpLumaMb[(uint64)(idx - 1)] : 0x0F;
				const int32 cbpB = (mbY > 0 && cab.mbTypeClass[(uint64)(idx - cab.mbW)] >= 0)
									   ? cab.cbpLumaMb[(uint64)(idx - cab.mbW)]
									   : 0x0F;
				int32 cbp = 0, ctx;
				ctx = !(cbpA & 0x02) + 2 * !(cbpB & 0x04);
				cbp += (int32)cab.Bin(kCtxCbpLuma + ctx);
				ctx = !(cbp & 0x01) + 2 * !(cbpB & 0x08);
				cbp += (int32)cab.Bin(kCtxCbpLuma + ctx) << 1;
				ctx = !(cbpA & 0x08) + 2 * !(cbp & 0x01);
				cbp += (int32)cab.Bin(kCtxCbpLuma + ctx) << 2;
				ctx = !(cbp & 0x04) + 2 * !(cbp & 0x02);
				cbp += (int32)cab.Bin(kCtxCbpLuma + ctx) << 3;
				return cbp;
			}

			// coded_block_pattern chroma (0/1/2). (ctxIdxOffset 77)
			int32 DecodeCbpChromaCabac(NkCabacMb &cab, int32 mbX, int32 mbY) {
				const int32 idx = mbY * cab.mbW + mbX;
				const int32 cbpA =
					(mbX > 0 && cab.mbTypeClass[(uint64)(idx - 1)] >= 0) ? cab.cbpChromaMb[(uint64)(idx - 1)] : 0;
				const int32 cbpB = (mbY > 0 && cab.mbTypeClass[(uint64)(idx - cab.mbW)] >= 0)
									   ? cab.cbpChromaMb[(uint64)(idx - cab.mbW)]
									   : 0;
				int32 ctx = 0;
				if (cbpA > 0)
					++ctx;
				if (cbpB > 0)
					ctx += 2;
				if (cab.Bin(kCtxCbpChroma + ctx) == 0)
					return 0;
				ctx = 4;
				if (cbpA == 2)
					++ctx;
				if (cbpB == 2)
					ctx += 2;
				return 1 + (int32)cab.Bin(kCtxCbpChroma + ctx);
			}

			// mb_qp_delta -> valeur signee. (ctxIdxOffset 60)
			int32 DecodeMbQpDeltaCabac(NkCabacMb &cab) {
				int32 ctx = cab.prevQpDeltaNonZero ? 1 : 0;
				if (cab.Bin(kCtxMbQpDelta + ctx) == 0) {
					cab.prevQpDeltaNonZero = 0;
					return 0;
				}
				int32 val = 1;
				ctx = 2;
				while (cab.Bin(kCtxMbQpDelta + ctx) && val < 128) {
					++val;
					ctx = 3;
				}
				cab.prevQpDeltaNonZero = 1;
				// Mapping unaire -> signe : 1,2,3,... -> +1,-1,+2,-2,...
				return (val & 1) ? ((val + 1) >> 1) : -(val >> 1);
			}

			// ── Syntaxe P-slice ───────────────────────────────────────────────────────

			// mb_skip_flag (P). ctxIdxInc = (A dispo && non-skip) + (B dispo && non-skip). (offset 11)
			int32 DecodeMbSkipCabac(NkCabacMb &cab, int32 mbX, int32 mbY) {
				const int32 idx = mbY * cab.mbW + mbX;
				int32 ctx = 0;
				if (mbX > 0 && cab.mbTypeClass[(uint64)(idx - 1)] >= 0 && !cab.mbSkipMb[(uint64)(idx - 1)])
					++ctx;
				if (mbY > 0 && cab.mbTypeClass[(uint64)(idx - cab.mbW)] >= 0 && !cab.mbSkipMb[(uint64)(idx - cab.mbW)])
					++ctx;
				return (int32)cab.Bin(kCtxMbSkipP + ctx);
			}

			// mb_type (P). Renvoie le type P 0..3 (0=P_L0_16x16, 1=P_16x8, 2=P_8x16, 3=P_8x8) ; si le MB
			// est en fait intra, pose isIntra=true et renvoie le mb_type intra (0..25). (offsets 14..17)
			int32 DecodeMbTypePCabac(NkCabacMb &cab, bool &isIntra) {
				isIntra = false;
				if (cab.Bin(kCtxMbTypePpre) == 0) {
					if (cab.Bin(kCtxMbTypePpre + 1) == 0)
						return 3 * (int32)cab.Bin(kCtxMbTypePpre + 2); // P_L0_16x16 (0) ou P_8x8 (3)
					return 2 - (int32)cab.Bin(kCtxMbTypePsuf);		   // P_8x16 (2) ou P_16x8 (1)
				}
				isIntra = true;
				return DecodeMbTypeIntraCabac(cab, kCtxMbTypePsuf, 0, 0, 0);
			}

			// ── Description d'un mb_type / sub_mb_type de B-slice ─────────────────────
			// Les B ont 23 mb_type et 13 sub_mb_type : chaque entree dit la GEOMETRIE des partitions
			// et, pour CHAQUE partition, de quelle(s) liste(s) elle predit (L0, L1 ou les deux = Bi).
			struct NkBPartInfo {
					int32 pw = 4, ph = 4;		 // taille de partition en blocs 4x4 (4x4=16x16, 4x2=16x8, 2x4=8x16)
					int32 nParts = 1;			 // 1, 2 ou 4
					bool direct = false;		 // B_Direct (le mouvement est DEDUIT, rien n'est code)
					bool l0[2] = {false, false}; // la partition p predit-elle depuis L0 ?
					bool l1[2] = {false, false}; // ... depuis L1 ? (les deux = bi-prediction)
			};

			// Table des 23 mb_type B (miroir de ff_h264_b_mb_type_info). Indices 0..22.
			NkBPartInfo BMbTypeInfo(int32 t) {
				NkBPartInfo b;
				if (t == 0) { // B_Direct_16x16
					b.direct = true;
					b.l0[0] = b.l1[0] = true;
					return b;
				}
				if (t <= 3) { // 1=B_L0_16x16, 2=B_L1_16x16, 3=B_Bi_16x16
					b.l0[0] = (t == 1 || t == 3);
					b.l1[0] = (t == 2 || t == 3);
					return b;
				}
				if (t == 22) { // B_8x8 : les 4 sous-blocs portent leur propre sub_mb_type
					b.pw = b.ph = 2;
					b.nParts = 4;
					return b;
				}
				// 4..21 : deux partitions 16x8 (t pair) ou 8x16 (t impair), avec les 9 combinaisons
				// de directions (L0/L1/Bi) x (L0/L1/Bi) — cf. ff_h264_b_mb_type_info.
				static const int32 kDir[18][2] = {
					{0, 0}, {0, 0}, // 4,5   : L0_L0
					{1, 1}, {1, 1}, // 6,7   : L1_L1
					{0, 1}, {0, 1}, // 8,9   : L0_L1
					{1, 0}, {1, 0}, // 10,11 : L1_L0
					{0, 2}, {0, 2}, // 12,13 : L0_Bi
					{1, 2}, {1, 2}, // 14,15 : L1_Bi
					{2, 0}, {2, 0}, // 16,17 : Bi_L0
					{2, 1}, {2, 1}, // 18,19 : Bi_L1
					{2, 2}, {2, 2}, // 20,21 : Bi_Bi
				};
				const int32 k = t - 4;
				const bool horiz = ((t & 1) == 0); // pair -> 16x8, impair -> 8x16
				b.pw = horiz ? 4 : 2;
				b.ph = horiz ? 2 : 4;
				b.nParts = 2;
				for (int32 p = 0; p < 2; ++p) {
					const int32 d = kDir[k][p];
					b.l0[p] = (d == 0 || d == 2);
					b.l1[p] = (d == 1 || d == 2);
				}
				return b;
			}

			// Table des 13 sub_mb_type B (miroir de ff_h264_b_sub_mb_type_info). Indices 0..12.
			NkBPartInfo BSubMbTypeInfo(int32 t) {
				NkBPartInfo b;
				static const int32 kGeo[13][3] = {
					// {pw, ph, nParts} en blocs 4x4, dans un 8x8
					{2, 2, 1}, // 0  B_Direct_8x8
					{2, 2, 1}, // 1  B_L0_8x8
					{2, 2, 1}, // 2  B_L1_8x8
					{2, 2, 1}, // 3  B_Bi_8x8
					{2, 1, 2}, // 4  B_L0_8x4
					{1, 2, 2}, // 5  B_L0_4x8
					{2, 1, 2}, // 6  B_L1_8x4
					{1, 2, 2}, // 7  B_L1_4x8
					{2, 1, 2}, // 8  B_Bi_8x4
					{1, 2, 2}, // 9  B_Bi_4x8
					{1, 1, 4}, // 10 B_L0_4x4
					{1, 1, 4}, // 11 B_L1_4x4
					{1, 1, 4}, // 12 B_Bi_4x4
				};
				static const int32 kDir[13] = {2, 0, 1, 2, 0, 0, 1, 1, 2, 2, 0, 1, 2}; // 0=L0,1=L1,2=Bi
				b.pw = kGeo[t][0];
				b.ph = kGeo[t][1];
				b.nParts = kGeo[t][2];
				b.direct = (t == 0);
				const int32 d = kDir[t];
				b.l0[0] = (d == 0 || d == 2);
				b.l1[0] = (d == 1 || d == 2);
				b.l0[1] = b.l0[0];
				b.l1[1] = b.l1[0];
				return b;
			}

			// mb_skip_flag (B) : meme derivation qu'en P mais offset 24 (= 11 + 13).
			int32 DecodeMbSkipBCabac(NkCabacMb &cab, int32 mbX, int32 mbY) {
				const int32 idx = mbY * cab.mbW + mbX;
				int32 ctx = 0;
				if (mbX > 0 && cab.mbTypeClass[(uint64)(idx - 1)] >= 0 && !cab.mbSkipMb[(uint64)(idx - 1)])
					++ctx;
				if (mbY > 0 && cab.mbTypeClass[(uint64)(idx - cab.mbW)] >= 0 && !cab.mbSkipMb[(uint64)(idx - cab.mbW)])
					++ctx;
				return (int32)cab.Bin(kCtxMbSkipB + ctx);
			}

			// mb_type (B). Renvoie 0..22 ; si le MB est intra, pose isIntra et renvoie le mb_type intra.
			// ctxIdxInc du 1er bin = nombre de voisins dispo qui ne sont PAS Direct. (offsets 27..35)
			int32 DecodeMbTypeBCabac(NkCabacMb &cab, int32 mbX, int32 mbY, bool &isIntra) {
				isIntra = false;
				const int32 idx = mbY * cab.mbW + mbX;
				int32 ctx = 0;
				if (mbX > 0 && cab.mbTypeClass[(uint64)(idx - 1)] >= 0 && !cab.mbDirectMb[(uint64)(idx - 1)])
					++ctx;
				if (mbY > 0 && cab.mbTypeClass[(uint64)(idx - cab.mbW)] >= 0 &&
					!cab.mbDirectMb[(uint64)(idx - cab.mbW)])
					++ctx;
				if (cab.Bin(kCtxMbTypeB + ctx) == 0)
					return 0; // B_Direct_16x16
				if (cab.Bin(kCtxMbTypeB + 3) == 0)
					return 1 + (int32)cab.Bin(kCtxMbTypeB + 5); // B_L0_16x16 / B_L1_16x16
				int32 bits = (int32)cab.Bin(kCtxMbTypeB + 4) << 3;
				bits += (int32)cab.Bin(kCtxMbTypeB + 5) << 2;
				bits += (int32)cab.Bin(kCtxMbTypeB + 5) << 1;
				bits += (int32)cab.Bin(kCtxMbTypeB + 5);
				if (bits < 8)
					return bits + 3; // B_Bi_16x16 .. B_L1_L0_16x8
				if (bits == 13) {
					isIntra = true;
					return DecodeMbTypeIntraCabac(cab, kCtxMbTypeBIntra, 0, 0, 0);
				}
				if (bits == 14)
					return 11; // B_L1_L0_8x16
				if (bits == 15)
					return 22; // B_8x8
				bits = (bits << 1) + (int32)cab.Bin(kCtxMbTypeB + 5);
				return bits - 4; // B_L0_Bi_* .. B_Bi_Bi_*
			}

			// sub_mb_type (B) : 0..12. (offsets 36..39)
			int32 DecodeSubMbTypeBCabac(NkCabacMb &cab) {
				if (cab.Bin(kCtxSubMbTypeB) == 0)
					return 0; // B_Direct_8x8
				if (cab.Bin(kCtxSubMbTypeB + 1) == 0)
					return 1 + (int32)cab.Bin(kCtxSubMbTypeB + 3); // B_L0_8x8 / B_L1_8x8
				int32 type = 3;
				if (cab.Bin(kCtxSubMbTypeB + 2)) {
					if (cab.Bin(kCtxSubMbTypeB + 3))
						return 11 + (int32)cab.Bin(kCtxSubMbTypeB + 3); // B_L1_4x4 / B_Bi_4x4
					type += 4;
				}
				type += 2 * (int32)cab.Bin(kCtxSubMbTypeB + 3);
				type += (int32)cab.Bin(kCtxSubMbTypeB + 3);
				return type;
			}

			// sub_mb_type (P) : 0=8x8, 1=8x4, 2=4x8, 3=4x4. (offset 21)
			// ⚠️ La polarite des bins n'est pas uniforme : bin(21)==1 -> 8x8 ; bin(22)==0 -> 8x4.
			int32 DecodeSubMbTypePCabac(NkCabacMb &cab) {
				if (cab.Bin(kCtxSubMbTypeP))
					return 0; // 8x8
				if (cab.Bin(kCtxSubMbTypeP + 1) == 0)
					return 1; // 8x4
				if (cab.Bin(kCtxSubMbTypeP + 2))
					return 2; // 4x8
				return 3;	  // 4x4
			}

			// ref_idx_l0. ctxIdxInc = (refA > 0) + 2*(refB > 0) ; unaire, puis ctx = (ctx>>2)+4. (offset 54)
			int32 DecodeRefIdxCabac(NkCabacMb &cab, const NkDecCtx &c, const NkRefList &L, int32 bx, int32 by,
									bool isB = false) {
				const int32 refA = (bx > 0) ? L.ref4[by * c.nzW + (bx - 1)] : -1;
				const int32 refB = (by > 0) ? L.ref4[(by - 1) * c.nzW + bx] : -1;
				// ⚠️ B-slices : un voisin DIRECT ne contribue PAS au contexte, meme si sa reference
				// est > 0 (§9.3.3.1.1.6, condition direct_cache de la reference). En P, direct4 est nul.
				const bool dirA = isB && c.direct4 && bx > 0 && c.direct4[by * c.nzW + (bx - 1)] != 0;
				const bool dirB = isB && c.direct4 && by > 0 && c.direct4[(by - 1) * c.nzW + bx] != 0;
				int32 ctx = 0;
				if (refA > 0 && !dirA)
					++ctx;
				if (refB > 0 && !dirB)
					ctx += 2;
				int32 ref = 0;
				while (cab.Bin(kCtxRefIdx + ctx)) {
					++ref;
					ctx = (ctx >> 2) + 4;
					if (ref >= 32)
						return -1;
				}
				return ref;
			}

			// Sentinelle de debordement de mvd (flux corrompu) — hors de toute plage de MV legale.
			const int32 kMvdOverflow = 0x7FFFFFFF;

			// mvd (une composante). `ctxBase` = 40 (x) ou 47 (y). amvd = |mvd_A| + |mvd_B| (grille 4x4).
			// Prefixe TU(9) puis echappement UEG3, signe en contournement. `absOut` = |mvd| borne a 70
			// (valeur a stocker dans la grille pour les voisins). (§9.3.3.1.1.7)
			int32 DecodeMvdCabac(NkCabacMb &cab, int32 ctxBase, int32 amvd, int32 &absOut) {
				if (cab.Bin(ctxBase + (amvd > 2 ? 1 : 0) + (amvd > 32 ? 1 : 0)) == 0) {
					absOut = 0;
					return 0;
				}
				int32 mvd = 1;
				int32 ctx = ctxBase + 3;
				while (mvd < 9 && cab.Bin(ctx)) {
					if (mvd < 4)
						++ctx;
					++mvd;
				}
				if (mvd >= 9) {
					int32 k = 3;
					while (cab.Bypass()) {
						mvd += 1 << k;
						++k;
						if (k > 24) {
							absOut = 70;
							return kMvdOverflow; // debordement -> flux invalide
						}
					}
					while (k--)
						mvd += (int32)cab.Bypass() << k;
					absOut = mvd < 70 ? mvd : 70;
				} else
					absOut = mvd;
				return cab.Bypass() ? -mvd : mvd;
			}

			// ── Brique D : residus CABAC (coded_block_flag + significativite + niveaux) ──
			// cat = ctxBlockCat (0=I16DC,1=I16AC,2=Luma4x4,3=ChromaDC,4=ChromaAC).
			// cbfA/cbfB = indicateurs "code" des blocs voisins (pour le contexte cbf).
			// scanMode : 0 = 16 coeffs (Luma4x4 / I16DC) ; 1 = 15 AC ; 2 = 4 chroma DC.
			// out[] (pre-mis a zero) recoit les niveaux BRUTS en ordre RASTER (dequant ensuite).
			// Renvoie le nombre de coefficients non nuls (0 si cbf=0).
			int32 DecodeResidualCabac(NkCabacMb &cab, int32 cat, int32 cbfA, int32 cbfB, int32 scanMode, int32 *out) {
				static const int32 cbfBase[5] = {85, 89, 93, 97, 101};
				static const int32 sigBase[5] = {105, 120, 134, 149, 152};
				static const int32 lastBase[5] = {166, 181, 195, 210, 213};
				static const int32 absBase[5] = {227, 237, 247, 257, 266};
				// coded_block_flag.
				const int32 cbfCtx = cbfBase[cat] + (cbfA > 0 ? 1 : 0) + (cbfB > 0 ? 2 : 0);
				if (cab.Bin(cbfCtx) == 0)
					return 0;
				const int32 maxCoeff = (scanMode == 2) ? 4 : (scanMode == 1) ? 15 : 16;
				const int32 sb = sigBase[cat], lb = lastBase[cat], ab = absBase[cat];
				// Carte de significativite (§9.3.3.1.3).
				int32 index[16];
				int32 coeffCount = 0;
				int32 last;
				for (last = 0; last < maxCoeff - 1; ++last) {
					if (cab.Bin(sb + last)) {
						index[coeffCount++] = last;
						if (cab.Bin(lb + last)) {
							last = maxCoeff;
							break;
						}
					}
				}
				if (last == maxCoeff - 1)
					index[coeffCount++] = maxCoeff - 1;
				// Niveaux (machine a etat node_ctx, §9.3.3.1.1.7 + UEGk k=0 pour l'echappement).
				static const int32 level1ctx[8] = {1, 2, 3, 4, 0, 0, 0, 0};
				static const int32 gt1ctx[8] = {5, 5, 5, 5, 6, 7, 8, 9};
				static const int32 trans0[8] = {1, 2, 3, 3, 4, 5, 6, 7};
				static const int32 trans1[8] = {4, 4, 4, 4, 5, 6, 7, 7};
				int32 nodeCtx = 0;
				for (int32 k = coeffCount - 1; k >= 0; --k) {
					const int32 sp = index[k];
					const int32 rp = (scanMode == 2) ? sp : (scanMode == 1) ? kZigZag[sp + 1] : kZigZag[sp];
					int32 level;
					if (cab.Bin(ab + level1ctx[nodeCtx]) == 0) {
						nodeCtx = trans0[nodeCtx];
						level = 1;
					} else {
						int32 coeffAbs = 2;
						const int32 gctx = ab + gt1ctx[nodeCtx];
						nodeCtx = trans1[nodeCtx];
						while (coeffAbs < 15 && cab.Bin(gctx))
							++coeffAbs;
						if (coeffAbs >= 15) { // echappement Exp-Golomb ordre 0
							int32 j = 0;
							while (cab.Bypass() && j < 23)
								++j;
							coeffAbs = 1;
							while (j-- > 0)
								coeffAbs += coeffAbs + (int32)cab.Bypass();
							coeffAbs += 14;
						}
						level = coeffAbs;
					}
					out[rp] = cab.BypassSign(level);
				}
				return coeffCount;
			}

			// transform_size_8x8_flag (§9.3.3.1.1.10). ctxIdxInc = condTermA + condTermB, où
			// condTermN = 1 si le MB voisin N est dispo ET a transform_size_8x8_flag == 1. (offset 399)
			int32 DecodeTransform8x8FlagCabac(NkCabacMb &cab, int32 mbX, int32 mbY) {
				const int32 idx = mbY * cab.mbW + mbX;
				int32 ctx = 0;
				if (mbX > 0 && cab.mbTypeClass[(uint64)(idx - 1)] >= 0 && cab.transform8x8Mb[(uint64)(idx - 1)])
					++ctx;
				if (mbY > 0 && cab.mbTypeClass[(uint64)(idx - cab.mbW)] >= 0 &&
					cab.transform8x8Mb[(uint64)(idx - cab.mbW)])
					++ctx;
				return (int32)cab.Bin(kCtxTransform8x8 + ctx);
			}

			// Residu LUMA 8x8 CABAC (ctxBlockCat 5, profil High). En 4:2:0 (ChromaArrayType != 3) il n'y a
			// PAS de coded_block_flag pour le bloc 8x8 (il est inféré à 1) : l'appelant n'entre ici que si le
			// bit CBP du 8x8 est armé. La carte de significativité 8x8 utilise un MAPPING NON-LINÉAIRE des
			// contextes (Table 9-43, seulement 15 contextes sig / 9 last pour 63 positions). Les niveaux
			// réutilisent la même machine node_ctx que le 4x4 (offset 426). out[64] pré-mis à zéro (raster).
			int32 DecodeResidualCabac8x8(NkCabacMb &cab, int32 *out) {
				// ctxIdxMap significant_coeff_flag 8x8 (frame), levelListIdx 0..62 (Table 9-43).
				static const int32 sig8[63] = {0,  1,  2,  3,  4,  5,  5,  4, 4,  3,  3,  4,  4,  4,  5, 5,
											   4,  4,  4,  4,  3,  3,  6,  7, 7,  7,  8,  9,  10, 9,  8, 7,
											   7,  6,  11, 12, 13, 11, 6,  7, 8,  9,  14, 10, 9,  8,  6, 11,
											   12, 13, 11, 6,  9,  14, 10, 9, 11, 12, 13, 11, 14, 10, 12};
				// ctxIdxMap last_significant_coeff_flag 8x8 (frame), levelListIdx 0..62 (9 contextes : 0..8).
				// ⚠️ Table EXACTE de ffmpeg (cabac.c) : 15 uns puis 16 DEUX (idx 16..31), pas le motif
				// "régulier" du texte de la spec — le décalage à idx 16 est la clé de la bit-exactness.
				static const int32 last8[63] = {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2,
												2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4,
												4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7, 8, 8, 8};
				const int32 sb = kCtxSig8x8, lb = kCtxLast8x8, ab = kCtxCoeffAbs8x8;
				int32 index[64];
				int32 coeffCount = 0;
				int32 last;
				for (last = 0; last < 63; ++last) {
					if (cab.Bin(sb + sig8[last])) {
						index[coeffCount++] = last;
						if (cab.Bin(lb + last8[last])) {
							last = 64;
							break;
						}
					}
				}
				if (last == 63)
					index[coeffCount++] = 63;
				static const int32 level1ctx[8] = {1, 2, 3, 4, 0, 0, 0, 0};
				static const int32 gt1ctx[8] = {5, 5, 5, 5, 6, 7, 8, 9};
				static const int32 trans0[8] = {1, 2, 3, 3, 4, 5, 6, 7};
				static const int32 trans1[8] = {4, 4, 4, 4, 5, 6, 7, 7};
				int32 nodeCtx = 0;
				for (int32 k = coeffCount - 1; k >= 0; --k) {
					const int32 rp = kZigZag8x8[index[k]];
					int32 level;
					if (cab.Bin(ab + level1ctx[nodeCtx]) == 0) {
						nodeCtx = trans0[nodeCtx];
						level = 1;
					} else {
						int32 coeffAbs = 2;
						const int32 gctx = ab + gt1ctx[nodeCtx];
						nodeCtx = trans1[nodeCtx];
						while (coeffAbs < 15 && cab.Bin(gctx))
							++coeffAbs;
						if (coeffAbs >= 15) { // echappement Exp-Golomb ordre 0
							int32 j = 0;
							while (cab.Bypass() && j < 23)
								++j;
							coeffAbs = 1;
							while (j-- > 0)
								coeffAbs += coeffAbs + (int32)cab.Bypass();
							coeffAbs += 14;
						}
						level = coeffAbs;
					}
					out[rp] = cab.BypassSign(level);
				}
				return coeffCount;
			}
