# NkBits.h

`#include "NKCore/NkBits.h"`

## Types

- [nkentseu::NkBits](../nkentseu-nkbits/index.md)

## Fonctions

### NK_CTZ32

```cpp
static nkentseu::nk_uint32 NK_CTZ32(nkentseu::nk_uint32 x)
```

Compte les zéros consécutifs depuis le bit de poids faible

### NK_CTZ64

```cpp
static nkentseu::nk_uint32 NK_CTZ64(nkentseu::nk_uint64 x)
```

Compte les zéros consécutifs depuis le bit de poids faible (64-bit)

### NK_CLZ32

```cpp
static nkentseu::nk_uint32 NK_CLZ32(nkentseu::nk_uint32 x)
```

Compte les zéros consécutifs depuis le bit de poids fort

### NK_CLZ64

```cpp
static nkentseu::nk_uint32 NK_CLZ64(nkentseu::nk_uint64 x)
```

Compte les zéros consécutifs depuis le bit de poids fort (64-bit)

## Macros

### NK_POPCOUNT32

```cpp
#define NK_POPCOUNT32(x)
```

Compte le nombre de bits à 1 dans un entier 32-bit

### NK_POPCOUNT64

```cpp
#define NK_POPCOUNT64(x)
```



### NK_BYTESWAP16

```cpp
#define NK_BYTESWAP16(x)
```

Inverse l'ordre des deux octets d'une valeur 16-bit

### NK_BYTESWAP32

```cpp
#define NK_BYTESWAP32(x)
```



### NK_BYTESWAP64

```cpp
#define NK_BYTESWAP64(x)
```



