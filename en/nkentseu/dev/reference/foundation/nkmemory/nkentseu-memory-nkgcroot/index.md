# nkentseu::memory::NkGcRoot

Wrapper for external references to managed objects (roots of the GC)

`#include "NKMemory/NkGc.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### NkGcRoot

```cpp
explicit NkGcRoot(NkGcObject **slot = nullptr) noexcept
```

Constructor with an optional slot

### Bind

```cpp
void Bind(NkGcObject **slot) noexcept
```

Updates the pointer protected by this root

### Slot

```cpp
[[nodiscard]] NkGcObject **Slot() const noexcept
```

Returns the address of the protected pointer
