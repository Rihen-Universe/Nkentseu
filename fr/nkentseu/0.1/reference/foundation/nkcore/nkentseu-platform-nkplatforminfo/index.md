# nkentseu::platform::NkPlatformInfo

Informations complètes sur la plateforme runtime

`#include "NKCore/NkPlatform.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### platform

```cpp
NkPlatformType platform
```

Type de plateforme détectée

### architecture

```cpp
NkArchitectureType architecture
```

Type d'architecture CPU détectée

### osName

```cpp
const nk_char *osName
```

Nom lisible de l'OS (ex: "Windows", "Linux")

### osVersion

```cpp
const nk_char *osVersion
```

Version de l'OS (ex: "10.0.19041", "5.15.0")

### archName

```cpp
const nk_char *archName
```

Nom lisible de l'architecture (ex: "x86_64", "ARM64")

### compilerName

```cpp
const nk_char *compilerName
```

Nom du compilateur (ex: "MSVC", "GCC", "Clang")

### compilerVersion

```cpp
const nk_char *compilerVersion
```

Version du compilateur (ex: "19.29", "11.3.0")

### cpuCoreCount

```cpp
nk_uint32 cpuCoreCount
```

Nombre de cœurs physiques

### cpuThreadCount

```cpp
nk_uint32 cpuThreadCount
```

Nombre de threads matériels (incluant hyperthreading)

### cpuL1CacheSize

```cpp
nk_uint32 cpuL1CacheSize
```

Taille du cache L1 en bytes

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

RAM totale installée en bytes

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

Support des instructions SSE (x86)

### hasSSE2

```cpp
nk_bool hasSSE2
```

Support des instructions SSE2

### hasSSE3

```cpp
nk_bool hasSSE3
```

Support des instructions SSE3

### hasSSE4_1

```cpp
nk_bool hasSSE4_1
```

Support des instructions SSE4.1

### hasSSE4_2

```cpp
nk_bool hasSSE4_2
```

Support des instructions SSE4.2

### hasAVX

```cpp
nk_bool hasAVX
```

Support des instructions AVX

### hasAVX2

```cpp
nk_bool hasAVX2
```

Support des instructions AVX2

### hasAVX512

```cpp
nk_bool hasAVX512
```

Support des instructions AVX-512

### hasNEON

```cpp
nk_bool hasNEON
```

Support des instructions NEON (ARM)

### isLittleEndian

```cpp
nk_bool isLittleEndian
```

true si architecture little-endian

### is64Bit

```cpp
nk_bool is64Bit
```

true si architecture 64-bit

### endianness

```cpp
NkEndianness endianness
```

Type d'endianness détecté

### isDebugBuild

```cpp
nk_bool isDebugBuild
```

true si compilation en mode Debug

### isSharedLibrary

```cpp
nk_bool isSharedLibrary
```

true si bibliothèque partagée (.dll/.so/.dylib)

### buildType

```cpp
const nk_char *buildType
```

Type de build : "Debug", "Release", etc.

### hasThreading

```cpp
nk_bool hasThreading
```

true si support du multi-threading

### hasVirtualMemory

```cpp
nk_bool hasVirtualMemory
```

true si support de la mémoire virtuelle

### hasFileSystem

```cpp
nk_bool hasFileSystem
```

true si accès au système de fichiers

### hasNetwork

```cpp
nk_bool hasNetwork
```

true si support réseau (sockets, etc.)

### display

```cpp
NkDisplayType display
```

Type de système d'affichage détecté

### graphicsApi

```cpp
NkGraphicsAPI graphicsApi
```

API graphique détectée ou sélectionnée

### graphicsApiVersion

```cpp
NkVersionInfo graphicsApiVersion
```

Version de l'API graphique
