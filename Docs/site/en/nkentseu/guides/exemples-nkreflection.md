---
titre: The NKReflection examples
resume: Complete programs, compiled and run each time the documentation is built, with what they print.
ordre: 80
versions: dev
cles: examples programs reflection type class property method variant inspector enumeration
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Each example is a file in `Docs/exemples/System/NKReflection/`. Jenga builds it as a console program, then `jenga docs exemples` runs it and compares its output with what is expected. An example that no longer compiles, or no longer prints the same thing, blocks the build of the site.

## Types and values

{{exemple:System/NKReflection/types_et_valeurs}}

## Classes and their properties

{{exemple:System/NKReflection/classes_et_proprietes}}

## Methods and the factory

{{exemple:System/NKReflection/methodes_et_usine}}

## The inspector and enumerations

{{exemple:System/NKReflection/inspecteur_et_enums}}
