# nkentseu::math::NkWetnessMap



`#include "NKMath/NkWetnessMap.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### material

```cpp
NkWetMaterial material
```



### Create

```cpp
void Create(uint32 width, uint32 height)
```



### Clear

```cpp
void Clear()
```



### Width

```cpp
uint32 Width() const noexcept
```



### Height

```cpp
uint32 Height() const noexcept
```



### Bytes

```cpp
uint32 Bytes() const noexcept
```



### IsDry

```cpp
bool IsDry() const noexcept
```



### Splat

```cpp
void Splat(float32 u, float32 v, float32 radiusUV, float32 amount)
```



### Dry

```cpp
void Dry(float32 dt, bool enabled = true)
```



### Sample

```cpp
float32 Sample(float32 u, float32 v) const noexcept
```



### At

```cpp
float32 At(uint32 x, uint32 y) const noexcept
```



### Mean

```cpp
float32 Mean() const noexcept
```



### Max

```cpp
float32 Max() const noexcept
```



### Sum

```cpp
float32 Sum() const noexcept
```



### Data

```cpp
const float32 *Data() const noexcept
```



### Data

```cpp
float32 *Data() noexcept
```


