---
titre: Your first program with NKContainers
resume: In six steps, you store numbers in a vector, you search by name in a table, you remove duplicates, you handle queues, you work with text and you format what you write.
ordre: 40
versions: dev
cles: tutorial first steps container vector table set stack queue string format
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

All the code in this tutorial is real: these are programs from `Docs/exemples/`, built and run every time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKContainers to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKContainers", "NKMemory", "NKCore", "NKPlatform"])
```

## Step 1: a vector

A [[NkVector]] is a list of values that grows when you add. `PushBack` adds at the end.

{{extrait:Foundation/NKContainers/vecteur#creer}}

Read an element with `[number]` (the first one has number 0), or with `At(number)` which checks the number.

{{extrait:Foundation/NKContainers/vecteur#lire}}

## Step 2: insert, remove, search

{{extrait:Foundation/NKContainers/vecteur#modifier}}

{{extrait:Foundation/NKContainers/vecteur#chercher}}

## Step 3: search by name with a table

A [[NkHashMap]] links a key (here a name) to a value (here a score).

{{extrait:Foundation/NKContainers/tables#hachage}}

When you are not sure that the key exists, `Find` returns a pointer, or `nullptr` if it is missing.

{{extrait:Foundation/NKContainers/tables#chercher}}

## Step 4: remove duplicates with a set

A [[NkSet]] refuses a value it already has, and is visited in increasing order.

{{extrait:Foundation/NKContainers/ensembles#ensemble}}

{{extrait:Foundation/NKContainers/ensembles#parcours}}

## Step 5: a queue and a stack

A queue serves in the order of arrival. A stack serves in the opposite order.

{{extrait:Foundation/NKContainers/adaptateurs#file}}

{{extrait:Foundation/NKContainers/adaptateurs#pile}}

## Step 6: text

A [[NkString]] is joined with `+`, searched with `Contains` and `Find`, and formatted with `NkFormat`.

{{extrait:Foundation/NKContainers/chaines#creer}}

{{extrait:Foundation/NKContainers/chaines#chercher}}

{{extrait:Foundation/NKContainers/formatage#simple}}

## And now

- Read [NKContainers: containers, strings and printing](@/manuel/foundation/nkcontainers) for the lists, the ring, the pairs, the tuples and the traps.
- All the complete examples are in [The NKContainers examples](@/guides/exemples-nkcontainers).
