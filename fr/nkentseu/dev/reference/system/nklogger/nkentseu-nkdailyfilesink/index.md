# nkentseu::NkDailyFileSink

Sink pour écriture persistante avec rotation automatique quotidienne

`#include "NKLogger/Sinks/NkDailyFileSink.h"`

- Hérite de : NkFileSink

## Tutoriels

- NKLogger : écrire le journal de ton programme

## Descriptions des méthodes

### NkDailyFileSink

```cpp
NkDailyFileSink(const NkString &filename, int hour = 0, int minute = 0, usize maxDays = 0)
```

Constructeur avec paramètres de rotation quotidienne

### ~NkDailyFileSink

```cpp
~NkDailyFileSink() override
```

Destructeur : cleanup via NkFileSink

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Écrit un message et vérifie la rotation quotidienne si nécessaire

### SetRotationTime

```cpp
void SetRotationTime(int hour, int minute)
```

Définit l'heure et la minute de déclenchement de la rotation

### GetRotationHour

```cpp
int GetRotationHour() const
```

Obtient l'heure de rotation configurée

### GetRotationMinute

```cpp
int GetRotationMinute() const
```

Obtient la minute de rotation configurée

### SetMaxDays

```cpp
void SetMaxDays(usize maxDays)
```

Définit le nombre maximum de jours de backups à conserver

### GetMaxDays

```cpp
usize GetMaxDays() const
```

Obtient le nombre maximum de jours configuré pour la conservation

### Rotate

```cpp
bool Rotate()
```

Force la rotation du fichier indépendamment de la date courante
