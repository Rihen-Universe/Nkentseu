# nkentseu::memory::NkPointeurConvertible

True if a U* converts IMPLICITLY to a T* (Derived to Base, T to const T)

`#include "NKMemory/NkSharedPtr.h"`


## Constant descriptions

### value

```cpp
static constexpr nk_bool value = sizeof(Essai(static_cast<U *>(nullptr))) == sizeof(char)
```


