# NkFunction.h

`#include "NKMemory/NkFunction.h"`

## Fonctions

### NkCopy

```cpp
void *NkCopy(void *dst, const void *src, usize size) noexcept
```



### NkCopy

```cpp
void *NkCopy(void *dst, usize dstSize, usize dstOffset, const void *src, usize srcSize, usize srcOffset, usize size) noexcept
```



### NkMove

```cpp
void *NkMove(void *dst, const void *src, usize size) noexcept
```



### NkMove

```cpp
void *NkMove(void *dst, usize dstSize, usize dstOffset, const void *src, usize srcSize, usize srcOffset, usize size) noexcept
```



### NkSet

```cpp
void *NkSet(void *dst, int32 value, usize size) noexcept
```



### NkSet

```cpp
void *NkSet(void *dst, usize dstSize, usize offset, int32 value, usize size) noexcept
```



### NkCompare

```cpp
int32 NkCompare(const void *a, const void *b, usize size) noexcept
```



### NkCompare

```cpp
int32 NkCompare(const void *a, usize aSize, const void *b, usize bSize, usize size) noexcept
```



### NkCompare

```cpp
int32 NkCompare(const void *a, usize aSize, usize offsetA, const void *b, usize bSize, usize offsetB, usize size) noexcept
```



### NkFind

```cpp
void *NkFind(const void *ptr, uint8 value, usize size) noexcept
```



### NkFindLast

```cpp
void *NkFindLast(const void *buffer, usize size, uint8 value) noexcept
```



### NkFindDifference

```cpp
usize NkFindDifference(const void *ptr1, const void *ptr2, usize count) noexcept
```



### NkIsZero

```cpp
bool NkIsZero(const void *ptr, usize count) noexcept
```



### NkOverlaps

```cpp
bool NkOverlaps(const void *ptr1, const void *ptr2, usize count) noexcept
```



### NkEqualsPattern

```cpp
bool NkEqualsPattern(const void *buffer, usize size, const void *pattern, usize patternSize) noexcept
```



### NkValidateMemory

```cpp
bool NkValidateMemory(const void *buffer, usize size) noexcept
```



### NkSearchPattern

```cpp
void *NkSearchPattern(const void *buffer, usize size, const void *pattern, usize patternSize) noexcept
```



### NkFindLastPattern

```cpp
void *NkFindLastPattern(const void *buffer, usize size, const void *pattern, usize patternSize) noexcept
```



### NkReverse

```cpp
void NkReverse(void *buffer, usize size) noexcept
```



### NkRotate

```cpp
void NkRotate(void *buffer, usize size, int32 offset) noexcept
```



### NkFill

```cpp
void NkFill(void *dst, usize size, int32 value) noexcept
```



### NkTransform

```cpp
void NkTransform(void *dst, const void *src, usize size, int32 (*func)(int32)) noexcept
```



### NkConditionalSet

```cpp
void NkConditionalSet(void *dst, const void *conditionMask, const void *values, usize size) noexcept
```



### NkDuplicate

```cpp
void *NkDuplicate(const void *src, usize size) noexcept
```



### NkChecksum

```cpp
uint32 NkChecksum(const void *data, usize size) noexcept
```



### NkSwapEndian

```cpp
void NkSwapEndian(void *buffer, usize elementSize, usize count) noexcept
```



### NkSecureZero

```cpp
void NkSecureZero(void *ptr, usize size) noexcept
```



### NkZero

```cpp
void NkZero(void *ptr, usize size) noexcept
```



### NkAllocAligned

```cpp
void *NkAllocAligned(usize alignment, usize size) noexcept
```



### NkFreeAligned

```cpp
void NkFreeAligned(void *ptr, usize size) noexcept
```



### NkPosixAligned

```cpp
int32 NkPosixAligned(void **ptr, usize alignment, usize size) noexcept
```



### NkAlignPointer

```cpp
bool NkAlignPointer(usize align, usize size, void *&outPtr, usize &space) noexcept
```



### NkAlignPointer

```cpp
void *NkAlignPointer(void *ptr, usize align, usize size) noexcept
```



### NkMap

```cpp
void *NkMap(usize size) noexcept
```



### NkUnmap

```cpp
void NkUnmap(void *ptr, usize size) noexcept
```



### NkSwap

```cpp
template <typename T> void NkSwap(T &a, T &b) noexcept
```

Échange deux valeurs de type T (move-semantics)

### NkSwapPtr

```cpp
template <typename T> void NkSwapPtr(T *a, T *b) noexcept
```

Échange deux pointeurs vers T

### NkSwapTrivial

```cpp
template <typename T> void NkSwapTrivial(T &a, T &b) noexcept
```

Échange deux valeurs trivialement copiables (byte-wise)

### NkSwap

```cpp
template <typename T> void NkSwap(T *&a, T *&b) noexcept
```

Spécialisation de NkSwap pour pointeurs de pointeurs

### NkConstruct

```cpp
template <typename T, typename... Args> T *NkConstruct(T *ptr, Args &&...args)
```

Construct placement-new avec perfect forwarding

### NkDestroy

```cpp
template <typename T> void NkDestroy(T *ptr) noexcept
```

Détruit explicitement un objet (appelle le destructeur)

## Alias

### usize

```cpp
using usize = nk_size
```

Alias pour nk_size - usage local dans ce module

### uint8

```cpp
using uint8 = nk_uint8
```

Alias pour nk_uint8

### int32

```cpp
using int32 = nk_int32
```

Alias pour nk_int32

### uint32

```cpp
using uint32 = nk_uint32
```

Alias pour nk_uint32

### nknullptr

```cpp
using nknullptr = decltype(nullptr)
```

Alias pour decltype(nullptr)

