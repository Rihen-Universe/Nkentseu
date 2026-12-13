---
titre: NKThreading: several threads, safely
resume: Run work in other threads, protect the data they share, make them wait for each other, spread tasks over a pool and pass a result from one thread to another.
ordre: 50
versions: dev
cles: thread mutex lock spinlock semaphore condition event barrier latch pool future promise parallel concurrency
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is for

A program can do several things at the same time. Each thing runs in a thread. While one thread loads a file, another one can draw the screen.

The danger is data that two threads change at the same time: the result becomes wrong, with no visible error. NKThreading gives you the tools to avoid this.

- **A thread.** [[NkThread]] runs a function in another thread.
- **Locks.** [[NkMutex]], [[NkRecursiveMutex]] and [[NkReaderWriterLock]] let one thread in at a time (or several readers). [[NkScopedLock]] gives the lock back by itself.
- **Waits.** [[NkConditionVariable]], [[NkEvent]], [[NkLatch]], [[NkBarrier]] and [[NkSemaphore]] make a thread wait for a signal.
- **A pool.** [[NkThreadPool]] keeps threads ready and gives them tasks.
- **Results.** [[NkPromise]] and [[NkFuture]] pass a value from one thread to another. [[NkThreadLocal]] gives each thread its own copy of a value.

## When to use it

- You want a long job not to block the rest: [[NkThread]] or [[NkThreadPool]].
- Several threads change the same data: [[NkMutex]] with [[NkScopedLock]].
- Many threads read and few write: [[NkReaderWriterLock]].
- One thread must wait until another one is done: [[NkLatch]] or [[NkFuture]].
- You have a loop of thousands of indexes to spread out: `ParallelFor` of [[NkThreadPool]].

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKThreading"])
```

In a C++ file, include what you need:

```cpp fragment
#include "NKThreading/NkThread.h"                     // NkThread
#include "NKThreading/NkMutex.h"                      // NkMutex, NkRecursiveMutex, NkScopedLockMutex
#include "NKThreading/NkScopedLock.h"                 // NkScopedLock
#include "NKThreading/NkSpinLock.h"                   // NkSpinLock, NkScopedSpinLock
#include "NKThreading/NkConditionVariable.h"          // NkConditionVariable
#include "NKThreading/NkSemaphore.h"                  // NkSemaphore
#include "NKThreading/Synchronization/NkEvent.h"      // NkEvent
#include "NKThreading/Synchronization/NkLatch.h"      // NkLatch
#include "NKThreading/Synchronization/NkBarrier.h"    // NkBarrier
#include "NKThreading/Synchronization/NkReaderWriterLock.h" // NkReaderWriterLock, NkReadLock, NkWriteLock
#include "NKThreading/NkThreadPool.h"                 // NkThreadPool
#include "NKThreading/NkFuture.h"                     // NkPromise, NkFuture
#include "NKThreading/NkThreadLocal.h"                // NkThreadLocal

using namespace nkentseu;
using namespace nkentseu::threading;   // the names of NKThreading live in nkentseu::threading
```

You can also include `NKThreading/NKThreading.h`, which includes all the others in one go.

> [!attention] Two namespaces and some names that cross
> The types of NKThreading are in `nkentseu::threading`. The fixed-size types (`nk_int32`...) and `NkPrintln` are in `nkentseu`. Write both `using namespace` lines.
>
> Some names need care. `NkScopedLock`, `NkThreadLocal`, `NkPromise` and `NkFuture` exist in both namespaces, and the compiler refuses an ambiguous name: write `threading::NkScopedLock<NkMutex>`, `threading::NkThreadLocal<nk_int32>` or `threading::NkPromise<nk_int32>`. In the same way, the `NkSpinLock` of NKThreading is in `nkentseu::memory`, and NKCore also has an `NkSpinLock` in `nkentseu`: write `memory::NkSpinLock` for the one of NKThreading.

## A thread: NkThread

A [[NkThread]] starts as soon as you give it a function. The function receives a `void *` pointer that you can ignore, as in the example. When you need the result, `Join()` waits for the thread to end.

{{extrait:System/NKThreading/fils#demarrer}}

To start several threads, keep them in an array and start them with `Start`. When each thread writes in its own cell, you do not need a lock.

{{extrait:System/NKThreading/fils#plusieurs}}

`GetID()` returns the identifier of a thread. `NkThread::GetCurrentThreadId()` returns the one of the thread that calls it.

{{extrait:System/NKThreading/fils#identifiant}}

Other functions: `Detach()` lets the thread live alone, `Joinable()` tells if you still have to wait for it, `SetName(name)` gives it a name for the debugger, `SetPriority(value)` sets its priority between -2 (low) and 2 (high), `SetAffinity(core)` pins it on one core of the processor.

> [!attention] A thread you let go
> If a [[NkThread]] is destroyed while it is not finished and not joined, it is detached: it goes on alone. If it uses a variable of your function (captured by reference), this variable no longer exists when the function ends. Always call `Join()` before the end of the block that created the variables.

{{exemple:System/NKThreading/fils}}

## Protect data: NkMutex

A [[NkMutex]] is a lock. `Lock()` takes it: if another thread holds it, you wait. `Unlock()` gives it back. If you forget `Unlock()`, the program blocks, so get into the habit of using [[NkScopedLock]]: it locks when it is created and unlocks at the end of the block, even if you leave with a `return`.

{{extrait:System/NKThreading/verrous#compteur}}

Four threads add 5,000 times each: without a lock, the total would be wrong. With the lock, it is always 20,000.

{{extrait:System/NKThreading/verrous#fils}}

Two functions do not block, or not for long. `TryLock()` tries once and returns true if you got the lock. `TryLockFor(milliseconds)` tries during this time.

{{extrait:System/NKThreading/verrous#essayer}}

The same thread cannot take a [[NkMutex]] twice: it would block itself. If one of your functions calls another one and both lock, take a [[NkRecursiveMutex]]: the same thread can take it again, as long as it gives it back the same number of times.

{{extrait:System/NKThreading/verrous#recursif}}

{{extrait:System/NKThreading/verrous#recursif_usage}}

For a very short piece of code, `memory::NkSpinLock` waits by spinning instead of sleeping, with its guard `memory::NkScopedSpinLock`. It suits a few instructions, not more.

{{extrait:System/NKThreading/verrous#spin}}

> [!attention] Locks cannot be copied
> [[NkMutex]], [[NkRecursiveMutex]] and the others can be neither copied nor moved. Put them in the object they protect, as in the example, or pass them by reference.

{{exemple:System/NKThreading/verrous}}

## Many readers, one writer: NkReaderWriterLock

When data is read often and changed rarely, a [[NkMutex]] makes the readers wait for nothing. A [[NkReaderWriterLock]] lets several readers in together, but only one writer. [[NkReadLock]] takes the lock for reading, [[NkWriteLock]] for writing, and each gives it back at the end of the block.

{{extrait:System/NKThreading/lecture_ecriture#reglage}}

{{extrait:System/NKThreading/lecture_ecriture#usage}}

By hand: `LockRead()`, `UnlockRead()`, `LockWrite()`, `UnlockWrite()`, and the versions `TryLockRead()` and `TryLockWrite()` that return true or false without waiting.

{{extrait:System/NKThreading/lecture_ecriture#essayer}}

The names `NkSharedMutex`, `NkSharedLock` and `NkUniqueLock` are other names for [[NkReaderWriterLock]], [[NkReadLock]] and [[NkWriteLock]].

{{exemple:System/NKThreading/lecture_ecriture}}

## Wait for a signal

### NkConditionVariable

A [[NkConditionVariable]] puts a thread to sleep until another one wakes it. You use it with a [[NkMutex]] and a [[NkScopedLockMutex]], the guard that `Wait` expects. `WaitUntil(guard, condition)` puts the thread back to sleep while the condition is false. `NotifyOne()` wakes one thread, `NotifyAll()` wakes them all. `WaitFor(guard, milliseconds)` waits at most this time.

{{extrait:System/NKThreading/attendre#condition}}

> [!attention] A special guard
> [[NkConditionVariable]] asks for a [[NkScopedLockMutex]]. A `NkScopedLock<NkMutex>` does not fit here.

### NkEvent

A [[NkEvent]] is a flag you can wait for. `Set()` raises it, `Wait(delay)` waits until it is raised and returns true, or false if the delay has passed. `IsSignaled()` looks without waiting. By default, a successful `Wait` puts the flag back down. To keep it raised, create it with `NkEvent event(true);`. `Reset()` lowers it, `Pulse()` only wakes the threads that are already waiting.

{{extrait:System/NKThreading/attendre#evenement}}

### NkLatch

A [[NkLatch]] has a starting counter. Each thread calls `CountDown()` when it is done. `Wait()` waits until the counter reaches zero. The counter never goes back up: a latch is used only once.

{{extrait:System/NKThreading/attendre#loquet}}

### NkBarrier

A [[NkBarrier]] is made for an exact number of threads. Each one calls `Wait()`, and nobody goes on before all have arrived. `Wait()` returns true for one thread only, the last to arrive: it can do a common job. The barrier is then ready for the next phase.

{{extrait:System/NKThreading/attendre#barriere}}

> [!attention] The right number of threads
> If you create a [[NkBarrier]] for 3 threads and only 2 arrive, they wait forever. Count your threads first.

### NkSemaphore

A [[NkSemaphore]] counts free places. `Acquire()` takes a place and waits if there are none left. `TryAcquire()` tries without waiting, `TryAcquireFor(delay)` tries during a delay. `Release()` gives places back and returns false if that would go over the maximum given to the constructor. `GetCount()` tells how many places are free.

{{extrait:System/NKThreading/attendre#semaphore}}

{{exemple:System/NKThreading/attendre}}

## A pool of threads: NkThreadPool

Creating a thread takes time. A [[NkThreadPool]] creates its threads once, then gives them tasks. `Enqueue(task)` adds a task: a function without parameters. `Join()` waits until all tasks are done. `GetNumWorkers()` tells how many threads it has, `GetTasksCompleted()` how many tasks are finished. With `NkThreadPool pool(0)` or no number, the pool takes as many threads as your processor has logical cores.

{{extrait:System/NKThreading/pool#taches}}

`ParallelFor(count, function)` calls your function for each index from 0 to `count - 1`, spread over the threads. It returns at once: call `Join()` to wait for the end. The third parameter, `grainSize`, groups several indexes in one task.

{{extrait:System/NKThreading/pool#boucle}}

`Shutdown()` stops the pool. The destructor does it too. A task added after the stop is ignored, with no message.

{{extrait:System/NKThreading/pool#arret}}

`NkThreadPool::GetGlobal()` returns a pool shared by the whole program, created at the first call.

{{extrait:System/NKThreading/pool#global}}

Other functions tune the tasks: `EnqueuePriority(task, priority)` (priority from -2 to 2), `EnqueueAffinity(task, core)`, `SetWorkerPriority(value)` and `GetQueueSize()`.

> [!attention] ParallelFor copies your function
> Each task receives a copy of the function. If it changes a variable, capture it by reference (`[&total]`) and protect it with a lock, or write each index in its own cell, as in the example.

{{exemple:System/NKThreading/pool}}

## Pass a result: NkPromise and NkFuture

One thread computes, another one waits for the result. The thread that computes keeps a [[NkPromise]] and calls `SetValue(value)`. The other one keeps the [[NkFuture]] given by `GetFuture()`. `Get()` waits until the value is there, then returns it. `IsReady()` looks without waiting. `WaitFor(delay)` waits at most this delay and returns false if the value has not arrived. For a signal without a value, use `NkPromise<void>` and `NkFuture<void>` (`SetValue()` with no argument).

{{extrait:System/NKThreading/futurs#promesse}}

{{extrait:System/NKThreading/futurs#delai}}

## One value per thread: NkThreadLocal

With a [[NkThreadLocal]], each thread sees its own copy. A thread that changes the value does not change the others. The starting value given to the constructor is the one each thread finds the first time it touches it. `Get()` returns a reference to the copy of the thread, `Set(value)` changes it.

{{extrait:System/NKThreading/futurs#local}}

> [!attention] Known problem: one copy per type
> Two `NkThreadLocal<nk_int32>` objects share the same value in a thread: the copy depends on the type, not on the object. Use only one [[NkThreadLocal]] per type of value, or put several values in a structure.

{{exemple:System/NKThreading/futurs}}

## Going further

- The tutorial [Your first program with NKThreading](@/apprendre/nkthreading-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKThreading examples](@/guides/exemples-nkthreading).
- The [NKThreading reference](@/reference/system/nkthreading) lists every type and function, with its signature.
