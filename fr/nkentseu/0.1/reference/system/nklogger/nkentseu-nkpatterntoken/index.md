# nkentseu::NkPatternToken

Token individuel résultant du parsing d'un pattern de formatage

`#include "NKLogger/NkLoggerFormatter.h"`


## Descriptions des propriétés

### type

```cpp
Type type
```

Type du token : détermine le comportement de formatage

### value

```cpp
NkString value
```

Valeur associée : utilisée uniquement pour NK_LITERAL

## Descriptions des énumérations

### Type

```cpp
enum class Type : uint8
```

Catégories de tokens supportées dans les patterns
