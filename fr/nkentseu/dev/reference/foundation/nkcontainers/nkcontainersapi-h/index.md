# NkContainersApi.h

`#include "NKContainers/NkContainersApi.h"`

## Types

- [nkentseu::NkPiecewiseTag](../nkentseu-nkpiecewisetag/index.md)
- [nkentseu::traits::NkHasBeginEnd](../nkentseu-traits-nkhasbeginend/index.md)
- [nkentseu::traits::NkIsAssociativeContainer](../nkentseu-traits-nkisassociativecontainer/index.md)
- [nkentseu::traits::NkIsSequentialContainer](../nkentseu-traits-nkissequentialcontainer/index.md)
- [nkentseu::traits::NkSequentialContainerTag](../nkentseu-traits-nksequentialcontainertag/index.md)
- [nkentseu::traits::NkAssociativeContainerTag](../nkentseu-traits-nkassociativecontainertag/index.md)
- [nkentseu::traits::NkContainerCategory](../nkentseu-traits-nkcontainercategory/index.md)

## Alias

### NkIsContainer

```cpp
template <typename T> using NkIsContainer = NkHasBeginEnd<T>
```



### NkContainerCategory_t

```cpp
template <typename T> using NkContainerCategory_t = typename NkContainerCategory<T>::type
```



## Variables

### NkHasBeginEnd_v

```cpp
template <typename T> inline constexpr bool NkHasBeginEnd_v = NkHasBeginEnd<T>::value
```

Version variable template (pour usage constexpr)

### NkIsContainer_v

```cpp
template <typename T> inline constexpr bool NkIsContainer_v = NkIsContainer<T>::value
```

Version booléenne constexpr pratique

### NkIsAssociativeContainer_v

```cpp
template <typename T> inline constexpr bool NkIsAssociativeContainer_v = NkIsAssociativeContainer<T>::value
```

Variable template pratique

### NkIsSequentialContainer_v

```cpp
template <typename T> inline constexpr bool NkIsSequentialContainer_v = NkIsSequentialContainer<T>::value
```

Variable template pratique

## Macros

### NKENTSEU_CONTAINERS_API

```cpp
#define NKENTSEU_CONTAINERS_API
```

Macro principale pour l'export/import des symboles NKContainers

### NKENTSEU_CONTAINERS_CLASS_EXPORT

```cpp
#define NKENTSEU_CONTAINERS_CLASS_EXPORT
```

Macro pour exporter une classe complète de NKContainers

### NKENTSEU_CONTAINERS_API_INLINE

```cpp
#define NKENTSEU_CONTAINERS_API_INLINE
```

Fonction inline exportée pour NKContainers

### NKENTSEU_CONTAINERS_API_FORCE_INLINE

```cpp
#define NKENTSEU_CONTAINERS_API_FORCE_INLINE
```

Fonction force_inline exportée pour NKContainers

### NKENTSEU_CONTAINERS_API_NO_INLINE

```cpp
#define NKENTSEU_CONTAINERS_API_NO_INLINE
```

Fonction no_inline exportée pour NKContainers

