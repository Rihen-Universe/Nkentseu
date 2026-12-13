---
titre: Your first program with NKCore
resume: In five steps, you choose types of fixed size, read their limits, return a value that can be missing, store one type among several, then work with bits.
ordre: 20
versions: dev
cles: tutorial first steps types limits optional variant bits
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

All the code in this tutorial is real: these are programs from `Docs/exemples/`, built and run every time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKPlatform tutorial](@/apprendre/nkplatform-premiers-pas). It adds NKCore to the list:

```jenga
with project("MyFirstProgram"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKCore", "NKPlatform", "NKContainers", "NKMemory"])
```

## Step 1: types whose size is known

Choose a `nk_*` type when the size matters: a file field, a network message, an array read by another machine.

{{extrait:Foundation/NKCore/types_et_limites#tailles}}

`nk_size` has the size of a pointer: it is the type of sizes and indexes.

## Step 2: know the limits of a type

Before you add two large numbers, ask how far your type can go. Beyond that, the result is wrong.

{{extrait:Foundation/NKCore/types_et_limites#limites}}

A number written in the code can carry its type with a suffix:

{{extrait:Foundation/NKCore/types_et_limites#suffixes}}

## Step 3: a value that can be missing

A function that looks for something must be able to answer "I found nothing". With [[NkOptional]], it says so without a special code:

{{extrait:Foundation/NKCore/optionnel#fonction}}

And you read the answer like this:

{{extrait:Foundation/NKCore/optionnel#lecture}}

The complete program:

{{exemple:Foundation/NKCore/optionnel}}

> [!attention] Test before you read
> Reading an empty box with `*box` is undefined behavior. Use `HasValue()` or `ValueOr()`.

## Step 4: one type among several

An [[NkVariant]] holds ONE type of its list. You read it with `GetIf`, which returns `nullptr` if the type is another one, or with `Visit`, which chooses the right function.

{{extrait:Foundation/NKCore/variant#visiteur}}

{{extrait:Foundation/NKCore/variant#visiter}}

Here is what the complete program prints:

{{exemple:Foundation/NKCore/variant}}

## Step 5: bits

An integer can carry several flags, one per bit. [[NkBits]] and the mask macros work with them:

{{extrait:Foundation/NKCore/bits#masques}}

{{extrait:Foundation/NKCore/bits#puissance}}

## What next

- Read [NKCore: the basic types and tools](@/manuel/foundation/nkcore) for atomics, assertions and pitfalls.
- Look up a name in the [NKCore reference](@/reference/foundation/nkcore) (shortcut: `Ctrl` `K`).
