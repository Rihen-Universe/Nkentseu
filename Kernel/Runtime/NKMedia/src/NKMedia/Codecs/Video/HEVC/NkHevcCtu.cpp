/**
 * @file NkHevcCtu.cpp
 * @brief briques 5+6 : slice_segment_data()
 *        INTRA, du CABAC jusqu'aux PIXELS.
 * @details Brique 5 (parse) : sao() (§7.3.8.3), coding_quadtree (§7.3.8.4), coding_unit
 *          intra (§7.3.8.5, modes luma via MPM §8.4.2 — le SCAN des résidus dépend du
 *          mode), transform_tree (§7.3.8.8), cu_qp_delta (§7.3.8.10), residual_coding
 *          (§7.3.8.11 complet), WPP (§9.3.1). Validation structurelle type tiles VP9.
 *
 *          Brique 6 (reconstruction) : dérivation du QP par groupe de quantification
 *          (§8.6.1, chroma via table 4:2:0), déquant (§8.6.3), transformées inverses
 *          (DST 4×4 luma intra + DCT 4-32 en deux passes avec écrêtage 16 bits, §8.6.4),
 *          prédiction intra 35 modes (§8.4.4.2 : référence + substitution, lissage
 *          [1 2 1] + lissage fort 32×32, Planar/DC/angulaire + filtres de bord) et
 *          reconstruction par TU. Validation PIXELS vs ffmpeg sur flux SANS déblocage/
 *          SAO (les filtres en boucle = briques suivantes).
 *
 *          Dérivations de contexte et ordre des opérations alignés sur la référence
 *          ffmpeg (libavcodec/hevc/{cabac,dsp_template,pred_template}.c, validée
 *          bit-exacte) ; tables de scan GÉNÉRÉES par le procédé normatif §6.5.3
 *          (vérifié identique aux tables ffmpeg par script).
 *
 *          Restrictions (refus propre, briques suivantes) : slices P/B, tuiles, PCM,
 *          4:2:2/4:4:4, scaling lists.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMedia/Codecs/Video/HEVC/NkHevcDecoder.h"
#include "NKMedia/Codecs/Video/HEVC/NkHevcCabac.h"
#include "NKPlatform/NkCPUFeatures.h"
#include "NKCore/NkAtomic.h"
#include "NKThreading/NkThreadPool.h"

namespace nkentseu {
	namespace media {

		namespace {

			int32 Min32(int32 a, int32 b) {
				return a < b ? a : b;
			}

			int32 Max32(int32 a, int32 b) {
				return a > b ? a : b;
			}

			int32 Clip3i(int32 lo, int32 hi, int32 v) {
				return v < lo ? lo : (v > hi ? hi : v);
			}

			int32 ClipInt16(int32 v) {
				return Clip3i(-32768, 32767, v);
			}

			int32 Abs32(int32 v) {
				return v < 0 ? -v : v;
			}

			// ---- Filtres d'interpolation MC (§8.5.4.2.2, Tableaux 8-12/8-13) -------
			// Luma : 1/4-pel (4 positions), 8 taps. Chroma 4:2:0 : 1/8-pel (8 positions,
			// même valeur en x/y — hshift=vshift=1 -> pas de mise à l'échelle
			// supplémentaire, cf. dérivation ff_hevc_hevcdec.c chroma_mc_uni), 4 taps.
			const int8 kHevcQpelFilters[4][8] = {
				{0, 0, 0, 64, 0, 0, 0, 0},
				{-1, 4, -10, 58, 17, -5, 1, 0},
				{-1, 4, -11, 40, 40, -11, 4, -1},
				{0, 1, -5, 17, 58, -10, 4, -1},
			};
			const int8 kHevcEpelFilters[8][4] = {
				{0, 64, 0, 0},	  {-2, 58, 10, -2}, {-4, 54, 16, -2}, {-6, 46, 28, -4},
				{-4, 36, 36, -4}, {-4, 28, 46, -6}, {-2, 16, 54, -4}, {-2, 10, 58, -2},
			};

			// =====================================================================
			// SIMD SSE2 (x86/x86-64 uniquement, repli scalaire ailleurs — ARM/etc.)
			// pour la SOMMATION des filtres separables MC (§8.5.4.2, qpel luma 8 taps
			// / epel chroma 4 taps). Utilise UNIQUEMENT sur la fenetre INTERIEURE
			// (deja garantie dans les bornes du plan par l'appelant, cf. `interior`
			// dans ComputeInterp/ApplyMotionCompensation) — le bord (clamp) reste
			// scalaire (volume negligeable). BIT-EXACT : l'addition entiere est
			// associative/commutative sans arrondi -> accumuler les `taps` termes
			// dans un ordre different (vectorise par colonne plutot que somme par
			// pixel) produit un int32 IDENTIQUE au calcul scalaire `sum += ...`, tant
			// qu'aucun depassement ne se produit (memes bornes que le scalaire,
			// §8.5.4.2 : la somme tient largement dans int32 jusqu'a 14 bits + bit
			// depth). Le >> final reste une division entiere arithmetique (signee),
			// reproduite via un decalage arithmetique SIMD (`_mm_srai_epi32`) ou,
			// pour le repli scalaire, `>>` standard (deja arithmetique sur int32).
			// =====================================================================
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#define NK_HEVC_MC_SIMD_X86 1
#endif
#ifdef NK_HEVC_MC_SIMD_X86
#include <emmintrin.h>
#include <immintrin.h>
#if defined(__clang__) || defined(__GNUC__)
#define NK_HEVC_MC_AVX2_TARGET __attribute__((target("avx2")))
#endif
#endif

			enum { kMcMaxDim = 64 }; // PU luma max 64x64 ; chroma max 32x32 (sous-ensemble).

#ifdef NK_HEVC_MC_SIMD_X86
			// Détection AVX2 en cache (1 seul CPUID, cf. NKPlatform/NkCPUFeatures) — SSE2
			// est TOUJOURS disponible sur x86-64 (ABI de base), donc jamais testé ici ;
			// seul AVX2 (optionnel) déclenche un dispatch runtime.
			inline bool McHasAvx2() {
				static const bool has = nkentseu::platform::NkHasAVX2();
				return has;
			}

			// acc[i] += coeff * rowPtr[i] pour i=0..w-1 (rowPtr = échantillons source
			// nk_uint16 CONTIGUS, coeff = tap filtre int8 signé). Widen 16→32 EXACT
			// (aucune perte, aucun arrondi) via l'astuce standard SSE2 mullo/mulhi :
			// low16=mullo(a,b), high16=mulhi(a,b) signé -> (low16 | high16<<16) = le
			// vrai produit 32 bits signé, reconstruit par unpacklo/unpackhi. Valide
			// car les échantillons HEVC (<= 14 bits, ici <=12) et les coeffs (<=64 en
			// valeur absolue) sont very largement dans la plage int16 utilisée comme
			// opérande — aucun repliement (wrap) possible sur l'un ou l'autre facteur.
			inline void SimdMacRowU16Sse2(const nk_uint16 *rowPtr, int32 w, int32 coeff, int32 *acc) {
				const __m128i b = _mm_set1_epi16((int16)coeff);
				int32 i = 0;
				for (; i + 8 <= w; i += 8) {
					const __m128i a = _mm_loadu_si128((const __m128i *)(rowPtr + i));
					const __m128i lo16 = _mm_mullo_epi16(a, b);
					const __m128i hi16 = _mm_mulhi_epi16(a, b);
					const __m128i prodLo = _mm_unpacklo_epi16(lo16, hi16);
					const __m128i prodHi = _mm_unpackhi_epi16(lo16, hi16);
					__m128i accLo = _mm_loadu_si128((const __m128i *)(acc + i));
					__m128i accHi = _mm_loadu_si128((const __m128i *)(acc + i + 4));
					accLo = _mm_add_epi32(accLo, prodLo);
					accHi = _mm_add_epi32(accHi, prodHi);
					_mm_storeu_si128((__m128i *)(acc + i), accLo);
					_mm_storeu_si128((__m128i *)(acc + i + 4), accHi);
				}
				for (; i < w; ++i)
					acc[i] += coeff * (int32)rowPtr[i];
			}

			// Variante source int32 DÉJÀ élargie (passe verticale de la diagonale H+V,
			// lit le tampon intermédiaire `tmp`). Multiplie 32×32→32 signé (bits bas —
			// exact car la vraie somme tient dans int32, §8.5.4.2) via l'émulation SSE2
			// standard pré-SSE4.1 de `_mm_mullo_epi32` (mul_epu32 + shuffle/unpack ;
			// les bits bas d'un produit 32×32 mod 2^32 sont identiques en non-signé et
			// en complément à deux, donc correcte même pour des opérandes négatifs).
			inline void SimdMacRowI32Sse2(const int32 *rowPtr, int32 w, int32 coeff, int32 *acc) {
				const __m128i b = _mm_set1_epi32(coeff);
				int32 i = 0;
				for (; i + 4 <= w; i += 4) {
					const __m128i a = _mm_loadu_si128((const __m128i *)(rowPtr + i));
					const __m128i evens = _mm_mul_epu32(a, b);
					const __m128i odds = _mm_mul_epu32(_mm_srli_si128(a, 4), _mm_srli_si128(b, 4));
					const __m128i prod = _mm_unpacklo_epi32(_mm_shuffle_epi32(evens, _MM_SHUFFLE(0, 0, 2, 0)),
															_mm_shuffle_epi32(odds, _MM_SHUFFLE(0, 0, 2, 0)));
					__m128i accV = _mm_loadu_si128((const __m128i *)(acc + i));
					accV = _mm_add_epi32(accV, prod);
					_mm_storeu_si128((__m128i *)(acc + i), accV);
				}
				for (; i < w; ++i)
					acc[i] += coeff * rowPtr[i];
			}

#ifdef NK_HEVC_MC_AVX2_TARGET
			// Variantes AVX2 (16/8 voies) — même algorithme, largeur double. Utilisées
			// UNIQUEMENT si `McHasAvx2()` ET w multiple de la largeur vectorielle (les
			// dimensions HEVC sont des puissances de 2 >= 4, donc w>=16 => w%16==0, et
			// w>=8 => w%8==0 : jamais de reste partiel à gérer dans ce chemin). Widen
			// 16->32 EXACT via VPMOVZXWD (extension non signée native, pas d'astuce
			// requise) ; multiplie 32x32->32 EXACT via VPMULLD (natif AVX2, pas
			// d'émulation) — mêmes valeurs entières que le scalaire/SSE2.
			NK_HEVC_MC_AVX2_TARGET
			inline void SimdMacRowU16Avx2(const nk_uint16 *rowPtr, int32 w, int32 coeff, int32 *acc) {
				const __m256i cvec = _mm256_set1_epi32(coeff);
				int32 i = 0;
				for (; i + 16 <= w; i += 16) {
					const __m256i a = _mm256_loadu_si256((const __m256i *)(rowPtr + i));
					const __m256i aLo = _mm256_cvtepu16_epi32(_mm256_castsi256_si128(a));
					const __m256i aHi = _mm256_cvtepu16_epi32(_mm256_extracti128_si256(a, 1));
					const __m256i prodLo = _mm256_mullo_epi32(aLo, cvec);
					const __m256i prodHi = _mm256_mullo_epi32(aHi, cvec);
					__m256i accLo = _mm256_loadu_si256((const __m256i *)(acc + i));
					__m256i accHi = _mm256_loadu_si256((const __m256i *)(acc + i + 8));
					accLo = _mm256_add_epi32(accLo, prodLo);
					accHi = _mm256_add_epi32(accHi, prodHi);
					_mm256_storeu_si256((__m256i *)(acc + i), accLo);
					_mm256_storeu_si256((__m256i *)(acc + i + 8), accHi);
				}
				for (; i < w; ++i)
					acc[i] += coeff * (int32)rowPtr[i];
			}

			NK_HEVC_MC_AVX2_TARGET
			inline void SimdMacRowI32Avx2(const int32 *rowPtr, int32 w, int32 coeff, int32 *acc) {
				const __m256i cvec = _mm256_set1_epi32(coeff);
				int32 i = 0;
				for (; i + 8 <= w; i += 8) {
					const __m256i a = _mm256_loadu_si256((const __m256i *)(rowPtr + i));
					const __m256i prod = _mm256_mullo_epi32(a, cvec);
					__m256i accV = _mm256_loadu_si256((const __m256i *)(acc + i));
					accV = _mm256_add_epi32(accV, prod);
					_mm256_storeu_si256((__m256i *)(acc + i), accV);
				}
				for (; i < w; ++i)
					acc[i] += coeff * rowPtr[i];
			}
#endif // NK_HEVC_MC_AVX2_TARGET

			// Dispatch runtime : AVX2 (si dispo + largeur suffisante) -> SSE2 (toujours
			// dispo x86-64) -> reste scalaire géré par les variantes SSE2 elles-mêmes.
			inline void SimdMacRowU16(const nk_uint16 *rowPtr, int32 w, int32 coeff, int32 *acc) {
#ifdef NK_HEVC_MC_AVX2_TARGET
				if (w >= 16 && McHasAvx2()) {
					SimdMacRowU16Avx2(rowPtr, w, coeff, acc);
					return;
				}
#endif
				SimdMacRowU16Sse2(rowPtr, w, coeff, acc);
			}

			inline void SimdMacRowI32(const int32 *rowPtr, int32 w, int32 coeff, int32 *acc) {
#ifdef NK_HEVC_MC_AVX2_TARGET
				if (w >= 8 && McHasAvx2()) {
					SimdMacRowI32Avx2(rowPtr, w, coeff, acc);
					return;
				}
#endif
				SimdMacRowI32Sse2(rowPtr, w, coeff, acc);
			}
#else
			inline void SimdMacRowU16(const nk_uint16 *rowPtr, int32 w, int32 coeff, int32 *acc) {
				for (int32 i = 0; i < w; ++i)
					acc[i] += coeff * (int32)rowPtr[i];
			}

			inline void SimdMacRowI32(const int32 *rowPtr, int32 w, int32 coeff, int32 *acc) {
				for (int32 i = 0; i < w; ++i)
					acc[i] += coeff * rowPtr[i];
			}
#endif

			// =====================================================================
			// MULTITHREAD (SAO / déblocage / WPP) — décodage DÉTERMINISTE.
			// Contrat ABSOLU : le multithread ne change AUCUN pixel et le résultat
			// est identique quel que soit le nombre de threads/l'ordonnancement —
			// chaque tâche opère sur des données DISJOINTES (ou gâtées par une
			// porte de progression explicite, cf. WPP), jamais de réduction dont
			// l'ordre importerait. Pool DÉDIÉ au décodage HEVC (un Join du pool
			// global attendrait des tâches sans rapport).
			// =====================================================================
			int32 gHevcThreadCount = 0; // 0 = auto (cœurs logiques) ; 1 = séquentiel

			threading::NkThreadPool &HevcPool() {
				static threading::NkThreadPool pool(0u); // 0 = auto-détection cœurs
				return pool;
			}

			inline void HevcCpuRelax() {
#ifdef NK_HEVC_MC_SIMD_X86
				_mm_pause();
#endif
			}

			// Nombre TOTAL de threads à utiliser (thread appelant inclus).
			int32 HevcResolvedThreads() {
				const int32 workers = (int32)HevcPool().GetNumWorkers();
				int32 n = gHevcThreadCount;
				if (n <= 0)
					n = workers; // auto = cœurs logiques
				if (n < 1)
					n = 1;
				return Min32(n, workers + 1); // helpers du pool + thread appelant
			}

			// Exécute fn(0..count-1) sur au plus `threadsTotal` threads (l'appelant
			// participe). ⚠ DÉTERMINISME : fn(i) doit produire un résultat
			// indépendant de l'ordre d'exécution des indices (tâches disjointes) —
			// c'est le contrat de toutes les utilisations ici. Les helpers capturent
			// la pile de cet appel PAR RÉFÉRENCE : on attend leur SORTIE (`exited`),
			// pas seulement la fin des items, avant de quitter la fonction.
			template <typename F> void HevcParallelRun(int32 count, int32 threadsTotal, F &&fn) {
				if (count <= 0)
					return;
				const int32 helpers = Min32(threadsTotal, count) - 1;
				if (helpers <= 0) {
					for (int32 i = 0; i < count; ++i)
						fn(i);
					return;
				}
				NkAtomic<int32> next(0);
				NkAtomic<int32> done(0);
				NkAtomic<int32> exited(0);
				auto work = [&]() {
					for (;;) {
						const int32 i = next.FetchAdd(1);
						if (i >= count)
							break;
						fn(i);
						done.FetchAdd(1);
					}
				};
				for (int32 h = 0; h < helpers; ++h) {
					HevcPool().Enqueue([&work, &exited]() {
						work();
						exited.FetchAdd(1);
					});
				}
				work();
				while (done.Load() < count || exited.Load() < helpers)
					HevcCpuRelax();
			}

			// Filtre horizontal SEUL (yFrac==0, xFrac!=0), fenêtre INTÉRIEURE (aucun
			// clamp — accès direct garanti dans les bornes par l'appelant). Écrit dans
			// `sums[j*w+i]` la valeur `(Σ_k filt[k]*S(xBase+i+k-ctr, yBase+j)) >>
			// shift1`, identique bit-exact à la boucle scalaire correspondante.
			void McFilterHInterior(const nk_uint16 *srcBase, int32 srcStride, int32 xBase, int32 yBase, int32 w,
								   int32 h, const int8 *filt, int32 taps, int32 ctr, int32 shift1, int32 *sums) {
				int32 acc[kMcMaxDim];
				for (int32 j = 0; j < h; ++j) {
					for (int32 i = 0; i < w; ++i)
						acc[i] = 0;
					const nk_uint16 *row = srcBase + (usize)(yBase + j) * srcStride + (xBase - ctr);
					for (int32 k = 0; k < taps; ++k)
						SimdMacRowU16(row + k, w, filt[k], acc);
					for (int32 i = 0; i < w; ++i)
						sums[j * w + i] = acc[i] >> shift1;
				}
			}

			// Filtre vertical SEUL (xFrac==0, yFrac!=0), fenêtre INTÉRIEURE. Écrit
			// `sums[j*w+i] = (Σ_k filt[k]*S(xBase+i, yBase+j+k-ctr)) >> shift1`.
			void McFilterVInterior(const nk_uint16 *srcBase, int32 srcStride, int32 xBase, int32 yBase, int32 w,
								   int32 h, const int8 *filt, int32 taps, int32 ctr, int32 shift1, int32 *sums) {
				int32 acc[kMcMaxDim];
				for (int32 j = 0; j < h; ++j) {
					for (int32 i = 0; i < w; ++i)
						acc[i] = 0;
					for (int32 k = 0; k < taps; ++k) {
						const nk_uint16 *row = srcBase + (usize)(yBase + j + k - ctr) * srcStride + xBase;
						SimdMacRowU16(row, w, filt[k], acc);
					}
					for (int32 i = 0; i < w; ++i)
						sums[j * w + i] = acc[i] >> shift1;
				}
			}

			// Diagonal (xFrac!=0 ET yFrac!=0), fenêtre INTÉRIEURE — deux passes
			// (§8.5.4.2) : horizontale -> tampon intermédiaire (déjà >>shift1), puis
			// verticale sur ce tampon -> `sums` (>>6 fixe, indépendant du bit depth,
			// identique au scalaire). Tampon local dimensionné au pire cas luma
			// (kMcMaxDim+7)×kMcMaxDim, réutilisé (sous-dimensionné) pour la chroma.
			void McFilterHVInterior(const nk_uint16 *srcBase, int32 srcStride, int32 xBase, int32 yBase, int32 w,
									int32 h, const int8 *hf, const int8 *vf, int32 taps, int32 ctr, int32 shift1,
									int32 *sums) {
				int32 tmpBuf[(kMcMaxDim + 7) * kMcMaxDim];
				int32 acc[kMcMaxDim];
				const int32 rows = h + taps - 1;
				for (int32 j = 0; j < rows; ++j) {
					for (int32 i = 0; i < w; ++i)
						acc[i] = 0;
					const nk_uint16 *row = srcBase + (usize)(yBase + j - ctr) * srcStride + (xBase - ctr);
					for (int32 k = 0; k < taps; ++k)
						SimdMacRowU16(row + k, w, hf[k], acc);
					for (int32 i = 0; i < w; ++i)
						tmpBuf[j * w + i] = acc[i] >> shift1;
				}
				for (int32 j = 0; j < h; ++j) {
					for (int32 i = 0; i < w; ++i)
						acc[i] = 0;
					for (int32 k = 0; k < taps; ++k)
						SimdMacRowI32(tmpBuf + (usize)(j + k) * w, w, vf[k], acc);
					for (int32 i = 0; i < w; ++i)
						sums[j * w + i] = acc[i] >> 6;
				}
			}

			// Ordre de génération des candidats de fusion bi combinés (§8.5.3.2.4,
			// ffmpeg mvs.c l0_l1_cand_idx) — [comb_idx] -> {idx candidat L0, idx candidat L1}.
			const uint8 kHevcL0L1CandIdx[12][2] = {
				{0, 1}, {1, 0}, {0, 2}, {2, 0}, {1, 2}, {2, 1}, {0, 3}, {3, 0}, {1, 3}, {3, 1}, {2, 3}, {3, 2},
			};

			// ---- Tables de scan (générées, procédé normatif §6.5.3) ----------------
			struct NkScanTables {
					uint8 diag4x4X[16], diag4x4Y[16];
					uint8 diag4x4Inv[4][4];
					uint8 diag2x2X[4], diag2x2Y[4];
					uint8 diag2x2Inv[2][2];
					uint8 diag8x8X[64], diag8x8Y[64];
					uint8 diag8x8Inv[8][8];
					uint8 rasterX[16], rasterY[16]; // scan horizontal 4x4 (raster)
					uint8 horiz2x2X[4], horiz2x2Y[4];
			};

			void BuildDiag(int32 n, uint8 *sx, uint8 *sy, uint8 *inv /*n*n, [y][x]*/) {
				int32 i = 0, x = 0, y = 0;
				while (true) {
					while (y >= 0) {
						if (x < n && y < n) {
							sx[i] = (uint8)x;
							sy[i] = (uint8)y;
							inv[y * n + x] = (uint8)i;
							++i;
						}
						--y;
						++x;
					}
					y = x;
					x = 0;
					if (i >= n * n)
						break;
				}
			}

			const NkScanTables &Scans() {
				static NkScanTables t;
				static bool built = false;
				if (!built) {
					BuildDiag(4, t.diag4x4X, t.diag4x4Y, &t.diag4x4Inv[0][0]);
					BuildDiag(2, t.diag2x2X, t.diag2x2Y, &t.diag2x2Inv[0][0]);
					BuildDiag(8, t.diag8x8X, t.diag8x8Y, &t.diag8x8Inv[0][0]);
					for (int32 i = 0; i < 16; ++i) {
						t.rasterX[i] = (uint8)(i & 3);
						t.rasterY[i] = (uint8)(i >> 2);
					}
					t.horiz2x2X[0] = 0;
					t.horiz2x2X[1] = 1;
					t.horiz2x2X[2] = 0;
					t.horiz2x2X[3] = 1;
					t.horiz2x2Y[0] = 0;
					t.horiz2x2Y[1] = 0;
					t.horiz2x2Y[2] = 1;
					t.horiz2x2Y[3] = 1;
					built = true;
				}
				return t;
			}

			// Index composé du scan horizontal sur 8x8 (sous-bloc raster puis intérieur
			// raster) — sert à num_coeff pour les scans horizontal/vertical (trafo 4 et 8).
			int32 HorizComposedIdx(int32 y, int32 x) {
				return (((y >> 2) * 2 + (x >> 2)) << 4) + (y & 3) * 4 + (x & 3);
			}

			// Carte de contexte sig_coeff_flag (§9.3.4.2.5, composée avec le scan —
			// disposition identique à la référence ffmpeg). [scanIdx][5*16].
			const uint8 kSigCtxIdxMap[3][5 * 16] = {
				{
					// SCAN_DIAG
					0, 2, 1, 6, 3, 4, 7, 6, 4, 5, 7, 8, 5, 8, 8, 8, // log2TrafoSize == 2
					1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // prevCsbf == 0
					2, 1, 2, 0, 1, 2, 0, 0, 1, 2, 0, 0, 1, 0, 0, 0, // prevCsbf == 1
					2, 2, 1, 2, 1, 0, 2, 1, 0, 0, 1, 0, 0, 0, 0, 0, // prevCsbf == 2
					2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, // prevCsbf == 3
				},
				{
					// SCAN_HORIZ
					0, 1, 4, 5, 2, 3, 4, 5, 6, 6, 8, 8, 7, 7, 8, 8, 1, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0,
					0, 0, 0, 0, 0, 2, 2, 2, 2, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0, 2, 1,
					0, 0, 2, 1, 0, 0, 2, 1, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
				},
				{
					// SCAN_VERT
					0, 2, 6, 7, 1, 3, 6, 7, 4, 4, 8, 8, 5, 5, 8, 8, 1, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0,
					0, 0, 0, 0, 0, 2, 1, 0, 0, 2, 1, 0, 0, 2, 1, 0, 0, 2, 1, 0, 0, 2, 2, 2, 2, 1, 1,
					1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
				},
			};

			enum { kScanDiag = 0, kScanHoriz = 1, kScanVert = 2 };

			// part_mode (Table 7-10) — valeurs locales, ordre sans importance (pas de
			// table indexée dessus, juste des comparaisons).
			enum {
				kPart2Nx2N = 0,
				kPart2NxN,
				kPartNx2N,
				kPartNxN,
				kPart2NxnU,
				kPart2NxnD,
				kPartnLx2N,
				kPartnRx2N,
			};

			// ---- Transformées inverses (§8.6.4) -----------------------------------
			// Matrice DCT entière 32×32 normative (lignes = bases ; les tailles 4/8/16
			// sous-échantillonnent les lignes k*(32/N), N premières colonnes). Valeurs
			// identiques à la référence ffmpeg (libavcodec/hevc/dsp.c).
			const int8 kDct32[32][32] = {
				{64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,
				 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64},
				{90, 90,  88,  85,	82,	 78,  73,  67,	61,	 54,  46,  38,	31,	 22,  13,  4,
				 -4, -13, -22, -31, -38, -46, -54, -61, -67, -73, -78, -82, -85, -88, -90, -90},
				{90,  87,  80,	70,	 57,  43,  25,	9,	-9, -25, -43, -57, -70, -80, -87, -90,
				 -90, -87, -80, -70, -57, -43, -25, -9, 9,	25,	 43,  57,  70,	80,	 87,  90},
				{90, 82, 67, 46, 22, -4, -31, -54, -73, -85, -90, -88, -78, -61, -38, -13,
				 13, 38, 61, 78, 88, 90, 85,  73,  54,	31,	 4,	  -22, -46, -67, -82, -90},
				{89, 75, 50, 18, -18, -50, -75, -89, -89, -75, -50, -18, 18, 50, 75, 89,
				 89, 75, 50, 18, -18, -50, -75, -89, -89, -75, -50, -18, 18, 50, 75, 89},
				{88,  67,  31,	-13, -54, -82, -90, -78, -46, -4, 38, 73, 90, 85,  61,	22,
				 -22, -61, -85, -90, -73, -38, 4,	46,	 78,  90, 82, 54, 13, -31, -67, -88},
				{87,  57,  9,  -43, -80, -90, -70, -25, 25,	 70,  90,  80,	43,	 -9, -57, -87,
				 -87, -57, -9, 43,	80,	 90,  70,  25,	-25, -70, -90, -80, -43, 9,	 57,  87},
				{85, 46, -13, -67, -90, -73, -22, 38,  82,	88, 54, -4, -61, -90, -78, -31,
				 31, 78, 90,  61,  4,	-54, -88, -82, -38, 22, 73, 90, 67,	 13,  -46, -85},
				{83, 36, -36, -83, -83, -36, 36, 83, 83, 36, -36, -83, -83, -36, 36, 83,
				 83, 36, -36, -83, -83, -36, 36, 83, 83, 36, -36, -83, -83, -36, 36, 83},
				{82,  22,  -54, -90, -61, 13, 78, 85,  31,	-46, -90, -67, 4,  73, 88,	38,
				 -38, -88, -73, -4,	 67,  90, 46, -31, -85, -78, -13, 61,  90, 54, -22, -82},
				{80,  9,  -70, -87, -25, 57,  90,  43,	-43, -90, -57, 25,	87,	 70,  -9, -80,
				 -80, -9, 70,  87,	25,	 -57, -90, -43, 43,	 90,  57,  -25, -87, -70, 9,  80},
				{78, -4, -82, -73, 13,	85,	 67, -22, -88, -61, 31,	 90,  54, -38, -90, -46,
				 46, 90, 38,  -54, -90, -31, 61, 88,  22,  -67, -85, -13, 73, 82,  4,	-78},
				{75, -18, -89, -50, 50, 89, 18, -75, -75, 18, 89, 50, -50, -89, -18, 75,
				 75, -18, -89, -50, 50, 89, 18, -75, -75, 18, 89, 50, -50, -89, -18, 75},
				{73,  -31, -90, -22, 78, 67,  -38, -90, -13, 82, 61,  -46, -88, -4, 85, 54,
				 -54, -85, 4,	88,	 46, -61, -82, 13,	90,	 38, -67, -78, 22,	90, 31, -73},
				{70,  -43, -87, 9,	90,	 25,  -80, -57, 57,	 80,  -25, -90, -9, 87,	 43,  -70,
				 -70, 43,  87,	-9, -90, -25, 80,  57,	-57, -80, 25,  90,	9,	-87, -43, 70},
				{67, -54, -78, 38,	85, -22, -90, 4,   90, 13, -88, -31, 82,  46, -73, -61,
				 61, 73,  -46, -82, 31, 88,	 -13, -90, -4, 90, 22,	-85, -38, 78, 54,  -67},
				{64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64,
				 64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64},
				{61,  -73, -46, 82, 31,	 -88, -13, 90, -4,	-90, 22, 85,  -38, -78, 54, 67,
				 -67, -54, 78,	38, -85, -22, 90,  4,  -90, 13,	 88, -31, -82, 46,	73, -61},
				{57,  -80, -25, 90,	 -9, -87, 43,  70,	-70, -43, 87,  9,  -90, 25,	 80,  -57,
				 -57, 80,  25,	-90, 9,	 87,  -43, -70, 70,	 43,  -87, -9, 90,	-25, -80, 57},
				{54, -85, -4,  88, -46, -61, 82,  13, -90, 38,	67, -78, -22, 90, -31, -73,
				 73, 31,  -90, 22, 78,	-67, -38, 90, -13, -82, 61, 46,	 -88, 4,  85,  -54},
				{50, -89, 18, 75, -75, -18, 89, -50, -50, 89, -18, -75, 75, 18, -89, 50,
				 50, -89, 18, 75, -75, -18, 89, -50, -50, 89, -18, -75, 75, 18, -89, 50},
				{46,  -90, 38, 54,	-90, 31, 61,  -88, 22, 67,	-85, 13, 73,  -82, 4,  78,
				 -78, -4,  82, -73, -13, 85, -67, -22, 88, -61, -31, 90, -54, -38, 90, -46},
				{43,  -90, 57,	25,	 -87, 70,  9,  -80, 80,	 -9, -70, 87,  -25, -57, 90,  -43,
				 -43, 90,  -57, -25, 87,  -70, -9, 80,	-80, 9,	 70,  -87, 25,	57,	 -90, 43},
				{38, -88, 73,  -4, -67, 90,	 -46, -31, 85, -78, 13,	 61, -90, 54,  22, -82,
				 82, -22, -54, 90, -61, -13, 78,  -85, 31, 46,	-90, 67, 4,	  -73, 88, -38},
				{36, -83, 83, -36, -36, 83, -83, 36, 36, -83, 83, -36, -36, 83, -83, 36,
				 36, -83, 83, -36, -36, 83, -83, 36, 36, -83, 83, -36, -36, 83, -83, 36},
				{31,  -78, 90, -61, 4,	54,	 -88, 82, -38, -22, 73,	 -90, 67, -13, -46, 85,
				 -85, 46,  13, -67, 90, -73, 22,  38, -82, 88,	-54, -4,  61, -90, 78,	-31},
				{25,  -70, 90,	-80, 43,  9,  -57, 87,	-87, 57,  -9, -43, 80,	-90, 70,  -25,
				 -25, 70,  -90, 80,	 -43, -9, 57,  -87, 87,	 -57, 9,  43,  -80, 90,	 -70, 25},
				{22, -61, 85, -90, 73,	-38, -4,  46, -78, 90, -82, 54,	 -13, -31, 67, -88,
				 88, -67, 31, 13,  -54, 82,	 -90, 78, -46, 4,  38,	-73, 90,  -85, 61, -22},
				{18, -50, 75, -89, 89, -75, 50, -18, -18, 50, -75, 89, -89, 75, -50, 18,
				 18, -50, 75, -89, 89, -75, 50, -18, -18, 50, -75, 89, -89, 75, -50, 18},
				{13,  -38, 61,	-78, 88,  -90, 85, -73, 54, -31, 4,	 22,  -46, 67,	-82, 90,
				 -90, 82,  -67, 46,	 -22, -4,  31, -54, 73, -85, 90, -88, 78,  -61, 38,	 -13},
				{9,	 -25, 43,  -57, 70,	 -80, 87,  -90, 90,	 -87, 80,  -70, 57,	 -43, 25,  -9,
				 -9, 25,  -43, 57,	-70, 80,  -87, 90,	-90, 87,  -80, 70,	-57, 43,  -25, 9},
				{4,	 -13, 22, -31, 38, -46, 54, -61, 67, -73, 78, -82, 85, -88, 90, -90,
				 90, -90, 88, -85, 82, -78, 73, -67, 61, -54, 46, -38, 31, -22, 13, -4},
			};

			// Matrice DST-VII 4×4 (luma intra 4×4, §8.6.4.1) — r[i] = Σ_k S[k][i]·c[k]
			// (ligne k = contributions du coefficient k ; vérifiée contre les papillons
			// TR_4x4_LUMA de la référence ffmpeg : r0 = 29c0+74c1+84c2+55c3, etc.).
			const int8 kDst4[4][4] = {
				{29, 55, 74, 84},
				{74, 74, 0, -74},
				{84, -29, -74, 55},
				{55, -84, 74, -29},
			};

			const uint8 kLevelScale[6] = {40, 45, 51, 57, 64, 72};
			// Table 8-10 : mapping qPi -> QpC pour 4:2:0 (plage 30..43).
			const uint8 kQpC[14] = {29, 30, 31, 32, 33, 33, 34, 34, 35, 35, 36, 36, 37, 37};

			// Déblocage (§8.7.2) : tables normatives tC (Table 8-12, idx 0..53) et
			// β (idx 0..51) — identiques à la référence ffmpeg.
			const uint8 kTcTable[54] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  0,  0,  0,  0,  0,  0,  0,  0,
										1, 1, 1, 1, 1, 1, 1, 1, 1, 2,  2,  2,  2,  3,  3,  3,  3,  4,
										4, 4, 5, 5, 6, 6, 7, 8, 9, 10, 11, 13, 14, 16, 18, 20, 22, 24};
			const uint8 kBetaTable[52] = {0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  6,  7,
										  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 20, 22, 24, 26, 28, 30, 32,
										  34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60, 62, 64};

			// Paramètres SAO d'UN CTB (résolus après merge left/up). type : 0=aucun,
			// 1=bande, 2=contour. Offsets SIGNÉS finaux (bande : signe explicite ;
			// contour : catégories 1-2 positives, 3-4 négatives, §7.3.8.3).
			struct NkSaoCtb {
					uint8 type[3] = {0, 0, 0};
					int16 offset[3][4] = {{0}, {0}, {0}};
					uint8 bandPos[3] = {0, 0, 0};
					uint8 eoClass[3] = {0, 0, 0};
			};

			// Transformée inverse générique deux passes (verticale puis horizontale),
			// écrêtage 16 bits entre passes (§8.6.4.2). dst = résidus.
			void InverseTransform(const int32 *coeff, int32 *res, int32 n, int32 bitDepth, bool dst4) {
				int32 tmp[32 * 32];
				const int32 stride32 = 32 / n;
				// Passe 1 (colonnes) : shift 7.
				for (int32 x = 0; x < n; ++x)
					for (int32 i = 0; i < n; ++i) {
						nk_int64 s = 0;
						for (int32 k = 0; k < n; ++k) {
							const int32 t = dst4 ? kDst4[k][i] : kDct32[k * stride32][i];
							s += (nk_int64)t * coeff[k * n + x];
						}
						tmp[i * n + x] = ClipInt16((int32)((s + 64) >> 7));
					}
				// Passe 2 (lignes) : shift 20 - bitDepth.
				const int32 shift2 = 20 - bitDepth;
				const int32 add2 = 1 << (shift2 - 1);
				for (int32 y = 0; y < n; ++y)
					for (int32 i = 0; i < n; ++i) {
						nk_int64 s = 0;
						for (int32 k = 0; k < n; ++k) {
							const int32 t = dst4 ? kDst4[k][i] : kDct32[k * stride32][i];
							s += (nk_int64)t * tmp[y * n + k];
						}
						res[y * n + i] = ClipInt16((int32)((s + add2) >> shift2));
					}
			}

			// ---- État du parseur/décodeur -----------------------------------------
			struct NkCtuParser {
					const NkHevcSps *sps = nullptr;
					const NkHevcPps *pps = nullptr;
					const NkHevcSliceHeader *sh = nullptr;
					NkCabacEngine eng;
					NkHevcCabacState st;
					NkHevcCabacState wppSaved; // état après le 2e CTB de la rangée courante
					bool wppSavedValid = false;

					// Géométrie.
					int32 ctbLog2 = 6, minCbLog2 = 3, minTbLog2 = 2, maxTbLog2 = 5;
					int32 picW = 0, picH = 0;
					int32 picWidthInCtbs = 0, picHeightInCtbs = 0;
					int32 minCbWidth = 0, minCbHeight = 0;
					int32 minPuWidth = 0, minPuHeight = 0; // grille 4x4
					int32 maxTrafoDepthIntra = 0;
					int32 log2MinCuQpDeltaSize = 6;

					// Voisinage (parse). ⚠ Les CARTES partagées (voisinage/reconstruction/
					// filtres) sont des POINTEURS vers un stockage possédé par
					// RunSliceIntra (NkSliceMaps) : en WPP multithread, chaque rangée a SON
					// NkCtuParser (état CABAC/QP/CU privés) mais toutes partagent les mêmes
					// cartes — les accès croisés sont gâtés par la porte de progression.
					uint8 *ctDepth = nullptr;	   // par min-CB
					uint8 *intraModeY = nullptr;   // par bloc 4x4
					uint8 *skipFlagMap = nullptr;  // par min-CB (P/B, brique 8)
					bool isCuQpDeltaCoded = false; // par groupe de quantification

					// CU courant.
					bool cuTransquantBypass = false;
					bool intraSplit = false; // part NxN
					bool cuIsIntra = true;	 // faux = CU inter (brique 8, parse structurel seul)
					int32 curIntraModeY[4] = {1, 1, 1, 1};
					int32 curIntraModeC = 1;
					int32 curCuX = 0, curCuY = 0, curCuLog2 = 3;
					int32 curPartMode = 0; // kPart2Nx2N — nécessaire au split forcé inter (§7.4.9.8)
					int32 maxTrafoDepthInter = 0;

					// ---- Inter P (briques 10-12) — multi-référence L0 + candidat temporel
					// (§8.5.3.2.8/9, brique 12 : champ de MV persistant via NkHevcFrame).
					const NkHevcFrame *const *refsL0 = nullptr; // .poc DOIT être renseigné par l'appelant
					int32 numRefsL0 = 0;
					const NkHevcFrame *const *refsL1 = nullptr; // RefPicList1 (slices B) — nullptr en P
					int32 numRefsL1 = 0;
					int16 *mvL0x = nullptr, *mvL0y = nullptr; // MV L0 par bloc 4x4 (grille minPuWidth x minPuHeight)
					int16 *mvL1x = nullptr, *mvL1y = nullptr; // MV L1 par bloc 4x4 (bi-prédiction)
					int8 *refIdxL0 = nullptr;				  // index dans refsL0, par bloc 4x4
					int8 *refIdxL1 = nullptr;				  // index dans refsL1, par bloc 4x4
					uint8 *predFlag = nullptr;				  // bit0=L0, bit1=L1 par bloc 4x4 (0=intra)
					uint8 *mvValid = nullptr;				  // 1 si le bloc 4x4 est INTER (predFlag != 0)

					// ---- Reconstruction (brique 6) — active si frame != nullptr ------
					NkHevcFrame *frame = nullptr;
					int32 bitDepth = 8, maxVal = 255;
					int32 qpBdOffsetY = 0, qpBdOffsetC = 0;
					uint8 *lumaRecon = nullptr;	  // TU luma reconstruits (grille 4x4 luma)
					uint8 *chromaRecon = nullptr; // TU chroma reconstruits (grille 4x4 chroma)
					int8 *qpMap = nullptr;		  // QpY par min-CB (voisinage §8.6.1 + déblocage)
					// Filtres en boucle (briques 7/14) : Boundary Strength §8.7.2.4 par
					// segment 4×4 LUMA (0=aucune, 1=résidu/MV, 2=intra) + carte cbf_luma par
					// min-TU 4×4 (dérivation BS inter). Le déblocage CHROMA réutilise ces
					// mêmes cartes luma (filtré uniquement si BS==2, §8.7.2.5.5), comme la
					// référence ffmpeg — pas de cartes chroma distinctes. + paramètres SAO/CTB.
					uint8 *bsVert = nullptr, *bsHoriz = nullptr; // BS de l'arête gauche/haute du 4×4 [y4*w4L + x4]
					uint8 *cbfLuma4 = nullptr;					 // cbf_luma par min-TU 4×4 luma [y4*w4L + x4]
					NkSaoCtb *saoCtb = nullptr;					 // par CTB (rx + ry*picWidthInCtbs)
					int32 w4L = 0;								 // stride grille 4×4 luma (= picW>>2)
					int32 qpYPrev = 26;							 // qPY_PREV (reset slice/rangée WPP)
					int32 lastCuQpY = 26;						 // QpY du dernier CU décodé
					int32 qgQpYPred = 26;						 // qPY_PRED du groupe de quantification courant
					int32 cuQpDeltaVal = 0;						 // delta signé du QG courant
					int32 tsShiftPend = 0;						 // (réservé transform-skip)
					int32 coeffBuf[32 * 32];					 // coefficients du TU courant (signés)

					NkHevcSliceDataStats *stats = nullptr;
					bool okFlag = true; // passe à false sur incohérence/dépassement

					// ---- Tuiles (§6.5.1) : bornes de colonnes/rangées en CTB + carte
					// d'appartenance par CTB. La disponibilité de TOUT voisin spatial
					// (prédiction intra, fusion/AMVP, contextes CABAC, fusion SAO) exige la
					// MÊME tuile (§6.4.1) — indépendamment de loop_filter_across_tiles, qui
					// ne gate que le déblocage/SAO.
					bool tilesOn = false;
					bool lfAcrossTiles = true;
					int32 numTileCols = 1, numTileRows = 1;
					int32 colBd[26] = {0}; // bornes cumulées en CTB (numTileCols+1 valides)
					int32 rowBd[26] = {0};
					const int16 *tileIdMap = nullptr; // id de tuile par CTB (adresse raster)
					int32 curTileId = 0;			  // tuile du CTB en cours de décodage

					int32 TileIdAtLuma(int32 x, int32 y) const {
						if (!tilesOn)
							return 0;
						return (int32)tileIdMap[(usize)((y >> ctbLog2) * picWidthInCtbs + (x >> ctbLog2))];
					}

					bool SameTileLuma(int32 xA, int32 yA, int32 xB, int32 yB) const {
						if (!tilesOn)
							return true;
						return TileIdAtLuma(xA, yA) == TileIdAtLuma(xB, yB);
					}

					// Frontière de tuile en pixels luma (x = début d'une colonne k>0) —
					// consultée par le déblocage quand loop_filter_across_tiles=0.
					bool IsTileColBoundaryLuma(int32 x) const {
						for (int32 k = 1; k < numTileCols; ++k)
							if (x == (colBd[k] << ctbLog2))
								return true;
						return false;
					}

					bool IsTileRowBoundaryLuma(int32 y) const {
						for (int32 k = 1; k < numTileRows; ++k)
							if (y == (rowBd[k] << ctbLog2))
								return true;
						return false;
					}

					// ---- Primitives CABAC --------------------------------------------
					uint32 Bin(int32 ctxIdx) {
						return eng.DecodeDecision(st.ctx[ctxIdx]);
					}

					uint32 Bypass() {
						return eng.DecodeBypass();
					}

					uint32 BypassBits(int32 n) {
						uint32 v = 0;
						for (int32 i = 0; i < n; ++i)
							v = (v << 1) | Bypass();
						return v;
					}

					uint32 Terminate() {
						return eng.DecodeTerminate();
					}

					// ---- sao() (§7.3.8.3) — parse ET stocke les paramètres par CTB -----
					void ParseSao(int32 rx, int32 ry) {
						NkSaoCtb *cur = frame ? &saoCtb[(usize)(ry * picWidthInCtbs + rx)] : nullptr;
						bool mergeLeft = false, mergeUp = false;
						// sao_merge_left/up (§7.3.8.3) : présents seulement si le CTB voisin
						// est dans la MÊME tuile (leftCtbInTile / upCtbInTile).
						const bool leftInTile =
							rx > 0 && (!tilesOn || tileIdMap[(usize)(ry * picWidthInCtbs + rx - 1)] ==
													   tileIdMap[(usize)(ry * picWidthInCtbs + rx)]);
						const bool upInTile =
							ry > 0 && (!tilesOn || tileIdMap[(usize)((ry - 1) * picWidthInCtbs + rx)] ==
													   tileIdMap[(usize)(ry * picWidthInCtbs + rx)]);
						if (leftInTile)
							mergeLeft = Bin(NK_HevcCtxIdx_Sao_Merge_Flag) != 0;
						if (!mergeLeft && upInTile)
							mergeUp = Bin(NK_HevcCtxIdx_Sao_Merge_Flag) != 0;
						if (mergeLeft || mergeUp) {
							if (cur)
								*cur = mergeLeft ? saoCtb[(usize)(ry * picWidthInCtbs + rx - 1)]
												 : saoCtb[(usize)((ry - 1) * picWidthInCtbs + rx)];
							return;
						}
						int32 typeChroma = 0, eoChroma = 0;
						for (int32 cIdx = 0; cIdx < 3; ++cIdx) {
							const bool present = (cIdx == 0) ? sh->saoLuma : sh->saoChroma;
							if (!present)
								continue;
							int32 type;
							if (cIdx == 0 || cIdx == 1) {
								if (Bin(NK_HevcCtxIdx_Sao_Type_Idx) == 0)
									type = 0;
								else
									type = Bypass() ? 2 : 1; // 1 = bande, 2 = contour
								if (cIdx == 1)
									typeChroma = type;
							} else {
								type = typeChroma; // cIdx 2 hérite de cIdx 1
							}
							if (cur)
								cur->type[cIdx] = (uint8)type;
							if (type == 0)
								continue;
							const int32 cMax = (1 << (Min32(sps->bitDepthLuma, 10) - 5)) - 1;
							int32 offsetAbs[4];
							for (int32 i = 0; i < 4; ++i) {
								int32 v = 0;
								while (v < cMax && Bypass())
									++v;
								offsetAbs[i] = v;
							}
							if (type == 1) { // bande : signes explicites + position
								for (int32 i = 0; i < 4; ++i) {
									int32 v = offsetAbs[i];
									if (v != 0 && Bypass())
										v = -v; // sao_offset_sign
									if (cur)
										cur->offset[cIdx][i] = (int16)v;
								}
								const int32 pos = (int32)BypassBits(5); // sao_band_position
								if (cur)
									cur->bandPos[cIdx] = (uint8)pos;
							} else { // contour : signes implicites (cat 1-2 : +, cat 3-4 : −)
								if (cur) {
									cur->offset[cIdx][0] = (int16)offsetAbs[0];
									cur->offset[cIdx][1] = (int16)offsetAbs[1];
									cur->offset[cIdx][2] = (int16)(-offsetAbs[2]);
									cur->offset[cIdx][3] = (int16)(-offsetAbs[3]);
								}
								if (cIdx == 0) {
									const int32 eo = (int32)BypassBits(2); // sao_eo_class_luma
									if (cur)
										cur->eoClass[0] = (uint8)eo;
								}
								if (cIdx == 1) {
									eoChroma = (int32)BypassBits(2); // sao_eo_class_chroma
									if (cur)
										cur->eoClass[1] = (uint8)eoChroma;
								}
								if (cIdx == 2 && cur)
									cur->eoClass[2] = (uint8)eoChroma; // hérite
							}
						}
					}

					// ---- Modes intra (§8.4.2) -----------------------------------------
					int32 GetStoredMode(int32 x, int32 y) const {
						return intraModeY[(usize)((y >> 2) * minPuWidth + (x >> 2))];
					}

					void StoreModes(int32 x, int32 y, int32 size, int32 mode) {
						for (int32 j = 0; j < size; j += 4)
							for (int32 i = 0; i < size; i += 4) {
								const int32 px = (x + i) >> 2, py = (y + j) >> 2;
								if (px < minPuWidth && py < minPuHeight)
									intraModeY[(usize)(py * minPuWidth + px)] = (uint8)mode;
							}
					}

					int32 DeriveIntraMode(int32 xPb, int32 yPb, bool prevFlag, int32 mpmIdx, int32 rem) {
						// candA (gauche) / candB (dessus) — DC si indisponible ; le voisin du
						// dessus hors de la rangée de CTB courante est remplacé par DC (§8.4.2).
						int32 candA = 1, candB = 1;
						if (xPb > 0 && SameTileLuma(xPb, yPb, xPb - 1, yPb))
							candA = GetStoredMode(xPb - 1, yPb);
						const int32 ctbTop = (yPb >> ctbLog2) << ctbLog2;
						if (yPb > 0 && (yPb - 1) >= ctbTop)
							candB = GetStoredMode(xPb, yPb - 1);
						int32 mpm[3];
						if (candA == candB) {
							if (candA < 2) {
								mpm[0] = 0;
								mpm[1] = 1;
								mpm[2] = 26;
							} else {
								mpm[0] = candA;
								mpm[1] = 2 + ((candA + 29) % 32);
								mpm[2] = 2 + ((candA - 2 + 1) % 32);
							}
						} else {
							mpm[0] = candA;
							mpm[1] = candB;
							if (candA != 0 && candB != 0)
								mpm[2] = 0;
							else
								mpm[2] = (candA + candB) < 2 ? 26 : 1;
						}
						if (prevFlag)
							return mpm[mpmIdx];
						// tri croissant des 3 MPM puis réinsertion du reste.
						if (mpm[0] > mpm[1]) {
							const int32 t = mpm[0];
							mpm[0] = mpm[1];
							mpm[1] = t;
						}
						if (mpm[0] > mpm[2]) {
							const int32 t = mpm[0];
							mpm[0] = mpm[2];
							mpm[2] = t;
						}
						if (mpm[1] > mpm[2]) {
							const int32 t = mpm[1];
							mpm[1] = mpm[2];
							mpm[2] = t;
						}
						int32 mode = rem;
						for (int32 i = 0; i < 3; ++i)
							if (mode >= mpm[i])
								++mode;
						return mode;
					}

					// ---- QP (§8.6.1) --------------------------------------------------
					void StartQuantGroup(int32 xQg, int32 yQg) {
						isCuQpDeltaCoded = false;
						cuQpDeltaVal = 0;
						qpYPrev = lastCuQpY;
						int32 qpA = qpYPrev, qpB = qpYPrev;
						// `qpMap` n'est alloué que si `frame` (reconstruction) : en parse
						// structurel seul (brique 8, P/B), qgQpYPred n'affecte AUCUN bit
						// consommé (seule sa VALEUR servirait à CurrentQpY(), lui-même non
						// lu hors reconstruction) — sans danger de rester à qPY_PREV ici.
						if (frame) {
							// Disponible seulement dans le MÊME CTB (sinon qPY_PREV).
							if (xQg > 0 && ((xQg - 1) >> ctbLog2) == (xQg >> ctbLog2))
								qpA = qpMap[(usize)((yQg >> minCbLog2) * minCbWidth + ((xQg - 1) >> minCbLog2))];
							if (yQg > 0 && ((yQg - 1) >> ctbLog2) == (yQg >> ctbLog2))
								qpB = qpMap[(usize)(((yQg - 1) >> minCbLog2) * minCbWidth + (xQg >> minCbLog2))];
						}
						qgQpYPred = (qpA + qpB + 1) >> 1;
					}

					int32 CurrentQpY() const {
						// §8.6.1 : QpY = ((qPY_PRED + delta + 52 + 2·off) % (52 + off)) − off.
						const int32 m = 52 + qpBdOffsetY;
						return ((qgQpYPred + cuQpDeltaVal + 52 + 2 * qpBdOffsetY) % m) - qpBdOffsetY;
					}

					int32 ChromaQp(int32 qpY, int32 cIdx) const {
						const int32 off = (cIdx == 1) ? (pps->ppsCbQpOffset + sh->sliceCbQpOffset)
													  : (pps->ppsCrQpOffset + sh->sliceCrQpOffset);
						const int32 qPi = Clip3i(-qpBdOffsetC, 57, qpY + off);
						int32 qPc;
						if (qPi < 30)
							qPc = qPi;
						else if (qPi > 43)
							qPc = qPi - 6;
						else
							qPc = kQpC[qPi - 30];
						return qPc + qpBdOffsetC;
					}

#include "NKMedia/Codecs/Video/HEVC/NkHevcCtuIntraFilters.inl" // prédiction intra, reconstruction, PCM, déblocage, SAO

#include "NKMedia/Codecs/Video/HEVC/NkHevcCtuResidual.inl" // residual_coding, transform_tree, part_mode, candidats de fusion

#include "NKMedia/Codecs/Video/HEVC/NkHevcCtuInter.inl" // AMVP, compensation de mouvement, prediction_unit, coding_unit, coding_quadtree
			};

			// Stockage POSSÉDÉ des cartes partagées entre les NkCtuParser (cf. membres
			// pointeurs de NkCtuParser) — vit sur la pile de RunSliceIntra, survit donc
			// à tous les threads de rangée WPP (joints avant le retour).
			struct NkSliceMaps {
					NkVector<uint8> ctDepth, intraModeY, skipFlagMap;
					NkVector<int16> mvL0x, mvL0y, mvL1x, mvL1y;
					NkVector<int8> refIdxL0, refIdxL1;
					NkVector<uint8> predFlag, mvValid;
					NkVector<uint8> lumaRecon, chromaRecon;
					NkVector<int8> qpMap;
					NkVector<uint8> bsVert, bsHoriz, cbfLuma4;
					NkVector<NkSaoCtb> saoCtb;
					NkVector<int16> tileIdMap;
			};

			// Boucle commune slice_segment_data() (parse seul OU parse+reconstruction).
			bool RunSliceIntra(const uint8 *nal, usize size, const NkHevcSps &sps, const NkHevcPps &pps,
							   const NkHevcSliceHeader &sh, NkHevcFrame *frame, const NkHevcFrame *const *refsL0,
							   int32 numRefsL0, const NkHevcFrame *const *refsL1, int32 numRefsL1,
							   NkHevcSliceDataStats &out) {
				out = NkHevcSliceDataStats{};
				if (!nal || size < 4 || !sps.valid || !pps.valid || !sh.valid)
					return false;
				if (sh.dependentSliceSegment || !sh.firstSliceSegmentInPic)
					return false; // slices multiples : brique suivante
				if (sh.sliceType != NK_HevcSliceType_I && frame) {
					// Reconstruction inter P/B : MC + MV spatiaux merge/AMVP (mise à l'échelle
					// réelle) + candidat temporel bi-liste (§8.5.3.2.8/9) + bi-prédiction (B).
					if (sh.sliceType != NK_HevcSliceType_P && sh.sliceType != NK_HevcSliceType_B)
						return false;
					if (!refsL0 || numRefsL0 < sh.numRefIdxL0Active)
						return false;
					if (sh.sliceType == NK_HevcSliceType_B && (!refsL1 || numRefsL1 < sh.numRefIdxL1Active))
						return false;
					// log2_parallel_merge_level > 2 : géré (liste de fusion partagée des CU
					// 8x8 §8.5.3.2.1 + exclusion MER des 5 voisins §8.5.3.2.3) — validé
					// bit-exact sur le flux de conformance JCT-VC PMERGE_B_TI_3.
				}
				// PCM (I_PCM) : chemin ACTIVÉ et validé bit-exact sur les flux de
				// conformance JCT-VC ipcm_A/ipcm_B_NEC_3 (2026-07-28). Seul reste refusé
				// pcm_loop_filter_disabled_flag=1 (il faudrait exclure les échantillons PCM
				// du déblocage/SAO — aucun flux de test ne l'exerce ici).
				if (sps.pcmEnabled && sps.pcmLoopFilterDisabled)
					return false;
				// Tuiles : gérées (balayage tile-scan, réinit CABAC par tuile, disponibilité
				// §6.4.1, filtres gatés par loop_filter_across_tiles) — validé sur TILES_A.
				if (sps.chromaFormatIdc != 1 || sps.separateColourPlane)
					return false;

				// RBSP dé-émulé + positions des octets retirés (pour convertir les entry
				// points, exprimés en octets du flux ÉMULÉ, §7.4.7.1).
				NkVector<uint8> rbsp;
				NkVector<uint32> removed; // indices (domaine émulé, après en-tête NAL 2 octets)
				{
					const uint8 *src = nal + 2;
					const usize n = size - 2;
					for (usize i = 0; i < n; ++i) {
						if (i + 2 < n && src[i] == 0 && src[i + 1] == 0 && src[i + 2] == 3) {
							rbsp.PushBack(0);
							rbsp.PushBack(0);
							removed.PushBack((uint32)(i + 2));
							i += 2;
						} else {
							rbsp.PushBack(src[i]);
						}
					}
				}
				auto deemToEm = [&](usize d) -> usize {
					usize em = d;
					for (uint64 k = 0; k < removed.Size(); ++k)
						if ((usize)removed[k] <= em)
							++em;
						else
							break;
					return em;
				};
				auto emToDeem = [&](usize em) -> usize {
					usize cnt = 0;
					for (uint64 k = 0; k < removed.Size(); ++k)
						if ((usize)removed[k] < em)
							++cnt;
						else
							break;
					return em - cnt;
				};

				// Pré-chauffe les tables de scan (lazy-init NON atomique dans Scans())
				// AVANT tout travail multithread — évite une construction concurrente.
				(void)Scans();

				NkSliceMaps maps;
				NkCtuParser p;
				p.sps = &sps;
				p.pps = &pps;
				p.sh = &sh;
				p.stats = &out;
				p.ctbLog2 = sps.log2MinCbSizeY + sps.log2DiffMaxMinCbSizeY;
				p.minCbLog2 = sps.log2MinCbSizeY;
				p.minTbLog2 = sps.log2MinTbSizeY;
				p.maxTbLog2 = sps.log2MinTbSizeY + sps.log2DiffMaxMinTbSizeY;
				p.maxTrafoDepthIntra = sps.maxTransformHierarchyDepthIntra;
				p.maxTrafoDepthInter = sps.maxTransformHierarchyDepthInter;
				p.picW = sps.width;
				p.picH = sps.height;
				const int32 ctbSize = 1 << p.ctbLog2;
				p.picWidthInCtbs = (p.picW + ctbSize - 1) >> p.ctbLog2;
				p.picHeightInCtbs = (p.picH + ctbSize - 1) >> p.ctbLog2;
				p.minCbWidth = (p.picW + (1 << p.minCbLog2) - 1) >> p.minCbLog2;
				p.minCbHeight = (p.picH + (1 << p.minCbLog2) - 1) >> p.minCbLog2;
				p.minPuWidth = (p.picW + 3) >> 2;
				p.minPuHeight = (p.picH + 3) >> 2;
				p.log2MinCuQpDeltaSize = p.ctbLog2 - pps.diffCuQpDeltaDepth;
				const usize minCbCount = (usize)(p.minCbWidth * p.minCbHeight);
				const usize puCount = (usize)(p.minPuWidth * p.minPuHeight);
				maps.ctDepth.Resize(minCbCount);
				p.ctDepth = maps.ctDepth.Data();
				maps.intraModeY.Resize(puCount);
				p.intraModeY = maps.intraModeY.Data();
				for (usize i = 0; i < puCount; ++i)
					p.intraModeY[i] = 1; // DC par défaut
				maps.skipFlagMap.Resize(minCbCount);
				p.skipFlagMap = maps.skipFlagMap.Data();
				for (usize i = 0; i < minCbCount; ++i)
					p.skipFlagMap[i] = 0;
				const int32 picSizeInCtbs = p.picWidthInCtbs * p.picHeightInCtbs;

				if (frame) {
					p.frame = frame;
					p.refsL0 = refsL0;
					p.numRefsL0 = numRefsL0;
					p.refsL1 = refsL1;
					p.numRefsL1 = numRefsL1;
					p.bitDepth = sps.bitDepthLuma;
					p.maxVal = (1 << p.bitDepth) - 1;
					p.qpBdOffsetY = 6 * (sps.bitDepthLuma - 8);
					p.qpBdOffsetC = 6 * (sps.bitDepthChroma - 8);
					maps.mvL0x.Resize(puCount);
					maps.mvL0y.Resize(puCount);
					maps.mvL1x.Resize(puCount);
					maps.mvL1y.Resize(puCount);
					maps.refIdxL0.Resize(puCount);
					maps.refIdxL1.Resize(puCount);
					maps.predFlag.Resize(puCount);
					maps.mvValid.Resize(puCount);
					p.mvL0x = maps.mvL0x.Data();
					p.mvL0y = maps.mvL0y.Data();
					p.mvL1x = maps.mvL1x.Data();
					p.mvL1y = maps.mvL1y.Data();
					p.refIdxL0 = maps.refIdxL0.Data();
					p.refIdxL1 = maps.refIdxL1.Data();
					p.predFlag = maps.predFlag.Data();
					p.mvValid = maps.mvValid.Data();
					for (usize i = 0; i < puCount; ++i) {
						p.mvValid[i] = 0;
						p.predFlag[i] = 0;
					}
					frame->lumaW = p.picW;
					frame->lumaH = p.picH;
					frame->chromaW = p.picW >> 1;
					frame->chromaH = p.picH >> 1;
					frame->bitDepth = p.bitDepth;
					frame->cropW = p.picW - (sps.conformanceWindow ? 2 * (sps.confWinLeft + sps.confWinRight) : 0);
					frame->cropH = p.picH - (sps.conformanceWindow ? 2 * (sps.confWinTop + sps.confWinBottom) : 0);
					frame->y.Resize((usize)(frame->lumaW * frame->lumaH));
					frame->cb.Resize((usize)(frame->chromaW * frame->chromaH));
					frame->cr.Resize((usize)(frame->chromaW * frame->chromaH));
					maps.lumaRecon.Resize(puCount);
					p.lumaRecon = maps.lumaRecon.Data();
					const int32 cw4 = ((p.picW >> 1) + 3) >> 2, ch4 = ((p.picH >> 1) + 3) >> 2;
					const usize crCount = (usize)(cw4 * ch4);
					maps.chromaRecon.Resize(crCount);
					p.chromaRecon = maps.chromaRecon.Data();
					for (usize i = 0; i < puCount; ++i)
						p.lumaRecon[i] = 0;
					for (usize i = 0; i < crCount; ++i)
						p.chromaRecon[i] = 0;
					maps.qpMap.Resize(minCbCount);
					p.qpMap = maps.qpMap.Data();
					p.qpYPrev = sh.sliceQp;
					p.lastCuQpY = sh.sliceQp;
					p.qgQpYPred = sh.sliceQp;
					// Filtres en boucle : cartes de Boundary Strength (grille 4×4 luma)
					// + cbf_luma par min-TU + paramètres SAO par CTB.
					p.w4L = p.picW >> 2;
					const usize bsCount = (usize)(p.w4L * (p.picH >> 2));
					maps.bsVert.Resize(bsCount);
					maps.bsHoriz.Resize(bsCount);
					maps.cbfLuma4.Resize(bsCount);
					p.bsVert = maps.bsVert.Data();
					p.bsHoriz = maps.bsHoriz.Data();
					p.cbfLuma4 = maps.cbfLuma4.Data();
					for (usize i = 0; i < bsCount; ++i) {
						p.bsVert[i] = 0;
						p.bsHoriz[i] = 0;
						p.cbfLuma4[i] = 0;
					}
					maps.saoCtb.Resize((usize)picSizeInCtbs);
					p.saoCtb = maps.saoCtb.Data();
					for (usize i = 0; i < (usize)picSizeInCtbs; ++i)
						p.saoCtb[i] = NkSaoCtb{};
				}

				// WPP : rangées attendues et offsets de sous-ensembles (dé-émulés).
				const bool wpp = pps.entropyCodingSyncEnabled;
				if (wpp && sh.numEntryPointOffsets != p.picHeightInCtbs - 1)
					return false;
				const usize emDataStart = deemToEm(sh.dataByteOffset);

				// ---- Tuiles (§6.5.1) : bornes de colonnes/rangées + carte d'appartenance
				// + ordre de balayage tuile par tuile (CtbAddrTsToRs). Uniforme :
				// colBd[i] = (i * PicWidthInCtbsY) / (num + 1) ; explicite : largeurs
				// cumulées du PPS, la dernière colonne/rangée prenant le reste.
				NkVector<int32> tsToRs; // adresse raster du CTB pour chaque position tile-scan
				if (pps.tilesEnabled) {
					if (wpp)
						return false; // combinaison interdite dans les profils v1
					p.tilesOn = true;
					p.lfAcrossTiles = pps.loopFilterAcrossTiles;
					p.numTileCols = pps.numTileColumnsMinus1 + 1;
					p.numTileRows = pps.numTileRowsMinus1 + 1;
					if (p.numTileCols > 25 || p.numTileRows > 25)
						return false;
					if (pps.tileUniformSpacing) {
						for (int32 i = 0; i <= p.numTileCols; ++i)
							p.colBd[i] = (i * p.picWidthInCtbs) / p.numTileCols;
						for (int32 i = 0; i <= p.numTileRows; ++i)
							p.rowBd[i] = (i * p.picHeightInCtbs) / p.numTileRows;
					} else {
						p.colBd[0] = 0;
						for (int32 i = 0; i < p.numTileCols - 1; ++i)
							p.colBd[i + 1] = p.colBd[i] + pps.tileColWidth[i];
						p.colBd[p.numTileCols] = p.picWidthInCtbs;
						p.rowBd[0] = 0;
						for (int32 i = 0; i < p.numTileRows - 1; ++i)
							p.rowBd[i + 1] = p.rowBd[i] + pps.tileRowHeight[i];
						p.rowBd[p.numTileRows] = p.picHeightInCtbs;
						// Géométrie incohérente (somme des largeurs >= image) -> refus.
						if (p.colBd[p.numTileCols - 1] >= p.picWidthInCtbs ||
							p.rowBd[p.numTileRows - 1] >= p.picHeightInCtbs)
							return false;
					}
					maps.tileIdMap.Resize((usize)picSizeInCtbs);
					p.tileIdMap = maps.tileIdMap.Data();
					tsToRs.Reserve((usize)picSizeInCtbs);
					int32 tid = 0;
					for (int32 tr = 0; tr < p.numTileRows; ++tr)
						for (int32 tc = 0; tc < p.numTileCols; ++tc, ++tid)
							for (int32 ry = p.rowBd[tr]; ry < p.rowBd[tr + 1]; ++ry)
								for (int32 rx = p.colBd[tc]; rx < p.colBd[tc + 1]; ++rx) {
									const int32 rs = ry * p.picWidthInCtbs + rx;
									maps.tileIdMap[(usize)rs] = (int16)tid;
									tsToRs.PushBack(rs);
								}
					// Une tuile = un sous-ensemble : offsets d'entrée pour toutes sauf la 1re.
					if (sh.numEntryPointOffsets != p.numTileCols * p.numTileRows - 1)
						return false;
				}

				// ============================================================
				// WPP MULTITHREAD — front d'onde (§9.3.1). Un thread par rangée de
				// CTB : chaque rangée démarre son moteur CABAC à SON point d'entrée
				// (déjà signalé par x265) et hérite l'état des contextes sauvegardé
				// par la rangée du dessus après son 2e CTB. La rangée ry ne décode
				// son CTB rx que lorsque la rangée ry−1 a TERMINÉ le CTB rx+1
				// (compteur de progression atomique) : toutes les dépendances
				// spatiales (référence intra jusqu'à x0+2·nTbS−1 ⊆ CTB rx+1 du
				// dessus, MV merge/AMVP B0/B2, contextes split/skip du voisin haut,
				// fusion SAO, cartes BS/cbf) sont alors satisfaites — EXACTEMENT
				// les mêmes valeurs qu'en décodage raster séquentiel, quel que soit
				// l'ordonnancement → bit-exact et déterministe par construction.
				// L'état PRIVÉ par rangée (CABAC, QP de rangée, CU courant) vit dans
				// une COPIE de NkCtuParser ; les cartes partagées sont des pointeurs
				// vers NkSliceMaps, publiées par le FetchAdd (seq_cst) de progression.
				// ============================================================
				bool wppParallelDone = false;
				const int32 wppThreads = HevcResolvedThreads();
				if (wpp && !p.tilesOn && frame && wppThreads > 1 && p.picHeightInCtbs > 1 && p.picHeightInCtbs <= 256) {
					const int32 rows = p.picHeightInCtbs;
					const int32 W = p.picWidthInCtbs;
					// Point de départ (RBSP dé-émulé) de chaque rangée.
					NkVector<usize> rowStart;
					rowStart.Resize((usize)rows);
					rowStart[0] = sh.dataByteOffset;
					{
						usize em = emDataStart;
						bool ok = true;
						for (int32 r = 1; r < rows; ++r) {
							em += (usize)sh.entryPointOffsets[(usize)(r - 1)];
							rowStart[(usize)r] = emToDeem(em);
							if (rowStart[(usize)r] >= (usize)rbsp.Size())
								ok = false;
						}
						if (!ok)
							return false;
					}
					NkVector<NkHevcCabacState> rowSaved;
					rowSaved.Resize((usize)rows);
					NkVector<NkHevcSliceDataStats> rowStats;
					rowStats.Resize((usize)rows);
					for (int32 r = 0; r < rows; ++r)
						rowStats[(usize)r] = NkHevcSliceDataStats{};
					NkAtomic<int32> progress[256]; // CTB terminés par rangée (init 0)
					NkAtomic<int32> rowFail(0);
					const int32 saveAt = Min32(1, W - 1); // CTB après lequel on sauve l'état

					auto decodeRow = [&](int32 ry) {
						NkCtuParser rp = p; // pointeurs partagés + état privé (CABAC/QP/CU)
						rp.stats = &rowStats[(usize)ry];
						rp.qpYPrev = sh.sliceQp; // reset qPY_PREV en début de rangée (§8.6.1)
						rp.lastCuQpY = sh.sliceQp;
						rp.qgQpYPred = sh.sliceQp;
						if (ry == 0) {
							rp.st.Init(sh.sliceQp, NkHevcCabacState::InitTypeFor(sh.sliceType, sh.cabacInit));
						} else {
							// Hérite l'état des contextes de la rangée du dessus (après
							// son 2e CTB) — publié par son FetchAdd de progression.
							const int32 needInit = Min32(saveAt + 1, W);
							while (progress[ry - 1].Load() < needInit) {
								if (rowFail.Load() != 0)
									return;
								HevcCpuRelax();
							}
							rp.st = rowSaved[(usize)(ry - 1)];
						}
						rp.eng.InitEngine(rbsp.Data(), (usize)rbsp.Size(), rowStart[(usize)ry]);
						if (rp.eng.codIOffset >= rp.eng.codIRange) {
							rowFail.Store(1);
							return;
						}
						for (int32 rx = 0; rx < W; ++rx) {
							if (ry > 0) {
								// Front d'onde : rangée du dessus >= 2 CTB d'avance.
								const int32 need = Min32(rx + 2, W);
								while (progress[ry - 1].Load() < need) {
									if (rowFail.Load() != 0)
										return;
									HevcCpuRelax();
								}
							}
							if (sh.saoLuma || sh.saoChroma)
								rp.ParseSao(rx, ry);
							rp.ParseCodingQuadtree(rx << rp.ctbLog2, ry << rp.ctbLog2, rp.ctbLog2, 0);
							if (!rp.okFlag) {
								rowFail.Store(1);
								return;
							}
							if (rx == saveAt)
								rowSaved[(usize)ry] = rp.st; // AVANT le FetchAdd qui le publie
							const uint32 endOfSlice = rp.Terminate();
							++rowStats[(usize)ry].ctusParsed;
							const bool lastCtbOfPic = (ry == rows - 1 && rx == W - 1);
							if (endOfSlice != (lastCtbOfPic ? 1u : 0u)) {
								rowFail.Store(1);
								return; // terminaison au mauvais endroit = désynchronisation
							}
							// RMW seq_cst : publie pixels/cartes/rowSaved de ce CTB.
							progress[ry].FetchAdd(1);
						}
						if (ry < rows - 1) {
							if (rp.Terminate() != 1) { // end_of_subset_one_bit obligatoire
								rowFail.Store(1);
								return;
							}
							nk_int64 dev = (nk_int64)rowStart[(usize)(ry + 1)] - (nk_int64)rp.eng.bytePos;
							if (dev < 0)
								dev = -dev;
							if ((int32)dev > rowStats[(usize)ry].maxSubsetDeviation)
								rowStats[(usize)ry].maxSubsetDeviation = (int32)dev;
						}
					};
					// Le front d'onde ne peut occuper qu'environ rows/2 threads (chaque
					// rangée est bridée à 2 CTB derrière celle du dessus) : au-delà, les
					// threads surnuméraires ne font que spinner et VOLENT du CPU aux
					// utiles (mesuré : 720p 12 rangées → optimum ≈ 6 threads). Cap
					// déterministe (géométrie seule, jamais le timing).
					const int32 wppUseT = Min32(wppThreads, Max32(2, (rows + 1) / 2));
					HevcParallelRun(rows, wppUseT, decodeRow);
					if (rowFail.Load() != 0)
						return false;
					// Agrégation des stats en ordre de rangée (déterministe).
					for (int32 r = 0; r < rows; ++r) {
						out.ctusParsed += rowStats[(usize)r].ctusParsed;
						out.cuCount += rowStats[(usize)r].cuCount;
						out.tuCount += rowStats[(usize)r].tuCount;
						out.nonZeroCoeffs += rowStats[(usize)r].nonZeroCoeffs;
						out.qpDeltaCount += rowStats[(usize)r].qpDeltaCount;
						if (rowStats[(usize)r].maxSubsetDeviation > out.maxSubsetDeviation)
							out.maxSubsetDeviation = rowStats[(usize)r].maxSubsetDeviation;
					}
					out.rows = rows;
					if (out.ctusParsed != picSizeInCtbs)
						return false;
					wppParallelDone = true;
				}

				if (!wppParallelDone) {
					// Init CABAC de la 1re rangée.
					p.st.Init(sh.sliceQp, NkHevcCabacState::InitTypeFor(sh.sliceType, sh.cabacInit));
					p.eng.InitEngine(rbsp.Data(), (usize)rbsp.Size(), sh.dataByteOffset);
					if (p.eng.codIOffset >= p.eng.codIRange)
						return false;

					int32 ctbAddr = 0; // position en ordre de BALAYAGE (tile-scan si tuiles)
					usize emSubsetStart = emDataStart;
					while (ctbAddr < picSizeInCtbs) {
						const int32 rs = p.tilesOn ? tsToRs[(usize)ctbAddr] : ctbAddr;
						const int32 rx = rs % p.picWidthInCtbs;
						const int32 ry = rs / p.picWidthInCtbs;
						if (p.tilesOn)
							p.curTileId = (int32)p.tileIdMap[(usize)rs];

						if (sh.saoLuma || sh.saoChroma)
							p.ParseSao(rx, ry);
						p.ParseCodingQuadtree(rx << p.ctbLog2, ry << p.ctbLog2, p.ctbLog2, 0);
						if (!p.okFlag)
							return false;

						// WPP : sauvegarde de l'état des contextes après le 2e CTB de la rangée.
						if (wpp && rx == Min32(1, p.picWidthInCtbs - 1)) {
							p.wppSaved = p.st;
							p.wppSavedValid = true;
						}

						const uint32 endOfSlice = p.Terminate();
						++out.ctusParsed;
						++ctbAddr;
						const bool lastCtb = (ctbAddr == picSizeInCtbs);
						if (endOfSlice != (lastCtb ? 1u : 0u))
							return false; // terminaison au mauvais endroit = désynchronisation

						const bool tileEnd = !lastCtb && p.tilesOn &&
											 p.tileIdMap[(usize)tsToRs[(usize)ctbAddr]] != p.tileIdMap[(usize)rs];
						if (tileEnd || (!lastCtb && wpp && (ctbAddr % p.picWidthInCtbs) == 0)) {
							// Fin de rangée WPP OU de tuile : end_of_subset_one_bit (obligatoirement
							// 1), puis nouvelle init moteur au point d'entrée. Contextes : restaurés
							// (WPP) ou RÉINITIALISÉS À NEUF (tuile, §9.3.1).
							if (p.Terminate() != 1)
								return false;
							const int32 subset = p.tilesOn ? (int32)p.tileIdMap[(usize)tsToRs[(usize)ctbAddr]]
														   : ctbAddr / p.picWidthInCtbs;
							emSubsetStart += (usize)sh.entryPointOffsets[(usize)(subset - 1)];
							const usize deemStart = emToDeem(emSubsetStart);
							nk_int64 dev = (nk_int64)deemStart - (nk_int64)p.eng.bytePos;
							if (dev < 0)
								dev = -dev;
							if ((int32)dev > out.maxSubsetDeviation)
								out.maxSubsetDeviation = (int32)dev;
							if (deemStart >= (usize)rbsp.Size())
								return false;
							if (!p.tilesOn && p.wppSavedValid)
								p.st = p.wppSaved;
							else
								p.st.Init(sh.sliceQp, NkHevcCabacState::InitTypeFor(sh.sliceType, sh.cabacInit));
							p.eng.InitEngine(rbsp.Data(), (usize)rbsp.Size(), deemStart);
							if (p.eng.codIOffset >= p.eng.codIRange)
								return false;
							p.qpYPrev = sh.sliceQp; // reset qPY_PREV en début de rangée/tuile (§8.6.1)
							p.lastCuQpY = sh.sliceQp;
							++out.rows;
						}
					}
					out.rows += 1; // la dernière rangée (pas de end_of_subset après elle)
					if (out.ctusParsed != picSizeInCtbs)
						return false;
				} // fin du chemin séquentiel (!wppParallelDone)
				// Filtres en boucle (brique 14) : déblocage (2 passes image entière,
				// Boundary Strength §8.7.2.4 dérivée pendant le parse pour I ET P/B via
				// DeriveDeblockBs) PUIS SAO. Appliqué à I, P et B ; gaté UNIQUEMENT par les
				// drapeaux normatifs (deblockingFilterDisabled / saoLuma / saoChroma) — les
				// flux sans filtres portent ces drapeaux à 0, donc rien n''est filtré chez eux.
				if (frame) {
					// Threads pour les filtres en boucle. ⚠ `Scans()` (tables lazy-init
					// non atomiques) est déjà construit à ce stade (le parse ci-dessus y
					// a forcément accédé en séquentiel) — aucun risque d'init concurrente.
					const int32 lfThreads = HevcResolvedThreads();
					if (!sh.deblockingFilterDisabled)
						p.DeblockPicture(lfThreads);
					if (sh.saoLuma || sh.saoChroma) {
						// SAO lit les échantillons PRÉ-SAO (déblocés) et écrit `frame`. On en fait
						// un instantané. Le copy-ctor de NkVector copie ÉLÉMENT PAR ÉLÉMENT
						// (PushBack) — ~35 % du temps de décodage sur un flux avec SAO. Ici :
						// tampons SOURCE réutilisés (thread_local) + NkCopy bloc (memcpy AVX2).
						// Sémantique identique : `frame` conserve ses valeurs pré-SAO, ApplySao
						// n'écrase que les CTB effectivement filtrés en lisant la source.
						static thread_local NkVector<nk_uint16> saoSrcY, saoSrcCb, saoSrcCr;
						saoSrcY.Resize(frame->y.Size());
						saoSrcCb.Resize(frame->cb.Size());
						saoSrcCr.Resize(frame->cr.Size());
						memory::NkCopy(saoSrcY.Data(), frame->y.Data(), (usize)frame->y.Size() * sizeof(nk_uint16));
						memory::NkCopy(saoSrcCb.Data(), frame->cb.Data(), (usize)frame->cb.Size() * sizeof(nk_uint16));
						memory::NkCopy(saoSrcCr.Data(), frame->cr.Data(), (usize)frame->cr.Size() * sizeof(nk_uint16));
						p.ApplySao(saoSrcY, saoSrcCb, saoSrcCr, lfThreads);
					}
				}
				// Persistance du champ de MV bi-liste (§8.5.3.2.8/9) — cette trame devient
				// une "collocated picture" possible pour le décodage de la SUIVANTE. Pour
				// une trame I, p.predFlag reste entièrement à 0 (aucun bloc inter) : le
				// candidat temporel y est authentiquement indisponible, sans cas particulier.
				if (frame) {
					frame->mvColPuWidth = p.minPuWidth;
					frame->mvColPuHeight = p.minPuHeight;
					// `p` detruit juste apres : TRANSFERT (move O(1)) au lieu du copy-ctor NkVector
					// (copie element par element). predFlag encore lu par la boucle refPoc
					// ci-dessous -> deplace APRES la boucle.
					frame->mvColX = traits::NkMove(maps.mvL0x);
					frame->mvColY = traits::NkMove(maps.mvL0y);
					frame->mvColL1X = traits::NkMove(maps.mvL1x);
					frame->mvColL1Y = traits::NkMove(maps.mvL1y);
					frame->mvColValid = traits::NkMove(maps.mvValid);
					frame->mvColRefPocL0.Resize(puCount);
					frame->mvColRefPocL1.Resize(puCount);
					for (usize i = 0; i < puCount; ++i) {
						const uint8 pf = p.predFlag[i];
						int32 rp0 = 0, rp1 = 0;
						if (pf & 1) {
							const int8 ri = p.refIdxL0[i];
							rp0 = (ri >= 0 && ri < p.numRefsL0 && p.refsL0 && p.refsL0[ri]) ? p.refsL0[ri]->poc : 0;
						}
						if (pf & 2) {
							const int8 ri = p.refIdxL1[i];
							rp1 = (ri >= 0 && ri < p.numRefsL1 && p.refsL1 && p.refsL1[ri]) ? p.refsL1[ri]->poc : 0;
						}
						frame->mvColRefPocL0[i] = rp0;
						frame->mvColRefPocL1[i] = rp1;
					}
					frame->mvColPredFlag = traits::NkMove(maps.predFlag);
				}
				return true;
			}

		} // namespace

		bool NkHevcDecoder::ParseSliceDataIntra(const uint8 *nal, usize size, const NkHevcSps &sps,
												const NkHevcPps &pps, const NkHevcSliceHeader &sh,
												NkHevcSliceDataStats &out) {
			return RunSliceIntra(nal, size, sps, pps, sh, nullptr, nullptr, 0, nullptr, 0, out);
		}

		bool NkHevcDecoder::DecodeSliceIntra(const uint8 *nal, usize size, const NkHevcSps &sps, const NkHevcPps &pps,
											 const NkHevcSliceHeader &sh, NkHevcFrame &frame,
											 NkHevcSliceDataStats &out) {
			return RunSliceIntra(nal, size, sps, pps, sh, &frame, nullptr, 0, nullptr, 0, out);
		}

		bool NkHevcDecoder::DecodeSliceP(const uint8 *nal, usize size, const NkHevcSps &sps, const NkHevcPps &pps,
										 const NkHevcSliceHeader &sh, const NkHevcFrame *const *refsL0, int32 numRefsL0,
										 NkHevcFrame &frame, NkHevcSliceDataStats &out) {
			return RunSliceIntra(nal, size, sps, pps, sh, &frame, refsL0, numRefsL0, nullptr, 0, out);
		}

		bool NkHevcDecoder::DecodeSliceB(const uint8 *nal, usize size, const NkHevcSps &sps, const NkHevcPps &pps,
										 const NkHevcSliceHeader &sh, const NkHevcFrame *const *refsL0, int32 numRefsL0,
										 const NkHevcFrame *const *refsL1, int32 numRefsL1, NkHevcFrame &frame,
										 NkHevcSliceDataStats &out) {
			return RunSliceIntra(nal, size, sps, pps, sh, &frame, refsL0, numRefsL0, refsL1, numRefsL1, out);
		}

		void NkHevcDecoder::SetThreadCount(int32 n) {
			gHevcThreadCount = n;
		}

		int32 NkHevcDecoder::GetThreadCount() {
			return HevcResolvedThreads();
		}

	} // namespace media
} // namespace nkentseu
