---
titre: NKTime : mesurer le temps, dire une durée, lire la date
resume: Mesurer combien de temps passe, dire une durée sans se tromper d'unité, cadencer une boucle de jeu, lire la date et l'heure, et passer d'un fuseau horaire à l'autre.
ordre: 70
versions: dev
cles: temps time chrono chronomètre durée duration date heure fuseau horloge delta fps sleep dormir calendrier timestamp
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## À quoi il sert

NKTime répond à quatre questions simples.

- **Combien de temps a duré ce travail ?** [[NkChrono]] mesure, et [[NkElapsedTime]] rend le résultat dans quatre unités.
- **Quelle durée veux-tu dire ?** [[NkDuration]] garde une durée en nanosecondes entières. Elle sert à demander une attente ou à calculer sans erreur d'arrondi.
- **Comment cadencer un jeu ?** [[NkClock]] donne le temps de chaque image, la pause et le ralenti.
- **Quelle est la date, quelle est l'heure ?** [[NkDate]], [[NkTime]], [[NkTimeSpan]], [[NkTimeZone]] et [[NkSystemClock]] s'occupent du calendrier.

Il y a deux sortes d'horloges, et il ne faut pas les mélanger.

- L'horloge de **mesure** (`NkChrono`, `NkClock`) ne recule jamais. Utilise-la pour mesurer une durée.
- L'horloge du **calendrier** (`NkSystemClock`, `NkDate::GetCurrent`) donne la date et l'heure de la machine. Un changement d'heure ou une synchronisation peut la faire reculer. Utilise-la pour dater un événement, jamais pour mesurer une durée.

## Quand l'utiliser

- Tu veux savoir combien de temps prend une fonction : [[NkChrono]].
- Tu veux attendre un moment : `NkChrono::Sleep(...)`.
- Tu écris une boucle de jeu : [[NkClock]].
- Tu veux nommer un fichier avec la date : [[NkSystemClock]] et `StampCompact`.
- Tu veux calculer sur des jours et des heures : [[NkTimeSpan]].

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKTime"])
```

Dans un fichier C++, inclus ce dont tu as besoin :

```cpp fragment
#include "NKTime/NkChrono.h"        // NkChrono
#include "NKTime/NkElapsedTime.h"   // NkElapsedTime
#include "NKTime/NkDuration.h"      // NkDuration
#include "NKTime/NkClock.h"         // NkClock
#include "NKTime/NkDate.h"          // NkDate
#include "NKTime/NkTimeOfDay.h"         // NkTime (l'heure du jour)
#include "NKTime/NkTimeSpan.h"      // NkTimeSpan
#include "NKTime/NkTimeZone.h"      // NkTimeZone
#include "NKTime/NkSystemClock.h"   // NkSystemClock

using namespace nkentseu;   // tous les noms de NKTime vivent dans nkentseu
```

> [!attention] NkTime est l'heure du jour, et NkClock::NkTime est autre chose
> Le nom `NkTime` désigne deux types. Dans `NkTimeOfDay.h`, [[NkTime]] est une heure du jour (heure, minute, seconde). Dans `NkClock.h`, `NkClock::NkTime` est l'état d'une image de jeu. Écris toujours `NkClock::NkTime` en entier pour le second.

## Mesurer avec NkChrono

Un [[NkChrono]] démarre quand tu le construis. `Elapsed()` rend le temps écoulé sans toucher au chrono. Le résultat est un [[NkElapsedTime]].

{{extrait:System/NKTime/chronometre#mesurer}}

`Reset()` rend le temps écoulé puis remet le chrono à zéro. Utilise-le pour mesurer des intervalles qui se suivent.

{{extrait:System/NKTime/chronometre#remise_a_zero}}

Un [[NkElapsedTime]] garde la durée en nanosecondes, microsecondes, millisecondes et secondes, dans les champs `nanoseconds`, `microseconds`, `milliseconds` et `seconds`. Tu lis le champ qui t'arrange, ou tu appelles `ToNanoseconds()`, `ToMicroseconds()`, `ToMilliseconds()`, `ToSeconds()`. Pour en créer un : `FromNanoseconds`, `FromMicroseconds`, `FromMilliseconds`, `FromSeconds`.

{{extrait:System/NKTime/chronometre#unites}}

Il se calcule comme un nombre : `+`, `-`, `*` et `/` par un nombre à virgule, et les six comparaisons.

{{extrait:System/NKTime/chronometre#calcul}}

`NkChrono::Now()` donne un instant absolu qui ne recule jamais. Sa valeur seule ne veut rien dire : on la compare à une autre. `GetFrequency()` donne la fréquence de l'horloge en Hz.

{{extrait:System/NKTime/chronometre#instant}}

### Attendre

`NkChrono::Sleep` endort le fil courant. Tu peux donner des millisecondes (entières ou à virgule), ou une [[NkDuration]]. `SleepMilliseconds`, `SleepMicroseconds` et `SleepNanoseconds` disent l'unité dans leur nom. `YieldThread()` rend la main au système sans attendre.

> [!attention] Un sommeil court dure plus longtemps sous Windows
> Sans réglage, un sommeil dure au moins environ 15,5 millisecondes sous Windows, même si tu en demandes 1. Pour un sommeil plus fin, entoure-le de `NkChrono::BeginPreciseTiming()` et `NkChrono::EndPreciseTiming()`. `IsPreciseTimingActive()` dit si ton processus a demandé cette minuterie fine. Elle consomme un peu plus d'énergie : ne la laisse pas allumée sans raison. Sur les autres systèmes, ces fonctions existent et ne font rien.

> [!attention] Un entier seul est ambigu
> `NkChrono::Sleep(30)` ne compile pas : `30` convient à la version entière et à la version à virgule. Écris `Sleep(static_cast<int64>(30))`, `Sleep(30.0)` ou `SleepMilliseconds(30)`.

{{extrait:System/NKTime/chronometre#dormir}}

{{exemple:System/NKTime/chronometre}}

## Dire une durée avec NkDuration

Une [[NkDuration]] compte en nanosecondes entières, donc ses calculs sont exacts. Chaque unité a sa fabrique : `FromNanoseconds`, `FromMicroseconds`, `FromMilliseconds`, `FromSeconds`, `FromMinutes`, `FromHours`, `FromDays`. `Zero()`, `Max()` et `Min()` donnent les valeurs particulières.

> [!attention] Écris les entiers avec LL
> Chaque fabrique existe en version entière (`int64`) et en version à virgule. Un simple `FromMinutes(90)` convient aux deux et ne compile pas. Écris `FromMinutes(90LL)`, ou `FromMinutes(90.0)`. La même règle vaut pour `NkClock::Sleep` et `NkChrono::Sleep`.

{{extrait:System/NKTime/durees#creer}}

Pour relire une durée : `ToNanoseconds()`, `ToMicroseconds()`, `ToMilliseconds()`, `ToSeconds()`, `ToMinutes()`, `ToHours()`, `ToDays()` rendent un entier (la partie décimale est coupée). Avec un `F` à la fin (`ToHoursF()`...), tu obtiens un nombre à virgule.

{{extrait:System/NKTime/durees#lire}}

`ToString()` choisit l'unité la plus lisible et garde deux décimales (trois pour les secondes) : `1.51h` pour une heure et demie, un peu plus. `ToStringPrecise()` écrit toujours les nanosecondes.

{{extrait:System/NKTime/durees#texte}}

On calcule avec `+`, `-`, `*` et `/` par un nombre, `+=`, `-=`, `*=`, `/=`, et le signe moins. Diviser une durée par une durée donne un nombre à virgule : combien de fois l'une tient dans l'autre.

{{extrait:System/NKTime/durees#calcul}}

Une durée peut être négative. `IsNegative()`, `IsZero()` et `IsPositive()` la décrivent, `Abs()` donne sa valeur absolue.

{{extrait:System/NKTime/durees#signe}}

{{extrait:System/NKTime/durees#comparer}}

{{exemple:System/NKTime/durees}}

## Cadencer un jeu avec NkClock

Une boucle de jeu a besoin de savoir combien de temps a duré la dernière image. [[NkClock]] le fait pour toi. Tu appelles `Tick()` une fois par image. Il rend une référence vers l'état de l'image, de type `NkClock::NkTime`.

| Champ | Ce qu'il contient |
|---|---|
| `delta` | la durée de l'image précédente, en secondes |
| `total` | le temps écoulé depuis la création ou `Reset()`, en secondes |
| `frameCount` | le nombre d'images depuis la création ou `Reset()` |
| `fps` | les images par seconde, estimées sur plusieurs images |
| `fixedDelta` | le pas fixe, pour la physique |
| `timeScale` | la vitesse du temps (1 est normal) |

`Scaled()` donne `delta * timeScale`, et `FixedScaled()` donne `fixedDelta * timeScale`. La référence rendue par `Tick()` ne vaut que jusqu'au prochain `Tick()` ou `Reset()` : copie ce dont tu as besoin.

{{extrait:System/NKTime/horloge_de_jeu#tick}}

`SetTimeScale` règle la vitesse du temps : 0.5 ralentit de moitié, 2.0 double. `SetFixedDelta` règle le pas fixe.

{{extrait:System/NKTime/horloge_de_jeu#vitesse}}

`Pause()` arrête le temps : `delta` et `fps` valent zéro, et les images continuent de se compter. `Resume()` reprend, `IsPaused()` dit l'état.

{{extrait:System/NKTime/horloge_de_jeu#pause}}

`Reset()` remet tout à zéro.

{{extrait:System/NKTime/horloge_de_jeu#recommencer}}

{{exemple:System/NKTime/horloge_de_jeu}}

## Les dates, les heures et les écarts

Trois types se complètent.

- [[NkDate]] est un jour du calendrier grégorien : année, mois, jour. L'année va de 1601 à 30827.
- [[NkTime]] est une heure du jour : heure, minute, seconde, milliseconde, et une partie de la milliseconde en nanosecondes.
- [[NkTimeSpan]] est un écart de temps signé : des jours, des heures, des minutes, des secondes.

`NkDate::GetCurrent()` et `NkTime::GetCurrent()` lisent la date et l'heure locales de la machine. Le constructeur sans argument de `NkDate` fait de même.

### NkDate

{{extrait:System/NKTime/dates_et_heures#date}}

> [!attention] Donne une date qui existe
> `NkDate(2025, 2, 30)` n'a pas de sens. Le code vérifie la date par une assertion, mais les assertions sont coupées en Release : tu n'auras aucun message, juste une date fausse. Vérifie avec `DaysInMonth` avant de construire.

Deux fonctions statiques ne demandent aucune date : `NkDate::DaysInMonth(année, mois)` et `NkDate::IsLeapYear(année)`.

{{extrait:System/NKTime/dates_et_heures#calendrier}}

`GetMonthName()` rend le nom du mois **en français**, avec son accent (« Février »). `ToString()` écrit la date au format `AAAA-MM-JJ`. `SetYear`, `SetMonth` et `SetDay` changent une partie. Les six comparaisons existent.

{{extrait:System/NKTime/dates_et_heures#comparer_dates}}

### NkTime, l'heure du jour

{{extrait:System/NKTime/dates_et_heures#heure}}

Une valeur trop grande est reportée sur l'unité du dessus. Une addition qui passe minuit repart de zéro. `ToString()` écrit `HH:MM:SS.mmm.nnnnnn`.

{{extrait:System/NKTime/dates_et_heures#normaliser}}

> [!attention] Soustraire sous zéro donne une heure négative
> Une addition qui dépasse minuit revient à zéro. Une soustraction qui passe sous minuit ne revient pas à la veille : le résultat est négatif (il s'écrit `-1:00:00.000.000000`). Si tu veux l'heure de la veille, ajoute 24 heures avant de soustraire.

### NkTimeSpan, l'écart

Le constructeur prend les jours, les heures, les minutes, les secondes, puis en option les millisecondes et les nanosecondes. `GetDays()`, `GetHours()`... rendent **chaque partie** de l'écart, pas le total : 49 heures font 2 jours et 1 heure. `ToSeconds()` rend le total en secondes.

{{extrait:System/NKTime/dates_et_heures#ecart}}

Les fabriques `FromDays`, `FromHours`, `FromMinutes`, `FromSeconds`, `FromMilliseconds` et `FromNanoseconds` prennent un entier `int64` : écris-le avec `LL`. `ToString()` écrit l'écart sous la forme `5j 00:00:00`, avec un `-` devant s'il est négatif.

{{extrait:System/NKTime/dates_et_heures#fabriques}}

On calcule avec `+`, `-`, `*` et `/` par un nombre à virgule, et on compare. `Add`, `Subtract`, `Multiply` et `Divide` font la même chose en modifiant l'écart.

{{extrait:System/NKTime/dates_et_heures#calcul_ecart}}

{{exemple:System/NKTime/dates_et_heures}}

## Les fuseaux horaires et l'horloge du calendrier

Un [[NkTimeZone]] sait passer de l'heure UTC à l'heure d'un endroit. `GetLocal()` donne le fuseau de la machine, `GetUtc()` donne UTC, `FromName(NkString(...))` crée un fuseau à écart fixe.

{{extrait:System/NKTime/fuseaux_et_horloge_murale#fuseaux}}

`ToLocal` passe de UTC à l'heure du fuseau, `ToUtc` fait le chemin inverse. Il faut aussi une date, parce que l'écart d'un fuseau peut changer au fil de l'année (heure d'été). `GetUtcOffset(date)` donne l'écart pour une date, `IsDaylightSavingTime(date)` dit si la date est en heure d'été. `GetKind()` rend `NK_Kind_Local`, `NK_Kind_UTC` ou `NK_Kind_Fixed_Offset`.

{{extrait:System/NKTime/fuseaux_et_horloge_murale#convertir}}

{{extrait:System/NKTime/fuseaux_et_horloge_murale#ete}}

> [!attention] Problème connu : les noms de la base IANA ne sont pas reconnus
> La description de `FromName` parle de « nom IANA », mais seuls `UTC`, `GMT`, `Z` et les écarts écrits `UTC+5:30` ou `UTC-8` sont compris. Un nom comme `Europe/Paris` ne donne pas d'erreur : tu reçois le fuseau de la machine, avec un écart de zéro. Écris l'écart en toutes lettres.

{{extrait:System/NKTime/fuseaux_et_horloge_murale#nom_inconnu}}

### NkSystemClock

[[NkSystemClock]] lit l'horloge du calendrier. `UnixSeconds()` et `UnixMilliseconds()` comptent depuis le 1er janvier 1970, UTC. `UtcNow()` et `LocalNow()` rendent un [[NkSystemDateTime]], dont les champs `year`, `month`, `day`, `hour`, `minute`, `second` et `millisecond` sont déjà séparés. Regarde toujours `valid` : s'il vaut `false`, la lecture a échoué.

{{extrait:System/NKTime/fuseaux_et_horloge_murale#murale}}

`StampCompact(tampon, taille, utc)` écrit un texte `AAAAMMJJ_HHMMSS` dans ton tableau de caractères. Il rend `false` si le tableau est trop petit, et dans ce cas le tableau reçoit un texte vide. Pratique pour nommer un fichier.

{{extrait:System/NKTime/fuseaux_et_horloge_murale#horodatage}}

{{exemple:System/NKTime/fuseaux_et_horloge_murale}}

## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKTime](@/apprendre/nktime-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKTime](@/guides/exemples-nktime).
- La [référence de NKTime](@/reference/system/nktime) liste chaque type et chaque fonction, avec sa signature.
