# nkentseu::math::NkUniformForceField



`#include "NKMath/NkIForceField.h"`

- Hérite de : NkIForceField

## Descriptions des propriétés

### force

```cpp
NkVec3f force =
```



## Descriptions des méthodes

### NkUniformForceField

```cpp
NkUniformForceField() = default
```



### NkUniformForceField

```cpp
explicit NkUniformForceField(const NkVec3f &f) noexcept
```



### Force

```cpp
NkVec3f Force(const NkVec3f &position, float32 time) const override
```


