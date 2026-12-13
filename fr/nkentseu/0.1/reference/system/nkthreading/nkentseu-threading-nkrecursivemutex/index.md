# nkentseu::threading::NkRecursiveMutex



`#include "NKThreading/NkMutex.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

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
