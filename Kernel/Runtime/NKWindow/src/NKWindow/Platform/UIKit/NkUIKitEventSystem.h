/**
 * @file NkUIKitEventSystem.h
 * @brief Données UIKit du système d'événements (NkEventSystem).
 * @details UIKit platform data for NkEventSystem
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKUIKITEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKUIKITEVENTSYSTEM_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_IOS)

namespace nkentseu {

	/// @brief Données du système d'événements propres à cette plateforme.
	struct NkEventSystemData {
			bool mInitialized = false; ///< Vrai une fois le système d'événements initialisé.
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_IOS

#endif // __NKENTSEU_NKWINDOW_NKUIKITEVENTSYSTEM_H__
