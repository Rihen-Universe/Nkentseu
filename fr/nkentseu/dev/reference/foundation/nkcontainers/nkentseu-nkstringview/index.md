# nkentseu::NkStringView

Vue de chaîne non-possessive en lecture seule

`#include "NKContainers/String/NkStringView.h"`


## Tutoriels

- Ton premier programme avec NKContainers
- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkStringView

```cpp
NKENTSEU_CONSTEXPR NkStringView() noexcept
```

Constructeur par défaut : vue vide et nulle

### NkStringView

```cpp
NKENTSEU_CONSTEXPR NkStringView(const char *str) noexcept
```

Constructeur depuis une chaîne C terminée par null

### NkStringView

```cpp
NKENTSEU_CONSTEXPR NkStringView(const char *str, SizeType length) noexcept
```

Constructeur depuis pointeur + longueur explicite

### NkStringView

```cpp
NkStringView(const NkString &str) noexcept
```

Constructeur depuis une instance NkString

### NkStringView

```cpp
template <SizeType N> NKENTSEU_CONSTEXPR NkStringView(const char (&str)[N]) noexcept
```

Constructeur depuis un tableau de caractères statique

### NkStringView

```cpp
NKENTSEU_CONSTEXPR NkStringView(const NkStringView &) noexcept = default
```

Constructeur de copie par défaut

### NkStringView

```cpp
NKENTSEU_CONSTEXPR NkStringView(NkStringView &&) noexcept = default
```

Constructeur de déplacement par défaut

### ~NkStringView

```cpp
~NkStringView() = default
```

Destructeur par défaut

### operator=

```cpp
NkStringView &operator=(const NkStringView &) noexcept = default
```

Opérateur d'affectation par copie

### operator=

```cpp
NkStringView &operator=(NkStringView &&) noexcept = default
```

Opérateur d'affectation par déplacement

### operator=

```cpp
NkStringView &operator=(const char *str) noexcept
```

Affectation depuis une chaîne C-style

### operator[]

```cpp
char operator[](SizeType index) const noexcept
```

Accès indexé sans vérification de bornes (release)

### At

```cpp
char At(SizeType index) const
```

Accès indexé avec vérification de bornes

### Front

```cpp
char Front() const noexcept
```

Accès au premier caractère de la vue

### Back

```cpp
char Back() const noexcept
```

Accès au dernier caractère de la vue

### Data

```cpp
const char *Data() const noexcept
```

Accès direct au pointeur de données brutes

### CStr

```cpp
NKENTSEU_CONSTEXPR const char *CStr() const noexcept
```

Accès compatible C-string (avec avertissement)

### DataMutable

```cpp
NKENTSEU_CONSTEXPR char *DataMutable() noexcept
```

Accès mutable aux données (contourne la const)

### Length

```cpp
NKENTSEU_CONSTEXPR SizeType Length() const noexcept
```

Retourne le nombre de caractères dans la vue

### Size

```cpp
NKENTSEU_CONSTEXPR SizeType Size() const noexcept
```

Alias pour Length() (convention STL)

### Count

```cpp
NKENTSEU_CONSTEXPR usize Count() const noexcept
```

Alias pour Length() avec cast explicite usize

### Empty

```cpp
NKENTSEU_CONSTEXPR bool Empty() const noexcept
```

Teste si la vue ne contient aucun caractère

### IsNull

```cpp
NKENTSEU_CONSTEXPR bool IsNull() const noexcept
```

Teste si le pointeur interne est nullptr

### IsNullOrEmpty

```cpp
NKENTSEU_CONSTEXPR bool IsNullOrEmpty() const noexcept
```

Teste si la vue est nullptr OU vide

### Capacity

```cpp
NKENTSEU_CONSTEXPR SizeType Capacity() const noexcept
```

Retourne la capacité théorique (identique à Length pour View)

### MaxSize

```cpp
NKENTSEU_CONSTEXPR SizeType MaxSize() const noexcept
```

Retourne la taille maximale théorique

### Clear

```cpp
void Clear() noexcept
```

Réinitialise la vue à l'état vide/null

### Reset

```cpp
void Reset() noexcept
```

Alias pour Clear() (sémantique de reset)

### RemovePrefix

```cpp
void RemovePrefix(SizeType n) noexcept
```

Réduit la vue en supprimant N caractères au début

### RemoveSuffix

```cpp
void RemoveSuffix(SizeType n) noexcept
```

Réduit la vue en supprimant N caractères à la fin

### ShrinkToFit

```cpp
NKENTSEU_CONSTEXPR void ShrinkToFit() noexcept
```

No-op pour compatibilité API conteneurs

### SubStr

```cpp
NkStringView SubStr(SizeType pos = 0, SizeType count = npos) const
```

Extrait une sous-vue à partir d'une position

### Slice

```cpp
NkStringView Slice(SizeType start, SizeType end) const
```

Extrait une sous-vue par bornes [start, end)

### Left

```cpp
NkStringView Left(SizeType count) const noexcept
```

Retourne les N premiers caractères

### Right

```cpp
NkStringView Right(SizeType count) const noexcept
```

Retourne les N derniers caractères

### Mid

```cpp
NkStringView Mid(SizeType pos, SizeType count = npos) const
```

Alias pour SubStr() (convention Qt-style)

### Trimmed

```cpp
NkStringView Trimmed() const noexcept
```

Retourne une vue avec espaces blancs supprimés aux deux extrémités

### TrimmedLeft

```cpp
NkStringView TrimmedLeft() const noexcept
```

Retourne une vue avec espaces blancs supprimés à gauche uniquement

### TrimmedRight

```cpp
NkStringView TrimmedRight() const noexcept
```

Retourne une vue avec espaces blancs supprimés à droite uniquement

### TrimmedChars

```cpp
NkStringView TrimmedChars(const char *chars) const noexcept
```

Trime les caractères spécifiés aux deux extrémités

### TrimmedLeftChars

```cpp
NkStringView TrimmedLeftChars(const char *chars) const noexcept
```

Trime les caractères spécifiés à gauche uniquement

### TrimmedRightChars

```cpp
NkStringView TrimmedRightChars(const char *chars) const noexcept
```

Trime les caractères spécifiés à droite uniquement

### Swap

```cpp
void Swap(NkStringView &other) noexcept
```

Échange le contenu de deux vues en O(1)

### Compare

```cpp
int Compare(NkStringView other) const noexcept
```

Compare lexicographiquement avec une autre vue

### CompareIgnoreCase

```cpp
int CompareIgnoreCase(NkStringView other) const noexcept
```

Compare en ignorant la casse ASCII

### CompareNatural

```cpp
int CompareNatural(NkStringView other) const noexcept
```

Compare avec tri "naturel" (nombres comparés numériquement)

### Equals

```cpp
bool Equals(NkStringView other) const noexcept
```

Teste l'égalité binaire avec une autre vue

### EqualsIgnoreCase

```cpp
bool EqualsIgnoreCase(NkStringView other) const noexcept
```

Teste l'égalité en ignorant la casse ASCII

### EqualsNatural

```cpp
bool EqualsNatural(NkStringView other) const noexcept
```

Teste l'égalité avec comparaison naturelle

### StartsWith

```cpp
bool StartsWith(NkStringView prefix) const noexcept
```

Vérifie si la vue commence par un préfixe donné

### StartsWith

```cpp
bool StartsWith(char c) const noexcept
```

Vérifie si la vue commence par un caractère donné

### StartsWithIgnoreCase

```cpp
bool StartsWithIgnoreCase(NkStringView prefix) const noexcept
```

Vérifie le préfixe en ignorant la casse

### EndsWith

```cpp
bool EndsWith(NkStringView suffix) const noexcept
```

Vérifie si la vue se termine par un suffixe donné

### EndsWith

```cpp
bool EndsWith(char c) const noexcept
```

Vérifie si la vue se termine par un caractère donné

### EndsWithIgnoreCase

```cpp
bool EndsWithIgnoreCase(NkStringView suffix) const noexcept
```

Vérifie le suffixe en ignorant la casse

### Contains

```cpp
bool Contains(NkStringView str) const noexcept
```

Vérifie si la vue contient une sous-chaîne donnée

### Contains

```cpp
bool Contains(char c) const noexcept
```

Vérifie si la vue contient un caractère donné

### ContainsIgnoreCase

```cpp
bool ContainsIgnoreCase(NkStringView str) const noexcept
```

Vérifie la présence d'une sous-chaîne (case-insensitive)

### ContainsAny

```cpp
bool ContainsAny(const char *chars) const noexcept
```

Vérifie si la vue contient au moins un des caractères donnés

### ContainsAll

```cpp
bool ContainsAll(const char *chars) const noexcept
```

Vérifie si la vue contient TOUS les caractères donnés

### ContainsNone

```cpp
bool ContainsNone(const char *chars) const noexcept
```

Vérifie si la vue ne contient AUCUN des caractères donnés

### Find

```cpp
SizeType Find(NkStringView str, SizeType pos = 0) const noexcept
```

Recherche la première occurrence d'une sous-chaîne

### Find

```cpp
SizeType Find(char c, SizeType pos = 0) const noexcept
```

Recherche la première occurrence d'un caractère

### FindIgnoreCase

```cpp
SizeType FindIgnoreCase(NkStringView str, SizeType pos = 0) const noexcept
```

Recherche case-insensitive d'une sous-chaîne

### RFind

```cpp
SizeType RFind(NkStringView str, SizeType pos = npos) const noexcept
```

Recherche la dernière occurrence d'une sous-chaîne

### RFind

```cpp
SizeType RFind(char c, SizeType pos = npos) const noexcept
```

Recherche la dernière occurrence d'un caractère

### RFindIgnoreCase

```cpp
SizeType RFindIgnoreCase(NkStringView str, SizeType pos = npos) const noexcept
```

Recherche arrière case-insensitive d'une sous-chaîne

### FindFirstOf

```cpp
SizeType FindFirstOf(NkStringView chars, SizeType pos = 0) const noexcept
```

Trouve le premier caractère appartenant à un ensemble

### FindFirstOf

```cpp
SizeType FindFirstOf(const char *chars, SizeType pos = 0) const noexcept
```

Trouve le premier caractère appartenant à un ensemble (C-string)

### FindFirstOf

```cpp
SizeType FindFirstOf(char c, SizeType pos = 0) const noexcept
```

Alias pour Find(char, pos) via interface FindFirstOf

### FindLastOf

```cpp
SizeType FindLastOf(NkStringView chars, SizeType pos = npos) const noexcept
```

Trouve le dernier caractère appartenant à un ensemble

### FindLastOf

```cpp
SizeType FindLastOf(const char *chars, SizeType pos = npos) const noexcept
```

Trouve le dernier caractère appartenant à un ensemble (C-string)

### FindLastOf

```cpp
SizeType FindLastOf(char c, SizeType pos = npos) const noexcept
```

Alias pour RFind(char, pos) via interface FindLastOf

### FindFirstNotOf

```cpp
SizeType FindFirstNotOf(NkStringView chars, SizeType pos = 0) const noexcept
```

Trouve le premier caractère N'APPARTENANT PAS à un ensemble

### FindFirstNotOf

```cpp
SizeType FindFirstNotOf(const char *chars, SizeType pos = 0) const noexcept
```

Trouve le premier caractère N'APPARTENANT PAS à un ensemble (C-string)

### FindFirstNotOf

```cpp
SizeType FindFirstNotOf(char c, SizeType pos = 0) const noexcept
```

Alias pour recherche d'un caractère spécifique via exclusion

### FindLastNotOf

```cpp
SizeType FindLastNotOf(NkStringView chars, SizeType pos = npos) const noexcept
```

Trouve le dernier caractère N'APPARTENANT PAS à un ensemble

### FindLastNotOf

```cpp
SizeType FindLastNotOf(const char *chars, SizeType pos = npos) const noexcept
```

Trouve le dernier caractère N'APPARTENANT PAS à un ensemble (C-string)

### FindLastNotOf

```cpp
SizeType FindLastNotOf(char c, SizeType pos = npos) const noexcept
```

Alias pour recherche arrière d'un caractère spécifique via exclusion

### Count

```cpp
SizeType Count(NkStringView str) const noexcept
```

Compte le nombre d'occurrences d'une sous-chaîne

### Count

```cpp
SizeType Count(char c) const noexcept
```

Compte le nombre d'occurrences d'un caractère

### CountAny

```cpp
SizeType CountAny(const char *chars) const noexcept
```

Compte le total d'occurrences de caractères d'un ensemble

### ToInt

```cpp
bool ToInt(int &out) const noexcept
```

Tente de parser la vue comme entier signé

### ToInt32

```cpp
bool ToInt32(int32 &out) const noexcept
```

Tente de parser comme int32 explicite

### ToInt64

```cpp
bool ToInt64(int64 &out) const noexcept
```

Tente de parser comme int64 pour grandes valeurs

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

### ToFloat

```cpp
bool ToFloat(float32 &out) const noexcept
```

Tente de parser comme nombre flottant simple précision

### ToDouble

```cpp
bool ToDouble(float64 &out) const noexcept
```

Tente de parser comme nombre flottant double précision

### ToBool

```cpp
bool ToBool(bool &out) const noexcept
```

Tente de parser comme valeur booléenne

### ToIntOrDefault

```cpp
int ToIntOrDefault(int defaultValue = 0) const noexcept
```

Parse en int ou retourne la valeur par défaut

### ToInt32OrDefault

```cpp
int32 ToInt32OrDefault(int32 defaultValue = 0) const noexcept
```

Parse en int32 avec fallback

### ToInt64OrDefault

```cpp
int64 ToInt64OrDefault(int64 defaultValue = 0) const noexcept
```

Parse en int64 avec fallback

### ToUIntOrDefault

```cpp
uint32 ToUIntOrDefault(uint32 defaultValue = 0) const noexcept
```

Parse en uint32 avec fallback

### ToUInt64OrDefault

```cpp
uint64 ToUInt64OrDefault(uint64 defaultValue = 0) const noexcept
```

Parse en uint64 avec fallback

### ToFloatOrDefault

```cpp
float32 ToFloatOrDefault(float32 defaultValue = 0.0f) const noexcept
```

Parse en float32 avec fallback

### ToDoubleOrDefault

```cpp
float64 ToDoubleOrDefault(float64 defaultValue = 0.0) const noexcept
```

Parse en float64 avec fallback

### ToBoolOrDefault

```cpp
bool ToBoolOrDefault(bool defaultValue = false) const noexcept
```

Parse en bool avec fallback

### ToString

```cpp
NkString ToString() const noexcept
```

Crée une copie possédante de la vue

### ToLower

```cpp
NkString ToLower() const noexcept
```

Retourne une version en minuscules (ASCII)

### ToUpper

```cpp
NkString ToUpper() const noexcept
```

Retourne une version en majuscules (ASCII)

### ToCapitalized

```cpp
NkString ToCapitalized() const noexcept
```

Retourne une version avec première lettre en majuscule

### ToTitleCase

```cpp
NkString ToTitleCase() const noexcept
```

Retourne une version en Title Case (majuscule après espace)

### IsWhitespace

```cpp
bool IsWhitespace() const noexcept
```

Vérifie si la vue ne contient que des espaces blancs

### IsDigits

```cpp
bool IsDigits() const noexcept
```

Vérifie si la vue ne contient que des chiffres décimaux

### IsAlpha

```cpp
bool IsAlpha() const noexcept
```

Vérifie si la vue ne contient que des lettres ASCII

### IsAlphaNumeric

```cpp
bool IsAlphaNumeric() const noexcept
```

Vérifie si la vue est alphanumérique ASCII

### IsHexDigits

```cpp
bool IsHexDigits() const noexcept
```

Vérifie si la vue contient uniquement des chiffres hexadécimaux

### IsLower

```cpp
bool IsLower() const noexcept
```

Vérifie si tous les caractères alphabétiques sont en minuscules

### IsUpper

```cpp
bool IsUpper() const noexcept
```

Vérifie si tous les caractères alphabétiques sont en majuscules

### IsPrintable

```cpp
bool IsPrintable() const noexcept
```

Vérifie si tous les caractères sont imprimables ASCII

### IsNumeric

```cpp
bool IsNumeric() const noexcept
```

Vérifie si la vue représente un nombre valide (entier ou flottant)

### IsInteger

```cpp
bool IsInteger() const noexcept
```

Vérifie si la vue représente un entier valide

### IsFloat

```cpp
bool IsFloat() const noexcept
```

Vérifie si la vue représente un flottant valide

### IsBoolean

```cpp
bool IsBoolean() const noexcept
```

Vérifie si la vue représente une valeur booléenne texte

### IsPalindrome

```cpp
bool IsPalindrome() const noexcept
```

Vérifie si la vue est un palindrome (lecture identique dans les deux sens)

### begin

```cpp
ConstIterator begin() const noexcept
```

Itérateur vers le premier élément

### end

```cpp
ConstIterator end() const noexcept
```

Itérateur vers la position après le dernier élément

### cbegin

```cpp
ConstIterator cbegin() const noexcept
```

Alias const pour begin() (cohérence API STL)

### cend

```cpp
ConstIterator cend() const noexcept
```

Alias const pour end() (cohérence API STL)

### rbegin

```cpp
ReverseIterator rbegin() const noexcept
```

Itérateur inverse vers le dernier élément

### rend

```cpp
ReverseIterator rend() const noexcept
```

Itérateur inverse vers avant le premier élément

### crbegin

```cpp
ConstReverseIterator crbegin() const noexcept
```

Alias const pour rbegin()

### crend

```cpp
ConstReverseIterator crend() const noexcept
```

Alias const pour rend()

### Hash

```cpp
SizeType Hash() const noexcept
```

Calcule un hash rapide de la vue

### HashIgnoreCase

```cpp
SizeType HashIgnoreCase() const noexcept
```

Calcule un hash case-insensitive

### HashFNV1a

```cpp
SizeType HashFNV1a() const noexcept
```

Calcule un hash via l'algorithme FNV-1a

### HashFNV1aIgnoreCase

```cpp
SizeType HashFNV1aIgnoreCase() const noexcept
```

Calcule un hash FNV-1a case-insensitive

### LevenshteinDistance

```cpp
SizeType LevenshteinDistance(NkStringView other) const noexcept
```

Calcule la distance de Levenshtein (nombre d'éditions)

### Similarity

```cpp
float64 Similarity(NkStringView other) const noexcept
```

Calcule un score de similarité normalisé [0.0 - 1.0]

### WithoutPrefix

```cpp
NkStringView WithoutPrefix(SizeType count) const noexcept
```

Retourne une vue sans les N premiers caractères

### WithoutSuffix

```cpp
NkStringView WithoutSuffix(SizeType count) const noexcept
```

Retourne une vue sans les N derniers caractères

### WithoutPadding

```cpp
NkStringView WithoutPadding() const noexcept
```

Alias pour Trimmed() (sémantique de suppression de padding)

### MatchesPattern

```cpp
bool MatchesPattern(NkStringView pattern) const noexcept
```

Vérifie si la vue correspond à un pattern avec wildcards

### MatchesRegex

```cpp
bool MatchesRegex(NkStringView regex) const noexcept
```

Vérifie si la vue correspond à une expression régulière

### FindLast

```cpp
SizeType FindLast(NkStringView str, SizeType pos = npos) const noexcept
```

Alias pour RFind(str, pos) (nom alternatif)

### FindLast

```cpp
SizeType FindLast(char c, SizeType pos = npos) const noexcept
```

Alias pour RFind(c, pos) (nom alternatif)

### operator*

```cpp
char operator*() const noexcept
```

Accès au premier caractère via déréférencement d'itérateur

### operator+=

```cpp
NkStringView &operator+=(NkStringView other) noexcept
```

Opérateur d'ajout : no-op pour StringView

### operator==

```cpp
template <typename T> bool operator==(const T &other) const noexcept
```

Opérateur d'égalité générique via conversion implicite

### operator!=

```cpp
template <typename T> bool operator!=(const T &other) const noexcept
```

Opérateur de différence générique

### operator<

```cpp
template <typename T> bool operator<(const T &other) const noexcept
```

Opérateur de comparaison inférieure générique

### operator<=

```cpp
template <typename T> bool operator<=(const T &other) const noexcept
```

Opérateur de comparaison inférieure ou égale générique

### operator>

```cpp
template <typename T> bool operator>(const T &other) const noexcept
```

Opérateur de comparaison supérieure générique

### operator>=

```cpp
template <typename T> bool operator>=(const T &other) const noexcept
```

Opérateur de comparaison supérieure ou égale générique

## Descriptions des constantes

### npos

```cpp
static constexpr SizeType npos = static_cast<SizeType>(-1)
```

Valeur spéciale représentant "non trouvé" ou "infini"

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

Type utilisé pour les tailles et indices

### Iterator

```cpp
using Iterator = const char *
```

Itérateur en lecture seule sur les caractères

### ConstIterator

```cpp
using ConstIterator = const char *
```

Alias pour itérateur constant (cohérence API)

### ReverseIterator

```cpp
using ReverseIterator = const char *
```

Itérateur inverse en lecture seule

### ConstReverseIterator

```cpp
using ConstReverseIterator = const char *
```

Alias pour itérateur inverse constant
