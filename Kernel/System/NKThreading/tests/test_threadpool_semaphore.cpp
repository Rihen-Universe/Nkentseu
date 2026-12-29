// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_threadpool_semaphore.cpp
// =============================================================================
// Description :
//   Essais de NkSemaphore et de NkThreadPool.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include <Unitest/TestMacro.h>
#include <Unitest/Unitest.h>

#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h" // NkScopedLock -> NkScopedLockMutex, la garde que NkConditionVariable::Wait attend (2026-09-04)
#include "NKThreading/NkSemaphore.h"
#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadPool.h"

using namespace nkentseu::threading;

TEST_CASE(NKThreadingSemaphore, TryAcquireAndRelease) {
	NkSemaphore semaphore(0u, 2u);

	ASSERT_FALSE(semaphore.TryAcquire());
	ASSERT_TRUE(semaphore.Release(1u));
	ASSERT_TRUE(semaphore.TryAcquire());
	ASSERT_FALSE(semaphore.TryAcquire());
	ASSERT_EQUAL(0u, semaphore.GetCount());
}

TEST_CASE(NKThreadingSemaphore, TimedAcquire) {
	NkSemaphore semaphore(0u, 1u);

	ASSERT_FALSE(semaphore.TryAcquireFor(5u));

	NkThread releaser([&semaphore](void *) {
		// Libère depuis un autre fil le jeton que TryAcquireFor attend.
		(void)semaphore.Release(1u);
	});

	ASSERT_TRUE(semaphore.TryAcquireFor(250u));
	releaser.Join();
}

TEST_CASE(NKThreadingThreadPool, EnqueueJoinAndCounters) {
	NkThreadPool pool(2u);
	NkMutex counterMutex;

	nkentseu::nk_uint32 counter = 0u;
	constexpr nkentseu::nk_uint32 taskCount = 128u;

	for (nkentseu::nk_uint32 i = 0u; i < taskCount; ++i) {
		pool.Enqueue([&counterMutex, &counter]() {
			NkScopedLockMutex lock(counterMutex);
			++counter;
		});
	}

	pool.EnqueuePriority([&counterMutex, &counter]() {
		NkScopedLockMutex lock(counterMutex);
		++counter;
	});

	pool.EnqueueAffinity(
		[&counterMutex, &counter]() {
			NkScopedLockMutex lock(counterMutex);
			++counter;
		},
		0u);

	pool.Join();

	ASSERT_EQUAL(taskCount + 2u, counter);
	ASSERT_EQUAL(static_cast<nkentseu::nk_uint64>(taskCount + 2u), pool.GetTasksCompleted());

	pool.Shutdown();
}
