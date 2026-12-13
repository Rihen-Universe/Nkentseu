# nkentseu::NkLoggerFormatter

Formate les messages de log selon un pattern configurable

`#include "NKLogger/NkLoggerFormatter.h"`


## Tutoriels

- NKLogger : écrire le journal de ton programme
- Les exemples de NKLogger

## Descriptions des méthodes

### NkLoggerFormatter

```cpp
NkLoggerFormatter()
```

Constructeur par défaut : utilise NK_DEFAULT_PATTERN

### NkLoggerFormatter

```cpp
explicit NkLoggerFormatter(const NkString &pattern)
```

Constructeur avec pattern personnalisé

### ~NkLoggerFormatter

```cpp
~NkLoggerFormatter() = default
```

Destructeur par défaut

### SetPattern

```cpp
void SetPattern(const NkString &pattern)
```

Définit un nouveau pattern de formatage

### GetPattern

```cpp
const NkString &GetPattern() const
```

Obtient le pattern de formatage courant

### Format

```cpp
NkString Format(const NkLogMessage &message)
```

Formate un message de log sans couleurs

### Format

```cpp
NkString Format(const NkLogMessage &message, bool useColors)
```

Formate un message de log avec option de couleurs

## Descriptions des constantes

### NK_DEFAULT_PATTERN

```cpp
static const char *NK_DEFAULT_PATTERN
```

Pattern par défaut : équilibré entre lisibilité et informations

### NK_SIMPLE_PATTERN

```cpp
static const char *NK_SIMPLE_PATTERN
```

Pattern minimal : uniquement le message

### NK_DETAILED_PATTERN

```cpp
static const char *NK_DETAILED_PATTERN
```

Pattern détaillé : toutes les métadonnées de debug

### NK_NKENTSEU_PATTERN

```cpp
static const char *NK_NKENTSEU_PATTERN
```

Pattern NKENTSEU : avec support des couleurs via %^%L%$

### NK_COLOR_PATTERN

```cpp
static const char *NK_COLOR_PATTERN
```

Pattern console : couleurs autour du niveau de log uniquement

### NK_JSON_PATTERN

```cpp
static const char *NK_JSON_PATTERN
```

Pattern JSON : pour ingestion dans systèmes de métriques

### NK_SHORT_PATTERN

```cpp
static const char *NK_SHORT_PATTERN
```

Pattern court pour production : "12:34:56 INF Message"

### NK_ISO8601_PATTERN

```cpp
static const char *NK_ISO8601_PATTERN
```

Pattern ISO 8601 : "2026-01-01T12:34:56.789Z [INF] Message"

### NK_SYSLOG_PATTERN

```cpp
static const char *NK_SYSLOG_PATTERN
```

Pattern syslog : "Jan 01 12:34:56 hostname logger[12345]: Message"
