// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKMedia/Codecs/Video/H264/NkH264Encoder.cpp — encodeur H.264 baseline (brique 2b).
// SPS/PPS + slice IDR (I) + macroblocs I_16×16 (prédiction V/H/DC) + résidu luma
// (DC Hadamard + AC 4×4) codé CAVLC + reconstruction pour la prédiction des voisins.
// Chroma : prédiction seule (CBP chroma = 0). Réécrit à la sauce Nkentseu.
// =============================================================================
#include "NKMedia/Codecs/Video/H264/NkH264Encoder.h"
#include "NKMedia/Codecs/Video/H264/NkH264Transform.h"
#include "NKMedia/Codecs/Video/H264/NkH264Cavlc.h"
#include "NKMemory/NKMemory.h"
#include "NKTime/NkChrono.h" // (23/10) les chronos du profil (EnableProfile)
#include "NKCore/NkAtomic.h"
#include "NKThreading/NkThreadPool.h" // (23/10) les tranches encodees en parallele

namespace nkentseu {
	namespace media {

		namespace {
			// (23/10) LES TRANCHES EN PARALLELE. Chaque fil encode UNE tranche (des rangees entieres de
			// macroblocs) ; la norme rend indisponible tout voisin d'une AUTRE tranche (§7.4.3 et §6.4.8) :
			// tlSliceTop est la premiere rangee de la tranche que CE fil encode (0 hors du parallele), et
			// chaque test « le voisin du dessus existe » la compare au lieu de 0. tlProfile : le profil de la tranche.
			thread_local int32 tlSliceTop = 0;
			thread_local NkH264Encoder::Profile *tlProfile = nullptr;

			threading::NkThreadPool &H264Pool() {
				static threading::NkThreadPool pool(0u); // 0 = les coeurs logiques
				return pool;
			}

			/// fn(0..count-1), sur `fils` fils au plus (le fil appelant compris), puis attend la fin de tous. Les
			/// indices sont pris DANS L'ORDRE (un indice n'est pris qu'apres tous ceux d'avant) : un indice peut donc
			/// attendre la progression d'un indice plus petit sans risque d'interblocage (le front d'onde du
			/// deblocage).
			template <typename F> void H264InParallel(int32 count, int32 threads, F &&fn) {
				const int32 helpers = (threads < count ? threads : count) - 1;
				if (helpers <= 0) {
					for (int32 i = 0; i < count; ++i)
						fn(i);
					return;
				}
				NkAtomic<int32> next(0), done(0), exited(0);
				auto work = [&]() {
					for (;;) {
						const int32 i = next.FetchAdd(1);
						if (i >= count)
							break;
						fn(i);
						done.FetchAdd(1);
					}
				};
				for (int32 h = 0; h < helpers; ++h)
					H264Pool().Enqueue([&work, &exited]() {
						work();
						exited.FetchAdd(1);
					});
				work();
				while (done.Load() < count || exited.Load() < helpers)
					NkChrono::YieldThread();
			}

			inline uint8 ClampU8(int32 v) {
				return (uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
			}

			inline int32 Clamp(int32 v, int32 lo, int32 hi) {
				return v < lo ? lo : (v > hi ? hi : v);
			}

			// Balayage zig-zag 4×4 (position raster pour chaque indice de scan).
			const int32 kZigZag[16] = {0, 1, 4, 8, 5, 2, 3, 6, 9, 12, 13, 10, 7, 11, 14, 15};

			// Position (x4,y4) en pixels du bloc luma 4×4 d'indice blkIdx (scan H.264 §6.4.3 :
			// Z-order des quatre 8×8, Z-order des quatre 4×4 dans chaque 8×8).
			inline void LumaBlk(int32 blkIdx, int32 &x4, int32 &y4) {
				const int32 b8 = blkIdx >> 2, b4 = blkIdx & 3;
				x4 = (b8 & 1) * 8 + (b4 & 1) * 4;
				y4 = (b8 >> 1) * 8 + (b4 >> 1) * 4;
			}

			// Contexte nC (§9.2.1) à partir des total_coeff voisins (grille), -1 = indisponible.
			inline int32 PredictNc(int32 nA, int32 nB) {
				if (nA >= 0 && nB >= 0)
					return (nA + nB + 1) >> 1;
				if (nA >= 0)
					return nA;
				if (nB >= 0)
					return nB;
				return 0;
			}

			// Disponibilité des échantillons haut-droite par bloc luma 4×4 (Z-scan) :
			// 2 = toujours (dans le MB, déjà décodé) ; 1 = dépend du MB au-dessus ; 3 = MB haut-droite ; 0 = jamais.
			const int32 kTrAvail[16] = {1, 1, 2, 0, 1, 3, 2, 0, 2, 2, 2, 0, 2, 0, 2, 0};

			// coded_block_pattern Intra (Table 9-4, ChromaArrayType 1/2) : codeNum → CBP.
			const int32 kCbpIntra[48] = {47, 31, 15, 0,	 23, 27, 29, 30, 7,	 11, 13, 14, 39, 43, 45, 46,
										 16, 3,	 5,	 10, 12, 19, 21, 26, 28, 35, 37, 42, 44, 1,	 2,	 4,
										 8,	 17, 18, 20, 24, 6,	 9,	 22, 25, 32, 33, 34, 36, 40, 38, 41};

			// coded_block_pattern Inter (Table 9-4, ChromaArrayType 1/2) : codeNum → CBP.
			const int32 kCbpInter[48] = {0,	 16, 1,	 2,	 4,	 8,	 32, 3,	 5,	 10, 12, 15, 47, 7,	 11, 13,
										 14, 6,	 9,	 31, 35, 37, 42, 44, 33, 34, 36, 40, 39, 43, 45, 46,
										 17, 18, 20, 24, 19, 21, 26, 28, 23, 27, 29, 30, 22, 25, 38, 41};

			// Prédiction Intra_4×4 (§8.3.1.2), mode 0..8. t[0..7] = haut + haut-droite, l[0..3] = gauche,
			// tl = coin. avt/avl = disponibilité haut/gauche (pour DC). Sort pred[16] (raster y*4+x).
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
					case 0: // Vertical
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x)
								P(y, x, t[x]);
						break;
					case 1: // Horizontal
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x)
								P(y, x, l[y]);
						break;
					case 2: { // DC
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
					case 3: // Diagonal Down-Left
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x) {
								const int32 i = x + y;
								P(y, x,
								  (x == 3 && y == 3) ? (t[6] + 3 * t[7] + 2) >> 2
													 : (t[i] + 2 * t[i + 1] + t[i + 2] + 2) >> 2);
							}
						break;
					case 4: // Diagonal Down-Right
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
					case 5: // Vertical-Right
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
					case 6: // Horizontal-Down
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
					case 7: // Vertical-Left
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x) {
								const int32 h = x + (y >> 1);
								if ((y & 1) == 0)
									P(y, x, (t[h] + t[h + 1] + 1) >> 1);
								else
									P(y, x, (t[h] + 2 * t[h + 1] + t[h + 2] + 2) >> 2);
							}
						break;
					default: // 8 : Horizontal-Up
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

			// --- Filtre de déblocage (§8.7) : tables α/β (8-16) et tC0 (8-17) ---
			const int32 kAlpha[52] = {0,  0,  0,  0,  0,  0,  0,   0,	0,	 0,	  0,   0,	0,	 0,	  0,   0,  4,  4,
									  5,  6,  7,  8,  9,  10, 12,  13,	15,	 17,  20,  22,	25,	 28,  32,  36, 40, 45,
									  50, 56, 63, 71, 80, 90, 101, 113, 127, 144, 162, 182, 203, 226, 255, 255};
			const int32 kBeta[52] = {0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0,	 0, 2,	2,
									 2,	 3,	 3,	 3,	 3,	 4,	 4,	 4,	 6,	 6,	 7,	 7,	 8,	 8,	 9,	 9, 10, 10,
									 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16, 17, 17, 18, 18};
			const int32 kTc0[52][3] = {
				{0, 0, 0},	 {0, 0, 0},	  {0, 0, 0},	{0, 0, 0},	 {0, 0, 0}, {0, 0, 0},	{0, 0, 0},	{0, 0, 0},
				{0, 0, 0},	 {0, 0, 0},	  {0, 0, 0},	{0, 0, 0},	 {0, 0, 0}, {0, 0, 0},	{0, 0, 0},	{0, 0, 0},
				{0, 0, 0},	 {0, 0, 1},	  {0, 0, 1},	{0, 0, 1},	 {0, 0, 1}, {0, 0, 1},	{0, 0, 1},	{0, 1, 1},
				{0, 1, 1},	 {1, 1, 1},	  {1, 1, 1},	{1, 1, 1},	 {1, 1, 1}, {1, 1, 2},	{1, 1, 2},	{1, 1, 2},
				{1, 1, 2},	 {1, 2, 3},	  {1, 2, 3},	{2, 2, 3},	 {2, 2, 4}, {2, 3, 4},	{2, 3, 4},	{3, 3, 5},
				{3, 4, 6},	 {3, 4, 6},	  {4, 5, 7},	{4, 5, 8},	 {5, 6, 9}, {6, 7, 10}, {6, 8, 11}, {7, 9, 12},
				{8, 10, 13}, {9, 12, 15}, {10, 13, 17}, {11, 17, 25}};

			// Filtre luma d'une ligne perpendiculaire au bord. `q` pointe q0 ; `d` = pas p→q.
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

			// Filtre chroma (ne modifie que p0/q0).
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
		} // namespace

		// --------------------------------------------------------------------------
		bool NkH264Encoder::Open(const char *path, int32 width, int32 height, int32 fpsNum, int32 fpsDen, int32 qp,
								 int32 gop) {
			if (width <= 0 || height <= 0 || fpsNum <= 0 || fpsDen <= 0)
				return false;
			mWidth = width;
			mHeight = height;
			mFpsNum = fpsNum;
			mFpsDen = fpsDen;
			mQp = Clamp(qp, 0, 51);
			mGop = gop < 1 ? 1 : gop;
			mMbW = (width + 15) / 16;
			mMbH = (height + 15) / 16;
			mLumaW = mMbW * 16;
			mLumaH = mMbH * 16;
			mChromaW = mLumaW / 2;
			mChromaH = mLumaH / 2;
			mFrame = 0;
			mSinceIdr = 0;
			mForceIdr = false;

			const usize lumaN = (usize)mLumaW * mLumaH, chromaN = (usize)mChromaW * mChromaH;
			mY = (uint8 *)memory::NkAlloc(lumaN);
			mCb = (uint8 *)memory::NkAlloc(chromaN);
			mCr = (uint8 *)memory::NkAlloc(chromaN);
			mRecY = (uint8 *)memory::NkAlloc(lumaN);
			mRecCb = (uint8 *)memory::NkAlloc(chromaN);
			mRecCr = (uint8 *)memory::NkAlloc(chromaN);
			mLumaNz = (int32 *)memory::NkAlloc((usize)mMbW * 4 * mMbH * 4 * sizeof(int32));
			mChromaNz[0] = (int32 *)memory::NkAlloc((usize)mMbW * 2 * mMbH * 2 * sizeof(int32));
			mChromaNz[1] = (int32 *)memory::NkAlloc((usize)mMbW * 2 * mMbH * 2 * sizeof(int32));
			mI4Mode = (int32 *)memory::NkAlloc((usize)mMbW * 4 * mMbH * 4 * sizeof(int32));
			mRefY = (uint8 *)memory::NkAlloc(lumaN);
			mRefCb = (uint8 *)memory::NkAlloc(chromaN);
			mRefCr = (uint8 *)memory::NkAlloc(chromaN);
			mMvX = (int32 *)memory::NkAlloc((usize)mMbW * mMbH * sizeof(int32));
			mMvY = (int32 *)memory::NkAlloc((usize)mMbW * mMbH * sizeof(int32));
			mMbInter = (int32 *)memory::NkAlloc((usize)mMbW * mMbH * sizeof(int32));
			// (23/10) les plans demi-pel de la reference et les vecteurs de l'image precedente (recherche rapide)
			mPlanPas = mLumaW + 2 * kPlaneMargin;
			mPlaneLines = mLumaH + 2 * kPlaneMargin;
			const usize planN = (usize)mPlanPas * mPlaneLines;
			mPlanF = (uint8 *)memory::NkAlloc(planN);
			mPlanB = (uint8 *)memory::NkAlloc(planN);
			mPlanH = (uint8 *)memory::NkAlloc(planN);
			mPlanJ = (uint8 *)memory::NkAlloc(planN);
			mPlanHor = (int16 *)memory::NkAlloc(planN * sizeof(int16));
			mMvPrecX = (int32 *)memory::NkAlloc((usize)mMbW * mMbH * sizeof(int32));
			mMvPrecY = (int32 *)memory::NkAlloc((usize)mMbW * mMbH * sizeof(int32));
			mPlanesReady = false;
			if (mMvPrecX && mMvPrecY)
				for (int32 i = 0; i < mMbW * mMbH; ++i)
					mMvPrecX[i] = mMvPrecY[i] = 0;
			if (!mY || !mCb || !mCr || !mRecY || !mRecCb || !mRecCr || !mLumaNz || !mChromaNz[0] || !mChromaNz[1] ||
				!mI4Mode || !mRefY || !mRefCb || !mRefCr || !mMvX || !mMvY || !mMbInter || !mPlanF || !mPlanB ||
				!mPlanH || !mPlanJ || !mPlanHor || !mMvPrecX || !mMvPrecY) {
				Free();
				return false;
			}

			// Détecte l'extension : .mp4/.mov → muxer MP4 (avc1) ; sinon flux élémentaire Annex-B.
			int32 n = 0;
			while (path[n])
				++n;
			mMp4 = false;
			if (n >= 4) {
				const char *e = path + n - 4;
				auto lc = [](char ch) -> char {
					// Passe en minuscule.
					return (ch >= 'A' && ch <= 'Z') ? (char)(ch + 32) : ch;
				};
				if (lc(e[0]) == '.' && lc(e[1]) == 'm' && lc(e[2]) == 'p' && e[3] == '4')
					mMp4 = true;
				if (lc(e[0]) == '.' && lc(e[1]) == 'm' && lc(e[2]) == 'o' && lc(e[3]) == 'v')
					mMp4 = true;
			}

			if (mMp4) {
				if (!mMp4Writer.Open(path, mWidth, mHeight, mFpsNum, mFpsDen)) {
					Free();
					return false;
				}
			} else {
				const uint32 mode =
					(uint32)NkFileMode::NK_FileMode_Write | (uint32)NkFileMode::NK_FileMode_Binary | (uint32)NkFileMode::NK_FileMode_Truncate;
				if (!mFile.Open(path, (NkFileMode)mode)) {
					Free();
					return false;
				}
			}
			mOpen = true;
			return true;
		}

		void NkH264Encoder::Free() {
			uint8 *bufs[6] = {mY, mCb, mCr, mRecY, mRecCb, mRecCr};
			for (int32 i = 0; i < 6; ++i)
				if (bufs[i])
					memory::NkFree(bufs[i]);
			uint8 *plans[4] = {mPlanF, mPlanB, mPlanH, mPlanJ}; // (23/10)
			for (int32 i = 0; i < 4; ++i)
				if (plans[i])
					memory::NkFree(plans[i]);
			if (mPlanHor)
				memory::NkFree(mPlanHor);
			if (mMvPrecX)
				memory::NkFree(mMvPrecX);
			if (mMvPrecY)
				memory::NkFree(mMvPrecY);
			mPlanF = mPlanB = mPlanH = mPlanJ = nullptr;
			mPlanHor = nullptr;
			mMvPrecX = mMvPrecY = nullptr;
			mPlanesReady = false;
			if (mLumaNz)
				memory::NkFree(mLumaNz);
			for (int32 c = 0; c < 2; ++c)
				if (mChromaNz[c])
					memory::NkFree(mChromaNz[c]);
			if (mI4Mode)
				memory::NkFree(mI4Mode);
			uint8 *rb[3] = {mRefY, mRefCb, mRefCr};
			for (int32 i = 0; i < 3; ++i)
				if (rb[i])
					memory::NkFree(rb[i]);
			int32 *mb[3] = {mMvX, mMvY, mMbInter};
			for (int32 i = 0; i < 3; ++i)
				if (mb[i])
					memory::NkFree(mb[i]);
			mY = mCb = mCr = mRecY = mRecCb = mRecCr = nullptr;
			mLumaNz = nullptr;
			mChromaNz[0] = mChromaNz[1] = nullptr;
			mI4Mode = nullptr;
			mRefY = mRefCb = mRefCr = nullptr;
			mMvX = mMvY = mMbInter = nullptr;
		}

		// --------------------------------------------------------------------------
		void NkH264Encoder::ConvertToYuv(const uint8 *pixels, NkVideoInputFormat fmt) {
			const int32 ibpp = (fmt == NkVideoInputFormat::NK_VideoInputFormat_RGBA32) ? 4 : 3;
			// (23/10) image deja multiple de 16 (720p, 1080p a 1088 pres...) : lignes lues directement, sans borner
			// chaque pixel ni retester le format ; memes formules, memes valeurs.
			if (mLumaW == mWidth && mLumaH == mHeight) {
				const int32 ir = fmt == NkVideoInputFormat::NK_VideoInputFormat_BGR24 ? 2 : 0, ib = 2 - ir;
				H264InParallel(mMbH, EffectiveSlices(), [&](int32 band) { // 16 lignes luma, 8 chroma
					for (int32 y = band * 16; y < band * 16 + 16; ++y) {
						const uint8 *p = pixels + (usize)y * mWidth * ibpp;
						uint8 *d = mY + (usize)y * mLumaW;
						for (int32 x = 0; x < mLumaW; ++x, p += ibpp)
							d[x] = (uint8)ClampU8((77 * p[ir] + 150 * p[1] + 29 * p[ib]) >> 8);
					}
					for (int32 cy = band * 8; cy < band * 8 + 8; ++cy) {
						const uint8 *p0 = pixels + (usize)(cy * 2) * mWidth * ibpp, *p1 = p0 + (usize)mWidth * ibpp;
						uint8 *db = mCb + (usize)cy * mChromaW, *dr = mCr + (usize)cy * mChromaW;
						for (int32 cx = 0; cx < mChromaW; ++cx, p0 += 2 * ibpp, p1 += 2 * ibpp) {
							const int32 r = (p0[ir] + p0[ibpp + ir] + p1[ir] + p1[ibpp + ir]) / 4;
							const int32 g = (p0[1] + p0[ibpp + 1] + p1[1] + p1[ibpp + 1]) / 4;
							const int32 b = (p0[ib] + p0[ibpp + ib] + p1[ib] + p1[ibpp + ib]) / 4;
							db[cx] = (uint8)ClampU8(128 + ((-43 * r - 85 * g + 128 * b) >> 8));
							dr[cx] = (uint8)ClampU8(128 + ((128 * r - 107 * g - 21 * b) >> 8));
						}
					}
				});
				return;
			}
			for (int32 y = 0; y < mLumaH; ++y) {
				const int32 sy = Clamp(y, 0, mHeight - 1);
				for (int32 x = 0; x < mLumaW; ++x) {
					const int32 sx = Clamp(x, 0, mWidth - 1);
					const uint8 *p = pixels + ((usize)sy * mWidth + sx) * ibpp;
					int32 r, g, b;
					if (fmt == NkVideoInputFormat::NK_VideoInputFormat_BGR24) {
						b = p[0];
						g = p[1];
						r = p[2];
					} else {
						r = p[0];
						g = p[1];
						b = p[2];
					}
					mY[(usize)y * mLumaW + x] = ClampU8((77 * r + 150 * g + 29 * b) >> 8);
				}
			}
			for (int32 cy = 0; cy < mChromaH; ++cy)
				for (int32 cx = 0; cx < mChromaW; ++cx) {
					int32 sr = 0, sg = 0, sb = 0;
					for (int32 dy = 0; dy < 2; ++dy)
						for (int32 dx = 0; dx < 2; ++dx) {
							const int32 yy = Clamp(cy * 2 + dy, 0, mHeight - 1);
							const int32 xx = Clamp(cx * 2 + dx, 0, mWidth - 1);
							const uint8 *p = pixels + ((usize)yy * mWidth + xx) * ibpp;
							if (fmt == NkVideoInputFormat::NK_VideoInputFormat_BGR24) {
								sb += p[0];
								sg += p[1];
								sr += p[2];
							} else {
								sr += p[0];
								sg += p[1];
								sb += p[2];
							}
						}
					const int32 r = sr / 4, g = sg / 4, b = sb / 4;
					mCb[(usize)cy * mChromaW + cx] = ClampU8(128 + ((-43 * r - 85 * g + 128 * b) >> 8));
					mCr[(usize)cy * mChromaW + cx] = ClampU8(128 + ((128 * r - 107 * g - 21 * b) >> 8));
				}
		}

		// --------------------------------------------------------------------------
		// Un macrobloc I_16×16 : prédiction luma (V/H/DC), résidu (DC Hadamard + AC),
		// CAVLC, reconstruction. Chroma en prédiction DC seule (pas de résidu).
		void NkH264Encoder::EncodeMacroblock(NkH264BitWriter &bs, int32 mbX, int32 mbY) {
			const int32 px = mbX * 16, py = mbY * 16;
			const bool availTop = mbY > tlSliceTop, availLeft = mbX > 0; // (23/10) pas au-dessus de la tranche
			const int32 nzW = mMbW * 4;

			// --- voisins luma reconstruits ---
			int32 top[16], left[16];
			for (int32 i = 0; i < 16; ++i) {
				top[i] = availTop ? mRecY[(usize)(py - 1) * mLumaW + px + i] : 0;
				left[i] = availLeft ? mRecY[(usize)(py + i) * mLumaW + px - 1] : 0;
			}
			int32 sumTop = 0, sumLeft = 0;
			for (int32 i = 0; i < 16; ++i) {
				sumTop += top[i];
				sumLeft += left[i];
			}

			// --- source luma ---
			uint8 src[256];
			for (int32 j = 0; j < 16; ++j)
				for (int32 i = 0; i < 16; ++i)
					src[j * 16 + i] = mY[(usize)(py + j) * mLumaW + px + i];

			// --- choix du mode 16×16 (0=V,1=H,2=DC) par SAD ---
			int32 dcVal;
			if (availTop && availLeft)
				dcVal = (sumTop + sumLeft + 16) >> 5;
			else if (availTop)
				dcVal = (sumTop + 8) >> 4;
			else if (availLeft)
				dcVal = (sumLeft + 8) >> 4;
			else
				dcVal = 128;

			uint8 pred[256];
			int32 bestMode = 2;
			int64 bestSad = -1;
			for (int32 mode = 0; mode < 3; ++mode) {
				if (mode == 0 && !availTop)
					continue;
				if (mode == 1 && !availLeft)
					continue;
				int64 sad = 0;
				for (int32 j = 0; j < 16; ++j)
					for (int32 i = 0; i < 16; ++i) {
						int32 p;
						if (mode == 0)
							p = top[i];
						else if (mode == 1)
							p = left[j];
						else
							p = dcVal;
						const int32 d = (int32)src[j * 16 + i] - p;
						sad += d < 0 ? -d : d;
					}
				if (bestSad < 0 || sad < bestSad) {
					bestSad = sad;
					bestMode = mode;
				}
			}
			// construit la prédiction retenue
			for (int32 j = 0; j < 16; ++j)
				for (int32 i = 0; i < 16; ++i) {
					if (bestMode == 0)
						pred[j * 16 + i] = (uint8)top[i];
					else if (bestMode == 1)
						pred[j * 16 + i] = (uint8)left[j];
					else
						pred[j * 16 + i] = (uint8)dcVal;
				}

			// --- transformée + quantification par bloc 4×4 ---
			int32 dc4[16];		 // DC transformé (brut) de chaque bloc, arrangement raster 4×4
			int32 acLvl[16][16]; // niveaux quantifiés (raster) par bloc ; positions 1..15 utilisées
			for (int32 blk = 0; blk < 16; ++blk) {
				int32 x4, y4;
				LumaBlk(blk, x4, y4);
				int32 res[16], coef[16];
				for (int32 r = 0; r < 4; ++r)
					for (int32 c = 0; c < 4; ++c) {
						const int32 s = src[(y4 + r) * 16 + (x4 + c)];
						const int32 p = pred[(y4 + r) * 16 + (x4 + c)];
						res[r * 4 + c] = s - p;
					}
				NkH264Transform::Forward4x4(res, coef);
				dc4[(y4 / 4) * 4 + (x4 / 4)] = coef[0];
				NkH264Transform::Quant4x4(coef, acLvl[blk], mQp, true);
			}

			// --- DC luma : Hadamard direct + quant DC ---
			int32 hdc[16], dcLvl[16];
			NkH264Transform::HadamardForward4x4(dc4, hdc);
			NkH264Transform::QuantDC(hdc, dcLvl, 16, mQp, true);
			// reconstruction du DC — ordre standard décodeur (§8.5.10) : Hadamard inverse des
			// NIVEAUX puis mise à l'échelle (×16). Donne le coeff (0,0) de chaque bloc 4×4.
			int32 gDc[16], dcRec[16];
			NkH264Transform::HadamardInverse4x4(dcLvl, gDc);
			NkH264Transform::DequantDC(gDc, dcRec, 16, mQp);

			// --- CBP luma : y a-t-il un coefficient AC non nul ? ---
			bool cbpLuma = false;
			for (int32 blk = 0; blk < 16 && !cbpLuma; ++blk)
				for (int32 k = 1; k < 16; ++k)
					if (acLvl[blk][kZigZag[k]] != 0) {
						cbpLuma = true;
						break;
					}

			// --- chroma (prédiction DC + résidu DC 2×2 / AC + reconstruction) ---
			ChromaMb cmb;
			ComputeChroma(mbX, mbY, availTop, availLeft, cmb);
			const int32 cbpChroma = cmb.cbp;

			// --- écriture bitstream : mb_type, intra_chroma_pred_mode, mb_qp_delta ---
			const int32 mbType = 1 + bestMode + 4 * cbpChroma + 12 * (cbpLuma ? 1 : 0);
			bs.Ue((uint32)mbType);
			bs.Ue(0); // intra_chroma_pred_mode = DC
			bs.Se(0); // mb_qp_delta = 0 (QP constant)

			// --- résidu : DC luma (16), puis AC luma (15) si cbpLuma ---
			const int32 bx0 = mbX * 4, by0 = mbY * 4;
			// nC du bloc DC = celui du bloc 0 (position MB (0,0))
			{
				const int32 nA = availLeft ? mLumaNz[by0 * nzW + (bx0 - 1)] : -1;
				const int32 nB = availTop ? mLumaNz[(by0 - 1) * nzW + bx0] : -1;
				const int32 nC = PredictNc(nA, nB);
				int32 dcScan[16];
				for (int32 k = 0; k < 16; ++k)
					dcScan[k] = dcLvl[kZigZag[k]];
				NkH264Cavlc::EncodeResidual(bs, dcScan, 16, nC);
			}

			for (int32 blk = 0; blk < 16; ++blk) {
				int32 x4, y4;
				LumaBlk(blk, x4, y4);
				const int32 bx = bx0 + x4 / 4, by = by0 + y4 / 4;
				int32 tc = 0;
				if (cbpLuma) {
					// nC depuis les voisins (grille déjà remplie pour les blocs précédents)
					const int32 nAx = bx - 1, nBy = by - 1;
					const int32 nA = (bx > 0) ? mLumaNz[by * nzW + nAx] : -1;
					const int32 nB = (by > tlSliceTop * 4) ? mLumaNz[nBy * nzW + bx] : -1;
					const int32 nC = PredictNc(nA, nB);
					int32 acScan[15];
					for (int32 k = 1; k < 16; ++k)
						acScan[k - 1] = acLvl[blk][kZigZag[k]];
					tc = NkH264Cavlc::EncodeResidual(bs, acScan, 15, nC);
				}
				mLumaNz[by * nzW + bx] = tc;

				// --- reconstruction du bloc (dequant AC + DC Hadamard + inverse 4×4 + prédiction) ---
				int32 deq[16];
				NkH264Transform::Dequant4x4(acLvl[blk], deq, mQp);
				deq[0] = dcRec[(y4 / 4) * 4 + (x4 / 4)];
				if (!cbpLuma)
					for (int32 k = 1; k < 16; ++k)
						deq[k] = 0; // AC non transmis → nul côté décodeur
				int32 resRec[16];
				NkH264Transform::Inverse4x4(deq, resRec);
				for (int32 r = 0; r < 4; ++r)
					for (int32 c = 0; c < 4; ++c) {
						const int32 p = pred[(y4 + r) * 16 + (x4 + c)];
						mRecY[(usize)(py + y4 + r) * mLumaW + px + x4 + c] = ClampU8(p + resRec[r * 4 + c]);
					}
			}

			// mode Intra_4×4 des blocs de ce MB = DC(2) pour la prédiction du mode des voisins I_4×4.
			for (int32 by = by0; by < by0 + 4; ++by)
				for (int32 bx = bx0; bx < bx0 + 4; ++bx)
					mI4Mode[by * nzW + bx] = 2;

			// --- résidu chroma (DC puis AC) ---
			WriteChromaResidual(bs, mbX, mbY, cmb);
		}

		// --------------------------------------------------------------------------
		// Chroma intra : construit la prédiction DC 4 quadrants puis délègue au résidu commun.
		void NkH264Encoder::ComputeChroma(int32 mbX, int32 mbY, bool availTop, bool availLeft, ChromaMb &c) {
			uint8 cPred[2][64];
			for (int32 comp = 0; comp < 2; ++comp) {
				const uint8 *rec = comp == 0 ? mRecCb : mRecCr;
				const int32 cpx = mbX * 8, cpy = mbY * 8;
				int32 ct[8], cl[8];
				for (int32 i = 0; i < 8; ++i) {
					ct[i] = availTop ? rec[(usize)(cpy - 1) * mChromaW + cpx + i] : 0;
					cl[i] = availLeft ? rec[(usize)(cpy + i) * mChromaW + cpx - 1] : 0;
				}
				const int32 sTL = ct[0] + ct[1] + ct[2] + ct[3], sTR = ct[4] + ct[5] + ct[6] + ct[7];
				const int32 sLT = cl[0] + cl[1] + cl[2] + cl[3], sLB = cl[4] + cl[5] + cl[6] + cl[7];
				int32 q[4];
				q[0] = availTop && availLeft ? (sTL + sLT + 4) >> 3
					   : availTop			 ? (sTL + 2) >> 2
					   : availLeft			 ? (sLT + 2) >> 2
											 : 128;
				q[1] = availTop ? (sTR + 2) >> 2 : availLeft ? (sLT + 2) >> 2 : 128;
				q[2] = availLeft ? (sLB + 2) >> 2 : availTop ? (sTL + 2) >> 2 : 128;
				q[3] = availTop && availLeft ? (sTR + sLB + 4) >> 3
					   : availTop			 ? (sTR + 2) >> 2
					   : availLeft			 ? (sLB + 2) >> 2
											 : 128;
				for (int32 j = 0; j < 8; ++j)
					for (int32 i = 0; i < 8; ++i)
						cPred[comp][j * 8 + i] = ClampU8(q[(i < 4 ? 0 : 1) + (j < 4 ? 0 : 2)]);
			}
			ComputeChromaFromPred(mbX, mbY, cPred, c);
		}

		// Résidu + reconstruction chroma pour une prédiction donnée (intra DC ou compensée en mouvement).
		void NkH264Encoder::ComputeChromaFromPred(int32 mbX, int32 mbY, const uint8 cPred[2][64], ChromaMb &c) {
			const int32 qpC = NkH264Transform::ChromaQp(mQp);
			int32 cDcRec[2][4];
			for (int32 comp = 0; comp < 2; ++comp) {
				const uint8 *csrc = comp == 0 ? mCb : mCr;
				const int32 cpx = mbX * 8, cpy = mbY * 8;
				int32 cdc4[4];
				for (int32 blk = 0; blk < 4; ++blk) {
					const int32 bx4 = (blk & 1) * 4, by4 = (blk >> 1) * 4;
					int32 res[16], coef[16];
					for (int32 r = 0; r < 4; ++r)
						for (int32 col = 0; col < 4; ++col) {
							const int32 s = csrc[(usize)(cpy + by4 + r) * mChromaW + cpx + bx4 + col];
							res[r * 4 + col] = s - cPred[comp][(by4 + r) * 8 + (bx4 + col)];
						}
					NkH264Transform::Forward4x4(res, coef);
					cdc4[blk] = coef[0];
					NkH264Transform::Quant4x4(coef, c.lvl[comp][blk], qpC, true);
				}
				int32 fdc[4], gdc[4];
				NkH264Transform::Hadamard2x2(cdc4, fdc);
				NkH264Transform::QuantChromaDC(fdc, c.dcLvl[comp], qpC, true);
				NkH264Transform::Hadamard2x2(c.dcLvl[comp], gdc);
				NkH264Transform::DequantChromaDC(gdc, cDcRec[comp], qpC);
			}

			bool anyDc = false, anyAc = false;
			for (int32 comp = 0; comp < 2; ++comp)
				for (int32 blk = 0; blk < 4; ++blk) {
					if (c.dcLvl[comp][blk] != 0)
						anyDc = true;
					for (int32 k = 1; k < 16; ++k)
						if (c.lvl[comp][blk][kZigZag[k]] != 0)
							anyAc = true;
				}
			c.cbp = anyAc ? 2 : (anyDc ? 1 : 0);

			for (int32 comp = 0; comp < 2; ++comp) {
				uint8 *rec = comp == 0 ? mRecCb : mRecCr;
				const int32 cpx = mbX * 8, cpy = mbY * 8;
				for (int32 blk = 0; blk < 4; ++blk) {
					const int32 bx4 = (blk & 1) * 4, by4 = (blk >> 1) * 4;
					int32 deq[16];
					NkH264Transform::Dequant4x4(c.lvl[comp][blk], deq, qpC);
					if (c.cbp < 2)
						for (int32 k = 1; k < 16; ++k)
							deq[k] = 0;
					deq[0] = (c.cbp >= 1) ? cDcRec[comp][blk] : 0;
					int32 resRec[16];
					NkH264Transform::Inverse4x4(deq, resRec);
					for (int32 r = 0; r < 4; ++r)
						for (int32 col = 0; col < 4; ++col) {
							const int32 p = cPred[comp][(by4 + r) * 8 + (bx4 + col)];
							rec[(usize)(cpy + by4 + r) * mChromaW + cpx + bx4 + col] = ClampU8(p + resRec[r * 4 + col]);
						}
				}
			}
		}

		void NkH264Encoder::WriteChromaResidual(NkH264BitWriter &bs, int32 mbX, int32 mbY, const ChromaMb &c) {
			const int32 cnzW = mMbW * 2;
			const int32 cbx0 = mbX * 2, cby0 = mbY * 2;
			if (c.cbp & 3) {
				for (int32 comp = 0; comp < 2; ++comp)
					NkH264Cavlc::EncodeResidual(bs, c.dcLvl[comp], 4, -1); // chroma DC (scan raster 2×2)
			}
			for (int32 comp = 0; comp < 2; ++comp)
				for (int32 blk = 0; blk < 4; ++blk) {
					const int32 bx = cbx0 + (blk & 1), by = cby0 + (blk >> 1);
					int32 tc = 0;
					if (c.cbp & 2) {
						const int32 nA = (bx > 0) ? mChromaNz[comp][by * cnzW + (bx - 1)] : -1;
						const int32 nB = (by > tlSliceTop * 2) ? mChromaNz[comp][(by - 1) * cnzW + bx] : -1;
						const int32 nC = PredictNc(nA, nB);
						int32 acScan[15];
						for (int32 k = 1; k < 16; ++k)
							acScan[k - 1] = c.lvl[comp][blk][kZigZag[k]];
						tc = NkH264Cavlc::EncodeResidual(bs, acScan, 15, nC);
					}
					mChromaNz[comp][by * cnzW + bx] = tc;
				}
		}

		// --------------------------------------------------------------------------
		// Macrobloc I_4×4 : 16 blocs 4×4, chacun prédit (9 modes, choix SAD) depuis les voisins
		// reconstruits, résidu transformé/quantifié/CAVLC. Reconstruction immédiate (prédiction en cascade).
		void NkH264Encoder::EncodeMbIntra4x4(NkH264BitWriter &bs, int32 mbX, int32 mbY) {
			const int32 px = mbX * 16, py = mbY * 16;
			const int32 nzW = mMbW * 4;
			const bool availTop = mbY > tlSliceTop, availLeft = mbX > 0; // (23/10) pas au-dessus de la tranche
			const bool availTrMb = (mbY > tlSliceTop) && (mbX < mMbW - 1);

			uint8 src[256];
			for (int32 j = 0; j < 16; ++j)
				for (int32 i = 0; i < 16; ++i)
					src[j * 16 + i] = mY[(usize)(py + j) * mLumaW + px + i];

			int32 chosen[16], prevFlag[16], remMode[16];
			int32 lvlBlk[16][16];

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
					t[i] = avt ? mRecY[(usize)(Y - 1) * mLumaW + X + i] : 0;
				for (int32 i = 0; i < 4; ++i)
					t[4 + i] = (avt && avtr) ? mRecY[(usize)(Y - 1) * mLumaW + X + 4 + i] : t[3];
				for (int32 j = 0; j < 4; ++j)
					l[j] = avl ? mRecY[(usize)(Y + j) * mLumaW + X - 1] : 0;
				tl = avtl ? mRecY[(usize)(Y - 1) * mLumaW + X - 1] : 0;

				// choix du mode : SAD minimal parmi les modes disponibles.
				uint8 predBest[16];
				int32 bestMode = 2;
				int64 bestSad = -1;
				for (int32 m = 0; m < 9; ++m) {
					if ((m == 0) && !avt)
						continue;
					if ((m == 1 || m == 8) && !avl)
						continue;
					if ((m == 3 || m == 7) && !(avt && avtr))
						continue;
					if ((m == 4 || m == 5 || m == 6) && !avtl)
						continue;
					uint8 pr[16];
					Predict4x4(m, t, l, tl, avt, avl, pr);
					int64 sad = 0;
					for (int32 r = 0; r < 4; ++r)
						for (int32 c = 0; c < 4; ++c) {
							const int32 d = (int32)src[(y4 + r) * 16 + (x4 + c)] - pr[r * 4 + c];
							sad += d < 0 ? -d : d;
						}
					if (bestSad < 0 || sad < bestSad) {
						bestSad = sad;
						bestMode = m;
						for (int32 i = 0; i < 16; ++i)
							predBest[i] = pr[i];
					}
				}
				chosen[blk] = bestMode;

				int32 res[16], coef[16];
				for (int32 r = 0; r < 4; ++r)
					for (int32 c = 0; c < 4; ++c)
						res[r * 4 + c] = (int32)src[(y4 + r) * 16 + (x4 + c)] - predBest[r * 4 + c];
				NkH264Transform::Forward4x4(res, coef);
				NkH264Transform::Quant4x4(coef, lvlBlk[blk], mQp, true);

				// reconstruction immédiate (sert de voisin aux blocs suivants).
				int32 deq[16], resRec[16];
				NkH264Transform::Dequant4x4(lvlBlk[blk], deq, mQp);
				NkH264Transform::Inverse4x4(deq, resRec);
				for (int32 r = 0; r < 4; ++r)
					for (int32 c = 0; c < 4; ++c)
						mRecY[(usize)(Y + r) * mLumaW + X + c] = ClampU8(predBest[r * 4 + c] + resRec[r * 4 + c]);

				// prédiction du mode (§8.3.1.1) : si un voisin 4×4 est indisponible (bord de trame),
				// dcPredModePredictedFlag force les DEUX à DC(2) → predMode = 2 ; sinon min des deux.
				const int32 bx = mbX * 4 + x4 / 4, by = mbY * 4 + y4 / 4;
				int32 predMode;
				if (bx == 0 || by == tlSliceTop * 4) { // (23/10) le bord de la tranche
					predMode = 2;
				} else {
					const int32 intraA = mI4Mode[by * nzW + (bx - 1)];
					const int32 intraB = mI4Mode[(by - 1) * nzW + bx];
					predMode = intraA < intraB ? intraA : intraB;
				}
				if (bestMode == predMode) {
					prevFlag[blk] = 1;
					remMode[blk] = 0;
				} else {
					prevFlag[blk] = 0;
					remMode[blk] = (bestMode < predMode) ? bestMode : bestMode - 1;
				}
				mI4Mode[by * nzW + bx] = bestMode;
			}

			// chroma (prédiction DC + résidu + reconstruction).
			ChromaMb cmb;
			ComputeChroma(mbX, mbY, availTop, availLeft, cmb);

			// CBP luma : 1 bit par 8×8 (groupe de 4 blocs en Z-scan).
			int32 lumaCbp = 0;
			for (int32 k = 0; k < 4; ++k) {
				bool coded = false;
				for (int32 b = 0; b < 4 && !coded; ++b)
					for (int32 i = 0; i < 16; ++i)
						if (lvlBlk[k * 4 + b][i] != 0) {
							coded = true;
							break;
						}
				if (coded)
					lumaCbp |= (1 << k);
			}
			const int32 cbp = lumaCbp + 16 * cmb.cbp;
			int32 codeNum = 0;
			for (int32 n = 0; n < 48; ++n)
				if (kCbpIntra[n] == cbp) {
					codeNum = n;
					break;
				}

			// écriture : mb_type, mb_pred (16 modes), intra_chroma, cbp, mb_qp_delta.
			bs.Ue(0); // mb_type = I_4×4
			for (int32 blk = 0; blk < 16; ++blk) {
				bs.PutFlag(prevFlag[blk]);
				if (!prevFlag[blk])
					bs.PutBits((uint32)remMode[blk], 3);
			}
			bs.Ue(0);				// intra_chroma_pred_mode = DC
			bs.Ue((uint32)codeNum); // coded_block_pattern (Intra)
			if (cbp > 0)
				bs.Se(0); // mb_qp_delta

			// résidu luma : chaque 8×8 codé → ses 4 blocs (LumaLevel4x4, maxNumCoeff=16).
			for (int32 k = 0; k < 4; ++k) {
				if (!(lumaCbp & (1 << k)))
					continue;
				for (int32 b = 0; b < 4; ++b) {
					const int32 blk = k * 4 + b;
					int32 x4, y4;
					LumaBlk(blk, x4, y4);
					const int32 bx = mbX * 4 + x4 / 4, by = mbY * 4 + y4 / 4;
					const int32 nA = (bx > 0) ? mLumaNz[by * nzW + (bx - 1)] : -1;
					const int32 nB = (by > tlSliceTop * 4) ? mLumaNz[(by - 1) * nzW + bx] : -1;
					const int32 nC = PredictNc(nA, nB);
					int32 scan[16];
					for (int32 i = 0; i < 16; ++i)
						scan[i] = lvlBlk[blk][kZigZag[i]];
					mLumaNz[by * nzW + bx] = NkH264Cavlc::EncodeResidual(bs, scan, 16, nC);
				}
			}

			WriteChromaResidual(bs, mbX, mbY, cmb);
			(void)chosen;
		}

		// --------------------------------------------------------------------------
		// Déblocage en boucle (§8.7) avec force de bord (bS) par segment 4×4 : intra → 4 (bord MB) / 3
		// (interne) ; inter → 2 (résidu codé) / 1 (Δmv ≥ 1 pel ou réf ≠) / 0 (rien). Ordre standard :
		// par MB en raster, bords verticaux (gauche→droite) puis horizontaux (haut→bas).
		void NkH264Encoder::DeblockFrame() {
			if (!mDeblock)
				return;
			const int32 idx = Clamp(mQp, 0, 51);
			const int32 alpha = kAlpha[idx], beta = kBeta[idx];
			const int32 idxC = NkH264Transform::ChromaQp(mQp);
			const int32 alphaC = kAlpha[idxC], betaC = kBeta[idxC];
			const int32 nzW = mMbW * 4;

			// bS d'un bord vertical (edge e = 0..3) : bS[br] pour chaque segment 4×4 (br lignes).
			auto vertBs = [&](int32 mbX, int32 mbY, int32 e, int32 bS[4]) {
				const int32 qMB = mbY * mMbW + mbX;
				const bool qInter = mMbInter[qMB] != 0;
				for (int32 br = 0; br < 4; ++br) {
					int32 pMB, pbx;
					if (e == 0) {
						pMB = mbY * mMbW + (mbX - 1);
						pbx = (mbX - 1) * 4 + 3;
					} else {
						pMB = qMB;
						pbx = mbX * 4 + (e - 1);
					}
					if (!qInter || mMbInter[pMB] == 0) {
						bS[br] = (e == 0) ? 4 : 3;
						continue;
					}
					const bool qNz = mLumaNz[(mbY * 4 + br) * nzW + (mbX * 4 + e)] > 0;
					const bool pNz = mLumaNz[(mbY * 4 + br) * nzW + pbx] > 0;
					if (pNz || qNz) {
						bS[br] = 2;
						continue;
					}
					const int32 dx = mMvX[qMB] - mMvX[pMB], dy = mMvY[qMB] - mMvY[pMB];
					bS[br] = ((dx < 0 ? -dx : dx) >= 4 || (dy < 0 ? -dy : dy) >= 4) ? 1 : 0;
				}
			};
			auto horizBs = [&](int32 mbX, int32 mbY, int32 e, int32 bS[4]) {
				const int32 qMB = mbY * mMbW + mbX;
				const bool qInter = mMbInter[qMB] != 0;
				for (int32 bc = 0; bc < 4; ++bc) {
					int32 pMB, pby;
					if (e == 0) {
						pMB = (mbY - 1) * mMbW + mbX;
						pby = (mbY - 1) * 4 + 3;
					} else {
						pMB = qMB;
						pby = mbY * 4 + (e - 1);
					}
					if (!qInter || mMbInter[pMB] == 0) {
						bS[bc] = (e == 0) ? 4 : 3;
						continue;
					}
					const bool qNz = mLumaNz[(mbY * 4 + e) * nzW + (mbX * 4 + bc)] > 0;
					const bool pNz = mLumaNz[pby * nzW + (mbX * 4 + bc)] > 0;
					if (pNz || qNz) {
						bS[bc] = 2;
						continue;
					}
					const int32 dx = mMvX[qMB] - mMvX[pMB], dy = mMvY[qMB] - mMvY[pMB];
					bS[bc] = ((dx < 0 ? -dx : dx) >= 4 || (dy < 0 ? -dy : dy) >= 4) ? 1 : 0;
				}
			};

			auto deblockMb = [&](int32 mbX, int32 mbY) {
				int32 bS[4];
				// --- luma : bords verticaux (par segment de 4 lignes) ---
				for (int32 e = 0; e < 4; ++e) {
					if (e == 0 && mbX == 0)
						continue;
					vertBs(mbX, mbY, e, bS);
					const int32 x = mbX * 16 + e * 4;
					for (int32 br = 0; br < 4; ++br) {
						if (bS[br] == 0)
							continue;
						const int32 tc0 = (bS[br] < 4) ? kTc0[idx][bS[br] - 1] : 0;
						for (int32 r = 0; r < 4; ++r)
							FiltLuma(&mRecY[(usize)(mbY * 16 + br * 4 + r) * mLumaW + x], 1, alpha, beta, bS[br], tc0);
					}
				}
				// --- luma : bords horizontaux ---
				for (int32 e = 0; e < 4; ++e) {
					if (e == 0 && mbY == 0)
						continue;
					horizBs(mbX, mbY, e, bS);
					const int32 y = mbY * 16 + e * 4;
					for (int32 bc = 0; bc < 4; ++bc) {
						if (bS[bc] == 0)
							continue;
						const int32 tc0 = (bS[bc] < 4) ? kTc0[idx][bS[bc] - 1] : 0;
						for (int32 c = 0; c < 4; ++c)
							FiltLuma(&mRecY[(usize)y * mLumaW + mbX * 16 + bc * 4 + c], mLumaW, alpha, beta, bS[bc],
									 tc0);
					}
				}
				// --- chroma (4:2:0) : bords cx=0/4 (↔ luma e=0/2), bS repris du luma (ligne cr → segment cr/2) ---
				for (int32 comp = 0; comp < 2; ++comp) {
					uint8 *rec = comp == 0 ? mRecCb : mRecCr;
					for (int32 ec = 0; ec < 2; ++ec) {
						if (ec == 0 && mbX == 0)
							continue;
						vertBs(mbX, mbY, ec * 2, bS);
						const int32 cx = mbX * 8 + ec * 4;
						for (int32 cr = 0; cr < 8; ++cr) {
							const int32 b = bS[cr / 2];
							if (b == 0)
								continue;
							const int32 tc0 = (b < 4) ? kTc0[idxC][b - 1] : 0;
							FiltChroma(&rec[(usize)(mbY * 8 + cr) * mChromaW + cx], 1, alphaC, betaC, b, tc0);
						}
					}
					for (int32 ec = 0; ec < 2; ++ec) {
						if (ec == 0 && mbY == 0)
							continue;
						horizBs(mbX, mbY, ec * 2, bS);
						const int32 cy = mbY * 8 + ec * 4;
						for (int32 cc = 0; cc < 8; ++cc) {
							const int32 b = bS[cc / 2];
							if (b == 0)
								continue;
							const int32 tc0 = (b < 4) ? kTc0[idxC][b - 1] : 0;
							FiltChroma(&rec[(usize)cy * mChromaW + mbX * 8 + cc], mChromaW, alphaC, betaC, b, tc0);
						}
					}
				}
			};
			// (23/10) LE FRONT D'ONDE. Deblocer un macrobloc touche les 3 colonnes de droite de son voisin de gauche
			// et les 3 lignes du bas de celui du dessus ; ce dernier est lui-meme touche par le bord gauche de SON
			// voisin de droite. Le macrobloc (x, y) attend donc que la rangee y-1 ait fini (x+1) : l'ordre de la norme
			// (raster) est respecte pour chaque pixel, le resultat est le meme au bit pres.
			const int32 threads = EffectiveSlices();
			if (threads <= 1 || mMbH > 256) {
				for (int32 mbY = 0; mbY < mMbH; ++mbY)
					for (int32 mbX = 0; mbX < mMbW; ++mbX)
						deblockMb(mbX, mbY);
				return;
			}
			NkAtomic<int32> done[256]; // macroblocs finis de chaque rangee
			for (int32 y = 0; y < mMbH; ++y)
				done[y].Store(0);
			H264InParallel(mMbH, threads, [&](int32 mbY) {
				for (int32 mbX = 0; mbX < mMbW; ++mbX) {
					if (mbY > 0) {
						const int32 expected = mbX + 2 < mMbW ? mbX + 2 : mMbW;
						while (done[mbY - 1].Load() < expected)
							NkChrono::YieldThread();
					}
					deblockMb(mbX, mbY);
					done[mbY].Store(mbX + 1);
				}
			});
		}

		// --------------------------------------------------------------------------
		// Compensation de mouvement luma quart-pel (§8.4.2.2.1) : 6-tap demi-pel + moyenne quart-pel.
		void NkH264Encoder::McLuma(int32 px, int32 py, int32 mvx, int32 mvy, uint8 out[256]) {
			// (23/10) les plans demi-pel quand ils couvrent le bloc ; sinon la formule bornee (memes valeurs).
			if (mPlanesReady && McLumaPlans(px, py, mvx, mvy, out))
				return;
			McLumaBounded(px, py, mvx, mvy, out);
		}

		// (23/10) LES PLANS. Origine (-kPlaneMargin, -kPlaneMargin) de l'image ; F = la reference lue BORNEE (ses
		// bords prolonges, exactement ce que lit R() ci-dessous) ; Hor = le filtre 6 prises horizontal brut ;
		// b = Clip((Hor+16)>>5) ; h = Clip((Ver+16)>>5) ; j = Clip((6 prises verticales de Hor + 512)>>10).
		// b, h et j sont valides sur [2, pas-3) de chaque axe du plan (les prises restent dans F).
		void NkH264Encoder::PreparePlanes() {
			const int32 M = kPlaneMargin, W = mLumaW, H = mLumaH, PW = mPlanPas, PH = mPlaneLines;
			const int32 bands = (PH + 31) / 32, threads = EffectiveSlices();
			// (23/10) passe 1, en parallele par bandes de 32 lignes : F, le filtre horizontal brut, b
			H264InParallel(bands, threads, [&](int32 band) {
				const int32 yEnd = band * 32 + 32 < PH ? band * 32 + 32 : PH;
				for (int32 y = band * 32; y < yEnd; ++y) {
					const int32 sy = y - M < 0 ? 0 : (y - M >= H ? H - 1 : y - M);
					const uint8 *s = mRefY + (usize)sy * W;
					uint8 *d = mPlanF + (usize)y * PW;
					for (int32 x = 0; x < M; ++x)
						d[x] = s[0];
					for (int32 x = 0; x < W; ++x)
						d[M + x] = s[x];
					for (int32 x = M + W; x < PW; ++x)
						d[x] = s[W - 1];
					const uint8 *f = mPlanF + (usize)y * PW;
					int16 *h = mPlanHor + (usize)y * PW;
					uint8 *b = mPlanB + (usize)y * PW;
					for (int32 x = 2; x < PW - 3; ++x) {
						const int32 v = f[x - 2] - 5 * f[x - 1] + 20 * f[x] + 20 * f[x + 1] - 5 * f[x + 2] + f[x + 3];
						h[x] = (int16)v;
						b[x] = (uint8)ClampU8((v + 16) >> 5);
					}
				}
			});
			const int32 roundedJ = mutationRoundedPlanes ? 513 : 512; // contre-epreuve h264-plans-arrondi
			// passe 2 (apres TOUTE la passe 1 : elle lit 2 lignes au-dessus et 3 au-dessous) : h, j
			H264InParallel(bands, threads, [&](int32 band) {
				const int32 yStart = band * 32 < 2 ? 2 : band * 32,
							yEnd = band * 32 + 32 < PH - 3 ? band * 32 + 32 : PH - 3;
				for (int32 y = yStart; y < yEnd; ++y) {
					const uint8 *f0 = mPlanF + (usize)(y - 2) * PW, *f1 = f0 + PW, *f2 = f1 + PW, *f3 = f2 + PW,
								*f4 = f3 + PW, *f5 = f4 + PW;
					uint8 *hv = mPlanH + (usize)y * PW;
					for (int32 x = 0; x < PW; ++x) {
						const int32 v = f0[x] - 5 * f1[x] + 20 * f2[x] + 20 * f3[x] - 5 * f4[x] + f5[x];
						hv[x] = (uint8)ClampU8((v + 16) >> 5);
					}
					const int16 *h0 = mPlanHor + (usize)(y - 2) * PW, *h1 = h0 + PW, *h2 = h1 + PW, *h3 = h2 + PW,
								*h4 = h3 + PW, *h5 = h4 + PW;
					uint8 *j = mPlanJ + (usize)y * PW;
					for (int32 x = 2; x < PW - 3; ++x) {
						const int32 v = h0[x] - 5 * h1[x] + 20 * h2[x] + 20 * h3[x] - 5 * h4[x] + h5[x];
						j[x] = (uint8)ClampU8((v + roundedJ) >> 10);
					}
				}
			});
			mPlanesReady = true;
		}

		bool NkH264Encoder::McLumaPlans(int32 px, int32 py, int32 mvx, int32 mvy, uint8 out[256]) const {
			const int32 M = kPlaneMargin, PW = mPlanPas;
			const int32 bx = px + (mvx >> 2), by = py + (mvy >> 2);
			// lus : x de bx a bx+16, y de by a by+16 (le voisin de droite / du dessous des cas 3, 7, 11 a 15)
			if (bx + M < 2 || by + M < 2 || bx + 16 + M >= PW - 3 || by + 16 + M >= mPlaneLines - 3)
				return false;
			const usize o = (usize)(by + M) * PW + (usize)(bx + M);
			// chaque cas de la norme (voir McLumaBounded) = un plan, ou la moyenne arrondie de deux
			const uint8 *F = mPlanF + o, *B = mPlanB + o, *Hp = mPlanH + o, *J = mPlanJ + o;
			const uint8 *a = F, *c = nullptr;
			switch ((mvy & 3) * 4 + (mvx & 3)) {
				case 0:
					a = F;
					break;
				case 1:
					a = F, c = B;
					break;
				case 2:
					a = B;
					break;
				case 3:
					a = B, c = F + 1;
					break;
				case 4:
					a = F, c = Hp;
					break;
				case 5:
					a = B, c = Hp;
					break;
				case 6:
					a = B, c = J;
					break;
				case 7:
					a = B, c = Hp + 1;
					break;
				case 8:
					a = Hp;
					break;
				case 9:
					a = Hp, c = J;
					break;
				case 10:
					a = J;
					break;
				case 11:
					a = J, c = Hp + 1;
					break;
				case 12:
					a = Hp, c = F + PW;
					break;
				case 13:
					a = Hp, c = B + PW;
					break;
				case 14:
					a = J, c = B + PW;
					break;
				default:
					a = Hp + 1, c = B + PW;
					break; // 15
			}
			if (!c) {
				for (int32 y = 0; y < 16; ++y)
					for (int32 x = 0; x < 16; ++x)
						out[y * 16 + x] = a[(usize)y * PW + x];
			} else {
				for (int32 y = 0; y < 16; ++y)
					for (int32 x = 0; x < 16; ++x)
						out[y * 16 + x] = (uint8)((a[(usize)y * PW + x] + c[(usize)y * PW + x] + 1) >> 1);
			}
			return true;
		}

		// La compensation luma de la norme (§8.4.2.2.1), chaque pixel lu BORNE dans la reference.
		void NkH264Encoder::McLumaBounded(int32 px, int32 py, int32 mvx, int32 mvy, uint8 out[256]) {
			const int32 W = mLumaW, H = mLumaH;
			const uint8 *ref = mRefY;
			auto R = [&](int32 x, int32 y) -> int32 {
				x = x < 0 ? 0 : (x >= W ? W - 1 : x);
				y = y < 0 ? 0 : (y >= H ? H - 1 : y);
				return ref[(usize)y * W + x];
			};
			auto Hor = [&](int32 x, int32 y) -> int32 {
				return R(x - 2, y) - 5 * R(x - 1, y) + 20 * R(x, y) + 20 * R(x + 1, y) - 5 * R(x + 2, y) + R(x + 3, y);
			};
			auto Ver = [&](int32 x, int32 y) -> int32 {
				return R(x, y - 2) - 5 * R(x, y - 1) + 20 * R(x, y) + 20 * R(x, y + 1) - 5 * R(x, y + 2) + R(x, y + 3);
			};
			auto B = [&](int32 x, int32 y) -> int32 {
				// Demi-pixel horizontal.
				return ClampU8((Hor(x, y) + 16) >> 5);
			}; // demi-pel horiz.
			auto Hh = [&](int32 x, int32 y) -> int32 {
				// Demi-pixel vertical.
				return ClampU8((Ver(x, y) + 16) >> 5);
			}; // demi-pel vert.
			auto J = [&](int32 x, int32 y) -> int32 {
				const int32 j1 = Hor(x, y - 2) - 5 * Hor(x, y - 1) + 20 * Hor(x, y) + 20 * Hor(x, y + 1) -
								 5 * Hor(x, y + 2) + Hor(x, y + 3);
				return ClampU8((j1 + 512) >> 10);
			};
			const int32 fx = mvx & 3, fy = mvy & 3;
			const int32 bx = px + (mvx >> 2), by = py + (mvy >> 2);
			for (int32 y = 0; y < 16; ++y)
				for (int32 x = 0; x < 16; ++x) {
					const int32 ix = bx + x, iy = by + y;
					int32 v;
					switch (fy * 4 + fx) {
						case 0:
							v = R(ix, iy);
							break;
						case 1:
							v = (R(ix, iy) + B(ix, iy) + 1) >> 1;
							break;
						case 2:
							v = B(ix, iy);
							break;
						case 3:
							v = (B(ix, iy) + R(ix + 1, iy) + 1) >> 1;
							break;
						case 4:
							v = (R(ix, iy) + Hh(ix, iy) + 1) >> 1;
							break;
						case 5:
							v = (B(ix, iy) + Hh(ix, iy) + 1) >> 1;
							break;
						case 6:
							v = (B(ix, iy) + J(ix, iy) + 1) >> 1;
							break;
						case 7:
							v = (B(ix, iy) + Hh(ix + 1, iy) + 1) >> 1;
							break;
						case 8:
							v = Hh(ix, iy);
							break;
						case 9:
							v = (Hh(ix, iy) + J(ix, iy) + 1) >> 1;
							break;
						case 10:
							v = J(ix, iy);
							break;
						case 11:
							v = (J(ix, iy) + Hh(ix + 1, iy) + 1) >> 1;
							break;
						case 12:
							v = (Hh(ix, iy) + R(ix, iy + 1) + 1) >> 1;
							break;
						case 13:
							v = (Hh(ix, iy) + B(ix, iy + 1) + 1) >> 1;
							break;
						case 14:
							v = (J(ix, iy) + B(ix, iy + 1) + 1) >> 1;
							break;
						default:
							v = (Hh(ix + 1, iy) + B(ix, iy + 1) + 1) >> 1;
							break; // 15
					}
					out[y * 16 + x] = (uint8)v;
				}
		}

		// Compensation chroma 1/8-pel bilinéaire (§8.4.2.2.2).
		void NkH264Encoder::McChroma(int32 comp, int32 cpx, int32 cpy, int32 mvx, int32 mvy, uint8 out[64]) {
			const uint8 *ref = comp == 0 ? mRefCb : mRefCr;
			const int32 W = mChromaW, H = mChromaH;
			const int32 fx = mvx & 7, fy = mvy & 7, ox = mvx >> 3, oy = mvy >> 3;
			// (23/10) tout le bloc (et sa colonne / ligne de droite et du dessous) dans l'image : lecture directe
			const int32 x0 = cpx + ox, y0 = cpy + oy;
			if (x0 >= 0 && y0 >= 0 && x0 + 8 < W && y0 + 8 < H) {
				const int32 wA = (8 - fx) * (8 - fy), wB = fx * (8 - fy), wC = (8 - fx) * fy, wD = fx * fy;
				for (int32 y = 0; y < 8; ++y) {
					const uint8 *l0 = ref + (usize)(y0 + y) * W + x0, *l1 = l0 + W;
					for (int32 x = 0; x < 8; ++x)
						out[y * 8 + x] = (uint8)((wA * l0[x] + wB * l0[x + 1] + wC * l1[x] + wD * l1[x + 1] + 32) >> 6);
				}
				return;
			}
			auto C = [&](int32 x, int32 y) -> int32 {
				x = x < 0 ? 0 : (x >= W ? W - 1 : x);
				y = y < 0 ? 0 : (y >= H ? H - 1 : y);
				return ref[(usize)y * W + x];
			};
			for (int32 y = 0; y < 8; ++y)
				for (int32 x = 0; x < 8; ++x) {
					const int32 rx = cpx + x + ox, ry = cpy + y + oy;
					const int32 A = C(rx, ry), Bb = C(rx + 1, ry), Cc = C(rx, ry + 1), D = C(rx + 1, ry + 1);
					out[y * 8 + x] = (uint8)(((8 - fx) * (8 - fy) * A + fx * (8 - fy) * Bb + (8 - fx) * fy * Cc +
											  fx * fy * D + 32) >>
											 6);
				}
		}

		// Prédicteur médian de MV (§8.4.1.3) pour une partition 16×16.
		void NkH264Encoder::PredictMv(int32 mbX, int32 mbY, int32 &pmx, int32 &pmy) {
			auto NB = [&](int32 nx, int32 ny, bool &av, int32 &rf, int32 &mx, int32 &my) {
				if (nx < 0 || ny < tlSliceTop || nx >= mMbW ||
					ny >= mMbH) { // (23/10) hors de la tranche : indisponible
					av = false;
					rf = -1;
					mx = my = 0;
					return;
				}
				av = true;
				const int32 id = ny * mMbW + nx;
				if (mMbInter[id]) {
					rf = 0;
					mx = mMvX[id];
					my = mMvY[id];
				} else {
					rf = -1;
					mx = my = 0;
				}
			};
			bool aA, aB, aC;
			int32 rA, rB, rC, ax, ay, bx, by, cx, cy;
			NB(mbX - 1, mbY, aA, rA, ax, ay);
			NB(mbX, mbY - 1, aB, rB, bx, by);
			NB(mbX + 1, mbY - 1, aC, rC, cx, cy);
			if (!aC)
				NB(mbX - 1, mbY - 1, aC, rC, cx, cy); // repli sur le coin haut-gauche
			if (!aB && !aC && aA) {
				pmx = ax;
				pmy = ay;
				return;
			}
			const bool eA = aA && rA == 0, eB = aB && rB == 0, eC = aC && rC == 0;
			if (eA && !eB && !eC) {
				pmx = ax;
				pmy = ay;
				return;
			}
			if (!eA && eB && !eC) {
				pmx = bx;
				pmy = by;
				return;
			}
			if (!eA && !eB && eC) {
				pmx = cx;
				pmy = cy;
				return;
			}
			auto med = [](int32 a, int32 b, int32 c) -> int32 {
				const int32 mn = a < b ? (a < c ? a : c) : (b < c ? b : c);
				const int32 mx = a > b ? (a > c ? a : c) : (b > c ? b : c);
				return a + b + c - mn - mx;
			};
			pmx = med(ax, bx, cx);
			pmy = med(ay, by, cy);
		}

		// Prédicteur P_Skip (§8.4.1.1) : 0 si un voisin manque ou est inter à MV nul, sinon médian.
		void NkH264Encoder::SkipMv(int32 mbX, int32 mbY, int32 &smx, int32 &smy) {
			bool zero = (mbX == 0) || (mbY == tlSliceTop); // (23/10) la premiere rangee de la tranche
			if (!zero) {
				const int32 idA = mbY * mMbW + (mbX - 1), idB = (mbY - 1) * mMbW + mbX;
				if (mMbInter[idA] && mMvX[idA] == 0 && mMvY[idA] == 0)
					zero = true;
				if (mMbInter[idB] && mMvX[idB] == 0 && mMvY[idB] == 0)
					zero = true;
			}
			if (zero) {
				smx = smy = 0;
				return;
			}
			PredictMv(mbX, mbY, smx, smy);
		}

		// Tente P_Skip : compense au MV de skip, teste le résidu ; si nul, commit (recon = prédiction).
		bool NkH264Encoder::TryInterSkip(int32 mbX, int32 mbY) {
			const int32 px = mbX * 16, py = mbY * 16, cpx = mbX * 8, cpy = mbY * 8;
			int32 smx, smy;
			SkipMv(mbX, mbY, smx, smy);
			uint8 predY[256], cPred[2][64];
			McLuma(px, py, smx, smy, predY);
			// (23/10) P_Skip exige que TOUS les niveaux soient nuls : le premier bloc 4x4 qui en garde un suffit a
			// refuser (meme decision qu'avant, sans quantifier les 15 autres blocs ni la chroma).
			for (int32 blk = 0; blk < 16; ++blk) {
				int32 x4, y4;
				LumaBlk(blk, x4, y4);
				int32 res[16], coef[16], lvl[16];
				for (int32 r = 0; r < 4; ++r)
					for (int32 c = 0; c < 4; ++c)
						res[r * 4 + c] =
							(int32)mY[(usize)(py + y4 + r) * mLumaW + px + x4 + c] - predY[(y4 + r) * 16 + (x4 + c)];
				NkH264Transform::Forward4x4(res, coef);
				NkH264Transform::Quant4x4(coef, lvl, mQp, false);
				for (int32 i = 0; i < 16; ++i)
					if (lvl[i])
						return false;
			}
			const int32 lumaCbp = 0;
			McChroma(0, cpx, cpy, smx, smy, cPred[0]);
			McChroma(1, cpx, cpy, smx, smy, cPred[1]);
			ChromaMb cmb;
			ComputeChromaFromPred(mbX, mbY, cPred, cmb);
			if (lumaCbp != 0 || cmb.cbp != 0)
				return false;
			// P_Skip : reconstruction luma = prédiction (résidu nul), chroma déjà = prédiction.
			for (int32 y = 0; y < 16; ++y)
				for (int32 x = 0; x < 16; ++x)
					mRecY[(usize)(py + y) * mLumaW + px + x] = predY[y * 16 + x];
			const int32 id = mbY * mMbW + mbX;
			mMvX[id] = smx;
			mMvY[id] = smy;
			mMbInter[id] = 1;
			return true;
		}

		// Macrobloc P_L0_16×16 codé : estimation de mouvement (entier→demi→quart), MVD, résidu, reconstruction.
		// (23/10) LA RECHERCHE RAPIDE (le direct) : les vecteurs que le voisinage propose (predicteur median, zero,
		// gauche, haut, haut-droite, et ceux de l'image P precedente au meme endroit et a cote), puis un grand
		// losange (pas de 2) et un petit (pas de 1) tant qu'ils trouvent mieux, puis les 4 diagonales. Meme cout que
		// la recherche exhaustive (SAD + 2 x |ecart au predicteur| en quart de pixel). Les positions restent dans
		// les plans, affinage demi/quart compris. Rend le nombre de positions evaluees.
		int32 NkH264Encoder::FastSearch(int32 mbX, int32 mbY, int32 pmx, int32 pmy, int32 &bix, int32 &biy) {
			const int32 M = kPlaneMargin, PW = mPlanPas, px = mbX * 16, py = mbY * 16;
			const int32 ixMin = 3 - M - px, ixMax = PW - 20 - M - px, iyMin = 3 - M - py,
						iyMax = mPlaneLines - 20 - M - py;
			const uint8 *src = mY + (usize)py * mLumaW + px;
			const int64 kInfinity = (int64)1 << 60;
			int64 best = kInfinity;
			int32 n = 0;
			auto cost = [&](int32 ix, int32 iy) -> int64 {
				if (ix < ixMin || ix > ixMax || iy < iyMin || iy > iyMax)
					return kInfinity;
				++n;
				const int32 cxq = ix * 4 - pmx, cyq = iy * 4 - pmy;
				int64 s = 2 * ((cxq < 0 ? -cxq : cxq) + (cyq < 0 ? -cyq : cyq));
				const uint8 *r = mPlanF + (usize)(py + iy + M) * PW + (usize)(px + ix + M);
				for (int32 y = 0; y < 16; ++y) {
					const uint8 *a = src + (usize)y * mLumaW, *b = r + (usize)y * PW;
					int32 l = 0;
					for (int32 x = 0; x < 16; ++x) {
						const int32 d = (int32)a[x] - b[x];
						l += d < 0 ? -d : d;
					}
					s += l;
					if (s >= best) // ne peut plus battre le meilleur : inutile de finir
						return s;
				}
				return s;
			};
			auto tryCandidate = [&](int32 ix, int32 iy) {
				const int64 c = cost(ix, iy);
				if (c < best) {
					best = c;
					bix = ix;
					biy = iy;
				}
			};
			auto toInteger = [](int32 q) {
				// Quart de pixel vers le pixel le plus proche.
				return (q + 2) >> 2;
			}; // quart de pixel -> pixel le plus proche
			if (mutationZeroSearch) { // contre-epreuve h264-recherche-zero : le vecteur nul seul
				tryCandidate(0, 0);
				return n;
			}
			tryCandidate(toInteger(pmx), toInteger(pmy));
			tryCandidate(0, 0);
			const int32 id = mbY * mMbW + mbX;
			if (mbX > 0)
				tryCandidate(toInteger(mMvX[id - 1]), toInteger(mMvY[id - 1]));
			if (mbY > tlSliceTop) { // (23/10) une autre tranche s'ecrit en meme temps : pas ses vecteurs
				tryCandidate(toInteger(mMvX[id - mMbW]), toInteger(mMvY[id - mMbW]));
				if (mbX + 1 < mMbW)
					tryCandidate(toInteger(mMvX[id - mMbW + 1]), toInteger(mMvY[id - mMbW + 1]));
			}
			tryCandidate(toInteger(mMvPrecX[id]), toInteger(mMvPrecY[id]));
			if (mbX + 1 < mMbW)
				tryCandidate(toInteger(mMvPrecX[id + 1]), toInteger(mMvPrecY[id + 1]));
			if (mbY + 1 < mMbH)
				tryCandidate(toInteger(mMvPrecX[id + mMbW]), toInteger(mMvPrecY[id + mMbW]));
			if (best >= kInfinity) { // aucun candidat dans les plans (n'arrive pas avec la marge) : le centre
				bix = 0;
				biy = 0;
				return n;
			}
			for (int32 step = 2; step >= 1; --step)
				for (int32 k = 0; k < 16; ++k) {
					const int32 cx = bix, cy = biy;
					tryCandidate(cx + step, cy);
					tryCandidate(cx - step, cy);
					tryCandidate(cx, cy + step);
					tryCandidate(cx, cy - step);
					if (bix == cx && biy == cy)
						break;
				}
			const int32 cx = bix, cy = biy;
			tryCandidate(cx + 1, cy + 1);
			tryCandidate(cx - 1, cy + 1);
			tryCandidate(cx + 1, cy - 1);
			tryCandidate(cx - 1, cy - 1);
			return n;
		}

		void NkH264Encoder::EncodeMbInter(NkH264BitWriter &bs, int32 mbX, int32 mbY) {
			const int32 px = mbX * 16, py = mbY * 16, cpx = mbX * 8, cpy = mbY * 8, nzW = mMbW * 4;
			int32 pmx, pmy;
			PredictMv(mbX, mbY, pmx, pmy);
			const float64 tMv0 = mProfileActive ? ProfileNowMs() : 0.0;

			auto SadAt = [&](int32 mvx, int32 mvy) -> int64 {
				uint8 pr[256];
				McLuma(px, py, mvx, mvy, pr);
				int64 s = 0;
				for (int32 y = 0; y < 16; ++y)
					for (int32 x = 0; x < 16; ++x) {
						const int32 d = (int32)mY[(usize)(py + y) * mLumaW + px + x] - pr[y * 16 + x];
						s += d < 0 ? -d : d;
					}
				return s;
			};
			auto SadInt = [&](int32 ix, int32 iy) -> int64 {
				int64 s = 0;
				// (23/10) dans le plan F (la reference aux bords prolonges), sans borner chaque pixel : memes valeurs
				const int32 fx = px + ix + kPlaneMargin, fy = py + iy + kPlaneMargin;
				if (mPlanesReady && fx >= 0 && fy >= 0 && fx + 16 <= mPlanPas && fy + 16 <= mPlaneLines) {
					for (int32 y = 0; y < 16; ++y) {
						const uint8 *a = mY + (usize)(py + y) * mLumaW + px,
									*b = mPlanF + (usize)(fy + y) * mPlanPas + fx;
						int32 l = 0;
						for (int32 x = 0; x < 16; ++x) {
							const int32 d = (int32)a[x] - b[x];
							l += d < 0 ? -d : d;
						}
						s += l;
					}
					return s;
				}
				for (int32 y = 0; y < 16; ++y)
					for (int32 x = 0; x < 16; ++x) {
						int32 rx = px + x + ix, ry = py + y + iy;
						rx = rx < 0 ? 0 : (rx >= mLumaW ? mLumaW - 1 : rx);
						ry = ry < 0 ? 0 : (ry >= mLumaH ? mLumaH - 1 : ry);
						const int32 d = (int32)mY[(usize)(py + y) * mLumaW + px + x] - mRefY[(usize)ry * mLumaW + rx];
						s += d < 0 ? -d : d;
					}
				return s;
			};
			// recherche entière autour du prédicteur (biais léger vers le prédicteur pour limiter le MVD).
			const int32 cix = pmx >> 2, ciy = pmy >> 2, Rng = 16;
			int32 bix = cix, biy = ciy;
			int64 positions = 0;
			// (23/10) La recherche EXHAUSTIVE +-16 (1 089 positions) ne tient pas le temps reel sur une image qui
			// change en entier (4 s par image 720p, mesure NKMediaTest --mesure-h264) : elle reste la reference de
			// qualite des bancs ; le direct prend la recherche RAPIDE (predicteurs, puis losanges).
			const bool exhaustive = exhaustiveSearch || !mPlanesReady;
			if (exhaustive) {
				int64 best = -1;
				for (int32 dy = -Rng; dy <= Rng; ++dy)
					for (int32 dx = -Rng; dx <= Rng; ++dx) {
						const int32 ix = cix + dx, iy = ciy + dy;
						const int32 cxq = ix * 4 - pmx, cyq = iy * 4 - pmy;
						const int64 s = SadInt(ix, iy) + 2 * ((cxq < 0 ? -cxq : cxq) + (cyq < 0 ? -cyq : cyq));
						if (best < 0 || s < best) {
							best = s;
							bix = ix;
							biy = iy;
						}
					}
				positions = (int64)(2 * Rng + 1) * (2 * Rng + 1);
			} else
				positions = FastSearch(mbX, mbY, pmx, pmy, bix, biy);
			int32 bmx = bix * 4, bmy = biy * 4;
			// affinage demi-pel puis quart-pel.
			for (int32 step = 2; step >= 1; --step) {
				int64 b2 = SadAt(bmx, bmy);
				int32 nx = bmx, ny = bmy;
				for (int32 dy = -step; dy <= step; dy += step)
					for (int32 dx = -step; dx <= step; dx += step) {
						if (!dx && !dy)
							continue;
						const int64 s = SadAt(bmx + dx, bmy + dy);
						if (s < b2) {
							b2 = s;
							nx = bmx + dx;
							ny = bmy + dy;
						}
					}
				bmx = nx;
				bmy = ny;
			}

			const float64 tMv1 = mProfileActive ? ProfileNowMs() : 0.0;
			if (mProfileActive) {
				CurrentProfile().motionMs += tMv1 - tMv0;
				CurrentProfile().integerPositions += positions;
			}
			uint8 predY[256], cPred[2][64];
			McLuma(px, py, bmx, bmy, predY);
			McChroma(0, cpx, cpy, bmx, bmy, cPred[0]);
			McChroma(1, cpx, cpy, bmx, bmy, cPred[1]);
			int32 lvlBlk[16][16];
			for (int32 blk = 0; blk < 16; ++blk) {
				int32 x4, y4;
				LumaBlk(blk, x4, y4);
				int32 res[16], coef[16];
				for (int32 r = 0; r < 4; ++r)
					for (int32 c = 0; c < 4; ++c)
						res[r * 4 + c] =
							(int32)mY[(usize)(py + y4 + r) * mLumaW + px + x4 + c] - predY[(y4 + r) * 16 + (x4 + c)];
				NkH264Transform::Forward4x4(res, coef);
				NkH264Transform::Quant4x4(coef, lvlBlk[blk], mQp, false);
			}
			int32 lumaCbp = 0;
			for (int32 k = 0; k < 4; ++k) {
				bool cd = false;
				for (int32 b = 0; b < 4 && !cd; ++b)
					for (int32 i = 0; i < 16; ++i)
						if (lvlBlk[k * 4 + b][i]) {
							cd = true;
							break;
						}
				if (cd)
					lumaCbp |= (1 << k);
			}
			ChromaMb cmb;
			ComputeChromaFromPred(mbX, mbY, cPred, cmb);
			const int32 cbp = lumaCbp + 16 * cmb.cbp;
			int32 codeNum = 0;
			for (int32 n = 0; n < 48; ++n)
				if (kCbpInter[n] == cbp) {
					codeNum = n;
					break;
				}

			bs.Ue(0);				// mb_type = P_L0_16×16
			bs.Se(bmx - pmx);		// mvd_l0 x
			bs.Se(bmy - pmy);		// mvd_l0 y
			bs.Ue((uint32)codeNum); // coded_block_pattern (Inter)
			if (cbp > 0)
				bs.Se(0); // mb_qp_delta

			const int32 bx0 = mbX * 4, by0 = mbY * 4;
			for (int32 k = 0; k < 4; ++k) {
				if (!(lumaCbp & (1 << k))) {
					for (int32 b = 0; b < 4; ++b) {
						int32 x4, y4;
						LumaBlk(k * 4 + b, x4, y4);
						mLumaNz[(by0 + y4 / 4) * nzW + bx0 + x4 / 4] = 0;
					}
					continue;
				}
				for (int32 b = 0; b < 4; ++b) {
					const int32 blk = k * 4 + b;
					int32 x4, y4;
					LumaBlk(blk, x4, y4);
					const int32 bx = bx0 + x4 / 4, by = by0 + y4 / 4;
					const int32 nA = (bx > 0) ? mLumaNz[by * nzW + (bx - 1)] : -1;
					const int32 nB = (by > tlSliceTop * 4) ? mLumaNz[(by - 1) * nzW + bx] : -1;
					const int32 nC = PredictNc(nA, nB);
					int32 scan[16];
					for (int32 i = 0; i < 16; ++i)
						scan[i] = lvlBlk[blk][kZigZag[i]];
					mLumaNz[by * nzW + bx] = NkH264Cavlc::EncodeResidual(bs, scan, 16, nC);
				}
			}

			// reconstruction luma (prédiction + résidu déquantifié, résidu nul si 8×8 non codé).
			for (int32 blk = 0; blk < 16; ++blk) {
				int32 x4, y4;
				LumaBlk(blk, x4, y4);
				int32 deq[16], resRec[16];
				if (lumaCbp & (1 << (blk >> 2)))
					NkH264Transform::Dequant4x4(lvlBlk[blk], deq, mQp);
				else
					for (int32 i = 0; i < 16; ++i)
						deq[i] = 0;
				NkH264Transform::Inverse4x4(deq, resRec);
				for (int32 r = 0; r < 4; ++r)
					for (int32 c = 0; c < 4; ++c)
						mRecY[(usize)(py + y4 + r) * mLumaW + px + x4 + c] =
							ClampU8(predY[(y4 + r) * 16 + (x4 + c)] + resRec[r * 4 + c]);
			}

			WriteChromaResidual(bs, mbX, mbY, cmb);
			const int32 id = mbY * mMbW + mbX;
			mMvX[id] = bmx;
			mMvY[id] = bmy;
			mMbInter[id] = 1;
			if (mProfileActive)
				CurrentProfile().residualMs += ProfileNowMs() - tMv1;
		}

		// Trame P complète : une tranche P par groupe de rangées (mb_skip_run + P_L0_16×16), encodées en parallèle,
		// puis le déblocage de toute l'image.
		void NkH264Encoder::EncodePFrame(NkVector<uint8> &out) {
			for (int32 i = 0; i < mMbW * 4 * mMbH * 4; ++i) {
				mLumaNz[i] = 0;
				mI4Mode[i] = 2;
			}
			for (int32 i = 0; i < mMbW * 2 * mMbH * 2; ++i)
				mChromaNz[0][i] = mChromaNz[1][i] = 0;
			for (int32 i = 0; i < mMbW * mMbH; ++i) {
				if (mMvPrecX &&
					mMvPrecY) { // (23/10) les vecteurs de l'image precedente : des candidats de la recherche rapide
					mMvPrecX[i] = mMvX[i];
					mMvPrecY[i] = mMvY[i];
				}
				mMvX[i] = mMvY[i] = 0;
				mMbInter[i] = 0;
			}
			// (23/10) les plans demi-pel de la reference, une fois pour toute l'image
			if (mPlanF && mPlanB && mPlanH && mPlanJ && mPlanHor && mMvPrecX && mMvPrecY && !mPlanesReady) {
				const float64 tPlans = mProfileActive ? ProfileNowMs() : 0.0;
				PreparePlanes();
				if (mProfileActive)
					CurrentProfile().plansMs += ProfileNowMs() - tPlans;
			}
			const int32 n = EffectiveSlices();
			NkVector<uint8> nals[8];
			Profile profiles[8];
			H264InParallel(n, n, [&](int32 k) {
				tlProfile = mProfileActive ? &profiles[k] : nullptr;
				EncodeSliceP(k * mMbH / n, (k + 1) * mMbH / n, nals[k]);
				tlProfile = nullptr;
			});
			for (int32 k = 0; k < n; ++k) {
				for (usize i = 0; i < nals[k].Size(); ++i)
					out.PushBack(nals[k][i]);
				if (mProfileActive) { // le temps CPU de chaque phase, toutes tranches additionnees
					mProfile.skipMs += profiles[k].skipMs;
					mProfile.motionMs += profiles[k].motionMs;
					mProfile.residualMs += profiles[k].residualMs;
					mProfile.mbSkipped += profiles[k].mbSkipped;
					mProfile.mbCodes += profiles[k].mbCodes;
					mProfile.integerPositions += profiles[k].integerPositions;
				}
			}
			const float64 tDeb = mProfileActive ? ProfileNowMs() : 0.0;
			DeblockFrame();
			if (mProfileActive)
				CurrentProfile().deblockingMs += ProfileNowMs() - tDeb;
		}

		// Une tranche P : les rangées de macroblocs [r0, r1). Les voisins du dessus de r0 sont indisponibles.
		void NkH264Encoder::EncodeSliceP(int32 r0, int32 r1, NkVector<uint8> &nal) {
			tlSliceTop = r0;
			NkH264BitWriter bs;
			WriteSliceHeader(bs, r0 * mMbW, false);
			const int32 total = r1 * mMbW;
			int32 mbAddr = r0 * mMbW;
			while (mbAddr < total) {
				int32 skipRun = 0;
				for (;;) { // (23/10) le profil compte le temps des essais P_Skip
					if (mbAddr >= total)
						break;
					const float64 tSkip = mProfileActive ? ProfileNowMs() : 0.0;
					const bool skipped = TryInterSkip(mbAddr % mMbW, mbAddr / mMbW);
					if (mProfileActive) {
						CurrentProfile().skipMs += ProfileNowMs() - tSkip;
						++(skipped ? CurrentProfile().mbSkipped : CurrentProfile().mbCodes);
					}
					if (!skipped)
						break;
					++skipRun;
					++mbAddr;
				}
				bs.Ue((uint32)skipRun);
				if (mbAddr < total) {
					EncodeMbInter(bs, mbAddr % mMbW, mbAddr / mMbW);
					++mbAddr;
				}
			}
			bs.TrailingBits();
			bs.EmitNal(nal, 2, 1); // nal_ref_idc=2, nal_unit_type=1 (tranche non-IDR)
			tlSliceTop = 0;
		}

		float64 NkH264Encoder::ProfileNowMs() const {
			return NkChrono::Now().milliseconds;
		}

		NkH264Encoder::Profile &NkH264Encoder::CurrentProfile() {
			return tlProfile ? *tlProfile : mProfile;
		}

		// (23/10) Le nombre de tranches d'une image : `tranches` s'il est pose, sinon une par coeur (8 au plus),
		// chacune d'au moins 4 rangees de macroblocs (une petite image reste d'une seule tranche).
		int32 NkH264Encoder::EffectiveSlices() const {
			int32 n = slices;
			if (n <= 0) {
				n = (int32)H264Pool().GetNumWorkers() + 1;
				if (n > 8)
					n = 8;
			}
			if (n > mMbH / 4)
				n = mMbH / 4;
			return n < 1 ? 1 : n;
		}

		// En-tete d'une tranche (§7.3.3) qui commence au macrobloc `firstMb`.
		void NkH264Encoder::WriteSliceHeader(NkH264BitWriter &bs, int32 firstMb, bool idr) {
			bs.Clear();
			bs.Ue((uint32)firstMb);			  // first_mb_in_slice
			bs.Ue(idr ? 2u : 0u);			  // slice_type = I ou P
			bs.Ue(0);						  // pic_parameter_set_id
			bs.PutBits((uint32)mFrameNum, 8); // frame_num (IDR = 0)
			if (idr)
				bs.Ue((uint32)(mFrame & 1)); // idr_pic_id (alterne ; le meme pour toutes les tranches de l'image)
			bs.PutBits((uint32)mPoc, 8);	 // pic_order_cnt_lsb (IDR = 0)
			if (idr) {
				bs.PutBits(0, 1); // no_output_of_prior_pics_flag
				bs.PutBits(0, 1); // long_term_reference_flag
			} else {
				bs.PutFlag(0); // num_ref_idx_active_override_flag
				bs.PutFlag(0); // ref_pic_list_modification_flag_l0
				bs.PutFlag(0); // adaptive_ref_pic_marking_mode_flag
			}
			bs.Se(0);				   // slice_qp_delta
			bs.Ue(mDeblock ? 0u : 1u); // disable_deblocking_filter_idc
			if (mDeblock) {
				bs.Se(0);
				bs.Se(0);
			}
		}

		// --------------------------------------------------------------------------
		void NkH264Encoder::EncodeFrame(NkVector<uint8> &out) {
			// Type de trame : IDR périodique (intra) sinon P (inter). La 1re trame est toujours IDR.
			// (23/10) l intervalle se compte DEPUIS LA DERNIERE IDR (une IDR demandee par ForceKeyFrame le remet a
			// zero)
			const bool idr = mFrame == 0 || mSinceIdr >= mGop || mForceIdr;
			mForceIdr = false;
			mSinceIdr = idr ? 1 : mSinceIdr + 1;
			if (idr) {
				mFrameNum = 0;
				mPoc = 0;
			} else {
				EncodePFrame(out);
				return;
			}

			NkH264BitWriter bs;

			// SPS (nal_unit_type 7, ref_idc 3).
			bs.Clear();
			bs.PutBits(66, 8);	 // profile_idc = baseline
			bs.PutBits(0x80, 8); // constraint_set0_flag=1 + reserved
			bs.PutBits(51, 8);	 // level_idc = 5.1 (large, jamais rejeté)
			bs.Ue(0);			 // seq_parameter_set_id
			bs.Ue(4);			 // log2_max_frame_num_minus4 → frame_num sur 8 bits
			bs.Ue(0);			 // pic_order_cnt_type = 0
			bs.Ue(4);			 // log2_max_pic_order_cnt_lsb_minus4 → poc sur 8 bits
			bs.Ue(1);			 // max_num_ref_frames
			bs.PutBits(0, 1);	 // gaps_in_frame_num_value_allowed_flag
			bs.Ue((uint32)(mMbW - 1));
			bs.Ue((uint32)(mMbH - 1));
			bs.PutBits(1, 1); // frame_mbs_only_flag
			bs.PutBits(1, 1); // direct_8x8_inference_flag
			const bool crop = (mLumaW != mWidth) || (mLumaH != mHeight);
			bs.PutBits(crop ? 1 : 0, 1);
			if (crop) {
				bs.Ue(0);								 // crop left
				bs.Ue((uint32)((mLumaW - mWidth) / 2));	 // crop right (CropUnitX=2)
				bs.Ue(0);								 // crop top
				bs.Ue((uint32)((mLumaH - mHeight) / 2)); // crop bottom (CropUnitY=2)
			}
			// VUI : signale un flux YUV PLEINE PLAGE (0..255) + BT.601. Sans ca le decodeur
			// suppose limited-range (16..235) et RE-ETIRE la plage -> couleurs delavees / contraste faux.
			bs.PutBits(1, 1); // vui_parameters_present_flag
			bs.PutBits(0, 1); // aspect_ratio_info_present_flag
			bs.PutBits(0, 1); // overscan_info_present_flag
			bs.PutBits(1, 1); // video_signal_type_present_flag
			bs.PutBits(5, 3); // video_format = unspecified
			bs.PutBits(1, 1); // video_full_range_flag = 1 (PLEINE PLAGE)
			bs.PutBits(1, 1); // colour_description_present_flag
			bs.PutBits(6, 8); // colour_primaries = SMPTE170M (BT.601)
			bs.PutBits(6, 8); // transfer_characteristics = SMPTE170M
			bs.PutBits(6, 8); // matrix_coefficients = SMPTE170M
			bs.PutBits(0, 1); // chroma_loc_info_present_flag
			bs.PutBits(0, 1); // timing_info_present_flag
			bs.PutBits(0, 1); // nal_hrd_parameters_present_flag
			bs.PutBits(0, 1); // vcl_hrd_parameters_present_flag
			bs.PutBits(0, 1); // pic_struct_present_flag
			bs.PutBits(0, 1); // bitstream_restriction_flag
			bs.TrailingBits();
			bs.EmitNal(out, 3, 7);

			// PPS (nal_unit_type 8, ref_idc 3).
			bs.Clear();
			bs.Ue(0);		  // pic_parameter_set_id
			bs.Ue(0);		  // seq_parameter_set_id
			bs.PutBits(0, 1); // entropy_coding_mode_flag = CAVLC
			bs.PutBits(0, 1); // bottom_field_pic_order_in_frame_present_flag
			bs.Ue(0);		  // num_slice_groups_minus1
			bs.Ue(0);		  // num_ref_idx_l0_default_active_minus1
			bs.Ue(0);		  // num_ref_idx_l1_default_active_minus1
			bs.PutBits(0, 1); // weighted_pred_flag
			bs.PutBits(0, 2); // weighted_bipred_idc
			bs.Se(mQp - 26);  // pic_init_qp_minus26
			bs.Se(0);		  // pic_init_qs_minus26
			bs.Se(0);		  // chroma_qp_index_offset
			bs.PutBits(1, 1); // deblocking_filter_control_present_flag (on signale le déblocage par tranche)
			bs.PutBits(0, 1); // constrained_intra_pred_flag
			bs.PutBits(0, 1); // redundant_pic_cnt_present_flag
			bs.TrailingBits();
			bs.EmitNal(out, 3, 8);

			// Les tranches IDR (nal_unit_type 5, ref_idc 3), encodées en parallèle (23/10), puis le déblocage.
			for (int32 i = 0; i < mMbW * 4 * mMbH * 4; ++i) {
				mLumaNz[i] = 0;
				mI4Mode[i] = 2; // DC par défaut
			}
			for (int32 i = 0; i < mMbW * 2 * mMbH * 2; ++i)
				mChromaNz[0][i] = mChromaNz[1][i] = 0;
			if (mMbInter)
				for (int32 i = 0; i < mMbW * mMbH; ++i) {
					mMbInter[i] = 0; // IDR = tout intra (pour la force de bord du déblocage)
					mMvX[i] = mMvY[i] = 0;
				}
			const float64 tIntra = mProfileActive ? ProfileNowMs() : 0.0;
			const int32 n = EffectiveSlices();
			NkVector<uint8> nals[8];
			H264InParallel(n, n, [&](int32 k) {
				// Une tranche par tâche.
				EncodeSliceI(k * mMbH / n, (k + 1) * mMbH / n, nals[k]);
			});
			for (int32 k = 0; k < n; ++k)
				for (usize i = 0; i < nals[k].Size(); ++i)
					out.PushBack(nals[k][i]);

			// Déblocage en boucle : filtre la reconstruction (sortie + future référence P).
			const float64 tDeb = mProfileActive ? ProfileNowMs() : 0.0;
			if (mProfileActive)
				CurrentProfile().intraMs += tDeb - tIntra;
			DeblockFrame();
			if (mProfileActive)
				CurrentProfile().deblockingMs += ProfileNowMs() - tDeb;
		}

		// Une tranche IDR : les rangées de macroblocs [r0, r1), tous intra. Les voisins du dessus de r0 sont
		// indisponibles.
		void NkH264Encoder::EncodeSliceI(int32 r0, int32 r1, NkVector<uint8> &nal) {
			tlSliceTop = r0;
			NkH264BitWriter bs;
			WriteSliceHeader(bs, r0 * mMbW, true);
			for (int32 mbY = r0; mbY < r1; ++mbY)
				for (int32 mbX = 0; mbX < mMbW; ++mbX) {
					// Choix I_16×16 / I_4×4 par activité (détail fin des blocs 4×4). Heuristique simple :
					// zone plate → I_16×16 (en-tête compact) ; zone texturée → I_4×4 (prédiction fine).
					const int32 px = mbX * 16, py = mbY * 16;
					int64 detail = 0;
					for (int32 by = 0; by < 4; ++by)
						for (int32 bx = 0; bx < 4; ++bx) {
							int32 sum = 0;
							for (int32 r = 0; r < 4; ++r)
								for (int32 c = 0; c < 4; ++c)
									sum += mY[(usize)(py + by * 4 + r) * mLumaW + px + bx * 4 + c];
							const int32 mean = sum >> 4;
							for (int32 r = 0; r < 4; ++r)
								for (int32 c = 0; c < 4; ++c) {
									const int32 d = mY[(usize)(py + by * 4 + r) * mLumaW + px + bx * 4 + c] - mean;
									detail += d < 0 ? -d : d;
								}
						}
					if (detail > 256 * 6) // ~6 niveaux d'écart moyen/pixel → I_4×4
						EncodeMbIntra4x4(bs, mbX, mbY);
					else
						EncodeMacroblock(bs, mbX, mbY);
				}
			bs.TrailingBits();
			bs.EmitNal(nal, 3, 5);
			tlSliceTop = 0;
		}

		// --------------------------------------------------------------------------
		int32 NkH264Encoder::AddAudioTrack(int32 sampleRate, int32 channels, const char *lang3) {
			return mMp4 ? mMp4Writer.AddAudioTrack(sampleRate, channels, lang3) : -1;
		}

		void NkH264Encoder::WriteAudioPcm(int32 trackIdx, const int16 *interleaved, uint32 frames) {
			if (mMp4)
				mMp4Writer.AppendAudioPcm(trackIdx, interleaved, frames);
		}

		int32 NkH264Encoder::AddSubtitleTrack(const char *lang3) {
			return mMp4 ? mMp4Writer.AddSubtitleTrack(lang3) : -1;
		}

		void NkH264Encoder::AddSubtitle(int32 trackIdx, const char *utf8, uint32 startMs, uint32 durMs) {
			if (mMp4)
				mMp4Writer.AddSubtitle(trackIdx, utf8, startMs, durMs);
		}

		bool NkH264Encoder::EnableReconDump(const char *path) {
			const uint32 mode =
				(uint32)NkFileMode::NK_FileMode_Write | (uint32)NkFileMode::NK_FileMode_Binary | (uint32)NkFileMode::NK_FileMode_Truncate;
			mReconDump = mReconFile.Open(path, (NkFileMode)mode);
			return mReconDump;
		}

		bool NkH264Encoder::WriteFrame(const uint8 *pixels, NkVideoInputFormat fmt) {
			if (!mOpen || !pixels)
				return false;
			const float64 tProfile0 = mProfileActive ? ProfileNowMs() : 0.0;
			ConvertToYuv(pixels, fmt);
			const float64 tProfile1 = mProfileActive ? ProfileNowMs() : 0.0;
			NkVector<uint8> out;
			EncodeFrame(out);
			if (mProfileActive) { // (23/10) le profil : conversion, puis la trame entiere selon son type
				const float64 t2 = ProfileNowMs();
				CurrentProfile().conversionMs += tProfile1 - tProfile0;
				if (mSinceIdr == 1) {
					CurrentProfile().totalIMs += t2 - tProfile1;
					++CurrentProfile().imagesI;
				} else {
					CurrentProfile().totalPMs += t2 - tProfile1;
					++CurrentProfile().imagesP;
				}
			}

			if (mMp4) {
				// Découpe le flux Annex-B en NAL ; SPS/PPS → avcC, VCL → échantillon (NAL longueur-préfixée).
				NkVector<uint8> sample;
				bool isIdr = false;
				const uint64 sz = out.Size();
				uint64 i = 0;
				while (i + 3 < sz) {
					// trouve un start code 00 00 01 (précédé éventuellement d'un 00).
					if (!(out[i] == 0 && out[i + 1] == 0 && out[i + 2] == 1)) {
						++i;
						continue;
					}
					const uint64 nalStart = i + 3;
					// fin = prochain start code ou fin du flux.
					uint64 j = nalStart;
					uint64 nalEnd = sz;
					while (j + 3 < sz) {
						if (out[j] == 0 && out[j + 1] == 0 && out[j + 2] == 1) {
							nalEnd = (j > nalStart && out[j - 1] == 0) ? j - 1 : j;
							break;
						}
						++j;
					}
					const uint8 nalType = out[nalStart] & 0x1F;
					const uint32 nalLen = (uint32)(nalEnd - nalStart);
					if (nalType == 7) {
						mMp4Writer.SetSps(&out[nalStart], nalLen);
					} else if (nalType == 8) {
						mMp4Writer.SetPps(&out[nalStart], nalLen);
					} else if (nalType == 1 || nalType == 5) {
						if (nalType == 5)
							isIdr = true;
						sample.PushBack((uint8)(nalLen >> 24));
						sample.PushBack((uint8)((nalLen >> 16) & 0xFF));
						sample.PushBack((uint8)((nalLen >> 8) & 0xFF));
						sample.PushBack((uint8)(nalLen & 0xFF));
						for (uint32 k = 0; k < nalLen; ++k)
							sample.PushBack(out[nalStart + k]);
					}
					i = nalEnd;
				}
				if (sample.Size() > 0)
					mMp4Writer.WriteSample(sample.Data(), (uint32)sample.Size(), isIdr);
			} else if (out.Size() > 0) {
				mFile.Write(out.Data(), out.Size());
			}

			// dump de reconstruction (YUV420 planar recadré) pour validation externe.
			if (mReconDump) {
				const int32 cw = (mWidth + 1) / 2, ch = (mHeight + 1) / 2;
				for (int32 y = 0; y < mHeight; ++y)
					mReconFile.Write(&mRecY[(usize)y * mLumaW], (usize)mWidth);
				for (int32 y = 0; y < ch; ++y)
					mReconFile.Write(&mRecCb[(usize)y * mChromaW], (usize)cw);
				for (int32 y = 0; y < ch; ++y)
					mReconFile.Write(&mRecCr[(usize)y * mChromaW], (usize)cw);
			}

			// la reconstruction déblocquée devient la référence de la trame suivante (P).
			const usize lumaN = (usize)mLumaW * mLumaH, chromaN = (usize)mChromaW * mChromaH;
			for (usize i = 0; i < lumaN; ++i)
				mRefY[i] = mRecY[i];
			for (usize i = 0; i < chromaN; ++i) {
				mRefCb[i] = mRecCb[i];
				mRefCr[i] = mRecCr[i];
			}
			mPlanesReady = false; // (23/10) nouvelle reference : ses plans seront recalcules par la prochaine image P
			mFrameNum = (mFrameNum + 1) & 0xFF;
			mPoc = (mPoc + 2) & 0xFF;
			++mFrame;
			return true;
		}

		bool NkH264Encoder::Close() {
			if (!mOpen)
				return false;
			if (mMp4)
				mMp4Writer.Close();
			else
				mFile.Close();
			Free();
			mOpen = false;
			return true;
		}

		// --------------------------------------------------------------------------
		bool NkH264Encoder::SelfTest() {
			// Encode un dégradé 32×32 en mémoire et vérifie la présence des NAL SPS/PPS/IDR.
			NkH264Encoder enc;
			enc.mWidth = 32;
			enc.mHeight = 32;
			enc.mQp = 26;
			enc.mMbW = 2;
			enc.mMbH = 2;
			enc.mLumaW = 32;
			enc.mLumaH = 32;
			enc.mChromaW = 16;
			enc.mChromaH = 16;
			enc.mFrame = 0;
			const usize lumaN = 32 * 32, chromaN = 16 * 16;
			enc.mY = (uint8 *)memory::NkAlloc(lumaN);
			enc.mCb = (uint8 *)memory::NkAlloc(chromaN);
			enc.mCr = (uint8 *)memory::NkAlloc(chromaN);
			enc.mRecY = (uint8 *)memory::NkAlloc(lumaN);
			enc.mRecCb = (uint8 *)memory::NkAlloc(chromaN);
			enc.mRecCr = (uint8 *)memory::NkAlloc(chromaN);
			enc.mLumaNz = (int32 *)memory::NkAlloc((usize)8 * 8 * sizeof(int32));
			enc.mChromaNz[0] = (int32 *)memory::NkAlloc((usize)4 * 4 * sizeof(int32));
			enc.mChromaNz[1] = (int32 *)memory::NkAlloc((usize)4 * 4 * sizeof(int32));
			enc.mI4Mode = (int32 *)memory::NkAlloc((usize)8 * 8 * sizeof(int32));
			enc.mMvX = (int32 *)memory::NkAlloc((usize)2 * 2 * sizeof(int32));
			enc.mMvY = (int32 *)memory::NkAlloc((usize)2 * 2 * sizeof(int32));
			enc.mMbInter = (int32 *)memory::NkAlloc((usize)2 * 2 * sizeof(int32));
			if (!enc.mY || !enc.mLumaNz || !enc.mChromaNz[0] || !enc.mChromaNz[1] || !enc.mI4Mode || !enc.mMvX ||
				!enc.mMvY || !enc.mMbInter) {
				enc.Free();
				return false;
			}
			for (int32 y = 0; y < 32; ++y)
				for (int32 x = 0; x < 32; ++x)
					enc.mY[y * 32 + x] = (uint8)(x * 8 + y * 4);
			for (int32 i = 0; i < (int32)chromaN; ++i) {
				enc.mCb[i] = 128;
				enc.mCr[i] = 128;
			}

			NkVector<uint8> out;
			enc.EncodeFrame(out);
			enc.Free();

			if (out.Size() < 16)
				return false;
			// parcourt les NAL Annex-B, collecte les types rencontrés.
			bool sawSps = false, sawPps = false, sawIdr = false;
			for (uint64 i = 0; i + 4 < out.Size(); ++i) {
				if (out[i] == 0 && out[i + 1] == 0 && out[i + 2] == 0 && out[i + 3] == 1) {
					const int32 t = out[i + 4] & 0x1F;
					if (t == 7)
						sawSps = true;
					else if (t == 8)
						sawPps = true;
					else if (t == 5)
						sawIdr = true;
				}
			}
			return sawSps && sawPps && sawIdr;
		}

	} // namespace media
} // namespace nkentseu
