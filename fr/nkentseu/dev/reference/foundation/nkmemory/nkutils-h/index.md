# NkUtils.h

`#include "NKMemory/NkUtils.h"`

## Fonctions

### NkIsPowerOfTwo

```cpp
nk_bool NkIsPowerOfTwo(nk_size value) noexcept
```

Retourne true si value est une puissance de 2.

### NkIsAlignedPtr

```cpp
nk_bool NkIsAlignedPtr(const void *ptr, nk_size alignment) noexcept
```

Retourne true si ptr est aligné sur alignment (puissance de 2).

### NkMemSet

```cpp
void *NkMemSet(void *destination, nk_int32 value, nk_size size) noexcept
```



### NkMemCopy

```cpp
void *NkMemCopy(void *destination, const void *source, nk_size size) noexcept
```



### NkMemMove

```cpp
void *NkMemMove(void *destination, const void *source, nk_size size) noexcept
```



### NkMemCompare

```cpp
nk_int32 NkMemCompare(const void *a, const void *b, nk_size size) noexcept
```



### NkMemZero

```cpp
void *NkMemZero(void *destination, nk_size size) noexcept
```

Met size octets de destination à 0.

