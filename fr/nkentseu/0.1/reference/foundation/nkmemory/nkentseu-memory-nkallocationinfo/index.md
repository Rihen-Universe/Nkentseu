# nkentseu::memory::NkAllocationInfo

Métadonnées d'une allocation pour le tracking

`#include "NKMemory/NkTracker.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### userPtr

```cpp
void *userPtr
```

Pointeur retourné à l'utilisateur (peut être aligné)

### basePtr

```cpp
void *basePtr
```

Pointeur brut retourné par l'allocateur (base réelle)

### size

```cpp
nk_size size
```

Taille de l'allocation en bytes

### count

```cpp
nk_size count
```

Nombre d'éléments (pour les allocations de type tableau)

### alignment

```cpp
nk_size alignment
```

Alignement requis pour cette allocation

### tag

```cpp
nk_uint8 tag
```

Tag mémoire pour catégorisation (NkMemoryTag casté en uint8)

### file

```cpp
const nk_char *file
```

Fichier source de l'appel d'allocation (non-possédé)

### line

```cpp
nk_int32 line
```

Numéro de ligne de l'appel d'allocation

### function

```cpp
const nk_char *function
```

Fonction contenant l'appel d'allocation (non-possédé)

### name

```cpp
const nk_char *name
```

Nom optionnel pour l'allocation (ex: "TextureCache", non-possédé)

### timestamp

```cpp
nk_uint64 timestamp
```

Timestamp de l'allocation (ticks système ou temps relatif)

### threadId

```cpp
nk_uint32 threadId
```

ID du thread ayant effectué l'allocation

### NkAllocationInfo

```cpp
constexpr NkAllocationInfo() noexcept
```

Constructeur par défaut : zero-initialisation

### Make

```cpp
static NkAllocationInfo Make(void *ptr, nk_size sz, NkMemoryTag memoryTag, const nk_char *srcFile, nk_int32 srcLine, const nk_char *srcFunc) noexcept
```

Helper de construction rapide pour usage courant
