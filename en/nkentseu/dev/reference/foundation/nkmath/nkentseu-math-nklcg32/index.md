# nkentseu::math::NkLcg32



`#include "NKMath/NkRandom.h"`


## Tutorials

- Your first program with NKMath
- NKMath: vectors, matrices and math
- Unkeny: game events in detail (reference)
- The NKMath examples

## Method descriptions

### NkLcg32

```cpp
explicit NkLcg32(uint32 graine = 1u) noexcept
```



### Seed

```cpp
void Seed(uint32 graine) noexcept
```

Resumes the sequence from a seed (replays the same sequence).

### State

```cpp
uint32 State() const noexcept
```

Current state (to save and resume a sequence).

### NextUInt32

```cpp
uint32 NextUInt32() noexcept
```

Next 32-bit value.

### NextFloat32

```cpp
float32 NextFloat32() noexcept
```

Uniform float in [0, 1[ (24 high bits, exactly representable).

### NextFloat32

```cpp
float32 NextFloat32(float32 min, float32 max) noexcept
```

Uniform float in [min, max[.

### NextUInt32

```cpp
uint32 NextUInt32(uint32 borne) noexcept
```

Integer in [0, borne[ (borne > 0), using the high bits.
