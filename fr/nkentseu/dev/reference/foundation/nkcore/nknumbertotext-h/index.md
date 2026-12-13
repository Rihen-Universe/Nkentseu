# NkNumberToText.h

`#include "NKCore/Text/NkNumberToText.h"`

## Types

- [nkentseu::numtext::NkCharSink](../nkentseu-numtext-nkcharsink/index.md)
- [nkentseu::numtext::NkNumSpec](../nkentseu-numtext-nknumspec/index.md)
- [nkentseu::numtext::NkBigUInt](../nkentseu-numtext-nkbiguint/index.md)
- [nkentseu::numtext::NkDoubleBits](../nkentseu-numtext-nkdoublebits/index.md)
- [nkentseu::numtext::NkDecimalExpansion](../nkentseu-numtext-nkdecimalexpansion/index.md)

## Fonctions

### NkCStrLen

```cpp
inline usize NkCStrLen(const char *s)
```



### NkUIntToDigits

```cpp
inline usize NkUIntToDigits(uint64 v, unsigned base, bool upper, char *out)
```

Ecrit les chiffres de v en base `base` (2..16), poids fort d'abord, sans terminateur. `out` doit avoir au moins 64 octets. v == 0 -> "0".

### NkEmitInteger

```cpp
template <typename Sink> void NkEmitInteger(Sink &out, const NkNumSpec &sp, bool negative, uint64 mag)
```

Emet un entier avec la semantique printf complete.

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

Arrondit d[0..n) selon le reste r (-1/0/+1). Rend vrai si la retenue est sortie par la gauche (les chiffres valent alors tous '0' et il faut prefixer un '1').

### NkFixedBody

```cpp
inline usize NkFixedBody(const NkDoubleBits &b, int prec, bool alt, char *out)
```

%f : `out` doit avoir kBodyMax octets ; rend la longueur.

### NkExpBody

```cpp
inline usize NkExpBody(const NkDoubleBits &b, int prec, bool alt, bool upper, char *out, int *expOut)
```

%e : rend la longueur ; `expOut` recoit l'exposant decimal APRES arrondi.

### NkGeneralBody

```cpp
inline usize NkGeneralBody(const NkDoubleBits &b, int prec, bool alt, bool upper, char *out)
```

%g : rend la longueur.

### NkHexBody

```cpp
inline usize NkHexBody(const NkDoubleBits &b, int prec, bool alt, bool upper, char *out)
```

%a : hexadecimal flottant (0x1.8p+1). Rend la longueur.

### NkFloatBody

```cpp
inline usize NkFloatBody(const NkDoubleBits &b, char conv, int prec, bool alt, char *out)
```

Corps d'un flottant fini selon la conversion (f F e E g G a A). Signe et largeur exclus. `out` doit avoir kBodyMax octets.

### NkFloatBodyAny

```cpp
inline usize NkFloatBodyAny(const NkDoubleBits &b, char conv, int prec, bool alt, char *out)
```

Corps d'un flottant QUELCONQUE (inf / nan compris), sans signe.

### NkEmitFloat

```cpp
template <typename Sink> void NkEmitFloat(Sink &out, const NkNumSpec &sp, double v)
```

Emet un flottant avec la semantique printf complete.

### NkEmitPointer

```cpp
template <typename Sink> void NkEmitPointer(Sink &out, const NkNumSpec &sp, uintptr p)
```

Emet un pointeur : « 0x » + hexadecimal minimal (nullptr -> 0x0). Choix delibere, identique sur toutes les plateformes (la CRT MinGW imprime 16 chiffres sans prefixe, glibc « 0x… » ou « (nil) »).

## Variables

### kMaxIntDigits

```cpp
constexpr uint32 kMaxIntDigits = 310u
```

Chiffres decimaux maximum de la partie entiere d'un double (2^1024 ~ 1,8e308).

### kMaxPrecision

```cpp
constexpr uint32 kMaxPrecision = 1100u
```

Precision maximale GENEREE. Au-dela, les chiffres sont des zeros exacts (un double a au plus 1074 chiffres fractionnaires non nuls) : on les ajoute sans les calculer.

### kBodyMax

```cpp
constexpr uint32 kBodyMax = kMaxIntDigits + kMaxPrecision + 16u
```

Taille d'un tampon pouvant recevoir n'importe quel corps de flottant.

