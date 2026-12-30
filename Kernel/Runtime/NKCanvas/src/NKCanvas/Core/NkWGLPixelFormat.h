/**
 * @file NkWGLPixelFormat.h
 * @brief Le format de pixel demandé à WGL (Windows) pour créer un contexte OpenGL.
 * @details PIXELFORMATDESCRIPTOR bootstrap configurable (Windows)
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKWGLPIXELFORMAT_H__
#define __NKENTSEU_NKCANVAS_NKWGLPIXELFORMAT_H__
#include "NKCore/NkTypes.h"

namespace nkentseu {

#if defined(NKENTSEU_PLATFORM_WINDOWS)

	/**
	 * @enum NkPFDFlags
	 * @brief Les drapeaux du PIXELFORMATDESCRIPTOR de Windows (mêmes valeurs que PFD_*), combinables avec l'opérateur |
	 *        ; NK_PFDFlags_Default vaut fenêtre, OpenGL et double tampon. Les anciens alias en casse mixte
	 *        (DrawToWindow, Default...) portent désormais le nom de la valeur principale.
	 * @ingroup CanvasModule
	 */
	enum class NkPFDFlags : uint32 {
		NK_PFDFlags_Draw_To_Window = 0x00000004, ///< Dessin dans une fenêtre.
		NK_PFDFlags_Draw_To_Bitmap = 0x00000008, ///< Dessin dans une image en mémoire.
		NK_PFDFlags_Support_OpenGL = 0x00000020, ///< Prise en charge d'OpenGL.
		NK_PFDFlags_Double_Buffer = 0x00000001, ///< Double tampon.
		NK_PFDFlags_Stereo = 0x00000002, ///< Stéréoscopie.
		NK_PFDFlags_Swap_Exchange = 0x00000200, ///< Échange des tampons par permutation.
		NK_PFDFlags_Swap_Copy = 0x00000400, ///< Échange des tampons par copie.
		/// @brief Valeur par défaut : fenêtre, OpenGL, double tampon.
		NK_PFDFlags_Default = 0x00000004 | 0x00000020 | 0x00000001,
		NK_PFDFlags_Default_Single = 0x00000004 | 0x00000020, ///< Valeur par défaut en simple tampon.

		// Alias de compatibilité mis en commentaire au renommage des valeurs (NK_<Type>_<Mots>, 24/12/2026) :
		// ils valaient la valeur principale, dont ils prennent désormais le nom.
		// DrawToWindow = NK_PFDFlags_Draw_To_Window,
		// DrawToBitmap = NK_PFDFlags_Draw_To_Bitmap,
		// SupportOpenGL = NK_PFDFlags_Support_OpenGL,
		// DoubleBuffer = NK_PFDFlags_Double_Buffer,
		// Stereo = NK_PFDFlags_Stereo,
		// SwapExchange = NK_PFDFlags_Swap_Exchange,
		// SwapCopy = NK_PFDFlags_Swap_Copy,
		// Default = NK_PFDFlags_Default,
		// DefaultSingle = NK_PFDFlags_Default_Single,
	};

	/**
	 * @fn operator|
	 * @brief Combine deux ensembles de drapeaux (OU bit à bit).
	 * @param a Le premier ensemble de drapeaux.
	 * @param b Le second ensemble de drapeaux.
	 * @return L'union des deux ensembles.
	 */
	inline NkPFDFlags operator|(NkPFDFlags a, NkPFDFlags b) {
		return static_cast<NkPFDFlags>(uint32(a) | uint32(b));
	}

	/**
	 * @enum NkPFDPixelType
	 * @brief Le type de pixel du format (PFD_TYPE_RGBA ou PFD_TYPE_COLORINDEX) ; les anciens alias RGBA et
	 *        ColorIndex portent désormais le nom de la valeur principale.
	 * @ingroup CanvasModule
	 */
	enum class NkPFDPixelType : uint8 {
		NK_PFDPixelType_RGBA = 0, ///< Pixels RGBA.
		NK_PFDPixelType_Color_Index = 1, ///< Pixels indexés par palette.

		// Alias de compatibilité mis en commentaire au renommage des valeurs (NK_<Type>_<Mots>, 24/12/2026) :
		// ils valaient la valeur principale, dont ils prennent désormais le nom.
		// RGBA = NK_PFDPixelType_RGBA,
		// ColorIndex = NK_PFDPixelType_Color_Index
	};

	/**
	 * @struct NkWGLFallbackPixelFormat
	 * @brief Le format de pixel de l'amorce WGL sous Windows : celui posé sur une fenêtre jetable pour créer le
	 *        contexte provisoire qui charge les extensions WGL, avant le vrai format. Par défaut 32 bits de couleur
	 *        dont 8 d'alpha, 24 de profondeur, 8 de stencil, double tampon. Hors Windows, la structure est vide et ses
	 *        fabriques ne font rien.
	 * @ingroup CanvasModule
	 */
	struct NkWGLFallbackPixelFormat {
			uint8 colorBits = 32; ///< Bits de couleur.
			uint8 alphaBits = 8; ///< Bits d'alpha.
			uint8 depthBits = 24; ///< Bits de profondeur.
			uint8 stencilBits = 8; ///< Bits de pochoir.
			uint8 accumBits = 0; ///< Bits d'accumulation.
			uint8 auxBuffers = 0; ///< Nombre de tampons auxiliaires.
			uint16 version = 1; ///< Version de la structure.
			NkPFDPixelType pixelType = NkPFDPixelType::NK_PFDPixelType_RGBA; ///< Type de pixels.
			NkPFDFlags flags = NkPFDFlags::NK_PFDFlags_Default; ///< Drapeaux du format.

			/**
			 * @fn Minimal
			 * @brief Un format réduit : 24 bits de couleur sans alpha, 16 de profondeur, sans stencil.
			 * @return Le format réduit.
			 */
			static NkWGLFallbackPixelFormat Minimal() {
				NkWGLFallbackPixelFormat f;
				f.colorBits = 24;
				f.alphaBits = 0;
				f.depthBits = 16;
				f.stencilBits = 0;
				return f;
			}

			/**
			 * @fn Standard
			 * @brief Le format par défaut de la structure.
			 * @return Le format par défaut.
			 */
			static NkWGLFallbackPixelFormat Standard() {
				return {};
			}

			/**
			 * @fn HighPrecision
			 * @brief Un format à 32 bits de profondeur (le reste par défaut).
			 * @return Le format à profondeur 32 bits.
			 */
			static NkWGLFallbackPixelFormat HighPrecision() {
				NkWGLFallbackPixelFormat f;
				f.colorBits = 32;
				f.depthBits = 32;
				return f;
			}

			/**
			 * @fn SingleBuffer
			 * @brief Le format par défaut, mais à simple tampon (fenêtre et OpenGL, sans double tampon).
			 * @return Le format à simple tampon.
			 */
			static NkWGLFallbackPixelFormat SingleBuffer() {
				NkWGLFallbackPixelFormat f;
				f.flags = NkPFDFlags::NK_PFDFlags_Default_Single;
				return f;
			}
	};

#else
	/**
	 * @brief Le remplaçant de NkWGLFallbackPixelFormat hors Windows : une structure vide dont les quatre fabriques
	 *        (Minimal, Standard, HighPrecision, SingleBuffer) rendent {}.
	 * @ingroup CanvasModule
	 */
	struct NkWGLFallbackPixelFormat {
			/// @brief Rend le format minimal.
			static NkWGLFallbackPixelFormat Minimal() {
				return {};
			}

			/// @brief Rend le format courant.
			static NkWGLFallbackPixelFormat Standard() {
				return {};
			}

			/// @brief Rend le format à haute précision.
			static NkWGLFallbackPixelFormat HighPrecision() {
				return {};
			}

			/// @brief Rend le format à simple tampon.
			static NkWGLFallbackPixelFormat SingleBuffer() {
				return {};
			}
	};
#endif

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKWGLPIXELFORMAT_H__
