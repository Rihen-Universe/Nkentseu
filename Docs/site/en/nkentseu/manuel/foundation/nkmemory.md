---
titre: NKMemory: memory, its owners and its allocators
resume: Pointers that free by themselves, allocators suited to each need, tools to copy bytes and a system to count the memory in use. Everything you need to never forget to free.
ordre: 30
versions: dev
cles: memory pointer unique shared weak allocator pool arena linear leak tracking memcpy new delete
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is for

A program asks for memory, uses it, then must give it back. If you forget to give it back, this is a leak: the program grows without end. If you give it back twice, it crashes. NKMemory helps you avoid both.

You find four families of tools.

- **Pointers that free by themselves.** [[NkUniquePtr]] has one owner. [[NkSharedPtr]] has several and frees when the last one leaves. [[NkWeakPtr]] watches a [[NkSharedPtr]] without keeping it alive.
- **Allocators.** An allocator gives memory and takes it back. Each one has its own way: [[NkLinearAllocator]] gives memory one block after another, [[NkArenaAllocator]] can go back, [[NkPoolAllocator]] gives blocks of the same size, [[NkFreeListAllocator]] can do everything.
- **Functions on bytes.** `NkMemCopy`, `NkMemSet`, `NkMemMove`, `NkMemCompare`, `NkMemZero` replace `memcpy` and its relatives.
- **A tracking system.** [[NkMemorySystem]] counts the allocations and can tell which ones were not given back.

## When to use it

- You create an object with `new`: give it to a [[NkUniquePtr]] right away. You cannot forget the `delete` any more.
- Several parts of the program use the same object (a texture, a sound): [[NkSharedPtr]].
- You create thousands of small objects of the same size (particles): [[NkPoolAllocator]].
- You have data that lives only for one frame: [[NkLinearAllocator]], then `Reset()` at the end of the frame.
- You look for a leak: [[NkMemorySystem]] and the macros `NK_MEM_NEW` and `NK_MEM_ALLOC`.

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKMemory"])
```

In a C++ file, include what you need:

```cpp fragment
#include "NKMemory/NkUniquePtr.h"    // NkUniquePtr, NkMakeUnique
#include "NKMemory/NkSharedPtr.h"    // NkSharedPtr, NkWeakPtr, NkMakeShared
#include "NKMemory/NkAllocator.h"    // the allocators
#include "NKMemory/NkUtils.h"        // NkMemCopy, NkMemSet, NkMemCompare...
#include "NKMemory/NKMemory.h"       // NkMemorySystem and the NK_MEM_* macros

using namespace nkentseu;
using namespace nkentseu::memory;    // the names of NKMemory live in nkentseu::memory
```

> [!attention] Two namespaces
> The NKMemory types are in `nkentseu::memory`. The fixed-size types (`nk_int32`...) are in `nkentseu`. Write the two `using namespace` lines, or put a prefix before each name.

## One owner: NkUniquePtr

A [[NkUniquePtr]] owns an object. When it is destroyed, the object is destroyed too. You create the object with `NkMakeUnique<T>(arguments)`. Here is a class that announces its creation and its destruction:

{{extrait:Foundation/NKMemory/pointeurs_uniques#classe}}

When the block ends, the resource is freed without you writing `delete`:

{{extrait:Foundation/NKMemory/pointeurs_uniques#portee}}

A [[NkUniquePtr]] cannot be copied, because there is only one owner. It is moved: the new owner takes the object, the old one becomes empty.

{{extrait:Foundation/NKMemory/pointeurs_uniques#deplacer}}

The useful methods:

- `Get()` returns the raw pointer, without changing the owner. `*p` and `p->` give access to the object.
- `IsValid()` tells whether there is an object.
- `Reset(new_one)` destroys the old object and takes the new one. `Reset()` alone destroys and empties.
- `Release()` returns the raw pointer and gives up ownership: you must destroy it yourself afterwards.
- `Swap(other)` swaps two owners.

{{extrait:Foundation/NKMemory/pointeurs_uniques#reset}}

For an array, `NkMakeUniqueArray<T>(count)` returns a `NkUniquePtr<T[]>` that you read with `[]`.

{{extrait:Foundation/NKMemory/pointeurs_uniques#tableau}}

{{exemple:Foundation/NKMemory/pointeurs_uniques}}

> [!attention] Release gives the responsibility
> After `Release()`, the [[NkUniquePtr]] no longer destroys the object. If you do not call `delete` yourself, it is a leak.

## Several owners: NkSharedPtr and NkWeakPtr

A [[NkSharedPtr]] keeps a counter: the number of owners. Each copy raises it, each destruction lowers it. When it reaches zero, the object is destroyed. You create the object with `NkMakeShared<T>(arguments)`. `UseCount()` gives the counter, and the counter is safe for several threads.

{{extrait:Foundation/NKMemory/pointeurs_partages#partage}}

A [[NkWeakPtr]] looks at the object without keeping it alive. It helps avoid two objects that hold each other and are never freed. `Expired()` tells whether the object is gone. `Lock()` returns a [[NkSharedPtr]]: full if the object still exists, empty if not.

{{extrait:Foundation/NKMemory/pointeurs_partages#faible}}

{{exemple:Foundation/NKMemory/pointeurs_partages}}

> [!attention] Lock before you use it
> Do not use the object of a [[NkWeakPtr]] without going through `Lock()`, and test the result with `IsValid()`. The object may be gone by then.

> [!attention] Known problem: NkIntrusivePtr
> The file `NKMemory/NkIntrusivePtr.h` does not build today: a documentation comment that is not closed properly breaks the file. Until this is fixed, do not include this file and use [[NkSharedPtr]].

## Allocators

An allocator is an object that gives memory (`Allocate(size)`) and takes it back (`Deallocate(pointer)`). All allocators have the same interface, [[NkAllocator]]. So you can choose the one that fits without changing the rest of the code.

- `Allocate(size)` returns a pointer, or `nullptr` if there is no room. **Always test the result.**
- `New<T>(arguments)` allocates and constructs an object. `Delete(pointer)` destroys it and gives it back. `NewArray<T>(count)` and `DeleteArray` do the same for an array.
- `Reset()` gives everything back at once, for the allocators that allow it.
- `NkGetDefaultAllocator()` gives the default allocator.

{{extrait:Foundation/NKMemory/allocateurs#defaut}}

Which allocator to choose?

- [[NkLinearAllocator]]: you take memory one block after another, and give everything back with `Reset()`. Very fast. For the data of one frame.
- [[NkArenaAllocator]]: like the linear one, but `CreateMarker()` notes the position and `FreeToMarker(marker)` goes back to that position.
- [[NkStackAllocator]]: like a stack, you can only give back the last block taken.
- [[NkPoolAllocator]]: blocks of a fixed size, `NkPoolAllocator(blockSize, blockCount)`. A block that was given back can be used again. For many identical objects.
- [[NkFreeListAllocator]]: all sizes, in any order. Slower, but the most flexible.
- `NkNewAllocator` and `NkMallocAllocator`: go through `operator new` and `malloc`.

{{extrait:Foundation/NKMemory/allocateurs#lineaire}}

{{extrait:Foundation/NKMemory/allocateurs#plein}}

{{extrait:Foundation/NKMemory/allocateurs#marqueur}}

{{extrait:Foundation/NKMemory/allocateurs#pool}}

{{exemple:Foundation/NKMemory/allocateurs}}

> [!attention] Allocate can fail
> An allocator with a fixed capacity (linear, arena, pool) returns `nullptr` when it is full. If you write through a null pointer, the program crashes.

> [!attention] A linear allocator does not destroy your objects
> `Reset()` gives the memory back, but calls no destructor. Put simple data in it, or destroy your objects yourself before `Reset()`.

## Copy, fill and compare bytes

These functions work on raw bytes, without the C library.

- `NkMemCopy(destination, source, size)` copies. The two zones must not overlap.
- `NkMemMove(destination, source, size)` also copies when the zones overlap.
- `NkMemSet(destination, value, size)` puts the same value in each byte. `NkMemZero(destination, size)` puts zero.
- `NkMemCompare(a, b, size)` returns 0 if the two zones are equal.
- `NkIsPowerOfTwo(n)` and `NkIsAlignedPtr(pointer, alignment)` test a power of two and an alignment.

{{extrait:Foundation/NKMemory/outils_memoire#copier}}

{{extrait:Foundation/NKMemory/outils_memoire#remplir}}

{{extrait:Foundation/NKMemory/outils_memoire#comparer}}

{{extrait:Foundation/NKMemory/outils_memoire#deplacer}}

{{extrait:Foundation/NKMemory/outils_memoire#alignement}}

{{exemple:Foundation/NKMemory/outils_memoire}}

## Count the memory: NkMemorySystem

[[NkMemorySystem]] is one system for the whole program. You reach it through `NK_MEMORY_SYSTEM`. It counts every allocation made by the `NK_MEM_*` macros, and can tell which ones were not given back.

- `NK_MEM_NEW(T, arguments)` and `NK_MEM_DELETE(pointer)`: like `new` and `delete`.
- `NK_MEM_NEW_ARRAY(T, count)` and `NK_MEM_DELETE_ARRAY(pointer)`: for an array.
- `NK_MEM_ALLOC(bytes)` and `NK_MEM_FREE(pointer)`: like `malloc` and `free`.
- `NK_MEMORY_SYSTEM.Initialize()` starts the system (it also starts by itself at the first allocation).
- `NK_MEMORY_SYSTEM.GetStats()` returns a [[NkMemoryStats]]: `liveBytes` (live bytes), `peakBytes` (the peak), `liveAllocations` (live allocations) and `totalAllocations`.
- `NK_MEMORY_SYSTEM.DumpLeaks()` writes the list of allocations that were never given back, with the file and the line of each one. `Shutdown(true)` does the same at shutdown.

{{extrait:Foundation/NKMemory/suivi_memoire#compter}}

{{extrait:Foundation/NKMemory/suivi_memoire#rendre}}

{{exemple:Foundation/NKMemory/suivi_memoire}}

> [!attention] An allocation made with plain new is not counted
> Only the allocations made by `NK_MEM_*` (or by an allocator of the tracking) are counted. A plain `new` stays invisible to [[NkMemorySystem]].

## Going further

NKMemory also contains a garbage collector ([[NkGarbageCollector]]), tracking by category with budgets, an allocation profiler, hash tables of pointers and a multi-level allocator. They are in the reference.

- The tutorial [Your first program with NKMemory](@/apprendre/nkmemory-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKMemory examples](@/guides/exemples-nkmemory).
- The [NKMemory reference](@/reference/foundation/nkmemory) lists every type and function, with its signature.
