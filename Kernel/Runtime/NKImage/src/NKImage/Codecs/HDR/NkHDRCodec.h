// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKHDRCODEC_H__
#define __NKENTSEU_NKIMAGE_NKHDRCODEC_H__
/**
 * @File    NkHDRCodec.h
 * @Brief   Codec Radiance HDR (.hdr/.rgbe) production-ready.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 *
 * @Support
 *  Lecture  : Header complet (EXPOSURE, FORMAT), nouveau RLE 4-canaux,
 *              ancien RLE, raw, orientations ±X ±Y.
 *  Écriture : Nouveau RLE compressé, header Radiance standard.
 *  Pixels   : float32 RGB96F (3 × float32 par pixel).
 */
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	// Structure optionnelle pour retourner des données brutes
	// struct NkTextureData {
	//     uint8* data;   // 4 × uint8 par pixel (RGBA)
	//     int32  width;
	//     int32  height;
	//     usize  size;   // width * height * 4
	// };

	/**
	 * @class NkHDRCodec
	 * @brief Codec Radiance HDR (RGBE) : décodage, encodage en fichier ou en mémoire, et passage en 8 bits.
	 *
	 * Fonctions statiques sans état partagé : plusieurs fils peuvent les appeler en même temps.
	 */
	class NKENTSEU_IMAGE_API NkHDRCodec {
		public:
			/**
			 * @fn Decode
			 * @brief Décode un fichier HDR en NkImage RGB96F (float32).
			 * @param data Contenu complet du fichier, lu pendant l'appel seulement.
			 * @param size Taille de `data` en octets.
			 * @return  L'image décodée PAR VALEUR ; image INVALIDE (`!IsValid()`) en cas d'échec.
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;
			/**
			 * @fn Encode
			 * @brief Écrit l'image dans un fichier .hdr avec RLE compressé.
			 * @param img Image à écrire (encodée par EncodeToMemory).
			 * @param path Chemin du fichier de sortie (remplacé s'il existe).
			 * @return true si l'encodage et l'écriture ont réussi ; false si path est nul.
			 */
			static bool Encode(const NkImage &img, const char *path) noexcept;
			/**
			 * @fn EncodeToMemory
			 * @brief Encode en mémoire. `out` est alloué via l'allocateur NKMemory
			 * (nkentseu::memory::NkAlloc) ; l'appelant DOIT le libérer avec
			 * `nkentseu::memory::NkFree(out)`. NE PAS utiliser `std::free` :
			 * l'allocateur custom n'est pas compatible avec le heap CRT et un
			 * free CRT cause une heap corruption (crash c0000374 sur Windows).
			 * @param img Image à encoder.
			 * @param out Reçoit le tampon alloué par NkAlloc.
			 * @param outSize Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi.
			 */
			static bool EncodeToMemory(const NkImage &img, uint8 *&out, usize &outSize) noexcept;

			/**
			 * @fn ConvertToTexture
			 * @brief Convertit une image HDR (RGB96F) en texture RGBA8 avec tone mapping.
			 * @param hdrImage   Image HDR valide au format NK_ImagePixelFormat_RGB96_F.
			 * @param exposure   Facteur d’exposition supplémentaire (optionnel, défaut = 1.0).
			 * @param gamma      Correction gamma (défaut = 2.2). Si <= 0, pas de gamma.
			 * @return           Nouvelle image NkImage au format NK_ImagePixelFormat_RGBA32, rendue PAR VALEUR
			 *                   (libérée par son destructeur) ; INVALIDE en cas d'échec.
			 */
			static NkImage ConvertToTexture(const NkImage &hdrImage, float exposure = 1.0f,
											float gamma = 2.2f) noexcept;

			// Version retournant une structure simple (données brutes), gardée en commentaire.
			// outData : remplie avec les pixels RGBA8 (à libérer via NkFree).
			// static bool ConvertToTextureData(const NkImage& hdrImage,
			//                                 NkTextureData& outData,
			//                                 float exposure = 1.0f,
			//                                 float gamma = 2.2f) noexcept;
	};
} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKHDRCODEC_H__
