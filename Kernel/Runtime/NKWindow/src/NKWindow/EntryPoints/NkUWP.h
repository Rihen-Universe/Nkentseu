/**
 * @file NkUWP.h
 * @brief Point d'entrée UWP pur (CoreApplication et CoreWindow) et petite API runtime consommée par le dorsal UWP.
 * @details Expose une petite API runtime consommee par le backend UWP :
 *          NkUWPIsCoreWindowReady()
 *          NkUWPGetCoreWindowHandle()
 *          NkUWPPumpSystemEvents()
 * @ingroup NKWindow
 * @note Avec C++/WinRT, NkUWPView crée la CoreWindow et appelle nkmain() dans Run() ; sans lui, un repli compile mais
 *       n'a pas de CoreWindow. NKENTSEU_UWP_RUNTIME_ONLY n'expose que l'API runtime, sans point d'entrée.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_UWP)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>

#include "NKWindow/Core/NkEntry.h"
#include "NKCore/NkTraits.h"

#pragma comment(lib, "shell32.lib")

#ifndef NK_APP_NAME
#define NK_APP_NAME "uwp_app"
#endif

#if defined(__has_include)
#if __has_include(<winrt/Windows.ApplicationModel.Core.h>) && __has_include(<winrt/Windows.UI.Core.h>)
#define NKENTSEU_UWP_HAS_WINRT 1
#endif
#endif

#ifndef NKENTSEU_UWP_HAS_WINRT
#define NKENTSEU_UWP_HAS_WINRT 0
#endif

#if NKENTSEU_UWP_HAS_WINRT
#include <winrt/base.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.UI.Core.h>
#endif

namespace nkentseu {
	inline NkEntryState *gState = nullptr;

	namespace {
		inline int gUwpExitCode = 0;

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
	} // namespace

#if NKENTSEU_UWP_HAS_WINRT
	inline winrt::Windows::UI::CoreWindow gCoreWindow{nullptr};
	inline void *gCoreWindowOpaque = nullptr;

	/**
	 * @brief Dit si la CoreWindow UWP fournie par le runtime est prête.
	 * @return true si la CoreWindow existe (toujours false sans C++/WinRT).
	 */
	inline bool NkUWPIsCoreWindowReady() {
		return gCoreWindow != nullptr;
	}

	/**
	 * @brief Donne la poignée opaque de la CoreWindow, pour le dorsal UWP.
	 * @return La poignée ; nullptr sans C++/WinRT ou avant SetWindow.
	 */
	inline void *NkUWPGetCoreWindowHandle() {
		return gCoreWindowOpaque;
	}

	/**
	 * @brief Traite les événements système en attente de la CoreWindow, sans bloquer.
	 * @note Sans effet sans C++/WinRT ou sans CoreWindow.
	 */
	inline void NkUWPPumpSystemEvents() {
		if (!gCoreWindow)
			return;
		using winrt::Windows::UI::CoreProcessEventsOption;
		gCoreWindow.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
	}

#if !defined(NKENTSEU_UWP_RUNTIME_ONLY)
	/**
	 * @brief Vue de l'application UWP : garde la CoreWindow (SetWindow), puis Run() démarre le runtime, appelle
	 * nkmain() et quitte l'application.
	 * @ingroup NKWindow
	 */
	struct NkUWPView final : winrt::implements<NkUWPView, winrt::Windows::ApplicationModel::IFrameworkView> {
			/// @brief Initialisation de la vue demandée par le système : rien à faire ici.
			void Initialize(const winrt::Windows::ApplicationModel::CoreApplicationView &) {
			}

			/// @brief Chargement de la vue demandé par le système : rien à faire ici.
			void Load(const winrt::hstring &) {
			}

			/// @brief Fin de la vue demandée par le système : rien à faire ici.
			void Uninitialize() {
			}

			/// @brief Garde la fenêtre que le système donne à la vue.
			/// @param window Fenêtre de l'application.
			void SetWindow(const winrt::Windows::UI::CoreWindow &window) {
				gCoreWindow = window;
				gCoreWindowOpaque = winrt::get_abi(gCoreWindow);
			}

			/// @brief Active la fenêtre, démarre le runtime, appelle nkmain() puis quitte l'application.
			void Run() {
				if (gCoreWindow) {
					gCoreWindow.Activate();
				}

				if (!NkEntryRuntimeInit(NK_APP_NAME)) {
					gUwpExitCode = -1;
					winrt::Windows::ApplicationModel::CoreApplication::Exit();
					return;
				}
				NkVector<NkString> args = NkBuildUtf8ArgsFromCommandLine();
				NkEntryState state(args, gCoreWindowOpaque);
				NkApplyEntryAppName(state, NK_APP_NAME);
				gState = &state;

				gUwpExitCode = nkmain(state);
				gState = nullptr;
				NkEntryRuntimeShutdown(true);

				winrt::Windows::ApplicationModel::CoreApplication::Exit();
			}
	};

	/**
	 * @brief Source de vue UWP : fabrique la NkUWPView que CoreApplication::Run demande.
	 * @ingroup NKWindow
	 */
	struct NkUWPViewSource final
		: winrt::implements<NkUWPViewSource, winrt::Windows::ApplicationModel::IFrameworkViewSource> {
			/// @brief Crée la vue de l'application.
			/// @return Une NkUWPView neuve.
			winrt::Windows::ApplicationModel::IFrameworkView CreateView() {
				return winrt::make<NkUWPView>();
			}
	};

	/**
	 * @brief Point d'entrée UWP avec C++/WinRT : initialise l'appartement et lance CoreApplication avec
	 * NkUWPViewSource.
	 * @return Le code de sortie rendu par nkmain(), gardé dans gUwpExitCode.
	 */
	[MTAThread] int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
		winrt::init_apartment(winrt::apartment_type::single_threaded);
		winrt::Windows::ApplicationModel::CoreApplication::Run(winrt::make<NkUWPViewSource>());
		return gUwpExitCode;
	}
#endif // !NKENTSEU_UWP_RUNTIME_ONLY

#else
	/// @brief Fallback sans C++/WinRT : permet la compilation, mais pas de CoreWindow runtime.
	inline bool NkUWPIsCoreWindowReady() {
		return false;
	}

	/// @brief Sans C++/WinRT : aucune fenêtre.
	/// @return Toujours nullptr.
	inline void *NkUWPGetCoreWindowHandle() {
		return nullptr;
	}

	/// @brief Sans C++/WinRT : aucun événement à pomper.
	inline void NkUWPPumpSystemEvents() {
	}

#if !defined(NKENTSEU_UWP_RUNTIME_ONLY)
	/// @brief Point d'entrée UWP sans C++/WinRT : démarre le runtime et appelle nkmain() sans fenêtre du système.
	/// @return Le code de sortie de nkmain(), ou un code d'erreur si le runtime ne démarre pas.
	int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
		if (!NkEntryRuntimeInit(NK_APP_NAME)) {
			return -1;
		}
		NkVector<NkString> args = NkBuildUtf8ArgsFromCommandLine();
		NkEntryState state(args, nullptr);
		NkApplyEntryAppName(state, NK_APP_NAME);
		gState = &state;

		const int result = nkmain(state);
		gState = nullptr;
		NkEntryRuntimeShutdown(true);
		return result;
	}
#endif // !NKENTSEU_UWP_RUNTIME_ONLY
#endif

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_UWP
