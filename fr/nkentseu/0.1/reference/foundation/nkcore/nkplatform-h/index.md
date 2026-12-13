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

## Fonctions

### NkGetPlatformInfo

```cpp
const nkentseu::platform::NkPlatformInfo *NkGetPlatformInfo()
```

Récupère les informations complètes de la plateforme

### NkInitializePlatformInfo

```cpp
void NkInitializePlatformInfo()
```

Initialise explicitement les informations plateforme

### NkGetPlatformName

```cpp
const nkentseu::nk_char *NkGetPlatformName()
```

Récupère le nom lisible de la plateforme

### NkGetArchitectureName

```cpp
const nkentseu::nk_char *NkGetArchitectureName()
```

Récupère le nom lisible de l'architecture CPU

### NkHasSIMDFeature

```cpp
nkentseu::nk_bool NkHasSIMDFeature(const nkentseu::nk_char *feature)
```

Vérifie le support d'une extension SIMD spécifique

### NkGetCPUCoreCount

```cpp
nkentseu::nk_uint32 NkGetCPUCoreCount()
```

Récupère le nombre de cœurs CPU physiques

### NkGetCPUThreadCount

```cpp
nkentseu::nk_uint32 NkGetCPUThreadCount()
```

Récupère le nombre total de threads matériels

### NkGetL1CacheSize

```cpp
nkentseu::nk_uint32 NkGetL1CacheSize()
```

Récupère la taille du cache L1

### NkGetL2CacheSize

```cpp
nkentseu::nk_uint32 NkGetL2CacheSize()
```

Récupère la taille du cache L2

### NkGetL3CacheSize

```cpp
nkentseu::nk_uint32 NkGetL3CacheSize()
```

Récupère la taille du cache L3

### NkGetCacheLineSize

```cpp
nkentseu::nk_uint32 NkGetCacheLineSize()
```

Récupère la taille de ligne de cache

### NkGetTotalMemory

```cpp
nkentseu::nk_uint64 NkGetTotalMemory()
```

Récupère la RAM totale installée

### NkGetAvailableMemory

```cpp
nkentseu::nk_uint64 NkGetAvailableMemory()
```

Récupère la RAM disponible (non-allouée)

### NkGetPageSize

```cpp
nkentseu::nk_uint32 NkGetPageSize()
```

Récupère la taille de page mémoire système

### NkGetAllocationGranularity

```cpp
nkentseu::nk_uint32 NkGetAllocationGranularity()
```

Récupère la granularité d'allocation mémoire virtuelle

### NkIsDebugBuild

```cpp
nkentseu::nk_bool NkIsDebugBuild()
```

Vérifie si le build courant est en mode Debug

### NkIsSharedLibrary

```cpp
nkentseu::nk_bool NkIsSharedLibrary()
```

Vérifie si le code est compilé en bibliothèque partagée

### NkGetBuildType

```cpp
const nkentseu::nk_char *NkGetBuildType()
```

Récupère le type de build en chaîne lisible

### NkGetEndianness

```cpp
nkentseu::platform::NkEndianness NkGetEndianness()
```

Détecte l'endianness du système au runtime

### NkIs64Bit

```cpp
nkentseu::nk_bool NkIs64Bit()
```

Vérifie si l'architecture est 64-bit

### NkPrintPlatformInfo

```cpp
void NkPrintPlatformInfo()
```

Affiche les informations plateforme sur stdout

### NkIsAligned

```cpp
nkentseu::nk_bool NkIsAligned(const nkentseu::nk_ptr address, nkentseu::nk_size alignment)
```

Vérifie si une adresse mémoire est alignée

### NkAlignAddress

```cpp
nkentseu::nk_ptr NkAlignAddress(nkentseu::nk_ptr address, nkentseu::nk_size alignment)
```

Aligne une adresse vers le haut à la prochaine borne d'alignement

### NkAlignAddressConst

```cpp
const nkentseu::nk_ptr NkAlignAddressConst(const nkentseu::nk_ptr address, nkentseu::nk_size alignment)
```

Aligne une adresse const vers le haut (version const-correct)

### NkGetPlatformName

```cpp
inline const nk_char *NkGetPlatformName() noexcept
```

Retourne le nom de la plateforme (compile-time)

### NkGetPlatformVersion

```cpp
inline const nk_char *NkGetPlatformVersion() noexcept
```

Retourne la version/description de la plateforme

### NkIsDesktop

```cpp
inline nk_bool NkIsDesktop() noexcept
```

Vérifie si la plateforme est de type desktop

### NkIsMobile

```cpp
inline nk_bool NkIsMobile() noexcept
```

Vérifie si la plateforme est de type mobile

### NkIsConsole

```cpp
inline nk_bool NkIsConsole() noexcept
```

Vérifie si la plateforme est une console de jeu

### NkIsEmbedded

```cpp
inline nk_bool NkIsEmbedded() noexcept
```

Vérifie si la plateforme est embarquée/contrainte

### NkIsWeb

```cpp
inline nk_bool NkIsWeb() noexcept
```

Vérifie si la plateforme est web/WebAssembly

### NkGetArchName

```cpp
inline const nk_char *NkGetArchName() noexcept
```

Retourne le nom de l'architecture CPU

### NkGetArchVersion

```cpp
inline const nk_char *NkGetArchVersion() noexcept
```

Retourne la version/description de l'architecture

### NkIs64Bit

```cpp
inline nk_bool NkIs64Bit() noexcept
```

Vérifie si l'architecture est 64-bit

### NkIs32Bit

```cpp
inline nk_bool NkIs32Bit() noexcept
```

Vérifie si l'architecture est 32-bit

### NkIsLittleEndian

```cpp
inline nk_bool NkIsLittleEndian() noexcept
```

Vérifie si l'architecture est little-endian

### NkIsBigEndian

```cpp
inline nk_bool NkIsBigEndian() noexcept
```

Vérifie si l'architecture est big-endian

### NkGetCacheLineSize

```cpp
inline nk_uint32 NkGetCacheLineSize() noexcept
```

Retourne la taille de ligne de cache

### NkGetPageSize

```cpp
inline nk_uint32 NkGetPageSize() noexcept
```

Retourne la taille de page mémoire

### NkGetWordSize

```cpp
inline nk_uint32 NkGetWordSize() noexcept
```

Retourne la taille de mot machine

### NkAlignUp

```cpp
template <typename T> inline T *NkAlignUp(T *addr, nk_size align) noexcept
```

Aligne un pointeur vers le haut à la prochaine borne d'alignement

### NkAlignDown

```cpp
template <typename T> inline T *NkAlignDown(T *addr, nk_size align) noexcept
```

Aligne un pointeur vers le bas à la borne d'alignement inférieure

### NkIsAligned

```cpp
template <typename T> inline nk_bool NkIsAligned(const T *addr, nk_size align) noexcept
```

Vérifie si un pointeur est aligné sur une borne donnée

### NkCalculatePadding

```cpp
template <typename T> inline nk_size NkCalculatePadding(const T *addr, nk_size align) noexcept
```

Calcule le padding nécessaire pour atteindre l'alignement

### NkAllocateAligned

```cpp
nk_ptr NkAllocateAligned(nk_size size, nk_size alignment) noexcept
```

Alloue de la mémoire avec alignement garanti

### NkFreeAligned

```cpp
void NkFreeAligned(nk_ptr ptr) noexcept
```

Libère de la mémoire allouée avec NkAllocateAligned

### NkIsPointerAligned

```cpp
nk_bool NkIsPointerAligned(const nk_ptr ptr, nk_size alignment) noexcept
```

Vérifie si un pointeur est aligné sur une borne donnée

### NkAllocateAlignedArray

```cpp
template <typename T> inline T *NkAllocateAlignedArray(nk_size count, nk_size alignment) noexcept
```

Alloue un tableau d'éléments avec alignement garanti

### NkConstructAligned

```cpp
template <typename T, typename... Args> inline T *NkConstructAligned(nk_ptr ptr, Args &&...args) noexcept
```

Construit un objet dans de la mémoire pré-allouée et alignée

### NkDestroyAligned

```cpp
template <typename T> inline void NkDestroyAligned(T *ptr) noexcept
```

Détruit un objet construit via NkConstructAligned

## Alias

### NkVersion

```cpp
using NkVersion = nk_uint32
```

Alias pour les numéros de version (Major.Minor.Patch encodés)

### NkPlatformInfo

```cpp
typedef nkentseu::platform::NkPlatformInfo NkPlatformInfo
```



## Macros

### NKENTSEU_BUILTIN_FILE

```cpp
#define NKENTSEU_BUILTIN_FILE
```

Nom du fichier source courant (MSVC builtin)

### NKENTSEU_BUILTIN_FUNCTION

```cpp
#define NKENTSEU_BUILTIN_FUNCTION
```

Nom de la fonction courante (MSVC builtin)

### NKENTSEU_BUILTIN_LINE

```cpp
#define NKENTSEU_BUILTIN_LINE
```

Numéro de ligne courant (MSVC builtin)

### NKENTSEU_BUILTIN_COLUMN

```cpp
#define NKENTSEU_BUILTIN_COLUMN
```

Numéro de colonne courant (MSVC builtin)

