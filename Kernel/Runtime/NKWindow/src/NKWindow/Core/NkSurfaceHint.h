/**
 * @file NkSurfaceHint.h
 * @brief Hints opaques transmis par NkWindowConfig avant la création de la fenêtre, puis recopiés dans NkSurfaceDesc.
 * @details Hints opaques transmis dans NkWindowConfig AVANT la création de la fenêtre,
 *          et retranscrits dans NkSurfaceDesc APRÈS pour que le contexte graphique
 *          sache ce qui a été appliqué.
 *
 *          NkWindow ne sait PAS ce que ces hints signifient.
 *          Il les transmet au backend platform (XLib, XCB…) qui les applique
 *          de façon mécanique lors de XCreateWindow / SetPixelFormat.
 *
 *          Qui remplit les hints ?
 *            → NkGraphicsContextFactory::PrepareWindowConfig()
 *               appelé par l'utilisateur AVANT NkWindow::Create()
 *
 *          Qui consomme les hints ?
 *            → NkXLibWindow.cpp / NkXCBWindow.cpp  (pour GlxVisualId)
 *            → NkContext.cpp (OpenGL/GLX et OpenGL/EGL optionnel)
 *
 *          Les backends Vulkan/Metal/DirectX/Software restent surface-first
 *          et n'ont pas besoin de hints pré-création.
 * @ingroup NKWindow
 * @note Exemple compilé : Docs/exemples/Runtime/NKWindow/surface_et_reglages.cpp.
 * @note NkWindow ne sait pas ce que ces hints signifient : il les transmet au dorsal de plateforme (XLib, XCB), qui les
 *       applique mécaniquement.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKSURFACEHINT_H__
#define __NKENTSEU_NKWINDOW_NKSURFACEHINT_H__

#include "NkTypes.h" // uint32, uintptr (= uintptr_t)
#include "NKContainers/CacheFriendly/NkArray.h"

namespace nkentseu {

	// ---------------------------------------------------------------------------
	// NkSurfaceHintKey : identifiants opaques de hint
	// NkWindow voit ces clés comme de simples entiers.
	// ---------------------------------------------------------------------------
	/**
	 * @enum NkSurfaceHintKey
	 * @brief Identifiants opaques de hint (GLX, EGL, WGL) : NkWindow les voit comme de simples entiers.
	 * @ingroup NKWindow
	 */
	enum class NkSurfaceHintKey : uint32 {
		NK_SurfaceHintKey_None = 0, ///< Aucun hint.

		// GLX : XLib/XCB
		NK_SurfaceHintKey_GLX_Visual_ID = 0x0100,	  ///< VisualID choisi par glXChooseFBConfig
		NK_SurfaceHintKey_GLX_Fb_Config_Ptr = 0x0101, ///< GLXFBConfig* (opaque, castée en uintptr_t)

		// EGL : Wayland / Android / X11 avec EGL
		NK_SurfaceHintKey_EGL_Display = 0x0200, ///< EGLDisplay (uintptr_t)
		NK_SurfaceHintKey_EGL_Config = 0x0201,	///< EGLConfig  (uintptr_t)

		// WGL : Win32
		// WGL n'a pas de contrainte de création sur HWND, pixel format
		// est défini après. Ce hint est optionnel et permet de copier
		// le pixel format d'une autre fenêtre Win32 (HWND).
		NK_SurfaceHintKey_WGL_Share_Pixel_Format_Hwnd = 0x0300, ///< HWND source (uintptr_t)

		// Metal : CAMetalLayer déjà créée par NkCocoaWindow, aucun hint
		// Vulkan : surface créée après, aucun hint
		// DirectX : HWND suffisant, aucun hint
		// Software : aucun hint

		NK_SurfaceHintKey_Max_Hints = 8, ///< Nombre maximal de hints ; ce n'est pas une clé.
	};

	// ---------------------------------------------------------------------------
	// NkSurfaceHint : une paire (clé, valeur opaque)
	// ---------------------------------------------------------------------------
	/**
	 * @struct NkSurfaceHint
	 * @brief Une paire (clé, valeur opaque) de hint.
	 * @ingroup NKWindow
	 */
	struct NkSurfaceHint {
			NkSurfaceHintKey key = NkSurfaceHintKey::NK_SurfaceHintKey_None; ///< Clé du hint.
			uintptr value = 0; ///< uintptr = uintptr_t
	};

	// ---------------------------------------------------------------------------
	// NkSurfaceHints : tableau compact, zéro allocation dynamique
	// ---------------------------------------------------------------------------
	/**
	 * @struct NkSurfaceHints
	 * @brief Tableau compact de hints, sans allocation dynamique (8 au plus).
	 * @ingroup NKWindow
	 */
	struct NkSurfaceHints {
			static constexpr uint32 kMaxHints = 8; ///< Nombre maximal de hints.

			NkArray<NkSurfaceHint, kMaxHints> hints{}; ///< Les hints posés.
			uint32 count = 0; ///< Nombre de hints posés.

			/**
			 * @fn Set
			 * @brief Ajoute un hint, ou remplace sa valeur s'il existe déjà.
			 * @param key Clé du hint.
			 * @param value Valeur opaque associée.
			 * @note Au-delà de kMaxHints hints distincts, l'ajout est ignoré sans signal.
			 */
			void Set(NkSurfaceHintKey key, uintptr value) {
				for (uint32 i = 0; i < count; ++i) {
					if (hints[i].key == key) {
						hints[i].value = value;
						return;
					}
				}
				if (count < kMaxHints)
					hints[count++] = {key, value};
			}

			/**
			 * @fn Get
			 * @brief Lit la valeur d'un hint.
			 * @param key Clé du hint.
			 * @param defaultVal Valeur rendue si le hint est absent.
			 * @return La valeur du hint, ou defaultVal s'il est absent.
			 */
			uintptr Get(NkSurfaceHintKey key, uintptr defaultVal = 0) const {
				for (uint32 i = 0; i < count; ++i)
					if (hints[i].key == key)
						return hints[i].value;
				return defaultVal;
			}

			/**
			 * @fn Has
			 * @brief Dit si un hint est présent.
			 * @param key Clé du hint.
			 * @return true si la clé a été posée.
			 */
			bool Has(NkSurfaceHintKey key) const {
				for (uint32 i = 0; i < count; ++i)
					if (hints[i].key == key)
						return true;
				return false;
			}

			/**
			 * @fn Clear
			 * @brief Efface tous les hints.
			 */
			void Clear() {
				hints = {};
				count = 0;
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKSURFACEHINT_H__
