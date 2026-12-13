# nkentseu::threading::NkLatch



`#include "NKThreading/Synchronization/NkLatch.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkLatch

```cpp
explicit NkLatch(nk_uint32 initialCount) noexcept
```

Constructeur : initialise le latch avec un compteur initial.

### NkLatch

```cpp
NkLatch(const NkLatch &) = delete
```

Constructeur de copie supprimé : latch non-copiable.

### operator=

```cpp
NkLatch &operator=(const NkLatch &) = delete
```

Opérateur d'affectation supprimé : latch non-affectable.

### CountDown

```cpp
void CountDown(nk_uint32 count = 1) noexcept
```

Décrémente le compteur du latch d'une ou plusieurs unités.

### Wait

```cpp
[[nodiscard]] nk_bool Wait(nk_int32 timeoutMs = -1) noexcept
```

Attend que le compteur atteigne zéro.

### IsReady

```cpp
[[nodiscard]] nk_bool IsReady() const noexcept
```

Vérifie si le latch est prêt (compteur à zéro).

### GetCount

```cpp
[[nodiscard]] nk_uint32 GetCount() const noexcept
```

Récupère la valeur courante du compteur.
