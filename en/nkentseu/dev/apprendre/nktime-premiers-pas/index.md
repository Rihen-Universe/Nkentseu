# Your first program with NKTime

In five steps, you measure a time, you say a duration, you drive a game loop, you read the date and you change time zone.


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

```cpp
// Le chronomètre démarre quand tu le construis.
NkChrono chrono;
NkChrono::Sleep(static_cast<int64>(30));   // on attend 30 millisecondes

// Elapsed() lit le temps écoulé sans remettre le chrono à zéro.
NkElapsedTime ecoule = chrono.Elapsed();
NkPrintln("au moins 30 ms : {}", ecoule.ToMilliseconds() >= 30.0);
NkPrintln("moins d'une seconde : {}", ecoule.ToSeconds() < 1.0);
```


## Step 2: read the result in the unit you want

The result is an [[NkElapsedTime]]. It keeps the same duration in nanoseconds, microseconds, milliseconds and seconds.

```cpp
// NkElapsedTime garde la même durée dans quatre unités. Tu lis celle qui t'arrange.
NkElapsedTime une = NkElapsedTime::FromMilliseconds(1500.0);
NkPrintln("{} ns", static_cast<int64>(une.nanoseconds));
NkPrintln("{} us", static_cast<int64>(une.microseconds));
NkPrintln("{} ms", une.milliseconds);
NkPrintln("{} s", une.seconds);
NkPrintln("texte : {}", une.ToString().CStr());
```


## Step 3: say a duration

An [[NkDuration]] is used to say a duration or to calculate with it. Write whole numbers with `LL`.

```cpp
// Chaque unité a sa fabrique. Avec un entier, écris le nombre avec LL (int64) : un simple 90 est ambigu
// entre la version entière et la version à virgule.
NkDuration minutes = NkDuration::FromMinutes(90LL);
NkDuration secondes = NkDuration::FromSeconds(1.5);   // un nombre à virgule est accepté
NkDuration rien = NkDuration::Zero();
NkPrintln("90 minutes : {}", minutes.ToString().CStr());
NkPrintln("1,5 seconde : {}", secondes.ToString().CStr());
NkPrintln("zéro : {}", rien.ToString().CStr());
```


```cpp
// On additionne, on soustrait, on multiplie par un nombre, on divise par un nombre.
NkDuration heure = NkDuration::FromHours(1LL);
NkDuration quart = NkDuration::FromMinutes(15LL);
NkPrintln("heure + quart = {}", (heure + quart).ToString().CStr());
NkPrintln("heure - quart = {}", (heure - quart).ToString().CStr());
NkPrintln("quart * 3 = {}", (quart * 3.0).ToString().CStr());
NkPrintln("heure / 4 = {}", (heure / 4.0).ToString().CStr());
// Diviser une durée par une durée donne un nombre : combien de fois l'une tient dans l'autre.
NkPrintln("heure / quart = {}", heure / quart);
```


## Step 4: drive a game loop

[[NkClock]] gives the duration of each frame with `Tick()`, and can pause or slow down.

```cpp
// Une frame : tu appelles Tick() une fois au début. Elle rend l'état de la frame.
NkClock horloge;
NkChrono::Sleep(static_cast<int64>(20));
const NkClock::NkTime& frame = horloge.Tick();
NkPrintln("numéro de la frame : {}", frame.frameCount);
NkPrintln("durée de la frame positive : {}", frame.delta > 0.0f);
NkPrintln("temps total positif : {}", frame.total > 0.0f);
```


```cpp
// En pause, le delta et les images par seconde valent zéro, mais les frames se comptent toujours.
horloge.Pause();
NkPrintln("en pause : {}", horloge.IsPaused());
const NkClock::NkTime& figee = horloge.Tick();
NkPrintln("delta : {}", figee.delta);
NkPrintln("images par seconde : {}", figee.fps);
NkPrintln("numéro de la frame : {}", figee.frameCount);
horloge.Resume();
NkPrintln("en pause : {}", horloge.IsPaused());
```


## Step 5: the date, the time and the time zone

[[NkDate]] is a day, [[NkTime]] is a time of day, [[NkTimeZone]] goes from one time zone to another.

```cpp
// Une NkDate est une date du calendrier grégorien : année, mois, jour. Elle doit être valide.
NkDate jour(2024, 2, 29);
NkPrintln("date : {}", jour.ToString().CStr());
NkPrintln("année {}, mois {}, jour {}", jour.GetYear(), jour.GetMonth(), jour.GetDay());
NkPrintln("nom du mois : {}", jour.GetMonthName().CStr());
```


```cpp
// ToLocal passe de UTC à l'heure du fuseau. ToUtc fait le chemin inverse. Il faut aussi donner une date.
NkDate jour(2026, 1, 1);
NkTime en_utc(10, 0, 0);
NkTime chez_eux = inde.ToLocal(en_utc, jour);
NkTime retour = inde.ToUtc(chez_eux, jour);
NkPrintln("10 h UTC devient : {}", chez_eux.ToString().CStr());
NkPrintln("et revient à : {}", retour.ToString().CStr());
NkPrintln("écart à cette date : {}", inde.GetUtcOffset(jour).ToString().CStr());
```


## What next

- Read [NKTime: measure time, say a duration, read the date](@/manuel/system/nktime) for spans, the traps of waiting and the calendar clock.
- All the complete examples are in [The NKTime examples](@/guides/exemples-nktime).
