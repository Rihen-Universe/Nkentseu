# nkentseu::NkDistributingSink

Sink composite qui distribue les messages à plusieurs sous-sinks

`#include "NKLogger/Sinks/NkDistributingSink.h"`

- Hérite de : NkISink

## Tutoriels

- NKLogger : écrire le journal de ton programme
- Les exemples de NKLogger

## Descriptions des méthodes

### NkDistributingSink

```cpp
NkDistributingSink()
```

Constructeur par défaut : collection vide de sous-sinks

### NkDistributingSink

```cpp
explicit NkDistributingSink(const NkVector<memory::NkSharedPtr<NkISink>> &sinks)
```

Constructeur avec liste initiale de sous-sinks

### ~NkDistributingSink

```cpp
~NkDistributingSink() override
```

Destructeur : libération des références partagées

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Distribue un message de log à tous les sous-sinks valides

### Flush

```cpp
void Flush() override
```

Force le flush de tous les sous-sinks pour persistance garantie

### SetFormatter

```cpp
void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override
```

Définit le formatter pour tous les sous-sinks via clonage

### SetPattern

```cpp
void SetPattern(const NkString &pattern) override
```

Définit le pattern de formatage pour tous les sous-sinks

### GetFormatter

```cpp
NkLoggerFormatter *GetFormatter() const override
```

Obtient le formatter du premier sous-sink non-null (si disponible)

### GetPattern

```cpp
NkString GetPattern() const override
```

Obtient le pattern du premier sous-sink non-null (si disponible)

### AddSink

```cpp
void AddSink(memory::NkSharedPtr<NkISink> sink)
```

Ajoute un sous-sink à la collection de distribution

### RemoveSink

```cpp
void RemoveSink(memory::NkSharedPtr<NkISink> sink)
```

Supprime un sous-sink spécifique de la collection de distribution

### ClearSinks

```cpp
void ClearSinks()
```

Supprime tous les sous-sinks de la collection

### GetSinks

```cpp
NkVector<memory::NkSharedPtr<NkISink>> GetSinks() const
```

Obtient une copie de la collection courante de sous-sinks

### GetSinkCount

```cpp
usize GetSinkCount() const
```

Obtient le nombre courant de sous-sinks dans la collection

### ContainsSink

```cpp
bool ContainsSink(memory::NkSharedPtr<NkISink> sink) const
```

Vérifie si un sink spécifique est présent dans la collection
