# nkentseu::NkFormatProps

Propriétés de formatage, issues du mini-langage de spécification.

`#include "NKContainers/String/NkFormat.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### fill

```cpp
char fill = ' '
```



### align

```cpp
char align = '\0'
```



### sign

```cpp
char sign = '\0'
```



### alt

```cpp
bool alt = false
```



### zeroPad

```cpp
bool zeroPad = false
```



### width

```cpp
int width = -1
```



### grouping

```cpp
char grouping = '\0'
```



### precision

```cpp
int precision = -1
```



### type

```cpp
char type = '\0'
```



### raw

```cpp
NkStringView raw
```



### HasWidth

```cpp
bool HasWidth() const noexcept
```



### HasPrecision

```cpp
bool HasPrecision() const noexcept
```



### ApplyWidth

```cpp
NkString ApplyWidth(const NkStringView &content, bool numeric = false) const
```

Applique largeur et alignement à une chaîne déjà formatée.
