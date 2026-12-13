# NkPoolAllocatorTyped.h

`#include "NKMemory/NkPoolAllocatorTyped.h"`

## Types

- [nkentseu::memory::NkTypedPool](../nkentseu-memory-nktypedpool/index.md)

## Fonctions

### MakeTypedPool

```cpp
template <typename T, nk_size BlockSize, nk_size NumBlocks = 256> [[nodiscard]] NkTypedPool<T, BlockSize, NumBlocks> MakeTypedPool(const nk_char *name = "NkTypedPool")
```

Helper pour création de pool typé avec nom

