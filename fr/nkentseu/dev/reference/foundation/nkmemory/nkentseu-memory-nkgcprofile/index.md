# nkentseu::memory::NkGcProfile

Profil d'un garbage collector managé par le système

`#include "NKMemory/NKMemory.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### Id

```cpp
nk_uint64 Id
```



### Name

```cpp
nk_char Name[64]
```



### ObjectCount

```cpp
nk_size ObjectCount
```



### Allocator

```cpp
NkAllocator *Allocator
```



### IsDefault

```cpp
nk_bool IsDefault
```



### NkGcProfile

```cpp
constexpr NkGcProfile() noexcept
```

Constructeur par défaut : zero-initialisation
