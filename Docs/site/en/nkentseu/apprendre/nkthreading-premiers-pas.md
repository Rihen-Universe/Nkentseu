---
titre: Your first program with NKThreading
resume: In five steps, you start a thread, protect a shared counter, wait for several threads, spread tasks over a pool and get a result back.
ordre: 50
versions: dev
cles: tutorial first steps thread mutex pool future latch
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

All the code in this tutorial is real: these are programs from `Docs/exemples/`, compiled and run each time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKThreading to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

In your C++ file, these two lines serve all the examples. The types of NKThreading are in `nkentseu::threading`:

```cpp fragment
using namespace nkentseu;
using namespace nkentseu::threading;
```

## Step 1: start a thread

A [[NkThread]] starts as soon as you give it a function. `Join()` waits for its end.

{{extrait:System/NKThreading/fils#demarrer}}

## Step 2: protect shared data

When several threads change the same data, put a [[NkMutex]] around it. [[NkScopedLock]] takes it at the start of the block and gives it back at the end.

{{extrait:System/NKThreading/verrous#compteur}}

Four threads add 5,000 times:

{{extrait:System/NKThreading/verrous#fils}}

## Step 3: wait for several threads

A [[NkLatch]] is a countdown. Each thread calls `CountDown()` when it ends, and `Wait()` returns when all are done.

{{extrait:System/NKThreading/attendre#loquet}}

## Step 4: a pool of threads

Instead of creating one thread per task, give your tasks to a [[NkThreadPool]]. `Join()` waits until they are all done.

{{extrait:System/NKThreading/pool#taches}}

For a loop, `ParallelFor` spreads the indexes over the threads:

{{extrait:System/NKThreading/pool#boucle}}

## Step 5: get a result

A thread writes the result in a [[NkPromise]]. Another one reads it in the matching [[NkFuture]]: `Get()` waits if needed.

{{extrait:System/NKThreading/futurs#promesse}}

## And now

- Read [NKThreading: several threads, safely](@/manuel/system/nkthreading) for the other locks, the events, the barriers and the traps.
- All the complete examples are in [The NKThreading examples](@/guides/exemples-nkthreading).
