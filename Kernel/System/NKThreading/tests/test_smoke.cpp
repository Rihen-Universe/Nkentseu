// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_smoke.cpp
// =============================================================================
// Description :
//   Essai de fumée des primitives de NKThreading (verrou, garde, variable de condition, fil).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h" // NkScopedLock -> NkScopedLockMutex, la garde que NkConditionVariable::Wait attend (2026-09-04)
#include "NKThreading/NkConditionVariable.h"
#include "NKThreading/NkThread.h"

using namespace nkentseu::threading;

TEST_CASE(NKThreadingSmoke, MutexTryLock) {
	NkMutex mutex;

	ASSERT_TRUE(mutex.TryLock());
	ASSERT_FALSE(mutex.TryLock());
	mutex.Unlock();
	ASSERT_TRUE(mutex.TryLockFor(1));
	mutex.Unlock();
}

TEST_CASE(NKThreadingSmoke, ConditionVariableSignal) {
	NkMutex mutex;
	NkConditionVariable cv;

	bool ready = false;

	NkThread worker([&](void *) {
		NkScopedLockMutex lock(mutex);
		ready = true;
		cv.NotifyOne();
	});

	NkScopedLockMutex lock(mutex);
	while (!ready) {
		const auto woke = cv.WaitFor(lock, 50);
		(void)woke;
	}

	worker.Join();
	ASSERT_TRUE(ready);
}
