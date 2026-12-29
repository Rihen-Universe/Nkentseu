// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKImage/Codecs/WEBP/NkWebPDecoder.h
// -----------------------------------------------------------------------------
// Lecture d'un fichier WebP, telle que la norme la décrit (RFC 9649), sans
// bibliothèque externe :
//   - « VP8L » : sans perte, avec ses quatre transformations, son cache de
//     couleurs et ses groupes de codes ;
//   - « VP8  » : avec pertes, une image clé VP8 (le décodeur est celui de
//     NKImage/Codecs/VP8, le même que celui des vidéos) ;
//   - « ALPH » : la transparence d'une image avec pertes, brute ou sans perte,
//     avec ses quatre filtres.
//
// Les pixels rendus sont ceux de la bibliothèque de référence, au bit près, y
// compris l'agrandissement adouci de la couleur (la couleur d'un VP8 est rangée
// à la moitié de la résolution).
//
// ANIMATIONS : seule la première image est rendue (la vidéo est l'affaire de
// NKMedia).
// =============================================================================
/**
 * @file NkWebPDecoder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Lecture d'un fichier WebP (RFC 9649) sans bibliothèque externe : sans perte
 *        (VP8L), avec pertes (VP8) et transparence (ALPH).
 * @ingroup NKImage
 * @note Animations : seule la première image est rendue.
 */
#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKWEBPDECODER_H__
#define __NKENTSEU_NKIMAGE_NKWEBPDECODER_H__

#include "NKImage/Core/NkImage.h"

namespace nkentseu {
	namespace webp {

		/**
		 * @fn NkWebPRead
		 * @brief Lit un fichier WebP complet (en-tête RIFF compris). Rend une image
		 * NK_ImagePixelFormat_RGBA32 si le fichier porte de la transparence, NK_ImagePixelFormat_RGB24 sinon, et une
		 * image INVALIDE si le fichier est abîmé : jamais une image inventée.
		 * @param data Contenu complet du fichier WebP, lu pendant l'appel seulement.
		 * @param size Taille de `data` en octets.
		 * @return L'image décodée par valeur (RGBA32 ou RGB24), ou une image INVALIDE.
		 */
		NkImage NkWebPRead(const uint8 *data, usize size) noexcept;

	} // namespace webp
} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKWEBPDECODER_H__
