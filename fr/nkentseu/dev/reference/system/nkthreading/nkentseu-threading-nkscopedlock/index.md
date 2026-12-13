# nkentseu::threading::NkScopedLock



`#include "NKThreading/NkScopedLock.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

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
