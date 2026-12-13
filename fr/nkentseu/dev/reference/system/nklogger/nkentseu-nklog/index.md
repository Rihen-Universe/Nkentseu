# nkentseu::NkLog

Logger par défaut singleton avec API fluide pour usage simplifié

`#include "NKLogger/NkLog.h"`

## Hiérarchie

- Classes de base : NkLogger
- Classes dérivées : aucune

## Membres

### Instance

```cpp
static NkLog& Instance()
```

Obtient l'instance singleton du logger par défaut

### Initialize

```cpp
static void Initialize( const NkString& name = "default", const NkString& pattern = NkLoggerFormatter::NK_DETAILED_PATTERN, NkLogLevel level = NkLogLevel::NK_INFO )
```

Initialise le logger par défaut avec configuration personnalisée

### Shutdown

```cpp
static void Shutdown()
```

Nettoie et prépare la destruction du logger par défaut

### Named

```cpp
NkLog& Named(const NkString& name)
```

Définit le nom du logger et retourne *this pour chaînage

### Level

```cpp
NkLog& Level(NkLogLevel level)
```

Définit le niveau minimum de log et retourne *this pour chaînage

### Pattern

```cpp
NkLog& Pattern(const NkString& pattern)
```

Définit le pattern de formatage et retourne *this pour chaînage

### Source

```cpp
NkLog& Source(const char* sourceFile = nullptr, uint32 sourceLine = 0, const char* functionName = nullptr) override
```

Configure les métadonnées de source et retourne *this pour chaînage
