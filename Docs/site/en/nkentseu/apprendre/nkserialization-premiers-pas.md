---
titre: Your first program with NKSerialization
resume: In four steps, you fill an archive, you write it as JSON, you save an object of your class and you load it back from a file.
ordre: 100
versions: dev
cles: tutorial first steps serialization archive json object file
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

All the code in this tutorial is real: these are programs from `Docs/exemples/`, compiled and run each time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKSerialization to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKSerialization", "NKReflection", "NKFileSystem", "NKThreading", "NKLogger", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Step 1: fill an archive

{{extrait:System/NKSerialization/archive#valeurs}}

## Step 2: write it as JSON and read it back

{{extrait:System/NKSerialization/formats#json}}

## Step 3: save an object of your class

{{extrait:System/NKSerialization/serialisable#classe}}

{{extrait:System/NKSerialization/serialisable#texte}}

## Step 4: in a file

{{extrait:System/NKSerialization/serialisable#fichier}}

## What next

- Read [NKSerialization: save and load data and objects](@/manuel/system/nkserialization) for the other formats and for reflected classes.
- All the complete examples are in [The NKSerialization examples](@/guides/exemples-nkserialization).
