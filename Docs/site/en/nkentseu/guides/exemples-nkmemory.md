---
titre: The NKMemory examples
resume: Complete programs, built and run every time the documentation is built, with what they print.
ordre: 30
versions: dev
cles: examples programs pointer unique shared allocator bytes tracking
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Each example is a file in `Docs/exemples/Foundation/NKMemory/`. Jenga builds it as a console program, then `jenga docs exemples` runs it and compares its output with the expected text. An example that no longer builds, or that prints something else, stops the site build.

## The unique owner

{{exemple:Foundation/NKMemory/pointeurs_uniques}}

## Several owners and the observer

{{exemple:Foundation/NKMemory/pointeurs_partages}}

## Allocators

{{exemple:Foundation/NKMemory/allocateurs}}

## Copy, fill and compare bytes

{{exemple:Foundation/NKMemory/outils_memoire}}

## Count the memory

{{exemple:Foundation/NKMemory/suivi_memoire}}
