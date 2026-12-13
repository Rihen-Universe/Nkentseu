# nkentseu::threading::NkConditionVariable



`#include "NKThreading/NkConditionVariable.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkConditionVariable

```cpp
NkConditionVariable() noexcept
```

Constructeur par défaut : initialise la variable de condition.

### ~NkConditionVariable

```cpp
~NkConditionVariable() noexcept
```

Destructeur : libère les ressources système.

### NkConditionVariable

```cpp
NkConditionVariable(const NkConditionVariable &) = delete
```

Constructeur de copie supprimé : ressource non-copiable.

### operator=

```cpp
NkConditionVariable &operator=(const NkConditionVariable &) = delete
```

Opérateur d'affectation supprimé : ressource non-affectable.

### Wait

```cpp
void Wait(NkScopedLockMutex &lock) noexcept
```

Attend une notification (bloquant, sans timeout).

### WaitFor

```cpp
[[nodiscard]] nk_bool WaitFor(NkScopedLockMutex &lock, nk_uint32 milliseconds) noexcept
```

Attend avec timeout relatif en millisecondes.

### WaitUntil

```cpp
template <typename Predicate> void WaitUntil(NkScopedLockMutex &lock, Predicate &&predicate) noexcept
```

Attend jusqu'à ce que le prédicat retourne true.

### WaitUntil

```cpp
[[nodiscard]] nk_bool WaitUntil(NkScopedLockMutex &lock, nk_uint64 deadlineMs) noexcept
```

Attend jusqu'à une échéance monotonic absolue en ms.

### WaitUntil

```cpp
template <typename Predicate> [[nodiscard]] nk_bool WaitUntil(NkScopedLockMutex &lock, nk_uint64 deadlineMs, Predicate &&predicate) noexcept
```

Attend jusqu'à deadline OU prédicat vrai.

### NotifyOne

```cpp
void NotifyOne() noexcept
```

Notifie un thread en attente (si présent).

### NotifyAll

```cpp
void NotifyAll() noexcept
```

Notifie tous les threads en attente.

### GetMonotonicTimeMs

```cpp
static nk_uint64 GetMonotonicTimeMs() noexcept
```

Récupère le temps monotone courant en millisecondes.
