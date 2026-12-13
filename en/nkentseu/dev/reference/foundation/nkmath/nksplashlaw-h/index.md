# NkSplashLaw.h

`#include "NKMath/NkSplashLaw.h"`

## Types

- [nkentseu::math::NkSplashLawKind](../nkentseu-math-nksplashlawkind/index.md)
- [nkentseu::math::NkSplashParams](../nkentseu-math-nksplashparams/index.md)
- [nkentseu::math::NkSplashDrop](../nkentseu-math-nksplashdrop/index.md)

## Functions

### NkSplashHash

```cpp
uint32 NkSplashHash(uint32 a, uint32 b) noexcept
```



### NkSplashHash01

```cpp
float32 NkSplashHash01(uint32 a, uint32 b) noexcept
```



### NkSplashExponent

```cpp
float32 NkSplashExponent(const NkSplashParams &p) noexcept
```



### NkSplashLawName

```cpp
const char *NkSplashLawName(NkSplashLawKind k) noexcept
```



### NkSplashDropCountReal

```cpp
float32 NkSplashDropCountReal(const NkSplashParams &p, float32 normalSpeed) noexcept
```



### NkSplashDropCount

```cpp
uint32 NkSplashDropCount(const NkSplashParams &p, const NkContactEvent &e) noexcept
```



### NkSplashEmit

```cpp
inline uint32 NkSplashEmit(const NkSplashParams &p, const NkContactEvent &e, NkSplashDrop *out, uint32 maxOut) noexcept
```



