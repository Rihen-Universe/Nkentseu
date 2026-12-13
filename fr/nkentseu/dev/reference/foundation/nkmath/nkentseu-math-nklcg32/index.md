# nkentseu::math::NkLcg32



`#include "NKMath/NkRandom.h"`


## Tutoriels

- Ton premier programme avec NKMath
- NKMath : les vecteurs, les matrices et les calculs
- Unkeny : les événements du jeu en détail (référence)
- Les exemples de NKMath

## Descriptions des méthodes

### NkLcg32

```cpp
explicit NkLcg32(uint32 graine = 1u) noexcept
```



### Seed

```cpp
void Seed(uint32 graine) noexcept
```

Reprend la suite depuis une graine (rejoue la meme sequence).

### State

```cpp
uint32 State() const noexcept
```

Etat courant (pour sauvegarder et reprendre une sequence).

### NextUInt32

```cpp
uint32 NextUInt32() noexcept
```

Valeur suivante sur 32 bits.

### NextFloat32

```cpp
float32 NextFloat32() noexcept
```

Flottant uniforme dans [0, 1[ (24 bits hauts, exactement representables).

### NextFloat32

```cpp
float32 NextFloat32(float32 min, float32 max) noexcept
```

Flottant uniforme dans [min, max[.

### NextUInt32

```cpp
uint32 NextUInt32(uint32 borne) noexcept
```

Entier dans [0, borne[ (borne > 0), sur les bits hauts.
