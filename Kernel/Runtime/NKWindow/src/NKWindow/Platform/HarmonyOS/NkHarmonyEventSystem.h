// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkHarmonyEventSystem.h
 * @brief Données HarmonyOS du système d'événements (NkEventSystem) : des données seulement.
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKHARMONYEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKHARMONYEVENTSYSTEM_H__
// =============================================================================
// NkHarmonyEventSystem.h — HarmonyOS platform data for NkEventSystem (data only)
//
// Miroir de NkAndroidEventSystem.h adapté à HarmonyOS.
//
// Sur HarmonyOS, les événements tactiles et de cycle de vie de surface
// arrivent via les callbacks OH_NativeXComponent_Callback et
// OH_NativeXComponent_MouseEvent_Callback enregistrés au démarrage
// de la NativeAbility.
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_HARMONYOS)

#include <ace/xcomponent/native_interface_xcomponent.h>

namespace nkentseu {

	// -------------------------------------------------------------------------
	// NkEventSystemData — données opaques portées par NkEventSystem::mData
	// -------------------------------------------------------------------------

	struct NkEventSystemData {
			// XComponent courant (registré via NkHarmonyOnSurfaceCreated)
			OH_NativeXComponent *mXComponent = nullptr;

			// true après Init(), false après Shutdown()
			bool mInitialized = false;
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_HARMONYOS

#endif // __NKENTSEU_NKWINDOW_NKHARMONYEVENTSYSTEM_H__
