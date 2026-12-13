# nkentseu::math::NkHSV

Light structure for the HSV representation (Hue/Saturation/Value)

`#include "NKMath/NkColor.h"`


## Tutorials

- Your first program with NKMath
- NKMath: vectors, matrices and math
- The NKMath examples

## Property descriptions

### hue

```cpp
float32 hue
```



### saturation

```cpp
float32 saturation
```



### value

```cpp
float32 value
```



## Method descriptions

### NkHSV

```cpp
constexpr NkHSV() noexcept
```

Default constructor: black (HSV = 0,0,0)

### NkHSV

```cpp
NkHSV(float32 h, float32 s, float32 v) noexcept
```

Constructor from HSV components, with automatic clamping
