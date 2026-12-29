// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_memory_without_std.cpp
// =============================================================================
// Description :
//   Banc du retrait de la bibliothèque standard dans NKMemory (29/12/2026) :
//   l'alignement par défaut vient de NkMaxAlignType (plus de std::max_align_t),
//   les bancs chronomètrent et lancent leurs fils par NkTestPlatform (plus de
//   <chrono> ni de <thread>).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

// Les en-têtes de NKMemory d'abord : la garde ci-dessous juge ce qu'ils incluent, avant Unitest.
#include "NKMemory/NKMemory.h"
#include "NKMemory/NkAllocator.h"
#include "NKCore/NkAtomic.h"
#include "NkTestPlatform.h"

#if defined(_LIBCPP_CHRONO) || defined(_GLIBCXX_CHRONO) || defined(_CHRONO_)
#error "NKMemory inclut encore <chrono>"
#endif
#if defined(_LIBCPP_THREAD) || defined(_GLIBCXX_THREAD) || defined(_THREAD_)
#error "NKMemory inclut encore <thread>"
#endif
#if defined(_LIBCPP_TYPE_TRAITS) || defined(_GLIBCXX_TYPE_TRAITS) || defined(_TYPE_TRAITS_)
#error "NKMemory inclut encore <type_traits>"
#endif

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

using namespace nkentseu;
using namespace nkentseu::memory;

namespace {

	constexpr nk_size kDefaultAlignment = NK_MEMORY_DEFAULT_ALIGNMENT;

	// L'alignement par défaut couvre tout type scalaire, et reste une puissance de deux.
	static_assert(kDefaultAlignment != 0u && (kDefaultAlignment & (kDefaultAlignment - 1u)) == 0u,
				  "NK_MEMORY_DEFAULT_ALIGNMENT doit être une puissance de deux");
	static_assert(kDefaultAlignment >= alignof(long double), "alignement par défaut < long double");
	static_assert(kDefaultAlignment >= alignof(long long), "alignement par défaut < long long");
	static_assert(kDefaultAlignment >= alignof(double), "alignement par défaut < double");
	static_assert(kDefaultAlignment >= alignof(void *), "alignement par défaut < pointeur");
	static_assert(kDefaultAlignment == alignof(NkMaxAlignType), "NK_MEMORY_DEFAULT_ALIGNMENT suit NkMaxAlignType");

#if defined(__x86_64__) && !defined(_MSC_VER) && !defined(__APPLE__)
	// Valeur de max_align_t chez clang et gcc sur x86-64 (Windows llvm-mingw, Linux) : 16.
	static_assert(kDefaultAlignment == 16u, "max_align_t vaut 16 sur x86-64 hors msvc");
#endif

	/// Donnée d'un fil du banc : il écrit son rang pour prouver qu'il a tourné.
	struct NkTestThreadMark {
			NkAtomicInt *mRuns;
			nk_uint32 mValue;
			nk_uint32 mSeen;
	};

	static void MarkThread(void *userData) {
		NkTestThreadMark *mark = static_cast<NkTestThreadMark *>(userData);
		mark->mSeen = mark->mValue;
		++(*mark->mRuns);
	}

} // namespace

TEST_CASE(NKMemoryWithoutStd, DefaultAlignmentHolds) {
	NkMallocAllocator allocator;
	for (nk_size size = 1u; size <= 4096u; size *= 2u) {
		void *p = allocator.Allocate(size, kDefaultAlignment);
		ASSERT_TRUE(p != nullptr);
		ASSERT_TRUE((reinterpret_cast<nk_uintptr>(p) % kDefaultAlignment) == 0u);
		allocator.Deallocate(p);
	}
}

TEST_CASE(NKMemoryWithoutStd, MonotonicClockAdvances) {
	const nk_int64 t0 = nkentseu::memory::test::NkTestNowNanoseconds();
	volatile nk_uint64 sink = 0u;
	for (nk_uint32 i = 0u; i < 200000u; ++i) {
		sink = sink + i;
	}
	const nk_int64 t1 = nkentseu::memory::test::NkTestNowNanoseconds();
	ASSERT_TRUE(t1 >= t0);
	ASSERT_TRUE(t0 > 0);
	ASSERT_TRUE(sink > 0u);
}

TEST_CASE(NKMemoryWithoutStd, ThreadsRunAndJoin) {
	NkAtomicInt runs(0);
	NkTestThreadMark marks[6];
	void *userData[6];
	for (nk_uint32 i = 0u; i < 6u; ++i) {
		marks[i].mRuns = &runs;
		marks[i].mValue = 100u + i;
		marks[i].mSeen = 0u;
		userData[i] = &marks[i];
	}
	ASSERT_TRUE(nkentseu::memory::test::NkTestRunThreads(MarkThread, userData, 6u));
	ASSERT_EQUAL(6, runs.Load());
	for (nk_uint32 i = 0u; i < 6u; ++i) {
		ASSERT_EQUAL(100u + i, marks[i].mSeen);
	}
	// Bornes refusées sans lancer de fil.
	ASSERT_FALSE(nkentseu::memory::test::NkTestRunThreads(MarkThread, userData, 0u));
	ASSERT_FALSE(nkentseu::memory::test::NkTestRunThreads(MarkThread, userData,
														  nkentseu::memory::test::NK_TEST_MAX_THREADS + 1u));
	ASSERT_FALSE(nkentseu::memory::test::NkTestRunThreads(nullptr, userData, 1u));
	ASSERT_EQUAL(6, runs.Load());
}
