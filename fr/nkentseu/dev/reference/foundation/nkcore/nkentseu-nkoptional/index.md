# nkentseu::NkOptional

Conteneur pour une valeur optionnelle de type T

`#include "NKCore/NkOptional.h"`


## Tutoriels

- Ton premier programme avec NKCore
- NKCore : les types et les outils de base
- Les exemples de NKCore

## Descriptions des méthodes

### NkOptional

```cpp
constexpr NkOptional() noexcept
```

Constructeur par défaut (état vide)

### NkOptional

```cpp
constexpr NkOptional(NkNullOpt_t nullOpt) noexcept
```

Constructeur depuis NkNullOpt (état vide explicite)

### NkOptional

```cpp
NkOptional(const T &value)
```

Constructeur par copie depuis une valeur de type T

### NkOptional

```cpp
NkOptional(T &&value)
```

Constructeur par déplacement depuis une valeur de type T

### NkOptional

```cpp
NkOptional(const NkOptional &other)
```

Constructeur de copie depuis un autre NkOptional

### NkOptional

```cpp
NkOptional(NkOptional &&other) noexcept
```

Constructeur de déplacement depuis un autre NkOptional

### ~NkOptional

```cpp
~NkOptional()
```

Destructeur (libère la valeur contenue si présente)

### operator=

```cpp
NkOptional &operator=(NkNullOpt_t nullOpt) noexcept
```

Assignation depuis NkNullOpt (réinitialisation)

### operator=

```cpp
NkOptional &operator=(const NkOptional &other)
```

Opérateur d'affectation par copie depuis un autre NkOptional

### operator=

```cpp
NkOptional &operator=(NkOptional &&other) noexcept
```

Opérateur d'affectation par déplacement depuis un autre NkOptional

### operator=

```cpp
NkOptional &operator=(const T &value)
```

Opérateur d'affectation par copie depuis une valeur T

### operator=

```cpp
NkOptional &operator=(T &&value)
```

Opérateur d'affectation par déplacement depuis une valeur T

### Emplace

```cpp
template <typename... Args> T &Emplace(Args &&...args)
```

Construit une valeur in-place dans l'optionnel

### Reset

```cpp
void Reset() noexcept
```

Détruit la valeur contenue et marque l'optionnel comme vide

### HasValue

```cpp
[[nodiscard]] nk_bool HasValue() const noexcept
```

Vérifier si l'optionnel contient une valeur

### Empty

```cpp
[[nodiscard]] nk_bool Empty() const noexcept
```

Vérifier si l'optionnel est vide (alias de !HasValue)

### operator bool

```cpp
explicit constexpr operator nk_bool() const noexcept
```

Conversion explicite vers nk_bool (pour usage en condition)

### operator->

```cpp
T *operator->() noexcept
```

Accès membre via pointeur (version mutable)

### operator->

```cpp
const T *operator->() const noexcept
```

Accès membre via pointeur (version const)

### operator*

```cpp
T &operator*() noexcept
```

Déférencement pour obtenir la valeur (version mutable)

### operator*

```cpp
const T &operator*() const noexcept
```

Déférencement pour obtenir la valeur (version const)

### Value

```cpp
T &Value() noexcept
```

Obtenir la valeur contenue (version mutable)

### Value

```cpp
const T &Value() const noexcept
```

Obtenir la valeur contenue (version const)

### GetIf

```cpp
T *GetIf() noexcept
```

Obtenir un pointeur vers la valeur, ou nullptr si vide

### GetIf

```cpp
const T *GetIf() const noexcept
```

Obtenir un pointeur const vers la valeur, ou nullptr si vide

### ValueOr

```cpp
T ValueOr(T fallback) const
```

Obtenir la valeur ou une valeur de fallback par copie

### ValueOrRef

```cpp
const T &ValueOrRef(const T &fallback) const
```

Obtenir la valeur ou une référence de fallback

### Swap

```cpp
void Swap(NkOptional &other)
```

Échanger le contenu avec un autre optionnel
