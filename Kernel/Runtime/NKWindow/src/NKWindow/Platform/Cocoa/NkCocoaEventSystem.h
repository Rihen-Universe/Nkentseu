// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCocoaEventSystem.h
 * @brief Données Cocoa du système d'événements (NkEventSystem).
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKCOCOAEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKCOCOAEVENTSYSTEM_H__
// =============================================================================
// NkCocoaEventSystem.h - Cocoa platform data for NkEventSystem
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

namespace nkentseu {

	struct NkEventSystemData {
			bool mInitialized = false;
	};

	// (17/12/2026, M1) LE RENDU PENDANT LE REDIMENSIONNEMENT EN DIRECT. AppKit redimensionne une
	// fenetre dans SA boucle de suivi, a l'interieur de [NSApp sendEvent:] (PumpOS) : la boucle de l'application est
	// bloquee jusqu'au relachement. Le delegue de la fenetre (NkCocoaWindow.mm) rappelle alors l'image de l'application
	// (NkEventSystem::InvokeSizeMoveFrame), comme la minuterie de WM_ENTERSIZEMOVE sous Win32 -- mais SEULEMENT pendant
	// un envoi d'evenement : un zoom ou un plein ecran demandes par l'application depuis son image ne doivent pas la
	// rappeler dans son image (re-entree).
	void NkCocoaPumpEnter();			  ///< avant [NSApp sendEvent:]
	void NkCocoaPumpExit();				  ///< apres [NSApp sendEvent:]
	bool NkCocoaInPump();				  ///< vrai pendant un [NSApp sendEvent:] de la pompe
	void NkCocoaResizeDirectRecord();	  ///< le delegue : un redimensionnement en direct a commence pendant cet envoi
	unsigned long NkCocoaSystemPresses(); ///< appuis rendus au systeme (son redimensionnement) : sonde de la CI
	unsigned long
	NkCocoaPressesSeenByPump(); ///< appuis gauches sortis de la file par la pompe : sonde de la CI

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS

#endif // __NKENTSEU_NKWINDOW_NKCOCOAEVENTSYSTEM_H__
