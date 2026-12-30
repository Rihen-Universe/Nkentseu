// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKNOOPEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKNOOPEVENTSYSTEM_H__

// =============================================================================
// NkNoopEventSystem.h - No-op platform data for NkEventSystem (data only)
// =============================================================================

namespace nkentseu {

	/**
	 * @struct NkEventSystemData
	 * @brief Données natives du système d'événements sans plateforme : seulement un drapeau d'initialisation.
	 */
	struct NkEventSystemData {
			bool mInitialized = false;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKNOOPEVENTSYSTEM_H__
