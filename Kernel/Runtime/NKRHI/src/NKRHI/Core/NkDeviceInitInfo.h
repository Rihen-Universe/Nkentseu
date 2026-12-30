/**
 * @file NkDeviceInitInfo.h
 * @brief Ce qu'il faut pour créer un périphérique : l'API, la description du contexte, la surface de la fenêtre, la
 *        taille et les rappels de présentation ; inclut aussi les en-têtes natifs de chaque plateforme.
 * @ingroup RHIModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRHI/Core/NkContextDesc.h"
#include "NKWindow/Core/NkSurface.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)
struct IDXGIAdapter;
struct IDXGIAdapter1;
#endif

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(VK_USE_PLATFORM_WIN32_KHR)
#define VK_USE_PLATFORM_WIN32_KHR
#endif

// Surfaces Vulkan Linux : le define VK_USE_PLATFORM_*_KHR DOIT précéder <vulkan.h>
// pour que les types (VkXlibSurfaceCreateInfoKHR…) + fonctions (vkCreateXlibSurfaceKHR)
// soient déclarés. On se base sur les defines command-line du jenga
// (NKENTSEU_FORCE_WINDOWING_*_ONLY, toujours dispo) + leur dérivé NKENTSEU_WINDOWING_*.
#if (defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_FORCE_WINDOWING_XLIB_ONLY)) &&                               \
	!defined(VK_USE_PLATFORM_XLIB_KHR)
#define VK_USE_PLATFORM_XLIB_KHR
#endif
#if (defined(NKENTSEU_WINDOWING_XCB) || defined(NKENTSEU_FORCE_WINDOWING_XCB_ONLY)) && !defined(VK_USE_PLATFORM_XCB_KHR)
#define VK_USE_PLATFORM_XCB_KHR
#endif
#if (defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_FORCE_WINDOWING_WAYLAND_ONLY)) &&                         \
	!defined(VK_USE_PLATFORM_WAYLAND_KHR)
#define VK_USE_PLATFORM_WAYLAND_KHR
#endif

#ifdef NK_RHI_VK_ENABLED
#include <vulkan/vulkan.h>
#endif

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// Pointeurs de fonctions WGL ARB (utilisés quand NK_NO_GLAD2 est défini)
/**
 * @typedef PFNWGLCREATECONTEXTATTRIBSARBPROC
 * @brief Pointeur vers wglCreateContextAttribsARB (Windows).
 */
using PFNWGLCREATECONTEXTATTRIBSARBPROC = HGLRC(WINAPI *)(HDC, HGLRC, const int *);
/**
 * @typedef PFNWGLCHOOSEPIXELFORMATARBPROC
 * @brief Pointeur vers wglChoosePixelFormatARB (Windows).
 */
using PFNWGLCHOOSEPIXELFORMATARBPROC = BOOL(WINAPI *)(HDC, const int *, const FLOAT *, UINT, int *, UINT *);
/**
 * @typedef PFNWGLSWAPINTERVALEXTPROC
 * @brief Pointeur vers wglSwapIntervalEXT (Windows).
 */
using PFNWGLSWAPINTERVALEXTPROC = BOOL(WINAPI *)(int);

#elif defined(NKENTSEU_WINDOWING_XLIB)
#include <X11/Xlib.h>
#ifndef NK_NO_GLAD2
#include <glad/glx.h>
#else
#include <GL/glx.h>
#endif

#elif defined(NKENTSEU_WINDOWING_XCB)
#include <xcb/xcb.h>
#include <X11/Xlib.h>
#include <X11/Xlib-xcb.h>
// Retire les macros X11 qui collisionnent avec du C++ ordinaire (None,
// Bool, Status...). Sans ca, toute enumeration ayant un membre « None »
// il y en a plusieurs dans NKGui : devient incompilable.
#include "NKPlatform/NkX11Clean.h"
#ifndef NK_NO_GLAD2
#include <glad/glx.h>
#else
#include <GL/glx.h>
#endif

#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID)
#ifndef NK_NO_GLAD2
#include <glad/egl.h>
#else
#include <EGL/egl.h>
#include <EGL/eglext.h>
#endif

#elif defined(NKENTSEU_PLATFORM_MACOS)
#ifdef __OBJC__
#import <AppKit/AppKit.h>
#else
/// @brief Aligné sur NkSurface.h et NkCocoaWindow.h (using = objc_object), comme la
/// branche iOS ci-dessous et NKCanvas/NkOpenGLContextData.h : `struct NSView;`
/// entrait en conflit « struct vs type alias » dans toute unité .cpp non-ObjC
/// qui incluait aussi NkSurface.h : c'est-à-dire tout NKRHI (CI macOS du
/// 2026-09-30 : NkSoftwareDevice.cpp, NkGrid3D.cpp, …).
using NSOpenGLContext = struct objc_object;
/// @brief Type opaque du format de pixel OpenGL de macOS, hors Objective-C.
using NSOpenGLPixelFormat = struct objc_object;
/// @brief Type opaque de la vue de macOS, hors Objective-C.
using NSView = struct objc_object;
#endif

#elif defined(NKENTSEU_PLATFORM_IOS)
#ifdef __OBJC__
#import <UIKit/UIKit.h>
#import <OpenGLES/ES3/gl.h>
#else
// En TU non-ObjC, UIView est un alias objc_object partout ailleurs dans le
// moteur (NkSurface.h, NkUIKitWindow.h) : « struct UIView; » créerait une
// redéclaration « kind différent » si les deux en-têtes se croisent.
struct EAGLContext;
/// @brief Type opaque de la vue d'iOS, hors Objective-C.
using UIView = struct objc_object;
#endif

#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include <emscripten/html5.h>
#endif

namespace nkentseu {

	/**
	 * @typedef NkGLGetProcAddressFn
	 * @brief Chargeur de fonctions OpenGL : rend l'adresse d'une fonction d'après son nom.
	 */
	using NkGLGetProcAddressFn = void *(*)(const char *);
	/**
	 * @typedef NkPresentCallback
	 * @brief Rappel de présentation : s'il est fourni, il REMPLACE la présentation native (OpenGL et logiciel).
	 */
	using NkPresentCallback = NkFunction<void()>;
	/**
	 * @typedef NkResizeCallback
	 * @brief Rappel appelé après le redimensionnement du périphérique (OpenGL et logiciel), avec la nouvelle largeur
	 *        et la nouvelle hauteur ; sa valeur de retour n'est pas lue.
	 */
	using NkResizeCallback = NkFunction<bool(uint32, uint32)>;

	/**
	 * @struct NkDeviceInitInfo
	 * @brief Paramètres de création d'un périphérique : API, contexte, surface native, taille, état réduit, rappels.
	 * @note api et width/height l'emportent sur context.api et surface.width/height quand ils sont posés : lire
	 *       NkDeviceInitApi, NkDeviceInitWidth et NkDeviceInitHeight plutôt que les champs.
	 */
	struct NkDeviceInitInfo {
			/// @brief API demandée ; l'emporte sur context.api quand elle est posée
			NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_None;
			NkContextDesc context{}; ///< description du contexte graphique
			NkSurfaceDesc surface{}; ///< surface native de la fenêtre

			uint32 width = 0; ///< largeur ; l'emporte sur surface.width quand elle est posée
			uint32 height = 0; ///< hauteur ; l'emporte sur surface.height quand elle est posée
			bool minimized = false; ///< vrai si la fenêtre est réduite à la création

			NkPresentCallback presentCallback{}; ///< rappel de présentation
			NkResizeCallback resizeCallback{}; ///< rappel de redimensionnement
	};

	/**
	 * @fn NkDeviceInitApi
	 * @brief API effective d'une création de périphérique.
	 * @param init Paramètres de création.
	 * @return init.api s'il est posé, sinon init.context.api.
	 */
	inline NkGraphicsApi NkDeviceInitApi(const NkDeviceInitInfo &init) {
		if (init.api != NkGraphicsApi::NK_GraphicsApi_None)
			return init.api;
		return init.context.api;
	}

	/**
	 * @fn NkDeviceInitWidth
	 * @brief Largeur effective d'une création de périphérique.
	 * @param init Paramètres de création.
	 * @return init.width s'il est positif, sinon la largeur de la surface.
	 */
	inline uint32 NkDeviceInitWidth(const NkDeviceInitInfo &init) {
		return init.width > 0 ? init.width : init.surface.width;
	}

	/**
	 * @fn NkDeviceInitHeight
	 * @brief Hauteur effective d'une création de périphérique.
	 * @param init Paramètres de création.
	 * @return init.height s'il est positif, sinon la hauteur de la surface.
	 */
	inline uint32 NkDeviceInitHeight(const NkDeviceInitInfo &init) {
		return init.height > 0 ? init.height : init.surface.height;
	}

	/**
	 * @fn NkDeviceInitComputeEnabledForApi
	 * @brief Dit si un dorsal doit activer le calcul (compute) ; c'est ce que lisent les dorsaux.
	 * @param init Paramètres de création.
	 * @param api API du dorsal.
	 * @return Vrai si context.compute.enable est faux (non réglé) ; sinon context.IsComputeEnabledForApi(api).
	 */
	inline bool NkDeviceInitComputeEnabledForApi(const NkDeviceInitInfo &init, NkGraphicsApi api) {
		if (!init.context.compute.enable) {
			// Backward-compatible default: compute remains enabled unless explicitly configured.
			return true;
		}
		return init.context.IsComputeEnabledForApi(api);
	}

} // namespace nkentseu
