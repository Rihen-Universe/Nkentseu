# nkentseu::NkConsoleSink

Sink pour l'écriture des messages de log vers la console avec couleurs

`#include "NKLogger/Sinks/NkConsoleSink.h"`

- Hérite de : NkISink

## Tutoriels

- Ton premier programme avec NKLogger
- NKLogger : écrire le journal de ton programme
- Les exemples de NKLogger

## Descriptions des méthodes

### NkConsoleSink

```cpp
NkConsoleSink()
```

Constructeur par défaut : stdout avec couleurs activées

### NkConsoleSink

```cpp
explicit NkConsoleSink(NkConsoleStream stream, bool useColors = true)
```

Constructeur avec flux et option de couleurs personnalisés

### ~NkConsoleSink

```cpp
~NkConsoleSink() override
```

Destructeur : flush garanti avant destruction

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Écrit un message formaté vers la console appropriée

### Flush

```cpp
void Flush() override
```

Force l'écriture immédiate des buffers console

### SetFormatter

```cpp
void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override
```

Définit le formatter utilisé par ce sink

### SetPattern

```cpp
void SetPattern(const NkString &pattern) override
```

Définit le pattern de formatage via création interne de formatter

### GetFormatter

```cpp
NkLoggerFormatter *GetFormatter() const override
```

Obtient le formatter courant utilisé par ce sink

### GetPattern

```cpp
NkString GetPattern() const override
```

Obtient le pattern de formatage courant

### SetColorEnabled

```cpp
void SetColorEnabled(bool enable)
```

Active ou désactive l'usage des couleurs dans la sortie console

### IsColorEnabled

```cpp
bool IsColorEnabled() const
```

Vérifie si les couleurs sont activées pour ce sink

### SetStream

```cpp
void SetStream(NkConsoleStream stream)
```

Définit le flux de console principal pour ce sink

### GetStream

```cpp
NkConsoleStream GetStream() const
```

Obtient le flux de console configuré pour ce sink

### SetUseStderrForErrors

```cpp
void SetUseStderrForErrors(bool enable)
```

Configure l'usage de stderr pour les niveaux d'erreur

### IsUsingStderrForErrors

```cpp
bool IsUsingStderrForErrors() const
```

Vérifie si le sink route les erreurs vers stderr
