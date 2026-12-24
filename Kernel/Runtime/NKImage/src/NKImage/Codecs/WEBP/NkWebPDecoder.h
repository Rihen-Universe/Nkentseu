// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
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
#pragma once

#include "NKImage/Core/NkImage.h"

namespace nkentseu {
	namespace webp {

		/// Lit un fichier WebP complet (en-tête RIFF compris). Rend une image
		/// NK_ImagePixelFormat_RGBA32 si le fichier porte de la transparence, NK_ImagePixelFormat_RGB24 sinon, et une
		/// image INVALIDE si le fichier est abîmé : jamais une image inventée.
		NkImage NkWebPRead(const uint8 *data, usize size) noexcept;

	} // namespace webp
} // namespace nkentseu
