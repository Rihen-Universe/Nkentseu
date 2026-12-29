// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_allocator_linear.cpp
// =============================================================================
// Description :
//   Témoin de l'allocateur linéaire de NKMemory : allocation et remise à zéro.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKMemory/NkAllocator.h"

using namespace nkentseu::memory;

TEST_CASE(NKMemoryAllocator, LinearReset) {
	NkLinearAllocator allocator(1024u);
	void *p1 = allocator.Allocate(128u, 16u);
	void *p2 = allocator.Allocate(128u, 16u);
	ASSERT_NOT_NULL(p1);
	ASSERT_NOT_NULL(p2);
	ASSERT_TRUE(allocator.Used() >= 256u);

	allocator.Reset();
	ASSERT_EQUAL(0, static_cast<int>(allocator.Used()));

	void *p3 = allocator.Allocate(128u, 16u);
	ASSERT_NOT_NULL(p3);
}
