# nkentseu::memory::NkGcProfile

Profil d'un garbage collector managé par le système

`#include "NKMemory/NKMemory.h"`


## Descriptions des propriétés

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



## Descriptions des méthodes

### NkGcProfile

```cpp
constexpr NkGcProfile() noexcept
```

Constructeur par défaut : zero-initialisation
