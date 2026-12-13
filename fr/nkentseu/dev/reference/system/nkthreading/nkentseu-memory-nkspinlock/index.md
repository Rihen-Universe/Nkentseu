# nkentseu::memory::NkSpinLock



`#include "NKThreading/NkSpinLock.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKCore : les types et les outils de base
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKCore
- Les exemples de NKThreading

## Descriptions des méthodes

### NkSpinLock

```cpp
NkSpinLock() noexcept
```

Constructeur par défaut : initialise le lock à l'état déverrouillé.

### ~NkSpinLock

```cpp
~NkSpinLock() = default
```

Destructeur : libération des ressources (aucune pour spin-lock).

### NkSpinLock

```cpp
NkSpinLock(const NkSpinLock &) = delete
```

Constructeur de copie supprimé : spin-lock non-copiable.

### operator=

```cpp
NkSpinLock &operator=(const NkSpinLock &) = delete
```

Opérateur d'affectation supprimé : spin-lock non-affectable.

### NkSpinLock

```cpp
NkSpinLock(NkSpinLock &&) = delete
```

Constructeur de déplacement supprimé : non-déplaçable.

### operator=

```cpp
NkSpinLock &operator=(NkSpinLock &&) = delete
```

Opérateur de déplacement supprimé : non-déplaçable.

### Lock

```cpp
void Lock() noexcept
```

Verrouille le spin-lock (attente active si nécessaire).

### TryLock

```cpp
[[nodiscard]] nk_bool TryLock() noexcept
```

Tente de verrouiller sans attente active.

### Unlock

```cpp
void Unlock() noexcept
```

Déverrouille le spin-lock.

### IsLocked

```cpp
[[nodiscard]] nk_bool IsLocked() const noexcept
```

Vérifie l'état courant du verrou (non-bloquant).
