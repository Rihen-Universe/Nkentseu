# nkentseu::NkBits

Utility class for advanced bit manipulation

`#include "NKCore/NkBits.h"`


## Tutorials

- Your first program with NKCore
- NKCore: the basic types and tools
- The NKCore examples

## Method descriptions

### CountBits

```cpp
template <typename T> static nk_int32 CountBits(T value)
```

Counts the bits set to 1 (population count)

### CountTrailingZeros

```cpp
template <typename T> static nk_int32 CountTrailingZeros(T value)
```

Counts the consecutive zeros from the lowest bit

### CountLeadingZeros

```cpp
template <typename T> static nk_int32 CountLeadingZeros(T value)
```

Counts the consecutive zeros from the highest bit

### FindFirstSet

```cpp
template <typename T> static nk_int32 FindFirstSet(T value)
```

Finds the index of the first bit set to 1, from the right

### FindLastSet

```cpp
template <typename T> static nk_int32 FindLastSet(T value)
```

Finds the index of the last bit set to 1, from the left

### RotateLeft

```cpp
template <typename T> static T RotateLeft(T value, nk_int32 shift)
```

Circular rotation to the left (rotate left)

### RotateRight

```cpp
template <typename T> static T RotateRight(T value, nk_int32 shift)
```

Circular rotation to the right (rotate right)

### ByteSwap16

```cpp
static nkentseu::nk_uint16 ByteSwap16(nkentseu::nk_uint16 value)
```

Reverses the order of the bytes of a 16-bit value

### ByteSwap32

```cpp
static nkentseu::nk_uint32 ByteSwap32(nkentseu::nk_uint32 value)
```

Reverses the order of the bytes of a 32-bit value

### ByteSwap64

```cpp
static nkentseu::nk_uint64 ByteSwap64(nkentseu::nk_uint64 value)
```

Reverses the order of the bytes of a 64-bit value

### IsPowerOfTwo

```cpp
template <typename T> static nk_bool IsPowerOfTwo(T value)
```

Tells whether a value is exactly a power of two

### NextPowerOfTwo

```cpp
static nkentseu::nk_uint32 NextPowerOfTwo(nkentseu::nk_uint32 value)
```

Rounds up to the next power of 2 (32-bit)

### NextPowerOfTwo

```cpp
static nkentseu::nk_uint64 NextPowerOfTwo(nkentseu::nk_uint64 value)
```

Rounds up to the next power of 2 (64-bit)

### Log2

```cpp
template <typename T> static nk_int32 Log2(T value)
```

Computes the base 2 logarithm of a power of 2

### ExtractBits

```cpp
template <typename T> static T ExtractBits(T value, nk_int32 position, nk_int32 count)
```

Extracts a contiguous field of bits from a value

### InsertBits

```cpp
template <typename T> static T InsertBits(T dest, T src, nk_int32 position, nk_int32 count)
```

Inserts a field of bits into a destination value

### ReverseBits

```cpp
template <typename T> static T ReverseBits(T value)
```

Reverses the order of all the bits of a value

### ReverseBytes

```cpp
template <typename T> static T ReverseBytes(T value)
```

Reverses the order of the bytes of a value
