# NkSpecialFunctions.h

`#include "NKMath/NkSpecialFunctions.h"`

## Fonctions

### NkErf

```cpp
float64 NkErf(float64 x) noexcept
```

La fonction d'erreur erf(x) = 2/√π ∫0..x e^(-t²) dt.

### NkErfc

```cpp
float64 NkErfc(float64 x) noexcept
```

La fonction d'erreur complementaire erfc(x) = 1 - erf(x), exacte aussi pour x grand (pas de soustraction qui perdrait les petites valeurs).

### NkErf

```cpp
float32 NkErf(float32 x) noexcept
```



### NkErfc

```cpp
float32 NkErfc(float32 x) noexcept
```



