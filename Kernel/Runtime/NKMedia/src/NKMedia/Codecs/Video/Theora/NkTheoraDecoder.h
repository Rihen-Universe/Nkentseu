// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine
// =============================================================================

/**
 * @file NkTheoraDecoder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Décodeur vidéo Theora (Xiph.org, dérivé de VP3) écrit de zéro, conteneur Ogg compris.
 * @ingroup MediaModule
 * @note Écrit à la main depuis la spécification Theora I (Xiph.Org Foundation, 3 juin 2017) ; aucun code de libtheora
 *       ni de ffmpeg n'a été copié, ils servent seulement d'oracle (flux de test, pixels comparés). Couverture : Ogg
 *       (pages, paquets, laçage, paquets sur plusieurs pages), en-têtes d'identification (0x80), de commentaire (0x81,
 *       ignoré) et setup (0x82 : filtre de boucle, quantification, arbres de Huffman), et toute la trame : blocs codés,
 *       modes de macrobloc, vecteurs de mouvement, qi par bloc, jetons DCT, dé-prédiction DC, IDCT 8x8 VP3 entière
 *       exacte au bit près, compensation de mouvement au plein et demi-pixel, filtre de boucle. Pixels YUV 4:2:0,
 *       4:2:2 et 4:4:4.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKTHEORADECODER_H__
#define __NKENTSEU_NKMEDIA_NKTHEORADECODER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkTheoraFrame
		 * @brief Une trame décodée, rognée à la région d'affichage et rangée de haut en bas (comme le yuv420p de
		 *        ffmpeg) ; les plans chroma suivent le format de pixel.
		 * @ingroup MediaModule
		 */
		struct NkTheoraFrame {
				NkVector<uint8> y, cb, cr;
				int32 width = 0, height = 0;			 // dims luma affichées (picture region)
				int32 chromaWidth = 0, chromaHeight = 0; // dims chroma affichées
				bool isKeyFrame = false;
				int64 frameIndex = -1; // index d'affichage (0-based)
		};

		/**
		 * @struct NkTheoraDecoder
		 * @brief Le décodeur Theora : Open sur un flux Ogg, puis DecodeNextFrame en boucle ; les trames de référence
		 *        (golden, précédente) restent d'une trame à l'autre.
		 * @ingroup MediaModule
		 */
		struct NkTheoraDecoder {
			public:
				NkTheoraDecoder();
				~NkTheoraDecoder();

				/**
				 * @fn Probe
				 * @brief Dit si un tampon est un flux Ogg dont un flux logique est du Theora (paquet 0x80 « theora » en
				 *        début de flux).
				 * @param data Les octets.
				 * @param size Leur nombre.
				 * @return Faux si data est nul, fait moins de 35 octets, ou ne contient pas de flux Theora ; vrai
				 * sinon.
				 */
				static bool Probe(const uint8 *data, usize size);

				/**
				 * @fn Open
				 * @brief Lit le conteneur Ogg et les trois en-têtes Theora du premier flux logique Theora.
				 * @param data Les octets du fichier ; les paquets sont copiés, data peut être libéré après Open.
				 * @param size Leur nombre.
				 * @param outError Si non nul, reçoit la raison d'un échec.
				 * @return Faux si data est vide, si aucun flux Theora n'est trouvé, s'il y a moins de 3 paquets
				 *         d'en-tête, si l'en-tête d'identification ou setup manque ou est invalide, ou si la géométrie
				 *         est invalide ; vrai sinon.
				 */
				bool Open(const uint8 *data, usize size, NkString *outError = nullptr);

				/**
				 * @fn DecodeNextFrame
				 * @brief Décode la trame suivante ; Theora n'a pas de réordonnancement, l'ordre de décodage est celui
				 *        d'affichage.
				 * @param out Reçoit la trame.
				 * @param outError Si non nul, reçoit la raison d'une erreur.
				 * @return Faux à la fin du flux ou sur erreur ; vrai sinon.
				 */
				bool DecodeNextFrame(NkTheoraFrame &out, NkString *outError = nullptr);

				/**
				 * @fn HasMoreFrames
				 * @brief Dit s'il reste des paquets de données à décoder.
				 * @return Vrai si DecodeNextFrame a encore un paquet.
				 */
				bool HasMoreFrames() const;

				/**
				 * @fn FrameWidthMBs
				 * @brief La largeur de l'image codée, en macroblocs.
				 * @return Le nombre de macroblocs ; 0 avant Open.
				 */
				int32 FrameWidthMBs() const {
					return mFmbw;
				}

				/**
				 * @fn FrameHeightMBs
				 * @brief La hauteur de l'image codée, en macroblocs.
				 * @return Le nombre de macroblocs ; 0 avant Open.
				 */
				int32 FrameHeightMBs() const {
					return mFmbh;
				}

				/**
				 * @fn PictureWidth
				 * @brief La largeur de la région d'affichage.
				 * @return La largeur en pixels luma ; 0 avant Open.
				 */
				int32 PictureWidth() const {
					return mPicW;
				}

				/**
				 * @fn PictureHeight
				 * @brief La hauteur de la région d'affichage.
				 * @return La hauteur en pixels luma ; 0 avant Open.
				 */
				int32 PictureHeight() const {
					return mPicH;
				}

				/**
				 * @fn PixelFormat
				 * @brief Le format de pixel du flux.
				 * @return 0 pour 4:2:0, 2 pour 4:2:2, 3 pour 4:4:4.
				 */
				int32 PixelFormat() const {
					return mPf;
				} // 0=4:2:0, 2=4:2:2, 3=4:4:4

			private:
				struct Impl;
				Impl *mImpl = nullptr;

				int32 mFmbw = 0, mFmbh = 0;
				int32 mPicW = 0, mPicH = 0, mPicX = 0, mPicY = 0;
				int32 mPf = 0;
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKTHEORADECODER_H__
