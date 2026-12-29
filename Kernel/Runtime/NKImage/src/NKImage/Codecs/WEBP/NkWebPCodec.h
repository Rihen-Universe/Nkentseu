// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKWEBPCODEC_H__
#define __NKENTSEU_NKIMAGE_NKWEBPCODEC_H__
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
 *    Lecture  : VP8L, VP8 avec pertes et sa transparence (NkWebPDecoder.h).
 *    Écriture : VP8L (sans perte), codes littéraux et soustraction du vert.
 */

#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/**
	 * @class NkWebPCodec
	 * @brief Codec WebP : décodage avec ou sans pertes (transparence comprise), encodage sans perte (VP8L).
	 *
	 * Fonctions statiques sans état partagé : plusieurs fils peuvent les appeler en même temps.
	 */
	class NKENTSEU_IMAGE_API NkWebPCodec {
		public:
			/**
			 * @fn Decode
			 * @brief Décode un buffer WebP en mémoire.
			 * @param data Contenu complet du fichier WebP (en-tête RIFF compris), lu pendant l'appel seulement.
			 * @param size Taille de `data` en octets.
			 * @return L'image décodée PAR VALEUR, ou une image INVALIDE
			 *         (IsValid()==false) en cas d'échec. Rien à libérer à la main.
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;
			/**
			 * @fn Encode
			 * @brief Encode une image en WebP sans perte (VP8L) dans un tampon mémoire.
			 * @param img Image à encoder.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param outSize Reçoit la taille du tampon en octets.
			 * @param lossless Réservé : l'écriture avec pertes n'existe pas encore, l'écriture est toujours sans perte.
			 * @param quality Réservé à l'écriture avec pertes (1 à 100), ignoré pour l'instant.
			 * @return true si l'encodage a réussi.
			 */
			static bool Encode(const NkImage &img, uint8 *&out, usize &outSize, bool lossless = true,
							   int32 quality = 90) noexcept;

		private:
			// ── VP8L encodeur (lossless) ──────────────────────────────────────────
			struct VP8LBitWriter {
					NkImageStream *s;
					uint64 buf = 0;
					int32 bits = 0;
					/**
					 * @fn WriteBits
					 * @brief Ajoute `val` sur `n` bits au flux, poids faible d'abord (ordre VP8L).
					 * @param val Valeur à écrire ; elle doit tenir dans `n` bits, elle n'est pas masquée.
					 * @param n Nombre de bits à écrire.
					 */
					void WriteBits(uint32 val, int32 n) noexcept;
					/**
					 * @fn Flush
					 * @brief Écrit dans le flux les bits encore en attente, en complétant le dernier octet par des
					 * zéros.
					 */
					void Flush() noexcept;
			};

			static bool EncodeVP8L(const NkImage &img, NkImageStream &out) noexcept;
			static void BuildCanonicalHuff(const uint32 *freqs, int32 n, uint8 *codeLens,
										   int32 maxLength = 15) noexcept;
			static void WriteHuffmanCode(VP8LBitWriter &bw, const uint8 *codeLens, int32 n) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKWEBPCODEC_H__
