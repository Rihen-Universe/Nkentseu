# nkentseu::NkSpinLock

Spinlock avec backoff exponentiel pour réduire la contention

`#include "NKCore/NkAtomic.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkSpinLock

```cpp
NkSpinLock()
```

Constructeur (flag initialisé à false = déverrouillé)

### Lock

```cpp
void Lock()
```

Acquisition bloquante avec backoff exponentiel

### TryLock

```cpp
nk_bool TryLock()
```

Tentative d'acquisition non-bloquante

### Unlock

```cpp
void Unlock()
```

Libération du verrou
