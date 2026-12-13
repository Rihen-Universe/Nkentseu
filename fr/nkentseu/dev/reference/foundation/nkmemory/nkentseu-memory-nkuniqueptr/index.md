# nkentseu::memory::NkUniquePtr

Smart pointer à ownership unique avec allocateur personnalisé

`#include "NKMemory/NkUniquePtr.h"`


## Tutoriels

- Ton premier programme avec NKMemory
- NKMemory : la mémoire, ses propriétaires et ses allocateurs
- Les exemples de NKMemory

## Descriptions des méthodes

### NkUniquePtr

```cpp
constexpr NkUniquePtr() noexcept
```

Constructeur par défaut : pointeur nul

### NkUniquePtr

```cpp
explicit NkUniquePtr(pointer ptr) noexcept
```

Constructeur explicite depuis un pointeur brut

### NkUniquePtr

```cpp
NkUniquePtr(pointer ptr, const Deleter &deleter) noexcept
```

Constructeur avec deleter personnalisé

### NkUniquePtr

```cpp
NkUniquePtr(NkUniquePtr &&other) noexcept
```

Constructeur de mouvement

### operator=

```cpp
NkUniquePtr &operator=(NkUniquePtr &&other) noexcept
```

Opérateur d'assignation par mouvement

### NkUniquePtr

```cpp
template <typename U, typename E, typename = traits::NkEnableIf_t<traits::NkIsBaseOf_v<T, U> && !traits::NkIsSame_v<T, U>>> NkUniquePtr(NkUniquePtr<U, E> &&other) noexcept
```

Conversion par mouvement NkUniquePtr<U> -> NkUniquePtr<T>

### operator=

```cpp
template <typename U, typename E, typename = traits::NkEnableIf_t<traits::NkIsBaseOf_v<T, U> && !traits::NkIsSame_v<T, U>>> NkUniquePtr &operator=(NkUniquePtr<U, E> &&other) noexcept
```

Affectation par mouvement depuis NkUniquePtr<U> (Derivee -> Base)

### NkUniquePtr

```cpp
NkUniquePtr(const NkUniquePtr &) = delete
```



### operator=

```cpp
NkUniquePtr &operator=(const NkUniquePtr &) = delete
```



### ~NkUniquePtr

```cpp
~NkUniquePtr() noexcept
```

Destructeur : libère automatiquement la ressource

### Get

```cpp
[[nodiscard]] pointer Get() const noexcept
```

Retourne le pointeur brut géré (peut être nullptr)

### GetDeleter

```cpp
[[nodiscard]] Deleter &GetDeleter() noexcept
```

Retourne une référence au deleter (pour inspection/modification)

### GetDeleter

```cpp
[[nodiscard]] const Deleter &GetDeleter() const noexcept
```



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

### operator*

```cpp
[[nodiscard]] element_type &operator*() const noexcept
```

Déférencement : accès à l'objet pointé

### operator->

```cpp
[[nodiscard]] pointer operator->() const noexcept
```

Accès membre : équivalent à Get()->member

### Release

```cpp
[[nodiscard]] pointer Release() noexcept
```

Libère l'ownership sans détruire l'objet

### Reset

```cpp
void Reset(pointer ptr = nullptr) noexcept
```

Remplace l'objet géré, détruisant l'ancien si présent

### Swap

```cpp
void Swap(NkUniquePtr &other) noexcept
```

Échange le contenu avec un autre NkUniquePtr

## Descriptions des types membres

### element_type

```cpp
using element_type = T
```



### pointer

```cpp
using pointer = T *
```



### deleter_type

```cpp
using deleter_type = Deleter
```


