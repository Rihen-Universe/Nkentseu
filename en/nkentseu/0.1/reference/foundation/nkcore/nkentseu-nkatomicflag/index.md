# nkentseu::NkAtomicFlag

Atomic flag for light synchronization (a minimal spin lock)

`#include "NKCore/NkAtomic.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### NkAtomicFlag

```cpp
NkAtomicFlag(nk_bool flag = false) NKENTSEU_NOEXCEPT
```

Constructor with an optional initial value

### TestAndSet

```cpp
nk_bool TestAndSet(NkMemoryOrder order = NkMemoryOrder::NK_ACQREL) NKENTSEU_NOEXCEPT
```

Atomic test-and-set

### Clear

```cpp
void Clear(NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Atomic clear of the flag

### IsSet

```cpp
nk_bool IsSet() const NKENTSEU_NOEXCEPT
```

Tests the current state of the flag
