# NkRegistry.h

`#include "NKLogger/NkRegistry.h"`

## Types

- [nkentseu::NkRegistry](../nkentseu-nkregistry/index.md)

## Fonctions

### GetLogger

```cpp
memory::NkSharedPtr<NkLogger> GetLogger(const NkString &name)
```

Obtient un logger par son nom

### GetDefaultLogger

```cpp
memory::NkSharedPtr<NkLogger> GetDefaultLogger()
```

Obtient le logger par défaut

### CreateLogger

```cpp
memory::NkSharedPtr<NkLogger> CreateLogger(const NkString &name)
```

Crée un logger avec un nom spécifique

### DropAll

```cpp
void DropAll()
```

Supprime tous les loggers

### Drop

```cpp
void Drop(const NkString &name)
```

Supprime un logger spécifique

