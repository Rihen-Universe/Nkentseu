// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_initializer_list.cpp
// =============================================================================
// Description :
//   Les essais de NkInitializerList.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKContainers/NKContainers.h"

using namespace nkentseu;

TEST_CASE(NKContainersInitializerList, ManualConstruction) {
	const int raw[4] = {7, 8, 9, 10};
	NkInitializerList<int> list(raw, 4);

	ASSERT_EQUAL(4, static_cast<int>(list.Size()));
	ASSERT_EQUAL(7, list.Front());
	ASSERT_EQUAL(10, list.Back());
	ASSERT_EQUAL(9, list[2]);
}

TEST_CASE(NKContainersInitializerList, VectorConstructorFromInitializerList) {
	const int raw[3] = {100, 200, 300};
	NkInitializerList<int> list(raw, 3);
	NkVector<int> values(list);

	ASSERT_EQUAL(3, static_cast<int>(values.Size()));
	ASSERT_EQUAL(100, values[0]);
	ASSERT_EQUAL(200, values[1]);
	ASSERT_EQUAL(300, values[2]);
}
