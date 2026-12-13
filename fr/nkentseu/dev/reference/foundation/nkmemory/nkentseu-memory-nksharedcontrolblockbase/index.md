# nkentseu::memory::NkSharedControlBlockBase

Base polymorphe pour le bloc de contrôle des références

`#include "NKMemory/NkSharedPtr.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : nkentseu::memory::NkSharedControlBlock

## Membres

### NkSharedControlBlockBase

```cpp
NkSharedControlBlockBase() noexcept
```

Initialise les compteurs : strong=1 (nouveau shared_ptr), weak=1 (le bloc lui-même)

### ~NkSharedControlBlockBase

```cpp
virtual ~NkSharedControlBlockBase() = default
```

Destructeur virtuel pour destruction polymorphe sûre

### NkSharedControlBlockBase

```cpp
NkSharedControlBlockBase(const NkSharedControlBlockBase &) = delete
```



### operator=

```cpp
NkSharedControlBlockBase &operator=(const NkSharedControlBlockBase &) = delete
```



### AddStrongRef

```cpp
void AddStrongRef() noexcept
```

Incrémente le compteur de références fortes (thread-safe)

### ReleaseStrongRef

```cpp
void ReleaseStrongRef() noexcept
```

Décrémente le compteur fort et détruit l'objet si dernier

### AddWeakRef

```cpp
void AddWeakRef() noexcept
```

Incrémente le compteur de références faibles (thread-safe)

### ReleaseWeakRef

```cpp
void ReleaseWeakRef() noexcept
```

Décrémente le compteur faible et détruit le bloc si dernier

### StrongCount

```cpp
[[nodiscard]] nk_int32 StrongCount() const noexcept
```

Retourne le nombre actuel de shared_ptr pointant vers l'objet

### WeakCount

```cpp
[[nodiscard]] nk_int32 WeakCount() const noexcept
```

Retourne le nombre de weak_ptr (exclut la référence interne du bloc)

### Expired

```cpp
[[nodiscard]] nk_bool Expired() const noexcept
```

Teste si l'objet géré a été détruit (strong_count == 0)

### TryAddStrongRef

```cpp
[[nodiscard]] nk_bool TryAddStrongRef() noexcept
```

Tente d'incrémenter strong_count de manière atomique et conditionnelle
