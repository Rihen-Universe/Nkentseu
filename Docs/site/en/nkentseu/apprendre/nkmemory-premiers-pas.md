---
titre: Your first program with NKMemory
resume: In five steps, you let a pointer free your memory, you share an object, you choose an allocator, you copy bytes and you count the memory in use.
ordre: 30
versions: dev
cles: tutorial first steps memory pointer unique shared allocator
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

All the code in this tutorial is real: these are programs from `Docs/exemples/`, built and run every time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKMemory to the list:

```jenga
with project("MyFirstProgram"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Step 1: a pointer that frees by itself

Here is a class that says when it is created and when it is destroyed:

{{extrait:Foundation/NKMemory/pointeurs_uniques#classe}}

With a [[NkUniquePtr]], it is destroyed at the end of the block. You never write `delete`.

{{extrait:Foundation/NKMemory/pointeurs_uniques#portee}}

## Step 2: give the object to someone else

A [[NkUniquePtr]] cannot be copied: it is moved.

{{extrait:Foundation/NKMemory/pointeurs_uniques#deplacer}}

## Step 3: share an object

When several parts of the program use the same object, take a [[NkSharedPtr]]. The object is destroyed when the last owner leaves.

{{extrait:Foundation/NKMemory/pointeurs_partages#partage}}

## Step 4: choose an allocator

A [[NkLinearAllocator]] gives memory one block after another, and gives it all back at once with `Reset()`.

{{extrait:Foundation/NKMemory/allocateurs#lineaire}}

> [!attention] Test the result
> When there is no room, `Allocate` returns `nullptr`.

{{extrait:Foundation/NKMemory/allocateurs#plein}}

## Step 5: count the memory

{{extrait:Foundation/NKMemory/suivi_memoire#compter}}

{{extrait:Foundation/NKMemory/suivi_memoire#rendre}}

## What next

- Read [NKMemory: memory, its owners and its allocators](@/manuel/foundation/nkmemory) for pools, arenas, byte functions and pitfalls.
- All the complete examples are in [The NKMemory examples](@/guides/exemples-nkmemory).
