# nkentseu::NkChrono



`#include "NKTime/NkChrono.h"`


## Tutoriels

- Ton premier programme avec NKTime
- NKTime : mesurer le temps, dire une durée, lire la date
- Les exemples de NKTime

## Descriptions des méthodes

### NkChrono

```cpp
NkChrono() noexcept
```

Démarre le chronomètre immédiatement à la construction.

### ~NkChrono

```cpp
~NkChrono() = default
```

Destructeur par défaut : rien à libérer (RAII simple).

### NkChrono

```cpp
NkChrono(const NkChrono &) = default
```



### operator=

```cpp
NkChrono &operator=(const NkChrono &) = default
```



### Elapsed

```cpp
NKTIME_NODISCARD NkElapsedTime Elapsed() const noexcept
```

Temps écoulé depuis la dernière construction ou Reset().

### Reset

```cpp
NKTIME_NODISCARD NkElapsedTime Reset() noexcept
```

Lit le temps écoulé PUIS remet le chrono à zéro.

### Now

```cpp
NKTIME_NODISCARD static NkElapsedTime Now() noexcept
```

Temps absolu monotonique en nanosecondes.

### GetFrequency

```cpp
NKTIME_NODISCARD static int64 GetFrequency() noexcept
```

Fréquence de l'horloge sous-jacente en Hz.

### Sleep

```cpp
static void Sleep(const NkDuration &duration) noexcept
```

Endort le thread courant pour la durée spécifiée.

### Sleep

```cpp
static void Sleep(int64 milliseconds) noexcept
```

Endort le thread courant pour un nombre de millisecondes (entier).

### Sleep

```cpp
static void Sleep(float64 milliseconds) noexcept
```

Endort le thread courant pour un nombre de millisecondes (flottant).

### SleepMilliseconds

```cpp
static void SleepMilliseconds(int64 ms) noexcept
```

Endort le thread courant pour un nombre de millisecondes (nom explicite).

### BeginPreciseTiming

```cpp
static void BeginPreciseTiming() noexcept
```



### EndPreciseTiming

```cpp
static void EndPreciseTiming() noexcept
```



### IsPreciseTimingActive

```cpp
static bool IsPreciseTimingActive() noexcept
```

La minuterie fine est-elle demandée par CE processus ?

### SleepMicroseconds

```cpp
static void SleepMicroseconds(int64 us) noexcept
```

Endort le thread courant pour un nombre de microsecondes.

### SleepNanoseconds

```cpp
static void SleepNanoseconds(int64 ns) noexcept
```

Endort le thread courant pour un nombre de nanosecondes.

### YieldThread

```cpp
static void YieldThread() noexcept
```

Cède le quantum restant du thread au scheduler OS.
