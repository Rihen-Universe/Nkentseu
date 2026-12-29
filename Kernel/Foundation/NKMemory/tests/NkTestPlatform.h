// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkTestPlatform.h
// =============================================================================
// Description :
//   Horloge monotone et fils du système pour les bancs de NKMemory, sans la
//   bibliothèque standard (remplace <chrono> et <thread>, 29/12/2026).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_MEMORY_TEST_PLATFORM_H__
#define __NKENTSEU_MEMORY_TEST_PLATFORM_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace memory {
		namespace test {

			/**
			 * @brief Instant présent d'une horloge monotone du système, en nanosecondes
			 * @return QueryPerformanceCounter sous Windows, clock_gettime(CLOCK_MONOTONIC) ailleurs
			 * @note Seule la différence de deux instants a un sens.
			 */
			nk_int64 NkTestNowNanoseconds() noexcept;

			/** @brief Fonction exécutée par un fil de banc ; reçoit sa donnée propre. */
			using NkTestThreadFn = void (*)(void *userData);

			/** @brief Nombre maximal de fils lancés par un appel de NkTestRunThreads. */
			inline constexpr nk_uint32 NK_TEST_MAX_THREADS = 16u;

			/**
			 * @brief Lance count fils qui exécutent chacun fn(userData[i]), puis les attend tous
			 * @param fn Fonction des fils (non nulle)
			 * @param userData Tableau de count données, une par fil (nullptr : chaque fil reçoit nullptr)
			 * @param count Nombre de fils, de 1 à NK_TEST_MAX_THREADS
			 * @return true si tous les fils ont démarré ; false sinon (ceux qui ont démarré sont attendus)
			 */
			nk_bool NkTestRunThreads(NkTestThreadFn fn, void *const *userData, nk_uint32 count) noexcept;

		} // namespace test
	} // namespace memory
} // namespace nkentseu

#endif // __NKENTSEU_MEMORY_TEST_PLATFORM_H__
