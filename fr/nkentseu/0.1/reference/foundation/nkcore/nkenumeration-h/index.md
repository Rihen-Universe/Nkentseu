# NkEnumeration.h

`#include "NKCore/NkEnumeration.h"`

## Types

- [nkentseu::NkEnumeration](../nkentseu-nkenumeration/index.md)

## Macros

### NK_ENUM_TO_STRING_BEGIN

```cpp
#define NK_ENUM_TO_STRING_BEGIN
```

Début du bloc de génération ToString()

### NK_ENUM_TO_STRING_ADD_CONTENT

```cpp
#define NK_ENUM_TO_STRING_ADD_CONTENT(value_e)
```

Ajoute le nom d'une valeur si le flag correspondant est actif

### NK_ENUM_TO_STRING_SET_CONTENT

```cpp
#define NK_ENUM_TO_STRING_SET_CONTENT(value_e)
```

Remplace le contenu si la valeur correspond exactement

### NK_ENUM_TO_STRING_ADD_CONTENT2

```cpp
#define NK_ENUM_TO_STRING_ADD_CONTENT2(value_e)
```

Variante avec préfixe Enum:: pour les enum class scoped

### NK_ENUM_TO_STRING_SET_CONTENT2

```cpp
#define NK_ENUM_TO_STRING_SET_CONTENT2(value_e)
```

Variante SET avec préfixe Enum:: pour les enum class scoped

### NK_ENUM_TO_STRING_END

```cpp
#define NK_ENUM_TO_STRING_END(not_value)
```

Finalise le bloc ToString() avec fallback pour valeur inconnue

### NK_STRING_TO_ENUM_BEGIN

```cpp
#define NK_STRING_TO_ENUM_BEGIN(enum_name)
```

Début du bloc de génération FromString()

### NK_STRING_TO_ENUM_ADD_CONTENT

```cpp
#define NK_STRING_TO_ENUM_ADD_CONTENT(value_e)
```

Ajoute un flag si la sous-chaîne est trouvée dans l'input

### NK_STRING_TO_ENUM_SET_CONTENT

```cpp
#define NK_STRING_TO_ENUM_SET_CONTENT(value_e)
```

Assigne la valeur si la chaîne correspond exactement

### NK_STRING_TO_ENUM_END

```cpp
#define NK_STRING_TO_ENUM_END(fallback_value)
```

Finalise le bloc FromString() avec fallback

