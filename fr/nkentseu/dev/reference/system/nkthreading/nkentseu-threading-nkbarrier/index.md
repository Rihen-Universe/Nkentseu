# nkentseu::threading::NkBarrier



`#include "NKThreading/Synchronization/NkBarrier.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkBarrier

```cpp
explicit NkBarrier(nk_uint32 numThreads) noexcept
```

Constructeur : initialise la barrière pour N threads.

### NkBarrier

```cpp
NkBarrier(const NkBarrier &) = delete
```

Constructeur de copie supprimé : barrière non-copiable.

### operator=

```cpp
NkBarrier &operator=(const NkBarrier &) = delete
```

Opérateur d'affectation supprimé : barrière non-affectable.

### Wait

```cpp
[[nodiscard]] nk_bool Wait() noexcept
```

Attend que tous les threads atteignent la barrière.

### Reset

```cpp
void Reset() noexcept
```

Réinitialise la barrière pour une nouvelle itération.
