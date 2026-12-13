---
titre: The NKLogger examples
resume: Complete programs, compiled and run each time the documentation is built, with what they print.
ordre: 60
versions: dev
cles: examples programs log logger sink file pattern asynchronous
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Each example is a file in `Docs/exemples/System/NKLogger/`. Jenga builds it as a console program, then `jenga docs exemples` runs it and compares its output with what is expected. An example that no longer compiles, or no longer prints the same thing, blocks the build of the site.

## A first log

{{exemple:System/NKLogger/premier_journal}}

## Patterns and levels

{{exemple:System/NKLogger/motifs}}

## Files

{{exemple:System/NKLogger/fichiers}}

## The global logger and the registry

{{exemple:System/NKLogger/global_et_registre}}

## Write without slowing down

{{exemple:System/NKLogger/asynchrone}}
