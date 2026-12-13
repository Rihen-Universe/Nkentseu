# nkentseu::NkClock



`#include "NKTime/NkClock.h"`


## Tutoriels

- Ton premier programme avec NKTime
- NKTime : mesurer le temps, dire une durée, lire la date
- Les exemples de NKTime

## Descriptions des méthodes

### NkClock

```cpp
NkClock() noexcept
```

Constructeur par défaut : initialise les chronos et l'état.

### ~NkClock

```cpp
~NkClock() = default
```

Destructeur par défaut : rien à libérer (RAII simple).

### NkClock

```cpp
NkClock(const NkClock &) = delete
```



### operator=

```cpp
NkClock &operator=(const NkClock &) = delete
```



### Reset

```cpp
void Reset() noexcept
```

Remet à zéro les chronos et le compteur de frames.

### Tick

```cpp
const NkTime &Tick() noexcept
```

Avance d'une frame et retourne le snapshot mis à jour.

### GetTime

```cpp
NKTIME_NODISCARD const NkTime &GetTime() const noexcept
```

Obtient le snapshot temporel courant sans avancer la frame.

### SetTimeScale

```cpp
void SetTimeScale(float32 scale) noexcept
```

Définit le facteur de time scale (ralentissement/accélération).

### SetFixedDelta

```cpp
void SetFixedDelta(float32 seconds) noexcept
```

Définit le delta fixe pour la logique déterministe.

### Pause

```cpp
void Pause() noexcept
```

Met le clock en pause : delta et fps deviennent 0.

### Resume

```cpp
void Resume() noexcept
```

Reprend le clock après une pause.

### IsPaused

```cpp
NKTIME_NODISCARD bool IsPaused() const noexcept
```

Vérifie si le clock est actuellement en pause.

### Sleep

```cpp
static void Sleep(const NkDuration &d) noexcept
```

Endort le thread courant pour une durée spécifiée.

### Sleep

```cpp
static void Sleep(int64 ms) noexcept
```

Endort le thread courant pour un nombre de millisecondes.

### Sleep

```cpp
static void Sleep(float64 ms) noexcept
```

Endort le thread courant pour un nombre de millisecondes (flottant).

### SleepMilliseconds

```cpp
static void SleepMilliseconds(int64 ms) noexcept
```

Endort le thread courant pour un nombre de millisecondes (nom explicite).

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

Cède le temps CPU au scheduler (yield).

## Descriptions des types membres

### NkTime

```cpp
struct NkTime
```


