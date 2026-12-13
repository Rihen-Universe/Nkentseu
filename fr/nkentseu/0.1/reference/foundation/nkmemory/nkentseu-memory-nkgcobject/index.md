# nkentseu::memory::NkGcObject

Classe de base pour tous les objets gérés par le garbage collector

`#include "NKMemory/NkGc.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkGcDestroyFn

```cpp
using NkGcDestroyFn = void (*)(NkGcObject *object, NkAllocator *allocator) noexcept
```

Signature de fonction pour destruction personnalisée d'objet

### NkGcObject

```cpp
NkGcObject() noexcept
```

Constructeur par défaut : initialise les métadonnées GC

### ~NkGcObject

```cpp
virtual ~NkGcObject() = default
```

Destructeur virtuel : requis pour destruction polymorphe sûre

### Trace

```cpp
virtual void Trace(NkGcTracer &tracer)
```

Déclare les références sortantes vers d'autres objets managés

### IsMarked

```cpp
[[nodiscard]] nk_bool IsMarked() const noexcept
```

Teste si l'objet a été marqué pendant la dernière collecte
