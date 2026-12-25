// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once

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
