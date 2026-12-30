/**
 * @file NkUWPEventSystem.h
 * @brief Données UWP du système d'événements (NkEventSystem).
 * @details UWP platform data for NkEventSystem
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKUWPEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKUWPEVENTSYSTEM_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_UWP)

namespace nkentseu {

	/// @brief Données du système d'événements propres à cette plateforme.
	struct NkEventSystemData {
			bool mInitialized = false; ///< Vrai une fois le système d'événements initialisé.
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_UWP

#endif // __NKENTSEU_NKWINDOW_NKUWPEVENTSYSTEM_H__
