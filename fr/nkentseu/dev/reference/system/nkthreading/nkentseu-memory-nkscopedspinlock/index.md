# nkentseu::memory::NkScopedSpinLock



`#include "NKThreading/NkSpinLock.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKCore : les types et les outils de base
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKCore
- Les exemples de NKThreading

## Descriptions des méthodes

### NkScopedSpinLock

```cpp
explicit NkScopedSpinLock(NkSpinLock &lock) noexcept
```

Constructeur : verrouille immédiatement le spin-lock fourni.

### ~NkScopedSpinLock

```cpp
~NkScopedSpinLock() noexcept
```

Destructeur : déverrouille le spin-lock si encore détenu.

### NkScopedSpinLock

```cpp
NkScopedSpinLock(NkScopedSpinLock &&other) noexcept
```

Constructeur de déplacement : transfère la propriété du lock.

### operator=

```cpp
NkScopedSpinLock &operator=(NkScopedSpinLock &&other) noexcept
```

Opérateur d'affectation par déplacement.

### NkScopedSpinLock

```cpp
NkScopedSpinLock(const NkScopedSpinLock &) = delete
```

Copie interdite : un lock ne peut pas être dupliqué.

### operator=

```cpp
NkScopedSpinLock &operator=(const NkScopedSpinLock &) = delete
```

Affectation par copie interdite.

### Unlock

```cpp
void Unlock() noexcept
```

Libère manuellement le spin-lock avant la destruction du guard.

### GetLock

```cpp
[[nodiscard]] NkSpinLock *GetLock() noexcept
```

Accède au spin-lock protégé par ce guard.

### GetLock

```cpp
[[nodiscard]] const NkSpinLock *GetLock() const noexcept
```

Accède au spin-lock protégé (version const).
