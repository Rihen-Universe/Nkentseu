// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_memory_stress.cpp
// =============================================================================
// Description :
//   Essais de charge des allocateurs.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkFunction.h"
#include "NKCore/NkAtomic.h"
#include "NkTestPlatform.h" // fils du système (remplace <thread>, 29/12/2026)

using namespace nkentseu::memory;
using namespace nkentseu;

namespace {

	static nk_uint32 NextRand(nk_uint32 &state) {
		state = state * 1664525u + 1013904223u;
		return state;
	}

	static nk_size RandRange(nk_uint32 &state, nk_size minValue, nk_size maxValue) {
		if (maxValue <= minValue) {
			return minValue;
		}
		const nk_uint32 v = NextRand(state);
		const nk_size span = maxValue - minValue + 1u;
		return minValue + (static_cast<nk_size>(v) % span);
	}

	/// Travail d'un fil du banc : sa graine et le compteur d'échecs partagé.
	struct NkTestStressJob {
			NkAtomicInt *mFailures;
			nk_uint32 mSeed;
	};

	static void MallocStressWorker(void *userData) {
		NkTestStressJob *job = static_cast<NkTestStressJob *>(userData);
		NkMallocAllocator allocator;
		nk_uint32 rng = job->mSeed;
		for (int i = 0; i < 20000; ++i) {
			const nk_size size = RandRange(rng, 16u, 2048u);
			void *p = allocator.Allocate(size, 16u);
			if (!p) {
				++(*job->mFailures);
				continue;
			}
			const nk_size touch = (size < 64u) ? size : 64u;
			NkSet(p, i & 0xFF, touch);
			allocator.Deallocate(p);
		}
	}

} // namespace

TEST_CASE(NKMemoryStress, MallocMultiThread) {
	NkAtomicInt failures(0);

	NkTestStressJob jobs[4] = {
		{&failures, 0x11111111u}, {&failures, 0x22222222u}, {&failures, 0x33333333u}, {&failures, 0x44444444u}};
	void *userData[4] = {&jobs[0], &jobs[1], &jobs[2], &jobs[3]};

	const nk_bool started = nkentseu::memory::test::NkTestRunThreads(MallocStressWorker, userData, 4u);

	ASSERT_TRUE(started);
	ASSERT_EQUAL(0, failures.Load());
}
