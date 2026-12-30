/**
 * @file NkXboxWindow.h
 * @brief Xbox platform data for NkWindow (data only)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKXBOXWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKXBOXWINDOW_H__

#include "NKWindow/Core/NkTypes.h"
#include "NKWindow/Core/NkSurfaceHint.h"

#include <string>

namespace nkentseu {

	/**
	 * @struct NkWindowData
	 * @brief Données natives d'une fenêtre Xbox : poignée, titre, taille et états visible, plein écran, propriétaire de
	 * la poignée et externe.
	 */
	struct NkWindowData {
			void *mNativeWindow = nullptr; ///< Fenêtre native, opaque ici.
			NkString mTitle; ///< Titre de la fenêtre.
			NkSurfaceHints mAppliedHints{}; ///< Hints de surface appliqués à la création.
			uint32 mWidth = 0; ///< Largeur courante, en pixels.
			uint32 mHeight = 0; ///< Hauteur courante, en pixels.
			bool mVisible = false; ///< Vrai si la fenêtre est visible.
			bool mFullscreen = false; ///< Vrai si la fenêtre est en plein écran.
			bool mOwnsNativeWindow = false; ///< Vrai : NKWindow a créé la fenêtre native et la détruit.
			bool mExternal = false; ///< Vrai : fenêtre native fournie par l'application, non créée par NKWindow.
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKXBOXWINDOW_H__
