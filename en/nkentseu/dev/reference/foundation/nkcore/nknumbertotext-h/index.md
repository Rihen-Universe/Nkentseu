# NkNumberToText.h

`#include "NKCore/Text/NkNumberToText.h"`

## Types

- [nkentseu::numtext::NkCharSink](../nkentseu-numtext-nkcharsink/index.md)
- [nkentseu::numtext::NkNumSpec](../nkentseu-numtext-nknumspec/index.md)
- [nkentseu::numtext::NkBigUInt](../nkentseu-numtext-nkbiguint/index.md)
- [nkentseu::numtext::NkDoubleBits](../nkentseu-numtext-nkdoublebits/index.md)
- [nkentseu::numtext::NkDecimalExpansion](../nkentseu-numtext-nkdecimalexpansion/index.md)

## Functions

### NkCStrLen

```cpp
inline usize NkCStrLen(const char *s)
```



### NkUIntToDigits

```cpp
inline usize NkUIntToDigits(uint64 v, unsigned base, bool upper, char *out)
```

Writes the digits of v in base `base` (2..16), most significant first, with no terminator. `out` must have at least 64 bytes. v == 0 gives "0".

### NkEmitInteger

```cpp
template <typename Sink> void NkEmitInteger(Sink &out, const NkNumSpec &sp, bool negative, uint64 mag)
```

Emits an integer with the full printf semantics.

### NkEmitText

```cpp
template <typename Sink> void NkEmitText(Sink &out, const NkNumSpec &sp, const char *s, usize len)
```



### NkDecompose

```cpp
inline NkDoubleBits NkDecompose(double d)
```



### NkRoundDigits

```cpp
inline bool NkRoundDigits(char *d, usize n, int r)
```

Rounds d[0..n) according to the remainder r (-1/0/+1). Returns true if the carry came out on the left (all the digits are then '0' and you must put a '1' in front).

### NkFixedBody

```cpp
inline usize NkFixedBody(const NkDoubleBits &b, int prec, bool alt, char *out)
```

%f: `out` must have kBodyMax bytes; returns the length.

### NkExpBody

```cpp
inline usize NkExpBody(const NkDoubleBits &b, int prec, bool alt, bool upper, char *out, int *expOut)
```

%e: returns the length; `expOut` receives the decimal exponent AFTER rounding.

### NkGeneralBody

```cpp
inline usize NkGeneralBody(const NkDoubleBits &b, int prec, bool alt, bool upper, char *out)
```

%g: returns the length.

### NkHexBody

```cpp
inline usize NkHexBody(const NkDoubleBits &b, int prec, bool alt, bool upper, char *out)
```

%a: hexadecimal float (0x1.8p+1). Returns the length.

### NkFloatBody

```cpp
inline usize NkFloatBody(const NkDoubleBits &b, char conv, int prec, bool alt, char *out)
```

Body of a finite float for a conversion (f F e E g G a A). Sign and width excluded. `out` must have kBodyMax bytes.

### NkFloatBodyAny

```cpp
inline usize NkFloatBodyAny(const NkDoubleBits &b, char conv, int prec, bool alt, char *out)
```

Body of ANY float (inf and nan included), without the sign.

### NkEmitFloat

```cpp
template <typename Sink> void NkEmitFloat(Sink &out, const NkNumSpec &sp, double v)
```

Emits a float with the full printf semantics.

### NkEmitPointer

```cpp
template <typename Sink> void NkEmitPointer(Sink &out, const NkNumSpec &sp, uintptr p)
```

Emits a pointer: "0x" and the shortest hexadecimal (nullptr gives 0x0). A deliberate choice, the same on every platform (the MinGW CRT prints 16 digits without a prefix, glibc prints "0x..." or "(nil)").

## Variables

### kMaxIntDigits

```cpp
constexpr uint32 kMaxIntDigits = 310u
```

Maximum decimal digits of the integer part of a double (2^1024 is about 1.8e308).

### kMaxPrecision

```cpp
constexpr uint32 kMaxPrecision = 1100u
```

Maximum precision that is GENERATED. Beyond it, the digits are exact zeros (a double has at most 1074 non-zero fractional digits): they are added without being computed.

### kBodyMax

```cpp
constexpr uint32 kBodyMax = kMaxIntDigits + kMaxPrecision + 16u
```

Size of a buffer that can receive any float body.

