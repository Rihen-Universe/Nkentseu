# nkentseu::threading::NkSemaphore



`#include "NKThreading/NkSemaphore.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkSemaphore

```cpp
explicit NkSemaphore(nk_uint32 initialCount = 0u, nk_uint32 maxCount = 0xFFFFFFFFu) noexcept
```

Constructeur : initialise le sémaphore avec un compteur initial.

### ~NkSemaphore

```cpp
~NkSemaphore() = default
```

Destructeur : libère les ressources internes.

### NkSemaphore

```cpp
NkSemaphore(const NkSemaphore &) = delete
```

Constructeur de copie supprimé : sémaphore non-copiable.

### operator=

```cpp
NkSemaphore &operator=(const NkSemaphore &) = delete
```

Opérateur d'affectation supprimé : sémaphore non-affectable.

### Acquire

```cpp
void Acquire() noexcept
```

Acquiert une unité du sémaphore (bloquant).

### TryAcquire

```cpp
[[nodiscard]] nk_bool TryAcquire() noexcept
```

Tente d'acquérir sans blocage.

### TryAcquireFor

```cpp
[[nodiscard]] nk_bool TryAcquireFor(nk_uint32 milliseconds) noexcept
```

Tente d'acquérir avec timeout maximal.

### Release

```cpp
[[nodiscard]] nk_bool Release(nk_uint32 count = 1u) noexcept
```

Libère une ou plusieurs unités du sémaphore.

### GetCount

```cpp
[[nodiscard]] nk_uint32 GetCount() const noexcept
```

Récupère la valeur courante du compteur.

### GetMaxCount

```cpp
[[nodiscard]] nk_uint32 GetMaxCount() const noexcept
```

Récupère la capacité maximale du sémaphore.
