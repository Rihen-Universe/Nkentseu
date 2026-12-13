# nkentseu::NkSystemClock



`#include "NKTime/NkSystemClock.h"`


## Tutoriels

- Ton premier programme avec NKTime
- NKTime : mesurer le temps, dire une durée, lire la date
- Les exemples de NKTime

## Descriptions des méthodes

### UnixSeconds

```cpp
static int64 UnixSeconds() noexcept
```

Secondes écoulées depuis le 1er janvier 1970, UTC. Pour horodater, comparer, ou semer un générateur.

### UnixMilliseconds

```cpp
static int64 UnixMilliseconds() noexcept
```

Millisecondes depuis la même époque, quand la seconde est trop grossière (séquences d'images, journaux).

### LocalNow

```cpp
static NkSystemDateTime LocalNow() noexcept
```

Heure LOCALE décomposée : celle qu'attend un utilisateur qui lit un nom de fichier.

### UtcNow

```cpp
static NkSystemDateTime UtcNow() noexcept
```

Heure UTC décomposée : celle qu'il faut dès que deux machines comparent leurs traces.

### StampCompact

```cpp
static bool StampCompact(char *out, usize outSize, bool utc = false) noexcept
```

Horodatage compact `AAAAMMJJ_HHMMSS`, écrit dans `out`. Rend false si le tampon est trop petit ou l'heure illisible ; dans ce cas `out` reçoit une chaîne vide plutôt qu'un contenu partiel : une date à moitié écrite est pire qu'aucune. `outSize` doit valoir au moins 16 octets.
