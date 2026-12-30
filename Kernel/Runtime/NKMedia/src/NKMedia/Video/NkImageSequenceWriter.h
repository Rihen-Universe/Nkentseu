// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkImageSequenceWriter.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Export d'une séquence d'images numérotées (frame_0001.png, frame_0002.png...), comme Blender.
 * @ingroup MediaModule
 * @note Chaque image RGB ou RGBA est encodée par un codec de NKImage (PNG, JPEG, BMP, TGA, QOI) puis écrite dans
 *       son propre fichier. Complète NkVideoWriter (fichiers vidéo) par le flux « rendu, puis séquence d'images ».
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKIMAGESEQUENCEWRITER_H__
#define __NKENTSEU_NKMEDIA_NKIMAGESEQUENCEWRITER_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Video/NkVideoWriter.h" // NkVideoInputFormat

namespace nkentseu {
	namespace media {

		/**
		 * @enum NkImageSeqFormat
		 * @brief Le format de fichier de chaque image d'une séquence.
		 * @ingroup MediaModule
		 */
		enum class NkImageSeqFormat {
			NK_ImageSeqFormat_PNG,	// sans perte
			NK_ImageSeqFormat_JPEG, // compressé
			NK_ImageSeqFormat_BMP,	// brut
			NK_ImageSeqFormat_TGA,	// brut/RLE
			NK_ImageSeqFormat_QOI,	// sans perte rapide
		};

		/**
		 * @struct NkImageSequenceWriter
		 * @brief Écrit des images successives dans des fichiers numérotés dir/basename_0001.ext,
		 * dir/basename_0002.ext...
		 * @ingroup MediaModule
		 */
		struct NkImageSequenceWriter {
			public:
				/**
				 * @fn Open
				 * @brief Prépare la séquence ; aucun fichier n'est écrit avant la première image.
				 * @param dir Dossier de sortie, qui doit exister (il n'est pas créé) ; nul vaut ".".
				 * @param basename Préfixe des fichiers ; nul vaut "frame".
				 * @param width Largeur des images, en pixels.
				 * @param height Hauteur des images, en pixels.
				 * @param fmt Le format de fichier ; il fixe l'extension (png, jpg, bmp, tga, qoi).
				 * @param padding Nombre de chiffres du numéro, ramené entre 1 et 9.
				 * @param quality Qualité JPEG ; ignorée par les autres formats.
				 * @return Faux si une dimension n'est pas strictement positive ; vrai sinon. Le compteur repart à 0.
				 */
				bool Open(const char *dir, const char *basename, int32 width, int32 height, NkImageSeqFormat fmt,
						  int32 padding = 4, int32 quality = 90);

				/**
				 * @fn WriteFrame
				 * @brief Encode une image et l'écrit dans le fichier du numéro suivant (le premier est 1).
				 * @param pixels width x height pixels, lignes de haut en bas, dans la disposition fmt ; l'appelant
				 * garde la mémoire.
				 * @param fmt La disposition des pixels ; une disposition avec alpha donne une image RGBA.
				 * @return Faux si la séquence n'est pas ouverte, si pixels est nul, ou si l'encodage ou l'écriture du
				 *         fichier échoue (le numéro n'avance alors pas) ; vrai sinon.
				 */
				bool WriteFrame(const uint8 *pixels, NkVideoInputFormat fmt);

				/**
				 * @fn Close
				 * @brief Ferme la séquence ; les fichiers déjà écrits restent.
				 * @return Toujours vrai.
				 */
				bool Close() {
					mOpen = false;
					return true;
				}

				/**
				 * @fn FrameCount
				 * @brief Le nombre d'images écrites depuis Open.
				 * @return Le compteur, aussi numéro du dernier fichier écrit.
				 */
				int32 FrameCount() const {
					return mFrame;
				}

			private:
				char mDir[512] = {0};
				char mBase[128] = {0};
				const char *mExt = "png";
				int32 mWidth = 0, mHeight = 0, mPadding = 4, mQuality = 90, mFrame = 0;
				NkImageSeqFormat mFmt = NkImageSeqFormat::NK_ImageSeqFormat_PNG;
				bool mOpen = false;
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKIMAGESEQUENCEWRITER_H__
