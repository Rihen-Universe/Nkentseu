/**
 * @file NkVp9Decoder.cpp
 * @brief briques 1-3 :
 *        1) superframes + en-tête de trame non compressé (§6.2 / Annexe B) ;
 *        2) en-tête COMPRESSÉ (§6.3) : bool decoder (identique VP8, MAIS avec un bit
 *        marqueur initial) + contexte d'entropie + mises à jour subexp ;
 *        3) CONTENU de trame clé : tiles → partitions récursives 64→4 → modes intra
 *        kf → tx_size/skip/segment → tokens résiduels (sans reconstruction).
 * @details Ordres vérifiés contre vp9_decodeframe.c / vp9_decodemv.c / vp9_detokenize.c
 *          (réécrit, zéro code importé). Tables : NkVp9Tables.inc GÉNÉRÉ (vp9ref/extract.py).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMedia/Codecs/Video/VP9/NkVp9Decoder.h"
#include "NKMedia/Codecs/Video/VP9/NkVp9Itxfm.h"
#include "NKMedia/Codecs/Video/VP8/NkVp8BoolDecoder.h"
#include "NKMemory/NKMemory.h"

namespace nkentseu {
	namespace media {

		namespace {

#include "NkVp9Tables.inc"

			// --- Lecteur de bits MSB-first (vpx_read_bit_buffer) pour l'en-tête ---
			// non compressé. L'en-tête compressé (briques suivantes) utilisera le
			// bool decoder VP8/VP9 (identique à NkVp8BoolDecoder).
			struct NkBitReader {
					const uint8 *data = nullptr;
					usize size = 0;
					usize bitPos = 0;
					bool error = false;

					int32 Bit() {
						const usize byteIdx = bitPos >> 3;
						if (byteIdx >= size) {
							error = true;
							return 0;
						}
						const int32 b = (data[byteIdx] >> (7 - (bitPos & 7))) & 1;
						++bitPos;
						return b;
					}

					int32 Literal(int32 nBits) {
						int32 v = 0;
						for (int32 i = 0; i < nBits; ++i)
							v = (v << 1) | Bit();
						return v;
					}

					// Littéral signé : magnitude puis bit de signe (vpx_rb_read_signed_literal).
					int32 SignedLiteral(int32 nBits) {
						const int32 v = Literal(nBits);
						return Bit() ? -v : v;
					}
			};

			// Nombre de bits nécessaires pour coder [0, max] (get_unsigned_bits).
			int32 UnsignedBits(int32 max) {
				int32 n = 0;
				while (max > 0) {
					++n;
					max >>= 1;
				}
				return n;
			}

			// width_minus_1/height_minus_1 sur 16 bits (vp9_read_frame_size).
			void ReadFrameSize(NkBitReader &rb, int32 &w, int32 &h) {
				w = rb.Literal(16) + 1;
				h = rb.Literal(16) + 1;
			}

			void ReadRenderSize(NkBitReader &rb, NkVp9FrameHeader &hdr) {
				hdr.renderWidth = hdr.width;
				hdr.renderHeight = hdr.height;
				if (rb.Bit())
					ReadFrameSize(rb, hdr.renderWidth, hdr.renderHeight);
			}

			// frame_sync_code = 0x49 0x83 0x42 (§6.2.2).
			bool ReadSyncCode(NkBitReader &rb) {
				const int32 a = rb.Literal(8);
				const int32 b = rb.Literal(8);
				const int32 c = rb.Literal(8);
				return a == 0x49 && b == 0x83 && c == 0x42;
			}

			// color_config (§6.2.3, read_bitdepth_colorspace_sampling).
			bool ReadColorConfig(NkBitReader &rb, NkVp9FrameHeader &hdr) {
				if (hdr.profile >= 2)
					hdr.bitDepth = rb.Bit() ? 12 : 10;
				else
					hdr.bitDepth = 8;
				hdr.colorSpace = rb.Literal(3);
				if (hdr.colorSpace != 7) { // != sRGB
					hdr.colorRangeFull = rb.Bit() != 0;
					if (hdr.profile == 1 || hdr.profile == 3) {
						hdr.subsamplingX = rb.Bit();
						hdr.subsamplingY = rb.Bit();
						if (hdr.subsamplingX == 1 && hdr.subsamplingY == 1)
							return false; // 4:2:0 interdit en profil 1/3
						if (rb.Bit())
							return false; // reserved != 0
					} else {
						hdr.subsamplingX = 1;
						hdr.subsamplingY = 1;
					}
				} else {
					// sRGB : profil 1/3 seulement, 4:4:4.
					if (hdr.profile == 1 || hdr.profile == 3) {
						hdr.subsamplingX = 0;
						hdr.subsamplingY = 0;
						if (rb.Bit())
							return false; // reserved != 0
					} else {
						return false;
					}
				}
				return true;
			}

			// setup_loopfilter (§6.2.8). ⚠ lfRefDeltas/lfModeDeltas PERSISTENT entre trames
			// (comme les features de segmentation) : chaque entrée n'est réécrite QUE si son
			// propre bit de mise à jour est à 1 (imbriqué sous le bit `delta_update`) — sinon
			// elle doit garder la valeur de la DERNIÈRE trame qui l'a signalée, PAS revenir au
			// défaut struct. `lfRefDeltaUpdated`/`lfModeDeltaUpdated` trace QUELLES entrées
			// viennent d'être (re)lues cette trame ; DecodeKeyFrame/DecodeInterFrame
			// restaurent les entrées non mises à jour depuis NkVp9EntropyState juste après
			// l'appel (SyncLoopFilterDeltas), même mécanisme que SyncSegmentFeatures.
			void ReadLoopFilter(NkBitReader &rb, NkVp9FrameHeader &hdr) {
				hdr.lfLevel = rb.Literal(6);
				hdr.lfSharpness = rb.Literal(3);
				hdr.lfDeltaEnabled = rb.Bit() != 0;
				if (hdr.lfDeltaEnabled) {
					if (rb.Bit()) { // delta update
						for (int32 i = 0; i < 4; ++i)
							if (rb.Bit()) {
								hdr.lfRefDeltas[i] = rb.SignedLiteral(6);
								hdr.lfRefDeltaUpdated[i] = true;
							}
						for (int32 i = 0; i < 2; ++i)
							if (rb.Bit()) {
								hdr.lfModeDeltas[i] = rb.SignedLiteral(6);
								hdr.lfModeDeltaUpdated[i] = true;
							}
					}
				}
			}

			// read_delta_q : flag + littéral signé 4 bits.
			int32 ReadDeltaQ(NkBitReader &rb) {
				return rb.Bit() ? rb.SignedLiteral(4) : 0;
			}

			// setup_quantization (§6.2.9).
			void ReadQuantization(NkBitReader &rb, NkVp9FrameHeader &hdr) {
				hdr.baseQIdx = rb.Literal(8);
				hdr.deltaQYDc = ReadDeltaQ(rb);
				hdr.deltaQUvDc = ReadDeltaQ(rb);
				hdr.deltaQUvAc = ReadDeltaQ(rb);
				hdr.lossless = (hdr.baseQIdx == 0 && hdr.deltaQYDc == 0 && hdr.deltaQUvDc == 0 && hdr.deltaQUvAc == 0);
			}

			// setup_segmentation (§6.2.10). Bornes/signe par feature :
			// ALT_Q max 255 signé, ALT_LF max 63 signé, REF_FRAME max 3 non signé,
			// SKIP max 0 non signé (0 bit de donnée).
			void ReadSegmentation(NkBitReader &rb, NkVp9FrameHeader &hdr) {
				static const int32 kFeatureMax[4] = {255, 63, 3, 0};
				static const bool kFeatureSigned[4] = {true, true, false, false};
				hdr.segEnabled = rb.Bit() != 0;
				if (!hdr.segEnabled)
					return;
				hdr.segUpdateMap = rb.Bit() != 0;
				if (hdr.segUpdateMap) {
					for (int32 i = 0; i < 7; ++i)
						hdr.segTreeProbs[i] = rb.Bit() ? (uint8)rb.Literal(8) : (uint8)255;
					hdr.segTemporalUpdate = rb.Bit() != 0;
					for (int32 i = 0; i < 3; ++i)
						hdr.segPredProbs[i] = (hdr.segTemporalUpdate && rb.Bit()) ? (uint8)rb.Literal(8) : (uint8)255;
				}
				hdr.segUpdateData = rb.Bit() != 0;
				if (hdr.segUpdateData) {
					hdr.segAbsDelta = rb.Bit() != 0;
					for (int32 i = 0; i < 8; ++i) {
						for (int32 j = 0; j < 4; ++j) {
							int32 data = 0;
							const bool enabled = rb.Bit() != 0;
							if (enabled) {
								data = rb.Literal(UnsignedBits(kFeatureMax[j]));
								if (kFeatureSigned[j] && rb.Bit())
									data = -data;
							}
							hdr.segFeatureEnabled[i][j] = enabled;
							hdr.segFeatureData[i][j] = data;
						}
					}
				}
			}

			// setup_tile_info (§6.2.11) : bornes dérivées de la largeur en superblocs 64.
			void ReadTileInfo(NkBitReader &rb, NkVp9FrameHeader &hdr) {
				const int32 miCols = (hdr.width + 7) >> 3;
				const int32 sb64Cols = ((miCols + 7) & ~7) >> 3;
				int32 minLog2 = 0;
				while ((64 << minLog2) < sb64Cols)
					++minLog2;
				int32 maxLog2 = 1;
				while ((sb64Cols >> maxLog2) >= 4)
					++maxLog2;
				--maxLog2;

				hdr.tileColsLog2 = minLog2;
				int32 ones = maxLog2 - minLog2;
				while (ones-- > 0 && rb.Bit())
					++hdr.tileColsLog2;

				hdr.tileRowsLog2 = rb.Bit();
				if (hdr.tileRowsLog2)
					hdr.tileRowsLog2 += rb.Bit();
			}

			// --- Brique 2 : primitives de mise à jour de probabilités (§6.3) ---

			constexpr int32 kDiffUpdateProb = 252; // DIFF_UPDATE_PROB
			constexpr int32 kMvUpdateProb = 252;   // MV_UPDATE_PROB

			// inv_recenter_nonneg (vp9_dsubexp.c).
			int32 InvRecenterNonneg(int32 v, int32 m) {
				if (v > 2 * m)
					return v;
				return (v & 1) ? m - ((v + 1) >> 1) : m + (v >> 1);
			}

			// decode_uniform : littéral 7 bits, étendu d'un bit au-delà de m=65.
			int32 DecodeUniform(NkVp8BoolDecoder &bd) {
				const int32 m = (1 << 8) - 191; // 65
				const int32 v = (int32)bd.GetLiteral(7);
				return v < m ? v : (v << 1) - m + bd.GetFlag();
			}

			// decode_term_subexp : delta en 4 tranches (4b, 4b+16, 5b+32, uniforme+64).
			int32 DecodeTermSubexp(NkVp8BoolDecoder &bd) {
				if (!bd.GetFlag())
					return (int32)bd.GetLiteral(4);
				if (!bd.GetFlag())
					return (int32)bd.GetLiteral(4) + 16;
				if (!bd.GetFlag())
					return (int32)bd.GetLiteral(5) + 32;
				return DecodeUniform(bd) + 64;
			}

			// inv_remap_prob : delta décodé + proba courante → nouvelle proba.
			uint8 InvRemapProb(int32 v, int32 m) {
				v = (int32)kVp9InvMapTable[v];
				--m;
				if ((m << 1) <= 255)
					return (uint8)(1 + InvRecenterNonneg(v, m));
				return (uint8)(255 - InvRecenterNonneg(v, 255 - 1 - m));
			}

			// vp9_diff_update_prob : flag (proba 252) puis delta subexp remappé.
			void DiffUpdateProb(NkVp8BoolDecoder &bd, uint8 &p) {
				if (bd.GetBool(kDiffUpdateProb)) {
					const int32 delp = DecodeTermSubexp(bd);
					p = InvRemapProb(delp, (int32)p);
				}
			}

			// update_mv_probs : flag (proba 252) puis 7 bits → proba impaire.
			void MvUpdateProbs(NkVp8BoolDecoder &bd, uint8 *p, int32 n) {
				for (int32 i = 0; i < n; ++i)
					if (bd.GetBool(kMvUpdateProb))
						p[i] = (uint8)(((int32)bd.GetLiteral(7) << 1) | 1);
			}

#include "NKMedia/Codecs/Video/VP9/NkVp9DecoderKeyframe.inl" // brique 3 : contenu de trame clé (partitions, modes, jetons)

#include "NKMedia/Codecs/Video/VP9/NkVp9DecoderInter.inl" // briques 6c et 6 : compensation de mouvement, modes inter, vecteurs

#include "NKMedia/Codecs/Video/VP9/NkVp9DecoderIntraFilter.inl" // briques 4 et 5 : prédiction intra, reconstruction, filtre de boucle

		} // namespace

		bool NkVp9Decoder::ParseSuperframe(const uint8 *data, usize size, NkVp9Superframe &out) {
			out.count = 0;
			if (data == nullptr || size == 0)
				return false;

			const uint8 marker = data[size - 1];
			if ((marker & 0xE0) == 0xC0) {
				const int32 frames = (int32)(marker & 0x7) + 1;
				const int32 mag = (int32)((marker >> 3) & 0x3) + 1;
				const usize indexSz = (usize)2 + (usize)mag * (usize)frames;
				// L'index est encadré par le MÊME octet marqueur au début et à la fin.
				if (size >= indexSz && data[size - indexSz] == marker) {
					const uint8 *x = data + size - indexSz + 1;
					usize off = 0;
					for (int32 i = 0; i < frames; ++i) {
						usize sz = 0;
						for (int32 b = 0; b < mag; ++b)
							sz |= (usize)x[i * mag + b] << (8 * b); // little-endian
						if (off + sz > size - indexSz)
							return false; // index incohérent
						out.offsets[i] = off;
						out.sizes[i] = sz;
						off += sz;
					}
					out.count = frames;
					return true;
				}
			}
			// Pas d'index : la charge = une seule trame.
			out.count = 1;
			out.offsets[0] = 0;
			out.sizes[0] = size;
			return true;
		}

		bool NkVp9Decoder::ParseUncompressedHeader(const uint8 *data, usize size, NkVp9FrameHeader &out, int32 refW,
												   int32 refH) {
			out = NkVp9FrameHeader{};
			NkBitReader rb;
			rb.data = data;
			rb.size = size;

			if (rb.Literal(2) != 2)
				return false; // frame_marker

			// Profil : 2 bits (low puis high), + 1 bit réservé si profil 3.
			int32 profile = rb.Bit();
			profile |= rb.Bit() << 1;
			if (profile > 2)
				profile += rb.Bit();
			if (profile > 3)
				return false;
			out.profile = profile;

			out.showExistingFrame = rb.Bit() != 0;
			if (out.showExistingFrame) {
				out.frameToShowMapIdx = rb.Literal(3);
				out.showFrame = true;
				out.uncompressedBytes = (int32)((rb.bitPos + 7) >> 3);
				return !rb.error;
			}

			out.frameType = rb.Bit();
			out.showFrame = rb.Bit() != 0;
			out.errorResilient = rb.Bit() != 0;

			if (out.frameType == NK_Vp9FrameType_Key_Frame) {
				if (!ReadSyncCode(rb))
					return false;
				if (!ReadColorConfig(rb, out))
					return false;
				out.refreshFrameFlags = 0xFF;
				ReadFrameSize(rb, out.width, out.height);
				ReadRenderSize(rb, out);
			} else {
				out.intraOnly = out.showFrame ? false : (rb.Bit() != 0);
				out.resetFrameContext = out.errorResilient ? 0 : rb.Literal(2);

				if (out.intraOnly) {
					if (!ReadSyncCode(rb))
						return false;
					if (out.profile > 0) {
						if (!ReadColorConfig(rb, out))
							return false;
					} else {
						// Profil 0 intra-only : 4:2:0 8-bit BT601 normatif.
						out.colorSpace = 1;
						out.subsamplingX = 1;
						out.subsamplingY = 1;
						out.bitDepth = 8;
					}
					out.refreshFrameFlags = (uint32)rb.Literal(8);
					ReadFrameSize(rb, out.width, out.height);
					ReadRenderSize(rb, out);
				} else {
					out.refreshFrameFlags = (uint32)rb.Literal(8);
					for (int32 i = 0; i < 3; ++i) {
						out.refFrameIdx[i] = rb.Literal(3);
						out.refFrameSignBias[i] = rb.Bit() != 0;
					}
					// frame_size_with_refs : flag par référence (taille héritée), sinon
					// taille explicite. La taille héritée = celle du slot référencé —
					// fournie par l'appelant (`refW/refH`) ; sans elle, sentinelle
					// négative (tile_info/headerSize non fiables).
					bool found = false;
					for (int32 i = 0; i < 3; ++i) {
						if (rb.Bit()) {
							found = true;
							if (refW > 0 && refH > 0) {
								out.width = refW;
								out.height = refH;
							} else {
								out.width = -(out.refFrameIdx[i] + 1); // sentinelle : réf i
								out.height = out.width;
							}
							break;
						}
					}
					if (!found)
						ReadFrameSize(rb, out.width, out.height);
					ReadRenderSize(rb, out);
					out.allowHighPrecisionMv = rb.Bit() != 0;
					// read_interp_filter : 1 bit switchable, sinon 2 bits
					// {smooth, eighttap, sharp, bilinear}.
					if (rb.Bit()) {
						out.interpFilter = NK_Vp9InterpFilter_Switchable;
					} else {
						static const int32 kMap[4] = {NK_Vp9InterpFilter_Eight_Tap_Smooth, NK_Vp9InterpFilter_Eight_Tap,
													  NK_Vp9InterpFilter_Eight_Tap_Sharp, NK_Vp9InterpFilter_Bilinear};
						out.interpFilter = kMap[rb.Literal(2)];
					}
				}
			}

			if (!out.errorResilient) {
				out.refreshFrameContext = rb.Bit() != 0;
				out.frameParallelDecoding = rb.Bit() != 0;
			} else {
				out.refreshFrameContext = false;
				out.frameParallelDecoding = true;
			}
			out.frameContextIdx = rb.Literal(2);

			ReadLoopFilter(rb, out);
			ReadQuantization(rb, out);
			ReadSegmentation(rb, out);
			// tile_info dépend de la largeur : indisponible pour une taille héritée
			// d'une référence (sentinelle) — le harnais s'arrête proprement avant.
			if (out.width > 0)
				ReadTileInfo(rb, out);

			out.headerSizeBytes = rb.Literal(16);
			out.uncompressedBytes = (int32)((rb.bitPos + 7) >> 3);
			return !rb.error;
		}

		void NkVp9Decoder::InitDefaultFrameContext(NkVp9FrameContext &fc) {
			const uint8 *p;
			p = &kVp9DefaultIfYProbs[0][0];
			for (int32 i = 0; i < 4 * 9; ++i)
				(&fc.yModeProb[0][0])[i] = p[i];
			p = &kVp9DefaultIfUvProbs[0][0];
			for (int32 i = 0; i < 10 * 9; ++i)
				(&fc.uvModeProb[0][0])[i] = p[i];
			p = &kVp9DefaultPartitionProbs[0][0];
			for (int32 i = 0; i < 16 * 3; ++i)
				(&fc.partitionProb[0][0])[i] = p[i];
			p = &kVp9DefaultCoefProbs[0][0][0][0][0][0];
			for (int32 i = 0; i < 4 * 2 * 2 * 6 * 6 * 3; ++i)
				(&fc.coefProbs[0][0][0][0][0][0])[i] = p[i];
			p = &kVp9DefaultSwitchableInterpProb[0][0];
			for (int32 i = 0; i < 4 * 2; ++i)
				(&fc.switchableInterpProb[0][0])[i] = p[i];
			p = &kVp9DefaultInterModeProbs[0][0];
			for (int32 i = 0; i < 7 * 3; ++i)
				(&fc.interModeProbs[0][0])[i] = p[i];
			for (int32 i = 0; i < 4; ++i)
				fc.intraInterProb[i] = kVp9DefaultIntraInterP[i];
			for (int32 i = 0; i < 5; ++i)
				fc.compInterProb[i] = kVp9DefaultCompInterP[i];
			p = &kVp9DefaultSingleRefP[0][0];
			for (int32 i = 0; i < 5 * 2; ++i)
				(&fc.singleRefProb[0][0])[i] = p[i];
			for (int32 i = 0; i < 5; ++i)
				fc.compRefProb[i] = kVp9DefaultCompRefP[i];
			p = &kVp9DefaultTxProbs32[0][0];
			for (int32 i = 0; i < 2 * 3; ++i)
				(&fc.txProbs32[0][0])[i] = p[i];
			p = &kVp9DefaultTxProbs16[0][0];
			for (int32 i = 0; i < 2 * 2; ++i)
				(&fc.txProbs16[0][0])[i] = p[i];
			p = &kVp9DefaultTxProbs8[0][0];
			for (int32 i = 0; i < 2 * 1; ++i)
				(&fc.txProbs8[0][0])[i] = p[i];
			for (int32 i = 0; i < 3; ++i)
				fc.skipProbs[i] = kVp9DefaultSkipProbs[i];
			for (int32 i = 0; i < 3; ++i)
				fc.nmvJoints[i] = kVp9DefaultNmvJoints[i];
			for (int32 c = 0; c < 2; ++c) {
				NkVp9NmvComponent &co = fc.nmvComps[c];
				co.sign = kVp9DefaultNmvSign[c];
				for (int32 i = 0; i < 10; ++i)
					co.classes[i] = kVp9DefaultNmvClasses[c][i];
				co.class0[0] = kVp9DefaultNmvClass0[c][0];
				for (int32 i = 0; i < 10; ++i)
					co.bits[i] = kVp9DefaultNmvBits[c][i];
				for (int32 i = 0; i < 2; ++i)
					for (int32 j = 0; j < 3; ++j)
						co.class0Fr[i][j] = kVp9DefaultNmvClass0Fr[c][i][j];
				for (int32 i = 0; i < 3; ++i)
					co.fr[i] = kVp9DefaultNmvFr[c][i];
				co.class0Hp = kVp9DefaultNmvClass0Hp[c];
				co.hp = kVp9DefaultNmvHp[c];
			}
		}

		bool NkVp9Decoder::ParseCompressedHeader(const uint8 *data, usize size, const NkVp9FrameHeader &hdr,
												 NkVp9FrameContext &fc, NkVp9CompressedHeader &out) {
			if (data == nullptr || size == 0)
				return false;
			NkVp8BoolDecoder bd(data, size);
			// ⚠ VP9 (vpx_reader_init) : UN BIT MARQUEUR est lu à l'init et doit valoir 0
			// — c'est LA différence d'amorçage avec le bool decoder VP8 (aucun marqueur).
			if (bd.GetFlag() != 0)
				return false;

			// tx_mode (§6.3.1) : 2 bits, +1 bit si ALLOW_32X32 (lossless → ONLY_4X4).
			int32 txMode = 0;
			if (!hdr.lossless) {
				txMode = (int32)bd.GetLiteral(2);
				if (txMode == 3)
					txMode += bd.GetFlag();
			}
			out.txMode = txMode;

			// tx probs (TX_MODE_SELECT) : p8x8 PUIS p16x16 PUIS p32x32 (read_tx_mode_probs).
			if (txMode == 4) {
				for (int32 i = 0; i < 2; ++i)
					for (int32 j = 0; j < 1; ++j)
						DiffUpdateProb(bd, fc.txProbs8[i][j]);
				for (int32 i = 0; i < 2; ++i)
					for (int32 j = 0; j < 2; ++j)
						DiffUpdateProb(bd, fc.txProbs16[i][j]);
				for (int32 i = 0; i < 2; ++i)
					for (int32 j = 0; j < 3; ++j)
						DiffUpdateProb(bd, fc.txProbs32[i][j]);
			}

			// coef probs (§6.3.2) : pour chaque taille de transformée ≤ max(txMode), un
			// flag de mise à jour puis les deltas ([plane][ref][bande][ctx][3 nœuds] —
			// la bande 0 n'a que 3 contextes).
			static const int32 kTxModeToBiggestTxSize[5] = {0, 1, 2, 3, 3};
			const int32 maxTxSize = kTxModeToBiggestTxSize[txMode];
			for (int32 ts = 0; ts <= maxTxSize; ++ts) {
				if (!bd.GetFlag())
					continue;
				for (int32 i = 0; i < 2; ++i)
					for (int32 j = 0; j < 2; ++j)
						for (int32 k = 0; k < 6; ++k) {
							const int32 nCtx = (k == 0) ? 3 : 6;
							for (int32 l = 0; l < nCtx; ++l)
								for (int32 m = 0; m < 3; ++m)
									DiffUpdateProb(bd, fc.coefProbs[ts][i][j][k][l][m]);
						}
			}

			// skip probs.
			for (int32 k = 0; k < 3; ++k)
				DiffUpdateProb(bd, fc.skipProbs[k]);

			out.referenceMode = NK_Vp9ReferenceMode_Single_Reference;
			const bool intraOnlyFrame = (hdr.frameType == NK_Vp9FrameType_Key_Frame) || hdr.intraOnly;
			if (!intraOnlyFrame) {
				// inter modes.
				for (int32 i = 0; i < 7; ++i)
					for (int32 j = 0; j < 3; ++j)
						DiffUpdateProb(bd, fc.interModeProbs[i][j]);
				// filtre switchable.
				if (hdr.interpFilter == NK_Vp9InterpFilter_Switchable)
					for (int32 i = 0; i < 4; ++i)
						for (int32 j = 0; j < 2; ++j)
							DiffUpdateProb(bd, fc.switchableInterpProb[i][j]);
				// intra/inter.
				for (int32 i = 0; i < 4; ++i)
					DiffUpdateProb(bd, fc.intraInterProb[i]);
				// reference mode : compound possible ssi les sign bias divergent.
				const bool compAllowed = (hdr.refFrameSignBias[1] != hdr.refFrameSignBias[0]) ||
										 (hdr.refFrameSignBias[2] != hdr.refFrameSignBias[0]);
				int32 refMode = NK_Vp9ReferenceMode_Single_Reference;
				if (compAllowed) {
					if (bd.GetFlag())
						refMode = bd.GetFlag() ? NK_Vp9ReferenceMode_Select : NK_Vp9ReferenceMode_Compound_Reference;
				}
				out.referenceMode = refMode;
				if (refMode == NK_Vp9ReferenceMode_Select)
					for (int32 i = 0; i < 5; ++i)
						DiffUpdateProb(bd, fc.compInterProb[i]);
				if (refMode != NK_Vp9ReferenceMode_Compound_Reference)
					for (int32 i = 0; i < 5; ++i) {
						DiffUpdateProb(bd, fc.singleRefProb[i][0]);
						DiffUpdateProb(bd, fc.singleRefProb[i][1]);
					}
				if (refMode != NK_Vp9ReferenceMode_Single_Reference)
					for (int32 i = 0; i < 5; ++i)
						DiffUpdateProb(bd, fc.compRefProb[i]);
				// modes Y.
				for (int32 j = 0; j < 4; ++j)
					for (int32 i = 0; i < 9; ++i)
						DiffUpdateProb(bd, fc.yModeProb[j][i]);
				// partitions.
				for (int32 j = 0; j < 16; ++j)
					for (int32 i = 0; i < 3; ++i)
						DiffUpdateProb(bd, fc.partitionProb[j][i]);
				// vecteurs de mouvement (read_mv_probs) : joints, puis par composante
				// sign/classes/class0/bits, puis par composante class0_fr/fr, puis hp.
				MvUpdateProbs(bd, fc.nmvJoints, 3);
				for (int32 c = 0; c < 2; ++c) {
					NkVp9NmvComponent &co = fc.nmvComps[c];
					MvUpdateProbs(bd, &co.sign, 1);
					MvUpdateProbs(bd, co.classes, 10);
					MvUpdateProbs(bd, co.class0, 1);
					MvUpdateProbs(bd, co.bits, 10);
				}
				for (int32 c = 0; c < 2; ++c) {
					NkVp9NmvComponent &co = fc.nmvComps[c];
					for (int32 j = 0; j < 2; ++j)
						MvUpdateProbs(bd, co.class0Fr[j], 3);
					MvUpdateProbs(bd, co.fr, 3);
				}
				if (hdr.allowHighPrecisionMv) {
					for (int32 c = 0; c < 2; ++c) {
						MvUpdateProbs(bd, &fc.nmvComps[c].class0Hp, 1);
						MvUpdateProbs(bd, &fc.nmvComps[c].hp, 1);
					}
				}
			}

			// Le bool decoder précharge 2 octets : un overread ≤ 2 est structurel,
			// davantage = désalignement du parse.
			return bd.overreadBytes <= 2;
		}

		namespace {
			// =============================================================
			// ADAPTATION BACKWARD DES PROBABILITÉS (§8.4) — vp9_adapt_coef_probs /
			// vp9_adapt_mode_probs / vp9_adapt_mv_probs + vp9_setup_past_independence.
			// Sans ceci, chaque trame INTER repart des probabilités PAR DÉFAUT au lieu
			// d'hériter de celles adaptées sur la trame précédente (persistées dans
			// NkVp9EntropyState::frameContexts[frame_context_idx]) — bug diagnostiqué
			// par trace croisée avec vpxdec instrumenté (désync bitstream dès la 1re
			// trame inter, sur un token de coefficient dont la proba n'était PAS
			// re-mise à jour par l'en-tête de CETTE trame).
			// =============================================================

			// get_prob/get_binary_prob/weighted_prob/merge_probs (vpx_dsp/prob.h).
			uint8 GetProb(uint32 num, uint32 den) {
				const int32 p = (int32)(((uint64)num * 256 + (den >> 1)) / den);
				const int32 clipped = p | ((255 - p) >> 23) | (p == 0);
				return (uint8)clipped;
			}

			uint8 GetBinaryProb(uint32 n0, uint32 n1) {
				const uint32 den = n0 + n1;
				if (den == 0)
					return 128;
				return GetProb(n0, den);
			}

			uint8 WeightedProb(int32 p1, int32 p2, int32 factor) {
				return (uint8)((p1 * (256 - factor) + p2 * factor + 128) >> 8);
			}

			uint8 MergeProbs(uint8 preProb, const uint32 ct[2], uint32 countSat, uint32 maxUpdateFactor) {
				const uint8 prob = GetBinaryProb(ct[0], ct[1]);
				const uint32 count = IMin(ct[0] + ct[1], countSat);
				const uint32 factor = maxUpdateFactor * count / countSat;
				return WeightedProb(preProb, prob, (int32)factor);
			}

			// mode_mv_merge_probs + count_to_update_factor (MODE_MV_COUNT_SAT=20).
			const int32 kCountToUpdateFactor[21] = {0,	6,	12, 19, 25, 32,	 38,  44,  51,	57, 64,
													70, 76, 83, 89, 96, 102, 108, 115, 121, 128};

			uint8 ModeMvMergeProbs(uint8 preProb, const uint32 ct[2]) {
				const uint32 den = ct[0] + ct[1];
				if (den == 0)
					return preProb;
				const uint32 count = IMin(den, 20u);
				const int32 factor = kCountToUpdateFactor[count];
				const uint8 prob = GetProb(ct[0], den);
				return WeightedProb(preProb, prob, factor);
			}

			// vpx_tree_merge_probs (générique, récursif sur un arbre vpx_tree).
			uint32 TreeMergeProbsImpl(int32 i, const nk_int8 *tree, const uint8 *preProbs, const uint32 *counts,
									  uint8 *probs) {
				const int32 l = tree[i];
				const uint32 leftCount = (l <= 0) ? counts[-l] : TreeMergeProbsImpl(l, tree, preProbs, counts, probs);
				const int32 r = tree[i + 1];
				const uint32 rightCount = (r <= 0) ? counts[-r] : TreeMergeProbsImpl(r, tree, preProbs, counts, probs);
				const uint32 ct[2] = {leftCount, rightCount};
				probs[i >> 1] = ModeMvMergeProbs(preProbs[i >> 1], ct);
				return leftCount + rightCount;
			}

			void TreeMergeProbs(const nk_int8 *tree, const uint8 *preProbs, const uint32 *counts, uint8 *probs) {
				TreeMergeProbsImpl(0, tree, preProbs, counts, probs);
			}

			// tx_counts_to_branch_counts_{8x8,16x16,32x32} : les comptes bruts par
			// taille sont convertis en comptes de branche binaires de la cascade de
			// bits séquentielle (read_selected_tx_size), PAS un vpx_tree générique.
			void TxCountsToBranchCounts8x8(const uint32 counts[2], uint32 branchCt[1][2]) {
				branchCt[0][0] = counts[0];
				branchCt[0][1] = counts[1];
			}

			void TxCountsToBranchCounts16x16(const uint32 counts[3], uint32 branchCt[2][2]) {
				branchCt[0][0] = counts[0];
				branchCt[0][1] = counts[1] + counts[2];
				branchCt[1][0] = counts[1];
				branchCt[1][1] = counts[2];
			}

			void TxCountsToBranchCounts32x32(const uint32 counts[4], uint32 branchCt[3][2]) {
				branchCt[0][0] = counts[0];
				branchCt[0][1] = counts[1] + counts[2] + counts[3];
				branchCt[1][0] = counts[1];
				branchCt[1][1] = counts[2] + counts[3];
				branchCt[2][0] = counts[2];
				branchCt[2][1] = counts[3];
			}

			// adapt_coef_probs (vp9_entropy.c) : une taille de transformée.
			void MergeCoefProbsForTx(NkVp9FrameContext &fc, const NkVp9FrameContext &preFc,
									 const NkVp9FrameCounts &counts, int32 txSize, uint32 countSat,
									 uint32 updateFactor) {
				for (int32 i = 0; i < 2; ++i)			// plane type
					for (int32 j = 0; j < 2; ++j)		// ref (0=intra,1=inter)
						for (int32 k = 0; k < 6; ++k) { // bande
							const int32 nCtx = (k == 0) ? 3 : 6;
							for (int32 l = 0; l < nCtx; ++l) {
								const uint32 n0 = counts.coef[txSize][i][j][k][l][0];
								const uint32 n1 = counts.coef[txSize][i][j][k][l][1];
								const uint32 n2 = counts.coef[txSize][i][j][k][l][2];
								const uint32 neob = counts.coef[txSize][i][j][k][l][3];
								const uint32 eobCount = counts.eobBranch[txSize][i][j][k][l];
								const uint32 branchCt[3][2] = {{neob, eobCount - neob}, {n0, n1 + n2}, {n1, n2}};
								for (int32 m = 0; m < 3; ++m)
									fc.coefProbs[txSize][i][j][k][l][m] = MergeProbs(
										preFc.coefProbs[txSize][i][j][k][l][m], branchCt[m], countSat, updateFactor);
							}
						}
			}

			// vp9_adapt_coef_probs : s'applique MÊME sur une trame intra-only (contrairement
			// à mode/mv). `intraOnly` = trame COURANTE ; `lastFrameWasKey` = trame PRÉCÉDENTE.
			void AdaptCoefProbs(NkVp9FrameContext &fc, const NkVp9FrameContext &preFc, const NkVp9FrameCounts &counts,
								bool intraOnly, bool lastFrameWasKey) {
				const uint32 countSat = 24;
				const uint32 updateFactor = (!intraOnly && lastFrameWasKey) ? 128 : 112;
				for (int32 t = 0; t < 4; ++t)
					MergeCoefProbsForTx(fc, preFc, counts, t, countSat, updateFactor);
			}

			// vp9_adapt_mode_probs : SEULEMENT si !frame_is_intra_only(cm) (appelant).
			void AdaptModeProbs(NkVp9FrameContext &fc, const NkVp9FrameContext &preFc, const NkVp9FrameCounts &counts,
								int32 txMode, int32 interpFilterHdr) {
				for (int32 i = 0; i < 4; ++i)
					fc.intraInterProb[i] = ModeMvMergeProbs(preFc.intraInterProb[i], counts.intraInter[i]);
				for (int32 i = 0; i < 5; ++i)
					fc.compInterProb[i] = ModeMvMergeProbs(preFc.compInterProb[i], counts.compInter[i]);
				for (int32 i = 0; i < 5; ++i)
					fc.compRefProb[i] = ModeMvMergeProbs(preFc.compRefProb[i], counts.compRef[i]);
				for (int32 i = 0; i < 5; ++i)
					for (int32 j = 0; j < 2; ++j)
						fc.singleRefProb[i][j] = ModeMvMergeProbs(preFc.singleRefProb[i][j], counts.singleRef[i][j]);

				for (int32 i = 0; i < 7; ++i)
					TreeMergeProbs(kVp9InterModeTree, preFc.interModeProbs[i], counts.interMode[i],
								   fc.interModeProbs[i]);
				for (int32 i = 0; i < 4; ++i)
					TreeMergeProbs(kVp9IntraModeTree, preFc.yModeProb[i], counts.yMode[i], fc.yModeProb[i]);
				for (int32 i = 0; i < 10; ++i)
					TreeMergeProbs(kVp9IntraModeTree, preFc.uvModeProb[i], counts.uvMode[i], fc.uvModeProb[i]);
				for (int32 i = 0; i < 16; ++i)
					TreeMergeProbs(kVp9PartitionTree, preFc.partitionProb[i], counts.partition[i], fc.partitionProb[i]);

				if (interpFilterHdr == 4) { // SWITCHABLE
					for (int32 i = 0; i < 4; ++i)
						TreeMergeProbs(kVp9SwitchableInterpTree, preFc.switchableInterpProb[i],
									   counts.switchableInterp[i], fc.switchableInterpProb[i]);
				}

				if (txMode == 4) { // TX_MODE_SELECT
					for (int32 i = 0; i < 2; ++i) {
						uint32 b8[1][2];
						TxCountsToBranchCounts8x8(counts.txP8x8[i], b8);
						fc.txProbs8[i][0] = ModeMvMergeProbs(preFc.txProbs8[i][0], b8[0]);

						uint32 b16[2][2];
						TxCountsToBranchCounts16x16(counts.txP16x16[i], b16);
						for (int32 j = 0; j < 2; ++j)
							fc.txProbs16[i][j] = ModeMvMergeProbs(preFc.txProbs16[i][j], b16[j]);

						uint32 b32[3][2];
						TxCountsToBranchCounts32x32(counts.txP32x32[i], b32);
						for (int32 j = 0; j < 3; ++j)
							fc.txProbs32[i][j] = ModeMvMergeProbs(preFc.txProbs32[i][j], b32[j]);
					}
				}
				for (int32 i = 0; i < 3; ++i)
					fc.skipProbs[i] = ModeMvMergeProbs(preFc.skipProbs[i], counts.skip[i]);
			}

			// vp9_adapt_mv_probs : SEULEMENT si !frame_is_intra_only(cm) (appelant).
			void AdaptMvProbs(NkVp9FrameContext &fc, const NkVp9FrameContext &preFc, const NkVp9FrameCounts &counts,
							  bool allowHp) {
				TreeMergeProbs(kVp9MvJointTree, preFc.nmvJoints, counts.mvJoints, fc.nmvJoints);
				for (int32 i = 0; i < 2; ++i) {
					NkVp9NmvComponent &comp = fc.nmvComps[i];
					const NkVp9NmvComponent &preComp = preFc.nmvComps[i];
					const NkVp9NmvComponentCounts &c = counts.mvComps[i];

					const uint32 signCt[2] = {c.sign[0], c.sign[1]};
					comp.sign = ModeMvMergeProbs(preComp.sign, signCt);
					TreeMergeProbs(kVp9MvClassTree, preComp.classes, c.classes, comp.classes);
					TreeMergeProbs(kVp9MvClass0Tree, preComp.class0, c.class0, comp.class0);
					for (int32 j = 0; j < 10; ++j) {
						const uint32 ct[2] = {c.bits[j][0], c.bits[j][1]};
						comp.bits[j] = ModeMvMergeProbs(preComp.bits[j], ct);
					}
					for (int32 j = 0; j < 2; ++j)
						TreeMergeProbs(kVp9MvFrTree, preComp.class0Fr[j], c.class0Fr[j], comp.class0Fr[j]);
					TreeMergeProbs(kVp9MvFrTree, preComp.fr, c.fr, comp.fr);
					if (allowHp) {
						const uint32 hp0Ct[2] = {c.class0Hp[0], c.class0Hp[1]};
						comp.class0Hp = ModeMvMergeProbs(preComp.class0Hp, hp0Ct);
						const uint32 hpCt[2] = {c.hp[0], c.hp[1]};
						comp.hp = ModeMvMergeProbs(preComp.hp, hpCt);
					}
				}
			}

			// vp9_setup_past_independence (partie contexte d'entropie seulement — les
			// deltas de loop filter/segmentation sont déjà relus intégralement depuis
			// l'en-tête à chaque trame, cf. ReadLoopFilter/ReadSegmentation). Appelé
			// SEULEMENT si intra-only || error-resilient (sinon reset_frame_context
			// n'est même pas censé être pris en compte).
			void SetupPastIndependence(NkVp9EntropyState &entropy, const NkVp9FrameHeader &hdr) {
				NkVp9FrameContext def;
				NkVp9Decoder::InitDefaultFrameContext(def);
				const bool intraOnly = (hdr.frameType == NK_Vp9FrameType_Key_Frame) || hdr.intraOnly;
				if (intraOnly || hdr.errorResilient || hdr.resetFrameContext == 3) {
					for (int32 i = 0; i < 4; ++i)
						entropy.frameContexts[i] = def;
				} else if (hdr.resetFrameContext == 2) {
					entropy.frameContexts[hdr.frameContextIdx] = def;
				}
				// La carte de segmentation (last_frame_seg_map/current_frame_seg_map côté
				// libvpx) est remise à zéro INCONDITIONNELLEMENT dès que cette fonction
				// s'exécute (intra-only || error-resilient) — PAS soumise à resetFrameContext,
				// contrairement aux frame_contexts ci-dessus. Un vecteur vide = « indisponible »
				// pour DecGetSegmentId/CopySegmentId (fallback 0), équivalent au memset(0).
				if (intraOnly || hdr.errorResilient) {
					entropy.lastFrameSegMap.Resize(0);
					entropy.segAbsDelta = false;
					for (int32 i = 0; i < 8; ++i)
						for (int32 j = 0; j < 4; ++j) {
							entropy.segFeatureEnabled[i][j] = false;
							entropy.segFeatureData[i][j] = 0;
						}
					// set_default_lf_deltas (mêmes valeurs par défaut que le struct header).
					entropy.lfRefDeltas[0] = 1;
					entropy.lfRefDeltas[1] = 0;
					entropy.lfRefDeltas[2] = -1;
					entropy.lfRefDeltas[3] = -1;
					entropy.lfModeDeltas[0] = 0;
					entropy.lfModeDeltas[1] = 0;
				}
			}

			// setup_segmentation ne réécrit segAbsDelta/segFeatureEnabled/segFeatureData QUE
			// si segUpdateData est vrai — sinon ces champs restent aux valeurs par défaut du
			// struct fraîchement construit (0/faux), alors qu'ils doivent PERSISTER depuis la
			// dernière trame qui les a signalés (comme lfRefDeltas mais pour les features de
			// segment). À appeler après ParseUncompressedHeader + SetupPastIndependence, avant
			// tout usage de hdr.segFeature*.
			void SyncSegmentFeatures(NkVp9FrameHeader &hdr, NkVp9EntropyState &entropy) {
				if (!hdr.segEnabled)
					return;
				if (hdr.segUpdateData) {
					entropy.segAbsDelta = hdr.segAbsDelta;
					for (int32 i = 0; i < 8; ++i)
						for (int32 j = 0; j < 4; ++j) {
							entropy.segFeatureEnabled[i][j] = hdr.segFeatureEnabled[i][j];
							entropy.segFeatureData[i][j] = hdr.segFeatureData[i][j];
						}
				} else {
					hdr.segAbsDelta = entropy.segAbsDelta;
					for (int32 i = 0; i < 8; ++i)
						for (int32 j = 0; j < 4; ++j) {
							hdr.segFeatureEnabled[i][j] = entropy.segFeatureEnabled[i][j];
							hdr.segFeatureData[i][j] = entropy.segFeatureData[i][j];
						}
				}
			}

			// Symétrique de SyncSegmentFeatures pour les deltas de loop filter — granularité
			// PAR ENTRÉE (contrairement à segUpdateData qui est global) : chaque delta lu
			// cette trame (lfXxxDeltaUpdated[i]) écrase l'état persistant ; chaque delta NON
			// lu restaure depuis l'état persistant (au lieu de rester au défaut struct).
			void SyncLoopFilterDeltas(NkVp9FrameHeader &hdr, NkVp9EntropyState &entropy) {
				for (int32 i = 0; i < 4; ++i) {
					if (hdr.lfRefDeltaUpdated[i])
						entropy.lfRefDeltas[i] = hdr.lfRefDeltas[i];
					else
						hdr.lfRefDeltas[i] = entropy.lfRefDeltas[i];
				}
				for (int32 i = 0; i < 2; ++i) {
					if (hdr.lfModeDeltaUpdated[i])
						entropy.lfModeDeltas[i] = hdr.lfModeDeltas[i];
					else
						hdr.lfModeDeltas[i] = entropy.lfModeDeltas[i];
				}
			}
		} // namespace

		namespace {
			// Corps commun briques 3-4 : parse (img == nullptr) ou reconstruction.
			bool ParseOrDecodeKeyContent(const uint8 *tileData, usize tileSize, const NkVp9FrameHeader &hdr,
										 const NkVp9FrameContext &fc, const NkVp9CompressedHeader &chdr,
										 NkVp9Decoder::NkTileParseStats &stats, NkVp9Image *img,
										 bool applyLoopFilter = true, NkVp9FrameCounts *counts = nullptr,
										 const uint8 *lastSegMap = nullptr, NkVector<uint8> *outSegMap = nullptr) {
				stats = NkVp9Decoder::NkTileParseStats{};
				if (tileData == nullptr || tileSize == 0 || hdr.width <= 0 || hdr.height <= 0)
					return false;
				if (hdr.frameType != NK_Vp9FrameType_Key_Frame && !hdr.intraOnly)
					return false; // intra seulement (l'inter = briques suivantes)

				NkFrameParseState st;
				st.hdr = &hdr;
				st.fc = &fc;
				st.miCols = (hdr.width + 7) >> 3;
				st.miRows = (hdr.height + 7) >> 3;
				st.sbCols = (st.miCols + 7) >> 3;
				st.txMode = chdr.txMode;

				if (img != nullptr) {
					// Buffers de sortie I420 + tables de déquantification par segment.
					// ⚠ MARGE de 64 px à droite et en bas : les blocs PARTIELS des bords
					// écrivent leur emprise COMPLÈTE (prédiction pleine taille, normatif —
					// libvpx alloue pareil des bordures) ; sans marge, un bloc du bord
					// droit déborde du stride et écrase la bande gauche de la rangée
					// suivante. La marge n'est jamais LUE (les chemins de bord répliquent
					// via frameW/frameH), elle absorbe seulement les écritures.
					img->width = hdr.width;
					img->height = hdr.height;
					img->uvWidth = (hdr.width + hdr.subsamplingX) >> hdr.subsamplingX;
					img->uvHeight = (hdr.height + hdr.subsamplingY) >> hdr.subsamplingY;
					img->yStride = hdr.width + 64;
					img->uvStride = img->uvWidth + 64;
					img->y.Resize((usize)img->yStride * (usize)(img->height + 64));
					img->u.Resize((usize)img->uvStride * (usize)(img->uvHeight + 64));
					img->v.Resize((usize)img->uvStride * (usize)(img->uvHeight + 64));
					st.planes[0] = img->y.Data();
					st.planes[1] = img->u.Data();
					st.planes[2] = img->v.Data();
					st.planeStride[0] = img->yStride;
					st.planeStride[1] = st.planeStride[2] = img->uvStride;
					st.planeW[0] = img->width;
					st.planeH[0] = img->height;
					st.planeW[1] = st.planeW[2] = img->uvWidth;
					st.planeH[1] = st.planeH[2] = img->uvHeight;
					// get_qindex + vp9_dc/ac_quant par segment (ALT_Q = feature 0).
					for (int32 s = 0; s < 8; ++s) {
						int32 q = hdr.baseQIdx;
						if (hdr.segEnabled && hdr.segFeatureEnabled[s][0]) {
							const int32 data = hdr.segFeatureData[s][0];
							q = hdr.segAbsDelta ? data : hdr.baseQIdx + data;
							q = q < 0 ? 0 : (q > 255 ? 255 : q);
						}
						auto ClampQ = [](int32 v) {
							// Borne entre 0 et 255.
							return v < 0 ? 0 : (v > 255 ? 255 : v);
						};
						st.yDequant[s][0] = kVp9DcQLookup[ClampQ(q + hdr.deltaQYDc)];
						st.yDequant[s][1] = kVp9AcQLookup[q];
						st.uvDequant[s][0] = kVp9DcQLookup[ClampQ(q + hdr.deltaQUvDc)];
						st.uvDequant[s][1] = kVp9AcQLookup[ClampQ(q + hdr.deltaQUvAc)];
					}
				}

				const int32 miAligned = st.sbCols * kMiBlockSize;
				st.mi = (NkMiCell *)memory::NkAlloc((size_t)st.miRows * (size_t)st.miCols * sizeof(NkMiCell));
				st.aboveSegCtx = (uint8 *)memory::NkAlloc((size_t)miAligned);
				st.currentSegMap = (uint8 *)memory::NkAlloc((size_t)st.miRows * (size_t)st.miCols);
				for (int32 p = 0; p < 3; ++p)
					st.aboveEntCtx[p] = (uint8 *)memory::NkAlloc((size_t)miAligned * 2);
				if (!st.mi || !st.aboveSegCtx || !st.currentSegMap || !st.aboveEntCtx[0] || !st.aboveEntCtx[1] ||
					!st.aboveEntCtx[2]) {
					memory::NkFree(st.mi);
					memory::NkFree(st.aboveSegCtx);
					memory::NkFree(st.currentSegMap);
					for (int32 p = 0; p < 3; ++p)
						memory::NkFree(st.aboveEntCtx[p]);
					return false;
				}
				for (int32 i = 0; i < st.miRows * st.miCols; ++i) {
					st.mi[i] = NkMiCell{};
					st.currentSegMap[i] = 0;
				}
				for (int32 i = 0; i < miAligned; ++i)
					st.aboveSegCtx[i] = 0;
				for (int32 p = 0; p < 3; ++p)
					for (int32 i = 0; i < miAligned * 2; ++i)
						st.aboveEntCtx[p][i] = 0;
				st.stats = &stats;
				st.counts = counts;
				st.lastSegMap = lastSegMap;

				const int32 tileCols = 1 << hdr.tileColsLog2;
				const int32 tileRows = 1 << hdr.tileRowsLog2;
				const int32 sbRows = (st.miRows + 7) >> 3;

				// get_tile_offset : min(((idx * sbDim) >> log2) << 3, miDim).
				auto TileOffset = [](int32 idx, int32 sbDim, int32 log2, int32 miDim) -> int32 {
					const int32 off = ((idx * sbDim) >> log2) << 3;
					return off < miDim ? off : miDim;
				};

				bool ok = true;
				const uint8 *p = tileData;
				usize remaining = tileSize;
				for (int32 tr = 0; tr < tileRows && ok; ++tr) {
					const int32 miRowStart = TileOffset(tr, sbRows, hdr.tileRowsLog2, st.miRows);
					const int32 miRowEnd = TileOffset(tr + 1, sbRows, hdr.tileRowsLog2, st.miRows);
					for (int32 tc = 0; tc < tileCols && ok; ++tc) {
						const bool last = (tr == tileRows - 1) && (tc == tileCols - 1);
						usize sz = remaining;
						if (!last) {
							if (remaining < 4) {
								ok = false;
								break;
							}
							sz = ((usize)p[0] << 24) | ((usize)p[1] << 16) | ((usize)p[2] << 8) | (usize)p[3];
							p += 4;
							remaining -= 4;
							if (sz > remaining) {
								ok = false;
								break;
							}
						}
						st.tileMiColStart = TileOffset(tc, st.sbCols, hdr.tileColsLog2, st.miCols);
						st.tileMiColEnd = TileOffset(tc + 1, st.sbCols, hdr.tileColsLog2, st.miCols);

						NkVp8BoolDecoder bd(p, sz);
						if (bd.GetFlag() != 0) { // bit marqueur (vpx_reader_init)
							ok = false;
							break;
						}
						for (int32 miRow = miRowStart; miRow < miRowEnd && ok; miRow += kMiBlockSize) {
							// Nouvelle rangée de superblocs : contextes gauche à zéro.
							for (int32 q = 0; q < 3; ++q)
								for (int32 i = 0; i < 16; ++i)
									st.leftEntCtx[q][i] = 0;
							for (int32 i = 0; i < 8; ++i)
								st.leftSegCtx[i] = 0;
							for (int32 miCol = st.tileMiColStart; miCol < st.tileMiColEnd; miCol += kMiBlockSize)
								DecodePartition(bd, st, miRow, miCol, kBlock64x64, 4);
						}
						// Consommation EXACTE : pré-chargement de 2 octets toléré.
						if (bd.overreadBytes > 2 || bd.pos < sz) {
							ok = false;
						}
						if (bd.overreadBytes > stats.maxOverread)
							stats.maxOverread = bd.overreadBytes;
						++stats.tiles;
						p += sz;
						remaining -= sz;
					}
				}

				// BRIQUE 5 : loop filter sur la trame reconstruite (grille mi encore vivante).
				if (ok && img != nullptr && applyLoopFilter)
					LoopFilterFrame(st);

				if (ok && outSegMap != nullptr) {
					outSegMap->Resize((usize)st.miRows * (usize)st.miCols);
					for (int32 i = 0; i < st.miRows * st.miCols; ++i)
						(*outSegMap)[i] = st.currentSegMap[i];
				}

				memory::NkFree(st.mi);
				memory::NkFree(st.aboveSegCtx);
				memory::NkFree(st.currentSegMap);
				for (int32 q = 0; q < 3; ++q)
					memory::NkFree(st.aboveEntCtx[q]);
				return ok;
			}

			// Regroupe l'état inter préparé par DecodeInterFrame (refs + probas dérivées)
			// avant l'appel au corps commun de parcours des tiles.
			struct NkInterFrameCtx {
					const uint8 *refPlanes[3][3] = {{nullptr}};
					int32 refStride[3][3] = {{0}};
					int32 signBias[4] = {0, 0, 0, 0};
					int32 compFixedRef = 0, compVarRef[2] = {0, 0};
					int32 referenceMode = 0;
					bool allowHighPrecisionMv = false;
					int32 interpFilterHdr = 4;
					bool usePrevFrameMvs = false;
					const NkVp9MvRef *prevMvs = nullptr;
			};

			// Corps commun brique 6 : parse+reconstruit une trame INTER (miroir de
			// ParseOrDecodeKeyContent). `img==nullptr` : parse seul (validation
			// consommation, pas encore utilisé par un harnais dédié mais réutilisable).
			bool ParseOrDecodeInterContent(const uint8 *tileData, usize tileSize, const NkVp9FrameHeader &hdr,
										   const NkVp9FrameContext &fc, const NkVp9CompressedHeader &chdr,
										   const NkInterFrameCtx &ictx, NkVp9Decoder::NkTileParseStats &stats,
										   NkVp9Image *img, bool applyLoopFilter = true,
										   NkVp9FrameCounts *counts = nullptr,
										   NkVector<NkVp9MvRef> *outMvGrid = nullptr, const uint8 *lastSegMap = nullptr,
										   NkVector<uint8> *outSegMap = nullptr) {
				stats = NkVp9Decoder::NkTileParseStats{};
				if (tileData == nullptr || tileSize == 0 || hdr.width <= 0 || hdr.height <= 0)
					return false;
				if (hdr.frameType == NK_Vp9FrameType_Key_Frame || hdr.intraOnly)
					return false; // trames clés/intra-only = ParseOrDecodeKeyContent

				NkFrameParseState st;
				st.hdr = &hdr;
				st.fc = &fc;
				st.miCols = (hdr.width + 7) >> 3;
				st.miRows = (hdr.height + 7) >> 3;
				st.sbCols = (st.miCols + 7) >> 3;
				st.txMode = chdr.txMode;
				st.isInterFrame = true;
				for (int32 i = 0; i < 3; ++i) {
					for (int32 p = 0; p < 3; ++p) {
						st.refPlanes[i][p] = ictx.refPlanes[i][p];
						st.refStride[i][p] = ictx.refStride[i][p];
					}
					st.signBias[i + 1] = ictx.signBias[i + 1];
				}
				st.compFixedRef = ictx.compFixedRef;
				st.compVarRef[0] = ictx.compVarRef[0];
				st.compVarRef[1] = ictx.compVarRef[1];
				st.referenceMode = ictx.referenceMode;
				st.allowHighPrecisionMv = ictx.allowHighPrecisionMv;
				st.interpFilterHdr = ictx.interpFilterHdr;
				st.usePrevFrameMvs = ictx.usePrevFrameMvs;
				st.prevMvs = ictx.prevMvs;

				if (img != nullptr) {
					img->width = hdr.width;
					img->height = hdr.height;
					img->uvWidth = (hdr.width + hdr.subsamplingX) >> hdr.subsamplingX;
					img->uvHeight = (hdr.height + hdr.subsamplingY) >> hdr.subsamplingY;
					img->yStride = hdr.width + 64;
					img->uvStride = img->uvWidth + 64;
					img->y.Resize((usize)img->yStride * (usize)(img->height + 64));
					img->u.Resize((usize)img->uvStride * (usize)(img->uvHeight + 64));
					img->v.Resize((usize)img->uvStride * (usize)(img->uvHeight + 64));
					st.planes[0] = img->y.Data();
					st.planes[1] = img->u.Data();
					st.planes[2] = img->v.Data();
					st.planeStride[0] = img->yStride;
					st.planeStride[1] = st.planeStride[2] = img->uvStride;
					st.planeW[0] = img->width;
					st.planeH[0] = img->height;
					st.planeW[1] = st.planeW[2] = img->uvWidth;
					st.planeH[1] = st.planeH[2] = img->uvHeight;
					for (int32 s = 0; s < 8; ++s) {
						int32 q = hdr.baseQIdx;
						if (hdr.segEnabled && hdr.segFeatureEnabled[s][0]) {
							const int32 data = hdr.segFeatureData[s][0];
							q = hdr.segAbsDelta ? data : hdr.baseQIdx + data;
							q = q < 0 ? 0 : (q > 255 ? 255 : q);
						}
						auto ClampQ = [](int32 v) {
							// Borne entre 0 et 255.
							return v < 0 ? 0 : (v > 255 ? 255 : v);
						};
						st.yDequant[s][0] = kVp9DcQLookup[ClampQ(q + hdr.deltaQYDc)];
						st.yDequant[s][1] = kVp9AcQLookup[q];
						st.uvDequant[s][0] = kVp9DcQLookup[ClampQ(q + hdr.deltaQUvDc)];
						st.uvDequant[s][1] = kVp9AcQLookup[ClampQ(q + hdr.deltaQUvAc)];
					}
				}

				const int32 miAligned = st.sbCols * kMiBlockSize;
				st.mi = (NkMiCell *)memory::NkAlloc((size_t)st.miRows * (size_t)st.miCols * sizeof(NkMiCell));
				st.aboveSegCtx = (uint8 *)memory::NkAlloc((size_t)miAligned);
				st.currentSegMap = (uint8 *)memory::NkAlloc((size_t)st.miRows * (size_t)st.miCols);
				for (int32 p = 0; p < 3; ++p)
					st.aboveEntCtx[p] = (uint8 *)memory::NkAlloc((size_t)miAligned * 2);
				if (!st.mi || !st.aboveSegCtx || !st.currentSegMap || !st.aboveEntCtx[0] || !st.aboveEntCtx[1] ||
					!st.aboveEntCtx[2]) {
					memory::NkFree(st.mi);
					memory::NkFree(st.aboveSegCtx);
					memory::NkFree(st.currentSegMap);
					for (int32 p = 0; p < 3; ++p)
						memory::NkFree(st.aboveEntCtx[p]);
					return false;
				}
				for (int32 i = 0; i < st.miRows * st.miCols; ++i) {
					st.mi[i] = NkMiCell{};
					st.currentSegMap[i] = 0;
				}
				for (int32 i = 0; i < miAligned; ++i)
					st.aboveSegCtx[i] = 0;
				for (int32 p = 0; p < 3; ++p)
					for (int32 i = 0; i < miAligned * 2; ++i)
						st.aboveEntCtx[p][i] = 0;
				st.stats = &stats;
				st.counts = counts;
				st.lastSegMap = lastSegMap;

				const int32 tileCols = 1 << hdr.tileColsLog2;
				const int32 tileRows = 1 << hdr.tileRowsLog2;
				const int32 sbRows = (st.miRows + 7) >> 3;
				auto TileOffset = [](int32 idx, int32 sbDim, int32 log2, int32 miDim) -> int32 {
					const int32 off = ((idx * sbDim) >> log2) << 3;
					return off < miDim ? off : miDim;
				};

				bool ok = true;
				const uint8 *p = tileData;
				usize remaining = tileSize;
				for (int32 tr = 0; tr < tileRows && ok; ++tr) {
					const int32 miRowStart = TileOffset(tr, sbRows, hdr.tileRowsLog2, st.miRows);
					const int32 miRowEnd = TileOffset(tr + 1, sbRows, hdr.tileRowsLog2, st.miRows);
					for (int32 tc = 0; tc < tileCols && ok; ++tc) {
						const bool last = (tr == tileRows - 1) && (tc == tileCols - 1);
						usize sz = remaining;
						if (!last) {
							if (remaining < 4) {
								ok = false;
								break;
							}
							sz = ((usize)p[0] << 24) | ((usize)p[1] << 16) | ((usize)p[2] << 8) | (usize)p[3];
							p += 4;
							remaining -= 4;
							if (sz > remaining) {
								ok = false;
								break;
							}
						}
						st.tileMiColStart = TileOffset(tc, st.sbCols, hdr.tileColsLog2, st.miCols);
						st.tileMiColEnd = TileOffset(tc + 1, st.sbCols, hdr.tileColsLog2, st.miCols);

						NkVp8BoolDecoder bd(p, sz);
						if (bd.GetFlag() != 0) {
							ok = false;
							break;
						}
						for (int32 miRow = miRowStart; miRow < miRowEnd && ok; miRow += kMiBlockSize) {
							for (int32 q = 0; q < 3; ++q)
								for (int32 i = 0; i < 16; ++i)
									st.leftEntCtx[q][i] = 0;
							for (int32 i = 0; i < 8; ++i)
								st.leftSegCtx[i] = 0;
							for (int32 miCol = st.tileMiColStart; miCol < st.tileMiColEnd; miCol += kMiBlockSize)
								DecodePartition(bd, st, miRow, miCol, kBlock64x64, 4);
						}
						// Sur trame INTER, contrairement à une trame clé, l'encodeur peut
						// laisser un reliquat d'octets NON consommés en fin de tile (le
						// range coder n'a pas besoin de lire les derniers bits de bourrage
						// une fois tous les symboles décodés sans ambiguïté) — libvpx ne
						// valide d'ailleurs JAMAIS une consommation exacte par tile
						// (seul vpx_reader_has_error, équivalent à notre overreadBytes,
						// détecte une vraie corruption). Un sous-remplissage n'est donc
						// PAS une erreur ; seul un dépassement (overread) l'est.
						if (bd.overreadBytes > 2)
							ok = false;
						if (bd.overreadBytes > stats.maxOverread)
							stats.maxOverread = bd.overreadBytes;
						++stats.tiles;
						p += sz;
						remaining -= sz;
					}
				}

				if (ok && img != nullptr && applyLoopFilter)
					LoopFilterFrame(st);

				// Grille MV/ref de CETTE trame (pour use_prev_frame_mvs de la SUIVANTE) :
				// copie directe (même convention refFrame 0=intra/-1=aucune/1-3=LAST-ALTREF).
				if (ok && outMvGrid != nullptr) {
					outMvGrid->Resize((usize)st.miRows * (usize)st.miCols);
					for (int32 i = 0; i < st.miRows * st.miCols; ++i) {
						NkVp9MvRef &d = (*outMvGrid)[i];
						d.refFrame[0] = st.mi[i].refFrame[0];
						d.refFrame[1] = st.mi[i].refFrame[1];
						d.mvRow[0] = st.mi[i].mv[0].row;
						d.mvCol[0] = st.mi[i].mv[0].col;
						d.mvRow[1] = st.mi[i].mv[1].row;
						d.mvCol[1] = st.mi[i].mv[1].col;
					}
				}

				if (ok && outSegMap != nullptr) {
					outSegMap->Resize((usize)st.miRows * (usize)st.miCols);
					for (int32 i = 0; i < st.miRows * st.miCols; ++i)
						(*outSegMap)[i] = st.currentSegMap[i];
				}

				memory::NkFree(st.mi);
				memory::NkFree(st.aboveSegCtx);
				memory::NkFree(st.currentSegMap);
				for (int32 q = 0; q < 3; ++q)
					memory::NkFree(st.aboveEntCtx[q]);
				return ok;
			}
		} // namespace

		bool NkVp9Decoder::ParseKeyFrameContent(const uint8 *tileData, usize tileSize, const NkVp9FrameHeader &hdr,
												const NkVp9FrameContext &fc, const NkVp9CompressedHeader &chdr,
												NkTileParseStats &stats) {
			return ParseOrDecodeKeyContent(tileData, tileSize, hdr, fc, chdr, stats, nullptr);
		}

		bool NkVp9Decoder::DecodeKeyFrame(const uint8 *frame, usize size, NkVp9Image &out, NkVp9EntropyState &entropy,
										  NkTileParseStats *statsOut, bool applyLoopFilter) {
			NkVp9FrameHeader hdr;
			if (!ParseUncompressedHeader(frame, size, hdr))
				return false;
			if (hdr.showExistingFrame || (hdr.frameType != NK_Vp9FrameType_Key_Frame && !hdr.intraOnly))
				return false;
			const usize hdrBytes = (usize)hdr.uncompressedBytes + (usize)hdr.headerSizeBytes;
			if (hdrBytes >= size || hdr.headerSizeBytes <= 0)
				return false;

			// vp9_setup_past_independence : trame intra (clé/intra-only) → reset
			// systématique (voir la fonction pour le détail resetFrameContext).
			SetupPastIndependence(entropy, hdr);
			SyncSegmentFeatures(hdr, entropy);
			SyncLoopFilterDeltas(hdr, entropy);
			NkVp9FrameContext fc = entropy.frameContexts[hdr.frameContextIdx];

			NkVp9CompressedHeader chdr;
			if (!ParseCompressedHeader(frame + hdr.uncompressedBytes, (usize)hdr.headerSizeBytes, hdr, fc, chdr))
				return false;

			// Carte de segmentation persistée : n'est valide que si elle correspond aux
			// dimensions mi de CETTE trame (sinon indisponible → prédiction 0, cas normatif
			// d'un changement de résolution).
			const int32 miColsChk = (hdr.width + 7) >> 3, miRowsChk = (hdr.height + 7) >> 3;
			const uint8 *lastSegMap = (entropy.lastFrameSegMap.Size() == (usize)miRowsChk * (usize)miColsChk)
										  ? entropy.lastFrameSegMap.Data()
										  : nullptr;
			NkVector<uint8> outSegMap;

			NkVp9FrameCounts counts;
			NkTileParseStats stats;
			const bool ok = ParseOrDecodeKeyContent(frame + hdrBytes, size - hdrBytes, hdr, fc, chdr, stats, &out,
													applyLoopFilter, &counts, lastSegMap, &outSegMap);
			if (ok && hdr.segEnabled)
				entropy.lastFrameSegMap = outSegMap;

			if (ok && !hdr.errorResilient && !hdr.frameParallelDecoding) {
				// vp9_adapt_coef_probs s'applique MÊME sur les trames intra-only ; PAS
				// mode/mv (frame_is_intra_only == true ici, toujours). `preFc` = valeur
				// PERSISTÉE du slot (celle d'AVANT cette trame, inchangée par `fc` qui
				// est une copie locale) — la formule de merge ignore les mises à jour
				// forward de l'en-tête de CETTE trame (mêmes principes que libvpx).
				const NkVp9FrameContext preFc = entropy.frameContexts[hdr.frameContextIdx];
				AdaptCoefProbs(fc, preFc, counts, /*intraOnly=*/true, entropy.lastFrameWasKey);
			}
			if (hdr.refreshFrameContext)
				entropy.frameContexts[hdr.frameContextIdx] = fc;
			entropy.lastFrameWasKey = true;

			if (statsOut)
				*statsOut = stats;
			return ok;
		}

		void NkVp9RefBuffer::Build(const NkVp9Image &img, NkVp9RefBuffer &out) {
			const int32 B = kMcBorder;
			out.width = img.width;
			out.height = img.height;
			out.uvWidth = img.uvWidth;
			out.uvHeight = img.uvHeight;
			out.yStride = img.width + 2 * B;
			out.uvStride = img.uvWidth + 2 * B;
			out.yBuf.Resize((usize)out.yStride * (usize)(img.height + 2 * B));
			out.uBuf.Resize((usize)out.uvStride * (usize)(img.uvHeight + 2 * B));
			out.vBuf.Resize((usize)out.uvStride * (usize)(img.uvHeight + 2 * B));
			out.yOrigin = out.yBuf.Data() + B * out.yStride + B;
			out.uOrigin = out.uBuf.Data() + B * out.uvStride + B;
			out.vOrigin = out.vBuf.Data() + B * out.uvStride + B;

			auto Extend = [B](const uint8 *src, int32 srcStride, int32 w, int32 h, uint8 *origin, int32 dstStride) {
				for (int32 y = 0; y < h; ++y)
					for (int32 x = 0; x < w; ++x)
						origin[y * dstStride + x] = src[y * srcStride + x];
				for (int32 y = 0; y < h; ++y) {
					uint8 *row = origin + y * dstStride;
					const uint8 l = row[0], r = row[w - 1];
					for (int32 x = 1; x <= B; ++x) {
						row[-x] = l;
						row[w - 1 + x] = r;
					}
				}
				const uint8 *firstRow = origin - B;
				const uint8 *lastRow = origin + (h - 1) * dstStride - B;
				const int32 fullW = w + 2 * B;
				for (int32 i = 1; i <= B; ++i) {
					uint8 *top = origin - i * dstStride - B;
					uint8 *bot = origin + (h - 1 + i) * dstStride - B;
					for (int32 x = 0; x < fullW; ++x) {
						top[x] = firstRow[x];
						bot[x] = lastRow[x];
					}
				}
			};
			Extend(img.y.Data(), img.yStride, img.width, img.height, out.yOrigin, out.yStride);
			Extend(img.u.Data(), img.uvStride, img.uvWidth, img.uvHeight, out.uOrigin, out.uvStride);
			Extend(img.v.Data(), img.uvStride, img.uvWidth, img.uvHeight, out.vOrigin, out.uvStride);
		}

		bool NkVp9Decoder::DecodeInterFrame(const uint8 *frame, usize size, const NkVp9Image *refImages[3],
											NkVp9Image &out, NkVp9EntropyState &entropy, NkTileParseStats *statsOut,
											bool applyLoopFilter, bool usePrevFrameMvs, const NkVp9MvRef *prevMvs,
											NkVector<NkVp9MvRef> *outMvGrid) {
			// Dimensions héritées d'une réf (frame_size_with_refs) : on suppose que les 3
			// références partagent la même résolution (cas courant — un flux qui change
			// de résolution par référence est une fonctionnalité avancée non gérée) et
			// on fournit celle de LAST (refImages[0]) comme candidate d'héritage.
			const int32 guessW = refImages[0] ? refImages[0]->width : 0;
			const int32 guessH = refImages[0] ? refImages[0]->height : 0;
			NkVp9FrameHeader hdr;
			if (!ParseUncompressedHeader(frame, size, hdr, guessW, guessH))
				return false;
			if (hdr.showExistingFrame || hdr.frameType == NK_Vp9FrameType_Key_Frame || hdr.intraOnly)
				return false;
			if (hdr.width <= 0 || hdr.height <= 0)
				return false; // taille héritée non résolue (sentinelle négative)
			const usize hdrBytes = (usize)hdr.uncompressedBytes + (usize)hdr.headerSizeBytes;
			if (hdrBytes >= size || hdr.headerSizeBytes <= 0)
				return false;

			// vp9_setup_past_independence : une trame INTER normale (ni intra-only, ni
			// error-resilient) ne déclenche AUCUN reset — le slot garde son adaptation.
			SetupPastIndependence(entropy, hdr);
			SyncSegmentFeatures(hdr, entropy);
			SyncLoopFilterDeltas(hdr, entropy);
			NkVp9FrameContext fc = entropy.frameContexts[hdr.frameContextIdx];

			NkVp9CompressedHeader chdr;
			if (!ParseCompressedHeader(frame + hdr.uncompressedBytes, (usize)hdr.headerSizeBytes, hdr, fc, chdr))
				return false;

			// Bordures étendues des 3 références (LAST/GOLDEN/ALTREF).
			NkVp9RefBuffer bufs[3];
			NkInterFrameCtx ictx;
			for (int32 i = 0; i < 3; ++i) {
				if (refImages[i] == nullptr || refImages[i]->width != hdr.width || refImages[i]->height != hdr.height)
					return false; // référence manquante ou de taille différente (non géré)
				NkVp9RefBuffer::Build(*refImages[i], bufs[i]);
				ictx.refPlanes[i][0] = bufs[i].yOrigin;
				ictx.refPlanes[i][1] = bufs[i].uOrigin;
				ictx.refPlanes[i][2] = bufs[i].vOrigin;
				ictx.refStride[i][0] = bufs[i].yStride;
				ictx.refStride[i][1] = ictx.refStride[i][2] = bufs[i].uvStride;
				ictx.signBias[i + 1] = hdr.refFrameSignBias[i] ? 1 : 0;
			}
			// vp9_setup_compound_reference_mode.
			if (ictx.signBias[1] == ictx.signBias[2]) {
				ictx.compFixedRef = 3; // ALTREF
				ictx.compVarRef[0] = 1;
				ictx.compVarRef[1] = 2; // LAST,GOLDEN
			} else if (ictx.signBias[1] == ictx.signBias[3]) {
				ictx.compFixedRef = 2; // GOLDEN
				ictx.compVarRef[0] = 1;
				ictx.compVarRef[1] = 3; // LAST,ALTREF
			} else {
				ictx.compFixedRef = 1; // LAST
				ictx.compVarRef[0] = 2;
				ictx.compVarRef[1] = 3; // GOLDEN,ALTREF
			}
			ictx.referenceMode = chdr.referenceMode;
			ictx.allowHighPrecisionMv = hdr.allowHighPrecisionMv;
			ictx.interpFilterHdr = hdr.interpFilter;
			ictx.usePrevFrameMvs = usePrevFrameMvs;
			ictx.prevMvs = prevMvs;

			const int32 miColsChk = (hdr.width + 7) >> 3, miRowsChk = (hdr.height + 7) >> 3;
			const uint8 *lastSegMap = (entropy.lastFrameSegMap.Size() == (usize)miRowsChk * (usize)miColsChk)
										  ? entropy.lastFrameSegMap.Data()
										  : nullptr;
			NkVector<uint8> outSegMap;

			NkVp9FrameCounts counts;
			NkTileParseStats stats;
			const bool ok =
				ParseOrDecodeInterContent(frame + hdrBytes, size - hdrBytes, hdr, fc, chdr, ictx, stats, &out,
										  applyLoopFilter, &counts, outMvGrid, lastSegMap, &outSegMap);
			if (ok && hdr.segEnabled)
				entropy.lastFrameSegMap = outSegMap;

			if (ok && !hdr.errorResilient && !hdr.frameParallelDecoding) {
				// `preFc` = valeur PERSISTÉE du slot (avant cette trame) — `fc` local
				// reste une copie mutée par les updates forward de l'en-tête, jamais
				// écrite dans `entropy` avant cette adaptation (mêmes principes que
				// libvpx : la formule de merge ignore les updates forward de CETTE trame).
				const NkVp9FrameContext preFc = entropy.frameContexts[hdr.frameContextIdx];
				AdaptCoefProbs(fc, preFc, counts, /*intraOnly=*/false, entropy.lastFrameWasKey);
				AdaptModeProbs(fc, preFc, counts, chdr.txMode, hdr.interpFilter);
				AdaptMvProbs(fc, preFc, counts, hdr.allowHighPrecisionMv);
			}
			if (hdr.refreshFrameContext)
				entropy.frameContexts[hdr.frameContextIdx] = fc;
			entropy.lastFrameWasKey = false;

			if (statsOut)
				*statsOut = stats;
			return ok;
		}

		bool NkVp9Decoder::SelfTest() {
			// 1) Superframe synthétique : 2 trames (3 + 4 octets), mag=1.
			{
				uint8 buf[3 + 4 + 4];
				for (int32 i = 0; i < 7; ++i)
					buf[i] = (uint8)(i + 1);
				const uint8 marker = (uint8)(0xC0 | (0 << 3) | (2 - 1)); // mag=1, frames=2
				buf[7] = marker;
				buf[8] = 3;
				buf[9] = 4;
				buf[10] = marker;
				NkVp9Superframe sf;
				if (!NkVp9Decoder::ParseSuperframe(buf, sizeof(buf), sf))
					return false;
				if (sf.count != 2 || sf.offsets[0] != 0 || sf.sizes[0] != 3 || sf.offsets[1] != 3 || sf.sizes[1] != 4)
					return false;
			}
			// 2) Charge sans index : 1 trame.
			{
				uint8 raw[5] = {0x82, 0, 0, 0, 0}; // dernier octet != 110xxxxx
				NkVp9Superframe sf;
				if (!NkVp9Decoder::ParseSuperframe(raw, sizeof(raw), sf))
					return false;
				if (sf.count != 1 || sf.sizes[0] != 5)
					return false;
			}
			// 3) En-tête clé minimal forgé : marker=2, profil 0, show_existing=0,
			// key, show=1, err=0, sync, cs=BT601+range, 64x48, pas de render,
			// puis contexte/LF/quant/seg/tiles/size à zéro.
			{
				uint8 bits[64] = {0};
				int32 bp = 0;
				auto Put = [&](int32 v, int32 n) {
					for (int32 i = n - 1; i >= 0; --i) {
						if ((v >> i) & 1)
							bits[bp >> 3] |= (uint8)(0x80u >> (bp & 7));
						++bp;
					}
				};
				Put(2, 2); // frame_marker
				Put(0, 1); // profile low
				Put(0, 1); // profile high
				Put(0, 1); // show_existing
				Put(0, 1); // frame_type = KEY
				Put(1, 1); // show_frame
				Put(0, 1); // error_resilient
				Put(0x49, 8);
				Put(0x83, 8);
				Put(0x42, 8); // sync
				Put(1, 3);	  // color_space = BT601
				Put(0, 1);	  // color_range
				Put(63, 16);  // width-1
				Put(47, 16);  // height-1
				Put(0, 1);	  // render_size flag
				Put(1, 1);	  // refresh_frame_context
				Put(0, 1);	  // frame_parallel
				Put(0, 2);	  // frame_context_idx
				Put(0, 6);	  // lf level
				Put(0, 3);	  // lf sharpness
				Put(0, 1);	  // lf delta enabled
				Put(0, 8);	  // base_q_idx
				Put(0, 1);	  // delta_q_y_dc flag
				Put(0, 1);	  // delta_q_uv_dc flag
				Put(0, 1);	  // delta_q_uv_ac flag
				Put(0, 1);	  // seg enabled
				Put(0, 1);	  // tile rows (cols : min==max==0 → 0 bit)
				Put(123, 16); // header_size
				NkVp9FrameHeader h;
				if (!NkVp9Decoder::ParseUncompressedHeader(bits, sizeof(bits), h))
					return false;
				if (h.frameType != NK_Vp9FrameType_Key_Frame || !h.showFrame || h.width != 64 || h.height != 48)
					return false;
				if (h.colorSpace != 1 || h.bitDepth != 8 || h.subsamplingX != 1 || h.subsamplingY != 1)
					return false;
				if (!h.lossless || h.headerSizeBytes != 123)
					return false;
			}
			return true;
		}

	} // namespace media
} // namespace nkentseu
