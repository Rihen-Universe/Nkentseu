// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkAacHuffman.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le décodage Huffman AAC-LC (ISO/IEC 14496-3) : spectral_data (livres 1 à 11) et scale_factor_data
 *        (livre 0, différentiel).
 * @ingroup MediaModule
 * @note Livres spectraux par paires ou quadruplets, signés ou non, avec l'échappement du livre 11 ; les tables sont
 *       reconstruites dans NkAacHuffmanTables.cpp.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAACHUFFMAN_H__
#define __NKENTSEU_NKMEDIA_NKAACHUFFMAN_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Aac/NkAacBitReader.h"

namespace nkentseu {
	namespace media {

		// Une entrée de codebook : codeword `cw` de longueur `len` bits (MSB-first) →
		// valeurs `v` (2 ou 4 selon le codebook ; magnitudes pour les codebooks non signés).
		/**
		 * @struct NkAacHcbEntry
		 * @brief Une entrée de livre de codes : un mot de len bits et ses valeurs (magnitudes pour un livre non
		 *        signé).
		 * @ingroup MediaModule
		 */
		struct NkAacHcbEntry {
				uint8 len; // longueur du codeword en bits (1..19)
				uint32 cw; // codeword (MSB-first), jusqu'à 19 bits (cb11)
				int8 v[4];
		};

		// Un codebook : `entries` triées par (len, cw), `count` entrées, `dim` valeurs par
		// codeword (1 = scalefactor, 2 = paire, 4 = quadruplet).
		/**
		 * @struct NkAacHcbBook
		 * @brief Un livre de codes : ses entrées triées par (len, cw), leur nombre et le nombre de valeurs par mot
		 *        (1 pour les facteurs d'échelle, 2 pour une paire, 4 pour un quadruplet).
		 * @ingroup MediaModule
		 */
		struct NkAacHcbBook {
				const NkAacHcbEntry *entries;
				int32 count;
				int32 dim;
		};

		// Index 0 = codebook des facteurs d'échelle ; 1..11 = codebooks spectraux.
		extern const NkAacHcbBook kAacHcbBooks[12];

		/**
		 * @struct NkAacHuffman
		 * @brief Le décodage des mots Huffman AAC.
		 * @ingroup MediaModule
		 */
		struct NkAacHuffman {
			public:
				// Décode un codeword du codebook spectral `cb` (1..11) → `out` (dim valeurs
				// signées ; bits de signe des codebooks non signés + échappement cb11 appliqués).
				/**
				 * @fn DecodeSpectral
				 * @brief Décode un mot d'un livre spectral, avec les bits de signe des livres non signés et
				 *        l'échappement du livre 11.
				 * @param br Le lecteur.
				 * @param cb Le livre (1 à 11).
				 * @param out dim valeurs signées (4 places à prévoir) ; 0 si cb sort de 1..11 ou si aucun mot ne
				 *        correspond.
				 */
				static void DecodeSpectral(NkAacBitReader &br, int32 cb, int32 *out);

				// Décode un facteur d'échelle différentiel → valeur brute 0..120
				// (l'appelant soustrait l'offset 60).
				/**
				 * @fn DecodeScaleFactor
				 * @brief Décode un facteur d'échelle différentiel.
				 * @param br Le lecteur.
				 * @return La valeur brute (0 à 120), dont l'appelant retire 60 ; 60 si aucun mot ne correspond.
				 */
				static int32 DecodeScaleFactor(NkAacBitReader &br);

				/**
				 * @fn SelfTest
				 * @brief Code puis décode chaque entrée de chaque livre, facteurs d'échelle compris.
				 * @return true si chaque aller-retour rend les mêmes valeurs.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAACHUFFMAN_H__
