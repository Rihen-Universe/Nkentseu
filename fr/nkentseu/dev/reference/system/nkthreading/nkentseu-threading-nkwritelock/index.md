# nkentseu::threading::NkWriteLock



`#include "NKThreading/Synchronization/NkReaderWriterLock.h"`


## Tutoriels

- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkWriteLock

```cpp
explicit NkWriteLock(NkReaderWriterLock &lock) noexcept
```

Constructeur : acquiert immédiatement le write lock.

### ~NkWriteLock

```cpp
~NkWriteLock() noexcept
```

Destructeur : libère automatiquement le write lock.

### NkWriteLock

```cpp
NkWriteLock(const NkWriteLock &) = delete
```

Constructeur de copie supprimé : lock non-copiable.

### operator=

```cpp
NkWriteLock &operator=(const NkWriteLock &) = delete
```

Opérateur d'affectation supprimé : lock non-affectable.
