// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkTestPlatform.cpp
// =============================================================================
// Description :
//   Horloge monotone et fils du système pour les bancs de NKMemory : appels
//   directs au système (Windows, POSIX), sans la bibliothèque standard.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NkTestPlatform.h"
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <pthread.h> // pthread_create, pthread_join (POSIX)
#include <time.h>	 // clock_gettime, CLOCK_MONOTONIC (POSIX)
#endif

namespace {

	/// Ce que reçoit un fil au démarrage : sa fonction et sa donnée.
	struct NkTestThreadStart {
			nkentseu::memory::test::NkTestThreadFn mFn;
			void *mUserData;
	};

#if defined(NKENTSEU_PLATFORM_WINDOWS)
	DWORD WINAPI NkTestThreadEntry(LPVOID param) {
		const NkTestThreadStart *start = static_cast<const NkTestThreadStart *>(param);
		start->mFn(start->mUserData);
		return 0u;
	}
#else
	void *NkTestThreadEntry(void *param) {
		const NkTestThreadStart *start = static_cast<const NkTestThreadStart *>(param);
		start->mFn(start->mUserData);
		return nullptr;
	}
#endif

} // namespace

namespace nkentseu {
	namespace memory {
		namespace test {

			nk_int64 NkTestNowNanoseconds() noexcept {
				constexpr nk_int64 kNanosecondsPerSecond = 1000000000;
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				LARGE_INTEGER frequency;
				LARGE_INTEGER counter;
				QueryPerformanceFrequency(&frequency);
				QueryPerformanceCounter(&counter);
				// Secondes entières puis reste : évite le débordement de counter * 1e9.
				const nk_int64 seconds = counter.QuadPart / frequency.QuadPart;
				const nk_int64 remainder = counter.QuadPart % frequency.QuadPart;
				return seconds * kNanosecondsPerSecond + (remainder * kNanosecondsPerSecond) / frequency.QuadPart;
#else
				timespec now;
				clock_gettime(CLOCK_MONOTONIC, &now);
				return static_cast<nk_int64>(now.tv_sec) * kNanosecondsPerSecond + static_cast<nk_int64>(now.tv_nsec);
#endif
			}

			nk_bool NkTestRunThreads(NkTestThreadFn fn, void *const *userData, nk_uint32 count) noexcept {
				if (fn == nullptr || count == 0u || count > NK_TEST_MAX_THREADS) {
					return false;
				}
				NkTestThreadStart starts[NK_TEST_MAX_THREADS];
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				HANDLE threads[NK_TEST_MAX_THREADS];
#else
				pthread_t threads[NK_TEST_MAX_THREADS];
#endif
				nk_uint32 started = 0u;
				nk_bool allStarted = true;
				for (nk_uint32 i = 0u; i < count; ++i) {
					starts[i].mFn = fn;
					starts[i].mUserData = (userData != nullptr) ? userData[i] : nullptr;
#if defined(NKENTSEU_PLATFORM_WINDOWS)
					threads[i] = CreateThread(nullptr, 0u, NkTestThreadEntry, &starts[i], 0u, nullptr);
					if (threads[i] == nullptr) {
						allStarted = false;
						break;
					}
#else
					if (pthread_create(&threads[i], nullptr, NkTestThreadEntry, &starts[i]) != 0) {
						allStarted = false;
						break;
					}
#endif
					++started;
				}
				for (nk_uint32 i = 0u; i < started; ++i) {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
					WaitForSingleObject(threads[i], INFINITE);
					CloseHandle(threads[i]);
#else
					pthread_join(threads[i], nullptr);
#endif
				}
				return allStarted;
			}

		} // namespace test
	} // namespace memory
} // namespace nkentseu
