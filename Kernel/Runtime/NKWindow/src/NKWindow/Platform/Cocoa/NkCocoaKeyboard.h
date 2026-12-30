// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCocoaKeyboard.h
 * @brief Clavier macOS : Cmd fait ce que Ctrl fait ailleurs pour les raccourcis.
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKCOCOAKEYBOARD_H__
#define __NKENTSEU_NKWINDOW_NKCOCOAKEYBOARD_H__
// =============================================================================
// NkCocoaKeyboard.h — sur macOS, Cmd fait ce que Ctrl fait ailleurs
// -----------------------------------------------------------------------------
// (14/12/2026) Arbitrage de Rodolf : « sur macOS, Cmd fait ce que fait Ctrl pour les raccourcis
// (copier, coller, enregistrer, annuler...), comme toute application Mac. Ctrl reste lu aussi, sauf conflit. »
//
// La traduction vit dans le dorsal Cocoa (NkCocoaEventSystem.mm, CocoaModsShortcut) : chaque evenement clavier,
// souris ou molette porte `ctrl = vrai` quand Cmd est enfonce. Toutes les applications (le kit, la famille, les jeux)
// lisent `ctrl` : elles en heritent sans une ligne. `super` reste vrai, l'information n'est pas perdue.
// Les conflits, traites :
//   - Cmd+Q, Cmd+H, Cmd+M appartiennent a la barre des menus du systeme (NkCocoaMain.mm) : AppKit les a deja
//     executees, elles ne sont PAS traduites (sinon Cmd+H masquerait l'application ET ouvrirait « Remplacer ») ;
//   - le terminal : Ctrl+C interrompt, Cmd+C copie ; Ctrl+lettre envoie un code de controle au shell, Cmd+lettre
//     jamais. Le terminal du kit (NkTerminalView.cpp) demande donc a cet en-tete si c'est Cmd qui est enfonce.
// NK_MAC_CMD=brut : l'ancien comportement (Cmd n'est pas traduit) ; c'est la contre-epreuve de la CI.
//
// ⚠️ macOS SEULEMENT. Tout le contenu est sous garde : sous Windows et Linux, inclure cet en-tete ne produit RIEN, et
//    les appelants n'appellent cette fonction que sous `NKENTSEU_PLATFORM_MACOS`.
// =============================================================================
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

namespace nkentseu {

	/// Vrai si le dernier evenement clavier traite par la pompe portait Cmd ET que Cmd est traduit en Ctrl (donc faux
	/// sous NK_MAC_CMD=brut). Sert a qui doit distinguer Cmd de Ctrl : le terminal. Fil principal (celui de la pompe).
	bool NkCocoaCommandPressed() noexcept;

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS

#endif // __NKENTSEU_NKWINDOW_NKCOCOAKEYBOARD_H__
