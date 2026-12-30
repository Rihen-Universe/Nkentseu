/**
 * @file NkVideoTypes.h
 * @brief Les types partagés de la vidéo ; ils vivent ici pour éviter les inclusions circulaires entre NkVideoWriter
 *        et les encodeurs.
 * @ingroup MediaModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKVIDEOTYPES_H__
#define __NKENTSEU_NKMEDIA_NKVIDEOTYPES_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @enum NkVideoInputFormat
		 * @brief La disposition des pixels donnés aux encodeurs vidéo (lignes de haut en bas).
		 * @ingroup MediaModule
		 */
		enum class NkVideoInputFormat {
			NK_VideoInputFormat_RGB24,	///< 3 octets/pixel R,G,B, haut-en-bas
			NK_VideoInputFormat_RGBA32, ///< 4 octets/pixel R,G,B,A, haut-en-bas
			NK_VideoInputFormat_BGR24,	///< 3 octets/pixel B,G,R, haut-en-bas
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKVIDEOTYPES_H__
