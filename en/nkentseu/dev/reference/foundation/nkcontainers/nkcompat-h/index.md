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

Constexpr alias with a safe fallback

### NKENTSEU_CONTAINERS_NOEXCEPT

```cpp
#define NKENTSEU_CONTAINERS_NOEXCEPT
```

Noexcept alias with a safe fallback

### NKENTSEU_CONTAINERS_INLINE

```cpp
#define NKENTSEU_CONTAINERS_INLINE
```

Inline alias with a safe fallback

### NKENTSEU_CONTAINERS_FORCE_INLINE

```cpp
#define NKENTSEU_CONTAINERS_FORCE_INLINE
```

Macro for force-inline functions in NKContainers

### NKENTSEU_CONTAINERS_ASSERT

```cpp
#define NKENTSEU_CONTAINERS_ASSERT(expr)
```

Assertion macro for NKContainers

### NKENTSEU_CONTAINERS_ASSERT_MSG

```cpp
#define NKENTSEU_CONTAINERS_ASSERT_MSG(expr, msg)
```

Assertion macro with a message for NKContainers

### NKENTSEU_CONTAINERS_STRING_SSO_SIZE

```cpp
#define NKENTSEU_CONTAINERS_STRING_SSO_SIZE
```

Size of the Small String Optimization for nkentseu::String

### NKENTSEU_CONTAINERS_DEFAULT_ALIGNMENT

```cpp
#define NKENTSEU_CONTAINERS_DEFAULT_ALIGNMENT
```

Default alignment for the NKContainers allocators

### NKENTSEU_CONTAINERS_MIN_GROWTH_FACTOR

```cpp
#define NKENTSEU_CONTAINERS_MIN_GROWTH_FACTOR
```

Minimum growth size for dynamic containers

### NKENTSEU_CONTAINERS_SWAP

```cpp
#define NKENTSEU_CONTAINERS_SWAP(a, b)
```

Optimized swap macro for NKContainers

### NKENTSEU_CONTAINERS_FOREACH

```cpp
#define NKENTSEU_CONTAINERS_FOREACH(var, container)
```

Macro for a foreach-style loop over NKContainers containers

### NKENTSEU_CONTAINERS_ALLOC_ALIGNED

```cpp
#define NKENTSEU_CONTAINERS_ALLOC_ALIGNED(alignment, size)
```

Aligned allocation through NKCore/NKPlatform

### NKENTSEU_CONTAINERS_FREE_ALIGNED

```cpp
#define NKENTSEU_CONTAINERS_FREE_ALIGNED(ptr)
```

Release of aligned memory

