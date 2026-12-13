# nkentseu::threading::NkReaderWriterLock



`#include "NKThreading/Synchronization/NkReaderWriterLock.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkReaderWriterLock

```cpp
NkReaderWriterLock() noexcept
```

Constructeur par défaut : initialise les compteurs à zéro.

### NkReaderWriterLock

```cpp
NkReaderWriterLock(const NkReaderWriterLock &) = delete
```

Constructeur de copie supprimé : verrou non-copiable.

### operator=

```cpp
NkReaderWriterLock &operator=(const NkReaderWriterLock &) = delete
```

Opérateur d'affectation supprimé : verrou non-affectable.

### LockRead

```cpp
void LockRead() noexcept
```

Acquiert le verrou en mode lecture (partagé).

### TryLockRead

```cpp
[[nodiscard]] nk_bool TryLockRead() noexcept
```

Tente d'acquérir le verrou en lecture sans blocage.

### UnlockRead

```cpp
void UnlockRead() noexcept
```

Libère le verrou en mode lecture.

### LockWrite

```cpp
void LockWrite() noexcept
```

Acquiert le verrou en mode écriture (exclusif).

### TryLockWrite

```cpp
[[nodiscard]] nk_bool TryLockWrite() noexcept
```

Tente d'acquérir le verrou en écriture sans blocage.

### UnlockWrite

```cpp
void UnlockWrite() noexcept
```

Libère le verrou en mode écriture.
