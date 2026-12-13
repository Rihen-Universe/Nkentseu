# nkentseu::traits::NkIntegralConstant

Compile-time representation of an integral constant

`#include "NKCore/NkTraits.h"`

- Inherited by : nkentseu::traits::NkBitSize

## Method descriptions

### operator type-parameter-0-0

```cpp
constexpr operator value_type() const noexcept
```

Implicit conversion operator to T

### operator()

```cpp
constexpr value_type operator()() const noexcept
```

Call operator that gets the value

## Constant descriptions

### value

```cpp
static constexpr T value = V
```

Stored constant value

## Member type descriptions

### value_type

```cpp
using value_type = T
```

Type of the value

### type

```cpp
using type = NkIntegralConstant<T, V>
```

Type of this instantiation
