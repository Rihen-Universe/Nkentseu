# nkentseu::math::NkColor

Classe compacte pour la manipulation de couleurs RGBA sur 32 bits

`#include "NKMath/NkColor.h"`


## Tutoriels

- Ton premier programme avec NKMath
- NKMath : les vecteurs, les matrices et les calculs
- Les exemples de NKMath

## Descriptions des propriétés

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



## Descriptions des méthodes

### NkColor

```cpp
constexpr NkColor() noexcept
```

Constructeur par défaut : noir opaque (0,0,0,255)

### NkColor

```cpp
constexpr NkColor(uint8 r, uint8 g, uint8 b, uint8 a = 255) noexcept
```

Constructeur depuis composantes entières RGBA

### NkColor

```cpp
NkColor(uint32 rgba) noexcept
```

Constructeur depuis uint32 au format RGBA big-endian

### NkColor

```cpp
NkColor(const NkVector4f &v) noexcept
```

Constructeur depuis vecteur flottant NkVector4f

### NkColor

```cpp
NkColor(const NkVector3f &v) noexcept
```

Constructeur depuis vecteur flottant NkVector3f (alpha=255)

### NkColor

```cpp
explicit NkColor(const NkColorF &color) noexcept
```

Constructeur depuis NkColorF (conversion float → 8-bit)

### NkColor

```cpp
NkColor(const NkColor &) noexcept = default
```

Constructeur de copie par défaut

### operator=

```cpp
NkColor &operator=(const NkColor &) noexcept = default
```

Opérateur d'affectation par copie par défaut

### ToFloat

```cpp
static float32 ToFloat(uint8 v) noexcept
```

Convertit une composante entière [0,255] en flottant [0,1]

### ToColorF

```cpp
NkColorF ToColorF() const noexcept
```

Convertit la couleur en NkColorF (8-bit → float)

### operator NkVec4T

```cpp
explicit operator NkVector4f() const noexcept
```

Conversion explicite vers NkVector4f (RGBA flottant)

### operator NkVec3T

```cpp
explicit operator NkVector3f() const noexcept
```

Conversion explicite vers NkVector3f (RGB flottant, alpha ignoré)

### operator unsigned int

```cpp
explicit operator uint32() const noexcept
```

Conversion explicite vers uint32 au format RGBA

### ToUint32A

```cpp
uint32 ToUint32A() const noexcept
```

Convertit la couleur en uint32 au format RGBA (big-endian)

### ToUint32

```cpp
uint32 ToUint32() const noexcept
```

Convertit la couleur en uint32 au format RGBA sans alpha (alpha=255)

### ToU32

```cpp
uint32 ToU32() const noexcept
```

Convertit la couleur en uint32 au format ABGR (little-endian)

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

Modifie la teinte de la couleur courante

### SetSaturation

```cpp
void SetSaturation(float32 s) noexcept
```

Modifie la saturation de la couleur courante

### SetValue

```cpp
void SetValue(float32 v) noexcept
```

Modifie la valeur (luminosité) de la couleur courante

### IncreaseHue

```cpp
void IncreaseHue(float32 d) noexcept
```

Augmente la teinte de la couleur courante

### DecreaseHue

```cpp
void DecreaseHue(float32 d) noexcept
```

Diminue la teinte de la couleur courante

### IncreaseSaturation

```cpp
void IncreaseSaturation(float32 d) noexcept
```

Augmente la saturation de la couleur courante

### DecreaseSaturation

```cpp
void DecreaseSaturation(float32 d) noexcept
```

Diminue la saturation de la couleur courante

### IncreaseValue

```cpp
void IncreaseValue(float32 d) noexcept
```

Augmente la valeur (luminosité) de la couleur courante

### DecreaseValue

```cpp
void DecreaseValue(float32 d) noexcept
```

Diminue la valeur (luminosité) de la couleur courante

### Darken

```cpp
NkColor Darken(float32 amount) const noexcept
```

Assombrit la couleur courante d'un facteur donné

### Shade

```cpp
NkColor Shade(float32 facteur) const noexcept
```

Ombre la couleur : multiplie le RGB par `facteur`, puis borne à [0, 255]

### Lighten

```cpp
NkColor Lighten(float32 amount) const noexcept
```

Éclaircit la couleur courante d'un facteur donné

### ToGrayscale

```cpp
NkColor ToGrayscale() const noexcept
```

Convertit la couleur en niveaux de gris (alpha=255)

### ToGrayscaleWithAlpha

```cpp
NkColor ToGrayscaleWithAlpha() const noexcept
```

Convertit la couleur en niveaux de gris en préservant l'alpha

### Lerp

```cpp
NkColor Lerp(NkColor other, float32 t) const noexcept
```

Interpole linéairement entre deux couleurs

### WithAlpha

```cpp
NkColor WithAlpha(int32 alpha) const noexcept
```

Retourne une copie de la couleur avec un alpha personnalisé

### operator&

```cpp
NkColor operator&(const NkColor &o) const noexcept
```

Opérateur AND bit-à-bit entre deux couleurs

### operator|

```cpp
NkColor operator|(const NkColor &o) const noexcept
```

Opérateur OR bit-à-bit entre deux couleurs

### operator^

```cpp
NkColor operator^(const NkColor &o) const noexcept
```

Opérateur XOR bit-à-bit entre deux couleurs

### IsEqual

```cpp
bool IsEqual(const NkColor &o) const noexcept
```

Compare l'égalité exacte de deux couleurs

### RGBf

```cpp
static NkColor RGBf(float32 r, float32 g, float32 b) noexcept
```

Crée une couleur opaque depuis composantes flottantes RGB

### RGBAf

```cpp
static NkColor RGBAf(float32 r, float32 g, float32 b, float32 a) noexcept
```

Crée une couleur depuis composantes flottantes RGBA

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

Crée une couleur grise avec valeur et alpha personnalisés

## Descriptions des constantes

### kOneOver255

```cpp
static constexpr float32 kOneOver255 = 1.0f / 255.0f
```

Constante pour conversion flottante → entier : 1/255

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


