# NkTag.h

`#include "NKMemory/NkTag.h"`

## Types

- [nkentseu::memory::NkMemoryTag](../nkentseu-memory-nkmemorytag/index.md)
- [nkentseu::memory::NkMemoryTagStats](../nkentseu-memory-nkmemorytagstats/index.md)
- [nkentseu::memory::NkMemoryBudget](../nkentseu-memory-nkmemorybudget/index.md)

## Functions

### TaggedAlloc

```cpp
void *TaggedAlloc(nk_size bytes, NkMemoryTag tag, NkAllocator *allocator = nullptr, nk_size alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```



### TaggedFree

```cpp
void TaggedFree(void *ptr, NkMemoryTag tag, NkAllocator *allocator = nullptr)
```



### TaggedCalloc

```cpp
void *TaggedCalloc(nk_size count, nk_size elementSize, NkMemoryTag tag, NkAllocator *allocator = nullptr, nk_size alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```



