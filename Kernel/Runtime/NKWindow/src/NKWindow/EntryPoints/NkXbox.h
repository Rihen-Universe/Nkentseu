/**
 * @file NkXbox.h
 * @brief Point d'entrée Xbox : variante séparée du dorsal UWP pur, pour des implémentations distinctes (GameCore et
 *        GDK, XDK historique).
 * @details Variante separee du backend UWP pur pour permettre des implementations
 *          distinctes (GameCore/GDK, XDK legacy, etc.).
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_XBOX)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>

#include "NKWindow/Core/NkEntry.h"
#include "NKCore/NkTraits.h"

#pragma comment(lib, "shell32.lib")

#ifndef NK_APP_NAME
#define NK_APP_NAME "xbox_app"
#endif

namespace nkentseu {
	NkEntryState *gState = nullptr;

	namespace {
		static void *gXboxNativeWindowOpaque = nullptr;

		/// @brief Découpe la ligne de commande du processus en arguments UTF-8.
		/// @return Les arguments, le nom du programme en premier.
		static NkVector<NkString> NkBuildUtf8ArgsFromCommandLine() {
			int argc = 0;
			LPWSTR *wargv = CommandLineToArgvW(GetCommandLineW(), &argc);

			NkVector<NkString> args;
			args.Reserve(static_cast<nk_size>(argc));

			for (int i = 0; i < argc; ++i) {
				int sz = WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, nullptr, 0, nullptr, nullptr);
				NkString s(static_cast<nk_size>(sz), '\0');
				WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, s.Data(), sz, nullptr, nullptr);
				if (!s.Empty() && s.Back() == '\0')
					s.PopBack();
				args.PushBack(traits::NkMove(s));
			}

			LocalFree(wargv);
			return args;
		}

		/// @brief Cherche une fenêtre du processus : l'active, sinon celle du premier plan.
		/// @return La poignée trouvée, ou nullptr.
		static HWND NkCaptureAnyWindowHandle() {
			HWND hwnd = GetActiveWindow();
			if (!hwnd)
				hwnd = GetForegroundWindow();
			return hwnd;
		}
	} // namespace

	/**
	 * @brief Dit si la fenêtre native Xbox est connue (la première fenêtre active ou au premier plan est capturée au
	 * premier appel).
	 * @return true si une fenêtre native a été trouvée.
	 */
	inline bool NkXboxIsNativeWindowReady() {
		if (!gXboxNativeWindowOpaque) {
			gXboxNativeWindowOpaque = NkCaptureAnyWindowHandle();
		}
		return gXboxNativeWindowOpaque != nullptr;
	}

	/**
	 * @brief Donne la poignée opaque de la fenêtre native Xbox, capturée au premier appel.
	 * @return La poignée ; nullptr si aucune fenêtre n'est trouvée.
	 */
	inline void *NkXboxGetNativeWindowHandle() {
		if (!gXboxNativeWindowOpaque) {
			gXboxNativeWindowOpaque = NkCaptureAnyWindowHandle();
		}
		return gXboxNativeWindowOpaque;
	}

	/**
	 * @brief Traite les messages Windows en attente (PeekMessage, TranslateMessage, DispatchMessage), sans bloquer.
	 */
	inline void NkXboxPumpSystemEvents() {
		MSG msg{};
		while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
	}

} // namespace nkentseu

/**
 * @brief Point d'entrée du processus Xbox : démarre le runtime, capture la fenêtre native, appelle nkmain() puis arrête
 * le runtime.
 * @param hInst Instance du module.
 * @param hPrev Instance précédente.
 * @param nCmdShow Mode d'affichage demandé.
 * @return Le code rendu par nkmain(), ou -1 si le runtime n'a pas démarré.
 */
int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, PWSTR, int nCmdShow) {
	if (!nkentseu::NkEntryRuntimeInit(NK_APP_NAME)) {
		return -1;
	}
	NkVector<NkString> args = nkentseu::NkBuildUtf8ArgsFromCommandLine();
	void *nativeWindow = nkentseu::NkXboxGetNativeWindowHandle();

	nkentseu::NkEntryState state(hInst, hPrev, nullptr, nCmdShow, args, nativeWindow);
	nkentseu::NkApplyEntryAppName(state, NK_APP_NAME);
	nkentseu::gState = &state;

	const int result = nkmain(state);
	nkentseu::gState = nullptr;
	nkentseu::NkEntryRuntimeShutdown(true);
	return result;
}

#endif // NKENTSEU_PLATFORM_XBOX
