---
titre: Your first program with NKStream
resume: In four steps, you write bytes in memory, you read them back, you write them in a file and you add some at the end.
ordre: 90
versions: dev
cles: tutorial first steps stream bytes file memory
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

All the code in this tutorial is real: these are programs from `Docs/exemples/`, compiled and run each time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKStream to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKStream", "NKFileSystem", "NKThreading", "NKLogger", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Step 1: write in memory

A [[NkBinaryStream]] is a buffer that grows by itself. `Write` writes whole elements.

{{extrait:System/NKStream/flux_en_memoire#ecrire}}

## Step 2: read back

`Seek(0)` goes back to the start, `Read` reads again.

{{extrait:System/NKStream/flux_en_memoire#lire}}

## Step 3: write in a file

With a [[NkFileStream]], you open, you write and you close. The moves are the same as in memory.

{{extrait:System/NKStream/flux_fichier#ecrire}}

{{extrait:System/NKStream/flux_fichier#lire}}

## Step 4: add at the end

{{extrait:System/NKStream/flux_fichier#ajouter}}

## What next

- Read [NKStream: read and write bytes](@/manuel/system/nkstream) for the traps of the buffer and the open modes.
- All the complete examples are in [The NKStream examples](@/guides/exemples-nkstream).
