# nkentseu::math::NkHSV

Structure légère pour la représentation HSV (Teinte/Saturation/Valeur)

`#include "NKMath/NkColor.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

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
