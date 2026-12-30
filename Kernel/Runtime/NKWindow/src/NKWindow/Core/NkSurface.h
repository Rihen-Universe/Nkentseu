/**
 * @file NkSurface.h
 * @brief Descripteur de surface natif rendu par NkWindow::GetSurfaceDesc().
 * @details Ce struct est le SEUL point de contact entre NkWindow et les backends
 *          graphiques. NkWindow ne sait pas qui le consomme.
 *
 *          Suffisance par API :
 *            OpenGL/WGL  (Windows)  : hwnd + hinstance          → GetDC(hwnd)
 *            OpenGL/GLX  (XLib)     : display + window + screen + appliedHints
 *            OpenGL/GLX  (XCB)      : connection + window + screen + appliedHints
 *            OpenGL/EGL  (Wayland)  : display(wl) + surface(wl)
 *            OpenGL/EGL  (Android)  : nativeWindow (ANativeWindow*)
 *            OpenGL/EGL  (HarmonyOS): ohNativeWindow (OHNativeWindow*)
 *                                     → même API EGL que Android, format RGBA8888
 *            OpenGL/WebGL(WASM)     : canvasId
 *            Vulkan                 : tous les handles natifs suffisent
 *            Metal                  : view + metalLayer
 *            DirectX 11/12          : hwnd + hinstance
 *            Software               : tous (pixel buffer géré par le contexte)
 * @ingroup NKWindow
 * @note C'est le seul point de contact entre la fenêtre et les dorsaux graphiques.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NkTypes.h"
#include "NkSurfaceHint.h"
#include "NKPlatform/NkPlatformDetect.h"

// -----------------------------------------------------------------------------
// NK_OBJC_NOT_RETAINED : pointeur Objective-C qui DESIGNE sans POSSEDER (2026-09-30)
//
// NKRHI et NKCanvas compilent leurs .mm sous ARC (objcarc() de Jenga 2.8.8),
// NKWindow non (retain/release manuel). Sous ARC, un membre `NSView *` d'une
// struct C++ devient __strong : la struct cesse d'etre triviale DANS CES SEULES
// unites, alors que NKWindow et le C++ la voient triviale. Meme struct, deux
// definitions (ODR), et surtout un release de trop a la destruction de chaque
// copie : `const NkSurfaceDesc surf = window.GetSurfaceDesc();` (NkMetalContext)
// relachait la vue et le calque de la fenetre sans les avoir retenus.
// Le descripteur ne possede rien : NkWindow possede la vue et le calque.
// __unsafe_unretained garde la struct triviale et identique partout ; hors ARC
// la macro est vide (rien ne change pour NKWindow ni pour le C++).
// -----------------------------------------------------------------------------
#ifndef NK_OBJC_NOT_RETAINED
#if defined(__OBJC__) && defined(__clang__)
#if __has_feature(objc_arc)
#define NK_OBJC_NOT_RETAINED __unsafe_unretained
#endif
#endif
#endif
#ifndef NK_OBJC_NOT_RETAINED
#define NK_OBJC_NOT_RETAINED
#endif

// Inclusions natives conditionnelles
#if defined(NKENTSEU_FORCE_WINDOWING_NOOP_ONLY)
// rien

#elif defined(NKENTSEU_PLATFORM_UWP) || defined(NKENTSEU_PLATFORM_XBOX)
// handle opaque

#elif defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#elif defined(NKENTSEU_PLATFORM_MACOS)
#ifdef __OBJC__
@class NSView;
@class CAMetalLayer;
#else
using NSView = struct objc_object; ///< Type opaque de la vue native de macOS, hors Objective-C.
// (10/10) LA DEFINITION DU SDK VULKAN (vulkan_metal.h : typedef void CAMetalLayer;).
// Les deux en-tetes se rencontrent dans NKCanvas des que Vulkan est actif (Mac de
// Karl, SDK LunarG) : struct objc_object contredisait le SDK, 16 erreurs dans 8
// fichiers. Redire le MEME typedef est permis en C++ ; Objective-C++ garde @class.
// Avant : using CAMetalLayer = struct objc_object;
typedef void CAMetalLayer;
#endif

#elif defined(NKENTSEU_PLATFORM_IOS)
#ifdef __OBJC__
@class UIView;
@class CAMetalLayer;
#else
using UIView = struct objc_object; ///< Type opaque de la vue native d'iOS, hors Objective-C.
// (10/10) LA DEFINITION DU SDK VULKAN (vulkan_metal.h : typedef void CAMetalLayer;).
// Les deux en-tetes se rencontrent dans NKCanvas des que Vulkan est actif (Mac de
// Karl, SDK LunarG) : struct objc_object contredisait le SDK, 16 erreurs dans 8
// fichiers. Redire le MEME typedef est permis en C++ ; Objective-C++ garde @class.
// Avant : using CAMetalLayer = struct objc_object;
typedef void CAMetalLayer;
#endif

#elif defined(NKENTSEU_WINDOWING_XCB)
#include <xcb/xcb.h>

#elif defined(NKENTSEU_WINDOWING_XLIB)
#include <X11/Xlib.h>

#elif defined(NKENTSEU_WINDOWING_WAYLAND)
#include <wayland-client.h>
#include <wayland-cursor.h>
#include <xkbcommon/xkbcommon.h>
struct wl_display;
struct wl_surface;
struct wl_buffer;

#elif defined(NKENTSEU_PLATFORM_ANDROID)
#include <android/native_window.h>

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
// HarmonyOS : OHNativeWindow est le handle de surface native.
// Il est fourni par OH_NativeXComponent_Callback::OnSurfaceCreated()
// et passé au backend graphique (Vulkan, OpenGL ES, Software).
//
// Note : l'include exact dépend du NDK OHOS installé.
// Si external_window.h n'est pas disponible, on utilise void*.
#if __has_include(<native_window/external_window.h>)
#include <native_window/external_window.h>
#else
// Forward declaration minimaliste si l'include n'est pas dispo
struct OHNativeWindow;
#endif
#endif

namespace nkentseu {

	// ---------------------------------------------------------------------------
	// NkSurfaceDesc
	// ---------------------------------------------------------------------------
	/**
	 * @struct NkSurfaceDesc
	 * @brief Poignées natives d'une fenêtre : de quoi créer un contexte OpenGL, Vulkan, Metal ou DirectX.
	 * @note La structure ne possède rien : la fenêtre garde la propriété des poignées.
	 * @ingroup NKWindow
	 */
	struct NkSurfaceDesc {
			/// @brief --- Dimensions physiques (pixels) ---
			uint32 width = 0;
			uint32 height = 0; ///< Hauteur en pixels physiques.
			float dpi = 1.f; ///< Facteur d'échelle de l'écran.

			// --- Handles natifs (conditionnel par plateforme) ---

#if defined(NKENTSEU_FORCE_WINDOWING_NOOP_ONLY)
			void *dummy = nullptr; ///< Aucune surface native (fenêtrage sans effet).

#elif defined(NKENTSEU_PLATFORM_UWP) || defined(NKENTSEU_PLATFORM_XBOX)
			void *nativeWindow = nullptr; ///< Fenêtre native, opaque.

#elif defined(NKENTSEU_PLATFORM_WINDOWS)
			HWND hwnd = nullptr; ///< Fenêtre Win32.
			HINSTANCE hinstance = nullptr; ///< Instance du module.
			// HDC délibérément absent : il est éphémère.

#elif defined(NKENTSEU_PLATFORM_MACOS)
			NSView *NK_OBJC_NOT_RETAINED view = nullptr; ///< Vue native, non retenue.
			CAMetalLayer *NK_OBJC_NOT_RETAINED metalLayer = nullptr; ///< Couche Metal, non retenue.

#elif defined(NKENTSEU_PLATFORM_IOS)
			UIView *NK_OBJC_NOT_RETAINED view = nullptr; ///< Vue native, non retenue.
			CAMetalLayer *NK_OBJC_NOT_RETAINED metalLayer = nullptr; ///< Couche Metal, non retenue.

#elif defined(NKENTSEU_WINDOWING_XCB)
			xcb_connection_t *connection = nullptr; ///< Connexion XCB.
			xcb_window_t window = 0; ///< Fenêtre XCB.
			xcb_screen_t *screen = nullptr; ///< Écran XCB.

#elif defined(NKENTSEU_WINDOWING_XLIB)
			Display *display = nullptr; ///< Affichage Xlib.
			::Window window = 0; ///< Fenêtre Xlib.
			int screen = 0; ///< Numéro de l'écran.

#elif defined(NKENTSEU_WINDOWING_WAYLAND)
			::wl_display *display = nullptr; ///< Affichage Wayland.
			::wl_surface *surface = nullptr; ///< Surface Wayland.
			bool waylandConfigured = false; ///< Vrai une fois la surface configurée par le compositeur.
			void *shmPixels = nullptr; ///< Pixels du tampon partagé (rendu logiciel).
			::wl_buffer *shmBuffer = nullptr; ///< Tampon partagé.
			uint32_t shmStride = 0; ///< Octets par ligne du tampon partagé.

#elif defined(NKENTSEU_PLATFORM_ANDROID)
			ANativeWindow *nativeWindow = nullptr; ///< Fenêtre native Android.

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
			/// @brief HarmonyOS : handle de surface natif fourni par XComponent.
			///
			/// Pipeline de création :
			///   1. ArkTS : XComponent(type='surface') → onSurfaceCreated callback
			///   2. NkHarmonyBridge.ts → appelle C++ via N-API
			///   3. NkHarmonyOnSurfaceCreated(component, window) → stocke window
			///   4. NkHarmonyWindow remplit cette struct et appelle OnResize()
			///
			/// Backends qui utilisent ohNativeWindow :
			///   Vulkan     → VkSurfaceKHR via VK_OHOS_surface (si dispo)
			///                ou EGL + vkGetPhysicalDeviceSurfaceSupportKHR
			///   OpenGL ES  → EGLSurface via eglCreateWindowSurface()
			///   Software   → OH_NativeWindow_NativeWindowRequestBuffer()
			///                ou callback bridge ArkTS (presentCallback)
			OHNativeWindow *ohNativeWindow = nullptr;

			/// @brief GENERATION de la surface, incrementee a CHAQUE creation.
			///
			/// Indispensable : quand l'application revient d'arriere-plan, le
			/// systeme detruit puis recree la surface du XComponent en
			/// REUTILISANT SOUVENT LA MEME ADRESSE. Un backend qui compare
			/// seulement `ohNativeWindow` conclut alors « rien n'a change » et
			/// garde son EGLSurface : qui pointe pourtant sur une file de
			/// tampons morte. Symptome observe : la 3D disparait, la 2D deja
			/// chargee continue de s'afficher, et le pilote signale
			/// « eglSwapBuffers : sync get ret 0 error 1 » sans autre erreur.
			///
			/// Comparer la generation tranche sans ambiguite.
			uint32 ohSurfaceGeneration = 0;

			/// @brief Callback de présentation pour le backend Software (optionnel).
			/// Signature : void(*)(const uint8* pixels, uint32 w, uint32 h)
			/// Fourni par NkHarmonyBridge si OHNativeWindow n'est pas utilisable
			/// directement (ex: émulateur DevEco Studio sans accès aux buffers).
			void *presentCallback = nullptr;

			/// @brief Identifiant du XComponent ArkTS (pour debug et routing multi-surface)
			const char *xComponentId = nullptr;

#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			const char *canvasId = "#canvas"; ///< Sélecteur du canevas de la page.

#else
			void *dummy = nullptr; ///< Aucune surface native.
#endif

			/// @brief --- Hints appliqués pendant la création de la fenêtre ---
			NkSurfaceHints appliedHints;

			// --- Validation ---
			/**
			 * @fn IsValid
			 * @brief Dit si les poignées de la plateforme courante sont renseignées.
			 * @return true si la surface peut servir à créer un contexte graphique.
			 */
			bool IsValid() const {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				return hwnd != nullptr && width > 0 && height > 0;
#elif defined(NKENTSEU_WINDOWING_XLIB)
				return display != nullptr && window != 0 && width > 0;
#elif defined(NKENTSEU_WINDOWING_XCB)
				return connection != nullptr && window != 0 && width > 0;
#elif defined(NKENTSEU_WINDOWING_WAYLAND)
				return display != nullptr && surface != nullptr && width > 0;
#elif defined(NKENTSEU_PLATFORM_ANDROID)
				return nativeWindow != nullptr && width > 0;
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
				// La surface peut être valide même sans ohNativeWindow si
				// le callback bridge est fourni (présentation via ArkTS).
				return (ohNativeWindow != nullptr || presentCallback != nullptr) && width > 0 && height > 0;
#elif defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_IOS)
				return view != nullptr && width > 0;
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
				return canvasId != nullptr && width > 0;
#else
				return width > 0 && height > 0;
#endif
			}
	};

} // namespace nkentseu