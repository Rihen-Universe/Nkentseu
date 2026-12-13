# nkentseu::math::NkColor

Compact class to handle 32-bit RGBA colors

`#include "NKMath/NkColor.h"`


## Tutorials

- Your first program with NKMath
- NKMath: vectors, matrices and math
- The NKMath examples

## Property descriptions

### r

```cpp
uint8 r
```



### g

```cpp
uint8 g
```



### b

```cpp
uint8 b
```



### a

```cpp
uint8 a
```



## Method descriptions

### NkColor

```cpp
constexpr NkColor() noexcept
```

Default constructor: opaque black (0,0,0,255)

### NkColor

```cpp
constexpr NkColor(uint8 r, uint8 g, uint8 b, uint8 a = 255) noexcept
```

Constructor from integer RGBA components

### NkColor

```cpp
NkColor(uint32 rgba) noexcept
```

Constructor from a uint32 in big-endian RGBA format

### NkColor

```cpp
NkColor(const NkVector4f &v) noexcept
```

Constructor from a NkVector4f float vector

### NkColor

```cpp
NkColor(const NkVector3f &v) noexcept
```

Constructor from a NkVector3f float vector (alpha=255)

### NkColor

```cpp
explicit NkColor(const NkColorF &color) noexcept
```

Constructor from a NkColorF (float to 8-bit conversion)

### NkColor

```cpp
NkColor(const NkColor &) noexcept = default
```

Default copy constructor

### operator=

```cpp
NkColor &operator=(const NkColor &) noexcept = default
```

Default copy assignment operator

### ToFloat

```cpp
static float32 ToFloat(uint8 v) noexcept
```

Converts an integer component [0,255] to a float [0,1]

### ToColorF

```cpp
NkColorF ToColorF() const noexcept
```

Converts the color to a NkColorF (8-bit to float)

### operator NkVec4T

```cpp
explicit operator NkVector4f() const noexcept
```

Explicit conversion to NkVector4f (float RGBA)

### operator NkVec3T

```cpp
explicit operator NkVector3f() const noexcept
```

Explicit conversion to NkVector3f (float RGB, alpha ignored)

### operator unsigned int

```cpp
explicit operator uint32() const noexcept
```

Explicit conversion to a uint32 in RGBA format

### ToUint32A

```cpp
uint32 ToUint32A() const noexcept
```

Converts the color to a uint32 in RGBA format (big-endian)

### ToUint32

```cpp
uint32 ToUint32() const noexcept
```

Converts the color to a uint32 in RGBA format without alpha (alpha=255)

### ToU32

```cpp
uint32 ToU32() const noexcept
```

Converts the color to a uint32 in ABGR format (little-endian)

### FromHSV

```cpp
static NkColor FromHSV(const NkHSV &hsv) noexcept
```



### FromHSVf

```cpp
static NkColorF FromHSVf(const NkHSV &hsv) noexcept
```



### ToHSV

```cpp
NkHSV ToHSV() const noexcept
```



### ToHSVf

```cpp
NkHSV ToHSVf() const noexcept
```



### SetHue

```cpp
void SetHue(float32 h) noexcept
```

Sets the hue of the current color

### SetSaturation

```cpp
void SetSaturation(float32 s) noexcept
```

Sets the saturation of the current color

### SetValue

```cpp
void SetValue(float32 v) noexcept
```

Sets the value (brightness) of the current color

### IncreaseHue

```cpp
void IncreaseHue(float32 d) noexcept
```

Increases the hue of the current color

### DecreaseHue

```cpp
void DecreaseHue(float32 d) noexcept
```

Decreases the hue of the current color

### IncreaseSaturation

```cpp
void IncreaseSaturation(float32 d) noexcept
```

Increases the saturation of the current color

### DecreaseSaturation

```cpp
void DecreaseSaturation(float32 d) noexcept
```

Decreases the saturation of the current color

### IncreaseValue

```cpp
void IncreaseValue(float32 d) noexcept
```

Increases the value (brightness) of the current color

### DecreaseValue

```cpp
void DecreaseValue(float32 d) noexcept
```

Decreases the value (brightness) of the current color

### Darken

```cpp
NkColor Darken(float32 amount) const noexcept
```

Darkens the current color by a given factor

### Shade

```cpp
NkColor Shade(float32 facteur) const noexcept
```

Shades the color: multiplies the RGB by `facteur`, then clamps to [0, 255]

### Lighten

```cpp
NkColor Lighten(float32 amount) const noexcept
```

Lightens the current color by a given factor

### ToGrayscale

```cpp
NkColor ToGrayscale() const noexcept
```

Converts the color to grayscale (alpha=255)

### ToGrayscaleWithAlpha

```cpp
NkColor ToGrayscaleWithAlpha() const noexcept
```

Converts the color to grayscale and keeps the alpha

### Lerp

```cpp
NkColor Lerp(NkColor other, float32 t) const noexcept
```

Linear interpolation between two colors

### WithAlpha

```cpp
NkColor WithAlpha(int32 alpha) const noexcept
```

Returns a copy of the color with a custom alpha

### operator&

```cpp
NkColor operator&(const NkColor &o) const noexcept
```

Bitwise AND operator between two colors

### operator|

```cpp
NkColor operator|(const NkColor &o) const noexcept
```

Bitwise OR operator between two colors

### operator^

```cpp
NkColor operator^(const NkColor &o) const noexcept
```

Bitwise XOR operator between two colors

### IsEqual

```cpp
bool IsEqual(const NkColor &o) const noexcept
```

Compares two colors for exact equality

### RGBf

```cpp
static NkColor RGBf(float32 r, float32 g, float32 b) noexcept
```

Creates an opaque color from float RGB components

### RGBAf

```cpp
static NkColor RGBAf(float32 r, float32 g, float32 b, float32 a) noexcept
```

Creates a color from float RGBA components

### RandomRGB

```cpp
static NkColor RandomRGB() noexcept
```



### RandomRGBA

```cpp
static NkColor RandomRGBA() noexcept
```



### FromName

```cpp
static const NkColor &FromName(const NkString &name) noexcept
```



### ToString

```cpp
NkString ToString() const
```



### GrayValue

```cpp
static NkColor GrayValue(int32 v, int32 alpha = 255) noexcept
```

Creates a gray color with a custom value and alpha

## Constant descriptions

### kOneOver255

```cpp
static constexpr float32 kOneOver255 = 1.0f / 255.0f
```

Constant to convert float to integer: 1/255

### White

```cpp
static const NkColor White
```



### Black

```cpp
static const NkColor Black
```



### Transparent

```cpp
static const NkColor Transparent
```



### Gray

```cpp
static const NkColor Gray
```



### Red

```cpp
static const NkColor Red
```



### Green

```cpp
static const NkColor Green
```



### Blue

```cpp
static const NkColor Blue
```



### Yellow

```cpp
static const NkColor Yellow
```



### Cyan

```cpp
static const NkColor Cyan
```



### Magenta

```cpp
static const NkColor Magenta
```



### Orange

```cpp
static const NkColor Orange
```



### Pink

```cpp
static const NkColor Pink
```



### Purple

```cpp
static const NkColor Purple
```



### DarkGray

```cpp
static const NkColor DarkGray
```



### Lime

```cpp
static const NkColor Lime
```



### Teal

```cpp
static const NkColor Teal
```



### Brown

```cpp
static const NkColor Brown
```



### SaddleBrown

```cpp
static const NkColor SaddleBrown
```



### Olive

```cpp
static const NkColor Olive
```



### Maroon

```cpp
static const NkColor Maroon
```



### Navy

```cpp
static const NkColor Navy
```



### Indigo

```cpp
static const NkColor Indigo
```



### Turquoise

```cpp
static const NkColor Turquoise
```



### Silver

```cpp
static const NkColor Silver
```



### Gold

```cpp
static const NkColor Gold
```



### SkyBlue

```cpp
static const NkColor SkyBlue
```



### ForestGreen

```cpp
static const NkColor ForestGreen
```



### SteelBlue

```cpp
static const NkColor SteelBlue
```



### DarkSlateGray

```cpp
static const NkColor DarkSlateGray
```



### Chocolate

```cpp
static const NkColor Chocolate
```



### HotPink

```cpp
static const NkColor HotPink
```



### SlateBlue

```cpp
static const NkColor SlateBlue
```



### RoyalBlue

```cpp
static const NkColor RoyalBlue
```



### Tomato

```cpp
static const NkColor Tomato
```



### MediumSeaGreen

```cpp
static const NkColor MediumSeaGreen
```



### DarkOrange

```cpp
static const NkColor DarkOrange
```



### MediumPurple

```cpp
static const NkColor MediumPurple
```



### CornflowerBlue

```cpp
static const NkColor CornflowerBlue
```



### DarkGoldenrod

```cpp
static const NkColor DarkGoldenrod
```



### DodgerBlue

```cpp
static const NkColor DodgerBlue
```



### MediumVioletRed

```cpp
static const NkColor MediumVioletRed
```



### Peru

```cpp
static const NkColor Peru
```



### MediumAquamarine

```cpp
static const NkColor MediumAquamarine
```



### DarkTurquoise

```cpp
static const NkColor DarkTurquoise
```



### MediumSlateBlue

```cpp
static const NkColor MediumSlateBlue
```



### YellowGreen

```cpp
static const NkColor YellowGreen
```



### LightCoral

```cpp
static const NkColor LightCoral
```



### DarkSlateBlue

```cpp
static const NkColor DarkSlateBlue
```



### DarkOliveGreen

```cpp
static const NkColor DarkOliveGreen
```



### Firebrick

```cpp
static const NkColor Firebrick
```



### MediumOrchid

```cpp
static const NkColor MediumOrchid
```



### RosyBrown

```cpp
static const NkColor RosyBrown
```



### DarkCyan

```cpp
static const NkColor DarkCyan
```



### CadetBlue

```cpp
static const NkColor CadetBlue
```



### PaleVioletRed

```cpp
static const NkColor PaleVioletRed
```



### DeepPink

```cpp
static const NkColor DeepPink
```



### LawnGreen

```cpp
static const NkColor LawnGreen
```



### MediumSpringGreen

```cpp
static const NkColor MediumSpringGreen
```



### MediumTurquoise

```cpp
static const NkColor MediumTurquoise
```



### PaleGreen

```cpp
static const NkColor PaleGreen
```



### DarkKhaki

```cpp
static const NkColor DarkKhaki
```



### MediumBlue

```cpp
static const NkColor MediumBlue
```



### MidnightBlue

```cpp
static const NkColor MidnightBlue
```



### NavajoWhite

```cpp
static const NkColor NavajoWhite
```



### DarkSalmon

```cpp
static const NkColor DarkSalmon
```



### MediumCoral

```cpp
static const NkColor MediumCoral
```



### DefaultBackground

```cpp
static const NkColor DefaultBackground
```



### CharcoalBlack

```cpp
static const NkColor CharcoalBlack
```



### SlateGray

```cpp
static const NkColor SlateGray
```



### SkyBlueRef

```cpp
static const NkColor SkyBlueRef
```



### DuckBlue

```cpp
static const NkColor DuckBlue
```


