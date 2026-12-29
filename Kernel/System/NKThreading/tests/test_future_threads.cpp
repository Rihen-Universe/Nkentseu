// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_future_threads.cpp
// =============================================================================
// Description :
//   Essais de NkFuture / NkPromise entre deux fils.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
//
// NkFuture / NkPromise entre deux fils (complement de test_future_standalone.cpp, qui
// prouve que l'en-tete compile seul). Ici : le consommateur bloque dans Get()
// ou Wait() jusqu'a ce que l'autre fil satisfasse la promesse, et WaitFor
// attend vraiment son delai avant d'expirer.
//
// PRE-ENREGISTREMENT (21/10/2026) :
//   (t1) un fil bloque dans Get() ; le fil principal fait SetValue(99) ; le fil
//        lit 99
//   (t2) meme chose avec NkPromise<void> et Wait()
//   (t3) WaitFor(30) sur une promesse jamais satisfaite rend faux apres au moins
//        25 ms (horloge monotone de NkConditionVariable)
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKThreading/NkFuture.h"
#include "NKThreading/NkThread.h"

using namespace nkentseu;
using namespace nkentseu::threading;

TEST_CASE(NKThreadingFutureThreads, T1_GetWaitsForOtherThread) {
	NkPromise<int> promise;
	NkFuture<int> future = promise.GetFuture();
	int received = 0;
	NkThread consumer([&](void *) {
		// Bloque dans Get() jusqu'au SetValue du fil principal.
		received = future.Get();
	});
	promise.SetValue(99);
	consumer.Join();
	ASSERT_EQUAL(99, received);
}

TEST_CASE(NKThreadingFutureThreads, T2_WaitVoidWaitsForOtherThread) {
	NkPromise<void> promise;
	NkFuture<void> future = promise.GetFuture();
	bool seen = false;
	NkThread consumer([&](void *) {
		future.Wait();
		seen = future.IsReady();
	});
	promise.SetValue();
	consumer.Join();
	ASSERT_TRUE(seen);
}

TEST_CASE(NKThreadingFutureThreads, T3_WaitForWaitsItsTimeout) {
	NkPromise<int> promise;
	NkFuture<int> future = promise.GetFuture();
	const nk_uint64 t0 = NkConditionVariable::GetMonotonicTimeMs();
	const nk_bool ready = future.WaitFor(30);
	const nk_uint64 t1 = NkConditionVariable::GetMonotonicTimeMs();
	ASSERT_FALSE(ready);
	ASSERT_TRUE(t1 - t0 >= 25u);
}
