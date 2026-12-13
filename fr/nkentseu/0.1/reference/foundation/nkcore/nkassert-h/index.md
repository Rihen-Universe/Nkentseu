# NkAssert.h

`#include "NKCore/Assert/NkAssert.h"`

## Macros

### NKENTSEU_ASSERT_IMPL

```cpp
#define NKENTSEU_ASSERT_IMPL(condition, message, file, line, func)
```

Implémentation interne des macros d'assertion

### NKENTSEU_ASSERT_MSG

```cpp
#define NKENTSEU_ASSERT_MSG(condition, message)
```

Assertion avec message personnalisé

### NKENTSEU_ASSERT

```cpp
#define NKENTSEU_ASSERT(condition)
```

Assertion basique sans message personnalisé

### NKENTSEU_VERIFY

```cpp
#define NKENTSEU_VERIFY(expression)
```

Validation toujours exécutée, même en mode release

### NKENTSEU_VERIFY_MSG

```cpp
#define NKENTSEU_VERIFY_MSG(expression, message)
```

Validation toujours exécutée avec message personnalisé

### NKENTSEU_STATIC_ASSERT

```cpp
#define NKENTSEU_STATIC_ASSERT(name, condition, message)
```

Macro portable pour assertion compile-time

### NKENTSEU_STATIC_ASSERT_JOIN

```cpp
#define NKENTSEU_STATIC_ASSERT_JOIN(a, b)
```



### NKENTSEU_STATIC_ASSERT_JOIN_IMPL

```cpp
#define NKENTSEU_STATIC_ASSERT_JOIN_IMPL(a, b)
```



