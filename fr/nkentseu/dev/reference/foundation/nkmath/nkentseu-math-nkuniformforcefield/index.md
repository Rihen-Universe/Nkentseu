# nkentseu::math::NkUniformForceField



`#include "NKMath/NkIForceField.h"`

## Hiérarchie

- Classes de base : NkIForceField
- Classes dérivées : aucune

## Membres

### force

```cpp
NkVec3f force =
```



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


