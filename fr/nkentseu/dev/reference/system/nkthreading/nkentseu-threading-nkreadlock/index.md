# nkentseu::threading::NkReadLock



`#include "NKThreading/Synchronization/NkReaderWriterLock.h"`


## Tutoriels

- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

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
