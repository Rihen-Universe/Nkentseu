// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkSession.cpp
// -----------------------------------------------------------------------------
// Voir NkSession.h. Windows : RegisterApplicationRestart ; ailleurs, un repli qui compile.
// =============================================================================

#include "NKWindow/Core/NkSession.h"
#include "NKWindow/Core/NkCrash.h"
#include "NKPlatform/NkPlatformDetect.h"

#include <cstring>

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace nkentseu {

	namespace {
		struct NkSessionState {
				NkSessionReopen mode = NkSessionReopen::NK_SessionReopen_Restart;
				NkSession::Callback callback = nullptr;
				void *user = nullptr;
				bool end = false;
		};

		// Portee de fichier, initialisation constante : une statique DE FONCTION demanderait __cxa_guard_acquire
		// (libstdc++), et l'edition de liens des applications ne tire pas cette bibliotheque.
		NkSessionState sState;

		NkSessionState &State() {
			return sState;
		}

		constexpr const char *kArgumentRelaunch = "--reouvrir-session";
	} // namespace

	const char *NkSession::ArgumentRelaunch() {
		return kArgumentRelaunch;
	}

	NkSessionReopen NkSession::Mode() {
		return State().mode;
	}

	void NkSession::OnSessionEnd(Callback callback, void *user) {
		State().callback = callback;
		State().user = user;
	}

	bool NkSession::SessionEndAnnounced() {
		return State().end;
	}

	bool NkSession::LaunchedBySystem(int argc, const char *const *argv) {
		for (int i = 1; i < argc; ++i)
			if (argv && argv[i] && std::strcmp(argv[i], kArgumentRelaunch) == 0)
				return true;
		return false;
	}

	bool NkSession::NotifyRequest() {
		return true; // on ne s'oppose jamais a la fin de session : c'est le rappel de la FIN qui ecrit la memoire
	}

	void NkSession::NotifyEnd(bool real) {
		if (!real)
			return; // la fin a ete annulee par un autre programme : rien ne s'arrete
		NkSessionState &e = State();
		if (e.end)
			return; // une seule fois, meme si le systeme envoie le message deux fois
		e.end = true;
		NkCrash::SessionEnd(); // l'arret qui suit n'est pas un plantage (compagnon des plantages)
		if (e.callback)
			e.callback(e.user);
	}

#if defined(NKENTSEU_PLATFORM_WINDOWS)

	bool NkSession::Enable(NkSessionReopen mode) {
		State().mode = mode;
		if (mode != NkSessionReopen::NK_SessionReopen_Restart) {
			::UnregisterApplicationRestart();
			return true;
		}
		// RESTART_NO_CRASH | RESTART_NO_HANG | RESTART_NO_PATCH : un plantage ou un blocage ne relance pas ;
		// un redemarrage du PC, si.
		const HRESULT hr =
			::RegisterApplicationRestart(L"--reouvrir-session", RESTART_NO_CRASH | RESTART_NO_HANG | RESTART_NO_PATCH);
		return SUCCEEDED(hr);
	}

	bool NkSession::SystemRelaunchActive(bool *known) {
		// Lecture seule : Parametres > Comptes > Options de connexion > « Redemarrer les applications ».
		// advapi32 est charge a la demande : NKWindow n'a pas a l'ajouter a son edition de liens.
		if (known)
			*known = false;
		HMODULE adv = ::LoadLibraryW(L"advapi32.dll");
		if (!adv)
			return false;
		using FnGet = LONG(WINAPI *)(HKEY, LPCWSTR, LPCWSTR, DWORD, LPDWORD, PVOID, LPDWORD);
		FnGet get = reinterpret_cast<FnGet>(reinterpret_cast<void *>(::GetProcAddress(adv, "RegGetValueW")));
		bool active = false;
		if (get) {
			DWORD value = 0, size = sizeof(value);
			const LONG r = get(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows NT\\CurrentVersion\\Winlogon",
							   L"RestartApps", 0x00000010 /* RRF_RT_REG_DWORD */, nullptr, &value, &size);
			if (r == 0) {
				active = value != 0;
				if (known)
					*known = true;
			}
		}
		::FreeLibrary(adv);
		return active;
	}

#else

	bool NkSession::Enable(NkSessionReopen mode) {
		State().mode = mode;
		return mode != NkSessionReopen::NK_SessionReopen_Restart; // aucune relance par le systeme ici
	}

	bool NkSession::SystemRelaunchActive(bool *known) {
		if (known)
			*known = false;
		return false;
	}

#endif

} // namespace nkentseu
