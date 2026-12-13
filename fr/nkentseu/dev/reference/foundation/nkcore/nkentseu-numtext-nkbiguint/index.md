# nkentseu::numtext::NkBigUInt



`#include "NKCore/Text/NkNumberToText.h"`


## Descriptions des propriétés

### limb

```cpp
uint32 limb[kMaxLimbs]
```



### n

```cpp
uint32 n
```



## Descriptions des méthodes

### NkBigUInt

```cpp
NkBigUInt()
```



### IsZero

```cpp
bool IsZero() const
```



### Normalize

```cpp
void Normalize()
```



### SetU64

```cpp
void SetU64(uint64 v)
```



### ShiftLeft

```cpp
void ShiftLeft(unsigned bits)
```

*= 2^bits

### MulSmall

```cpp
void MulSmall(uint32 m)
```

*= m (m petit)

### DivSmall

```cpp
uint32 DivSmall(uint32 d)
```

/= d (d petit), rend le reste

### TestBit

```cpp
bool TestBit(unsigned i) const
```



### AnyBitBelow

```cpp
bool AnyBitBelow(unsigned i) const
```

Un bit a 1 parmi [0, i) ?

### ExtractAbove

```cpp
unsigned ExtractAbove(unsigned k)
```

Rend la valeur des bits >= k (supposee < 16) et les efface.

### ToDecimal

```cpp
usize ToDecimal(char *out)
```

Ecrit la valeur en decimal (poids fort d'abord), rend le nombre de chiffres. Detruit la valeur. Zero -> aucun chiffre.

## Descriptions des constantes

### kMaxLimbs

```cpp
static constexpr uint32 kMaxLimbs = 40u
```


