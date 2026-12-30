// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkAndroidEventSystem.h
 * @brief Données Android du système d'événements (NkEventSystem) : des données seulement.
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKANDROIDEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKANDROIDEVENTSYSTEM_H__
// =============================================================================
// NkAndroidEventSystem.h — Android platform data for NkEventSystem (data only)
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_ANDROID)

struct android_app;

namespace nkentseu {

	struct NkEventSystemData {
			struct android_app *mAndroidApp = nullptr;
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_ANDROID

#endif // __NKENTSEU_NKWINDOW_NKANDROIDEVENTSYSTEM_H__
