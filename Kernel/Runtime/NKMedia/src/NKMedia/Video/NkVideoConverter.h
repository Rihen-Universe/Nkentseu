// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkVideoConverter.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Conversion vidéo : une source d'images (séquence d'images, ou AVI MJPEG) décodée en RGB puis réencodée.
 * @ingroup MediaModule
 * @note Le format de sortie vient de l'extension : .mp4 et .mov en H.264, .avi en MJPEG, .m1v et .mpg en MPEG-1. Les
 *       images se décodent par NKImage, et s'encodent par NkVideoWriter et NkH264Encoder.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKVIDEOCONVERTER_H__
#define __NKENTSEU_NKMEDIA_NKVIDEOCONVERTER_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkVideoConverter
		 * @brief Convertit une séquence d'images ou un AVI MJPEG en vidéo (fonctions statiques).
		 * @ingroup MediaModule
		 */
		struct NkVideoConverter {
			public:
				/**
				 * @fn ImageSequenceToVideo
				 * @brief Encode une séquence d'images numérotées en une vidéo ; la séquence s'arrête à la première
				 * image illisible.
				 * @param prefix Début du nom de chaque image (« frame_ »).
				 * @param digits Nombre de chiffres de l'indice, complété par des zéros (3 donne « 007 »).
				 * @param suffix Fin du nom de chaque image (« .png »).
				 * @param first Indice de la première image.
				 * @param count Nombre d'images au plus.
				 * @param outPath Fichier de sortie ; son extension choisit le format.
				 * @param fpsNum Numérateur de la cadence (images par seconde = fpsNum / fpsDen).
				 * @param fpsDen Dénominateur de la cadence.
				 * @param quality Qualité de l'encodeur, de 1 à 100.
				 * @return Le nombre d'images écrites ; 0 si aucune image n'a été lue ou si la sortie ne s'ouvre pas.
				 */
				static int32 ImageSequenceToVideo(const char *prefix, int32 digits, const char *suffix, int32 first,
												  int32 count, const char *outPath, int32 fpsNum, int32 fpsDen,
												  int32 quality = 90);

				/**
				 * @fn MjpegAviToVideo
				 * @brief Réencode un AVI MJPEG vers un autre format (chaque JPEG est décodé par NKImage).
				 * @param aviPath Le fichier AVI MJPEG à lire.
				 * @param outPath Fichier de sortie ; son extension choisit le format.
				 * @param quality Qualité de l'encodeur, de 1 à 100.
				 * @return Le nombre d'images écrites ; 0 en cas d'échec.
				 */
				static int32 MjpegAviToVideo(const char *aviPath, const char *outPath, int32 quality = 90);
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKVIDEOCONVERTER_H__
