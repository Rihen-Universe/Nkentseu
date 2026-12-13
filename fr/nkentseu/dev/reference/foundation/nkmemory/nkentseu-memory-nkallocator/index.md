# nkentseu::memory::NkAllocator

Interface publique pour tous les allocateurs mémoire

`#include "NKMemory/NkAllocator.h"`

- Hérite de : NkAllocatorBase
- Hérité par : nkentseu::memory::NkNewAllocator, nkentseu::memory::NkMallocAllocator, nkentseu::memory::NkVirtualAllocator, nkentseu::memory::NkLinearAllocator, nkentseu::memory::NkArenaAllocator, nkentseu::memory::NkStackAllocator, nkentseu::memory::NkPoolAllocator, nkentseu::memory::NkFreeListAllocator, nkentseu::memory::NkBuddyAllocator, nkentseu::memory::NkContainerAllocator, nkentseu::memory::NkMultiLevelAllocator, nkentseu::memory::NkFixedPoolAllocator, nkentseu::memory::NkVariablePoolAllocator

## Tutoriels

- Ton premier programme avec NKMemory
- NKMemory : la mémoire, ses propriétaires et ses allocateurs
- Les exemples de NKMemory

## Descriptions des méthodes

### NkAllocator

```cpp
explicit NkAllocator(const nk_char *name = "NkAllocator") noexcept
```

Constructeur avec nom

### ~NkAllocator

```cpp
~NkAllocator() override = default
```

Destructeur virtuel

### NkAllocator

```cpp
NkAllocator(const NkAllocator &) = delete
```



### operator=

```cpp
NkAllocator &operator=(const NkAllocator &) = delete
```



### Allocate

```cpp
[[nodiscard]] virtual Pointer Allocate(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) = 0
```

Alloue un bloc mémoire de taille donnée avec alignement

### Deallocate

```cpp
virtual void Deallocate(Pointer ptr) = 0
```

Libère un bloc mémoire précédemment alloué

### Deallocate

```cpp
virtual void Deallocate(Pointer ptr, SizeType size)
```

Libère un bloc avec taille connue (pour sized delete)

### Reallocate

```cpp
[[nodiscard]] virtual Pointer Reallocate(Pointer ptr, SizeType oldSize, SizeType newSize, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```

Redimensionne un bloc mémoire existant

### Calloc

```cpp
[[nodiscard]] virtual Pointer Calloc(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```

Alloue et zero-initialise un bloc mémoire

### Reset

```cpp
virtual void Reset() noexcept
```

Réinitialise l'état de l'allocateur (libère tout sans deallocate individuel)

### Name

```cpp
[[nodiscard]] virtual const nk_char *Name() const noexcept
```

Alias vers GetName() pour cohérence d'API

### New

```cpp
template <typename T, typename... Args> [[nodiscard]] T *New(Args &&...args)
```

Constructeur placement-new avec allocation automatique

### Delete

```cpp
template <typename T> void Delete(T *ptr) noexcept
```

Destructeur + deallocation pour objet créé via New<T>

### NewArray

```cpp
template <typename T, typename... Args> [[nodiscard]] T *NewArray(SizeType count, Args &&...args)
```

Allocation + construction d'un tableau d'objets

### DeleteArray

```cpp
template <typename T> void DeleteArray(T *ptr) noexcept
```

Destruction + deallocation d'un tableau créé via NewArray<T>

### As

```cpp
template <typename T> [[nodiscard]] T *As(Pointer ptr) const noexcept
```

Cast type-safe d'un Pointer vers un type spécifique

## Descriptions des types membres

### Pointer

```cpp
using Pointer = void *
```



### SizeType

```cpp
using SizeType = nk_size
```



### AlignType

```cpp
using AlignType = nk_size
```


