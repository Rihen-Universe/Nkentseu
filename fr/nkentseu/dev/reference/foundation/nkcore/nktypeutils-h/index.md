# NkTypeUtils.h

`#include "NKCore/NkTypeUtils.h"`

## Fonctions

### operator""_u8

```cpp
constexpr nk_uint8 operator""_u8(unsigned long long val) noexcept
```



### operator""_u16

```cpp
constexpr nk_uint16 operator""_u16(unsigned long long val) noexcept
```



### operator""_u32

```cpp
constexpr nk_uint32 operator""_u32(unsigned long long val) noexcept
```



### operator""_u64

```cpp
constexpr nk_uint64 operator""_u64(unsigned long long val) noexcept
```



### operator""_i8

```cpp
constexpr nk_int8 operator""_i8(unsigned long long val) noexcept
```



### operator""_i16

```cpp
constexpr nk_int16 operator""_i16(unsigned long long val) noexcept
```



### operator""_i32

```cpp
constexpr nk_int32 operator""_i32(unsigned long long val) noexcept
```



### operator""_i64

```cpp
constexpr nk_int64 operator""_i64(unsigned long long val) noexcept
```



### operator""_f32

```cpp
constexpr nk_float32 operator""_f32(long double val) noexcept
```



### operator""_f64

```cpp
constexpr nk_float64 operator""_f64(long double val) noexcept
```



### operator""_f80

```cpp
constexpr nk_float80 operator""_f80(long double val) noexcept
```



### operator""_b32

```cpp
constexpr nk_bool32 operator""_b32(unsigned long long val) noexcept
```



### operator""_cb

```cpp
constexpr nk_char operator""_cb(char c) noexcept
```



### operator""_c8

```cpp
constexpr nk_char8 operator""_c8(char c) noexcept
```



### operator""_c16

```cpp
constexpr nk_char16 operator""_c16(unsigned long long val) noexcept
```



### operator""_c32

```cpp
constexpr nk_char32 operator""_c32(unsigned long long val) noexcept
```



### operator""_cw

```cpp
constexpr nk_wchar operator""_cw(nk_wchar val) noexcept
```



### operator""_u128

```cpp
constexpr nk_uint128 operator""_u128(unsigned long long val) noexcept
```



### operator""_i128

```cpp
constexpr nk_int128 operator""_i128(unsigned long long val) noexcept
```



### operator""_b

```cpp
constexpr Byte operator""_b(unsigned long long v) noexcept
```



### NkToHandle

```cpp
template <typename T> inline core::NkHandle NkToHandle(T *ptr) noexcept
```

Convertit un pointeur en handle opaque.

### NkFromHandle

```cpp
template <typename T> inline T *NkFromHandle(core::NkHandle handle) noexcept
```

Convertit un handle opaque en pointeur typé.

### NkSafeCast

```cpp
template <typename To, typename From> inline To NkSafeCast(From value) noexcept
```

Cast sécurisé (static_cast typé).

## Variables

### NKENTSEU_BIT_MASK_8

```cpp
constexpr nk_uint8 NKENTSEU_BIT_MASK_8 = 0xFF
```



### NKENTSEU_BIT_MASK_32

```cpp
constexpr nk_uint32 NKENTSEU_BIT_MASK_32 = 0xFFFFFFFFu
```



### NKENTSEU_BIT_SHIFT

```cpp
constexpr nk_uint8 NKENTSEU_BIT_SHIFT = 3
```



## Macros

### NK_BIT

```cpp
#define NK_BIT(x)
```

Crée un masque de bit à la position x (64-bit). @example NK_BIT(3) -> 0x08

### NK_ALIGN_UP

```cpp
#define NK_ALIGN_UP(x, a)
```

Aligne x vers le haut sur l'alignement a (puissance de 2).

### NK_ALIGN_DOWN

```cpp
#define NK_ALIGN_DOWN(x, a)
```

Aligne x vers le bas sur l'alignement a (puissance de 2).

### NK_STR_BOOL

```cpp
#define NK_STR_BOOL(b)
```

Convertit un booléen en chaîne "True"/"False".

### NK_ARRAY_SIZE

```cpp
#define NK_ARRAY_SIZE(a)
```

Nombre d'éléments d'un tableau statique. @warning Tableaux statiques uniquement.

### NK_SET_BIT

```cpp
#define NK_SET_BIT(x, b)
```

Met le bit b à 1 dans x.

### NK_CLEAR_BIT

```cpp
#define NK_CLEAR_BIT(x, b)
```

Met le bit b à 0 dans x.

### NK_TEST_BIT

```cpp
#define NK_TEST_BIT(x, b)
```

Retourne true si le bit b est à 1 dans x.

### NK_TOGGLE_BIT

```cpp
#define NK_TOGGLE_BIT(val, bit)
```

Inverse le bit b dans val.

### NK_IS_ALIGNED

```cpp
#define NK_IS_ALIGNED(n, align)
```

Vérifie si n est aligné sur align (puissance de 2).

### NK_OFFSET_OF

```cpp
#define NK_OFFSET_OF(type, member)
```



### NK_CONTAINER_OF

```cpp
#define NK_CONTAINER_OF(ptr, type, member)
```

Pointeur du conteneur depuis un pointeur membre (technique Linux kernel).

### NK_SAFE_CAST_TO_U8

```cpp
#define NK_SAFE_CAST_TO_U8(x)
```



### NK_SAFE_CAST_TO_U16

```cpp
#define NK_SAFE_CAST_TO_U16(x)
```



### NK_SAFE_CAST_TO_U32

```cpp
#define NK_SAFE_CAST_TO_U32(x)
```



### NK_SAFE_CAST_TO_U64

```cpp
#define NK_SAFE_CAST_TO_U64(x)
```



### NK_SAFE_CAST_TO_I8

```cpp
#define NK_SAFE_CAST_TO_I8(x)
```



### NK_SAFE_CAST_TO_I16

```cpp
#define NK_SAFE_CAST_TO_I16(x)
```



### NK_SAFE_CAST_TO_I32

```cpp
#define NK_SAFE_CAST_TO_I32(x)
```



### NK_SAFE_CAST_TO_I64

```cpp
#define NK_SAFE_CAST_TO_I64(x)
```



### NK_LITERAL

```cpp
#define NK_LITERAL(CharT, str)
```

Sélectionne le préfixe de littéral selon le type CharT.

### NK_CONST_CHAR

```cpp
#define NK_CONST_CHAR(type, str)
```



### NK_CONST_CHAR8

```cpp
#define NK_CONST_CHAR8(str)
```



### NK_CONST_CHAR16

```cpp
#define NK_CONST_CHAR16(str)
```



### NK_CONST_CHAR32

```cpp
#define NK_CONST_CHAR32(str)
```



### NK_CONST_WCHAR

```cpp
#define NK_CONST_WCHAR(str)
```



### NK_CONST_NK_CHAR

```cpp
#define NK_CONST_NK_CHAR(str)
```



### NK_STATIC_CAST

```cpp
#define NK_STATIC_CAST(type, value)
```

static_cast<type>(value)

### NK_REINTERPRET_CAST

```cpp
#define NK_REINTERPRET_CAST(type, value)
```

reinterpret_cast<type>(value)

### NK_CONST_CAST

```cpp
#define NK_CONST_CAST(type, value)
```

const_cast<type>(value)

### NK_C_CAST

```cpp
#define NK_C_CAST(type, value)
```

Cast C ((type)(value)) - déconseillé.

### NK_DYNAMIC_CAST

```cpp
#define NK_DYNAMIC_CAST(type, value)
```



### NK_STATIC_ASSERT

```cpp
#define NK_STATIC_ASSERT(name, cond, msg)
```



