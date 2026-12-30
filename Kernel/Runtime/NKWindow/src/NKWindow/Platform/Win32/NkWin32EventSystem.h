// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWIN32EVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKWIN32EVENTSYSTEM_H__
// =============================================================================
// NkWin32EventSystem.h
// Partie Win32 du système d'événements, séparée de NkEventSystem (NKEvent).
//
// NkEventSystem (NKEvent) est platform-agnostique.
// Ce header expose uniquement ce qui est nécessaire pour enregistrer la
// procédure de fenêtre Win32 (NkWin32WndProc) dans NkWin32Window.
// =============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace nkentseu {

	// WndProc Win32 — à enregistrer dans WNDCLASSEXW.lpfnWndProc
	/**
	 * @fn NkWin32WndProc
	 * @brief Procédure de fenêtre Win32 de NKWindow, à mettre dans `WNDCLASSEXW.lpfnWndProc`.
	 * @param hwnd La fenêtre qui reçoit le message.
	 * @param msg Le code du message (WM_*).
	 * @param wp Le premier paramètre du message.
	 * @param lp Le second paramètre du message.
	 * @return Le résultat du traitement du message, dont le sens dépend de `msg`.
	 */
	LRESULT CALLBACK NkWin32WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKWIN32EVENTSYSTEM_H__
