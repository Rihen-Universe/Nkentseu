# nkentseu::memory::NkGcRoot

Wrapper pour références externes vers objets managés (racines du GC)

`#include "NKMemory/NkGc.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkGcRoot

```cpp
explicit NkGcRoot(NkGcObject **slot = nullptr) noexcept
```

Constructeur avec slot optionnel

### Bind

```cpp
void Bind(NkGcObject **slot) noexcept
```

Met à jour le pointeur protégé par cette racine

### Slot

```cpp
[[nodiscard]] NkGcObject **Slot() const noexcept
```

Retourne l'adresse du pointeur protégé
