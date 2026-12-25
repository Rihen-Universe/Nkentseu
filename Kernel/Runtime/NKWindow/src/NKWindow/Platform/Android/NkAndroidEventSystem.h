// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
/**
 * @file NkAndroidEventSystem.h
 * @brief Données Android du système d'événements (NkEventSystem) : des données seulement.
 * @ingroup NKWindow
 */
#pragma once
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
