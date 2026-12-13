# nkentseu::memory::NkGcTracer

Interface passée à Trace() pour déclarer les références sortantes

`#include "NKMemory/NkGc.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkGcTracer

```cpp
explicit NkGcTracer(NkGarbageCollector &gc) noexcept
```

Constructeur interne (ne pas appeler directement)

### Mark

```cpp
void Mark(NkGcObject *object) noexcept
```

Marque un objet comme atteint depuis les racines
