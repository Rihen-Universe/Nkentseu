# nkentseu::memory::NkWeakPtr

Référence faible non-possessive vers un objet géré par NkSharedPtr

`#include "NKMemory/NkSharedPtr.h"`


## Tutoriels

- Ton premier programme avec NKMemory
- NKMemory : la mémoire, ses propriétaires et ses allocateurs
- Les exemples de NKMemory

## Descriptions des méthodes

### NkWeakPtr

```cpp
constexpr NkWeakPtr() noexcept
```

Constructeur par défaut : référence vide

### NkWeakPtr

```cpp
NkWeakPtr(const NkSharedPtr<T> &shared) noexcept
```

Constructeur depuis NkSharedPtr : observe sans posséder

### NkWeakPtr

```cpp
NkWeakPtr(const NkWeakPtr &other) noexcept
```

Constructeur de copie : partage l'observation

### NkWeakPtr

```cpp
NkWeakPtr(NkWeakPtr &&other) noexcept
```

Constructeur de mouvement : transfert d'observation

### ~NkWeakPtr

```cpp
~NkWeakPtr() noexcept
```

Destructeur : décrémente le compteur faible

### operator=

```cpp
NkWeakPtr &operator=(const NkWeakPtr &other) noexcept
```



### operator=

```cpp
NkWeakPtr &operator=(const NkSharedPtr<T> &shared) noexcept
```

Assignation depuis NkSharedPtr : commence à observer cet objet

### operator=

```cpp
NkWeakPtr &operator=(NkWeakPtr &&other) noexcept
```



### Reset

```cpp
void Reset() noexcept
```

Arrête d'observer l'objet (décrémente weak_count)

### Swap

```cpp
void Swap(NkWeakPtr &other) noexcept
```

Échange l'observation avec un autre weak_ptr

### UseCount

```cpp
[[nodiscard]] nk_int32 UseCount() const noexcept
```

Retourne le nombre de shared_ptr pointant vers l'objet observé

### Expired

```cpp
[[nodiscard]] nk_bool Expired() const noexcept
```

Teste si l'objet observé a été détruit (strong_count == 0)

### IsValid

```cpp
[[nodiscard]] nk_bool IsValid() const noexcept
```

Alias pour Expired() : plus explicite dans certains contextes

### Lock

```cpp
[[nodiscard]] NkSharedPtr<T> Lock() const noexcept
```

Tente de promouvoir cette référence faible en shared_ptr fort
