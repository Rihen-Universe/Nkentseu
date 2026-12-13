# nkentseu::NkBasicString

Chaîne de caractères générique avec Small String Optimization (SSO)

`#include "NKContainers/String/NkBasicString.h"`


## Descriptions des méthodes

### NkBasicString

```cpp
NkBasicString()
```

Construit une chaîne vide utilisant l'allocateur par défaut

### NkBasicString

```cpp
explicit NkBasicString(memory::NkIAllocator &allocator)
```

Construit une chaîne vide avec un allocateur spécifique

### NkBasicString

```cpp
NkBasicString(const CharT *str)
```

Construit une chaîne depuis une C-string

### NkBasicString

```cpp
NkBasicString(const CharT *str, SizeType length)
```

Construit une chaîne depuis un pointeur et une longueur

### NkBasicString

```cpp
NkBasicString(const CharT *str, memory::NkIAllocator &allocator)
```

Construit une chaîne depuis C-string avec allocateur custom

### NkBasicString

```cpp
NkBasicString(SizeType count, CharT ch)
```

Construit une chaîne contenant count répétitions de ch

### NkBasicString

```cpp
NkBasicString(SizeType count, CharT ch, memory::NkIAllocator &allocator)
```

Construit une chaîne répétée avec allocateur custom

### NkBasicString

```cpp
NkBasicString(const NkBasicString &other)
```

Construit une chaîne par copie profonde d'une autre

### NkBasicString

```cpp
NkBasicString(NkBasicString &&other) NKENTSEU_NOEXCEPT
```

Construit une chaîne par transfert de ressources (move)

### ~NkBasicString

```cpp
~NkBasicString()
```

Libère les ressources heap si nécessaire

### operator=

```cpp
NkBasicString &operator=(const NkBasicString &other)
```

Assigne le contenu d'une autre chaîne par copie

### operator=

```cpp
NkBasicString &operator=(NkBasicString &&other) NKENTSEU_NOEXCEPT
```

Assigne par transfert de ressources (move)

### operator=

```cpp
NkBasicString &operator=(const CharT *str)
```

Assigne le contenu d'une C-string

### operator=

```cpp
NkBasicString &operator=(CharT ch)
```

Assigne un seul caractère à la chaîne

### operator[]

```cpp
CharT &operator[](SizeType index)
```

Accède au caractère à l'index spécifié (avec assertion debug)

### operator[]

```cpp
const CharT &operator[](SizeType index) const
```

Accède au caractère à l'index spécifié (version const)

### At

```cpp
CharT &At(SizeType index)
```

Accède au caractère avec vérification de borne explicite

### At

```cpp
const CharT &At(SizeType index) const
```

Accède au caractère avec vérification (version const)

### Front

```cpp
CharT &Front()
```

Retourne une référence modifiable au premier caractère

### Front

```cpp
const CharT &Front() const
```

Retourne une référence constante au premier caractère

### Back

```cpp
CharT &Back()
```

Retourne une référence modifiable au dernier caractère

### Back

```cpp
const CharT &Back() const
```

Retourne une référence constante au dernier caractère

### Data

```cpp
const CharT *Data() const NKENTSEU_NOEXCEPT
```

Retourne un pointeur constant vers les données

### Data

```cpp
CharT *Data() NKENTSEU_NOEXCEPT
```

Retourne un pointeur modifiable vers les données

### CStr

```cpp
const CharT *CStr() const NKENTSEU_NOEXCEPT
```

Alias de Data() pour compatibilité sémantique C-string

### Length

```cpp
SizeType Length() const NKENTSEU_NOEXCEPT
```

Retourne le nombre de caractères dans la chaîne

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Alias de Length() pour compatibilité avec les conteneurs STL

### Capacity

```cpp
SizeType Capacity() const NKENTSEU_NOEXCEPT
```

Retourne le nombre maximal de caractères pouvant être stockés

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Indique si la chaîne ne contient aucun caractère

### Reserve

```cpp
void Reserve(SizeType newCapacity)
```

Réserve de la mémoire pour au moins newCapacity caractères

### ShrinkToFit

```cpp
void ShrinkToFit()
```

Réduit la capacité pour correspondre à la longueur actuelle

### Clear

```cpp
void Clear() NKENTSEU_NOEXCEPT
```

Réinitialise la chaîne à l'état vide

### Resize

```cpp
void Resize(SizeType count)
```

Redimensionne la chaîne, remplit avec le caractère nul si extension

### Resize

```cpp
void Resize(SizeType count, CharT ch)
```

Redimensionne la chaîne avec caractère de remplissage spécifié

### Append

```cpp
NkBasicString &Append(const CharT *str)
```

Ajoute le contenu d'une C-string à la fin

### Append

```cpp
NkBasicString &Append(const CharT *str, SizeType length)
```

Ajoute length caractères depuis str à la fin

### Append

```cpp
NkBasicString &Append(const NkBasicString &str)
```

Ajoute le contenu d'une autre chaîne à la fin

### Append

```cpp
NkBasicString &Append(SizeType count, CharT ch)
```

Ajoute count répétitions du caractère ch à la fin

### Append

```cpp
NkBasicString &Append(CharT ch)
```

Ajoute un seul caractère à la fin de la chaîne

### operator+=

```cpp
NkBasicString &operator+=(const CharT *str)
```

Opérateur de concaténation avec C-string

### operator+=

```cpp
NkBasicString &operator+=(const NkBasicString &str)
```

Opérateur de concaténation avec NkBasicString

### operator+=

```cpp
NkBasicString &operator+=(CharT ch)
```

Opérateur de concaténation avec un caractère

### Insert

```cpp
NkBasicString &Insert(SizeType pos, const CharT *str)
```

Insère une C-string à la position spécifiée

### Insert

```cpp
NkBasicString &Insert(SizeType pos, const NkBasicString &str)
```

Insère une NkBasicString à la position spécifiée

### Insert

```cpp
NkBasicString &Insert(SizeType pos, SizeType count, CharT ch)
```

Insère count répétitions de ch à la position spécifiée

### Erase

```cpp
NkBasicString &Erase(SizeType pos = 0, SizeType count = npos)
```

Supprime count caractères à partir de la position pos

### PushBack

```cpp
void PushBack(CharT ch)
```

Ajoute un caractère à la fin de la chaîne

### PopBack

```cpp
void PopBack()
```

Supprime le dernier caractère de la chaîne

### Swap

```cpp
void Swap(NkBasicString &other) NKENTSEU_NOEXCEPT
```

Échange le contenu de cette chaîne avec une autre

### SubStr

```cpp
NkBasicString SubStr(SizeType pos = 0, SizeType count = npos) const
```

Crée une nouvelle chaîne contenant une sous-partie

### Compare

```cpp
int Compare(const NkBasicString &other) const NKENTSEU_NOEXCEPT
```

Compare cette chaîne avec une autre lexicographiquement

### Compare

```cpp
int Compare(const CharT *str) const NKENTSEU_NOEXCEPT
```

Compare cette chaîne avec une C-string

### Find

```cpp
SizeType Find(const CharT *str, SizeType pos = 0) const NKENTSEU_NOEXCEPT
```

Recherche la première occurrence d'une C-string

### Find

```cpp
SizeType Find(CharT ch, SizeType pos = 0) const NKENTSEU_NOEXCEPT
```

Recherche la première occurrence d'un caractère

### RFind

```cpp
SizeType RFind(CharT ch, SizeType pos = npos) const NKENTSEU_NOEXCEPT
```

Recherche la dernière occurrence d'un caractère

### StartsWith

```cpp
bool StartsWith(const CharT *prefix) const NKENTSEU_NOEXCEPT
```

Vérifie si la chaîne commence par le préfixe spécifié

### EndsWith

```cpp
bool EndsWith(const CharT *suffix) const NKENTSEU_NOEXCEPT
```

Vérifie si la chaîne se termine par le suffixe spécifié

### Contains

```cpp
bool Contains(CharT ch) const NKENTSEU_NOEXCEPT
```

Vérifie si la chaîne contient le caractère spécifié

### CodeUnitCount

```cpp
SizeType CodeUnitCount() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'unités de code dans la chaîne

### CodePointCount

```cpp
SizeType CodePointCount() const NKENTSEU_NOEXCEPT
```

Retourne une estimation du nombre de codepoints Unicode

## Descriptions des constantes

### npos

```cpp
static constexpr SizeType npos = static_cast<SizeType>(-1)
```

Valeur spéciale indiquant "non trouvé" ou "fin"

### SSO_CAPACITY

```cpp
static constexpr SizeType SSO_CAPACITY = (sizeof(CharT *) + sizeof(SizeType) * 2) / sizeof(CharT) - 1
```

Capacité maximale pour le stockage SSO (Small String Optimization)

## Descriptions des types membres

### CharType

```cpp
using CharType = CharT
```

Alias du type de caractère géré par cette instance

### TraitsType

```cpp
using TraitsType = Traits
```

Alias de la classe de traits associée

### SizeType

```cpp
using SizeType = usize
```

Alias du type utilisé pour les tailles et indices
