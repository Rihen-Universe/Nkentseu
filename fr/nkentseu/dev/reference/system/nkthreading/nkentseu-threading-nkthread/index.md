# nkentseu::threading::NkThread



`#include "NKThreading/NkThread.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkThread

```cpp
NkThread() noexcept
```

Constructeur par défaut : thread non-initialisé.

### NkThread

```cpp
template <typename Func, typename = traits::NkEnableIf_t<!traits::NkIsSame_v<traits::NkDecay_t<Func>, NkThread>>> explicit NkThread(Func &&func) noexcept
```

Constructeur avec fonction : crée et démarre le thread.

### ~NkThread

```cpp
~NkThread()
```

Destructeur : détache automatiquement si thread joinable.

### NkThread

```cpp
NkThread(NkThread &&other) noexcept
```

Constructeur de déplacement : transfère la propriété du thread.

### operator=

```cpp
NkThread &operator=(NkThread &&other) noexcept
```

Opérateur d'affectation par déplacement.

### NkThread

```cpp
NkThread(const NkThread &) = delete
```

Constructeur de copie supprimé : thread non-copiable.

### operator=

```cpp
NkThread &operator=(const NkThread &) = delete
```

Opérateur d'affectation supprimé : thread non-affectable.

### Join

```cpp
void Join() noexcept
```

Attend la fin d'exécution du thread (bloquant).

### Detach

```cpp
void Detach() noexcept
```

Détache le thread : exécution indépendante jusqu'à completion.

### Joinable

```cpp
[[nodiscard]] nk_bool Joinable() const noexcept
```

Vérifie si le thread est joinable (peut être joint).

### GetID

```cpp
[[nodiscard]] ThreadId GetID() const noexcept
```

Récupère l'identifiant unique du thread.

### GetCurrentThreadId

```cpp
[[nodiscard]] static ThreadId GetCurrentThreadId() noexcept
```

Récupère l'identifiant du thread courant.

### SetName

```cpp
void SetName(const nk_char *name) noexcept
```

Définit un nom lisible pour le thread (debugging/profiling).

### SetAffinity

```cpp
void SetAffinity(nk_uint32 cpuCore) noexcept
```

Définit l'affinité CPU : pinning sur un core spécifique.

### SetPriority

```cpp
void SetPriority(nk_int32 priority) noexcept
```

Définit la priorité de scheduling du thread.

### GetCurrentCore

```cpp
[[nodiscard]] nk_uint32 GetCurrentCore() const noexcept
```

Récupère l'index du core CPU sur lequel le thread courant s'exécute.

### Start

```cpp
void Start(ThreadFunc &&function) noexcept
```

Démarre l'exécution du thread avec la fonction spécifiée.

## Descriptions des types membres

### ThreadFunc

```cpp
using ThreadFunc = NkFunction<void(void *userData)>
```

Type de fonction exécutable par le thread.

### ThreadId

```cpp
using ThreadId = nk_uint64
```

Type d'identifiant unique de thread.
