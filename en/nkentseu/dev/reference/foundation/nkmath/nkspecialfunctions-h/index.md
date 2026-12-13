# NkSpecialFunctions.h

`#include "NKMath/NkSpecialFunctions.h"`

## Functions

### NkErf

```cpp
float64 NkErf(float64 x) noexcept
```

The error function erf(x) = 2/√π ∫0..x e^(-t²) dt.

### NkErfc

```cpp
float64 NkErfc(float64 x) noexcept
```

The complementary error function erfc(x) = 1 - erf(x), exact also for large x (no subtraction that would lose small values).

### NkErf

```cpp
float32 NkErf(float32 x) noexcept
```



### NkErfc

```cpp
float32 NkErfc(float32 x) noexcept
```



