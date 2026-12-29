---
titre: Your first program with NKReflection
resume: In five steps, you make a class visible, you list its members, you change them by name, you call a method and you create an object from a name.
ordre: 80
versions: dev
cles: tutorial first steps reflection class property method variant enumeration
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

All the code in this tutorial is real: these are programs from `Docs/exemples/`, compiled and run each time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKReflection to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKReflection", "NKThreading", "NKLogger", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Step 1: a value without a fixed type

A [[NkReflectVariant]] keeps a value and knows how to convert it.

{{extrait:System/NKReflection/types_et_valeurs#variant}}

## Step 2: make a class visible

Three macros: `NKENTSEU_REFLECT_CLASS`, `NKENTSEU_REFLECT_PROPERTY` and `NKENTSEU_REGISTER_CLASS`.

{{extrait:System/NKReflection/classes_et_proprietes#classe}}

## Step 3: list the members

You find the [[NkClass]] by its name, then you walk through its [[NkProperty]] items.

{{extrait:System/NKReflection/classes_et_proprietes#liste}}

## Step 4: read and write by name

{{extrait:System/NKReflection/classes_et_proprietes#valeurs}}

## Step 5: call a method and create an object

{{extrait:System/NKReflection/methodes_et_usine#variant}}

{{extrait:System/NKReflection/methodes_et_usine#usine}}

## What next

- Read [NKReflection: read and change your classes without knowing them](@/manuel/system/nkreflection) for inheritance, the inspector and enumerations.
- All the complete examples are in [The NKReflection examples](@/guides/exemples-nkreflection).
