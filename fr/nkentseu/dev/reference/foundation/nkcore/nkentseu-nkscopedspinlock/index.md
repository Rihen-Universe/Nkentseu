# nkentseu::NkScopedSpinLock

Scope guard pour gestion RAII de NkSpinLock

`#include "NKCore/NkAtomic.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKCore : les types et les outils de base
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKCore
- Les exemples de NKThreading

## Descriptions des méthodes

### NkScopedSpinLock

```cpp
explicit NkScopedSpinLock(NkSpinLock &lock)
```

Constructeur : acquiert le lock immédiatement

### ~NkScopedSpinLock

```cpp
~NkScopedSpinLock()
```

Destructeur : libère automatiquement le lock

### NkScopedSpinLock

```cpp
NkScopedSpinLock(const NkScopedSpinLock &) = delete
```



### operator=

```cpp
NkScopedSpinLock &operator=(const NkScopedSpinLock &) = delete
```


