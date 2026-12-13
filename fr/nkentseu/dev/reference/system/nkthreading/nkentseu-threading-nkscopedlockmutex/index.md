# nkentseu::threading::NkScopedLockMutex



`#include "NKThreading/NkMutex.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkScopedLockMutex

```cpp
explicit NkScopedLockMutex(NkMutex &mutex) noexcept
```

Constructeur : verrouille immédiatement le mutex fourni.

### ~NkScopedLockMutex

```cpp
~NkScopedLockMutex() noexcept
```

Destructeur : déverrouille le mutex si encore détenu.

### NkScopedLockMutex

```cpp
NkScopedLockMutex(NkScopedLockMutex &&other) noexcept
```

Constructeur de déplacement : transfère la propriété du lock.

### operator=

```cpp
NkScopedLockMutex &operator=(NkScopedLockMutex &&other) noexcept
```

Opérateur d'affectation par déplacement.

### NkScopedLockMutex

```cpp
NkScopedLockMutex(const NkScopedLockMutex &) = delete
```

Copie interdite : un lock ne peut pas être dupliqué.

### operator=

```cpp
NkScopedLockMutex &operator=(const NkScopedLockMutex &) = delete
```

Affectation par copie interdite.

### Unlock

```cpp
void Unlock() noexcept
```

Libère manuellement le mutex avant la destruction du guard.

### GetMutex

```cpp
[[nodiscard]] NkMutex *GetMutex() noexcept
```

Accède au mutex protégé par ce guard.

### GetMutex

```cpp
[[nodiscard]] const NkMutex *GetMutex() const noexcept
```

Accède au mutex protégé (version const).
