# nkentseu::numtext::NkDecimalExpansion



`#include "NKCore/Text/NkNumberToText.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### intDigits

```cpp
char intDigits[kMaxIntDigits + 8u]
```



### intCount

```cpp
uint32 intCount = 0u
```



### frac

```cpp
NkBigUInt frac
```



### k

```cpp
unsigned k = 0u
```



### Init

```cpp
void Init(uint64 mant, int exp2)
```



### NextFracDigit

```cpp
unsigned NextFracDigit()
```



### FracIsZero

```cpp
bool FracIsZero() const
```



### FracVsHalf

```cpp
int FracVsHalf() const
```

Reste fractionnaire compare a 1/2 : -1, 0 (egalite exacte), +1
