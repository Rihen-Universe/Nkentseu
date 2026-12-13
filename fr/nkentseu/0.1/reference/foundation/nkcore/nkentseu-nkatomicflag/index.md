# nkentseu::NkAtomicFlag

Flag atomique pour synchronisation légère (spinlock minimal)

`#include "NKCore/NkAtomic.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkAtomicFlag

```cpp
NkAtomicFlag(nk_bool flag = false) NKENTSEU_NOEXCEPT
```

Constructeur avec valeur initiale optionnelle

### TestAndSet

```cpp
nk_bool TestAndSet(NkMemoryOrder order = NkMemoryOrder::NK_ACQREL) NKENTSEU_NOEXCEPT
```

Test-and-set atomique

### Clear

```cpp
void Clear(NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Clear atomique du flag

### IsSet

```cpp
nk_bool IsSet() const NKENTSEU_NOEXCEPT
```

Test de l'état courant du flag
