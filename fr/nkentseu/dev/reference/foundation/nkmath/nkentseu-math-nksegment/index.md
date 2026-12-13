# nkentseu::math::NkSegment

Un segment en 2D, entre deux points A et B.

`#include "NKMath/NkSegment.h"`


## Tutoriels

- NKMath : les vecteurs, les matrices et les calculs
- Les exemples de NKMath

## Descriptions des méthodes

### NkSegment

```cpp
NkSegment() noexcept
```



### NkSegment

```cpp
NkSegment(const NkVector2f &startPoint, const NkVector2f &endPoint) noexcept
```



### NkSegment

```cpp
NkSegment(float32 startX, float32 startY, float32 endX, float32 endY) noexcept
```



### NkSegment

```cpp
NkSegment(const NkSegment &source) noexcept
```



### operator=

```cpp
NkSegment &operator=(const NkSegment &other) noexcept
```



### Project

```cpp
NkRangeFloat Project(const NkVector2f &axisDirection)
```



### Length

```cpp
float32 Length() const
```



### Len

```cpp
float32 Len()
```



### Equivalent

```cpp
bool Equivalent(const NkSegment &other)
```



### ToString

```cpp
NkString ToString() const
```



## Descriptions des types membres

### nkentseu::math::NkSegment::

```cpp
union
```


