/**
 * @file NkEmscriptenWindow.h
 * @brief Données WASM (Emscripten) de la fenêtre (NkWindow) : des données seulement.
 * @details WASM/Emscripten platform data for NkWindow (data only)
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKEMSCRIPTENWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKEMSCRIPTENWINDOW_H__

#include "NKPlatform/NkPlatformDetect.h"
#include "NKEvent/NkWindowId.h"
#include "NKWindow/Core/NkSurfaceHint.h"

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN) || defined(__EMSCRIPTEN__)

#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	class NkWindow;
	class NkEmscriptenDropTarget;

	/// @brief Données de la fenêtre propres à cette plateforme.
	struct NkWindowData {
			NkString mCanvasId = "#canvas"; ///< Sélecteur du canevas qui sert de fenêtre.
			/// @brief Cible de dépôt de la fenêtre ; nullptr si le dépôt n'est pas activé.
			NkEmscriptenDropTarget *mDropTarget = nullptr;
			NkSurfaceHints mAppliedHints{}; ///< Hints de surface appliqués à la création.
			uint32 mWidth = 0; ///< Largeur courante, en pixels.
			uint32 mHeight = 0; ///< Hauteur courante, en pixels.
			uint32 mPrevWidth = 0; ///< Largeur précédente, pour détecter un changement de taille.
			uint32 mPrevHeight = 0; ///< Hauteur précédente, pour détecter un changement de taille.
			bool mVisible = true; ///< Vrai si la fenêtre est visible.
			bool mFullscreen = false; ///< Vrai si la fenêtre est en plein écran.
			bool mExternal = false; ///< Vrai : canevas fourni par l'application, non créé par NKWindow.
	};

	/// @brief Retrouve une fenêtre par son identifiant.
	/// @param id Identifiant cherché.
	/// @return La fenêtre, ou nullptr.
	NkWindow *NkEmscriptenFindWindowById(NkWindowId id);
	/// @brief Copie de la liste des fenêtres inscrites.
	/// @return Les fenêtres au moment de l'appel.
	NkVector<NkWindow *> NkEmscriptenGetWindowsSnapshot();
	/// @brief Dernière fenêtre inscrite.
	/// @return La fenêtre, ou nullptr si aucune n'est inscrite.
	NkWindow *NkEmscriptenGetLastWindow();
	void NkEmscriptenRegisterWindow(NkWindow *window);
	void NkEmscriptenUnregisterWindow(NkWindow *window);
	/// @brief Fenêtre active.
	/// @return Son identifiant, ou NK_INVALID_WINDOW_ID.
	NkWindowId NkEmscriptenGetActiveWindowId();
	/// @brief Désigne la fenêtre active.
	/// @param id Identifiant de la fenêtre.
	void NkEmscriptenSetActiveWindowId(NkWindowId id);

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_EMSCRIPTEN || __EMSCRIPTEN__

#endif // __NKENTSEU_NKWINDOW_NKEMSCRIPTENWINDOW_H__
