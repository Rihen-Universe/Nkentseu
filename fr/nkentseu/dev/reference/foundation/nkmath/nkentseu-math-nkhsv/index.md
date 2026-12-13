# nkentseu::math::NkHSV

Structure légère pour la représentation HSV (Teinte/Saturation/Valeur)

`#include "NKMath/NkColor.h"`


## Tutoriels

- Ton premier programme avec NKMath
- NKMath : les vecteurs, les matrices et les calculs
- Les exemples de NKMath

## Descriptions des propriétés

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



## Descriptions des méthodes

### NkHSV

```cpp
constexpr NkHSV() noexcept
```

Constructeur par défaut : noir (HSV = 0,0,0)

### NkHSV

```cpp
NkHSV(float32 h, float32 s, float32 v) noexcept
```

Constructeur depuis composantes HSV avec clamping automatique
