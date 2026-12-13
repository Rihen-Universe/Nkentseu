# nkentseu::math::NkRectT



`#include "NKMath/NkRectangle.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### nkentseu::math::NkRectT::

```cpp
union
```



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


