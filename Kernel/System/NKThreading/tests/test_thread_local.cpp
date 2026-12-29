// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_thread_local.cpp
// =============================================================================
// Description :
//   NkThreadLocal : deux instances du même type ont des valeurs indépendantes (par instance et par fil) ;
//   la copie reçoit sa propre identité.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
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

	int vuA = -1;
	int vuB = -1;
	int apresA = -1;
	int apresB = -1;
	NkThread fil([&](void *) {
		vuA = a.Get(); // valeur initiale : le fil ne voit pas le 1 du fil principal
		vuB = b.Get();
		a.Set(10);
		b.Set(20);
		apresA = a.Get();
		apresB = b.Get();
	});
	fil.Join();

	ASSERT_EQUAL(5, vuA);
	ASSERT_EQUAL(7, vuB);
	ASSERT_EQUAL(10, apresA);
	ASSERT_EQUAL(20, apresB);
	// le fil principal n'a pas été touché par le fil secondaire, ni a par b
	ASSERT_EQUAL(1, a.Get());
	ASSERT_EQUAL(7, b.Get());
}

TEST_CASE(NKThreadingThreadLocal, CopyHasItsOwnIdentity) {
	NkThreadLocal<int> a(5);
	a.Set(1);
	NkThreadLocal<int> copie(a); // copie la valeur initiale, pas les valeurs des fils
	ASSERT_EQUAL(5, copie.Get());
	copie.Set(99);
	ASSERT_EQUAL(1, a.Get());
	ASSERT_EQUAL(99, copie.Get());
}
