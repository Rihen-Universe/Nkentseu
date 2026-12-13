# NKTime : mesurer le temps, dire une durée, lire la date

Mesurer combien de temps passe, dire une durée sans se tromper d'unité, cadencer une boucle de jeu, lire la date et l'heure, et passer d'un fuseau horaire à l'autre.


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
#include "NKTime/NkTimes.h"         // NkTime (l'heure du jour)
#include "NKTime/NkTimeSpan.h"      // NkTimeSpan
#include "NKTime/NkTimeZone.h"      // NkTimeZone
#include "NKTime/NkSystemClock.h"   // NkSystemClock

using namespace nkentseu;   // tous les noms de NKTime vivent dans nkentseu
```

> [!attention] NkTime est l'heure du jour, et NkClock::NkTime est autre chose
> Le nom `NkTime` désigne deux types. Dans `NkTimes.h`, [[NkTime]] est une heure du jour (heure, minute, seconde). Dans `NkClock.h`, `NkClock::NkTime` est l'état d'une image de jeu. Écris toujours `NkClock::NkTime` en entier pour le second.

## Mesurer avec NkChrono

Un [[NkChrono]] démarre quand tu le construis. `Elapsed()` rend le temps écoulé sans toucher au chrono. Le résultat est un [[NkElapsedTime]].

```cpp
// Le chronomètre démarre quand tu le construis.
NkChrono chrono;
NkChrono::Sleep(static_cast<int64>(30));   // on attend 30 millisecondes

// Elapsed() lit le temps écoulé sans remettre le chrono à zéro.
NkElapsedTime ecoule = chrono.Elapsed();
NkPrintln("au moins 30 ms : {}", ecoule.ToMilliseconds() >= 30.0);
NkPrintln("moins d'une seconde : {}", ecoule.ToSeconds() < 1.0);
```


`Reset()` rend le temps écoulé puis remet le chrono à zéro. Utilise-le pour mesurer des intervalles qui se suivent.

```cpp
// Reset() rend le temps écoulé, puis repart de zéro. Pratique pour mesurer des intervalles qui se suivent.
NkElapsedTime premier = chrono.Reset();
NkElapsedTime second = chrono.Elapsed();
NkPrintln("le premier intervalle est plus long : {}", premier > second);
```


Un [[NkElapsedTime]] garde la durée en nanosecondes, microsecondes, millisecondes et secondes, dans les champs `nanoseconds`, `microseconds`, `milliseconds` et `seconds`. Tu lis le champ qui t'arrange, ou tu appelles `ToNanoseconds()`, `ToMicroseconds()`, `ToMilliseconds()`, `ToSeconds()`. Pour en créer un : `FromNanoseconds`, `FromMicroseconds`, `FromMilliseconds`, `FromSeconds`.

```cpp
// NkElapsedTime garde la même durée dans quatre unités. Tu lis celle qui t'arrange.
NkElapsedTime une = NkElapsedTime::FromMilliseconds(1500.0);
NkPrintln("{} ns", static_cast<int64>(une.nanoseconds));
NkPrintln("{} us", static_cast<int64>(une.microseconds));
NkPrintln("{} ms", une.milliseconds);
NkPrintln("{} s", une.seconds);
NkPrintln("texte : {}", une.ToString().CStr());
```


Il se calcule comme un nombre : `+`, `-`, `*` et `/` par un nombre à virgule, et les six comparaisons.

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


`NkChrono::Now()` donne un instant absolu qui ne recule jamais. Sa valeur seule ne veut rien dire : on la compare à une autre. `GetFrequency()` donne la fréquence de l'horloge en Hz.

```cpp
// Now() donne un instant absolu, qui ne recule jamais. Sa valeur seule ne veut rien dire : on la compare à une autre.
NkElapsedTime debut = NkChrono::Now();
NkElapsedTime fin = NkChrono::Now();
NkPrintln("l'horloge ne recule pas : {}", fin >= debut);
NkPrintln("la fréquence est positive : {}", NkChrono::GetFrequency() > 0);
```


### Attendre

`NkChrono::Sleep` endort le fil courant. Tu peux donner des millisecondes (entières ou à virgule), ou une [[NkDuration]]. `SleepMilliseconds`, `SleepMicroseconds` et `SleepNanoseconds` disent l'unité dans leur nom. `YieldThread()` rend la main au système sans attendre.

> [!attention] Un sommeil court dure plus longtemps sous Windows
> Sans réglage, un sommeil dure au moins environ 15,5 millisecondes sous Windows, même si tu en demandes 1. Pour un sommeil plus fin, entoure-le de `NkChrono::BeginPreciseTiming()` et `NkChrono::EndPreciseTiming()`. `IsPreciseTimingActive()` dit si ton processus a demandé cette minuterie fine. Elle consomme un peu plus d'énergie : ne la laisse pas allumée sans raison. Sur les autres systèmes, ces fonctions existent et ne font rien.

> [!attention] Un entier seul est ambigu
> `NkChrono::Sleep(30)` ne compile pas : `30` convient à la version entière et à la version à virgule. Écris `Sleep(static_cast<int64>(30))`, `Sleep(30.0)` ou `SleepMilliseconds(30)`.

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


## Dire une durée avec NkDuration

Une [[NkDuration]] compte en nanosecondes entières, donc ses calculs sont exacts. Chaque unité a sa fabrique : `FromNanoseconds`, `FromMicroseconds`, `FromMilliseconds`, `FromSeconds`, `FromMinutes`, `FromHours`, `FromDays`. `Zero()`, `Max()` et `Min()` donnent les valeurs particulières.

> [!attention] Écris les entiers avec LL
> Chaque fabrique existe en version entière (`int64`) et en version à virgule. Un simple `FromMinutes(90)` convient aux deux et ne compile pas. Écris `FromMinutes(90LL)`, ou `FromMinutes(90.0)`. La même règle vaut pour `NkClock::Sleep` et `NkChrono::Sleep`.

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


Pour relire une durée : `ToNanoseconds()`, `ToMicroseconds()`, `ToMilliseconds()`, `ToSeconds()`, `ToMinutes()`, `ToHours()`, `ToDays()` rendent un entier (la partie décimale est coupée). Avec un `F` à la fin (`ToHoursF()`...), tu obtiens un nombre à virgule.

```cpp
// ToXxx() rend un entier (il coupe), ToXxxF() rend un nombre à virgule.
NkDuration duree = NkDuration::FromMinutes(90LL) + NkDuration::FromSeconds(30LL);
NkPrintln("millisecondes : {}", duree.ToMilliseconds());
NkPrintln("heures entières : {}", duree.ToHours());
NkPrintln("heures avec virgule : {}", duree.ToHoursF());
NkPrintln("nanosecondes : {}", duree.ToNanoseconds());
```


`ToString()` choisit l'unité la plus lisible et garde deux décimales (trois pour les secondes) : `1.51h` pour une heure et demie, un peu plus. `ToStringPrecise()` écrit toujours les nanosecondes.

```cpp
// ToString() choisit l'unité la plus lisible. ToStringPrecise() donne toujours les nanosecondes.
NkPrintln("{}", NkDuration::FromMilliseconds(250LL).ToString().CStr());
NkPrintln("{}", NkDuration::FromSeconds(3LL).ToString().CStr());
NkPrintln("{}", NkDuration::FromHours(5LL).ToString().CStr());
NkPrintln("{}", NkDuration::FromDays(2LL).ToString().CStr());
NkPrintln("{}", NkDuration::FromMilliseconds(250LL).ToStringPrecise().CStr());
```


On calcule avec `+`, `-`, `*` et `/` par un nombre, `+=`, `-=`, `*=`, `/=`, et le signe moins. Diviser une durée par une durée donne un nombre à virgule : combien de fois l'une tient dans l'autre.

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


Une durée peut être négative. `IsNegative()`, `IsZero()` et `IsPositive()` la décrivent, `Abs()` donne sa valeur absolue.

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

```cpp
// Une frame : tu appelles Tick() une fois au début. Elle rend l'état de la frame.
NkClock horloge;
NkChrono::Sleep(static_cast<int64>(20));
const NkClock::NkTime& frame = horloge.Tick();
NkPrintln("numéro de la frame : {}", frame.frameCount);
NkPrintln("durée de la frame positive : {}", frame.delta > 0.0f);
NkPrintln("temps total positif : {}", frame.total > 0.0f);
```


`SetTimeScale` règle la vitesse du temps : 0.5 ralentit de moitié, 2.0 double. `SetFixedDelta` règle le pas fixe.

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


`Pause()` arrête le temps : `delta` et `fps` valent zéro, et les images continuent de se compter. `Resume()` reprend, `IsPaused()` dit l'état.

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


`Reset()` remet tout à zéro.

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


## Les dates, les heures et les écarts

Trois types se complètent.

- [[NkDate]] est un jour du calendrier grégorien : année, mois, jour. L'année va de 1601 à 30827.
- [[NkTime]] est une heure du jour : heure, minute, seconde, milliseconde, et une partie de la milliseconde en nanosecondes.
- [[NkTimeSpan]] est un écart de temps signé : des jours, des heures, des minutes, des secondes.

`NkDate::GetCurrent()` et `NkTime::GetCurrent()` lisent la date et l'heure locales de la machine. Le constructeur sans argument de `NkDate` fait de même.

### NkDate

```cpp
// Une NkDate est une date du calendrier grégorien : année, mois, jour. Elle doit être valide.
NkDate jour(2024, 2, 29);
NkPrintln("date : {}", jour.ToString().CStr());
NkPrintln("année {}, mois {}, jour {}", jour.GetYear(), jour.GetMonth(), jour.GetDay());
NkPrintln("nom du mois : {}", jour.GetMonthName().CStr());
```


> [!attention] Donne une date qui existe
> `NkDate(2025, 2, 30)` n'a pas de sens. Le code vérifie la date par une assertion, mais les assertions sont coupées en Release : tu n'auras aucun message, juste une date fausse. Vérifie avec `DaysInMonth` avant de construire.

Deux fonctions statiques ne demandent aucune date : `NkDate::DaysInMonth(année, mois)` et `NkDate::IsLeapYear(année)`.

```cpp
// Deux fonctions statiques répondent sans créer de date.
NkPrintln("jours de février 2024 : {}", NkDate::DaysInMonth(2024, 2));
NkPrintln("jours de février 2025 : {}", NkDate::DaysInMonth(2025, 2));
NkPrintln("2000 est bissextile : {}", NkDate::IsLeapYear(2000));
NkPrintln("1900 est bissextile : {}", NkDate::IsLeapYear(1900));
```


`GetMonthName()` rend le nom du mois **en français**, avec son accent (« Février »). `ToString()` écrit la date au format `AAAA-MM-JJ`. `SetYear`, `SetMonth` et `SetDay` changent une partie. Les six comparaisons existent.

```cpp
// Les dates se comparent.
NkDate avant(2026, 1, 15);
NkDate apres(2026, 3, 1);
NkPrintln("avant < apres : {}", avant < apres);
NkPrintln("avant == apres : {}", avant == apres);
```


### NkTime, l'heure du jour

```cpp
// Une NkTime est une heure du jour : heure, minute, seconde, milliseconde.
NkTime midi(12, 30, 15, 250);
NkPrintln("heure : {}", midi.ToString().CStr());
NkPrintln("{} h {} min {} s {} ms", midi.GetHour(), midi.GetMinute(), midi.GetSecond(), midi.GetMillisecond());
```


Une valeur trop grande est reportée sur l'unité du dessus. Une addition qui passe minuit repart de zéro. `ToString()` écrit `HH:MM:SS.mmm.nnnnnn`.

```cpp
// Une valeur trop grande est reportée sur l'unité du dessus : 75 minutes font 1 h 15.
NkTime reporte(10, 75, 0);
NkPrintln("10 h 75 min : {}", reporte.ToString().CStr());
// Une addition qui dépasse minuit repart de zéro.
NkTime tard(23, 0, 0);
NkTime lendemain = tard + NkTime(2, 0, 0);
NkPrintln("23 h + 2 h : {}", lendemain.ToString().CStr());
```


> [!attention] Soustraire sous zéro donne une heure négative
> Une addition qui dépasse minuit revient à zéro. Une soustraction qui passe sous minuit ne revient pas à la veille : le résultat est négatif (il s'écrit `-1:00:00.000.000000`). Si tu veux l'heure de la veille, ajoute 24 heures avant de soustraire.

### NkTimeSpan, l'écart

Le constructeur prend les jours, les heures, les minutes, les secondes, puis en option les millisecondes et les nanosecondes. `GetDays()`, `GetHours()`... rendent **chaque partie** de l'écart, pas le total : 49 heures font 2 jours et 1 heure. `ToSeconds()` rend le total en secondes.

```cpp
// Un NkTimeSpan est un écart de temps signé, avec jours, heures, minutes, secondes.
NkTimeSpan trajet(1, 2, 30, 0);   // 1 jour, 2 heures, 30 minutes, 0 seconde
NkPrintln("écart : {}", trajet.ToString().CStr());
NkPrintln("{} j {} h {} min", trajet.GetDays(), trajet.GetHours(), trajet.GetMinutes());
NkPrintln("total en secondes : {}", trajet.ToSeconds());
```


Les fabriques `FromDays`, `FromHours`, `FromMinutes`, `FromSeconds`, `FromMilliseconds` et `FromNanoseconds` prennent un entier `int64` : écris-le avec `LL`. `ToString()` écrit l'écart sous la forme `5j 00:00:00`, avec un `-` devant s'il est négatif.

```cpp
// Les fabriques prennent un seul nombre entier. Écris-le avec LL (int64).
NkTimeSpan deux_jours = NkTimeSpan::FromDays(2LL);
NkTimeSpan quarante_neuf = NkTimeSpan::FromHours(49LL);
NkPrintln("2 jours : {}", deux_jours.ToString().CStr());
NkPrintln("49 heures : {}", quarante_neuf.ToString().CStr());
NkPrintln("49 heures, partie heures : {} (le reste après 2 jours)", quarante_neuf.GetHours());
NkPrintln("-90 minutes : {}", NkTimeSpan::FromMinutes(-90LL).ToString().CStr());
```


On calcule avec `+`, `-`, `*` et `/` par un nombre à virgule, et on compare. `Add`, `Subtract`, `Multiply` et `Divide` font la même chose en modifiant l'écart.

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


## Les fuseaux horaires et l'horloge du calendrier

Un [[NkTimeZone]] sait passer de l'heure UTC à l'heure d'un endroit. `GetLocal()` donne le fuseau de la machine, `GetUtc()` donne UTC, `FromName(NkString(...))` crée un fuseau à écart fixe.

```cpp
// Trois façons d'obtenir un fuseau : le fuseau de la machine, UTC, ou un écart fixe écrit en texte.
NkTimeZone local = NkTimeZone::GetLocal();
NkTimeZone utc = NkTimeZone::GetUtc();
NkTimeZone inde = NkTimeZone::FromName(NkString("UTC+5:30"));
NkPrintln("UTC : {}", utc.GetName().CStr());
NkPrintln("fuseau fixe : {}, écart {} secondes", inde.GetName().CStr(), inde.GetFixedOffsetSeconds());
NkPrintln("la machine a un fuseau : {}", local.GetName().Length() > 0);
```


`ToLocal` passe de UTC à l'heure du fuseau, `ToUtc` fait le chemin inverse. Il faut aussi une date, parce que l'écart d'un fuseau peut changer au fil de l'année (heure d'été). `GetUtcOffset(date)` donne l'écart pour une date, `IsDaylightSavingTime(date)` dit si la date est en heure d'été. `GetKind()` rend `NK_LOCAL`, `NK_UTC` ou `NK_FIXED_OFFSET`.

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


> [!attention] Problème connu : les noms de la base IANA ne sont pas reconnus
> La description de `FromName` parle de « nom IANA », mais seuls `UTC`, `GMT`, `Z` et les écarts écrits `UTC+5:30` ou `UTC-8` sont compris. Un nom comme `Europe/Paris` ne donne pas d'erreur : tu reçois le fuseau de la machine, avec un écart de zéro. Écris l'écart en toutes lettres.

```cpp
// FromName ne connaît que UTC, GMT, Z et les écarts de la forme UTC+h ou UTC+h:mm.
// Un nom comme Europe/Paris n'est pas reconnu : tu obtiens le fuseau de la machine.
NkTimeZone inconnu = NkTimeZone::FromName(NkString("Europe/Paris"));
NkPrintln("même genre que le fuseau de la machine : {}", inconnu.GetKind() == local.GetKind());
```


### NkSystemClock

[[NkSystemClock]] lit l'horloge du calendrier. `UnixSeconds()` et `UnixMilliseconds()` comptent depuis le 1er janvier 1970, UTC. `UtcNow()` et `LocalNow()` rendent un [[NkSystemDateTime]], dont les champs `year`, `month`, `day`, `hour`, `minute`, `second` et `millisecond` sont déjà séparés. Regarde toujours `valid` : s'il vaut `false`, la lecture a échoué.

```cpp
// NkSystemClock donne l'heure du calendrier. Elle sert à dater, jamais à mesurer une durée (elle peut reculer).
NkSystemDateTime maintenant = NkSystemClock::UtcNow();
NkPrintln("lecture réussie : {}", maintenant.valid);
NkPrintln("année plausible : {}", maintenant.year >= 2026);
NkPrintln("mois entre 1 et 12 : {}", maintenant.month >= 1 && maintenant.month <= 12);
NkPrintln("secondes Unix positives : {}", NkSystemClock::UnixSeconds() > 0);
```


`StampCompact(tampon, taille, utc)` écrit un texte `AAAAMMJJ_HHMMSS` dans ton tableau de caractères. Il rend `false` si le tableau est trop petit, et dans ce cas le tableau reçoit un texte vide. Pratique pour nommer un fichier.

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


## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKTime](@/apprendre/nktime-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKTime](@/guides/exemples-nktime).
- La [référence de NKTime](@/reference/system/nktime) liste chaque type et chaque fonction, avec sa signature.
