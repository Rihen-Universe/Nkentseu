# NKMemory.h

`#include "NKMemory/NKMemory.h"`

## Types

- [nkentseu::memory::NkMemoryStats](../nkentseu-memory-nkmemorystats/index.md)
- [nkentseu::memory::NkGcProfile](../nkentseu-memory-nkgcprofile/index.md)
- [nkentseu::memory::NkMemorySystem](../nkentseu-memory-nkmemorysystem/index.md)

## Fonctions

### NkGeneralGc

```cpp
inline NkGarbageCollector &NkGeneralGc() noexcept
```

Accès rapide au garbage collector par défaut

## Macros

### NK_MEMORY_SYSTEM

```cpp
#define NK_MEMORY_SYSTEM
```

Accès court au singleton NkMemorySystem

### NK_GC_GENERAL

```cpp
#define NK_GC_GENERAL
```

Accès court au garbage collector par défaut

### NK_MEM_ALLOC

```cpp
#define NK_MEM_ALLOC(bytes)
```

Alloue de la mémoire brute avec tracking automatique

### NK_MEM_FREE

```cpp
#define NK_MEM_FREE(ptr)
```

Libère de la mémoire allouée via NK_MEM_ALLOC

### NK_MEM_NEW

```cpp
#define NK_MEM_NEW(T, ...)
```

Alloue et construit un objet de type T avec tracking

### NK_MEM_DELETE

```cpp
#define NK_MEM_DELETE(ptr)
```

Détruit et libère un objet créé via NK_MEM_NEW

### NK_MEM_NEW_ARRAY

```cpp
#define NK_MEM_NEW_ARRAY(T, count)
```

Alloue et construit un tableau d'objets de type T

### NK_MEM_DELETE_ARRAY

```cpp
#define NK_MEM_DELETE_ARRAY(ptr)
```

Détruit et libère un tableau créé via NK_MEM_NEW_ARRAY

