# nkentseu::NkSpinLock

Spinlock avec backoff exponentiel pour réduire la contention

`#include "NKCore/NkAtomic.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKCore : les types et les outils de base
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKCore
- Les exemples de NKThreading

## Descriptions des méthodes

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
