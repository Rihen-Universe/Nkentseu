# NkSIMD.h

`#include "NKMath/NkSIMD.h"`

## Types

- [nkentseu::math::simd::nk_simd_vec4f](../nkentseu-math-simd-nk-simd-vec4f/index.md)
- [nkentseu::math::simd::nk_simd_vec8f](../nkentseu-math-simd-nk-simd-vec8f/index.md)

## Fonctions

### NkSqrtVec4

```cpp
nk_simd_vec4f NkSqrtVec4(nk_simd_vec4f x) noexcept
```

Fallback scalaire pour NkSqrtVec4 quand SIMD indisponible

### NkSqrtVec8

```cpp
nk_simd_vec8f NkSqrtVec8(nk_simd_vec8f x) noexcept
```

Fallback scalaire pour NkSqrtVec8 quand AVX2 indisponible

### NkExpFastVec4

```cpp
nk_simd_vec4f NkExpFastVec4(nk_simd_vec4f x) noexcept
```

Fallback scalaire pour NkExpFastVec4

### NkExpFastVec8

```cpp
nk_simd_vec8f NkExpFastVec8(nk_simd_vec8f x) noexcept
```

Fallback scalaire pour NkExpFastVec8

### NkSinFastVec4

```cpp
nk_simd_vec4f NkSinFastVec4(nk_simd_vec4f x) noexcept
```

Fallback scalaire pour NkSinFastVec4

### NkCosFastVec4

```cpp
nk_simd_vec4f NkCosFastVec4(nk_simd_vec4f x) noexcept
```

Fallback scalaire pour NkCosFastVec4

### NkSinFastVec8

```cpp
nk_simd_vec8f NkSinFastVec8(nk_simd_vec8f x) noexcept
```

Fallback scalaire pour NkSinFastVec8

### NkCosFastVec8

```cpp
nk_simd_vec8f NkCosFastVec8(nk_simd_vec8f x) noexcept
```

Fallback scalaire pour NkCosFastVec8

### NkSqrtBatch4

```cpp
void NkSqrtBatch4(nk_float32 *NKENTSEU_RESTRICT values, nk_uint32 count) noexcept
```



### NkSqrtBatch8

```cpp
void NkSqrtBatch8(nk_float32 *NKENTSEU_RESTRICT values, nk_uint32 count) noexcept
```



### NkExpBatch8

```cpp
void NkExpBatch8(nk_float32 *NKENTSEU_RESTRICT values, nk_uint32 count) noexcept
```



### NkSinBatch8

```cpp
void NkSinBatch8(nk_float32 *NKENTSEU_RESTRICT values, nk_uint32 count) noexcept
```



### NkCosBatch8

```cpp
void NkCosBatch8(nk_float32 *NKENTSEU_RESTRICT values, nk_uint32 count) noexcept
```



### NkSimdIsAvailable

```cpp
nk_bool NkSimdIsAvailable() noexcept
```

Vérifie si les extensions SIMD sont disponibles à l'exécution

### NkSimdGetBackendName

```cpp
const char *NkSimdGetBackendName() noexcept
```



### NkSimdGetVectorWidth

```cpp
nk_uint32 NkSimdGetVectorWidth() noexcept
```

Retourne le nombre d'éléments traités en parallèle par le backend actif

## Macros

### NK_SIMD_HAS_SSE42

```cpp
#define NK_SIMD_HAS_SSE42
```



### NK_SIMD_HAS_AVX2

```cpp
#define NK_SIMD_HAS_AVX2
```



### NK_SIMD_AVAILABLE

```cpp
#define NK_SIMD_AVAILABLE
```



### NK_SIMD_HAS_NEON

```cpp
#define NK_SIMD_HAS_NEON
```



