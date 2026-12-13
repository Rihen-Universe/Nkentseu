# NkFormat.h

`#include "NKContainers/String/NkFormat.h"`

## Types

- [nkentseu::NkFormatProps](../nkentseu-nkformatprops/index.md)

## Fonctions

### NkFormat

```cpp
template <typename... Args> NkString NkFormat(NkStringView fmt, const Args &...args)
```

Formatage avec accolades {i:props}

### NkPrintf

```cpp
template <typename... Args> NkString NkPrintf(NkStringView fmt, const Args &...args)
```

Formatage style printf (%…)

### NkFormatTo

```cpp
template <typename... Args> void NkFormatTo(NkString &out, NkStringView fmt, const Args &...args)
```

Ajoute le résultat d'un NkFormat dans une chaîne existante

### NkPrintfTo

```cpp
template <typename... Args> void NkPrintfTo(NkString &out, NkStringView fmt, const Args &...args)
```

Ajoute le résultat d'un NkPrintf dans une chaîne existante

### NkSPrintf

```cpp
template <usize N, typename... Args> const char *NkSPrintf(char (&buf)[N], NkStringView fmt, const Args &...args)
```

Formate dans un TABLEAU, et rend ce tableau. La capacite est DEDUITE du type : impossible de se tromper de taille, la terminaison est garantie. Remplace `snprintf(buf, sizeof(buf), fmt, ...)`.

### NkSPrintfN

```cpp
template <typename... Args> const char *NkSPrintfN(char *buf, usize cap, NkStringView fmt, const Args &...args)
```

Meme chose quand le tampon n'est pas un tableau (capacite explicite). A n'employer que la : la version ci-dessus est plus sure.

### NkPrintf

```cpp
template <typename... Args> NkString NkPrintf(NkStringView fmt, const Args &...args)
```



### NkToString

```cpp
template <typename Container> traits::NkEnableIf_t<traits::NkIsSequentialContainer_v<Container>, NkString> NkToString(const Container &c, const NkFormatProps &props = {})
```



### NkToString

```cpp
template <typename Container> traits::NkEnableIf_t<traits::NkIsAssociativeContainer_v<Container>, NkString> NkToString(const Container &c, const NkFormatProps &props = {})
```



## Macros

### NK_FORMATTER_SIGNED

```cpp
#define NK_FORMATTER_SIGNED(Type)
```



### NK_FORMATTER_UNSIGNED

```cpp
#define NK_FORMATTER_UNSIGNED(Type)
```



### NK_FORMATTER

```cpp
#define NK_FORMATTER(Type)
```

Définit une spécialisation de NkFormatter<Type>. Dans le bloc, la variable 'val' (const Type&) et 'props' (const NkFormatProps&) sont disponibles.

### NK_FORMATTER_END

```cpp
#define NK_FORMATTER_END
```



