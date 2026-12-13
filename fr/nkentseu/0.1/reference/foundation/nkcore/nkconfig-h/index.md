# NkConfig.h

`#include "NKCore/NkConfig.h"`

## Macros

### NKENTSEU_DEBUG

```cpp
#define NKENTSEU_DEBUG
```

Mode Debug : développement avec vérifications complètes

### NKENTSEU_RELEASE

```cpp
#define NKENTSEU_RELEASE
```

Mode Release : production avec optimisations

### NKENTSEU_DISTRIBUTION

```cpp
#define NKENTSEU_DISTRIBUTION
```

Mode Distribution : release final avec stripping maximal

### NKENTSEU_ENABLE_ASSERTS

```cpp
#define NKENTSEU_ENABLE_ASSERTS
```

Activer les assertions en mode Debug

### NKENTSEU_FORCE_ENABLE_ASSERTS

```cpp
#define NKENTSEU_FORCE_ENABLE_ASSERTS
```

Forcer l'activation des assertions indépendamment du mode

### NKENTSEU_FORCE_DISABLE_ASSERTS

```cpp
#define NKENTSEU_FORCE_DISABLE_ASSERTS
```

Forcer la désactivation des assertions indépendamment du mode

### NKENTSEU_ENABLE_MEMORY_TRACKING

```cpp
#define NKENTSEU_ENABLE_MEMORY_TRACKING
```

Activer le tracking mémoire en mode Debug

### NKENTSEU_ENABLE_LEAK_DETECTION

```cpp
#define NKENTSEU_ENABLE_LEAK_DETECTION
```

Activer la détection de fuites mémoire

### NKENTSEU_ENABLE_MEMORY_STATS

```cpp
#define NKENTSEU_ENABLE_MEMORY_STATS
```

Activer les statistiques d'usage mémoire

### NKENTSEU_LOG_LEVEL

```cpp
#define NKENTSEU_LOG_LEVEL
```

Niveau de logging par défaut selon le mode de build

### NKENTSEU_ENABLE_FILE_LOGGING

```cpp
#define NKENTSEU_ENABLE_FILE_LOGGING
```

Activer l'écriture des logs dans un fichier

### NKENTSEU_ENABLE_PROFILING

```cpp
#define NKENTSEU_ENABLE_PROFILING
```

Activer le profiling en modes Debug ou Profile

### NKENTSEU_ENABLE_INSTRUMENTATION

```cpp
#define NKENTSEU_ENABLE_INSTRUMENTATION
```

Activer l'instrumentation code complète (très verbeux)

### NKENTSEU_ENABLE_SIMD

```cpp
#define NKENTSEU_ENABLE_SIMD
```

Activer les optimisations SIMD (SSE, AVX, NEON) si disponibles

### NKENTSEU_ENABLE_THREADING

```cpp
#define NKENTSEU_ENABLE_THREADING
```

Activer le support multi-threading

### NKENTSEU_DEFAULT_THREAD_COUNT

```cpp
#define NKENTSEU_DEFAULT_THREAD_COUNT
```

Nombre de threads par défaut pour les pools et parallélisme

### NKENTSEU_DEFAULT_ALIGNMENT

```cpp
#define NKENTSEU_DEFAULT_ALIGNMENT
```

Alignement mémoire par défaut pour les allocations

### NKENTSEU_DEFAULT_PAGE_SIZE

```cpp
#define NKENTSEU_DEFAULT_PAGE_SIZE
```

Taille de page mémoire par défaut

### NKENTSEU_DEFAULT_ALLOCATOR

```cpp
#define NKENTSEU_DEFAULT_ALLOCATOR
```

Stratégie d'allocateur par défaut

### NKENTSEU_STRING_DEFAULT_CAPACITY

```cpp
#define NKENTSEU_STRING_DEFAULT_CAPACITY
```

Capacité initiale par défaut pour les strings dynamiques

### NKENTSEU_ENABLE_STRING_SSO

```cpp
#define NKENTSEU_ENABLE_STRING_SSO
```

Activer Small String Optimization (SSO)

### NKENTSEU_STRING_SSO_SIZE

```cpp
#define NKENTSEU_STRING_SSO_SIZE
```

Taille du buffer inline pour Small String Optimization

### NKENTSEU_VECTOR_DEFAULT_CAPACITY

```cpp
#define NKENTSEU_VECTOR_DEFAULT_CAPACITY
```

Capacité initiale par défaut pour les vectors

### NKENTSEU_VECTOR_GROWTH_FACTOR

```cpp
#define NKENTSEU_VECTOR_GROWTH_FACTOR
```

Facteur de croissance lors du resize d'un vector

### NKENTSEU_HASHMAP_DEFAULT_CAPACITY

```cpp
#define NKENTSEU_HASHMAP_DEFAULT_CAPACITY
```

Capacité initiale par défaut pour les hash maps

### NKENTSEU_HASHMAP_MAX_LOAD_FACTOR

```cpp
#define NKENTSEU_HASHMAP_MAX_LOAD_FACTOR
```

Load factor maximum avant rehash d'une hash map

### NKENTSEU_MATH_PRECISION_DOUBLE

```cpp
#define NKENTSEU_MATH_PRECISION_DOUBLE
```

Utiliser double précision pour les calculs mathématiques

### NKENTSEU_MATH_PRECISION_FLOAT

```cpp
#define NKENTSEU_MATH_PRECISION_FLOAT
```



### NKENTSEU_MATH_EPSILON

```cpp
#define NKENTSEU_MATH_EPSILON
```

Epsilon pour comparaisons flottantes (précision simple)

### NKENTSEU_MATH_EPSILON_DOUBLE

```cpp
#define NKENTSEU_MATH_EPSILON_DOUBLE
```

Epsilon pour comparaisons flottantes (précision double)

### NKENTSEU_PI

```cpp
#define NKENTSEU_PI
```

Constante π (Pi) en précision simple

### NKENTSEU_PI_DOUBLE

```cpp
#define NKENTSEU_PI_DOUBLE
```

Constante π (Pi) en précision double

### NKENTSEU_ENABLE_REFLECTION

```cpp
#define NKENTSEU_ENABLE_REFLECTION
```

Activer le système de réflexion runtime

### NKENTSEU_ENABLE_EXCEPTIONS

```cpp
#define NKENTSEU_ENABLE_EXCEPTIONS
```

Activer le support des exceptions C++

### NKENTSEU_USE_WIN32_API

```cpp
#define NKENTSEU_USE_WIN32_API
```

Utiliser les APIs Win32 natives

### NKENTSEU_ENABLE_UNICODE

```cpp
#define NKENTSEU_ENABLE_UNICODE
```

Activer le support Unicode (UTF-16 via WCHAR)

### NKENTSEU_USE_POSIX_API

```cpp
#define NKENTSEU_USE_POSIX_API
```

Utiliser les APIs POSIX natives

### NKENTSEU_GRAPHICS_BACKEND_DEFAULT

```cpp
#define NKENTSEU_GRAPHICS_BACKEND_DEFAULT
```

Backend graphique par défaut selon la plateforme

### NKENTSEU_IS_DEBUG

```cpp
#define NKENTSEU_IS_DEBUG
```

Valeur booléenne indiquant si en mode Debug

### NKENTSEU_IS_RELEASE

```cpp
#define NKENTSEU_IS_RELEASE
```

Valeur booléenne indiquant si en mode Release

### NKENTSEU_DEBUG_ONLY

```cpp
#define NKENTSEU_DEBUG_ONLY(code)
```

Inclut du code uniquement en mode Debug

### NKENTSEU_RELEASE_ONLY

```cpp
#define NKENTSEU_RELEASE_ONLY(code)
```



### NK_STRING_SSO_SIZE

```cpp
#define NK_STRING_SSO_SIZE
```



