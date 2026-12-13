# NkCompat.h

`#include "NKContainers/NkCompat.h"`

## Macros

### NKENTSEU_CONTAINERS_USE_CPP11

```cpp
#define NKENTSEU_CONTAINERS_USE_CPP11
```



### NKENTSEU_CONTAINERS_USE_CPP17

```cpp
#define NKENTSEU_CONTAINERS_USE_CPP17
```



### NKENTSEU_CONTAINERS_USE_CPP20

```cpp
#define NKENTSEU_CONTAINERS_USE_CPP20
```



### NKENTSEU_CONTAINERS_CONSTEXPR

```cpp
#define NKENTSEU_CONTAINERS_CONSTEXPR
```

Alias constexpr avec fallback sécurisé

### NKENTSEU_CONTAINERS_NOEXCEPT

```cpp
#define NKENTSEU_CONTAINERS_NOEXCEPT
```

Alias noexcept avec fallback sécurisé

### NKENTSEU_CONTAINERS_INLINE

```cpp
#define NKENTSEU_CONTAINERS_INLINE
```

Alias inline avec fallback sécurisé

### NKENTSEU_CONTAINERS_FORCE_INLINE

```cpp
#define NKENTSEU_CONTAINERS_FORCE_INLINE
```

Macro pour fonctions force-inline dans NKContainers

### NKENTSEU_CONTAINERS_ASSERT

```cpp
#define NKENTSEU_CONTAINERS_ASSERT(expr)
```

Macro d'assertion pour NKContainers

### NKENTSEU_CONTAINERS_ASSERT_MSG

```cpp
#define NKENTSEU_CONTAINERS_ASSERT_MSG(expr, msg)
```

Macro d'assertion avec message pour NKContainers

### NKENTSEU_CONTAINERS_STRING_SSO_SIZE

```cpp
#define NKENTSEU_CONTAINERS_STRING_SSO_SIZE
```

Taille du Small String Optimization pour nkentseu::String

### NKENTSEU_CONTAINERS_DEFAULT_ALIGNMENT

```cpp
#define NKENTSEU_CONTAINERS_DEFAULT_ALIGNMENT
```

Alignement par défaut pour les allocateurs NKContainers

### NKENTSEU_CONTAINERS_MIN_GROWTH_FACTOR

```cpp
#define NKENTSEU_CONTAINERS_MIN_GROWTH_FACTOR
```

Taille minimale de croissance pour les conteneurs dynamiques

### NKENTSEU_CONTAINERS_SWAP

```cpp
#define NKENTSEU_CONTAINERS_SWAP(a, b)
```

Macro de swap optimisé pour NKContainers

### NKENTSEU_CONTAINERS_FOREACH

```cpp
#define NKENTSEU_CONTAINERS_FOREACH(var, container)
```

Macro pour boucle foreach style sur conteneurs NKContainers

### NKENTSEU_CONTAINERS_ALLOC_ALIGNED

```cpp
#define NKENTSEU_CONTAINERS_ALLOC_ALIGNED(alignment, size)
```

Allocation alignée via NKCore/NKPlatform

### NKENTSEU_CONTAINERS_FREE_ALIGNED

```cpp
#define NKENTSEU_CONTAINERS_FREE_ALIGNED(ptr)
```

Libération de mémoire alignée

