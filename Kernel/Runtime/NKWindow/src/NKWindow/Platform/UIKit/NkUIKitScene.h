// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkUIKitScene.h : la scène iOS courante, entre le point d'entrée et les fenêtres.
//
// (16/12/2026) Depuis iOS 13, l'interface d'une application vit dans une SCÈNE (UIWindowScene), et Apple
// l'exige pour toute application construite avec le SDK d'iOS 27 (TN3187, lu le 16/12/2026). Le point d'entrée
// (EntryPoints/NkAppleMobileMain.mm) reçoit la scène et ses changements d'état ; NkUIKitWindow.mm y crée ses fenêtres.
// Objective-C++ seulement : aucun en-tête C++ ne l'inclut.
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKUIKITSCENE_H__
#define __NKENTSEU_NKWINDOW_NKUIKITSCENE_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_IOS) && defined(__OBJC__)

#import <UIKit/UIKit.h>

namespace nkentseu {

	/// @brief La scène de l'application, nil tant qu'iOS ne l'a pas donnée (ou sans cycle de vie par scènes).
	UIWindowScene *NkUIKitSceneCurrent();

	/// @brief Change de scène (nil : la scène est rendue au système). Les fenêtres déjà ouvertes la suivent.
	void NkUIKitSetScene(UIWindowScene *scene);

	/// @brief Départ en arrière-plan (vrai) ou retour (faux) : NkWindowHiddenEvent, puis NkWindowShownEvent.
	///        Deux appels de suite dans le même sens n'envoient qu'un événement.
	void NkUIKitSetBackground(bool background);

	/// @brief L'application a la main (vrai) ou un appel, le centre de contrôle... est passé devant (faux).
	void NkUIKitSetFocus(bool active);

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_IOS && __OBJC__

#endif // __NKENTSEU_NKWINDOW_NKUIKITSCENE_H__
