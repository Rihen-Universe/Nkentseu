---
titre: Your first program with NKTime
resume: In five steps, you measure a time, you say a duration, you drive a game loop, you read the date and you change time zone.
ordre: 70
versions: dev
cles: tutorial first steps time chrono duration date hour time zone clock
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

All the code in this tutorial is real: these are programs from `Docs/exemples/`, compiled and run each time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKTime to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKTime", "NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Step 1: measure a time

An [[NkChrono]] starts when you build it. `Elapsed()` gives the time that has passed.

{{extrait:System/NKTime/chronometre#mesurer}}

## Step 2: read the result in the unit you want

The result is an [[NkElapsedTime]]. It keeps the same duration in nanoseconds, microseconds, milliseconds and seconds.

{{extrait:System/NKTime/chronometre#unites}}

## Step 3: say a duration

An [[NkDuration]] is used to say a duration or to calculate with it. Write whole numbers with `LL`.

{{extrait:System/NKTime/durees#creer}}

{{extrait:System/NKTime/durees#calcul}}

## Step 4: drive a game loop

[[NkClock]] gives the duration of each frame with `Tick()`, and can pause or slow down.

{{extrait:System/NKTime/horloge_de_jeu#tick}}

{{extrait:System/NKTime/horloge_de_jeu#pause}}

## Step 5: the date, the time and the time zone

[[NkDate]] is a day, [[NkTime]] is a time of day, [[NkTimeZone]] goes from one time zone to another.

{{extrait:System/NKTime/dates_et_heures#date}}

{{extrait:System/NKTime/fuseaux_et_horloge_murale#convertir}}

## What next

- Read [NKTime: measure time, say a duration, read the date](@/manuel/system/nktime) for spans, the traps of waiting and the calendar clock.
- All the complete examples are in [The NKTime examples](@/guides/exemples-nktime).
