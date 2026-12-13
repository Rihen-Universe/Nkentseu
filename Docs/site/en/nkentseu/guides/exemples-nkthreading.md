---
titre: The NKThreading examples
resume: Complete programs, compiled and run each time the documentation is built, with what they print.
ordre: 50
versions: dev
cles: examples programs thread mutex lock semaphore pool future
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Each example is a file in `Docs/exemples/System/NKThreading/`. Jenga builds it as a console program, then `jenga docs exemples` runs it and compares its output with what is expected. An example that no longer compiles, or no longer prints the same thing, blocks the build of the site.

## Start threads and wait for them

{{exemple:System/NKThreading/fils}}

## Protect shared data

{{exemple:System/NKThreading/verrous}}

## Make a thread wait

{{exemple:System/NKThreading/attendre}}

## Many readers, one writer

{{exemple:System/NKThreading/lecture_ecriture}}

## A pool of threads

{{exemple:System/NKThreading/pool}}

## Results between threads and one value per thread

{{exemple:System/NKThreading/futurs}}
