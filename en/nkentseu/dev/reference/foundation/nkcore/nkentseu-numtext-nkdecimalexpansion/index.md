# nkentseu::numtext::NkDecimalExpansion



`#include "NKCore/Text/NkNumberToText.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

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

Fractional remainder compared with 1/2: -1, 0 (exactly equal), +1
