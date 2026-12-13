---
titre: The NKCore examples
resume: Complete programs, built and run every time the documentation is built, with what they print.
ordre: 20
versions: dev
cles: examples programs types limits optional variant bits atomic macros snprintf
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Each example is a file of `Docs/exemples/Foundation/NKCore/`. Jenga builds it as a console program, then `jenga docs exemples` runs it and compares its output with what is expected. An example that no longer builds, or no longer prints the same thing, stops the build of the site.

## Types of fixed size, their limits, the suffixes

{{exemple:Foundation/NKCore/types_et_limites}}

## A value that can be missing

{{exemple:Foundation/NKCore/optionnel}}

## One type among several

{{exemple:Foundation/NKCore/variant}}

## Bit operations

{{exemple:Foundation/NKCore/bits}}

## Atomic variables and the lock

{{exemple:Foundation/NKCore/atomiques}}

## The small macros, and the double evaluation pitfall

{{exemple:Foundation/NKCore/macros_utiles}}

## Writing formatted text into a buffer

{{exemple:Foundation/NKCore/texte_formate}}
