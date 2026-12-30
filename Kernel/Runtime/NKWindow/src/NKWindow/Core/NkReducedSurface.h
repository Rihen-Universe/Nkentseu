// =============================================================================
// NKWindow/Core/NkReducedSurface.h
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// (16/12/2026) UNE SURFACE PLUS PETITE QUE L'ÉCRAN, agrandie par le système (Android : le
// compositeur, sans rien coûter à la carte graphique du jeu). Un téléphone modeste peint 0,44 fois les pixels d'un
// écran de 1080 de large. L'application pose la règle AVANT de créer sa fenêtre ; toute la fenêtre parle alors en
// pixels de la SURFACE : taille, touchers, zone sûre, densité, hauteur du clavier. Sans règle (le défaut), rien ne
// change. Ailleurs qu'Android : sans effet. À réserver aux applications dont l'orientation est bloquée : une rotation
// garderait les proportions d'avant.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKREDUCEDSURFACE_H__
#define __NKENTSEU_NKWINDOW_NKREDUCEDSURFACE_H__

/**
 * @file NkReducedSurface.h
 * @brief Surface plus petite que l'écran, agrandie par le système (Android).
 * @ingroup NKWindow
 */

#include "NKCore/NkTypes.h"

namespace nkentseu {
	/**
	 * @typedef NkSurfaceRule
	 * @brief Règle qui donne la part de l'écran à dessiner (de 0,25 à 1).
	 * @param px Longueur en pixels du petit côté de l'écran.
	 * @return Le facteur d'échelle à appliquer à la surface.
	 */
	using NkSurfaceRule = float32 (*)(uint32 px);

	/**
	 * @struct NkReducedSurface
	 * @brief Règle choisie par l'application et échelle en vigueur.
	 * @note La règle se pose AVANT la création de la fenêtre ; sans règle, rien ne change.
	 * @ingroup NKWindow
	 */
	struct NkReducedSurface {
			NkSurfaceRule rule = nullptr;
			float32 scale = 1.f; ///< en vigueur (posée par la fenêtre)
	};

	/**
	 * @fn NkReducedSurfaceState
	 * @brief Donne l'état unique de la surface réduite (règle et échelle).
	 * @return Une référence vers l'état partagé du processus.
	 */
	inline NkReducedSurface &NkReducedSurfaceState() noexcept {
		static NkReducedSurface e;
		return e;
	}

	/**
	 * @fn NkSetSurfaceRule
	 * @brief Pose la règle de réduction de la surface.
	 * @param rule La règle, ou nullptr pour ne rien réduire.
	 * @note À appeler avant la création de la fenêtre ; sans effet hors Android.
	 */
	inline void NkSetSurfaceRule(NkSurfaceRule rule) noexcept {
		NkReducedSurfaceState().rule = rule;
	}

	/**
	 * @fn NkSurfaceScale
	 * @brief Donne l'échelle en vigueur de la surface.
	 * @return 1 sans règle ou avant la création de la fenêtre, sinon l'échelle posée par la fenêtre.
	 */
	inline float32 NkSurfaceScale() noexcept {
		return NkReducedSurfaceState().scale;
	}
} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKREDUCEDSURFACE_H__
