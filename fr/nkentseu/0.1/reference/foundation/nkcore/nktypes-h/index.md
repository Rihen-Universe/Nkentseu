# NkTypes.h

`#include "NKCore/NkTypes.h"`

## Types

- [nkentseu::Byte](../nkentseu-byte/index.md)

## Fonctions

### SafeConstCast

```cpp
template <typename T> T *SafeConstCast(ConstVoidPtr ptr) noexcept
```

Conversion sécurisée de ConstVoidPtr vers T*

### NkSafeCast

```cpp
template <typename T> T *NkSafeCast(VoidPtr ptr) noexcept
```

Conversion sécurisée de VoidPtr vers T*

## Alias

### int8

```cpp
using int8 = signed char
```

Entier signé 8 bits

### uint8

```cpp
using uint8 = unsigned char
```

Entier non signé 8 bits

### uintl32

```cpp
using uintl32 = unsigned long int
```

Entier non signé 32 bits (alias pour unsigned long)

### int16

```cpp
using int16 = short
```



### uint16

```cpp
using uint16 = unsigned short
```



### int32

```cpp
using int32 = int
```



### uint32

```cpp
using uint32 = unsigned int
```



### int64

```cpp
using int64 = long long
```



### uint64

```cpp
using uint64 = unsigned long long
```



### int128

```cpp
using int128 = __int128_t
```

Entier signé 128 bits (natif GCC/Clang)

### uint128

```cpp
using uint128 = __uint128_t
```

Entier non signé 128 bits (natif GCC/Clang)

### float32

```cpp
using float32 = float
```

Flottant simple précision (32 bits, IEEE 754)

### float64

```cpp
using float64 = double
```

Flottant double précision (64 bits, IEEE 754)

### float80

```cpp
using float80 = long double
```

Flottant précision étendue (80+ bits, dépend de la plateforme)

### Char

```cpp
using Char = char
```

Type de caractère par défaut du framework

### char8

```cpp
using char8 = char8_t
```

Caractère UTF-8 (C++20 char8_t)

### char16

```cpp
using char16 = char16_t
```

Caractère UTF-16 (C++20 char16_t)

### char32

```cpp
using char32 = char32_t
```

Caractère UTF-32 (C++20 char32_t)

### wchar

```cpp
using wchar = wchar_t
```



### Bool

```cpp
using Bool = bool
```



### Boolean

```cpp
using Boolean = uint8
```

Booléen stocké sur 8 bits (0 = false, 1 = true)

### bool32

```cpp
using bool32 = int32
```

Booléen stocké sur 32 bits (pour alignement mémoire)

### PTR

```cpp
using PTR = void *
```

Pointeur générique vers void

### ConstBytePtr

```cpp
using ConstBytePtr = const uint8 *
```

Pointeur constant vers uint8

### ConstVoidPtr

```cpp
using ConstVoidPtr = const void *
```

Pointeur constant vers void

### BytePtr

```cpp
using BytePtr = uint8 *
```

Pointeur mutable vers uint8

### VoidPtr

```cpp
using VoidPtr = void *
```

Pointeur mutable vers void

### UPTR

```cpp
using UPTR = unsigned long long int
```

Entier non signé capable de contenir un pointeur

### usize

```cpp
using usize = uint64
```

Taille non signée (alias pour uint64)

### ptrdiff

```cpp
using ptrdiff = int64
```



### usize_cpu

```cpp
using usize_cpu = NKENTSEU_ALIGN(8) uint64
```



### usize_gpu

```cpp
using usize_gpu = NKENTSEU_ALIGN(16) int64
```

Taille alignée pour opérations GPU/transfert

### intptr

```cpp
using intptr = int64
```



### uintptr

```cpp
using uintptr = uint64
```



### nk_int8

```cpp
using nk_int8 = int8
```



### nk_int16

```cpp
using nk_int16 = int16
```



### nk_int32

```cpp
using nk_int32 = int32
```



### nk_int64

```cpp
using nk_int64 = int64
```



### nk_int128

```cpp
using nk_int128 = int128
```



### nk_uint8

```cpp
using nk_uint8 = uint8
```



### nk_uint16

```cpp
using nk_uint16 = uint16
```



### nk_uint32

```cpp
using nk_uint32 = uint32
```



### nk_uint64

```cpp
using nk_uint64 = uint64
```



### nk_uint128

```cpp
using nk_uint128 = uint128
```



### nk_float32

```cpp
using nk_float32 = float32
```



### nk_float64

```cpp
using nk_float64 = float64
```



### nk_float80

```cpp
using nk_float80 = float80
```



### nk_size

```cpp
using nk_size = usize
```



### nk_ptrdiff

```cpp
using nk_ptrdiff = ptrdiff
```



### nk_intptr

```cpp
using nk_intptr = intptr
```



### nk_uintptr

```cpp
using nk_uintptr = uintptr
```



### nk_bool

```cpp
using nk_bool = Bool
```



### nk_boolean

```cpp
using nk_boolean = Boolean
```



### nk_bool8

```cpp
using nk_bool8 = uint8
```



### nk_bool32

```cpp
using nk_bool32 = bool32
```



### nk_char

```cpp
using nk_char = Char
```



### nk_char8

```cpp
using nk_char8 = char8
```



### nk_uchar

```cpp
using nk_uchar = unsigned char
```



### nk_char16

```cpp
using nk_char16 = char16
```



### nk_char32

```cpp
using nk_char32 = char32
```



### nk_wchar

```cpp
using nk_wchar = wchar
```



### nk_byte

```cpp
using nk_byte = uint8
```



### nk_sbyte

```cpp
using nk_sbyte = int8
```



### nk_ptr

```cpp
using nk_ptr = PTR
```



### nk_constbyteptr

```cpp
using nk_constbyteptr = ConstBytePtr
```



### nk_constvoidptr

```cpp
using nk_constvoidptr = ConstVoidPtr
```



### nk_byteptr

```cpp
using nk_byteptr = BytePtr
```



### nk_voidptr

```cpp
using nk_voidptr = VoidPtr
```



### nk_uptr

```cpp
using nk_uptr = UPTR
```



### nk_usize

```cpp
using nk_usize = usize
```



### i8

```cpp
using i8 = nk_int8
```



### i16

```cpp
using i16 = nk_int16
```



### i32

```cpp
using i32 = nk_int32
```



### i64

```cpp
using i64 = nk_int64
```



### i128

```cpp
using i128 = nk_int128
```



### u8

```cpp
using u8 = nk_uint8
```



### u16

```cpp
using u16 = nk_uint16
```



### u32

```cpp
using u32 = nk_uint32
```



### u64

```cpp
using u64 = nk_uint64
```



### u128

```cpp
using u128 = nk_uint128
```



### f32

```cpp
using f32 = nk_float32
```



### f64

```cpp
using f64 = nk_float64
```



### f80

```cpp
using f80 = nk_float80
```



### usize

```cpp
using usize = nk_size
```



### isize

```cpp
using isize = nk_ptrdiff
```



### NkHashValue

```cpp
using NkHashValue = uint64
```



### NkHash32

```cpp
using NkHash32 = uint32
```

Hash 32 bits explicite

### NkHash64

```cpp
using NkHash64 = uint64
```

Hash 64 bits explicite

### NkHandle

```cpp
using NkHandle = uintptr
```

Handle opaque pour références à des ressources

### NkID32

```cpp
using NkID32 = uint32
```

Identifiant unique 32 bits

### NkID64

```cpp
using NkID64 = uint64
```

Identifiant unique 64 bits

### NkReal

```cpp
using NkReal = float32
```



### NkRadians

```cpp
using NkRadians = NkReal
```

Angle exprimé en radians

### NkDegrees

```cpp
using NkDegrees = NkReal
```

Angle exprimé en degrés

## Variables

### True

```cpp
static constexpr Boolean True = 1
```



### False

```cpp
static constexpr Boolean False = 0
```



### INVALID_HANDLE

```cpp
constexpr NkHandle INVALID_HANDLE = 0
```

Valeur représentant un handle invalide

### INVALID_ID32

```cpp
constexpr NkID32 INVALID_ID32 = 0xFFFFFFFF
```

Valeur représentant un ID32 invalide

### INVALID_ID64

```cpp
constexpr NkID64 INVALID_ID64 = 0xFFFFFFFFFFFFFFFF
```

Valeur représentant un ID64 invalide

## Macros

### NKENTSEU_HAS_STDINT

```cpp
#define NKENTSEU_HAS_STDINT
```

Indicateur de disponibilité de <stdint.h>

### NKENTSEU_INT128_AVAILABLE

```cpp
#define NKENTSEU_INT128_AVAILABLE
```

Indicateur de disponibilité des entiers 128 bits natifs

### True

```cpp
#define True
```

Constante true pour le type Boolean

### False

```cpp
#define False
```

Constante false pour le type Boolean

### NKENTSEU_INT8_MIN

```cpp
#define NKENTSEU_INT8_MIN
```



### NKENTSEU_INT8_MAX

```cpp
#define NKENTSEU_INT8_MAX
```



### NKENTSEU_UINT8_MAX

```cpp
#define NKENTSEU_UINT8_MAX
```



### NKENTSEU_INT16_MIN

```cpp
#define NKENTSEU_INT16_MIN
```



### NKENTSEU_INT16_MAX

```cpp
#define NKENTSEU_INT16_MAX
```



### NKENTSEU_UINT16_MAX

```cpp
#define NKENTSEU_UINT16_MAX
```



### NKENTSEU_INT32_MIN

```cpp
#define NKENTSEU_INT32_MIN
```



### NKENTSEU_INT32_MAX

```cpp
#define NKENTSEU_INT32_MAX
```



### NKENTSEU_UINT32_MAX

```cpp
#define NKENTSEU_UINT32_MAX
```



### NKENTSEU_INT64_MIN

```cpp
#define NKENTSEU_INT64_MIN
```



### NKENTSEU_INT64_MAX

```cpp
#define NKENTSEU_INT64_MAX
```



### NKENTSEU_UINT64_MAX

```cpp
#define NKENTSEU_UINT64_MAX
```



### NKENTSEU_FLOAT32_MIN

```cpp
#define NKENTSEU_FLOAT32_MIN
```



### NKENTSEU_FLOAT32_MAX

```cpp
#define NKENTSEU_FLOAT32_MAX
```



### NKENTSEU_FLOAT64_MIN

```cpp
#define NKENTSEU_FLOAT64_MIN
```



### NKENTSEU_FLOAT64_MAX

```cpp
#define NKENTSEU_FLOAT64_MAX
```



### NKENTSEU_SIZE_MAX

```cpp
#define NKENTSEU_SIZE_MAX
```



### NKENTSEU_MAX_UINT8

```cpp
#define NKENTSEU_MAX_UINT8
```



### NKENTSEU_MAX_INT8

```cpp
#define NKENTSEU_MAX_INT8
```



### NKENTSEU_MIN_INT8

```cpp
#define NKENTSEU_MIN_INT8
```



### NKENTSEU_MAX_UINT16

```cpp
#define NKENTSEU_MAX_UINT16
```



### NKENTSEU_MAX_INT16

```cpp
#define NKENTSEU_MAX_INT16
```



### NKENTSEU_MIN_INT16

```cpp
#define NKENTSEU_MIN_INT16
```



### NKENTSEU_MAX_UINT32

```cpp
#define NKENTSEU_MAX_UINT32
```



### NKENTSEU_MAX_INT32

```cpp
#define NKENTSEU_MAX_INT32
```



### NKENTSEU_MIN_INT32

```cpp
#define NKENTSEU_MIN_INT32
```



### NKENTSEU_MAX_UINT64

```cpp
#define NKENTSEU_MAX_UINT64
```



### NKENTSEU_MAX_INT64

```cpp
#define NKENTSEU_MAX_INT64
```



### NKENTSEU_MIN_INT64

```cpp
#define NKENTSEU_MIN_INT64
```



### NKENTSEU_MAX_FLOAT32

```cpp
#define NKENTSEU_MAX_FLOAT32
```



### NKENTSEU_MIN_FLOAT32

```cpp
#define NKENTSEU_MIN_FLOAT32
```



### NKENTSEU_MAX_FLOAT64

```cpp
#define NKENTSEU_MAX_FLOAT64
```



### NKENTSEU_MIN_FLOAT64

```cpp
#define NKENTSEU_MIN_FLOAT64
```



### NKENTSEU_MAX_FLOAT80

```cpp
#define NKENTSEU_MAX_FLOAT80
```



### NKENTSEU_MIN_FLOAT80

```cpp
#define NKENTSEU_MIN_FLOAT80
```



### NK_NULL

```cpp
#define NK_NULL
```

Macro pour le pointeur nul portable

### NKENTSEU_INVALID_SIZE

```cpp
#define NKENTSEU_INVALID_SIZE
```

Valeur invalide pour nk_size

### NKENTSEU_INVALID_INDEX

```cpp
#define NKENTSEU_INVALID_INDEX
```

Valeur invalide pour les indices

### NKENTSEU_INVALID_ID

```cpp
#define NKENTSEU_INVALID_ID
```

Identifiant invalide générique (64-bit)

### NKENTSEU_INVALID_ID_UINT64

```cpp
#define NKENTSEU_INVALID_ID_UINT64
```

Alias pour NKENTSEU_INVALID_ID

### NKENTSEU_INVALID_ID_UINT32

```cpp
#define NKENTSEU_INVALID_ID_UINT32
```

Identifiant invalide 32-bit

### NKENTSEU_INVALID_ID_UINT16

```cpp
#define NKENTSEU_INVALID_ID_UINT16
```

Identifiant invalide 16-bit

### NKENTSEU_INVALID_ID_UINT8

```cpp
#define NKENTSEU_INVALID_ID_UINT8
```

Identifiant invalide 8-bit

### NKENTSEU_USIZE_MAX

```cpp
#define NKENTSEU_USIZE_MAX
```

Valeur maximale pour usize

### INVALID_HANDLE

```cpp
#define INVALID_HANDLE
```

Valeur représentant un handle invalide

### INVALID_ID32

```cpp
#define INVALID_ID32
```

Valeur représentant un ID32 invalide

### INVALID_ID64

```cpp
#define INVALID_ID64
```

Valeur représentant un ID64 invalide

