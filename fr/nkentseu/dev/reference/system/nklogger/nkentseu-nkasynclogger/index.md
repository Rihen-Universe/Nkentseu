# nkentseu::NkAsyncLogger

Logger asynchrone avec file d'attente et thread worker dédié

`#include "NKLogger/Sinks/NkAsyncSink.h"`

- Hérite de : NkLogger

## Tutoriels

- NKLogger : écrire le journal de ton programme
- Les exemples de NKLogger

## Descriptions des méthodes

### NkAsyncLogger

```cpp
NkAsyncLogger(const NkString &name, usize queueSize = 8192, uint32 flushInterval = 1000)
```

Constructeur avec nom et paramètres de configuration asynchrone

### ~NkAsyncLogger

```cpp
~NkAsyncLogger()
```

Destructeur : arrêt propre du worker et vidage de la file

### Flush

```cpp
void Flush() override
```

Force le flush des messages en attente et des sinks

### Start

```cpp
void Start()
```

Démarre le thread worker de traitement asynchrone

### Stop

```cpp
void Stop()
```

Arrête proprement le thread worker et vide la file

### IsRunning

```cpp
bool IsRunning() const
```

Vérifie si le thread worker est actuellement en cours d'exécution

### GetQueueSize

```cpp
usize GetQueueSize() const
```

Obtient le nombre courant de messages en attente dans la file

### SetMaxQueueSize

```cpp
void SetMaxQueueSize(usize size)
```

Définit la taille maximum de la file d'attente

### GetMaxQueueSize

```cpp
usize GetMaxQueueSize() const
```

Obtient la taille maximum configurée de la file d'attente

### SetFlushInterval

```cpp
void SetFlushInterval(uint32 ms)
```

Définit l'intervalle de flush périodique du worker

### GetFlushInterval

```cpp
uint32 GetFlushInterval() const
```

Obtient l'intervalle de flush périodique configuré

### SetOverflowPolicy

```cpp
void SetOverflowPolicy(NkAsyncOverflowPolicy policy)
```

Définit la politique de gestion de débordement de la file

### GetOverflowPolicy

```cpp
NkAsyncOverflowPolicy GetOverflowPolicy() const
```

Obtient la politique de débordement configurée
