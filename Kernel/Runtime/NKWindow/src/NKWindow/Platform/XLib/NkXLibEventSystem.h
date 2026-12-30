/**
 * @file NkXLibEventSystem.h
 * @brief Données XLib du système d'événements (NkEventSystem).
 * @details XLib platform data for NkEventSystem
 *
 *          Pattern aligned with Win32 header:
 *          - platform-specific event state is owned by NkEventSystem::mData.
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKXLIBEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKXLIBEVENTSYSTEM_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_XLIB)

#include "NKWindow/Core/NkTypes.h"
#include <X11/Xlib.h>

namespace nkentseu {

	/// @brief Données du système d'événements propres à cette plateforme.
	struct NkEventSystemData {
			::Display *mDisplay = nullptr; ///< Connexion au serveur X.
			int32 mPrevMouseX = 0; ///< Abscisse précédente de la souris, pour le déplacement relatif.
			int32 mPrevMouseY = 0; ///< Ordonnée précédente de la souris, pour le déplacement relatif.
			bool mInitialized = false; ///< Vrai une fois le système d'événements initialisé.
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_XLIB

#endif // __NKENTSEU_NKWINDOW_NKXLIBEVENTSYSTEM_H__
