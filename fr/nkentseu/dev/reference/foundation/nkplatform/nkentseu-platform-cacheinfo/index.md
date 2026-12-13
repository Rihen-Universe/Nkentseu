# nkentseu::platform::CacheInfo

Informations sur la hiérarchie de cache du CPU

`#include "NKPlatform/NkCPUFeatures.h"`


## Descriptions des propriétés

### lineSize

```cpp
int32_t lineSize
```

Taille d'une ligne de cache en octets

### l1DataSize

```cpp
int32_t l1DataSize
```

Taille du cache L1 données en KB

### l1InstructionSize

```cpp
int32_t l1InstructionSize
```

Taille du cache L1 instructions en KB

### l2Size

```cpp
int32_t l2Size
```

Taille du cache L2 en KB

### l3Size

```cpp
int32_t l3Size
```

Taille du cache L3 en KB

## Descriptions des méthodes

### CacheInfo

```cpp
CacheInfo()
```

Constructeur par défaut avec valeurs conservatrices
