// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkMpeg2Decoder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Décodeur MPEG-2 Video (ISO/IEC 13818-2) écrit de zéro, sans ffmpeg.
 * @ingroup MediaModule
 * @note Extension du chemin MPEG-1 (mêmes codes de départ, VLC de base, IDCT et mouvement) avec ce qui est propre au
 *       MPEG-2 : sequence_extension, picture_coding_extension, précision DC intra, quantification linéaire et non
 *       linéaire, matrices intra et non intra, table B-15 (intra_vlc_format), balayage alternatif, images I, P et B
 *       avec tampon d'images, demi-pixel bilinéaire. Périmètre : Main Profile, images FRAME progressives et
 *       entrelacées (prédiction de champ, PMV/2 § 7.6.3.1, DCT de champ § 6.3.17.1, figure 7-3), validé au bit près
 *       contre ffmpeg le 28/07/2026. Refusés proprement : FIELD PICTURES (jamais émises par l'encodeur mpeg2video de
 *       ffmpeg), dual-prime, et l'entrelacé en chroma autre que 4:2:0.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKMPEG2DECODER_H__
#define __NKENTSEU_NKMEDIA_NKMPEG2DECODER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkMpeg2Frame
		 * @brief Une image décodée : plans Y, Cb et Cr séparés, 8 bits, alloués aux multiples de 16 (luma) et 8
		 *        (chroma 4:2:0).
		 * @ingroup MediaModule
		 * @note La zone d'affichage est width x height en luma et dispChromaW x dispChromaH en chroma ; pictType vaut 1
		 *       (I), 2 (P) ou 3 (B) ; poc est l'ordre d'affichage global.
		 */
		struct NkMpeg2Frame {
				NkVector<uint8> y, cb, cr;
				int32 lumaW = 0, lumaH = 0;				// plans luma alloués (padding MB)
				int32 chromaW = 0, chromaH = 0;			// plans chroma alloués
				int32 width = 0, height = 0;			// dimensions d'affichage (luma)
				int32 dispChromaW = 0, dispChromaH = 0; // dimensions d'affichage chroma
				int32 pictType = 0;						// 1=I, 2=P, 3=B
				int32 temporalRef = 0;					// temporal_reference (ordre d'affichage dans le GOP)
				int32 poc = 0;							// ordre d'affichage global (calculé)
		};

		/**
		 * @struct NkMpeg2Decoder
		 * @brief Le décodeur MPEG-2 Video : un flux élémentaire entier, décodé d'un coup.
		 * @ingroup MediaModule
		 */
		struct NkMpeg2Decoder {
			public:
				/**
				 * @fn DecodeAll
				 * @brief Décode tout un flux élémentaire (.m2v, codes de départ 00 00 01) et rend ses images dans
				 * l'ordre d'affichage (les B réordonnées).
				 * @param data Les octets du flux.
				 * @param size Leur nombre.
				 * @param out Vidé, puis reçoit les images.
				 * @param errmsg Si non nul, reçoit une raison lisible quand une fonction hors périmètre est refusée ;
				 *        vidé sinon.
				 * @param errcap La place dans errmsg, zéro final compris.
				 * @return Faux si aucun code de départ n'est trouvé, si une image précède l'en-tête de séquence, si une
				 *         fonction hors périmètre est refusée, ou si aucune image n'est décodée. Une désynchronisation
				 * en cours de flux garde les images déjà décodées (vrai s'il y en a).
				 */
				static bool DecodeAll(const uint8 *data, usize size, NkVector<NkMpeg2Frame> &out,
									  char *errmsg = nullptr, usize errcap = 0);

				/**
				 * @fn SelfTest
				 * @brief Auto-test minimal : première entrée de la table mb_addr_increment, et IDCT d'un bloc plat
				 *        (DC seul) qui doit rendre une valeur constante proche de 128.
				 * @return Vrai si les deux vérifications passent.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKMPEG2DECODER_H__
