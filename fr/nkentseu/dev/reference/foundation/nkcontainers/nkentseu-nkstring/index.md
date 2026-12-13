# nkentseu::NkString

Classe de chaîne dynamique avec optimisation SSO

`#include "NKContainers/String/NkString.h"`


## Tutoriels

- Ton premier programme avec NKContainers
- Ton premier programme avec NKTime
- Ton premier programme avec NKFileSystem
- NKContainers : les conteneurs, les chaînes et l'affichage
- Unkeny : l'interface du jeu en détail (référence)
- NKTime : mesurer le temps, dire une durée, lire la date
- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKContainers
- Les exemples de NKTime
- Les exemples de NKFileSystem

## Descriptions des méthodes

### NkString

```cpp
NkString()
```

Constructeur par défaut : chaîne vide

### NkString

```cpp
explicit NkString(memory::NkIAllocator &allocator)
```

Constructeur avec allocateur personnalisé

### NkString

```cpp
NkString(const char *str)
```

Constructeur depuis une chaîne C terminée par null

### NkString

```cpp
NkString(const char *str, memory::NkIAllocator &allocator)
```

Constructeur depuis C-string avec allocateur personnalisé

### NkString

```cpp
NkString(const char *str, SizeType length)
```

Constructeur depuis buffer + longueur explicite

### NkString

```cpp
NkString(const char *str, SizeType length, memory::NkIAllocator &allocator)
```

Constructeur depuis buffer + longueur avec allocateur

### NkString

```cpp
NkString(NkStringView view)
```

Constructeur depuis NkStringView

### NkString

```cpp
NkString(NkStringView view, memory::NkIAllocator &allocator)
```

Constructeur depuis NkStringView avec allocateur

### NkString

```cpp
NkString(SizeType count, char ch)
```

Constructeur fill : répète un caractère N fois

### NkString

```cpp
NkString(SizeType count, char ch, memory::NkIAllocator &allocator)
```

Constructeur fill avec allocateur personnalisé

### NkString

```cpp
NkString(const NkString &other)
```

Constructeur de copie

### NkString

```cpp
NkString(const NkString &other, memory::NkIAllocator &allocator)
```

Constructeur de copie avec allocateur personnalisé

### NkString

```cpp
NkString(NkString &&other) noexcept
```

Constructeur de déplacement

### ~NkString

```cpp
~NkString()
```

Destructeur

### operator=

```cpp
NkString &operator=(const NkString &other)
```

Affectation par copie

### operator=

```cpp
NkString &operator=(NkString &&other) noexcept
```

Affectation par déplacement

### operator=

```cpp
NkString &operator=(const char *str)
```

Affectation depuis une chaîne C-style

### operator=

```cpp
NkString &operator=(NkStringView view)
```

Affectation depuis NkStringView

### operator=

```cpp
NkString &operator=(char ch)
```

Affectation depuis un caractère unique

### operator[]

```cpp
char &operator[](SizeType index)
```

Accès indexé sans vérification de bornes

### operator[]

```cpp
const char &operator[](SizeType index) const
```

Accès indexé constant sans vérification de bornes

### At

```cpp
char &At(SizeType index)
```

Accès indexé avec vérification de bornes

### At

```cpp
const char &At(SizeType index) const
```

Accès indexé constant avec vérification de bornes

### Front

```cpp
char &Front()
```

Accès au premier caractère (modifiable)

### Front

```cpp
const char &Front() const
```

Accès au premier caractère (lecture seule)

### Back

```cpp
char &Back()
```

Accès au dernier caractère (modifiable)

### Back

```cpp
const char &Back() const
```

Accès au dernier caractère (lecture seule)

### Data

```cpp
const char *Data() const noexcept
```

Accès aux données brutes (version constante)

### Data

```cpp
char *Data() noexcept
```

Accès aux données brutes (version modifiable)

### CStr

```cpp
const char *CStr() const noexcept
```

Accès compatible C-string (null-terminated garanti)

### Length

```cpp
SizeType Length() const noexcept
```

Retourne le nombre de caractères dans la chaîne

### Size

```cpp
SizeType Size() const noexcept
```

Alias pour Length() (convention STL)

### Capacity

```cpp
SizeType Capacity() const noexcept
```

Retourne la capacité totale allouée

### Empty

```cpp
bool Empty() const noexcept
```

Teste si la chaîne est vide

### Reserve

```cpp
void Reserve(SizeType newCapacity)
```

Réserve de la capacité pour croissance future

### ShrinkToFit

```cpp
void ShrinkToFit()
```

Réduit la capacité au strict nécessaire

### Clear

```cpp
void Clear() noexcept
```

Vide la chaîne sans libérer la capacité

### Append

```cpp
NkString &Append(const char *str)
```

Ajoute une chaîne C à la fin

### Append

```cpp
NkString &Append(const char *str, SizeType length)
```

Ajoute N caractères depuis un buffer à la fin

### Append

```cpp
NkString &Append(const NkString &str)
```

Ajoute le contenu d'une autre NkString à la fin

### Append

```cpp
NkString &Append(NkStringView view)
```

Ajoute le contenu d'une NkStringView à la fin

### Append

```cpp
NkString &Append(SizeType count, char ch)
```

Ajoute N répétitions d'un caractère à la fin

### Append

```cpp
NkString &Append(char ch)
```

Ajoute un caractère unique à la fin

### operator+=

```cpp
NkString &operator+=(const char *str)
```

Opérateur += pour chaîne C

### operator+=

```cpp
NkString &operator+=(const NkString &str)
```

Opérateur += pour NkString

### operator+=

```cpp
NkString &operator+=(NkStringView view)
```

Opérateur += pour NkStringView

### operator+=

```cpp
NkString &operator+=(char ch)
```

Opérateur += pour caractère unique

### Insert

```cpp
NkString &Insert(SizeType pos, const char *str)
```

Insère une chaîne C à une position donnée

### Insert

```cpp
NkString &Insert(SizeType pos, const NkString &str)
```

Insère une NkString à une position donnée

### Insert

```cpp
NkString &Insert(SizeType pos, NkStringView view)
```

Insère une NkStringView à une position donnée

### Insert

```cpp
NkString &Insert(SizeType pos, SizeType count, char ch)
```

Insère N répétitions d'un caractère à une position

### Erase

```cpp
NkString &Erase(SizeType pos = 0, SizeType count = npos)
```

Supprime une plage de caractères

### PushBack

```cpp
void PushBack(char ch)
```

Ajoute un caractère à la fin (alias Push)

### PopBack

```cpp
void PopBack()
```

Supprime le dernier caractère

### Replace

```cpp
NkString &Replace(SizeType pos, SizeType count, const char *str)
```

Remplace une plage par une chaîne C

### Replace

```cpp
NkString &Replace(SizeType pos, SizeType count, const NkString &str)
```

Remplace une plage par une NkString

### Replace

```cpp
NkString &Replace(SizeType pos, SizeType count, NkStringView view)
```

Remplace une plage par une NkStringView

### Resize

```cpp
void Resize(SizeType count)
```

Redimensionne la chaîne à une longueur cible

### Resize

```cpp
void Resize(SizeType count, char ch)
```

Redimensionne avec caractère de remplissage personnalisé

### Swap

```cpp
void Swap(NkString &other) noexcept
```

Échange le contenu avec une autre instance en O(1)

### SubStr

```cpp
NkString SubStr(SizeType pos = 0, SizeType count = npos) const
```

Extrait une sous-chaîne possédante

### Compare

```cpp
int32 Compare(const NkString &other) const noexcept
```

Compare lexicographiquement avec une autre NkString

### Compare

```cpp
int32 Compare(NkStringView other) const noexcept
```

Compare avec une NkStringView

### Compare

```cpp
int32 Compare(const char *str) const noexcept
```

Compare avec une chaîne C-style

### StartsWith

```cpp
bool StartsWith(NkStringView prefix) const noexcept
```

Vérifie si la chaîne commence par un préfixe donné

### StartsWith

```cpp
bool StartsWith(char ch) const noexcept
```

Vérifie si la chaîne commence par un caractère donné

### StartsWith

```cpp
bool StartsWith(const char *prefix) const noexcept
```

Vérifie le préfixe avec chaîne C (wrapper)

### EndsWith

```cpp
bool EndsWith(NkStringView suffix) const noexcept
```

Vérifie si la chaîne se termine par un suffixe donné

### EndsWith

```cpp
bool EndsWith(char ch) const noexcept
```

Vérifie si la chaîne se termine par un caractère donné

### EndsWith

```cpp
bool EndsWith(const char *suffix) const noexcept
```

Vérifie le suffixe avec chaîne C (wrapper)

### Contains

```cpp
bool Contains(NkStringView str) const noexcept
```

Vérifie si la chaîne contient une sous-chaîne donnée

### Contains

```cpp
bool Contains(char ch) const noexcept
```

Vérifie si la chaîne contient un caractère donné

### Contains

```cpp
bool Contains(const char *str) const noexcept
```

Vérifie la présence d'une sous-chaîne avec chaîne C (wrapper)

### Find

```cpp
SizeType Find(NkStringView str, SizeType pos = 0) const noexcept
```

Recherche la première occurrence d'une sous-chaîne

### Find

```cpp
SizeType Find(char ch, SizeType pos = 0) const noexcept
```

Recherche la première occurrence d'un caractère

### Find

```cpp
SizeType Find(const char *str, SizeType pos = 0) const noexcept
```

Recherche avec chaîne C (wrapper)

### RFind

```cpp
SizeType RFind(NkStringView str, SizeType pos = npos) const noexcept
```

Recherche la dernière occurrence d'une sous-chaîne

### RFind

```cpp
SizeType RFind(char ch, SizeType pos = npos) const noexcept
```

Recherche la dernière occurrence d'un caractère

### RFind

```cpp
SizeType RFind(const char *str, SizeType pos = npos) const noexcept
```

Recherche arrière avec chaîne C (wrapper)

### operator NkStringView

```cpp
operator NkStringView() const noexcept
```

Conversion implicite vers NkStringView

### View

```cpp
NkStringView View() const noexcept
```

Conversion explicite vers NkStringView

### begin

```cpp
char *begin() noexcept
```

Itérateur modifiable vers le premier élément

### begin

```cpp
const char *begin() const noexcept
```

Itérateur constant vers le premier élément

### end

```cpp
char *end() noexcept
```

Itérateur modifiable vers après le dernier élément

### end

```cpp
const char *end() const noexcept
```

Itérateur constant vers après le dernier élément

### GetAllocator

```cpp
memory::NkIAllocator &GetAllocator() const noexcept
```

Retourne une référence vers l'allocateur utilisé

### FindFirstOf

```cpp
SizeType FindFirstOf(NkStringView chars, SizeType pos = 0) const noexcept
```

Trouve le premier caractère appartenant à un ensemble

### FindLastOf

```cpp
SizeType FindLastOf(NkStringView chars, SizeType pos = npos) const noexcept
```

Trouve le dernier caractère appartenant à un ensemble

### FindFirstNotOf

```cpp
SizeType FindFirstNotOf(NkStringView chars, SizeType pos = 0) const noexcept
```

Trouve le premier caractère N'APPARTENANT PAS à un ensemble

### FindLastNotOf

```cpp
SizeType FindLastNotOf(NkStringView chars, SizeType pos = npos) const noexcept
```

Trouve le dernier caractère N'APPARTENANT PAS à un ensemble

### ToLower

```cpp
NkString &ToLower()
```

Convertit la chaîne en minuscules (ASCII) in-place

### ToUpper

```cpp
NkString &ToUpper()
```

Convertit la chaîne en majuscules (ASCII) in-place

### Trim

```cpp
NkString &Trim()
```

Supprime les espaces blancs aux deux extrémités in-place

### TrimLeft

```cpp
NkString &TrimLeft()
```

Supprime les espaces blancs à gauche uniquement in-place

### TrimRight

```cpp
NkString &TrimRight()
```

Supprime les espaces blancs à droite uniquement in-place

### ToInt

```cpp
bool ToInt(int32 &out) const noexcept
```

Tente de parser la chaîne comme entier 32 bits signé

### ToFloat

```cpp
bool ToFloat(float32 &out) const noexcept
```

Tente de parser comme flottant 32 bits

### ToInt64

```cpp
bool ToInt64(int64 &out) const noexcept
```

Tente de parser comme entier 64 bits signé

### ToUInt

```cpp
bool ToUInt(uint32 &out) const noexcept
```

Tente de parser comme entier non-signé 32 bits

### ToUInt64

```cpp
bool ToUInt64(uint64 &out) const noexcept
```

Tente de parser comme entier non-signé 64 bits

### ToDouble

```cpp
bool ToDouble(float64 &out) const noexcept
```

Tente de parser comme flottant 64 bits

### ToBool

```cpp
bool ToBool(bool &out) const noexcept
```

Tente de parser comme valeur booléenne texte

### ToInt32

```cpp
int32 ToInt32(int32 defaultValue = 0) const noexcept
```

Parse en int32 ou retourne la valeur par défaut

### ToFloat32

```cpp
float32 ToFloat32(float32 defaultValue = 0.0f) const noexcept
```

Parse en float32 avec fallback

### IsDigits

```cpp
bool IsDigits() const noexcept
```

Vérifie si la chaîne ne contient que des chiffres décimaux

### IsAlpha

```cpp
bool IsAlpha() const noexcept
```

Vérifie si la chaîne ne contient que des lettres ASCII

### IsAlphaNumeric

```cpp
bool IsAlphaNumeric() const noexcept
```

Vérifie si la chaîne est alphanumérique ASCII

### IsWhitespace

```cpp
bool IsWhitespace() const noexcept
```

Vérifie si la chaîne ne contient que des espaces blancs

### IsNumeric

```cpp
bool IsNumeric() const noexcept
```

Vérifie si la chaîne représente un nombre valide

### IsInteger

```cpp
bool IsInteger() const noexcept
```

Vérifie si la chaîne représente un entier valide

### Reverse

```cpp
NkString &Reverse()
```

Inverse l'ordre des caractères in-place

### Capitalize

```cpp
NkString &Capitalize()
```

Met la première lettre en majuscule, le reste en minuscules

### TitleCase

```cpp
NkString &TitleCase()
```

Met chaque mot en Title Case (majuscule après espace)

### RemoveChars

```cpp
NkString &RemoveChars(NkStringView charsToRemove)
```

Supprime toutes les occurrences des caractères spécifiés

### RemoveAll

```cpp
NkString &RemoveAll(char ch)
```

Supprime toutes les occurrences d'un caractère spécifique

### Format

```cpp
static NkString Format(const char *format, ...)
```

Formatage style printf avec arguments variables

### VFormat

```cpp
static NkString VFormat(const char *format, va_list args)
```

Formatage style printf avec va_list

### Fmtf

```cpp
static NkString Fmtf(const char *format, ...)
```

Alias pour Format() (nom alternatif)

### VFmtf

```cpp
static NkString VFmtf(const char *format, va_list args)
```

Alias pour VFormat() (nom alternatif)

### Fmt

```cpp
template <typename... Args> static NkString Fmt(const char *format, const Args &...args)
```

Formatage moderne avec placeholders {index:options}

### Hash

```cpp
uint64 Hash() const noexcept
```

Calcule un hash 64 bits de la chaîne

## Descriptions des constantes

### npos

```cpp
static constexpr SizeType npos = static_cast<SizeType>(-1)
```

Valeur spéciale représentant "non trouvé" ou position invalide

### SSO_SIZE

```cpp
static constexpr SizeType SSO_SIZE = NK_STRING_SSO_SIZE
```

Taille du buffer SSO : chaînes <= cette valeur stockées inline

## Descriptions des types membres

### ValueType

```cpp
using ValueType = char
```

Type des éléments stockés (caractères)

### SizeType

```cpp
using SizeType = usize
```

Type utilisé pour les tailles, indices et capacités
