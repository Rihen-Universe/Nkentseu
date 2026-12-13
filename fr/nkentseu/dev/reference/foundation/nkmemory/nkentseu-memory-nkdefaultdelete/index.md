# nkentseu::memory::NkDefaultDelete

Deleter par défaut pour objets uniques (non-tableaux)

`#include "NKMemory/NkUniquePtr.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### allocator

```cpp
NkAllocator *allocator
```



### NkDefaultDelete

```cpp
explicit NkDefaultDelete(NkAllocator *alloc = nullptr) noexcept
```

Constructeur avec allocateur optionnel

### NkDefaultDelete

```cpp
template <typename U, typename = traits::NkEnableIf_t<traits::NkIsBaseOf_v<T, U> && !traits::NkIsSame_v<T, U>>> NkDefaultDelete(const NkDefaultDelete<U> &other) noexcept
```

Conversion NkDefaultDelete<U> -> NkDefaultDelete<T> (Derivee -> Base)

### operator()

```cpp
void operator()(T *ptr) const noexcept
```

Opérateur d'appel : détruit et libère le pointeur
