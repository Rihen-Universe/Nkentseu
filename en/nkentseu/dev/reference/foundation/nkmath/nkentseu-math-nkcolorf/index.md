# nkentseu::math::NkColorF

Light structure for colors stored as floats in [0,1]

`#include "NKMath/NkColor.h"`


## Tutorials

- Your first program with NKMath
- NKMath: vectors, matrices and math
- The NKMath examples

## Property descriptions

### r

```cpp
float32 r
```



### g

```cpp
float32 g
```



### b

```cpp
float32 b
```



### a

```cpp
float32 a
```



## Method descriptions

### NkColorF

```cpp
constexpr NkColorF() noexcept
```

Default constructor: opaque black (0,0,0,1)

### NkColorF

```cpp
constexpr NkColorF(float32 r, float32 g, float32 b, float32 a = 1.0f) noexcept
```

Constructor from float RGBA components

### NkColorF

```cpp
explicit NkColorF(const class NkColor &color) noexcept
```

Constructor from a NkColor (8-bit to float conversion)

### NkColorF

```cpp
explicit NkColorF(const NkVector4f &v) noexcept
```

Constructor from a NkVector4f

### NkColorF

```cpp
explicit NkColorF(const NkVector3f &v) noexcept
```

Constructor from a NkVector3f (alpha=1)

### ToColor

```cpp
class NkColor ToColor() const noexcept
```

Converts the float color to a NkColor (8-bit)

### operator NkVec4T

```cpp
explicit operator NkVector4f() const noexcept
```

Explicit conversion to NkVector4f

### operator NkVec3T

```cpp
explicit operator NkVector3f() const noexcept
```

Explicit conversion to NkVector3f (alpha ignored)

### operator+=

```cpp
NkColorF &operator+=(const NkColorF &o) noexcept
```



### operator-=

```cpp
NkColorF &operator-=(const NkColorF &o) noexcept
```



### operator*=

```cpp
NkColorF &operator*=(const NkColorF &o) noexcept
```



### operator*=

```cpp
NkColorF &operator*=(float32 s) noexcept
```



### operator/=

```cpp
NkColorF &operator/=(const NkColorF &o) noexcept
```



### operator/=

```cpp
NkColorF &operator/=(float32 s) noexcept
```



### IsEqual

```cpp
bool IsEqual(const NkColorF &o, float32 epsilon = 1e-5f) const noexcept
```

Compares two float colors for approximate equality

### Lerp

```cpp
NkColorF Lerp(NkColorF other, float32 t) const noexcept
```

Linear interpolation between two float colors

### Darken

```cpp
NkColorF Darken(float32 amount) const noexcept
```

Darkens the current color by a given factor

### Lighten

```cpp
NkColorF Lighten(float32 amount) const noexcept
```

Lightens the current color by a given factor

### ToGrayscale

```cpp
NkColorF ToGrayscale() const noexcept
```

Converts the color to grayscale (alpha=1)

### ToGrayscaleWithAlpha

```cpp
NkColorF ToGrayscaleWithAlpha() const noexcept
```

Converts the color to grayscale and keeps the alpha

### WithAlpha

```cpp
NkColorF WithAlpha(float32 alpha) const noexcept
```

Returns a copy of the color with a custom alpha

### ToString

```cpp
NkString ToString() const
```



### ToHSVf

```cpp
NkHSV ToHSVf() const noexcept
```



### FromSRGB

```cpp
static NkColorF FromSRGB(float32 r, float32 g, float32 b, float32 a = 1.0f) noexcept
```

Builds a color from sRGB components (display-referred)

### ToLinearRGB

```cpp
NkColorF ToLinearRGB() const noexcept
```



### FromLinearRGB

```cpp
static NkColorF FromLinearRGB(float32 r, float32 g, float32 b, float32 a = 1.0f) noexcept
```



### SRGBToLinear

```cpp
static float32 SRGBToLinear(float32 x) noexcept
```

Public alias for API parity with Noge, for SRGBToLinearChannel

### LinearToSRGB

```cpp
static float32 LinearToSRGB(float32 x) noexcept
```

Public alias for API parity with Noge, for LinearToSRGBChannel

### ToSRGB

```cpp
NkVector4f ToSRGB() const noexcept
```

Converts the current color to sRGB (identity, API parity with Noge)

### FromHSL

```cpp
static NkColorF FromHSL(float32 h, float32 s, float32 l, float32 a = 1.0f) noexcept
```



### ToHSL

```cpp
NkVector4f ToHSL() const noexcept
```



### FromHSV

```cpp
static NkColorF FromHSV(float32 h, float32 s, float32 v, float32 a = 1.0f) noexcept
```



### ToHSV

```cpp
NkVector4f ToHSV() const noexcept
```



### FromXYZ

```cpp
static NkColorF FromXYZ(float32 x, float32 y, float32 z, float32 a = 1.0f) noexcept
```



### ToXYZ

```cpp
NkVector4f ToXYZ() const noexcept
```



### FromLAB

```cpp
static NkColorF FromLAB(float32 L, float32 a, float32 b, float32 alpha = 1.0f) noexcept
```



### ToLAB

```cpp
NkVector4f ToLAB() const noexcept
```



### FromLCH

```cpp
static NkColorF FromLCH(float32 L, float32 C, float32 H, float32 a = 1.0f) noexcept
```



### ToLCH

```cpp
NkVector4f ToLCH() const noexcept
```



### FromOKLab

```cpp
static NkColorF FromOKLab(float32 L, float32 a, float32 b, float32 alpha = 1.0f) noexcept
```



### ToOKLab

```cpp
NkVector4f ToOKLab() const noexcept
```



### FromOKLch

```cpp
static NkColorF FromOKLch(float32 L, float32 C, float32 H, float32 a = 1.0f) noexcept
```



### ToOKLch

```cpp
NkVector4f ToOKLch() const noexcept
```



### FromCMYK

```cpp
static NkColorF FromCMYK(float32 c, float32 m, float32 y, float32 k, float32 a = 1.0f) noexcept
```



### ToCMYK

```cpp
NkVector4f ToCMYK() const noexcept
```



### FromHex

```cpp
static NkColorF FromHex(const char *hex) noexcept
```



### ToHexString

```cpp
NkString ToHexString(bool withAlpha = false) const noexcept
```



### FromU8

```cpp
static NkColorF FromU8(uint8 r, uint8 g, uint8 b, uint8 a = 255) noexcept
```



### ToU8

```cpp
NkVector4f ToU8() const noexcept
```



### WithHue

```cpp
NkColorF WithHue(float32 h) const noexcept
```



### WithSaturation

```cpp
NkColorF WithSaturation(float32 s) const noexcept
```



### WithLightness

```cpp
NkColorF WithLightness(float32 l) const noexcept
```



### WithValue

```cpp
NkColorF WithValue(float32 v) const noexcept
```



### Brighten

```cpp
NkColorF Brighten(float32 amount) const noexcept
```

Lightens through HSL (semantic alias of Lighten, API parity with Noge)

### Saturate

```cpp
NkColorF Saturate(float32 amount) const noexcept
```



### Desaturate

```cpp
NkColorF Desaturate(float32 amount) const noexcept
```



### Complement

```cpp
NkColorF Complement() const noexcept
```



### Invert

```cpp
NkColorF Invert() const noexcept
```

Returns the inverted color (1-r, 1-g, 1-b), alpha unchanged

### Luminance

```cpp
float32 Luminance() const noexcept
```



### DeltaE

```cpp
float32 DeltaE(const NkColorF &other) const noexcept
```



### DeltaE2000

```cpp
float32 DeltaE2000(const NkColorF &other) const noexcept
```



### ContrastRatio

```cpp
float32 ContrastRatio(const NkColorF &other) const noexcept
```



### IsAccessible

```cpp
bool IsAccessible(const NkColorF &bg, float32 minRatio = 4.5f) const noexcept
```

True if the contrast between text (this) and background (bg) satisfies `minRatio` (default AA=4.5)

### BestContrast

```cpp
NkColorF BestContrast(const NkColorF &dark, const NkColorF &light) const noexcept
```



### LerpLAB

```cpp
static NkColorF LerpLAB(const NkColorF &from, const NkColorF &to, float32 t) noexcept
```



### LerpOKLab

```cpp
static NkColorF LerpOKLab(const NkColorF &from, const NkColorF &to, float32 t) noexcept
```



### Lerp

```cpp
static NkColorF Lerp(const NkColorF &a, const NkColorF &b, float32 t) noexcept
```

Linear RGB interpolation, static form (API parity with Noge)

### Mix

```cpp
static NkColorF Mix(const NkColorF &a, const NkColorF &b, float32 t) noexcept
```

Alias of Lerp (design tool wording), API parity with Noge

### Multiply

```cpp
NkColorF Multiply(const NkColorF &other) const noexcept
```

Multiply blend mode (darkens; commutative)

### Screen

```cpp
NkColorF Screen(const NkColorF &other) const noexcept
```

Screen blend mode (lightens; commutative)

### Overlay

```cpp
NkColorF Overlay(const NkColorF &other) const noexcept
```



### HardLight

```cpp
NkColorF HardLight(const NkColorF &other) const noexcept
```



### SoftLight

```cpp
NkColorF SoftLight(const NkColorF &other) const noexcept
```



## Constant descriptions

### kOneOver255

```cpp
static constexpr float32 kOneOver255 = 1.0f / 255.0f
```

Constant to convert integer to float: 1/255

### k255

```cpp
static constexpr float32 k255 = 255.0f
```

Constant to convert float to integer: 255
