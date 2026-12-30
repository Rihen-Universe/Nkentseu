/**
 * @file NkWaylandEventSystem.h
 * @brief Données Wayland du système d'événements (NkEventSystem).
 * @details Wayland platform data for NkEventSystem
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWAYLANDEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKWAYLANDEVENTSYSTEM_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_WAYLAND)

struct wl_display;
struct wl_seat;

namespace nkentseu {

	class NkEventSystem;

	/// @brief Données du système d'événements propres à cette plateforme.
	struct NkEventSystemData {
			::wl_display *mDisplay = nullptr; ///< Connexion au compositeur.
	};

	// Attache le listener wl_seat dès que le seat est disponible.
	// Appelé tôt dans la création de fenêtre pour ne pas rater l'event
	// initial "capabilities" (clavier/pointeur).
	void NkWaylandAttachSeatListener(NkEventSystem *eventSystem, ::wl_seat *seat);
	void NkWaylandNotifySeatDestroy(::wl_seat *seat);

	/// @brief Serial du dernier evenement d'entree pointeur (bouton/enter). Requis par
	/// xdg_toplevel_move / xdg_toplevel_resize (grab implicite cote compositeur).
	unsigned int NkWaylandLastInputSerial();

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_WAYLAND

#endif // __NKENTSEU_NKWINDOW_NKWAYLANDEVENTSYSTEM_H__
