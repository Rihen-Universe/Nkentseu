# NKTime: measure time, say a duration, read the date

Measure how much time passes, say a duration without mixing units, drive a game loop, read the date and the time, and go from one time zone to another.


## What it is for

NKTime answers four simple questions.

- **How long did this work take?** [[NkChrono]] measures, and [[NkElapsedTime]] gives the result in four units.
- **Which duration do you mean?** [[NkDuration]] keeps a duration in whole nanoseconds. Use it to ask for a wait or to calculate without rounding errors.
- **How do you drive a game?** [[NkClock]] gives the time of each frame, the pause and the slow motion.
- **What is the date, what is the time?** [[NkDate]], [[NkTime]], [[NkTimeSpan]], [[NkTimeZone]] and [[NkSystemClock]] take care of the calendar.

There are two kinds of clocks, and you must not mix them.

- The **measuring** clock (`NkChrono`, `NkClock`) never goes backwards. Use it to measure a duration.
- The **calendar** clock (`NkSystemClock`, `NkDate::GetCurrent`) gives the date and time of the machine. A time change or a synchronization can make it go backwards. Use it to date an event, never to measure a duration.

## When to use it

- You want to know how long a function takes: [[NkChrono]].
- You want to wait for a moment: `NkChrono::Sleep(...)`.
- You write a game loop: [[NkClock]].
- You want to name a file with the date: [[NkSystemClock]] and `StampCompact`.
- You want to calculate with days and hours: [[NkTimeSpan]].

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKTime"])
```

In a C++ file, include what you need:

```cpp fragment
#include "NKTime/NkChrono.h"        // NkChrono
#include "NKTime/NkElapsedTime.h"   // NkElapsedTime
#include "NKTime/NkDuration.h"      // NkDuration
#include "NKTime/NkClock.h"         // NkClock
#include "NKTime/NkDate.h"          // NkDate
#include "NKTime/NkTimes.h"         // NkTime (the time of day)
#include "NKTime/NkTimeSpan.h"      // NkTimeSpan
#include "NKTime/NkTimeZone.h"      // NkTimeZone
#include "NKTime/NkSystemClock.h"   // NkSystemClock

using namespace nkentseu;   // all the names of NKTime live in nkentseu
```

> [!attention] NkTime is the time of day, and NkClock::NkTime is something else
> The name `NkTime` means two types. In `NkTimes.h`, [[NkTime]] is a time of day (hour, minute, second). In `NkClock.h`, `NkClock::NkTime` is the state of one game frame. Always write `NkClock::NkTime` in full for the second one.

## Measure with NkChrono

An [[NkChrono]] starts when you build it. `Elapsed()` gives the time that has passed and does not touch the stopwatch. The result is an [[NkElapsedTime]].

```cpp
// Le chronomètre démarre quand tu le construis.
NkChrono chrono;
NkChrono::Sleep(static_cast<int64>(30));   // on attend 30 millisecondes

// Elapsed() lit le temps écoulé sans remettre le chrono à zéro.
NkElapsedTime ecoule = chrono.Elapsed();
NkPrintln("au moins 30 ms : {}", ecoule.ToMilliseconds() >= 30.0);
NkPrintln("moins d'une seconde : {}", ecoule.ToSeconds() < 1.0);
```


`Reset()` gives the elapsed time, then sets the stopwatch back to zero. Use it to measure intervals that follow each other.

```cpp
// Reset() rend le temps écoulé, puis repart de zéro. Pratique pour mesurer des intervalles qui se suivent.
NkElapsedTime premier = chrono.Reset();
NkElapsedTime second = chrono.Elapsed();
NkPrintln("le premier intervalle est plus long : {}", premier > second);
```


An [[NkElapsedTime]] keeps the duration in nanoseconds, microseconds, milliseconds and seconds, in the fields `nanoseconds`, `microseconds`, `milliseconds` and `seconds`. You read the field you like, or you call `ToNanoseconds()`, `ToMicroseconds()`, `ToMilliseconds()`, `ToSeconds()`. To create one: `FromNanoseconds`, `FromMicroseconds`, `FromMilliseconds`, `FromSeconds`.

```cpp
// NkElapsedTime garde la même durée dans quatre unités. Tu lis celle qui t'arrange.
NkElapsedTime une = NkElapsedTime::FromMilliseconds(1500.0);
NkPrintln("{} ns", static_cast<int64>(une.nanoseconds));
NkPrintln("{} us", static_cast<int64>(une.microseconds));
NkPrintln("{} ms", une.milliseconds);
NkPrintln("{} s", une.seconds);
NkPrintln("texte : {}", une.ToString().CStr());
```


It works like a number: `+`, `-`, `*` and `/` by a floating point number, and the six comparisons.

```cpp
// On additionne, on soustrait, on multiplie, on compare.
NkElapsedTime a = NkElapsedTime::FromSeconds(2.0);
NkElapsedTime b = NkElapsedTime::FromMilliseconds(500.0);
NkPrintln("a + b = {} s", (a + b).ToSeconds());
NkPrintln("a - b = {} s", (a - b).ToSeconds());
NkPrintln("a * 3 = {} s", (a * 3.0).ToSeconds());
NkPrintln("a / 4 = {} ms", (a / 4.0).ToMilliseconds());
NkPrintln("a > b : {}", a > b);
```


`NkChrono::Now()` gives an absolute instant that never goes backwards. Its value alone means nothing: you compare it with another one. `GetFrequency()` gives the frequency of the clock in Hz.

```cpp
// Now() donne un instant absolu, qui ne recule jamais. Sa valeur seule ne veut rien dire : on la compare à une autre.
NkElapsedTime debut = NkChrono::Now();
NkElapsedTime fin = NkChrono::Now();
NkPrintln("l'horloge ne recule pas : {}", fin >= debut);
NkPrintln("la fréquence est positive : {}", NkChrono::GetFrequency() > 0);
```


### Waiting

`NkChrono::Sleep` puts the current thread to sleep. You can give milliseconds (whole or with a decimal point), or an [[NkDuration]]. `SleepMilliseconds`, `SleepMicroseconds` and `SleepNanoseconds` say the unit in their name. `YieldThread()` gives control back to the system without waiting.

> [!attention] A short sleep lasts longer on Windows
> Without a setting, a sleep lasts at least about 15.5 milliseconds on Windows, even if you ask for 1. For a finer sleep, put it between `NkChrono::BeginPreciseTiming()` and `NkChrono::EndPreciseTiming()`. `IsPreciseTimingActive()` tells whether your process asked for this fine timer. It uses a little more energy: do not leave it on without a reason. On the other systems, these functions exist and do nothing.

> [!attention] A whole number alone is ambiguous
> `NkChrono::Sleep(30)` does not compile: `30` fits the whole number version and the decimal version. Write `Sleep(static_cast<int64>(30))`, `Sleep(30.0)` or `SleepMilliseconds(30)`.

```cpp
// On peut dormir en millisecondes, en microsecondes ou en nanosecondes, ou donner une NkDuration.
// Sans BeginPreciseTiming(), un sommeil sous Windows dure au moins environ 15 ms.
NkChrono::BeginPreciseTiming();
NkChrono precis;
NkChrono::SleepMilliseconds(5);
NkChrono::EndPreciseTiming();
NkPrintln("5 ms de sommeil précis : {}", precis.Elapsed().ToMilliseconds() >= 5.0);
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKTime) : mesurer le temps avec NkChrono, lire le résultat avec NkElapsedTime.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à chronometre.attendu.
// Les durées mesurées changent à chaque essai : l'exemple n'affiche que des comparaisons qui restent vraies.

#include "NKTime/NkChrono.h"
#include "NKTime/NkElapsedTime.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Le chronomètre démarre quand tu le construis.
	NkChrono chrono;
	NkChrono::Sleep(static_cast<int64>(30));   // on attend 30 millisecondes

	// Elapsed() lit le temps écoulé sans remettre le chrono à zéro.
	NkElapsedTime ecoule = chrono.Elapsed();
	NkPrintln("au moins 30 ms : {}", ecoule.ToMilliseconds() >= 30.0);
	NkPrintln("moins d'une seconde : {}", ecoule.ToSeconds() < 1.0);

	// Reset() rend le temps écoulé, puis repart de zéro. Pratique pour mesurer des intervalles qui se suivent.
	NkElapsedTime premier = chrono.Reset();
	NkElapsedTime second = chrono.Elapsed();
	NkPrintln("le premier intervalle est plus long : {}", premier > second);

	// NkElapsedTime garde la même durée dans quatre unités. Tu lis celle qui t'arrange.
	NkElapsedTime une = NkElapsedTime::FromMilliseconds(1500.0);
	NkPrintln("{} ns", static_cast<int64>(une.nanoseconds));
	NkPrintln("{} us", static_cast<int64>(une.microseconds));
	NkPrintln("{} ms", une.milliseconds);
	NkPrintln("{} s", une.seconds);
	NkPrintln("texte : {}", une.ToString().CStr());

	// On additionne, on soustrait, on multiplie, on compare.
	NkElapsedTime a = NkElapsedTime::FromSeconds(2.0);
	NkElapsedTime b = NkElapsedTime::FromMilliseconds(500.0);
	NkPrintln("a + b = {} s", (a + b).ToSeconds());
	NkPrintln("a - b = {} s", (a - b).ToSeconds());
	NkPrintln("a * 3 = {} s", (a * 3.0).ToSeconds());
	NkPrintln("a / 4 = {} ms", (a / 4.0).ToMilliseconds());
	NkPrintln("a > b : {}", a > b);

	// Now() donne un instant absolu, qui ne recule jamais. Sa valeur seule ne veut rien dire : on la compare à une autre.
	NkElapsedTime debut = NkChrono::Now();
	NkElapsedTime fin = NkChrono::Now();
	NkPrintln("l'horloge ne recule pas : {}", fin >= debut);
	NkPrintln("la fréquence est positive : {}", NkChrono::GetFrequency() > 0);

	// On peut dormir en millisecondes, en microsecondes ou en nanosecondes, ou donner une NkDuration.
	// Sans BeginPreciseTiming(), un sommeil sous Windows dure au moins environ 15 ms.
	NkChrono::BeginPreciseTiming();
	NkChrono precis;
	NkChrono::SleepMilliseconds(5);
	NkChrono::EndPreciseTiming();
	NkPrintln("5 ms de sommeil précis : {}", precis.Elapsed().ToMilliseconds() >= 5.0);
	return 0;
}
```

Sortie :

```text
au moins 30 ms : true
moins d'une seconde : true
le premier intervalle est plus long : true
1500000000 ns
1500000 us
1500 ms
1.5 s
texte : 1.500 s
a + b = 2.5 s
a - b = 1.5 s
a * 3 = 6 s
a / 4 = 500 ms
a > b : true
l'horloge ne recule pas : true
la fréquence est positive : true
5 ms de sommeil précis : true
```


## Say a duration with NkDuration

An [[NkDuration]] counts in whole nanoseconds, so its calculations are exact. Each unit has its factory: `FromNanoseconds`, `FromMicroseconds`, `FromMilliseconds`, `FromSeconds`, `FromMinutes`, `FromHours`, `FromDays`. `Zero()`, `Max()` and `Min()` give the special values.

> [!attention] Write whole numbers with LL
> Each factory exists in a whole number version (`int64`) and in a decimal version. A plain `FromMinutes(90)` fits both and does not compile. Write `FromMinutes(90LL)`, or `FromMinutes(90.0)`. The same rule applies to `NkClock::Sleep` and `NkChrono::Sleep`.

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


To read a duration back: `ToNanoseconds()`, `ToMicroseconds()`, `ToMilliseconds()`, `ToSeconds()`, `ToMinutes()`, `ToHours()`, `ToDays()` give a whole number (the decimal part is cut). With an `F` at the end (`ToHoursF()`...), you get a decimal number.

```cpp
// ToXxx() rend un entier (il coupe), ToXxxF() rend un nombre à virgule.
NkDuration duree = NkDuration::FromMinutes(90LL) + NkDuration::FromSeconds(30LL);
NkPrintln("millisecondes : {}", duree.ToMilliseconds());
NkPrintln("heures entières : {}", duree.ToHours());
NkPrintln("heures avec virgule : {}", duree.ToHoursF());
NkPrintln("nanosecondes : {}", duree.ToNanoseconds());
```


`ToString()` picks the most readable unit and keeps two decimals (three for seconds): `1.51h` for an hour and a half, and a little more. `ToStringPrecise()` always writes the nanoseconds.

```cpp
// ToString() choisit l'unité la plus lisible. ToStringPrecise() donne toujours les nanosecondes.
NkPrintln("{}", NkDuration::FromMilliseconds(250LL).ToString().CStr());
NkPrintln("{}", NkDuration::FromSeconds(3LL).ToString().CStr());
NkPrintln("{}", NkDuration::FromHours(5LL).ToString().CStr());
NkPrintln("{}", NkDuration::FromDays(2LL).ToString().CStr());
NkPrintln("{}", NkDuration::FromMilliseconds(250LL).ToStringPrecise().CStr());
```


You calculate with `+`, `-`, `*` and `/` by a number, `+=`, `-=`, `*=`, `/=`, and the minus sign. Dividing a duration by a duration gives a decimal number: how many times one fits in the other.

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


A duration can be negative. `IsNegative()`, `IsZero()` and `IsPositive()` describe it, `Abs()` gives its absolute value.

```cpp
// Une durée peut être négative.
NkDuration retard = quart - heure;
NkPrintln("négative : {}", retard.IsNegative());
NkPrintln("valeur : {}", retard.ToString().CStr());
NkPrintln("valeur absolue : {}", retard.Abs().ToString().CStr());
NkPrintln("nulle : {}, positive : {}", rien.IsZero(), heure.IsPositive());
```


```cpp
// Les six comparaisons existent.
NkPrintln("quart < heure : {}", quart < heure);
NkPrintln("quart == 15 minutes : {}", quart == NkDuration::FromSeconds(900LL));
NkPrintln("la plus grande valeur possible : {}", NkDuration::Max().ToString().CStr());
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKTime) : dire une durée avec NkDuration (calcul exact en nanosecondes entières).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à durees.attendu.

#include "NKTime/NkDuration.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Chaque unité a sa fabrique. Avec un entier, écris le nombre avec LL (int64) : un simple 90 est ambigu
	// entre la version entière et la version à virgule.
	NkDuration minutes = NkDuration::FromMinutes(90LL);
	NkDuration secondes = NkDuration::FromSeconds(1.5);   // un nombre à virgule est accepté
	NkDuration rien = NkDuration::Zero();
	NkPrintln("90 minutes : {}", minutes.ToString().CStr());
	NkPrintln("1,5 seconde : {}", secondes.ToString().CStr());
	NkPrintln("zéro : {}", rien.ToString().CStr());

	// ToXxx() rend un entier (il coupe), ToXxxF() rend un nombre à virgule.
	NkDuration duree = NkDuration::FromMinutes(90LL) + NkDuration::FromSeconds(30LL);
	NkPrintln("millisecondes : {}", duree.ToMilliseconds());
	NkPrintln("heures entières : {}", duree.ToHours());
	NkPrintln("heures avec virgule : {}", duree.ToHoursF());
	NkPrintln("nanosecondes : {}", duree.ToNanoseconds());

	// ToString() choisit l'unité la plus lisible. ToStringPrecise() donne toujours les nanosecondes.
	NkPrintln("{}", NkDuration::FromMilliseconds(250LL).ToString().CStr());
	NkPrintln("{}", NkDuration::FromSeconds(3LL).ToString().CStr());
	NkPrintln("{}", NkDuration::FromHours(5LL).ToString().CStr());
	NkPrintln("{}", NkDuration::FromDays(2LL).ToString().CStr());
	NkPrintln("{}", NkDuration::FromMilliseconds(250LL).ToStringPrecise().CStr());

	// On additionne, on soustrait, on multiplie par un nombre, on divise par un nombre.
	NkDuration heure = NkDuration::FromHours(1LL);
	NkDuration quart = NkDuration::FromMinutes(15LL);
	NkPrintln("heure + quart = {}", (heure + quart).ToString().CStr());
	NkPrintln("heure - quart = {}", (heure - quart).ToString().CStr());
	NkPrintln("quart * 3 = {}", (quart * 3.0).ToString().CStr());
	NkPrintln("heure / 4 = {}", (heure / 4.0).ToString().CStr());
	// Diviser une durée par une durée donne un nombre : combien de fois l'une tient dans l'autre.
	NkPrintln("heure / quart = {}", heure / quart);

	// Une durée peut être négative.
	NkDuration retard = quart - heure;
	NkPrintln("négative : {}", retard.IsNegative());
	NkPrintln("valeur : {}", retard.ToString().CStr());
	NkPrintln("valeur absolue : {}", retard.Abs().ToString().CStr());
	NkPrintln("nulle : {}, positive : {}", rien.IsZero(), heure.IsPositive());

	// Les six comparaisons existent.
	NkPrintln("quart < heure : {}", quart < heure);
	NkPrintln("quart == 15 minutes : {}", quart == NkDuration::FromSeconds(900LL));
	NkPrintln("la plus grande valeur possible : {}", NkDuration::Max().ToString().CStr());
	return 0;
}
```

Sortie :

```text
90 minutes : 1.50h
1,5 seconde : 1.500s
zéro : 0s
millisecondes : 5430000
heures entières : 1
heures avec virgule : 1.50833
nanosecondes : 5430000000000
250.000ms
3.000s
5.00h
2.00d
250000000 ns
heure + quart = 1.25h
heure - quart = 45.00min
quart * 3 = 45.00min
heure / 4 = 15.00min
heure / quart = 4
négative : true
valeur : -45.00min
valeur absolue : 45.00min
nulle : true, positive : true
quart < heure : true
quart == 15 minutes : true
la plus grande valeur possible : 106751.99d
```


## Drive a game with NkClock

A game loop needs to know how long the last frame took. [[NkClock]] does it for you. You call `Tick()` once per frame. It returns a reference to the state of the frame, of type `NkClock::NkTime`.

| Field | What it holds |
|---|---|
| `delta` | the duration of the previous frame, in seconds |
| `total` | the time since the creation or `Reset()`, in seconds |
| `frameCount` | the number of frames since the creation or `Reset()` |
| `fps` | the frames per second, estimated over several frames |
| `fixedDelta` | the fixed step, for physics |
| `timeScale` | the speed of time (1 is normal) |

`Scaled()` gives `delta * timeScale`, and `FixedScaled()` gives `fixedDelta * timeScale`. The reference returned by `Tick()` is valid only until the next `Tick()` or `Reset()`: copy what you need.

```cpp
// Une frame : tu appelles Tick() une fois au début. Elle rend l'état de la frame.
NkClock horloge;
NkChrono::Sleep(static_cast<int64>(20));
const NkClock::NkTime& frame = horloge.Tick();
NkPrintln("numéro de la frame : {}", frame.frameCount);
NkPrintln("durée de la frame positive : {}", frame.delta > 0.0f);
NkPrintln("temps total positif : {}", frame.total > 0.0f);
```


`SetTimeScale` sets the speed of time: 0.5 slows down by half, 2.0 doubles. `SetFixedDelta` sets the fixed step.

```cpp
// SetTimeScale change la vitesse du temps du jeu : 0.5 est le ralenti, 2.0 l'accéléré.
// Scaled() est la durée de la frame multipliée par cette vitesse.
horloge.SetFixedDelta(0.02f);
horloge.SetTimeScale(0.5f);
const NkClock::NkTime& ralenti = horloge.Tick();
NkPrintln("vitesse : {}", ralenti.timeScale);
NkPrintln("pas fixe : {}", ralenti.fixedDelta);
NkPrintln("pas fixe avec la vitesse : {}", ralenti.FixedScaled());
NkPrintln("durée avec la vitesse = durée * vitesse : {}", ralenti.Scaled() == ralenti.delta * 0.5f);
```


`Pause()` stops time: `delta` and `fps` are zero, and the frames are still counted. `Resume()` starts again, `IsPaused()` tells the state.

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


`Reset()` sets everything back to zero.

```cpp
// Reset() remet le compteur de frames et le temps total à zéro.
horloge.Reset();
NkPrintln("frames après Reset : {}", horloge.GetTime().frameCount);
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKTime) : NkClock, l'horloge d'une boucle de jeu (delta, pause, vitesse).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à horloge_de_jeu.attendu.
// Les durées mesurées changent à chaque essai : l'exemple n'affiche que des valeurs fixes ou des comparaisons.

#include "NKTime/NkClock.h"
#include "NKTime/NkChrono.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Une frame : tu appelles Tick() une fois au début. Elle rend l'état de la frame.
	NkClock horloge;
	NkChrono::Sleep(static_cast<int64>(20));
	const NkClock::NkTime& frame = horloge.Tick();
	NkPrintln("numéro de la frame : {}", frame.frameCount);
	NkPrintln("durée de la frame positive : {}", frame.delta > 0.0f);
	NkPrintln("temps total positif : {}", frame.total > 0.0f);

	// SetTimeScale change la vitesse du temps du jeu : 0.5 est le ralenti, 2.0 l'accéléré.
	// Scaled() est la durée de la frame multipliée par cette vitesse.
	horloge.SetFixedDelta(0.02f);
	horloge.SetTimeScale(0.5f);
	const NkClock::NkTime& ralenti = horloge.Tick();
	NkPrintln("vitesse : {}", ralenti.timeScale);
	NkPrintln("pas fixe : {}", ralenti.fixedDelta);
	NkPrintln("pas fixe avec la vitesse : {}", ralenti.FixedScaled());
	NkPrintln("durée avec la vitesse = durée * vitesse : {}", ralenti.Scaled() == ralenti.delta * 0.5f);

	// En pause, le delta et les images par seconde valent zéro, mais les frames se comptent toujours.
	horloge.Pause();
	NkPrintln("en pause : {}", horloge.IsPaused());
	const NkClock::NkTime& figee = horloge.Tick();
	NkPrintln("delta : {}", figee.delta);
	NkPrintln("images par seconde : {}", figee.fps);
	NkPrintln("numéro de la frame : {}", figee.frameCount);
	horloge.Resume();
	NkPrintln("en pause : {}", horloge.IsPaused());

	// Reset() remet le compteur de frames et le temps total à zéro.
	horloge.Reset();
	NkPrintln("frames après Reset : {}", horloge.GetTime().frameCount);
	return 0;
}
```

Sortie :

```text
numéro de la frame : 1
durée de la frame positive : true
temps total positif : true
vitesse : 0.5
pas fixe : 0.02
pas fixe avec la vitesse : 0.01
durée avec la vitesse = durée * vitesse : true
en pause : true
delta : 0
images par seconde : 0
numéro de la frame : 3
en pause : false
frames après Reset : 0
```


## Dates, times and spans

Three types work together.

- [[NkDate]] is a day of the Gregorian calendar: year, month, day. The year goes from 1601 to 30827.
- [[NkTime]] is a time of day: hour, minute, second, millisecond, and a part of the millisecond in nanoseconds.
- [[NkTimeSpan]] is a signed span of time: days, hours, minutes, seconds.

`NkDate::GetCurrent()` and `NkTime::GetCurrent()` read the local date and time of the machine. The constructor of `NkDate` with no argument does the same.

### NkDate

```cpp
// Une NkDate est une date du calendrier grégorien : année, mois, jour. Elle doit être valide.
NkDate jour(2024, 2, 29);
NkPrintln("date : {}", jour.ToString().CStr());
NkPrintln("année {}, mois {}, jour {}", jour.GetYear(), jour.GetMonth(), jour.GetDay());
NkPrintln("nom du mois : {}", jour.GetMonthName().CStr());
```


> [!attention] Give a date that exists
> `NkDate(2025, 2, 30)` makes no sense. The code checks the date with an assertion, but assertions are off in Release: you get no message, only a wrong date. Check with `DaysInMonth` before you build.

Two static functions need no date: `NkDate::DaysInMonth(year, month)` and `NkDate::IsLeapYear(year)`.

```cpp
// Deux fonctions statiques répondent sans créer de date.
NkPrintln("jours de février 2024 : {}", NkDate::DaysInMonth(2024, 2));
NkPrintln("jours de février 2025 : {}", NkDate::DaysInMonth(2025, 2));
NkPrintln("2000 est bissextile : {}", NkDate::IsLeapYear(2000));
NkPrintln("1900 est bissextile : {}", NkDate::IsLeapYear(1900));
```


`GetMonthName()` gives the name of the month **in French**, with its accent ("Février"). `ToString()` writes the date as `YYYY-MM-DD`. `SetYear`, `SetMonth` and `SetDay` change one part. The six comparisons exist.

```cpp
// Les dates se comparent.
NkDate avant(2026, 1, 15);
NkDate apres(2026, 3, 1);
NkPrintln("avant < apres : {}", avant < apres);
NkPrintln("avant == apres : {}", avant == apres);
```


### NkTime, the time of day

```cpp
// Une NkTime est une heure du jour : heure, minute, seconde, milliseconde.
NkTime midi(12, 30, 15, 250);
NkPrintln("heure : {}", midi.ToString().CStr());
NkPrintln("{} h {} min {} s {} ms", midi.GetHour(), midi.GetMinute(), midi.GetSecond(), midi.GetMillisecond());
```


A value that is too big is carried to the unit above. An addition that passes midnight starts again from zero. `ToString()` writes `HH:MM:SS.mmm.nnnnnn`.

```cpp
// Une valeur trop grande est reportée sur l'unité du dessus : 75 minutes font 1 h 15.
NkTime reporte(10, 75, 0);
NkPrintln("10 h 75 min : {}", reporte.ToString().CStr());
// Une addition qui dépasse minuit repart de zéro.
NkTime tard(23, 0, 0);
NkTime lendemain = tard + NkTime(2, 0, 0);
NkPrintln("23 h + 2 h : {}", lendemain.ToString().CStr());
```


> [!attention] Subtracting below zero gives a negative time
> An addition that goes past midnight comes back to zero. A subtraction that goes below midnight does not come back to the day before: the result is negative (it is written `-1:00:00.000.000000`). If you want the time of the day before, add 24 hours before you subtract.

### NkTimeSpan, the span

The constructor takes the days, the hours, the minutes, the seconds, then optionally the milliseconds and the nanoseconds. `GetDays()`, `GetHours()`... give **each part** of the span, not the total: 49 hours make 2 days and 1 hour. `ToSeconds()` gives the total in seconds.

```cpp
// Un NkTimeSpan est un écart de temps signé, avec jours, heures, minutes, secondes.
NkTimeSpan trajet(1, 2, 30, 0);   // 1 jour, 2 heures, 30 minutes, 0 seconde
NkPrintln("écart : {}", trajet.ToString().CStr());
NkPrintln("{} j {} h {} min", trajet.GetDays(), trajet.GetHours(), trajet.GetMinutes());
NkPrintln("total en secondes : {}", trajet.ToSeconds());
```


The factories `FromDays`, `FromHours`, `FromMinutes`, `FromSeconds`, `FromMilliseconds` and `FromNanoseconds` take an `int64` whole number: write it with `LL`. `ToString()` writes the span as `5j 00:00:00` (the letter `j` is the French word for day), with a `-` in front if it is negative.

```cpp
// Les fabriques prennent un seul nombre entier. Écris-le avec LL (int64).
NkTimeSpan deux_jours = NkTimeSpan::FromDays(2LL);
NkTimeSpan quarante_neuf = NkTimeSpan::FromHours(49LL);
NkPrintln("2 jours : {}", deux_jours.ToString().CStr());
NkPrintln("49 heures : {}", quarante_neuf.ToString().CStr());
NkPrintln("49 heures, partie heures : {} (le reste après 2 jours)", quarante_neuf.GetHours());
NkPrintln("-90 minutes : {}", NkTimeSpan::FromMinutes(-90LL).ToString().CStr());
```


You calculate with `+`, `-`, `*` and `/` by a decimal number, and you compare. `Add`, `Subtract`, `Multiply` and `Divide` do the same and change the span.

```cpp
// Les opérateurs + et / rendent un nouvel écart. Add, Subtract, Multiply et Divide modifient l'écart lui-même.
NkTimeSpan somme = deux_jours + NkTimeSpan::FromHours(3LL);
NkTimeSpan moitie = deux_jours / 2.0;
NkPrintln("2 jours + 3 heures : {}", somme.ToString().CStr());
NkPrintln("2 jours / 2 : {}", moitie.ToString().CStr());
NkPrintln("2 jours < 49 heures : {}", deux_jours < quarante_neuf);
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKTime) : le calendrier avec NkDate (jour), NkTime (heure du jour) et NkTimeSpan (écart).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à dates_et_heures.attendu.
// Aucune date du jour n'est affichée : la sortie doit rester la même demain.

#include "NKTime/NkDate.h"
#include "NKTime/NkTimes.h"
#include "NKTime/NkTimeSpan.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Une NkDate est une date du calendrier grégorien : année, mois, jour. Elle doit être valide.
	NkDate jour(2024, 2, 29);
	NkPrintln("date : {}", jour.ToString().CStr());
	NkPrintln("année {}, mois {}, jour {}", jour.GetYear(), jour.GetMonth(), jour.GetDay());
	NkPrintln("nom du mois : {}", jour.GetMonthName().CStr());

	// Deux fonctions statiques répondent sans créer de date.
	NkPrintln("jours de février 2024 : {}", NkDate::DaysInMonth(2024, 2));
	NkPrintln("jours de février 2025 : {}", NkDate::DaysInMonth(2025, 2));
	NkPrintln("2000 est bissextile : {}", NkDate::IsLeapYear(2000));
	NkPrintln("1900 est bissextile : {}", NkDate::IsLeapYear(1900));

	// Les dates se comparent.
	NkDate avant(2026, 1, 15);
	NkDate apres(2026, 3, 1);
	NkPrintln("avant < apres : {}", avant < apres);
	NkPrintln("avant == apres : {}", avant == apres);

	// Une NkTime est une heure du jour : heure, minute, seconde, milliseconde.
	NkTime midi(12, 30, 15, 250);
	NkPrintln("heure : {}", midi.ToString().CStr());
	NkPrintln("{} h {} min {} s {} ms", midi.GetHour(), midi.GetMinute(), midi.GetSecond(), midi.GetMillisecond());

	// Une valeur trop grande est reportée sur l'unité du dessus : 75 minutes font 1 h 15.
	NkTime reporte(10, 75, 0);
	NkPrintln("10 h 75 min : {}", reporte.ToString().CStr());
	// Une addition qui dépasse minuit repart de zéro.
	NkTime tard(23, 0, 0);
	NkTime lendemain = tard + NkTime(2, 0, 0);
	NkPrintln("23 h + 2 h : {}", lendemain.ToString().CStr());

	// Un NkTimeSpan est un écart de temps signé, avec jours, heures, minutes, secondes.
	NkTimeSpan trajet(1, 2, 30, 0);   // 1 jour, 2 heures, 30 minutes, 0 seconde
	NkPrintln("écart : {}", trajet.ToString().CStr());
	NkPrintln("{} j {} h {} min", trajet.GetDays(), trajet.GetHours(), trajet.GetMinutes());
	NkPrintln("total en secondes : {}", trajet.ToSeconds());

	// Les fabriques prennent un seul nombre entier. Écris-le avec LL (int64).
	NkTimeSpan deux_jours = NkTimeSpan::FromDays(2LL);
	NkTimeSpan quarante_neuf = NkTimeSpan::FromHours(49LL);
	NkPrintln("2 jours : {}", deux_jours.ToString().CStr());
	NkPrintln("49 heures : {}", quarante_neuf.ToString().CStr());
	NkPrintln("49 heures, partie heures : {} (le reste après 2 jours)", quarante_neuf.GetHours());
	NkPrintln("-90 minutes : {}", NkTimeSpan::FromMinutes(-90LL).ToString().CStr());

	// Les opérateurs + et / rendent un nouvel écart. Add, Subtract, Multiply et Divide modifient l'écart lui-même.
	NkTimeSpan somme = deux_jours + NkTimeSpan::FromHours(3LL);
	NkTimeSpan moitie = deux_jours / 2.0;
	NkPrintln("2 jours + 3 heures : {}", somme.ToString().CStr());
	NkPrintln("2 jours / 2 : {}", moitie.ToString().CStr());
	NkPrintln("2 jours < 49 heures : {}", deux_jours < quarante_neuf);
	return 0;
}
```

Sortie :

```text
date : 2024-02-29
année 2024, mois 2, jour 29
nom du mois : Février
jours de février 2024 : 29
jours de février 2025 : 28
2000 est bissextile : true
1900 est bissextile : false
avant < apres : true
avant == apres : false
heure : 12:30:15.250.000000
12 h 30 min 15 s 250 ms
10 h 75 min : 10:15:00.000.000000
23 h + 2 h : 01:00:00.000.000000
écart : 1j 02:30:00
1 j 2 h 30 min
total en secondes : 95400
2 jours : 2j 00:00:00
49 heures : 2j 01:00:00
49 heures, partie heures : 1 (le reste après 2 jours)
-90 minutes : -01:30:00
2 jours + 3 heures : 2j 03:00:00
2 jours / 2 : 1j 00:00:00
2 jours < 49 heures : true
```


## Time zones and the calendar clock

An [[NkTimeZone]] knows how to go from UTC time to the time of a place. `GetLocal()` gives the time zone of the machine, `GetUtc()` gives UTC, `FromName(NkString(...))` creates a fixed offset time zone.

```cpp
// Trois façons d'obtenir un fuseau : le fuseau de la machine, UTC, ou un écart fixe écrit en texte.
NkTimeZone local = NkTimeZone::GetLocal();
NkTimeZone utc = NkTimeZone::GetUtc();
NkTimeZone inde = NkTimeZone::FromName(NkString("UTC+5:30"));
NkPrintln("UTC : {}", utc.GetName().CStr());
NkPrintln("fuseau fixe : {}, écart {} secondes", inde.GetName().CStr(), inde.GetFixedOffsetSeconds());
NkPrintln("la machine a un fuseau : {}", local.GetName().Length() > 0);
```


`ToLocal` goes from UTC to the time of the time zone, `ToUtc` does the way back. You must also give a date, because the offset of a time zone can change during the year (summer time). `GetUtcOffset(date)` gives the offset for a date, `IsDaylightSavingTime(date)` tells whether the date is in summer time. `GetKind()` returns `NK_LOCAL`, `NK_UTC` or `NK_FIXED_OFFSET`.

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


```cpp
// Un fuseau fixe ne change pas avec l'heure d'été. UTC non plus.
NkPrintln("UTC a l'heure d'été en juillet : {}", utc.IsDaylightSavingTime(NkDate(2026, 7, 1)));
NkPrintln("fuseau fixe a l'heure d'été en juillet : {}", inde.IsDaylightSavingTime(NkDate(2026, 7, 1)));
```


> [!attention] Known problem: the names of the IANA database are not recognized
> The description of `FromName` speaks of an "IANA name", but only `UTC`, `GMT`, `Z` and the offsets written `UTC+5:30` or `UTC-8` are understood. A name like `Europe/Paris` gives no error: you receive the time zone of the machine, with an offset of zero. Write the offset in full.

```cpp
// FromName ne connaît que UTC, GMT, Z et les écarts de la forme UTC+h ou UTC+h:mm.
// Un nom comme Europe/Paris n'est pas reconnu : tu obtiens le fuseau de la machine.
NkTimeZone inconnu = NkTimeZone::FromName(NkString("Europe/Paris"));
NkPrintln("même genre que le fuseau de la machine : {}", inconnu.GetKind() == local.GetKind());
```


### NkSystemClock

[[NkSystemClock]] reads the calendar clock. `UnixSeconds()` and `UnixMilliseconds()` count from January 1st, 1970, UTC. `UtcNow()` and `LocalNow()` return an [[NkSystemDateTime]], whose fields `year`, `month`, `day`, `hour`, `minute`, `second` and `millisecond` are already separate. Always look at `valid`: if it is `false`, the reading failed.

```cpp
// NkSystemClock donne l'heure du calendrier. Elle sert à dater, jamais à mesurer une durée (elle peut reculer).
NkSystemDateTime maintenant = NkSystemClock::UtcNow();
NkPrintln("lecture réussie : {}", maintenant.valid);
NkPrintln("année plausible : {}", maintenant.year >= 2026);
NkPrintln("mois entre 1 et 12 : {}", maintenant.month >= 1 && maintenant.month <= 12);
NkPrintln("secondes Unix positives : {}", NkSystemClock::UnixSeconds() > 0);
```


`StampCompact(buffer, size, utc)` writes a text `YYYYMMDD_HHMMSS` into your array of characters. It returns `false` if the array is too small, and in that case the array receives an empty text. Handy to name a file.

```cpp
// StampCompact écrit un texte AAAAMMJJ_HHMMSS, pratique pour nommer un fichier.
char nom[32];
bool ok = NkSystemClock::StampCompact(nom, sizeof(nom), true);
NkString texte(nom);
NkPrintln("écrit : {}", ok);
NkPrintln("longueur : {}", texte.Length());
NkPrintln("séparateur à la position 8 : {}", nom[8] == '_');
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKTime) : les fuseaux horaires (NkTimeZone) et l'horloge du calendrier (NkSystemClock).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fuseaux_et_horloge_murale.attendu.
// L'heure du jour change : l'exemple n'affiche que des formes et des comparaisons qui restent vraies.

#include "NKTime/NkTimeZone.h"
#include "NKTime/NkSystemClock.h"
#include "NKTime/NkDate.h"
#include "NKTime/NkTimes.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Trois façons d'obtenir un fuseau : le fuseau de la machine, UTC, ou un écart fixe écrit en texte.
	NkTimeZone local = NkTimeZone::GetLocal();
	NkTimeZone utc = NkTimeZone::GetUtc();
	NkTimeZone inde = NkTimeZone::FromName(NkString("UTC+5:30"));
	NkPrintln("UTC : {}", utc.GetName().CStr());
	NkPrintln("fuseau fixe : {}, écart {} secondes", inde.GetName().CStr(), inde.GetFixedOffsetSeconds());
	NkPrintln("la machine a un fuseau : {}", local.GetName().Length() > 0);

	// ToLocal passe de UTC à l'heure du fuseau. ToUtc fait le chemin inverse. Il faut aussi donner une date.
	NkDate jour(2026, 1, 1);
	NkTime en_utc(10, 0, 0);
	NkTime chez_eux = inde.ToLocal(en_utc, jour);
	NkTime retour = inde.ToUtc(chez_eux, jour);
	NkPrintln("10 h UTC devient : {}", chez_eux.ToString().CStr());
	NkPrintln("et revient à : {}", retour.ToString().CStr());
	NkPrintln("écart à cette date : {}", inde.GetUtcOffset(jour).ToString().CStr());

	// Un fuseau fixe ne change pas avec l'heure d'été. UTC non plus.
	NkPrintln("UTC a l'heure d'été en juillet : {}", utc.IsDaylightSavingTime(NkDate(2026, 7, 1)));
	NkPrintln("fuseau fixe a l'heure d'été en juillet : {}", inde.IsDaylightSavingTime(NkDate(2026, 7, 1)));

	// FromName ne connaît que UTC, GMT, Z et les écarts de la forme UTC+h ou UTC+h:mm.
	// Un nom comme Europe/Paris n'est pas reconnu : tu obtiens le fuseau de la machine.
	NkTimeZone inconnu = NkTimeZone::FromName(NkString("Europe/Paris"));
	NkPrintln("même genre que le fuseau de la machine : {}", inconnu.GetKind() == local.GetKind());

	// NkSystemClock donne l'heure du calendrier. Elle sert à dater, jamais à mesurer une durée (elle peut reculer).
	NkSystemDateTime maintenant = NkSystemClock::UtcNow();
	NkPrintln("lecture réussie : {}", maintenant.valid);
	NkPrintln("année plausible : {}", maintenant.year >= 2026);
	NkPrintln("mois entre 1 et 12 : {}", maintenant.month >= 1 && maintenant.month <= 12);
	NkPrintln("secondes Unix positives : {}", NkSystemClock::UnixSeconds() > 0);

	// StampCompact écrit un texte AAAAMMJJ_HHMMSS, pratique pour nommer un fichier.
	char nom[32];
	bool ok = NkSystemClock::StampCompact(nom, sizeof(nom), true);
	NkString texte(nom);
	NkPrintln("écrit : {}", ok);
	NkPrintln("longueur : {}", texte.Length());
	NkPrintln("séparateur à la position 8 : {}", nom[8] == '_');
	return 0;
}
```

Sortie :

```text
UTC : UTC
fuseau fixe : UTC+5:30, écart 19800 secondes
la machine a un fuseau : true
10 h UTC devient : 15:30:00.000.000000
et revient à : 10:00:00.000.000000
écart à cette date : 05:30:00
UTC a l'heure d'été en juillet : false
fuseau fixe a l'heure d'été en juillet : false
même genre que le fuseau de la machine : true
lecture réussie : true
année plausible : true
mois entre 1 et 12 : true
secondes Unix positives : true
écrit : true
longueur : 15
séparateur à la position 8 : true
```


## Going further

- The tutorial [Your first program with NKTime](@/apprendre/nktime-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKTime examples](@/guides/exemples-nktime).
- The [NKTime reference](@/reference/system/nktime) lists every type and every function, with its signature.
