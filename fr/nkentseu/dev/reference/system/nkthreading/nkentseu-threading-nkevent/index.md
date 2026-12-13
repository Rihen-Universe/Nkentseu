# nkentseu::threading::NkEvent



`#include "NKThreading/Synchronization/NkEvent.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- Ton premier programme avec NKFileSystem
- NKThreading : plusieurs fils d'exécution en sécurité
- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKThreading
- Les exemples de NKFileSystem

## Descriptions des méthodes

### NkEvent

```cpp
explicit NkEvent(nk_bool manualReset = false, nk_bool initialState = false) noexcept
```

Constructeur : initialise l'événement avec mode et état initial.

### NkEvent

```cpp
NkEvent(const NkEvent &) = delete
```

Constructeur de copie supprimé : événement non-copiable.

### operator=

```cpp
NkEvent &operator=(const NkEvent &) = delete
```

Opérateur d'affectation supprimé : événement non-affectable.

### Set

```cpp
void Set() noexcept
```

Signale l'événement : réveille les threads en attente.

### Reset

```cpp
void Reset() noexcept
```

Remet l'événement à l'état non-signalé.

### Pulse

```cpp
void Pulse() noexcept
```

Pulse : signale puis reset immédiatement l'événement.

### Wait

```cpp
[[nodiscard]] nk_bool Wait(nk_int32 timeoutMs = -1) noexcept
```

Attend que l'événement soit signalé.

### IsSignaled

```cpp
[[nodiscard]] nk_bool IsSignaled() const noexcept
```

Vérifie l'état courant de l'événement sans attendre.
