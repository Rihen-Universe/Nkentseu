---
titre: The NKStream examples
resume: Complete programs, compiled and run each time the documentation is built, with what they print.
ordre: 90
versions: dev
cles: examples programs stream bytes binary file memory
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Each example is a file in `Docs/exemples/System/NKStream/`. Jenga builds it as a console program, then `jenga docs exemples` runs it and compares its output with what is expected. An example that no longer compiles, or no longer prints the same thing, blocks the build of the site.

## A stream in memory

{{exemple:System/NKStream/flux_en_memoire}}

## A stream in a file

{{exemple:System/NKStream/flux_fichier}}
