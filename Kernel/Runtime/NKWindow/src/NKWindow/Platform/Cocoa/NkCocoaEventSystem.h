// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkCocoaEventSystem.h - Cocoa platform data for NkEventSystem
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

namespace nkentseu {

	struct NkEventSystemData {
			bool mInitialized = false;
	};

	// (17/12/2026, M1, fenetres-mac-1) LE RENDU PENDANT LE REDIMENSIONNEMENT EN DIRECT. AppKit redimensionne une fenetre
	// dans SA boucle de suivi, a l'interieur de [NSApp sendEvent:] (PumpOS) : la boucle de l'application est bloquee
	// jusqu'au relachement. Le delegue de la fenetre (NkCocoaWindow.mm) rappelle alors l'image de l'application
	// (NkEventSystem::InvokeSizeMoveFrame), comme la minuterie de WM_ENTERSIZEMOVE sous Win32 -- mais SEULEMENT pendant un
	// envoi d'evenement : un zoom ou un plein ecran demandes par l'application depuis son image ne doivent pas la rappeler
	// dans son image (re-entree).
	void NkCocoaPompeEntrer();		  ///< avant [NSApp sendEvent:]
	void NkCocoaPompeSortir();		  ///< apres [NSApp sendEvent:]
	bool NkCocoaDansLaPompe();		  ///< vrai pendant un [NSApp sendEvent:] de la pompe
	void NkCocoaRedimDirectNoter();	  ///< le delegue : un redimensionnement en direct a commence pendant cet envoi
	unsigned long NkCocoaAppuisDuSysteme(); ///< appuis rendus au systeme (son redimensionnement) : sonde de la CI
	unsigned long NkCocoaAppuisVusParLaPompe(); ///< (fenetres-mac-2) appuis gauches sortis de la file par la pompe : sonde de la CI

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS
