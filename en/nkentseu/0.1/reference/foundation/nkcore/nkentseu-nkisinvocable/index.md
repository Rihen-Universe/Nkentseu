# nkentseu::NkIsInvocable

Compile-time trait that tells whether F can be called with Args...

`#include "NKCore/NkInvoke.h"`


## Constant descriptions

### value

```cpp
static constexpr nk_bool value = decltype(Test<>(0))::value
```

true if F can be called with Args..., false otherwise
