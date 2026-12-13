# nkentseu::threading::NkReadLock



`#include "NKThreading/Synchronization/NkReaderWriterLock.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkReadLock

```cpp
explicit NkReadLock(NkReaderWriterLock &lock) noexcept
```

Constructeur : acquiert immédiatement le read lock.

### ~NkReadLock

```cpp
~NkReadLock() noexcept
```

Destructeur : libère automatiquement le read lock.

### NkReadLock

```cpp
NkReadLock(const NkReadLock &) = delete
```

Constructeur de copie supprimé : lock non-copiable.

### operator=

```cpp
NkReadLock &operator=(const NkReadLock &) = delete
```

Opérateur d'affectation supprimé : lock non-affectable.
