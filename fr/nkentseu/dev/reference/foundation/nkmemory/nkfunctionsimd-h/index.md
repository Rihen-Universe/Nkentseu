# NkFunctionSIMD.h

`#include "NKMemory/NkFunctionSIMD.h"`

## Fonctions

### NkAlignSIMD

```cpp
inline void *NkAlignSIMD(void *ptr) noexcept
```

Aligne un pointeur sur 64 bytes (requirement AVX-512)

### NkIsAlignedSIMD

```cpp
inline nk_bool NkIsAlignedSIMD(const void *ptr) noexcept
```

Teste si un pointeur est aligné sur 64 bytes

### NkMemoryCopySIMD

```cpp
void NkMemoryCopySIMD(void *dst, const void *src, nk_size bytes) noexcept
```



### NkMemoryMoveSIMD

```cpp
void NkMemoryMoveSIMD(void *dst, const void *src, nk_size bytes) noexcept
```



### NkMemorySetSIMD

```cpp
void NkMemorySetSIMD(void *dst, int value, nk_size bytes) noexcept
```



### NkMemoryCopyTypeSIMD

```cpp
template <typename DstType, typename SrcType> void NkMemoryCopyTypeSIMD(DstType *dst, const SrcType *src, nk_size count) noexcept
```

Copie avec conversion de type vectorisée

### NkMemoryTransposeSIMD

```cpp
void NkMemoryTransposeSIMD(void *dst, const void *src, nk_size rows, nk_size cols, nk_size elementSize) noexcept
```



### NkMemoryCompareConstantTime

```cpp
int NkMemoryCompareConstantTime(const void *a, const void *b, nk_size bytes) noexcept
```



### NkMemorySearchPatternSIMD

```cpp
void *NkMemorySearchPatternSIMD(const void *haystack, nk_size haystackSize, const void *needle, nk_size needleSize) noexcept
```



### NkMemoryCRC32SIMD

```cpp
nk_uint32 NkMemoryCRC32SIMD(const void *data, nk_size bytes) noexcept
```



### NkMemoryHashSIMD

```cpp
nk_uint64 NkMemoryHashSIMD(const void *data, nk_size bytes) noexcept
```



