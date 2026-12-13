# nkentseu::memory::NkSharedPtr



`#include "NKMemory/NkSharedPtr.h"`


## Tutoriels

- Ton premier programme avec NKMemory
- NKMemory : la mémoire, ses propriétaires et ses allocateurs
- Les exemples de NKMemory

## Descriptions des méthodes

### NkSharedPtr

```cpp
constexpr NkSharedPtr() noexcept
```

Constructeur par défaut : pointeur nul, pas de bloc de contrôle

### NkSharedPtr

```cpp
constexpr NkSharedPtr(decltype(nullptr)) noexcept
```

Constructeur depuis nullptr (pour tests conditionnels)

### NkSharedPtr

```cpp
explicit NkSharedPtr(T *ptr, NkAllocator *allocator = nullptr)
```

Constructeur principal depuis un pointeur brut

### NkSharedPtr

```cpp
NkSharedPtr(const NkSharedPtr &other) noexcept
```

Constructeur de copie : incrémente le compteur fort

### NkSharedPtr

```cpp
NkSharedPtr(NkSharedPtr &&other) noexcept
```

Constructeur de mouvement : transfère ownership sans toucher aux compteurs

### NkSharedPtr

```cpp
template <typename U, typename = traits::NkEnableIf_t<NkPointeurConvertible<U, T>::value>> NkSharedPtr(const NkSharedPtr<U> &other) noexcept
```

Conversion vers une base (copie), comme std::shared_ptr (21/10/2026)

### NkSharedPtr

```cpp
template <typename U, typename = traits::NkEnableIf_t<NkPointeurConvertible<U, T>::value>> NkSharedPtr(NkSharedPtr<U> &&other) noexcept
```

Conversion vers une base (deplacement) : la source devient vide

### NkSharedPtr

```cpp
explicit NkSharedPtr(const NkWeakPtr<T> &weak) noexcept
```

Constructeur depuis NkWeakPtr : tentative de promotion weak->strong

### ~NkSharedPtr

```cpp
~NkSharedPtr() noexcept
```

Destructeur : décrémente le compteur fort et nettoie si nécessaire

### operator=

```cpp
NkSharedPtr &operator=(const NkSharedPtr &other) noexcept
```

Assignation par copie : gère proprement l'ancien et le nouveau

### operator=

```cpp
NkSharedPtr &operator=(NkSharedPtr &&other) noexcept
```

Assignation par mouvement : transfert efficace sans toucher aux compteurs

### operator=

```cpp
NkSharedPtr &operator=(decltype(nullptr)) noexcept
```

Assignation depuis nullptr : équivaut à Reset()

### Reset

```cpp
void Reset() noexcept
```

Réinitialise à l'état nul, libérant l'objet précédent si présent

### Reset

```cpp
void Reset(T *ptr, NkAllocator *allocator = nullptr)
```

Réinitialise avec un nouvel objet

### Swap

```cpp
void Swap(NkSharedPtr &other) noexcept
```

Échange le contenu avec un autre NkSharedPtr

### Get

```cpp
[[nodiscard]] T *Get() const noexcept
```

Retourne le pointeur brut géré (peut être nullptr)

### operator*

```cpp
[[nodiscard]] T &operator*() const noexcept
```

Déférencement : accès à l'objet pointé

### operator->

```cpp
[[nodiscard]] T *operator->() const noexcept
```

Accès membre : équivalent à Get()->member

### UseCount

```cpp
[[nodiscard]] nk_int32 UseCount() const noexcept
```

Retourne le nombre de shared_ptr partageant cet objet

### Unique

```cpp
[[nodiscard]] nk_bool Unique() const noexcept
```

Teste si ce shared_ptr est le seul propriétaire (use_count == 1)

### IsValid

```cpp
[[nodiscard]] nk_bool IsValid() const noexcept
```

Teste si le pointeur est valide (non-null)

### operator bool

```cpp
explicit operator nk_bool() const noexcept
```

Conversion explicite en booléen pour tests conditionnels

## Descriptions des types membres

### element_type

```cpp
using element_type = T
```


