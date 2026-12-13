# nkentseu::numtext::NkBigUInt



`#include "NKCore/Text/NkNumberToText.h"`


## Property descriptions

### limb

```cpp
uint32 limb[kMaxLimbs]
```



### n

```cpp
uint32 n
```



## Method descriptions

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

*= m (m small)

### DivSmall

```cpp
uint32 DivSmall(uint32 d)
```

/= d (d small), returns the remainder

### TestBit

```cpp
bool TestBit(unsigned i) const
```



### AnyBitBelow

```cpp
bool AnyBitBelow(unsigned i) const
```

Is one bit among [0, i) set to 1?

### ExtractAbove

```cpp
unsigned ExtractAbove(unsigned k)
```

Returns the value of the bits >= k (assumed < 16) and clears them.

### ToDecimal

```cpp
usize ToDecimal(char *out)
```

Writes the value in decimal (most significant first), returns the number of digits. Destroys the value. Zero gives no digit.

## Constant descriptions

### kMaxLimbs

```cpp
static constexpr uint32 kMaxLimbs = 40u
```


