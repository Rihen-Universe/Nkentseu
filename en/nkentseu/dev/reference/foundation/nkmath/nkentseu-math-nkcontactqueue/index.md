# nkentseu::math::NkContactQueue



`#include "NKMath/NkContactEvent.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### Reserve

```cpp
void Reserve(uint32 capacity)
```



### Clear

```cpp
void Clear() noexcept
```



### Push

```cpp
bool Push(const NkContactEvent &e)
```



### Count

```cpp
uint32 Count() const noexcept
```



### Dropped

```cpp
uint32 Dropped() const noexcept
```



### Total

```cpp
uint32 Total() const noexcept
```



### Capacity

```cpp
uint32 Capacity() const noexcept
```



### Overflowed

```cpp
bool Overflowed() const noexcept
```



### Data

```cpp
const NkContactEvent *Data() const noexcept
```



### operator[]

```cpp
const NkContactEvent &operator[](uint32 i) const noexcept
```


