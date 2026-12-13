# nkentseu::math::NkRectangle



`#include "NKMath/NkRectangle.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### corner

```cpp
NkVector2f corner
```



### size

```cpp
NkVector2f size
```



### NkRectangle

```cpp
NkRectangle()
```



### NkRectangle

```cpp
NkRectangle(const NkVector2f &cornerPoint, const NkVector2f &dimensions)
```



### NkRectangle

```cpp
NkRectangle(float32 x, float32 y, float32 width, float32 height)
```



### NkRectangle

```cpp
NkRectangle(const NkVector2f &cornerPoint, float32 width, float32 height)
```



### NkRectangle

```cpp
NkRectangle(float32 x, float32 y, const NkVector2f &dimensions)
```



### operator=

```cpp
NkRectangle &operator=(const NkRectangle &other)
```



### Clamp

```cpp
NkVector2f Clamp(const NkVector2f &point)
```



### Corner

```cpp
NkVector2f Corner(int cornerIndex)
```



### SeparatingAxis

```cpp
bool SeparatingAxis(const NkSegment &axis)
```



### Enlarge

```cpp
NkRectangle Enlarge(const NkVector2f &point)
```



### Enlarge

```cpp
NkRectangle Enlarge(const NkRectangle &extender)
```



### AABB

```cpp
static NkRectangle AABB(const NkRectangle *rectangleArray, int rectangleCount)
```



### Center

```cpp
NkVector2f Center()
```



### ToString

```cpp
NkString ToString() const
```


