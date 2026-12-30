// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKCOCOAWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKCOCOAWINDOW_H__
// =============================================================================
// NkCocoaWindow.h - Cocoa (macOS) platform data for NkWindow (data only)
// =============================================================================

#ifdef __OBJC__
#import <AppKit/AppKit.h>
#import <QuartzCore/CAMetalLayer.h>
#else
struct objc_object;
/**
 * @typedef NSWindow
 * @brief Déclaration avancée de NSWindow, la fenêtre native macOS, pour les unités qui ne sont pas en Objective-C++
 * (alias de `struct objc_object`).
 */
using NSWindow = struct objc_object;
/**
 * @typedef NSView
 * @brief Déclaration avancée de NSView, la vue native macOS, pour les unités qui ne sont pas en Objective-C++ (alias de
 * `struct objc_object`).
 */
using NSView = struct objc_object;
// (10/10) LA DEFINITION DU SDK VULKAN (vulkan_metal.h : typedef void CAMetalLayer;).
// Les deux en-tetes se rencontrent dans NKCanvas des que Vulkan est actif (Mac de
// Karl, SDK LunarG) : struct objc_object contredisait le SDK, 16 erreurs dans 8
// fichiers. Redire le MEME typedef est permis en C++ ; Objective-C++ garde @class.
// Avant : using CAMetalLayer = struct objc_object;
/**
 * @typedef CAMetalLayer
 * @brief Déclaration de CAMetalLayer (couche Metal) pour les unités sans Objective-C++ : le même `typedef void` que
 * celui du SDK Vulkan.
 */
typedef void CAMetalLayer;
#endif

#include "NKWindow/Core/NkTypes.h"
#include "NKWindow/Core/NkSurfaceHint.h"
#include "NKWindow/Core/NkSurface.h" // NK_OBJC_NOT_RETAINED

namespace nkentseu {

	// Membres Objective-C en NK_OBJC_NOT_RETAINED (voir NkSurface.h) : NkWindow
	// est inclus par des unites ARC (NKCanvas, NKRHI) ; ses donnees doivent y
	// garder la MEME definition triviale que dans NKWindow (retain/release
	// manuel, ou ce sont ces membres qui portent les references).
	/**
	 * @struct NkWindowData
	 * @brief Données natives d'une fenêtre macOS (Cocoa) embarquées dans NkWindow : fenêtre, vue, couche Metal, fenêtre
	 * parente et observateurs d'écrans.
	 */
	struct NkWindowData {
			NSWindow *NK_OBJC_NOT_RETAINED mNSWindow = nullptr;
			NSView *NK_OBJC_NOT_RETAINED mNSView = nullptr;
			CAMetalLayer *NK_OBJC_NOT_RETAINED mMetalLayer = nullptr;
			NSWindow *NK_OBJC_NOT_RETAINED mParentWindow = nullptr;
#ifdef __OBJC__
			id NK_OBJC_NOT_RETAINED mDelegate = nil;	   // NkCocoaWindowDelegate*
			id NK_OBJC_NOT_RETAINED mScreenObserver = nil; // token NSNotificationCenter (hot-plug écrans)
#else
			void *mDelegate = nullptr;
			void *mScreenObserver = nullptr;
#endif
			NkSurfaceHints mAppliedHints{};
			uint32 mWidth = 0;
			uint32 mHeight = 0;
			bool mVisible = false;
			bool mFullscreen = false;
			bool mExternal = false;
			bool mOwnsWindow = true;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKCOCOAWINDOW_H__
