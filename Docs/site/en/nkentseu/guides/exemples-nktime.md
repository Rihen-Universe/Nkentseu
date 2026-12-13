---
titre: The NKTime examples
resume: Complete programs, compiled and run each time the documentation is built, with what they print.
ordre: 70
versions: dev
cles: examples programs time chrono duration clock date hour time zone
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Each example is a file in `Docs/exemples/System/NKTime/`. Jenga builds it as a console program, then `jenga docs exemples` runs it and compares its output with what is expected. An example that no longer compiles, or no longer prints the same thing, blocks the build of the site.

## Measure with a stopwatch

{{exemple:System/NKTime/chronometre}}

## Say a duration

{{exemple:System/NKTime/durees}}

## The clock of a game loop

{{exemple:System/NKTime/horloge_de_jeu}}

## Dates, times and spans

{{exemple:System/NKTime/dates_et_heures}}

## Time zones and the calendar clock

{{exemple:System/NKTime/fuseaux_et_horloge_murale}}
