# nkentseu::NkISink

Interface de base pour tous les sinks (destinations) de logging

`#include "NKLogger/NkSink.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : nkentseu::NkConsoleSink, nkentseu::NkDistributingSink, nkentseu::NkFileSink, nkentseu::NkNullSink

## Membres

### ~NkISink

```cpp
virtual ~NkISink()
```

Destructeur virtuel par défaut

### Log

```cpp
virtual void Log(const NkLogMessage &message) = 0
```

Écrit un message de log vers la destination du sink

### Flush

```cpp
virtual void Flush() = 0
```

Force l'écriture immédiate des données en buffer

### SetFormatter

```cpp
virtual void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) = 0
```

Définit le formatter utilisé par ce sink

### SetPattern

```cpp
virtual void SetPattern(const NkString &pattern) = 0
```

Définit le pattern de formatage via création interne de formatter

### GetFormatter

```cpp
virtual NkLoggerFormatter *GetFormatter() const = 0
```

Obtient le formatter courant utilisé par ce sink

### GetPattern

```cpp
virtual NkString GetPattern() const = 0
```

Obtient le pattern de formatage courant

### SetLevel

```cpp
virtual void SetLevel(NkLogLevel level)
```

Définit le niveau minimum de log pour ce sink

### GetLevel

```cpp
virtual NkLogLevel GetLevel() const
```

Obtient le niveau minimum de log configuré pour ce sink

### ShouldLog

```cpp
virtual bool ShouldLog(NkLogLevel level) const
```

Vérifie si un niveau de log donné devrait être traité par ce sink

### SetEnabled

```cpp
virtual void SetEnabled(bool enabled)
```

Active ou désactive temporairement ce sink sans le supprimer

### IsEnabled

```cpp
virtual bool IsEnabled() const
```

Vérifie si ce sink est actuellement activé

### GetName

```cpp
virtual NkString GetName() const
```

Obtient le nom identifiant ce sink

### SetName

```cpp
virtual void SetName(const NkString &name)
```

Définit le nom identifiant ce sink
