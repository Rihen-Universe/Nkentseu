# nkentseu::platform::NkPlatformInfo

Full information about the runtime platform

`#include "NKCore/NkPlatform.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### platform

```cpp
NkPlatformType platform
```

Detected platform type

### architecture

```cpp
NkArchitectureType architecture
```

Detected CPU architecture type

### osName

```cpp
const nk_char *osName
```

Readable name of the OS (for example "Windows", "Linux")

### osVersion

```cpp
const nk_char *osVersion
```

Version of the OS (for example "10.0.19041", "5.15.0")

### archName

```cpp
const nk_char *archName
```

Readable name of the architecture (for example "x86_64", "ARM64")

### compilerName

```cpp
const nk_char *compilerName
```

Name of the compiler (for example "MSVC", "GCC", "Clang")

### compilerVersion

```cpp
const nk_char *compilerVersion
```

Version of the compiler (for example "19.29", "11.3.0")

### cpuCoreCount

```cpp
nk_uint32 cpuCoreCount
```

Number of physical cores

### cpuThreadCount

```cpp
nk_uint32 cpuThreadCount
```

Number of hardware threads (with hyperthreading)

### cpuL1CacheSize

```cpp
nk_uint32 cpuL1CacheSize
```

Size of the L1 cache in bytes

### cpuL2CacheSize

```cpp
nk_uint32 cpuL2CacheSize
```



### cpuL3CacheSize

```cpp
nk_uint32 cpuL3CacheSize
```



### cacheLineSize

```cpp
nk_uint32 cacheLineSize
```



### totalMemory

```cpp
nk_uint64 totalMemory
```

Total installed RAM in bytes

### availableMemory

```cpp
nk_uint64 availableMemory
```



### pageSize

```cpp
nk_uint32 pageSize
```



### allocationGranularity

```cpp
nk_uint32 allocationGranularity
```



### hasSSE

```cpp
nk_bool hasSSE
```

Support for the SSE instructions (x86)

### hasSSE2

```cpp
nk_bool hasSSE2
```

Support for the SSE2 instructions

### hasSSE3

```cpp
nk_bool hasSSE3
```

Support for the SSE3 instructions

### hasSSE4_1

```cpp
nk_bool hasSSE4_1
```

Support for the SSE4.1 instructions

### hasSSE4_2

```cpp
nk_bool hasSSE4_2
```

Support for the SSE4.2 instructions

### hasAVX

```cpp
nk_bool hasAVX
```

Support for the AVX instructions

### hasAVX2

```cpp
nk_bool hasAVX2
```

Support for the AVX2 instructions

### hasAVX512

```cpp
nk_bool hasAVX512
```

Support for the AVX-512 instructions

### hasNEON

```cpp
nk_bool hasNEON
```

Support for the NEON instructions (ARM)

### isLittleEndian

```cpp
nk_bool isLittleEndian
```

true if the architecture is little-endian

### is64Bit

```cpp
nk_bool is64Bit
```

true if the architecture is 64-bit

### endianness

```cpp
NkEndianness endianness
```

Detected endianness type

### isDebugBuild

```cpp
nk_bool isDebugBuild
```

true if built in Debug mode

### isSharedLibrary

```cpp
nk_bool isSharedLibrary
```

true if shared library (.dll/.so/.dylib)

### buildType

```cpp
const nk_char *buildType
```

Build type: "Debug", "Release", and so on

### hasThreading

```cpp
nk_bool hasThreading
```

true if multi-threading is supported

### hasVirtualMemory

```cpp
nk_bool hasVirtualMemory
```

true if virtual memory is supported

### hasFileSystem

```cpp
nk_bool hasFileSystem
```

true if file system access is available

### hasNetwork

```cpp
nk_bool hasNetwork
```

true if networking is supported (sockets, and so on)

### display

```cpp
NkDisplayType display
```

Detected display system type

### graphicsApi

```cpp
NkGraphicsAPI graphicsApi
```

Graphics API detected or selected

### graphicsApiVersion

```cpp
NkVersionInfo graphicsApiVersion
```

Version of the graphics API
