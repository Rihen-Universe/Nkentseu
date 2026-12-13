# NkVectorError.h

`#include "NKContainers/Sequential/NkVectorError.h"`

## Types

- [nkentseu::errors::NkVectorError](../nkentseu-errors-nkvectorerror/index.md)

## Fonctions

### NkVectorErrorToString

```cpp
const nk_char *NkVectorErrorToString(NkVectorError error) NKENTSEU_NOEXCEPT
```

Convertit un code NkVectorError en chaîne de caractères lisible.

## Macros

### NKENTSEU_CONTAINERS_THROW_OUT_OF_RANGE

```cpp
#define NKENTSEU_CONTAINERS_THROW_OUT_OF_RANGE(index, size)
```

Macro pour signaler une erreur d'index hors bornes.

### NKENTSEU_CONTAINERS_THROW_BAD_ALLOC

```cpp
#define NKENTSEU_CONTAINERS_THROW_BAD_ALLOC(size)
```

Macro pour signaler un échec d'allocation mémoire.

### NKENTSEU_CONTAINERS_THROW_LENGTH_ERROR

```cpp
#define NKENTSEU_CONTAINERS_THROW_LENGTH_ERROR(msg)
```

Macro pour signaler une erreur de longueur de conteneur.

