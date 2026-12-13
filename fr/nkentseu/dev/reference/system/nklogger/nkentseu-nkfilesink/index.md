# nkentseu::NkFileSink

Sink pour l'écriture persistante des messages de log dans un fichier

`#include "NKLogger/Sinks/NkFileSink.h"`

- Hérite de : NkISink
- Hérité par : nkentseu::NkDailyFileSink, nkentseu::NkRotatingFileSink

## Tutoriels

- Ton premier programme avec NKLogger
- NKLogger : écrire le journal de ton programme
- Les exemples de NKLogger

## Descriptions des méthodes

### NkFileSink

```cpp
explicit NkFileSink(const NkString &filename, bool truncate = false)
```

Constructeur avec chemin de fichier et mode d'ouverture

### ~NkFileSink

```cpp
~NkFileSink() override
```

Destructeur : fermeture garantie du fichier

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Écrit un message formaté dans le fichier de log

### Flush

```cpp
void Flush() override
```

Force l'écriture immédiate des buffers vers le disque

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

### Open

```cpp
bool Open()
```

Ouvre le fichier cible (si non déjà ouvert)

### Close

```cpp
void Close()
```

Ferme le fichier cible et libère le FILE*

### IsOpen

```cpp
bool IsOpen() const
```

Vérifie si le fichier cible est actuellement ouvert

### GetFilename

```cpp
NkString GetFilename() const
```

Obtient le chemin du fichier cible

### SetFilename

```cpp
void SetFilename(const NkString &filename)
```

Définit un nouveau chemin de fichier cible

### GetFileSize

```cpp
usize GetFileSize() const
```

Obtient la taille actuelle du fichier sur disque

### SetTruncate

```cpp
void SetTruncate(bool truncate)
```

Définit le mode d'ouverture du fichier (truncate vs append)

### GetTruncate

```cpp
bool GetTruncate() const
```

Obtient le mode d'ouverture courant
