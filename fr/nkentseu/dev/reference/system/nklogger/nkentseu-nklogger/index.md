# nkentseu::NkLogger

Classe principale du système de logging avec support multi-sink

`#include "NKLogger/NkLogger.h"`

- Hérité par : nkentseu::NkLog, nkentseu::NkAsyncLogger

## Tutoriels

- Ton premier programme avec NKLogger
- NKLogger : écrire le journal de ton programme
- Les exemples de NKLogger

## Descriptions des méthodes

### NkLogger

```cpp
explicit NkLogger(const NkString& name)
```

Constructeur avec nom identifiant le logger

### ~NkLogger

```cpp
~NkLogger()
```

Destructeur : flush et cleanup des ressources

### AddSink

```cpp
void AddSink(memory::NkSharedPtr<NkISink> sink)
```

Ajoute un sink à la liste de destinations de ce logger

### ClearSinks

```cpp
void ClearSinks()
```

Supprime tous les sinks attachés à ce logger

### GetSinkCount

```cpp
usize GetSinkCount() const
```

Obtient le nombre de sinks actuellement attachés

### SetFormatter

```cpp
void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter)
```

Définit le formatter utilisé par tous les sinks de ce logger

### SetPattern

```cpp
void SetPattern(const NkString& pattern)
```

Définit le pattern de formatage via création interne de formatter

### SetLevel

```cpp
void SetLevel(NkLogLevel level)
```

Définit le niveau minimum de log pour ce logger

### GetLevel

```cpp
NkLogLevel GetLevel() const
```

Obtient le niveau minimum de log configuré

### ShouldLog

```cpp
bool ShouldLog(NkLogLevel level) const
```

Vérifie si un niveau de log donné devrait être traité

### Log

```cpp
template<typename... Args> void Log(NkLogLevel level, NkStringView format, Args&&... args)
```

Log typé avec formatage positionnel et arguments variadiques

### Trace

```cpp
template<typename... Args> void Trace(NkStringView format, Args&&... args)
```

Log trace avec formatage positionnel

### Debug

```cpp
template<typename... Args> void Debug(NkStringView format, Args&&... args)
```

Log debug avec formatage positionnel

### Info

```cpp
template<typename... Args> void Info(NkStringView format, Args&&... args)
```

Log info avec formatage positionnel

### Warn

```cpp
template<typename... Args> void Warn(NkStringView format, Args&&... args)
```

Log warning avec formatage positionnel

### Error

```cpp
template<typename... Args> void Error(NkStringView format, Args&&... args)
```

Log error avec formatage positionnel

### Critical

```cpp
template<typename... Args> void Critical(NkStringView format, Args&&... args)
```

Log critical avec formatage positionnel

### Fatal

```cpp
template<typename... Args> void Fatal(NkStringView format, Args&&... args)
```

Log fatal avec formatage positionnel

### Logf

```cpp
template<typename... Args> void Logf(NkLogLevel level, const char* format, Args&&... args)
```

Log avec format string style printf et arguments variadiques

### Logf

```cpp
template<typename... Args> void Logf(NkLogLevel level, const char* file, int line, const char* func, const char* format, Args&&... args)
```

Log printf-style avec informations de source explicites

### Tracef

```cpp
template<typename... Args> void Tracef(const char* format, Args&&... args)
```



### Debugf

```cpp
template<typename... Args> void Debugf(const char* format, Args&&... args)
```



### Infof

```cpp
template<typename... Args> void Infof(const char* format, Args&&... args)
```



### Warnf

```cpp
template<typename... Args> void Warnf(const char* format, Args&&... args)
```



### Errorf

```cpp
template<typename... Args> void Errorf(const char* format, Args&&... args)
```



### Criticalf

```cpp
template<typename... Args> void Criticalf(const char* format, Args&&... args)
```



### Fatalf

```cpp
template<typename... Args> void Fatalf(const char* format, Args&&... args)
```



### Log

```cpp
void Log(NkLogLevel level)
```

Log avec message littéral et niveau explicite

### Trace

```cpp
void Trace()
```

Log trace avec message littéral

### Debug

```cpp
void Debug()
```

Log debug avec message littéral

### Info

```cpp
void Info()
```

Log info avec message littéral

### Warn

```cpp
void Warn()
```

Log warning avec message littéral

### Error

```cpp
void Error()
```

Log error avec message littéral

### Critical

```cpp
void Critical()
```

Log critical avec message littéral

### Fatal

```cpp
void Fatal()
```

Log fatal avec message littéral

### Logf

```cpp
void Logf(NkLogLevel level)
```

Log avec message littéral et niveau explicite

### Tracef

```cpp
void Tracef()
```

Log trace avec message littéral

### Debugf

```cpp
void Debugf()
```

Log debug avec message littéral

### Infof

```cpp
void Infof()
```

Log info avec message littéral

### Warnf

```cpp
void Warnf()
```

Log warning avec message littéral

### Errorf

```cpp
void Errorf()
```

Log error avec message littéral

### Criticalf

```cpp
void Criticalf()
```

Log critical avec message littéral

### Fatalf

```cpp
void Fatalf()
```

Log fatal avec message littéral

### Source

```cpp
virtual NkLogger& Source(const char* sourceFile = nullptr, uint32 sourceLine = 0, const char* functionName = nullptr)
```

Configure les métadonnées de source pour le prochain log

### Flush

```cpp
virtual void Flush()
```

Force l'écriture immédiate des buffers de tous les sinks

### GetName

```cpp
const NkString& GetName() const
```

Obtient le nom identifiant ce logger

### IsEnabled

```cpp
bool IsEnabled() const
```

Vérifie si ce logger est actuellement activé

### SetEnabled

```cpp
void SetEnabled(bool enabled)
```

Active ou désactive temporairement ce logger
