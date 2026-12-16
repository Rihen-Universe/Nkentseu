// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// NkNetRandom.cpp
// =============================================================================
// Description :
//   L'aléa du système (voir l'en-tête).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "pch.h"
#include "NKNetwork/Core/NkNetRandom.h"

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
#define NK_NET_ALEA_WIN32 1
#include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
#define NK_NET_ALEA_POSIX 1
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace nkentseu {
	namespace net {

#if defined(NK_NET_ALEA_WIN32)
		namespace {
			using NkFnRtlGenRandom = BOOLEAN(WINAPI *)(PVOID, ULONG);

			/// RtlGenRandom s'appelle « SystemFunction036 » dans advapi32, une DLL du système que le dossier courant ne peut
			/// pas détourner. Chargée ici : aucun lien de plus pour les programmes.
			NkFnRtlGenRandom Charger() {
				HMODULE module = LoadLibraryA("advapi32.dll");
				if (module == nullptr) {
					return nullptr;
				}
				FARPROC f = GetProcAddress(module, "SystemFunction036");
				return reinterpret_cast<NkFnRtlGenRandom>(reinterpret_cast<void (*)()>(f));
			}
		} // namespace
#endif

		bool NkNetRandomBytes(uint8 *octets, usize taille) noexcept {
			if (taille == 0u) {
				return true;
			}
			if (octets == nullptr) {
				return false;
			}
#if defined(NK_NET_ALEA_WIN32)
			static const NkFnRtlGenRandom tirer = Charger();
			if (tirer == nullptr) {
				return false;
			}
			for (usize fait = 0u; fait < taille;) {
				// La taille de Windows fait 32 bits.
				const usize reste = taille - fait;
				const usize morceau = reste < 0x10000000u ? reste : 0x10000000u;
				if (tirer(octets + fait, static_cast<ULONG>(morceau)) == 0) {
					return false;
				}
				fait += morceau;
			}
			return true;
#elif defined(NK_NET_ALEA_POSIX)
#if defined(O_CLOEXEC)
			const int source = ::open("/dev/urandom", O_RDONLY | O_CLOEXEC);
#else
			const int source = ::open("/dev/urandom", O_RDONLY);
#endif
			if (source < 0) {
				return false;
			}
			usize fait = 0u;
			while (fait < taille) {
				const ssize_t lu = ::read(source, octets + fait, static_cast<size_t>(taille - fait));
				if (lu < 0 && errno == EINTR) {
					continue;
				}
				if (lu <= 0) {
					break;
				}
				fait += static_cast<usize>(lu);
			}
			::close(source);
			return fait == taille;
#else
			return false;
#endif
		}

	} // namespace net
} // namespace nkentseu
