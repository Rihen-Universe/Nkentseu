/**
 * @file NkUIKitWindow.h
 * @brief UIKit (iOS/tvOS) platform data for NkWindow (data only)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKUIKITWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKUIKITWINDOW_H__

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
			UIWindow *mUIWindow = nullptr; ///< Fenêtre native.
			UIView *mUIView = nullptr; ///< Vue de contenu de la fenêtre.
			CAMetalLayer *mMetalLayer = nullptr; ///< Calque Metal de la vue, pour le rendu.
			UIView *mParentView = nullptr; ///< Vue parente ; nullptr si la vue est à la racine.
#ifdef __OBJC__
			id mScreenConnectObserver = nil;	///< token UIScreenDidConnect
			id mScreenDisconnectObserver = nil; ///< token UIScreenDidDisconnect
#else
			void *mScreenConnectObserver = nullptr; ///< Jeton d'observation du branchement d'un écran.
			void *mScreenDisconnectObserver = nullptr; ///< Jeton d'observation du débranchement d'un écran.
#endif
			NkSurfaceHints mAppliedHints{}; ///< Hints de surface appliqués à la création.
			uint32 mWidth = 0; ///< Largeur courante, en pixels.
			uint32 mHeight = 0; ///< Hauteur courante, en pixels.
			bool mVisible = false; ///< Vrai si la fenêtre est visible.
			bool mFullscreen = false; ///< Vrai si la fenêtre est en plein écran.
			bool mExternal = false; ///< Vrai : fenêtre native fournie par l'application, non créée par NKWindow.
			bool mOwnsWindow = true; ///< Vrai : NKWindow a créé la fenêtre native et la détruit.
			bool mOwnsView = false; ///< Vrai : NKWindow a créé la vue native et la détruit.
			bool mSoftKeyboardVisible = false; ///< clavier logiciel iOS actif
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKUIKITWINDOW_H__
