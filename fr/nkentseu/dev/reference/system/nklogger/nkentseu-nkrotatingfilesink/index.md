# nkentseu::NkRotatingFileSink

Sink pour écriture persistante avec rotation automatique basée sur la taille

`#include "NKLogger/Sinks/NkRotatingFileSink.h"`

- Hérite de : NkFileSink

## Tutoriels

- Ton premier programme avec NKLogger
- NKLogger : écrire le journal de ton programme
- Les exemples de NKLogger

## Descriptions des méthodes

### NkRotatingFileSink

```cpp
NkRotatingFileSink(const NkString &filename, usize maxSize, usize maxFiles)
```

Constructeur avec paramètres de rotation

### ~NkRotatingFileSink

```cpp
~NkRotatingFileSink() override
```

Destructeur : cleanup via NkFileSink

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Écrit un message et vérifie la rotation si nécessaire

### SetMaxSize

```cpp
void SetMaxSize(usize maxSize)
```

Définit la taille maximum déclenchant la rotation

### GetMaxSize

```cpp
usize GetMaxSize() const
```

Obtient la taille maximum configurée pour la rotation

### SetMaxFiles

```cpp
void SetMaxFiles(usize maxFiles)
```

Définit le nombre maximum de fichiers historiques à conserver

### GetMaxFiles

```cpp
usize GetMaxFiles() const
```

Obtient le nombre maximum de fichiers historiques configuré

### Rotate

```cpp
bool Rotate()
```

Force la rotation du fichier indépendamment de la taille courante
