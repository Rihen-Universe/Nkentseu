# nkentseu::NkRegistry



`#include "NKLogger/NkRegistry.h"`


## Tutoriels

- Ton premier programme avec NKLogger
- NKLogger : écrire le journal de ton programme
- Les exemples de NKLogger

## Descriptions des méthodes

### Instance

```cpp
static NkRegistry &Instance()
```

Obtient l'instance singleton du registre

### Initialize

```cpp
static void Initialize()
```

Initialise le registre avec des paramètres par défaut

### Shutdown

```cpp
static void Shutdown()
```

Nettoie le registre (détruit tous les loggers)

### Register

```cpp
bool Register(memory::NkSharedPtr<NkLogger> logger)
```

Enregistre un logger dans le registre

### Unregister

```cpp
bool Unregister(const NkString &name)
```

Désenregistre un logger du registre

### Get

```cpp
memory::NkSharedPtr<NkLogger> Get(const NkString &name)
```

Obtient un logger par son nom

### GetOrCreate

```cpp
memory::NkSharedPtr<NkLogger> GetOrCreate(const NkString &name)
```

Obtient un logger par son nom (crée si non existant)

### Exists

```cpp
bool Exists(const NkString &name) const
```

Vérifie si un logger existe

### Clear

```cpp
void Clear()
```

Supprime tous les loggers du registre

### GetLoggerNames

```cpp
NkVector<NkString> GetLoggerNames() const
```

Obtient la liste de tous les noms de loggers

### GetLoggerCount

```cpp
usize GetLoggerCount() const
```

Obtient le nombre de loggers enregistrés

### SetGlobalLevel

```cpp
void SetGlobalLevel(NkLogLevel level)
```

Définit le niveau de log global

### GetGlobalLevel

```cpp
NkLogLevel GetGlobalLevel() const
```

Obtient le niveau de log global

### SetGlobalPattern

```cpp
void SetGlobalPattern(const NkString &pattern)
```

Définit le pattern global

### GetGlobalPattern

```cpp
NkString GetGlobalPattern() const
```

Obtient le pattern global

### FlushAll

```cpp
void FlushAll()
```

Force le flush de tous les loggers

### SetDefaultLogger

```cpp
void SetDefaultLogger(memory::NkSharedPtr<NkLogger> logger)
```

Définit le logger par défaut

### GetDefaultLogger

```cpp
memory::NkSharedPtr<NkLogger> GetDefaultLogger()
```

Obtient le logger par défaut

### CreateDefaultLogger

```cpp
memory::NkSharedPtr<NkLogger> CreateDefaultLogger()
```

Crée un logger par défaut avec console sink
