/**
 * @file NkAndroidEventSystem.h
 * @brief Données Android du système d'événements (NkEventSystem) : des données seulement.
 * @details Android platform data for NkEventSystem (data only)
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKANDROIDEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKANDROIDEVENTSYSTEM_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_ANDROID)

struct android_app;

namespace nkentseu {

	/// @brief Données du système d'événements propres à cette plateforme.
	struct NkEventSystemData {
			struct android_app *mAndroidApp = nullptr;
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_ANDROID

#endif // __NKENTSEU_NKWINDOW_NKANDROIDEVENTSYSTEM_H__
