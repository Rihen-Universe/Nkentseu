# nkentseu::NkStringBuilder

Builder de chaînes pour concaténations efficaces

`#include "NKContainers/String/NkStringBuilder.h"`


## Tutoriels

- Ton premier programme avec NKContainers
- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkStringBuilder

```cpp
NkStringBuilder()
```

Constructeur par défaut

### NkStringBuilder

```cpp
explicit NkStringBuilder(SizeType initialCapacity)
```

Constructeur avec capacité initiale personnalisée

### NkStringBuilder

```cpp
explicit NkStringBuilder(memory::NkIAllocator &allocator)
```

Constructeur avec allocateur personnalisé

### NkStringBuilder

```cpp
NkStringBuilder(SizeType initialCapacity, memory::NkIAllocator &allocator)
```

Constructeur complet : capacité + allocateur

### NkStringBuilder

```cpp
explicit NkStringBuilder(NkStringView view)
```

Constructeur depuis NkStringView

### NkStringBuilder

```cpp
explicit NkStringBuilder(const char *str)
```

Constructeur depuis chaîne C terminée par null

### NkStringBuilder

```cpp
explicit NkStringBuilder(const NkString &str)
```

Constructeur depuis NkString

### NkStringBuilder

```cpp
NkStringBuilder(const NkStringBuilder &other)
```

Constructeur de copie

### NkStringBuilder

```cpp
NkStringBuilder(NkStringBuilder &&other) noexcept
```

Constructeur de déplacement

### ~NkStringBuilder

```cpp
~NkStringBuilder()
```

Destructeur

### operator=

```cpp
NkStringBuilder &operator=(const NkStringBuilder &other)
```

Affectation par copie

### operator=

```cpp
NkStringBuilder &operator=(NkStringBuilder &&other) noexcept
```

Affectation par déplacement

### operator=

```cpp
NkStringBuilder &operator=(NkStringView view)
```

Affectation depuis NkStringView

### operator=

```cpp
NkStringBuilder &operator=(const char *str)
```

Affectation depuis chaîne C-style

### operator=

```cpp
NkStringBuilder &operator=(const NkString &str)
```

Affectation depuis NkString

### Append

```cpp
NkStringBuilder &Append(const char *str)
```

Ajoute une chaîne C à la fin

### Append

```cpp
NkStringBuilder &Append(const char *str, SizeType length)
```

Ajoute N caractères depuis un buffer à la fin

### Append

```cpp
NkStringBuilder &Append(const NkString &str)
```

Ajoute le contenu d'une autre NkString à la fin

### Append

```cpp
NkStringBuilder &Append(NkStringView view)
```

Ajoute le contenu d'une NkStringView à la fin

### Append

```cpp
NkStringBuilder &Append(char ch)
```

Ajoute un caractère unique à la fin

### Append

```cpp
NkStringBuilder &Append(SizeType count, char ch)
```

Ajoute N répétitions d'un caractère à la fin

### Append

```cpp
template <typename InputIterator> NkStringBuilder &Append(InputIterator first, InputIterator last)
```

Ajoute une plage d'éléments via itérateurs

### Append

```cpp
template <typename Container> NkStringBuilder &Append(const Container &container)
```

Ajoute tous les éléments d'un conteneur

### Append

```cpp
NkStringBuilder &Append(int8 value)
```

Ajoute un entier signé 8 bits en représentation décimale

### Append

```cpp
NkStringBuilder &Append(int16 value)
```

Ajoute un entier signé 16 bits en représentation décimale

### Append

```cpp
NkStringBuilder &Append(int32 value)
```

Ajoute un entier signé 32 bits en représentation décimale

### Append

```cpp
NkStringBuilder &Append(int64 value)
```

Ajoute un entier signé 64 bits en représentation décimale

### Append

```cpp
NkStringBuilder &Append(uint8 value)
```

Ajoute un entier non-signé 8 bits en représentation décimale

### Append

```cpp
NkStringBuilder &Append(uint16 value)
```

Ajoute un entier non-signé 16 bits en représentation décimale

### Append

```cpp
NkStringBuilder &Append(uint32 value)
```

Ajoute un entier non-signé 32 bits en représentation décimale

### Append

```cpp
NkStringBuilder &Append(uint64 value)
```

Ajoute un entier non-signé 64 bits en représentation décimale

### Append

```cpp
NkStringBuilder &Append(float32 value)
```

Ajoute un flottant 32 bits en représentation décimale

### Append

```cpp
NkStringBuilder &Append(float64 value)
```

Ajoute un flottant 64 bits en représentation décimale

### Append

```cpp
NkStringBuilder &Append(bool value)
```

Ajoute une valeur booléenne en texte

### AppendHex

```cpp
NkStringBuilder &AppendHex(uint32 value, bool prefix = false)
```

Ajoute un entier non-signé 32 bits en hexadécimal

### AppendHex

```cpp
NkStringBuilder &AppendHex(uint64 value, bool prefix = false)
```

Ajoute un entier non-signé 64 bits en hexadécimal

### AppendBinary

```cpp
NkStringBuilder &AppendBinary(uint32 value, SizeType bits = 32)
```

Ajoute un entier non-signé 32 bits en binaire

### AppendBinary

```cpp
NkStringBuilder &AppendBinary(uint64 value, SizeType bits = 64)
```

Ajoute un entier non-signé 64 bits en binaire

### AppendOctal

```cpp
NkStringBuilder &AppendOctal(uint32 value, bool prefix = false)
```

Ajoute un entier non-signé 32 bits en octal

### AppendOctal

```cpp
NkStringBuilder &AppendOctal(uint64 value, bool prefix = false)
```

Ajoute un entier non-signé 64 bits en octal

### operator<<

```cpp
NkStringBuilder &operator<<(const char *str)
```

Opérateur << pour chaîne C

### operator<<

```cpp
NkStringBuilder &operator<<(const NkString &str)
```

Opérateur << pour NkString

### operator<<

```cpp
NkStringBuilder &operator<<(NkStringView view)
```

Opérateur << pour NkStringView

### operator<<

```cpp
NkStringBuilder &operator<<(char ch)
```

Opérateur << pour caractère unique

### operator<<

```cpp
NkStringBuilder &operator<<(int8 value)
```

Opérateur << pour entier signé 8 bits

### operator<<

```cpp
NkStringBuilder &operator<<(int16 value)
```

Opérateur << pour entier signé 16 bits

### operator<<

```cpp
NkStringBuilder &operator<<(int32 value)
```

Opérateur << pour entier signé 32 bits

### operator<<

```cpp
NkStringBuilder &operator<<(int64 value)
```

Opérateur << pour entier signé 64 bits

### operator<<

```cpp
NkStringBuilder &operator<<(uint8 value)
```

Opérateur << pour entier non-signé 8 bits

### operator<<

```cpp
NkStringBuilder &operator<<(uint16 value)
```

Opérateur << pour entier non-signé 16 bits

### operator<<

```cpp
NkStringBuilder &operator<<(uint32 value)
```

Opérateur << pour entier non-signé 32 bits

### operator<<

```cpp
NkStringBuilder &operator<<(uint64 value)
```

Opérateur << pour entier non-signé 64 bits

### operator<<

```cpp
NkStringBuilder &operator<<(float32 value)
```

Opérateur << pour flottant 32 bits

### operator<<

```cpp
NkStringBuilder &operator<<(float64 value)
```

Opérateur << pour flottant 64 bits

### operator<<

```cpp
NkStringBuilder &operator<<(bool value)
```

Opérateur << pour booléen

### AppendLine

```cpp
NkStringBuilder &AppendLine()
```

Ajoute un saut de ligne (newline)

### AppendLine

```cpp
NkStringBuilder &AppendLine(NkStringView str)
```

Ajoute une chaîne suivie d'un saut de ligne

### AppendLine

```cpp
NkStringBuilder &AppendLine(const char *str)
```

Ajoute une chaîne C suivie d'un saut de ligne

### AppendLine

```cpp
NkStringBuilder &AppendLine(const NkString &str)
```

Ajoute une NkString suivie d'un saut de ligne

### AppendFormat

```cpp
NkStringBuilder &AppendFormat(const char *format, ...)
```

Ajoute une chaîne formatée style printf

### AppendVFormat

```cpp
NkStringBuilder &AppendVFormat(const char *format, va_list args)
```

Ajoute une chaîne formatée avec va_list

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, char ch)
```

Insère un caractère à une position donnée

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, const char *str)
```

Insère une chaîne C à une position donnée

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, const char *str, SizeType length)
```

Insère N caractères depuis un buffer à une position

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, NkStringView view)
```

Insère une NkStringView à une position donnée

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, const NkString &str)
```

Insère une NkString à une position donnée

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, SizeType count, char ch)
```

Insère N répétitions d'un caractère à une position

### Insert

```cpp
template <typename InputIterator> NkStringBuilder &Insert(SizeType pos, InputIterator first, InputIterator last)
```

Insère une plage d'éléments via itérateurs à une position

### Replace

```cpp
NkStringBuilder &Replace(SizeType pos, SizeType count, const char *str)
```

Remplace une plage par une chaîne C

### Replace

```cpp
NkStringBuilder &Replace(SizeType pos, SizeType count, NkStringView view)
```

Remplace une plage par une NkStringView

### Replace

```cpp
NkStringBuilder &Replace(char oldChar, char newChar)
```

Remplace toutes les occurrences d'un caractère par un autre

### Replace

```cpp
NkStringBuilder &Replace(NkStringView oldStr, NkStringView newStr)
```

Remplace la première occurrence d'une sous-chaîne

### ReplaceAll

```cpp
NkStringBuilder &ReplaceAll(char oldChar, char newChar)
```

Remplace toutes les occurrences d'un caractère par un autre

### ReplaceAll

```cpp
NkStringBuilder &ReplaceAll(NkStringView oldStr, NkStringView newStr)
```

Remplace toutes les occurrences d'une sous-chaîne

### Remove

```cpp
NkStringBuilder &Remove(SizeType pos, SizeType count)
```

Supprime une plage de caractères

### RemoveAt

```cpp
NkStringBuilder &RemoveAt(SizeType pos)
```

Supprime le caractère à une position donnée

### RemovePrefix

```cpp
NkStringBuilder &RemovePrefix(SizeType count)
```

Supprime N caractères au début de la chaîne

### RemoveSuffix

```cpp
NkStringBuilder &RemoveSuffix(SizeType count)
```

Supprime N caractères à la fin de la chaîne

### RemoveAll

```cpp
NkStringBuilder &RemoveAll(char ch)
```

Supprime toutes les occurrences d'un caractère

### RemoveAll

```cpp
NkStringBuilder &RemoveAll(NkStringView str)
```

Supprime toutes les occurrences d'une sous-chaîne

### RemoveWhitespace

```cpp
NkStringBuilder &RemoveWhitespace()
```

Supprime tous les caractères d'espacement (whitespace)

### Trim

```cpp
NkStringBuilder &Trim()
```

Supprime les espaces blancs aux deux extrémités

### TrimLeft

```cpp
NkStringBuilder &TrimLeft()
```

Supprime les espaces blancs à gauche uniquement

### TrimRight

```cpp
NkStringBuilder &TrimRight()
```

Supprime les espaces blancs à droite uniquement

### Clear

```cpp
void Clear() noexcept
```

Vide le builder sans libérer la capacité

### Reset

```cpp
void Reset() noexcept
```

Réinitialise le builder (alias pour Clear)

### Release

```cpp
void Release()
```

Libère toute la mémoire allouée

### Length

```cpp
SizeType Length() const noexcept
```

Retourne le nombre de caractères dans le builder

### Size

```cpp
SizeType Size() const noexcept
```

Alias pour Length() (convention STL)

### Count

```cpp
usize Count() const noexcept
```

Alias pour Length() avec cast explicite usize

### Capacity

```cpp
SizeType Capacity() const noexcept
```

Retourne la capacité totale allouée

### MaxSize

```cpp
SizeType MaxSize() const noexcept
```

Retourne la taille maximale théorique

### Empty

```cpp
bool Empty() const noexcept
```

Teste si le builder est vide

### IsNull

```cpp
bool IsNull() const noexcept
```

Teste si le buffer interne est nullptr

### IsNullOrEmpty

```cpp
bool IsNullOrEmpty() const noexcept
```

Teste si le builder est nullptr OU vide

### IsFull

```cpp
bool IsFull() const noexcept
```

Teste si le buffer est plein (Length() == Capacity())

### Reserve

```cpp
void Reserve(SizeType newCapacity)
```

Réserve de la capacité pour croissance future

### Resize

```cpp
void Resize(SizeType newSize, char fillChar = '\0')
```

Redimensionne le builder à une longueur cible

### ShrinkToFit

```cpp
void ShrinkToFit()
```

Réduit la capacité au strict nécessaire

### operator[]

```cpp
char &operator[](SizeType index)
```

Accès indexé sans vérification de bornes (version modifiable)

### operator[]

```cpp
const char &operator[](SizeType index) const
```

Accès indexé sans vérification de bornes (version constante)

### At

```cpp
char &At(SizeType index)
```

Accès indexé avec vérification de bornes (version modifiable)

### At

```cpp
const char &At(SizeType index) const
```

Accès indexé avec vérification de bornes (version constante)

### Front

```cpp
char &Front()
```

Accès au premier caractère (version modifiable)

### Front

```cpp
const char &Front() const
```

Accès au premier caractère (version constante)

### Back

```cpp
char &Back()
```

Accès au dernier caractère (version modifiable)

### Back

```cpp
const char &Back() const
```

Accès au dernier caractère (version constante)

### Data

```cpp
char *Data() noexcept
```

Accès aux données brutes (version modifiable)

### Data

```cpp
const char *Data() const noexcept
```

Accès aux données brutes (version constante)

### CStr

```cpp
const char *CStr() const noexcept
```

Accès compatible C-string (null-terminated garanti)

### SubStr

```cpp
NkStringView SubStr(SizeType pos = 0, SizeType count = NkStringView::npos) const
```

Extrait une sous-vue à partir d'une position

### Slice

```cpp
NkStringView Slice(SizeType start, SizeType end) const
```

Extrait une sous-vue par bornes [start, end)

### Left

```cpp
NkStringView Left(SizeType count) const
```

Retourne une vue sur les N premiers caractères

### Right

```cpp
NkStringView Right(SizeType count) const
```

Retourne une vue sur les N derniers caractères

### Mid

```cpp
NkStringView Mid(SizeType pos, SizeType count = NkStringView::npos) const
```

Alias pour SubStr() (convention Qt-style)

### ToString

```cpp
NkString ToString() const
```

Crée une copie possédante du contenu actuel

### ToString

```cpp
NkString ToString(SizeType pos, SizeType count) const
```

Crée une copie possédante d'une sous-partie

### Find

```cpp
SizeType Find(char ch, SizeType pos = 0) const noexcept
```

Recherche la première occurrence d'un caractère

### Find

```cpp
SizeType Find(NkStringView str, SizeType pos = 0) const noexcept
```

Recherche la première occurrence d'une sous-chaîne

### FindLast

```cpp
SizeType FindLast(char ch, SizeType pos = NkStringView::npos) const noexcept
```

Recherche la dernière occurrence d'un caractère

### FindLast

```cpp
SizeType FindLast(NkStringView str, SizeType pos = NkStringView::npos) const noexcept
```

Recherche la dernière occurrence d'une sous-chaîne

### Contains

```cpp
bool Contains(char ch) const noexcept
```

Vérifie si le builder contient un caractère donné

### Contains

```cpp
bool Contains(NkStringView str) const noexcept
```

Vérifie si le builder contient une sous-chaîne donnée

### StartsWith

```cpp
bool StartsWith(char ch) const noexcept
```

Vérifie si le builder commence par un caractère donné

### StartsWith

```cpp
bool StartsWith(NkStringView prefix) const noexcept
```

Vérifie si le builder commence par un préfixe donné

### EndsWith

```cpp
bool EndsWith(char ch) const noexcept
```

Vérifie si le builder se termine par un caractère donné

### EndsWith

```cpp
bool EndsWith(NkStringView suffix) const noexcept
```

Vérifie si le builder se termine par un suffixe donné

### Compare

```cpp
int Compare(NkStringView other) const noexcept
```

Compare lexicographiquement avec une NkStringView

### Compare

```cpp
int Compare(const NkStringBuilder &other) const noexcept
```

Compare lexicographiquement avec un autre NkStringBuilder

### Equals

```cpp
bool Equals(NkStringView other) const noexcept
```

Teste l'égalité binaire avec une NkStringView

### Equals

```cpp
bool Equals(const NkStringBuilder &other) const noexcept
```

Teste l'égalité binaire avec un autre NkStringBuilder

### ToLower

```cpp
NkStringBuilder &ToLower()
```

Convertit le contenu en minuscules (ASCII) in-place

### ToUpper

```cpp
NkStringBuilder &ToUpper()
```

Convertit le contenu en majuscules (ASCII) in-place

### Capitalize

```cpp
NkStringBuilder &Capitalize()
```

Met la première lettre en majuscule, le reste en minuscules

### TitleCase

```cpp
NkStringBuilder &TitleCase()
```

Met chaque mot en Title Case (majuscule après espace)

### Reverse

```cpp
NkStringBuilder &Reverse()
```

Inverse l'ordre des caractères in-place

### PadLeft

```cpp
NkStringBuilder &PadLeft(SizeType totalWidth, char paddingChar = ' ')
```

Remplit à gauche avec un caractère pour atteindre une largeur cible

### PadRight

```cpp
NkStringBuilder &PadRight(SizeType totalWidth, char paddingChar = ' ')
```

Remplit à droite avec un caractère pour atteindre une largeur cible

### PadCenter

```cpp
NkStringBuilder &PadCenter(SizeType totalWidth, char paddingChar = ' ')
```

Centre le contenu avec remplissage symétrique

### begin

```cpp
Iterator begin() noexcept
```

Itérateur modifiable vers le premier élément

### begin

```cpp
ConstIterator begin() const noexcept
```

Itérateur constant vers le premier élément

### cbegin

```cpp
ConstIterator cbegin() const noexcept
```

Alias const pour begin() (cohérence API STL)

### end

```cpp
Iterator end() noexcept
```

Itérateur modifiable vers après le dernier élément

### end

```cpp
ConstIterator end() const noexcept
```

Itérateur constant vers après le dernier élément

### cend

```cpp
ConstIterator cend() const noexcept
```

Alias const pour end() (cohérence API STL)

### rbegin

```cpp
ReverseIterator rbegin() noexcept
```

Itérateur inverse modifiable vers le dernier élément

### rbegin

```cpp
ConstReverseIterator rbegin() const noexcept
```

Itérateur inverse constant vers le dernier élément

### crbegin

```cpp
ConstReverseIterator crbegin() const noexcept
```

Alias const pour rbegin()

### rend

```cpp
ReverseIterator rend() noexcept
```

Itérateur inverse modifiable vers avant le premier élément

### rend

```cpp
ConstReverseIterator rend() const noexcept
```

Itérateur inverse constant vers avant le premier élément

### crend

```cpp
ConstReverseIterator crend() const noexcept
```

Alias const pour rend()

### Write

```cpp
NkStringBuilder &Write(const void *data, SizeType size)
```

Écrit des données brutes dans le builder

### WriteChar

```cpp
NkStringBuilder &WriteChar(char ch)
```

Écrit un caractère unique

### WriteLine

```cpp
NkStringBuilder &WriteLine(NkStringView str = NkStringView())
```

Écrit une chaîne suivie d'un saut de ligne

### operator NkString

```cpp
explicit operator NkString() const
```

Conversion explicite vers NkString

### operator NkStringView

```cpp
explicit operator NkStringView() const noexcept
```

Conversion explicite vers NkStringView

### operator const char *

```cpp
operator const char *() const noexcept
```

Conversion implicite vers C-string

### View

```cpp
NkStringView View() const noexcept
```

Retourne une vue sur le contenu actuel

### Swap

```cpp
void Swap(NkStringBuilder &other) noexcept
```

Échange le contenu avec un autre builder en O(1)

### Hash

```cpp
SizeType Hash() const noexcept
```

Calcule un hash rapide du contenu actuel

### Join

```cpp
static NkStringBuilder Join(NkStringView separator, const NkStringView *strings, SizeType count)
```

Joint un tableau de NkStringView avec un séparateur

### Join

```cpp
static NkStringBuilder Join(NkStringView separator, const NkStringBuilder *builders, SizeType count)
```

Joint un tableau de NkStringBuilder avec un séparateur

### Join

```cpp
template <typename Container> static NkStringBuilder Join(NkStringView separator, const Container &items)
```

Joint un conteneur quelconque avec un séparateur

## Descriptions des constantes

### DEFAULT_CAPACITY

```cpp
static constexpr SizeType DEFAULT_CAPACITY = 256
```

Capacité initiale par défaut pour les nouveaux builders

### MAX_CAPACITY

```cpp
static constexpr SizeType MAX_CAPACITY = (SizeType)-1 - 1
```

Capacité maximale théorique (évite overflow lors des calculs)

## Descriptions des types membres

### SizeType

```cpp
using SizeType = usize
```

Type utilisé pour les tailles, indices et capacités

### ValueType

```cpp
using ValueType = char
```

Type des éléments stockés (caractères)

### Iterator

```cpp
using Iterator = char *
```

Itérateur modifiable sur le buffer interne

### ConstIterator

```cpp
using ConstIterator = const char *
```

Itérateur constant sur le buffer interne

### ReverseIterator

```cpp
using ReverseIterator = char *
```

Itérateur inverse modifiable

### ConstReverseIterator

```cpp
using ConstReverseIterator = const char *
```

Itérateur inverse constant
