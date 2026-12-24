#pragma once

// =============================================================================
// NkTypes.h
// Types mathématiques et énumérations fondamentaux.
// Convention :
//   - Structs/classes/enums : PascalCase préfixé Nk
//   - Valeurs d'énumération : NK_UPPER_SNAKE_CASE
//   - Membres publics       : camelCase
//   - Membres privés        : mPascalCase
// =============================================================================

#include <cstdint>
#include <cstddef>

#include "NKMath/NKMath.h"
#include "NKCore/NkTraits.h"
#include "NKPlatform/NkCGXDetect.h"
#include "NKContainers/String/NkStringUtils.h"

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {
	// ---------------------------------------------------------------------------
	// NkPixelFormat - formats de pixel supportés
	// ---------------------------------------------------------------------------

	enum class NkPixelFormat : uint32 {
		NK_PixelFormat_Unknown = 0,
		NK_PixelFormat_R8G8B8A8_Unorm,
		NK_PixelFormat_B8G8R8A8_Unorm,
		NK_PixelFormat_R8G8B8A8_SRGB,
		NK_PixelFormat_B8G8R8A8_SRGB,
		NK_PixelFormat_R16G16B16A16_Float,
		NK_PixelFormat_D24_Unorm_S8_Uint,
		NK_PixelFormat_D32_Float,
		NK_PixelFormat_RGBA8 = 0, ///< 4 octets R G B A
		NK_PixelFormat_BGRA8,		///< 4 octets B G R A (natif Win32/macOS)
		NK_PixelFormat_RGB8,		///< 3 octets R G B
		NK_PixelFormat_YUV420,	///< YUV 4:2:0 planar (Android Camera2)
		NK_PixelFormat_NV12,		///< NV12 semi-planar (Media Foundation)
		NK_PixelFormat_Yuyv,		///< YUYV packed (V4L2)
		NK_PixelFormat_Mjpeg,		///< JPEG par frame
		NK_PixelFormat_Max
	};

	// ---------------------------------------------------------------------------
	// NkError - résultat d'opération et message d'erreur
	// ---------------------------------------------------------------------------

	struct NkError {
			uint32 code = 0;
			NkString message = "";

			NkError() = default;

			NkError(uint32 code, NkString msg) : code(code), message(traits::NkMove(msg)) {
			}

			bool IsOk() const {
				return code == 0;
			}

			NkString ToString() const {
				if (code == 0)
					return NkString("OK");
				return NkString::Fmtf("[%u] ", code) + message;
			}

			static NkError Ok() {
				return NkError(0, "OK");
			}
	};

} // namespace nkentseu
