# nkentseu::NkLogMessage

Représentation complète d'un message de log avec métadonnées

`#include "NKLogger/NkLogMessage.h"`


## Tutoriels

- NKLogger : écrire le journal de ton programme
- Les exemples de NKLogger

## Descriptions des propriétés

### timestamp

```cpp
uint64 timestamp
```

Timestamp en nanosecondes depuis Unix epoch (UTC)

### threadId

```cpp
uint32 threadId
```

ID numérique unique du thread émetteur

### threadName

```cpp
NkString threadName
```

Nom lisible du thread (optionnel, peut être vide)

### level

```cpp
NkLogLevel level
```

Niveau de sévérité du message

### message

```cpp
NkString message
```

Contenu textuel du message de log

### loggerName

```cpp
NkString loggerName
```

Nom du logger émetteur (hiérarchie pointée optionnelle)

### sourceFile

```cpp
NkString sourceFile
```

Chemin du fichier source ayant émis le log

### sourceLine

```cpp
uint32 sourceLine
```

Numéro de ligne dans le fichier source

### functionName

```cpp
NkString functionName
```

Nom de la fonction/méthode émettrice

## Descriptions des méthodes

### NkLogMessage

```cpp
NkLogMessage()
```

Constructeur par défaut - initialise avec valeurs neutres

### NkLogMessage

```cpp
NkLogMessage(NkLogLevel lvl, const NkString &msg, const NkString &logger = "")
```

Constructeur avec niveau et message uniquement

### NkLogMessage

```cpp
NkLogMessage(NkLogLevel lvl, const NkString &msg, const NkString &file, uint32 line, const NkString &func, const NkString &logger = "")
```

Constructeur complet avec métadonnées de source

### ~NkLogMessage

```cpp
~NkLogMessage() = default
```

Destructeur par défaut - libération automatique des NkString

### Reset

```cpp
void Reset()
```

Réinitialise tous les champs aux valeurs par défaut

### IsValid

```cpp
bool IsValid() const
```

Vérifie la validité minimale du message pour traitement

### GetLocalTime

```cpp
tm GetLocalTime() const
```

Convertit le timestamp en structure tm locale (thread-safe)

### GetUTCTime

```cpp
tm GetUTCTime() const
```

Convertit le timestamp en structure tm UTC (thread-safe)

### GetMillis

```cpp
uint64 GetMillis() const
```

Obtient le timestamp en millisecondes depuis epoch

### GetMicros

```cpp
uint64 GetMicros() const
```

Obtient le timestamp en microsecondes depuis epoch

### GetSeconds

```cpp
double GetSeconds() const
```

Obtient le timestamp en secondes depuis epoch (avec fraction)
