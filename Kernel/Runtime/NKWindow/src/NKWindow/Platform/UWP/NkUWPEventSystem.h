// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkUWPEventSystem.h
 * @brief Données UWP du système d'événements (NkEventSystem).
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKUWPEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKUWPEVENTSYSTEM_H__
// =============================================================================
// NkUWPEventSystem.h - UWP platform data for NkEventSystem
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_UWP)

namespace nkentseu {

	struct NkEventSystemData {
			bool mInitialized = false;
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_UWP

#endif // __NKENTSEU_NKWINDOW_NKUWPEVENTSYSTEM_H__
