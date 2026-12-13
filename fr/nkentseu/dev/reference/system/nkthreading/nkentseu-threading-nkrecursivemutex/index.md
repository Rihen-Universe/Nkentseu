# nkentseu::threading::NkRecursiveMutex



`#include "NKThreading/NkMutex.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkRecursiveMutex

```cpp
NkRecursiveMutex() noexcept
```

Constructeur : initialise le mutex réentrant natif.

### ~NkRecursiveMutex

```cpp
~NkRecursiveMutex() noexcept
```

Destructeur : libère les ressources système.

### NkRecursiveMutex

```cpp
NkRecursiveMutex(const NkRecursiveMutex &) = delete
```

Mutex réentrant non-copiable.

### operator=

```cpp
NkRecursiveMutex &operator=(const NkRecursiveMutex &) = delete
```

Mutex réentrant non-affectable.

### NkRecursiveMutex

```cpp
NkRecursiveMutex(NkRecursiveMutex &&) = delete
```

Mutex réentrant non-déplaçable.

### operator=

```cpp
NkRecursiveMutex &operator=(NkRecursiveMutex &&) = delete
```

Mutex réentrant non-affectable par déplacement.

### Lock

```cpp
void Lock() noexcept
```

Verrouille le mutex réentrant (bloquant).

### TryLock

```cpp
[[nodiscard]] nk_bool TryLock() noexcept
```

Tente de verrouiller sans blocage.

### Unlock

```cpp
void Unlock() noexcept
```

Déverrouille le mutex (décrémente le compteur de récursivité).
