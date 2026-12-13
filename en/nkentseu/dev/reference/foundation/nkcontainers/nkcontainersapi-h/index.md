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

## Aliases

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

Variable template version (for constexpr use)

### NkIsContainer_v

```cpp
template <typename T> inline constexpr bool NkIsContainer_v = NkIsContainer<T>::value
```

Handy constexpr boolean version

### NkIsAssociativeContainer_v

```cpp
template <typename T> inline constexpr bool NkIsAssociativeContainer_v = NkIsAssociativeContainer<T>::value
```

Handy variable template

### NkIsSequentialContainer_v

```cpp
template <typename T> inline constexpr bool NkIsSequentialContainer_v = NkIsSequentialContainer<T>::value
```

Handy variable template

## Macros

### NKENTSEU_CONTAINERS_API

```cpp
#define NKENTSEU_CONTAINERS_API
```

Main macro to export/import the NKContainers symbols

### NKENTSEU_CONTAINERS_CLASS_EXPORT

```cpp
#define NKENTSEU_CONTAINERS_CLASS_EXPORT
```

Macro to export a whole NKContainers class

### NKENTSEU_CONTAINERS_API_INLINE

```cpp
#define NKENTSEU_CONTAINERS_API_INLINE
```

Exported inline function for NKContainers

### NKENTSEU_CONTAINERS_API_FORCE_INLINE

```cpp
#define NKENTSEU_CONTAINERS_API_FORCE_INLINE
```

Exported force_inline function for NKContainers

### NKENTSEU_CONTAINERS_API_NO_INLINE

```cpp
#define NKENTSEU_CONTAINERS_API_NO_INLINE
```

Exported no_inline function for NKContainers

