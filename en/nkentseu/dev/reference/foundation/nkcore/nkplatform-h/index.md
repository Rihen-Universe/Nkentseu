# NkPlatform.h

`#include "NKCore/NkPlatform.h"`

## Types

- [nkentseu::platform::NkPlatformType](../nkentseu-platform-nkplatformtype/index.md)
- [nkentseu::platform::NkArchitectureType](../nkentseu-platform-nkarchitecturetype/index.md)
- [nkentseu::platform::NkDisplayType](../nkentseu-platform-nkdisplaytype/index.md)
- [nkentseu::platform::NkGraphicsAPI](../nkentseu-platform-nkgraphicsapi/index.md)
- [nkentseu::platform::NkVersionInfo](../nkentseu-platform-nkversioninfo/index.md)
- [nkentseu::platform::NkPlatformInfo](../nkentseu-platform-nkplatforminfo/index.md)
- [nkentseu::platform::NkSourceLocation](../nkentseu-platform-nksourcelocation/index.md)

## Functions

### NkGetPlatformInfo

```cpp
const nkentseu::platform::NkPlatformInfo *NkGetPlatformInfo()
```

Gets the full platform information

### NkInitializePlatformInfo

```cpp
void NkInitializePlatformInfo()
```

Explicitly initializes the platform information

### NkGetPlatformName

```cpp
const nkentseu::nk_char *NkGetPlatformName()
```

Gets the readable name of the platform

### NkGetArchitectureName

```cpp
const nkentseu::nk_char *NkGetArchitectureName()
```

Gets the readable name of the CPU architecture

### NkHasSIMDFeature

```cpp
nkentseu::nk_bool NkHasSIMDFeature(const nkentseu::nk_char *feature)
```

Checks support for one specific SIMD extension

### NkGetCPUCoreCount

```cpp
nkentseu::nk_uint32 NkGetCPUCoreCount()
```

Gets the number of physical CPU cores

### NkGetCPUThreadCount

```cpp
nkentseu::nk_uint32 NkGetCPUThreadCount()
```

Gets the total number of hardware threads

### NkGetL1CacheSize

```cpp
nkentseu::nk_uint32 NkGetL1CacheSize()
```

Gets the size of the L1 cache

### NkGetL2CacheSize

```cpp
nkentseu::nk_uint32 NkGetL2CacheSize()
```

Gets the size of the L2 cache

### NkGetL3CacheSize

```cpp
nkentseu::nk_uint32 NkGetL3CacheSize()
```

Gets the size of the L3 cache

### NkGetCacheLineSize

```cpp
nkentseu::nk_uint32 NkGetCacheLineSize()
```

Gets the size of a cache line

### NkGetTotalMemory

```cpp
nkentseu::nk_uint64 NkGetTotalMemory()
```

Gets the total installed RAM

### NkGetAvailableMemory

```cpp
nkentseu::nk_uint64 NkGetAvailableMemory()
```

Gets the available (unallocated) RAM

### NkGetPageSize

```cpp
nkentseu::nk_uint32 NkGetPageSize()
```

Gets the size of a system memory page

### NkGetAllocationGranularity

```cpp
nkentseu::nk_uint32 NkGetAllocationGranularity()
```

Gets the allocation granularity of virtual memory

### NkIsDebugBuild

```cpp
nkentseu::nk_bool NkIsDebugBuild()
```

Checks whether the current build is a Debug build

### NkIsSharedLibrary

```cpp
nkentseu::nk_bool NkIsSharedLibrary()
```

Checks whether the code is built as a shared library

### NkGetBuildType

```cpp
const nkentseu::nk_char *NkGetBuildType()
```

Gets the build type as readable text

### NkGetEndianness

```cpp
nkentseu::platform::NkEndianness NkGetEndianness()
```

Detects the endianness of the system at run time

### NkIs64Bit

```cpp
nkentseu::nk_bool NkIs64Bit()
```

Checks whether the architecture is 64-bit

### NkPrintPlatformInfo

```cpp
void NkPrintPlatformInfo()
```

Prints the platform information on stdout

### NkIsAligned

```cpp
nkentseu::nk_bool NkIsAligned(const nkentseu::nk_ptr address, nkentseu::nk_size alignment)
```

Checks whether a memory address is aligned

### NkAlignAddress

```cpp
nkentseu::nk_ptr NkAlignAddress(nkentseu::nk_ptr address, nkentseu::nk_size alignment)
```

Rounds an address up to the next alignment boundary

### NkAlignAddressConst

```cpp
const nkentseu::nk_ptr NkAlignAddressConst(const nkentseu::nk_ptr address, nkentseu::nk_size alignment)
```

Rounds a const address up (const-correct version)

### NkGetPlatformName

```cpp
inline const nk_char *NkGetPlatformName() noexcept
```

Returns the name of the platform (compile time)

### NkGetPlatformVersion

```cpp
inline const nk_char *NkGetPlatformVersion() noexcept
```

Returns the version or description of the platform

### NkIsDesktop

```cpp
inline nk_bool NkIsDesktop() noexcept
```

Checks whether the platform is a desktop one

### NkIsMobile

```cpp
inline nk_bool NkIsMobile() noexcept
```

Checks whether the platform is a mobile one

### NkIsConsole

```cpp
inline nk_bool NkIsConsole() noexcept
```

Checks whether the platform is a game console

### NkIsEmbedded

```cpp
inline nk_bool NkIsEmbedded() noexcept
```

Checks whether the platform is embedded or constrained

### NkIsWeb

```cpp
inline nk_bool NkIsWeb() noexcept
```

Checks whether the platform is the web (WebAssembly)

### NkGetArchName

```cpp
inline const nk_char *NkGetArchName() noexcept
```

Returns the name of the CPU architecture

### NkGetArchVersion

```cpp
inline const nk_char *NkGetArchVersion() noexcept
```

Returns the version or description of the architecture

### NkIs64Bit

```cpp
inline nk_bool NkIs64Bit() noexcept
```

Checks whether the architecture is 64-bit

### NkIs32Bit

```cpp
inline nk_bool NkIs32Bit() noexcept
```

Checks whether the architecture is 32-bit

### NkIsLittleEndian

```cpp
inline nk_bool NkIsLittleEndian() noexcept
```

Checks whether the architecture is little-endian

### NkIsBigEndian

```cpp
inline nk_bool NkIsBigEndian() noexcept
```

Checks whether the architecture is big-endian

### NkGetCacheLineSize

```cpp
inline nk_uint32 NkGetCacheLineSize() noexcept
```

Returns the size of a cache line

### NkGetPageSize

```cpp
inline nk_uint32 NkGetPageSize() noexcept
```

Returns the size of a memory page

### NkGetWordSize

```cpp
inline nk_uint32 NkGetWordSize() noexcept
```

Returns the size of a machine word

### NkAlignUp

```cpp
template <typename T> inline T *NkAlignUp(T *addr, nk_size align) noexcept
```

Rounds a pointer up to the next alignment boundary

### NkAlignDown

```cpp
template <typename T> inline T *NkAlignDown(T *addr, nk_size align) noexcept
```

Rounds a pointer down to the previous alignment boundary

### NkIsAligned

```cpp
template <typename T> inline nk_bool NkIsAligned(const T *addr, nk_size align) noexcept
```

Checks whether a pointer is aligned on a given boundary

### NkCalculatePadding

```cpp
template <typename T> inline nk_size NkCalculatePadding(const T *addr, nk_size align) noexcept
```

Computes the padding needed to reach the alignment

### NkAllocateAligned

```cpp
nk_ptr NkAllocateAligned(nk_size size, nk_size alignment) noexcept
```

Allocates memory with a guaranteed alignment

### NkFreeAligned

```cpp
void NkFreeAligned(nk_ptr ptr) noexcept
```

Frees memory allocated with NkAllocateAligned

### NkIsPointerAligned

```cpp
nk_bool NkIsPointerAligned(const nk_ptr ptr, nk_size alignment) noexcept
```

Checks whether a pointer is aligned on a given boundary

### NkAllocateAlignedArray

```cpp
template <typename T> inline T *NkAllocateAlignedArray(nk_size count, nk_size alignment) noexcept
```

Allocates an array of elements with a guaranteed alignment

### NkConstructAligned

```cpp
template <typename T, typename... Args> inline T *NkConstructAligned(nk_ptr ptr, Args &&...args) noexcept
```

Builds an object in memory that is already allocated and aligned

### NkDestroyAligned

```cpp
template <typename T> inline void NkDestroyAligned(T *ptr) noexcept
```

Destroys an object built with NkConstructAligned

## Aliases

### NkVersion

```cpp
using NkVersion = nk_uint32
```

Alias for version numbers (Major.Minor.Patch, encoded)

### NkPlatformInfo

```cpp
typedef nkentseu::platform::NkPlatformInfo NkPlatformInfo
```



## Macros

### NKENTSEU_BUILTIN_FILE

```cpp
#define NKENTSEU_BUILTIN_FILE
```

Name of the current source file (MSVC builtin)

### NKENTSEU_BUILTIN_FUNCTION

```cpp
#define NKENTSEU_BUILTIN_FUNCTION
```

Name of the current function (MSVC builtin)

### NKENTSEU_BUILTIN_LINE

```cpp
#define NKENTSEU_BUILTIN_LINE
```

Current line number (MSVC builtin)

### NKENTSEU_BUILTIN_COLUMN

```cpp
#define NKENTSEU_BUILTIN_COLUMN
```

Current column number (MSVC builtin)

