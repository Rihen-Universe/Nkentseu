// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_thread_local.cpp
// =============================================================================
// Description :
//   NkThreadLocal : deux instances du même type ont des valeurs indépendantes (par instance et par fil) ;
//   la copie reçoit sa propre identité.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include <Unitest/TestMacro.h>
#include <Unitest/Unitest.h>

#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadLocal.h"

using namespace nkentseu::threading;

TEST_CASE(NKThreadingThreadLocal, TwoInstancesTwoThreads) {
	NkThreadLocal<int> a(5);
	NkThreadLocal<int> b(7);
	a.Set(1);

	int seenA = -1;
	int seenB = -1;
	int afterA = -1;
	int afterB = -1;
	NkThread worker([&](void *) {
		seenA = a.Get(); // valeur initiale : le fil ne voit pas le 1 du fil principal
		seenB = b.Get();
		a.Set(10);
		b.Set(20);
		afterA = a.Get();
		afterB = b.Get();
	});
	worker.Join();

	ASSERT_EQUAL(5, seenA);
	ASSERT_EQUAL(7, seenB);
	ASSERT_EQUAL(10, afterA);
	ASSERT_EQUAL(20, afterB);
	// le fil principal n'a pas été touché par le fil secondaire, ni a par b
	ASSERT_EQUAL(1, a.Get());
	ASSERT_EQUAL(7, b.Get());
}

TEST_CASE(NKThreadingThreadLocal, CopyHasItsOwnIdentity) {
	NkThreadLocal<int> a(5);
	a.Set(1);
	NkThreadLocal<int> copied(a); // copie la valeur initiale, pas les valeurs des fils
	ASSERT_EQUAL(5, copied.Get());
	copied.Set(99);
	ASSERT_EQUAL(1, a.Get());
	ASSERT_EQUAL(99, copied.Get());
}
