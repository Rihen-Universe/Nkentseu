// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkXboxEventSystem.h
 * @brief Données Xbox du système d'événements (NkEventSystem).
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKXBOXEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKXBOXEVENTSYSTEM_H__
// =============================================================================
// NkXboxEventSystem.h - Xbox platform data for NkEventSystem
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_XBOX)

namespace nkentseu {

	struct NkEventSystemData {
			bool mInitialized = false;
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_XBOX

#endif // __NKENTSEU_NKWINDOW_NKXBOXEVENTSYSTEM_H__
