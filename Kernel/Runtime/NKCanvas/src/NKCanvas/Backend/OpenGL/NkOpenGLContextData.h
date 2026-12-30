/**
 * @file NkOpenGLContextData.h
 * @brief Les objets natifs d'un contexte OpenGL, par plateforme.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKOPENGLCONTEXTDATA_H__
#define __NKENTSEU_NKCANVAS_NKOPENGLCONTEXTDATA_H__
#include "NKCore/NkTypes.h"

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
 * @brief Type de wglCreateContextAttribsARB (Windows), chargé à la main quand NK_NO_GLAD2 est défini.
 */
using PFNWGLCREATECONTEXTATTRIBSARBPROC = HGLRC(WINAPI *)(HDC, HGLRC, const int *);
/**
 * @typedef PFNWGLCHOOSEPIXELFORMATARBPROC
 * @brief Type de wglChoosePixelFormatARB (Windows), chargé à la main quand NK_NO_GLAD2 est défini.
 */
using PFNWGLCHOOSEPIXELFORMATARBPROC = BOOL(WINAPI *)(HDC, const int *, const FLOAT *, UINT, int *, UINT *);
/**
 * @typedef PFNWGLSWAPINTERVALEXTPROC
 * @brief Type de wglSwapIntervalEXT (Windows), chargé à la main quand NK_NO_GLAD2 est défini.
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
// NE PAS inclure NkX11Clean.h ici : ce fichier est du code X11/GLX pur et il a
// besoin de `None` (Drawable nul de glXMakeCurrent, terminateur des listes
// d'attributs GLX). La neutralisation appartient aux en-tetes moteur qui
// declarent des enumerations en conflit : NKGui.h et NkDeviceInitInfo.h
// l'incluent chez eux, juste avant leurs propres declarations : c'est le bon
// point d'application. L'inclure ici retirait `None` a ses utilisateurs
// legitimes : 5 erreurs dans NkOpenGLContext.cpp, en configuration XCB
// uniquement (la branche XLib ci-dessus ne l'a jamais inclus, et compile).
#ifndef NK_NO_GLAD2
#include <glad/glx.h>
#else
#include <GL/glx.h>
#endif

#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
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
/// @brief Aligné sur NkCocoaWindow.h (using = objc_object), comme la branche iOS
/// ci-dessous : `struct NSView;` entrait en conflit « struct vs type alias »
/// dès qu'une unité .cpp non-ObjC incluait les deux en-têtes (révélé par la
/// première CI macOS, 2026-08-11).
using NSOpenGLContext = struct objc_object;
/// @brief Alias du format de pixels Cocoa pour les unités non Objective-C.
using NSOpenGLPixelFormat = struct objc_object;
/// @brief Alias de la vue Cocoa pour les unités non Objective-C.
using NSView = struct objc_object;
#endif

#elif defined(NKENTSEU_PLATFORM_IOS)
#ifdef __OBJC__
#import <UIKit/UIKit.h>
#import <OpenGLES/ES3/gl.h>
#else
// Aligne UIView sur NkUIKitWindow.h (using = objc_object) pour éviter un
// conflit "struct vs type alias" quand les deux en-têtes sont dans la même
// unité de compilation .cpp (non-ObjC).
struct EAGLContext;
/// @brief Alias de la vue UIKit pour les unités non Objective-C.
using UIView = struct objc_object;
#endif

#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include <emscripten/html5.h>
#endif

namespace nkentseu {

	/**
	 * @struct NkOpenGLContextData
	 * @brief Les objets natifs d'un contexte OpenGL, selon la plateforme : WGL (Windows), GLX (Xlib, XCB), EGL
	 *        (Wayland, Android, HarmonyOS), NSOpenGL en void* (macOS), EAGL (iOS), WebGL (Emscripten) ; puis la taille,
	 *        les chaînes du pilote et le chargeur de points d'entrée. Sur iOS, les champs changent de type selon
	 *        __OBJC__ : la même structure a deux définitions, le défaut que macOS a corrigé le 24/09/2026.
	 * @ingroup CanvasModule
	 */
	struct NkOpenGLContextData {
			/**
			 * @typedef ProcAddressFn
			 * @brief Une fonction qui rend l'adresse d'un point d'entrée OpenGL d'après son nom.
			 */
			using ProcAddressFn = void *(*)(const char *);

#if defined(NKENTSEU_PLATFORM_WINDOWS)
			HDC hdc = nullptr; ///< Contexte de périphérique Windows.
			HGLRC hglrc = nullptr; ///< Contexte de rendu WGL.
			HWND hwnd = nullptr; ///< Fenêtre Windows.
			/// @brief Stockage des fn ARB pour mode sans GLAD2
			PFNWGLCREATECONTEXTATTRIBSARBPROC _wglCreateCtxARB = nullptr;
			PFNWGLCHOOSEPIXELFORMATARBPROC _wglChoosePFARB = nullptr; ///< Fonction wglChoosePixelFormatARB.
			PFNWGLSWAPINTERVALEXTPROC _wglSwapIntervalEXT = nullptr; ///< Fonction wglSwapIntervalEXT.

#elif defined(NKENTSEU_WINDOWING_XLIB)
			Display *display = nullptr; ///< Connexion à l'affichage X.
			::Window window = 0; ///< Fenêtre X.
			GLXContext context = nullptr; ///< Contexte GLX.
			GLXFBConfig fbConfig = nullptr; ///< Configuration GLX.

#elif defined(NKENTSEU_WINDOWING_XCB)
			Display *display = nullptr; ///< bridge Xlib-xcb
			::Window window = 0; ///< Fenêtre XCB.
			GLXContext context = nullptr; ///< Contexte GLX.
			GLXFBConfig fbConfig = nullptr; ///< Configuration GLX.

#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
			EGLDisplay eglDisplay = EGL_NO_DISPLAY; ///< Affichage EGL.
			EGLSurface eglSurface = EGL_NO_SURFACE; ///< Surface EGL.
			EGLContext eglContext = EGL_NO_CONTEXT; ///< Contexte EGL.
			EGLConfig eglConfig = nullptr; ///< Configuration EGL.
			void *eglNativeWindow = nullptr; ///< wl_egl_window* (Wayland) or ANativeWindow* (Android)

#elif defined(NKENTSEU_PLATFORM_MACOS)
			/// @brief void* PARTOUT, y compris en Objective-C++ (2026-09-24). Ces champs
			/// etaient types NSOpenGLContext*/... sous __OBJC__ et void* ailleurs :
			/// la MEME structure avait deux definitions selon le fichier qui
			/// l'incluait (violation de l'ODR), et NkOpenGLContextMacOS.mm -- ecrit
			/// pour des void* (CFBridgingRetain / __bridge) -- ne compilait plus.
			/// Invisible tant que le .mm n'etait pas compile.
			void *context = nullptr;
			void *pixelFormat = nullptr; ///< Format de pixels Cocoa.
			void *view = nullptr; ///< Vue Cocoa.

#elif defined(NKENTSEU_PLATFORM_IOS)
#ifdef __OBJC__
			EAGLContext *context = nil; ///< Contexte EAGL.
			UIView *view = nil; ///< Vue UIKit.
			GLuint framebuffer = 0; ///< Tampon d'image.
			GLuint colorRenderbuffer = 0; ///< Tampon de rendu couleur.
			GLuint depthRenderbuffer = 0; ///< Tampon de rendu profondeur.
#else
			void *context = nullptr; ///< Contexte natif.
			void *view = nullptr; ///< Vue native.
			unsigned int framebuffer = 0; ///< Tampon d'image.
			unsigned int colorRenderbuffer = 0; ///< Tampon de rendu couleur.
			unsigned int depthRenderbuffer = 0; ///< Tampon de rendu profondeur.
#endif

#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			EMSCRIPTEN_WEBGL_CONTEXT_HANDLE context = 0; ///< Contexte WebGL.
			const char *canvasId = "#canvas"; ///< Sélecteur du canvas HTML.

#else
			void *dummy = nullptr; ///< Champ de remplissage pour les plateformes sans contexte.
#endif
			uint32 width = 0; ///< Largeur de la surface.
			uint32 height = 0; ///< Hauteur de la surface.
			const char *renderer = "Unknown"; ///< Nom du moteur de rendu.
			const char *vendor = "Unknown"; ///< Nom du fabricant.
			const char *version = "Unknown"; ///< Version de l'interface graphique.
			ProcAddressFn getProcAddress = nullptr; ///< Fonction de résolution des adresses OpenGL.
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKOPENGLCONTEXTDATA_H__
