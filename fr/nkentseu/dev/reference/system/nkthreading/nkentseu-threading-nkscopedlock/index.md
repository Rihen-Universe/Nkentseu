# nkentseu::threading::NkScopedLock



`#include "NKThreading/NkScopedLock.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkScopedLock

```cpp
explicit NkScopedLock(TMutex &mutex) noexcept
```

Constructeur : verrouille immédiatement le mutex fourni.

### ~NkScopedLock

```cpp
~NkScopedLock() noexcept
```

Destructeur : déverrouille le mutex si encore détenu.

### NkScopedLock

```cpp
NkScopedLock(const NkScopedLock &) = delete
```

Constructeur de copie supprimé : lock non-copiable.

### operator=

```cpp
NkScopedLock &operator=(const NkScopedLock &) = delete
```

Opérateur d'affectation supprimé : lock non-affectable.
