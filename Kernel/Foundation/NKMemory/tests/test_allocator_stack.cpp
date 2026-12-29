/**
 * @file test_allocator_stack.cpp
 * @brief Essais de l'allocateur pile.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKMemory/NkAllocator.h"

using namespace nkentseu::memory;

TEST_CASE(NKMemoryAllocator, StackLifoDeallocation) {
	NkStackAllocator allocator(4096u);
	void *first = allocator.Allocate(256u, 16u);
	void *second = allocator.Allocate(256u, 16u);
	ASSERT_NOT_NULL(first);
	ASSERT_NOT_NULL(second);

	allocator.Deallocate(second);
	allocator.Deallocate(first);

	void *combined = allocator.Allocate(512u, 16u);
	ASSERT_NOT_NULL(combined);
}
