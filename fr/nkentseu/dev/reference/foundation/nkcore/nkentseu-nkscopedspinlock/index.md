# nkentseu::NkScopedSpinLock

Scope guard pour gestion RAII de NkSpinLock

`#include "NKCore/NkAtomic.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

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


