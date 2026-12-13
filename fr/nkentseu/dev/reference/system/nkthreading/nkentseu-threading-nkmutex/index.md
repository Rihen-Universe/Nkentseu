# nkentseu::threading::NkMutex



`#include "NKThreading/NkMutex.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkMutex

```cpp
NkMutex() noexcept
```

Constructeur par défaut : initialise le mutex natif.

### ~NkMutex

```cpp
~NkMutex() noexcept
```

Destructeur : libère les ressources système associées.

### NkMutex

```cpp
NkMutex(const NkMutex &) = delete
```

Constructeur de copie supprimé : mutex non-copiable.

### operator=

```cpp
NkMutex &operator=(const NkMutex &) = delete
```

Opérateur d'affectation supprimé : mutex non-affectable.

### NkMutex

```cpp
NkMutex(NkMutex &&) = delete
```

Constructeur de déplacement supprimé : mutex non-déplaçable.

### operator=

```cpp
NkMutex &operator=(NkMutex &&) = delete
```

Opérateur de déplacement supprimé : mutex non-déplaçable.

### Lock

```cpp
void Lock() noexcept
```

Verrouille le mutex de manière bloquante.

### TryLock

```cpp
[[nodiscard]] nk_bool TryLock() noexcept
```

Tente de verrouiller le mutex sans blocage.

### Unlock

```cpp
void Unlock() noexcept
```

Déverrouille le mutex précédemment acquis.

### TryLockFor

```cpp
[[nodiscard]] nk_bool TryLockFor(nk_uint32 milliseconds) noexcept
```

Tente de verrouiller avec un timeout maximal.

### GetNativeHandle

```cpp
SRWLOCK &GetNativeHandle() noexcept
```

Accède au handle SRWLOCK natif Windows.

### Get

```cpp
SRWLOCK &Get()
```


