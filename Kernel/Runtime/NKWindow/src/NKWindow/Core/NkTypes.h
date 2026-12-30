// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKTYPES_H__
#define __NKENTSEU_NKWINDOW_NKTYPES_H__

// =============================================================================
// NkTypes.h
// Types mathématiques et énumérations fondamentaux.
// Convention :
//   - Structs/classes/enums : PascalCase préfixé Nk
//   - Valeurs d'énumération : NK_UPPER_SNAKE_CASE
//   - Membres publics       : camelCase
//   - Membres privés        : mPascalCase
// =============================================================================

/**
 * @file NkTypes.h
 * @brief Formats de pixel et résultat d'opération de NKWindow.
 * @ingroup NKWindow
 */

#include <cstdint>
#include <cstddef>

#include "NKMath/NKMath.h"
#include "NKCore/NkTraits.h"
#include "NKPlatform/NkCGXDetect.h"
#include "NKContainers/String/NkStringAlgorithms.h"

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {
	// ---------------------------------------------------------------------------
	// NkPixelFormat - formats de pixel supportés
	// ---------------------------------------------------------------------------

	/**
	 * @enum NkPixelFormat
	 * @brief Formats de pixel connus de la fenêtre, de l'appareil photo et du rendu.
	 * @note Le format RGBA8 partage la valeur 0 avec Unknown : ne pas s'en servir pour tester l'absence de format.
	 * @ingroup NKWindow
	 */
	enum class NkPixelFormat : uint32 {
		NK_PixelFormat_Unknown = 0, ///< Format inconnu (valeur 0, partagée avec RGBA8).
		NK_PixelFormat_R8G8B8A8_Unorm, ///< RGBA, 8 bits par canal, normalisé.
		NK_PixelFormat_B8G8R8A8_Unorm, ///< BGRA, 8 bits par canal, normalisé.
		NK_PixelFormat_R8G8B8A8_SRGB, ///< RGBA, 8 bits par canal, sRGB.
		NK_PixelFormat_B8G8R8A8_SRGB, ///< BGRA, 8 bits par canal, sRGB.
		NK_PixelFormat_R16G16B16A16_Float, ///< RGBA, flottants de 16 bits par canal.
		NK_PixelFormat_D24_Unorm_S8_Uint, ///< Profondeur 24 bits normalisée et pochoir 8 bits.
		NK_PixelFormat_D32_Float, ///< Profondeur en flottant de 32 bits.
		NK_PixelFormat_RGBA8 = 0, ///< 4 octets R G B A
		NK_PixelFormat_BGRA8,	  ///< 4 octets B G R A (natif Win32/macOS)
		NK_PixelFormat_RGB8,	  ///< 3 octets R G B
		NK_PixelFormat_YUV420,	  ///< YUV 4:2:0 planar (Android Camera2)
		NK_PixelFormat_NV12,	  ///< NV12 semi-planar (Media Foundation)
		NK_PixelFormat_Yuyv,	  ///< YUYV packed (V4L2)
		NK_PixelFormat_MJPEG,	  ///< JPEG par frame
		NK_PixelFormat_Max ///< Borne des formats ; ce n'est pas un format.
	};

	// ---------------------------------------------------------------------------
	// NkError - résultat d'opération et message d'erreur
	// ---------------------------------------------------------------------------

	/**
	 * @struct NkError
	 * @brief Résultat d'une opération : un code (0 = réussite) et un message.
	 * @ingroup NKWindow
	 */
	struct NkError {
			uint32 code = 0; ///< Code de l'erreur (0 : aucune).
			NkString message = ""; ///< Message lisible.

			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkError() = default;

			/// @brief Construit une erreur.
			/// @param code Code de l'erreur.
			/// @param msg Message lisible, déplacé dans l'erreur.
			NkError(uint32 code, NkString msg) : code(code), message(traits::NkMove(msg)) {
			}

			/**
			 * @fn IsOk
			 * @brief Dit si l'opération a réussi.
			 * @return true si le code vaut 0.
			 */
			bool IsOk() const {
				return code == 0;
			}

			/**
			 * @fn ToString
			 * @brief Écrit le résultat en texte.
			 * @return « OK », ou « [code] message ».
			 */
			NkString ToString() const {
				if (code == 0)
					return NkString("OK");
				return NkString::Fmtf("[%u] ", code) + message;
			}

			/**
			 * @fn Ok
			 * @brief Fabrique un résultat de réussite.
			 * @return Une erreur de code 0 et de message « OK ».
			 */
			static NkError Ok() {
				return NkError(0, "OK");
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKTYPES_H__
