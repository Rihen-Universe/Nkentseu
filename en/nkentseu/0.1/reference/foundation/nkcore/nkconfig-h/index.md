# NkConfig.h

`#include "NKCore/NkConfig.h"`

## Macros

### NKENTSEU_DEBUG

```cpp
#define NKENTSEU_DEBUG
```

Debug mode: development with full checks

### NKENTSEU_RELEASE

```cpp
#define NKENTSEU_RELEASE
```

Release mode: production with optimizations

### NKENTSEU_DISTRIBUTION

```cpp
#define NKENTSEU_DISTRIBUTION
```

Distribution mode: final release with maximum stripping

### NKENTSEU_ENABLE_ASSERTS

```cpp
#define NKENTSEU_ENABLE_ASSERTS
```

Enable assertions in Debug mode

### NKENTSEU_FORCE_ENABLE_ASSERTS

```cpp
#define NKENTSEU_FORCE_ENABLE_ASSERTS
```

Force assertions on, whatever the mode

### NKENTSEU_FORCE_DISABLE_ASSERTS

```cpp
#define NKENTSEU_FORCE_DISABLE_ASSERTS
```

Force assertions off, whatever the mode

### NKENTSEU_ENABLE_MEMORY_TRACKING

```cpp
#define NKENTSEU_ENABLE_MEMORY_TRACKING
```

Enable memory tracking in Debug mode

### NKENTSEU_ENABLE_LEAK_DETECTION

```cpp
#define NKENTSEU_ENABLE_LEAK_DETECTION
```

Enable memory leak detection

### NKENTSEU_ENABLE_MEMORY_STATS

```cpp
#define NKENTSEU_ENABLE_MEMORY_STATS
```

Enable memory usage statistics

### NKENTSEU_LOG_LEVEL

```cpp
#define NKENTSEU_LOG_LEVEL
```

Default logging level for the build mode

### NKENTSEU_ENABLE_FILE_LOGGING

```cpp
#define NKENTSEU_ENABLE_FILE_LOGGING
```

Enable writing logs to a file

### NKENTSEU_ENABLE_PROFILING

```cpp
#define NKENTSEU_ENABLE_PROFILING
```

Enable profiling in Debug or Profile mode

### NKENTSEU_ENABLE_INSTRUMENTATION

```cpp
#define NKENTSEU_ENABLE_INSTRUMENTATION
```

Enable full code instrumentation (very verbose)

### NKENTSEU_ENABLE_SIMD

```cpp
#define NKENTSEU_ENABLE_SIMD
```

Enable SIMD optimizations (SSE, AVX, NEON) when available

### NKENTSEU_ENABLE_THREADING

```cpp
#define NKENTSEU_ENABLE_THREADING
```

Enable multi-threading support

### NKENTSEU_DEFAULT_THREAD_COUNT

```cpp
#define NKENTSEU_DEFAULT_THREAD_COUNT
```

Default number of threads for pools and parallel work

### NKENTSEU_DEFAULT_ALIGNMENT

```cpp
#define NKENTSEU_DEFAULT_ALIGNMENT
```

Default memory alignment for allocations

### NKENTSEU_DEFAULT_PAGE_SIZE

```cpp
#define NKENTSEU_DEFAULT_PAGE_SIZE
```

Default memory page size

### NKENTSEU_DEFAULT_ALLOCATOR

```cpp
#define NKENTSEU_DEFAULT_ALLOCATOR
```

Default allocator strategy

### NKENTSEU_STRING_DEFAULT_CAPACITY

```cpp
#define NKENTSEU_STRING_DEFAULT_CAPACITY
```

Default initial capacity of dynamic strings

### NKENTSEU_ENABLE_STRING_SSO

```cpp
#define NKENTSEU_ENABLE_STRING_SSO
```

Enable Small String Optimization (SSO)

### NKENTSEU_STRING_SSO_SIZE

```cpp
#define NKENTSEU_STRING_SSO_SIZE
```

Size of the inline buffer for Small String Optimization

### NKENTSEU_VECTOR_DEFAULT_CAPACITY

```cpp
#define NKENTSEU_VECTOR_DEFAULT_CAPACITY
```

Default initial capacity of vectors

### NKENTSEU_VECTOR_GROWTH_FACTOR

```cpp
#define NKENTSEU_VECTOR_GROWTH_FACTOR
```

Growth factor when a vector is resized

### NKENTSEU_HASHMAP_DEFAULT_CAPACITY

```cpp
#define NKENTSEU_HASHMAP_DEFAULT_CAPACITY
```

Default initial capacity of hash maps

### NKENTSEU_HASHMAP_MAX_LOAD_FACTOR

```cpp
#define NKENTSEU_HASHMAP_MAX_LOAD_FACTOR
```

Maximum load factor before a hash map is rehashed

### NKENTSEU_MATH_PRECISION_DOUBLE

```cpp
#define NKENTSEU_MATH_PRECISION_DOUBLE
```

Use double precision for math computations

### NKENTSEU_MATH_PRECISION_FLOAT

```cpp
#define NKENTSEU_MATH_PRECISION_FLOAT
```



### NKENTSEU_MATH_EPSILON

```cpp
#define NKENTSEU_MATH_EPSILON
```

Epsilon for floating-point comparisons (single precision)

### NKENTSEU_MATH_EPSILON_DOUBLE

```cpp
#define NKENTSEU_MATH_EPSILON_DOUBLE
```

Epsilon for floating-point comparisons (double precision)

### NKENTSEU_PI

```cpp
#define NKENTSEU_PI
```

The constant pi, in single precision

### NKENTSEU_PI_DOUBLE

```cpp
#define NKENTSEU_PI_DOUBLE
```

The constant pi, in double precision

### NKENTSEU_ENABLE_REFLECTION

```cpp
#define NKENTSEU_ENABLE_REFLECTION
```

Enable the runtime reflection system

### NKENTSEU_ENABLE_EXCEPTIONS

```cpp
#define NKENTSEU_ENABLE_EXCEPTIONS
```

Enable C++ exception support

### NKENTSEU_USE_WIN32_API

```cpp
#define NKENTSEU_USE_WIN32_API
```

Use the native Win32 APIs

### NKENTSEU_ENABLE_UNICODE

```cpp
#define NKENTSEU_ENABLE_UNICODE
```

Enable Unicode support (UTF-16 through WCHAR)

### NKENTSEU_USE_POSIX_API

```cpp
#define NKENTSEU_USE_POSIX_API
```

Use the native POSIX APIs

### NKENTSEU_GRAPHICS_BACKEND_DEFAULT

```cpp
#define NKENTSEU_GRAPHICS_BACKEND_DEFAULT
```

Default graphics backend for the platform

### NKENTSEU_IS_DEBUG

```cpp
#define NKENTSEU_IS_DEBUG
```

Boolean value that tells whether this is Debug mode

### NKENTSEU_IS_RELEASE

```cpp
#define NKENTSEU_IS_RELEASE
```

Boolean value that tells whether this is Release mode

### NKENTSEU_DEBUG_ONLY

```cpp
#define NKENTSEU_DEBUG_ONLY(code)
```

Includes code in Debug mode only

### NKENTSEU_RELEASE_ONLY

```cpp
#define NKENTSEU_RELEASE_ONLY(code)
```



### NK_STRING_SSO_SIZE

```cpp
#define NK_STRING_SSO_SIZE
```



