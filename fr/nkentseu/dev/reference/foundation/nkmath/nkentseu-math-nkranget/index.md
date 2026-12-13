# nkentseu::math::NkRangeT

Un intervalle de valeurs entre une borne basse et une borne haute : une durée, une plage de hasard, une zone sur un axe.

`#include "NKMath/NkRange.h"`


## Tutoriels

- NKMath : les vecteurs, les matrices et les calculs

## Descriptions des méthodes

### NkRangeT

```cpp
constexpr NkRangeT() noexcept
```



### NkRangeT

```cpp
constexpr NkRangeT(T lowerBound, T upperBound) noexcept
```



### NkRangeT

```cpp
NkRangeT(const NkRangeT &) noexcept = default
```



### operator=

```cpp
NkRangeT &operator=(const NkRangeT &) noexcept = default
```



### GetMin

```cpp
T GetMin() const noexcept
```



### GetMax

```cpp
T GetMax() const noexcept
```



### SetMin

```cpp
void SetMin(T newValue) noexcept
```



### SetMax

```cpp
void SetMax(T newValue) noexcept
```



### Length

```cpp
T Length() const noexcept
```



### Len

```cpp
T Len() const noexcept
```



### Center

```cpp
T Center() const noexcept
```



### IsEmpty

```cpp
bool IsEmpty() const noexcept
```



### Contains

```cpp
bool Contains(T value) const noexcept
```



### Contains

```cpp
bool Contains(const NkRangeT &other) const noexcept
```



### Overlaps

```cpp
bool Overlaps(const NkRangeT &other) const noexcept
```



### Clamp

```cpp
T Clamp(T value) const noexcept
```



### Shift

```cpp
void Shift(T delta) noexcept
```



### Expand

```cpp
void Expand(T margin) noexcept
```



### Intersect

```cpp
static NkRangeT Intersect(const NkRangeT &first, const NkRangeT &second) noexcept
```



### Union

```cpp
static NkRangeT Union(const NkRangeT &first, const NkRangeT &second) noexcept
```



### Hull

```cpp
static NkRangeT Hull(const NkRangeT &first, const NkRangeT &second) noexcept
```



### Split

```cpp
static void Split(const NkRangeT &source, T cutPoint, NkRangeT &outputLeft, NkRangeT &outputRight) noexcept
```



### operator==

```cpp
bool operator==(const NkRangeT &other) const noexcept
```



### operator!=

```cpp
bool operator!=(const NkRangeT &other) const noexcept
```



### ToString

```cpp
NkString ToString() const
```


