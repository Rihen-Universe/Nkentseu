# nkentseu::NkNullSink

Sink nul qui ignore silencieusement tous les messages de log

`#include "NKLogger/Sinks/NkNullSink.h"`

- Hérite de : NkISink

## Tutoriels

- NKLogger : écrire le journal de ton programme
- Les exemples de NKLogger

## Descriptions des méthodes

### NkNullSink

```cpp
NkNullSink()
```

Constructeur par défaut : aucune initialisation requise

### ~NkNullSink

```cpp
~NkNullSink() override
```

Destructeur par défaut : aucun cleanup requis

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Ignore silencieusement le message de log (no-op)

### Flush

```cpp
void Flush() override
```

No-op : aucun buffer à flush pour ce sink

### SetFormatter

```cpp
void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override
```

Ignore le formatter fourni (no-op)

### SetPattern

```cpp
void SetPattern(const NkString &pattern) override
```

Ignore le pattern fourni (no-op)

### GetFormatter

```cpp
NkLoggerFormatter *GetFormatter() const override
```

Retourne nullptr : aucun formatter associé à ce sink

### GetPattern

```cpp
NkString GetPattern() const override
```

Retourne une chaîne vide : aucun pattern associé à ce sink
