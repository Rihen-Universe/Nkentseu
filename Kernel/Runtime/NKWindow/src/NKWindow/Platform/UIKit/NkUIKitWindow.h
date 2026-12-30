// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKUIKITWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKUIKITWINDOW_H__
// =============================================================================
// NkUIKitWindow.h - UIKit (iOS/tvOS) platform data for NkWindow (data only)
// =============================================================================

#ifdef __OBJC__
#import <UIKit/UIKit.h>
#import <QuartzCore/CAMetalLayer.h>
#else
struct objc_object;
/**
 * @typedef UIWindow
 * @brief Déclaration avancée de UIWindow, la fenêtre native iOS, pour les unités qui ne sont pas en Objective-C++
 * (alias de `struct objc_object`).
 */
using UIWindow = struct objc_object;
/**
 * @typedef UIView
 * @brief Déclaration avancée de UIView, la vue native iOS, pour les unités qui ne sont pas en Objective-C++ (alias de
 * `struct objc_object`).
 */
using UIView = struct objc_object;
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

namespace nkentseu {

	/**
	 * @struct NkWindowData
	 * @brief Données natives d'une fenêtre iOS (UIKit) embarquées dans NkWindow : fenêtre, vue, couche Metal, vue
	 * parente et observateurs d'écrans.
	 */
	struct NkWindowData {
			UIWindow *mUIWindow = nullptr;
			UIView *mUIView = nullptr;
			CAMetalLayer *mMetalLayer = nullptr;
			UIView *mParentView = nullptr;
#ifdef __OBJC__
			id mScreenConnectObserver = nil;	// token UIScreenDidConnect
			id mScreenDisconnectObserver = nil; // token UIScreenDidDisconnect
#else
			void *mScreenConnectObserver = nullptr;
			void *mScreenDisconnectObserver = nullptr;
#endif
			NkSurfaceHints mAppliedHints{};
			uint32 mWidth = 0;
			uint32 mHeight = 0;
			bool mVisible = false;
			bool mFullscreen = false;
			bool mExternal = false;
			bool mOwnsWindow = true;
			bool mOwnsView = false;
			bool mSoftKeyboardVisible = false; ///< clavier logiciel iOS actif
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKUIKITWINDOW_H__
