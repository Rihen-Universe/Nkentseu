# nkentseu::memory::NkAllocatorBase

Classe de base pour tous les allocateurs NKMemory

`#include "NKMemory/NkAllocator.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : nkentseu::memory::NkAllocator

## Membres

### NkAllocatorBase

```cpp
explicit NkAllocatorBase(const nk_char *name = "NkAllocatorBase") noexcept
```

Constructeur avec nom optionnel pour le debugging

### ~NkAllocatorBase

```cpp
virtual ~NkAllocatorBase() = default
```

Destructeur virtuel pour suppression polymorphe sûre

### NkAllocatorBase

```cpp
NkAllocatorBase(const NkAllocatorBase &) = delete
```



### operator=

```cpp
NkAllocatorBase &operator=(const NkAllocatorBase &) = delete
```



### NkAllocatorBase

```cpp
NkAllocatorBase(NkAllocatorBase &&) = delete
```



### operator=

```cpp
NkAllocatorBase &operator=(NkAllocatorBase &&) = delete
```



### GetName

```cpp
[[nodiscard]] const nk_char *GetName() const noexcept
```

Retourne le nom de l'allocateur pour logging/debug
