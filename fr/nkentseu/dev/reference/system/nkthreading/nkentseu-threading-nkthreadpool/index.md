# nkentseu::threading::NkThreadPool



`#include "NKThreading/NkThreadPool.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkThreadPool

```cpp
explicit NkThreadPool(nk_uint32 numWorkers = 0) noexcept
```

Constructeur : crée un pool avec N worker threads.

### ~NkThreadPool

```cpp
~NkThreadPool() noexcept
```

Destructeur : appelle Shutdown() automatiquement.

### NkThreadPool

```cpp
NkThreadPool(const NkThreadPool &) = delete
```

Constructeur de copie supprimé : pool non-copiable.

### operator=

```cpp
NkThreadPool &operator=(const NkThreadPool &) = delete
```

Opérateur d'affectation supprimé : pool non-affectable.

### NkThreadPool

```cpp
NkThreadPool(NkThreadPool &&) = delete
```

Constructeur de déplacement supprimé : non-déplaçable.

### operator=

```cpp
NkThreadPool &operator=(NkThreadPool &&) = delete
```

Opérateur de déplacement supprimé : non-déplaçable.

### Enqueue

```cpp
void Enqueue(Task task) noexcept
```

Soumet une tâche à exécution asynchrone.

### EnqueuePriority

```cpp
void EnqueuePriority(Task task, nk_int32 priority = 0) noexcept
```

Soumet une tâche avec priorité d'ordonnancement.

### EnqueueAffinity

```cpp
void EnqueueAffinity(Task task, nk_uint32 cpuCore) noexcept
```

Soumet une tâche avec affinité CPU préférée.

### ParallelFor

```cpp
template <typename Func> void ParallelFor(nk_size count, Func &&func, nk_size grainSize = 1) noexcept
```

Parallélise une boucle sur un range d'itérations.

### Join

```cpp
void Join() noexcept
```

Attend la completion de toutes les tâches soumises.

### Shutdown

```cpp
void Shutdown() noexcept
```

Arrête gracieusement le pool de threads.

### GetNumWorkers

```cpp
[[nodiscard]] nk_uint32 GetNumWorkers() const noexcept
```

Récupère le nombre de worker threads configurés.

### SetWorkerPriority

```cpp
void SetWorkerPriority(nk_int32 priority) noexcept
```

La priorite de scheduling de TOUS les workers (la meme echelle que NkThread::SetPriority : -2 a +2). Un groupe de fond (cuisson, ciel) passe sous le fil de l'image.

### GetQueueSize

```cpp
[[nodiscard]] nk_size GetQueueSize() const noexcept
```

Récupère le nombre approximatif de tâches en attente.

### GetTasksCompleted

```cpp
[[nodiscard]] nk_uint64 GetTasksCompleted() const noexcept
```

Récupère le nombre total de tâches complétées depuis le démarrage.

### GetGlobal

```cpp
static NkThreadPool &GetGlobal() noexcept
```

Récupère le pool global singleton (lazy initialization).
