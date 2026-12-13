# NkVersion.h

`#include "NKCore/NkVersion.h"`

## Macros

### NKENTSEU_VERSION_CORE_MAJOR

```cpp
#define NKENTSEU_VERSION_CORE_MAJOR
```

Major version (breaking changes)

### NKENTSEU_VERSION_CORE_MINOR

```cpp
#define NKENTSEU_VERSION_CORE_MINOR
```

Minor version (new features)

### NKENTSEU_VERSION_CORE_PATCH

```cpp
#define NKENTSEU_VERSION_CORE_PATCH
```

Patch version (bug fixes)

### NKENTSEU_VERSION_CORE

```cpp
#define NKENTSEU_VERSION_CORE
```

Full version encoded on 32 bits

### NKENTSEU_VERSION_CORE_STRING

```cpp
#define NKENTSEU_VERSION_CORE_STRING
```

Version as a string

### NKENTSEU_FRAMEWORK_CORE_NAME

```cpp
#define NKENTSEU_FRAMEWORK_CORE_NAME
```

Identifying name of the framework

### NKENTSEU_FRAMEWORK_CORE_FULL_NAME

```cpp
#define NKENTSEU_FRAMEWORK_CORE_FULL_NAME
```

Full name with the version included

### NKENTSEU_BUILD_DATE

```cpp
#define NKENTSEU_BUILD_DATE
```

Compilation date in the format "MMM DD YYYY"

### NKENTSEU_BUILD_TIME

```cpp
#define NKENTSEU_BUILD_TIME
```

Compilation time in the format "HH:MM:SS"

### NKENTSEU_BUILD_TIMESTAMP

```cpp
#define NKENTSEU_BUILD_TIMESTAMP
```

Full compilation timestamp

### NKENTSEU_BUILD_NUMBER

```cpp
#define NKENTSEU_BUILD_NUMBER
```

Incremental build number

### NKENTSEU_API_VERSION_MAJOR

```cpp
#define NKENTSEU_API_VERSION_MAJOR
```

Major version of the public API

### NKENTSEU_API_VERSION_MINOR

```cpp
#define NKENTSEU_API_VERSION_MINOR
```

Minor version of the public API

### NKENTSEU_API_VERSION_PATCH

```cpp
#define NKENTSEU_API_VERSION_PATCH
```

Patch version of the public API

### NKENTSEU_API_VERSION

```cpp
#define NKENTSEU_API_VERSION
```

Full API version encoded on 32 bits

### NKENTSEU_API_STABLE

```cpp
#define NKENTSEU_API_STABLE
```

Marker for a stable API (ready for production)

### NKENTSEU_API_EXPERIMENTAL

```cpp
#define NKENTSEU_API_EXPERIMENTAL
```

Marker for an experimental API (may change)

### NKENTSEU_API_INTERNAL

```cpp
#define NKENTSEU_API_INTERNAL
```

Marker for an internal API (not public, internal use only)

### NKENTSEU_VERSION_AT_LEAST

```cpp
#define NKENTSEU_VERSION_AT_LEAST(major, minor, patch)
```

Checks whether the current version is at least a target version

### NKENTSEU_VERSION_EQUALS

```cpp
#define NKENTSEU_VERSION_EQUALS(major, minor, patch)
```

Checks whether the current version is exactly a target version

