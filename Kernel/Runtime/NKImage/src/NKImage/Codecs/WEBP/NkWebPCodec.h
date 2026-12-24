// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
/**
 * @File    NkWebPCodec.h
 * @Brief   Codec WebP — lecture et écriture, from scratch.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 *
 * @Design
 *  WebP est un format Google basé sur VP8 (lossy) et VP8L (lossless).
 *  Structure d'un fichier WebP :
 *    RIFF header (12 octets) → chunks VP8 / VP8L / VP8X / ANIM / ALPH
 *
 *  Implémentation :
 *    Lecture  : VP8L, VP8 avec pertes et sa transparence (NkWebPDecodeur.h).
 *    Écriture : VP8L (sans perte), codes littéraux et soustraction du vert.
 */

#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	class NKENTSEU_IMAGE_API NkWebPCodec {
		public:
			/**
			 * @Brief Décode un buffer WebP en mémoire.
			 * @return L'image décodée PAR VALEUR, ou une image INVALIDE
			 *         (IsValid()==false) en cas d'échec. Rien à libérer à la main.
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;
			static bool Encode(const NkImage &img, uint8 *&out, usize &outSize, bool lossless = true,
							   int32 quality = 90) noexcept;

		private:
			// ── VP8L encodeur (lossless) ──────────────────────────────────────────
			struct VP8LBitWriter {
					NkImageStream *s;
					uint64 buf = 0;
					int32 bits = 0;
					void WriteBits(uint32 val, int32 n) noexcept;
					void Flush() noexcept;
			};

			static bool EncodeVP8L(const NkImage &img, NkImageStream &out) noexcept;
			static void BuildCanonicalHuff(const uint32 *freqs, int32 n, uint8 *codeLens,
										   int32 longueurMax = 15) noexcept;
			static void WriteHuffmanCode(VP8LBitWriter &bw, const uint8 *codeLens, int32 n) noexcept;
	};

} // namespace nkentseu
