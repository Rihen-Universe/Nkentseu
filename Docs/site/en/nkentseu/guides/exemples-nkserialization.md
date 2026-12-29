---
titre: The NKSerialization examples
resume: Complete programs, compiled and run each time the documentation is built, with what they print.
ordre: 100
versions: dev
cles: examples programs serialization archive json xml yaml binary object file
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Each example is a file in `Docs/exemples/System/NKSerialization/`. Jenga builds it as a console program, then `jenga docs exemples` runs it and compares its output with what is expected. An example that no longer compiles, or no longer prints the same thing, blocks the build of the site.

## The archive

{{exemple:System/NKSerialization/archive}}

## The formats

{{exemple:System/NKSerialization/formats}}

## Saving an object of your class

{{exemple:System/NKSerialization/serialisable}}

## Saving a reflected class

{{exemple:System/NKSerialization/objets_reflechis}}
