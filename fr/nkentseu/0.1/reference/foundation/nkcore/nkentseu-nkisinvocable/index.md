# nkentseu::NkIsInvocable

Trait compile-time pour vérifier si F est invocable avec Args...

`#include "NKCore/NkInvoke.h"`


## Descriptions des constantes

### value

```cpp
static constexpr nk_bool value = decltype(Test<>(0))::value
```

true si F est invocable avec Args..., false sinon
