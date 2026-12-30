// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkH264Cabac.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le moteur CABAC de H.264 (§ 9.3) : décodage arithmétique binaire adaptatif au contexte, avec
 *        l'initialisation des contextes et les tables de transition.
 * @ingroup MediaModule
 * @note CABAC est l'entropie des profils Main et High (la plupart des MP4 réels : téléphone, YouTube, export
 *       ffmpeg par défaut), par opposition au CAVLC du profil de base. On y trouve NkCabacEngine (InitEngine
 *       § 9.3.1.2, DecodeDecision § 9.3.3.2.1, DecodeBypass § 9.3.3.2.3, DecodeTerminate § 9.3.3.2.4, RenormD
 *       § 9.3.3.2.2), NkCabacCtx, l'initialisation § 9.3.1.1 depuis (m, n) et le QP de la slice, et les tables
 *       9-44 et 9-45.
 *       Périmé au 24/12/2026 : l'ancien en-tête disait que l'initialisation des contextes et le décodage des
 *       éléments de syntaxe viendraient « dans les briques suivantes ». L'initialisation est ici et les éléments
 *       se décodent dans NkH264IntraDecoder.cpp.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKH264CABAC_H__
#define __NKENTSEU_NKMEDIA_NKH264CABAC_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		// Un modèle de contexte : indice d'état de probabilité + symbole le plus probable.
		/**
		 * @struct NkCabacCtx
		 * @brief Un modèle de contexte CABAC : l'indice d'état de probabilité et le symbole le plus probable.
		 * @ingroup MediaModule
		 */
		struct NkCabacCtx {
				uint8 pStateIdx = 0; // 0..63
				uint8 valMPS = 0;	 // 0 ou 1
		};

		/**
		 * @fn NkCabacClip3
		 * @brief Clip3 de la norme : borne v dans [lo, hi].
		 * @param lo La borne basse.
		 * @param hi La borne haute.
		 * @param v La valeur.
		 * @return La valeur bornée.
		 */
		static inline int32 NkCabacClip3(int32 lo, int32 hi, int32 v) {
			return v < lo ? lo : (v > hi ? hi : v);
		}

		// §9.3.1.1 : dérive l'état initial d'UN contexte depuis (m,n) et SliceQPY.
		//   preCtxState = Clip3(1,126, ((m*Clip3(0,51,QP))>>4) + n)
		//   preCtxState<=63 -> pStateIdx=63-pre, valMPS=0 ; sinon pStateIdx=pre-64, valMPS=1.
		/**
		 * @fn NkCabacInitOne
		 * @brief L'état initial d'un contexte depuis (m, n) et SliceQPY (§ 9.3.1.1).
		 * @param m La pente de la table normative.
		 * @param n L'ordonnée de la table normative.
		 * @param sliceQp Le QP de la slice, borné à 0..51.
		 * @return Le contexte : preCtxState <= 63 donne pStateIdx = 63 - pre et valMPS = 0, sinon
		 *         pStateIdx = pre - 64 et valMPS = 1.
		 */
		static inline NkCabacCtx NkCabacInitOne(int32 m, int32 n, int32 sliceQp) {
			const int32 pre = NkCabacClip3(1, 126, ((m * NkCabacClip3(0, 51, sliceQp)) >> 4) + n);
			NkCabacCtx c;
			if (pre <= 63) {
				c.pStateIdx = (uint8)(63 - pre);
				c.valMPS = 0;
			} else {
				c.pStateIdx = (uint8)(pre - 64);
				c.valMPS = 1;
			}
			return c;
		}

		// Remplit out[0..count-1] depuis une table (m,n) (int8 paires) et SliceQPY.
		/**
		 * @fn NkCabacInitContexts
		 * @brief Initialise count contextes depuis une table de paires (m, n) et SliceQPY.
		 * @param out Reçoit les count contextes.
		 * @param mn La table des paires (m, n).
		 * @param count Le nombre de contextes.
		 * @param sliceQp Le QP de la slice.
		 */
		static inline void NkCabacInitContexts(NkCabacCtx *out, const int8 (*mn)[2], int32 count, int32 sliceQp) {
			for (int32 i = 0; i < count; ++i)
				out[i] = NkCabacInitOne(mn[i][0], mn[i][1], sliceQp);
		}

// Tables (m,n) normatives ISO/IEC 14496-10 (1024 ctxIdx : I + 3 variantes P/B).
#include "NKMedia/Codecs/Video/H264/NkH264CabacTables.inc"

		// Table 9-44 : rangeTabLPS[pStateIdx][qCodIRangeIdx].
		static const uint8 kCabacRangeTabLPS[64][4] = {
			{128, 176, 208, 240}, {128, 167, 197, 227}, {128, 158, 187, 216}, {123, 150, 178, 205},
			{116, 142, 169, 195}, {111, 135, 160, 185}, {105, 128, 152, 175}, {100, 122, 144, 166},
			{95, 116, 137, 158},  {90, 110, 130, 150},	{85, 104, 123, 142},  {81, 99, 117, 135},
			{77, 94, 111, 128},	  {73, 89, 105, 122},	{69, 85, 100, 116},	  {66, 80, 95, 110},
			{62, 76, 90, 104},	  {59, 72, 86, 99},		{56, 69, 81, 94},	  {53, 65, 77, 89},
			{51, 62, 73, 85},	  {48, 59, 69, 80},		{46, 56, 66, 76},	  {43, 53, 63, 72},
			{41, 50, 59, 69},	  {39, 48, 56, 65},		{37, 45, 54, 62},	  {35, 43, 51, 59},
			{33, 41, 48, 56},	  {32, 39, 46, 53},		{30, 37, 43, 50},	  {29, 35, 41, 48},
			{27, 33, 39, 45},	  {26, 31, 37, 43},		{24, 30, 35, 41},	  {23, 28, 33, 39},
			{22, 27, 32, 37},	  {21, 26, 30, 35},		{20, 24, 29, 33},	  {19, 23, 27, 31},
			{18, 22, 26, 30},	  {17, 21, 25, 28},		{16, 20, 23, 27},	  {15, 19, 22, 25},
			{14, 18, 21, 24},	  {14, 17, 20, 23},		{13, 16, 19, 22},	  {12, 15, 18, 21},
			{12, 14, 17, 20},	  {11, 14, 16, 19},		{11, 13, 15, 18},	  {10, 12, 15, 17},
			{10, 12, 14, 16},	  {9, 11, 13, 15},		{9, 11, 12, 14},	  {8, 10, 12, 14},
			{8, 9, 11, 13},		  {7, 9, 11, 12},		{7, 9, 10, 12},		  {7, 8, 10, 11},
			{6, 8, 9, 11},		  {6, 7, 9, 10},		{6, 7, 8, 9},		  {2, 2, 2, 2},
		};

		// Table 9-45 : transitions d'état.
		static const uint8 kCabacTransIdxLPS[64] = {
			0,	0,	1,	2,	2,	4,	4,	5,	6,	7,	8,	9,	9,	11, 11, 12, 13, 13, 15, 15, 16, 16,
			18, 18, 19, 19, 21, 21, 22, 22, 23, 24, 24, 25, 26, 26, 27, 27, 28, 29, 29, 30, 30, 30,
			31, 32, 32, 33, 33, 33, 34, 34, 35, 35, 35, 36, 36, 36, 37, 37, 37, 38, 38, 63,
		};
		static const uint8 kCabacTransIdxMPS[64] = {
			1,	2,	3,	4,	5,	6,	7,	8,	9,	10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
			23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44,
			45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 62, 63,
		};

		// Moteur arithmétique CABAC : opère sur un RBSP dé-émulé, curseur en OCTETS.
		/**
		 * @struct NkCabacEngine
		 * @brief Le moteur arithmétique CABAC, sur un RBSP sans octets d'émulation, avec un curseur en octets.
		 * @ingroup MediaModule
		 */
		struct NkCabacEngine {
				const uint8 *data = nullptr;
				usize size = 0;	   // taille en octets
				usize bytePos = 0; // prochain octet à lire
				int32 bitPos = 0;  // bit courant dans l'octet (0..7, MSB-first) — usage interne renorm
				uint32 codIRange = 0;
				uint32 codIOffset = 0;

				// Lit UN bit MSB-first du flux (0 au-delà de la fin).
				/**
				 * @fn ReadBit
				 * @brief Lit un bit, poids fort d'abord.
				 * @return Le bit lu ; 0 au-delà de la fin.
				 */
				uint32 ReadBit() {
					if (bytePos >= size)
						return 0;
					const uint32 b = (data[bytePos] >> (7 - bitPos)) & 1u;
					if (++bitPos == 8) {
						bitPos = 0;
						++bytePos;
					}
					return b;
				}

				// §9.3.1.2 : initialise le moteur. `startByte` = 1er octet du slice_data (aligné).
				/**
				 * @fn InitEngine
				 * @brief Initialise le moteur (§ 9.3.1.2) : codIRange = 510, puis 9 bits dans codIOffset.
				 * @param rbsp Le RBSP de la slice.
				 * @param nbytes Sa taille en octets.
				 * @param startByte Le premier octet de slice_data (aligné).
				 */
				void InitEngine(const uint8 *rbsp, usize nbytes, usize startByte) {
					data = rbsp;
					size = nbytes;
					bytePos = startByte;
					bitPos = 0;
					codIRange = 510;
					codIOffset = 0;
					for (int32 i = 0; i < 9; ++i)
						codIOffset = (codIOffset << 1) | ReadBit();
				}

				// §9.3.3.2.2 : renormalisation.
				/**
				 * @fn RenormD
				 * @brief Renormalise (§ 9.3.3.2.2) jusqu'à codIRange >= 256.
				 */
				void RenormD() {
					while (codIRange < 256) {
						codIRange <<= 1;
						codIOffset = (codIOffset << 1) | ReadBit();
					}
				}

				// §9.3.3.2.1 : décode un bin régulier avec le contexte `ctx` (mis à jour).
				/**
				 * @fn DecodeDecision
				 * @brief Décode un bin régulier (§ 9.3.3.2.1).
				 * @param ctx Le contexte, mis à jour.
				 * @return Le bin décodé, 0 ou 1.
				 */
				uint32 DecodeDecision(NkCabacCtx &ctx) {
					const uint32 qIdx = (codIRange >> 6) & 3;
					const uint32 codIRangeLPS = kCabacRangeTabLPS[ctx.pStateIdx][qIdx];
					codIRange -= codIRangeLPS;
					uint32 binVal;
					if (codIOffset >= codIRange) {
						binVal = 1u - ctx.valMPS;
						codIOffset -= codIRange;
						codIRange = codIRangeLPS;
						if (ctx.pStateIdx == 0)
							ctx.valMPS = 1u - ctx.valMPS;
						ctx.pStateIdx = kCabacTransIdxLPS[ctx.pStateIdx];
					} else {
						binVal = ctx.valMPS;
						ctx.pStateIdx = kCabacTransIdxMPS[ctx.pStateIdx];
					}
					RenormD();
					return binVal;
				}

				// §9.3.3.2.3 : bin en contournement (équiprobable).
				/**
				 * @fn DecodeBypass
				 * @brief Décode un bin en contournement, équiprobable (§ 9.3.3.2.3).
				 * @return Le bin décodé, 0 ou 1.
				 */
				uint32 DecodeBypass() {
					codIOffset = (codIOffset << 1) | ReadBit();
					if (codIOffset >= codIRange) {
						codIOffset -= codIRange;
						return 1;
					}
					return 0;
				}

				// §9.3.3.2.4 : bin de terminaison (end_of_slice_flag / I_PCM).
				/**
				 * @fn DecodeTerminate
				 * @brief Décode un bin de terminaison (§ 9.3.3.2.4), pour end_of_slice_flag et I_PCM.
				 * @return 1 en fin (sans renormalisation), sinon 0.
				 */
				uint32 DecodeTerminate() {
					codIRange -= 2;
					if (codIOffset >= codIRange)
						return 1; // pas de renorm : fin
					RenormD();
					return 0;
				}
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKH264CABAC_H__
