# nkentseu::math::NkRectT

An axis aligned rectangle in 2D: a screen area, a grid cell, a simple collision box.

`#include "NKMath/NkRectangle.h"`


## Tutorials

- NKMath: vectors, matrices and math

## Method descriptions

### NkRectT

```cpp
NkRectT()
```



### NkRectT

```cpp
NkRectT(T posX, T posY, T rectWidth, T rectHeight)
```



### NkRectT

```cpp
NkRectT(const NkVec2T<T> &rectPosition, const NkVec2T<T> &rectSize)
```



### NkRectT

```cpp
NkRectT(const NkRectT &source)
```



### NkRectT

```cpp
template <typename U> NkRectT(const NkVec2T<U> &sourcePosition, const NkVec2T<U> &sourceSize)
```



### NkRectT

```cpp
template <typename U> NkRectT(const NkRectT<U> &source)
```



### operator=

```cpp
NkRectT &operator=(const NkRectT &source)
```



### GetCenter

```cpp
NkVec2T<T> GetCenter() const
```



### GetCenterX

```cpp
T GetCenterX() const
```



### GetCenterY

```cpp
T GetCenterY() const
```



### Contains

```cpp
bool Contains(T pointX, T pointY) const
```



### Contains

```cpp
template <typename U> bool Contains(const NkVec2T<U> &point) const
```



### ToString

```cpp
NkString ToString() const
```



## Member type descriptions

### nkentseu::math::NkRectT::

```cpp
union
```


