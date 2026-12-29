// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_allocator_malloc.cpp
// =============================================================================
// Description :
//   Essais de l'allocateur malloc et de l'allocateur new : alignement, réallocation, libération.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkUtils.h"

using namespace nkentseu::memory;

TEST_CASE(NKMemoryAllocator, MallocAlignmentAndReallocate) {
	NkMallocAllocator allocator;
	void *p = allocator.Allocate(256u, 64u);
	ASSERT_NOT_NULL(p);
	ASSERT_TRUE(NkIsAlignedPtr(p, 64u));

	void *p2 = allocator.Reallocate(p, 256u, 1024u, 64u);
	ASSERT_NOT_NULL(p2);
	ASSERT_TRUE(NkIsAlignedPtr(p2, 64u));
	allocator.Deallocate(p2);
}

TEST_CASE(NKMemoryAllocator, NewAllocatorAllocateAndFree) {
	NkNewAllocator allocator;
	void *p = allocator.Allocate(512u, 32u);
	ASSERT_NOT_NULL(p);
	ASSERT_TRUE(NkIsAlignedPtr(p, 32u));
	allocator.Deallocate(p);
}
