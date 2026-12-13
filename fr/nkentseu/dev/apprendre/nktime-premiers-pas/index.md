# Ton premier programme avec NKTime

En cinq étapes, tu mesures un temps, tu dis une durée, tu cadences une boucle de jeu, tu lis la date et tu changes de fuseau.


Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKTime à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKTime", "NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : mesurer un temps

Un [[NkChrono]] démarre quand tu le construis. `Elapsed()` rend le temps écoulé.

```cpp
// Le chronomètre démarre quand tu le construis.
NkChrono chrono;
NkChrono::Sleep(static_cast<int64>(30));   // on attend 30 millisecondes

// Elapsed() lit le temps écoulé sans remettre le chrono à zéro.
NkElapsedTime ecoule = chrono.Elapsed();
NkPrintln("au moins 30 ms : {}", ecoule.ToMilliseconds() >= 30.0);
NkPrintln("moins d'une seconde : {}", ecoule.ToSeconds() < 1.0);
```


## Étape 2 : lire le résultat dans l'unité que tu veux

Le résultat est un [[NkElapsedTime]]. Il garde la même durée en nanosecondes, microsecondes, millisecondes et secondes.

```cpp
// NkElapsedTime garde la même durée dans quatre unités. Tu lis celle qui t'arrange.
NkElapsedTime une = NkElapsedTime::FromMilliseconds(1500.0);
NkPrintln("{} ns", static_cast<int64>(une.nanoseconds));
NkPrintln("{} us", static_cast<int64>(une.microseconds));
NkPrintln("{} ms", une.milliseconds);
NkPrintln("{} s", une.seconds);
NkPrintln("texte : {}", une.ToString().CStr());
```


## Étape 3 : dire une durée

Une [[NkDuration]] sert à dire une durée ou à calculer avec elle. Écris les entiers avec `LL`.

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


## Étape 4 : cadencer une boucle de jeu

[[NkClock]] donne la durée de chaque image avec `Tick()`, et sait mettre en pause ou ralentir.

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


## Étape 5 : la date, l'heure et le fuseau

[[NkDate]] est un jour, [[NkTime]] une heure du jour, [[NkTimeZone]] passe d'un fuseau à l'autre.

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


## Et maintenant

- Lis [NKTime : mesurer le temps, dire une durée, lire la date](@/manuel/system/nktime) pour les écarts, les pièges de l'attente et l'horloge du calendrier.
- Tous les exemples complets sont dans [Les exemples de NKTime](@/guides/exemples-nktime).
