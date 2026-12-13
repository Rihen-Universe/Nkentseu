# nkentseu::NkBits

Classe utilitaire pour manipulation avancée de bits

`#include "NKCore/NkBits.h"`


## Tutoriels

- Ton premier programme avec NKCore
- NKCore : les types et les outils de base
- Les exemples de NKCore

## Descriptions des méthodes

### CountBits

```cpp
template <typename T> static nk_int32 CountBits(T value)
```

Compte le nombre de bits à 1 (population count / popcount)

### CountTrailingZeros

```cpp
template <typename T> static nk_int32 CountTrailingZeros(T value)
```

Compte les zéros consécutifs depuis le bit de poids faible

### CountLeadingZeros

```cpp
template <typename T> static nk_int32 CountLeadingZeros(T value)
```

Compte les zéros consécutifs depuis le bit de poids fort

### FindFirstSet

```cpp
template <typename T> static nk_int32 FindFirstSet(T value)
```

Trouve l'index du premier bit à 1 depuis la droite

### FindLastSet

```cpp
template <typename T> static nk_int32 FindLastSet(T value)
```

Trouve l'index du dernier bit à 1 depuis la gauche

### RotateLeft

```cpp
template <typename T> static T RotateLeft(T value, nk_int32 shift)
```

Rotation circulaire gauche (rotate left / rol)

### RotateRight

```cpp
template <typename T> static T RotateRight(T value, nk_int32 shift)
```

Rotation circulaire droite (rotate right / ror)

### ByteSwap16

```cpp
static nkentseu::nk_uint16 ByteSwap16(nkentseu::nk_uint16 value)
```

Inverse l'ordre des octets d'une valeur 16-bit

### ByteSwap32

```cpp
static nkentseu::nk_uint32 ByteSwap32(nkentseu::nk_uint32 value)
```

Inverse l'ordre des octets d'une valeur 32-bit

### ByteSwap64

```cpp
static nkentseu::nk_uint64 ByteSwap64(nkentseu::nk_uint64 value)
```

Inverse l'ordre des octets d'une valeur 64-bit

### IsPowerOfTwo

```cpp
template <typename T> static nk_bool IsPowerOfTwo(T value)
```

Vérifie si une valeur est une puissance de deux exacte

### NextPowerOfTwo

```cpp
static nkentseu::nk_uint32 NextPowerOfTwo(nkentseu::nk_uint32 value)
```

Arrondit vers le haut à la prochaine puissance de 2 (32-bit)

### NextPowerOfTwo

```cpp
static nkentseu::nk_uint64 NextPowerOfTwo(nkentseu::nk_uint64 value)
```

Arrondit vers le haut à la prochaine puissance de 2 (64-bit)

### Log2

```cpp
template <typename T> static nk_int32 Log2(T value)
```

Calcule le logarithme base 2 d'une puissance de 2

### ExtractBits

```cpp
template <typename T> static T ExtractBits(T value, nk_int32 position, nk_int32 count)
```

Extrait un champ de bits contiguous d'une valeur

### InsertBits

```cpp
template <typename T> static T InsertBits(T dest, T src, nk_int32 position, nk_int32 count)
```

Insère un champ de bits dans une valeur destination

### ReverseBits

```cpp
template <typename T> static T ReverseBits(T value)
```

Inverse l'ordre de tous les bits d'une valeur (bit-reversal)

### ReverseBytes

```cpp
template <typename T> static T ReverseBytes(T value)
```

Inverse l'ordre des octets d'une valeur (byte-reversal)
