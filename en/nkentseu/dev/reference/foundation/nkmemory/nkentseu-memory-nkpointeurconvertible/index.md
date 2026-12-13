# nkentseu::memory::NkPointeurConvertible

True if a U* converts IMPLICITLY to a T* (Derived to Base, T to const T)

`#include "NKMemory/NkSharedPtr.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### value

```cpp
static constexpr nk_bool value = sizeof(Essai(static_cast<U *>(nullptr))) == sizeof(char)
```


