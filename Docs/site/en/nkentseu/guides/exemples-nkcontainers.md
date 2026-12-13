---
titre: The NKContainers examples
resume: Complete programs, built and run every time the documentation is built, with what they print.
ordre: 40
versions: dev
cles: examples programs vector array list table set stack queue pair tuple string format
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Each example is a file in `Docs/exemples/Foundation/NKContainers/`. Jenga builds it as a console program, then `jenga docs exemples` runs it and compares its output with the expected text. An example that no longer builds, or that prints something else, stops the site build.

## The vector

{{exemple:Foundation/NKContainers/vecteur}}

## The fixed array and the ring

{{exemple:Foundation/NKContainers/tableau_et_anneau}}

## The lists

{{exemple:Foundation/NKContainers/listes}}

## The tables

{{exemple:Foundation/NKContainers/tables}}

## The set

{{exemple:Foundation/NKContainers/ensembles}}

## Stacks and queues

{{exemple:Foundation/NKContainers/adaptateurs}}

## Pairs and tuples

{{exemple:Foundation/NKContainers/paires}}

## Strings

{{exemple:Foundation/NKContainers/chaines}}

## Formatting

{{exemple:Foundation/NKContainers/formatage}}
