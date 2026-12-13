# NkASCII.h

`#include "NKContainers/String/Encoding/NkASCII.h"`

## Fonctions

### NkIsASCII

```cpp
bool NkIsASCII(char ch) noexcept
```

Vérifie si un caractère appartient à l'ensemble ASCII (0-127)

### NkIsValid

```cpp
bool NkIsValid(const char *str, usize length) noexcept
```

Valide qu'une chaîne entière ne contient que des caractères ASCII

### NkIsControl

```cpp
bool NkIsControl(char ch) noexcept
```

Détermine si un caractère est un caractère de contrôle ASCII

### NkIsPrintable

```cpp
bool NkIsPrintable(char ch) noexcept
```

Vérifie si un caractère est imprimable en ASCII

### NkIsWhitespace

```cpp
bool NkIsWhitespace(char ch) noexcept
```

Identifie les caractères d'espacement ASCII

### NkIsDigit

```cpp
bool NkIsDigit(char ch) noexcept
```

Vérifie si un caractère est un chiffre décimal (0-9)

### NkIsAlpha

```cpp
bool NkIsAlpha(char ch) noexcept
```

Vérifie si un caractère est une lettre alphabétique (A-Z, a-z)

### NkIsAlphaNumeric

```cpp
bool NkIsAlphaNumeric(char ch) noexcept
```

Vérifie si un caractère est alphanumérique (lettre ou chiffre)

### NkIsUpper

```cpp
bool NkIsUpper(char ch) noexcept
```

Vérifie si un caractère est une majuscule (A-Z)

### NkIsLower

```cpp
bool NkIsLower(char ch) noexcept
```

Vérifie si un caractère est une minuscule (a-z)

### NkIsHexDigit

```cpp
bool NkIsHexDigit(char ch) noexcept
```

Vérifie si un caractère est un chiffre hexadécimal (0-9, A-F, a-f)

### NkIsPunctuation

```cpp
bool NkIsPunctuation(char ch) noexcept
```

Vérifie si un caractère est un signe de ponctuation ASCII

### NkToUpper

```cpp
char NkToUpper(char ch) noexcept
```

Convertit un caractère en majuscule si possible

### NkToLower

```cpp
char NkToLower(char ch) noexcept
```

Convertit un caractère en minuscule si possible

### NkToDigit

```cpp
int32 NkToDigit(char ch) noexcept
```

Convertit un caractère chiffre en sa valeur numérique

### NkToHexDigit

```cpp
int32 NkToHexDigit(char ch) noexcept
```

Convertit un caractère hexadécimal en sa valeur numérique

### NkFromDigit

```cpp
char NkFromDigit(int32 digit) noexcept
```

Convertit une valeur numérique en caractère chiffre

### NkFromHexDigit

```cpp
char NkFromHexDigit(int32 digit, bool uppercase = true) noexcept
```

Convertit une valeur hexadécimale en caractère correspondant

### NkCompareIgnoreCase

```cpp
int32 NkCompareIgnoreCase(const char *lhs, const char *rhs, usize length) noexcept
```

Compare deux chaînes ASCII sans tenir compte de la casse

### NkEqualsIgnoreCase

```cpp
bool NkEqualsIgnoreCase(const char *lhs, const char *rhs, usize length) noexcept
```

Teste l'égalité de deux chaînes ASCII en ignorant la casse

### NkToUpperInPlace

```cpp
void NkToUpperInPlace(char *str, usize length) noexcept
```

Convertit une chaîne en majuscules in-place

### NkToLowerInPlace

```cpp
void NkToLowerInPlace(char *str, usize length) noexcept
```

Convertit une chaîne en minuscules in-place

