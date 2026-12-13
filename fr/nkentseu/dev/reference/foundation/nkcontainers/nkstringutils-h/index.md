# NkStringUtils.h

`#include "NKContainers/String/NkStringUtils.h"`

## Fonctions

### NkLength

```cpp
usize NkLength(NkStringView str)
```

Retourne la longueur d'une vue de chaîne

### NkEmpty

```cpp
bool NkEmpty(NkStringView str)
```

Vérifie si une vue de chaîne est vide

### NkIsNotEmpty

```cpp
bool NkIsNotEmpty(NkStringView str)
```

Vérifie si une vue de chaîne n'est pas vide

### NkToLower

```cpp
NkString NkToLower(NkStringView str)
```

Convertit une chaîne en minuscules (ASCII)

### NkToLowerInPlace

```cpp
void NkToLowerInPlace(NkString &str)
```

Convertit une chaîne en minuscules in-place

### NkToLower

```cpp
char NkToLower(char ch)
```

Convertit un caractère unique en minuscule (ASCII)

### NkToUpper

```cpp
NkString NkToUpper(NkStringView str)
```

Convertit une chaîne en majuscules (ASCII)

### NkToUpperInPlace

```cpp
void NkToUpperInPlace(NkString &str)
```

Convertit une chaîne en majuscules in-place

### NkToUpper

```cpp
char NkToUpper(char ch)
```

Convertit un caractère unique en majuscule (ASCII)

### NkToggleCase

```cpp
NkString NkToggleCase(NkStringView str)
```

Alterne la casse des caractères (minuscule->majuscule et inversement)

### NkToggleCaseInPlace

```cpp
void NkToggleCaseInPlace(NkString &str)
```

Alterne la casse in-place

### NkSwapCase

```cpp
NkString NkSwapCase(NkStringView str)
```

Inverse la casse (alias pour ToggleCase)

### NkSwapCaseInPlace

```cpp
void NkSwapCaseInPlace(NkString &str)
```

Inverse la casse in-place (alias pour ToggleCaseInPlace)

### NkTrimLeft

```cpp
NkStringView NkTrimLeft(NkStringView str)
```

Supprime les espaces blancs à gauche (retourne une vue)

### NkTrimRight

```cpp
NkStringView NkTrimRight(NkStringView str)
```

Supprime les espaces blancs à droite (retourne une vue)

### NkTrim

```cpp
NkStringView NkTrim(NkStringView str)
```

Supprime les espaces blancs aux deux extrémités (retourne une vue)

### NkTrimLeftCopy

```cpp
NkString NkTrimLeftCopy(NkStringView str)
```

Supprime les espaces blancs à gauche (retourne une copie possédante)

### NkTrimRightCopy

```cpp
NkString NkTrimRightCopy(NkStringView str)
```

Supprime les espaces blancs à droite (copie possédante)

### NkTrimCopy

```cpp
NkString NkTrimCopy(NkStringView str)
```

Supprime les espaces blancs aux deux extrémités (copie possédante)

### NkTrimLeftInPlace

```cpp
void NkTrimLeftInPlace(NkString &str)
```

Supprime les espaces blancs à gauche in-place

### NkTrimRightInPlace

```cpp
void NkTrimRightInPlace(NkString &str)
```

Supprime les espaces blancs à droite in-place

### NkTrimInPlace

```cpp
void NkTrimInPlace(NkString &str)
```

Supprime les espaces blancs aux deux extrémités in-place

### NkTrimLeftChars

```cpp
NkStringView NkTrimLeftChars(NkStringView str, NkStringView chars)
```

Trim avec ensemble de caractères personnalisés (retourne une vue)

### NkTrimRightChars

```cpp
NkStringView NkTrimRightChars(NkStringView str, NkStringView chars)
```

Trim droit avec caractères personnalisés (retourne une vue)

### NkTrimChars

```cpp
NkStringView NkTrimChars(NkStringView str, NkStringView chars)
```

Trim bilatéral avec caractères personnalisés (retourne une vue)

### NkSplit

```cpp
template <typename Container> void NkSplit(NkStringView str, NkStringView delimiter, Container &result)
```

Découpe une chaîne par délimiteur dans un conteneur

### NkSplit

```cpp
template <typename Container> void NkSplit(NkStringView str, char delimiter, Container &result)
```

Découpe une chaîne par caractère délimiteur dans un conteneur

### NkSplitAny

```cpp
template <typename Container> void NkSplitAny(NkStringView str, NkStringView delimiters, Container &result)
```

Découpe une chaîne par n'importe lequel des délimiteurs donnés

### NkSplitNoEmpty

```cpp
template <typename Container> void NkSplitNoEmpty(NkStringView str, NkStringView delimiter, Container &result)
```

Découpe une chaîne en excluant les parties vides du résultat

### NkSplitEach

```cpp
template <typename Callback> void NkSplitEach(NkStringView str, char delimiter, Callback callback)
```

Découpe une chaîne avec callback pour traitement immédiat

### NkSplitN

```cpp
template <typename Container> void NkSplitN(NkStringView str, NkStringView delimiter, usize maxSplit, Container &result)
```

Découpe une chaîne en limitant le nombre de parties produites

### NkSplitLines

```cpp
template <typename Container> void NkSplitLines(NkStringView str, Container &result, bool keepLineBreaks = false)
```

Découpe une chaîne par lignes (gestion \n et \r\n)

### NkJoin

```cpp
NkString NkJoin(const NkStringView *strings, usize count, NkStringView separator)
```

Concatène un tableau de vues de chaînes avec séparateur

### NkJoin

```cpp
template <usize N> NkString NkJoin(const NkStringView (&strings)[N], NkStringView separator)
```

Concatène un tableau statique de vues de chaînes avec séparateur

### NkJoin

```cpp
template <typename Container> NkString NkJoin(const Container &strings, NkStringView separator)
```

Concatène un conteneur quelconque de chaînes avec séparateur

### NkJoinTransform

```cpp
template <typename Container, typename Transformer> NkString NkJoinTransform(const Container &items, NkStringView separator, Transformer transformer)
```

Concatène un conteneur avec transformation de chaque élément

### NkReplace

```cpp
NkString NkReplace(NkStringView str, NkStringView from, NkStringView to)
```

Remplace la première occurrence d'une sous-chaîne

### NkReplaceAll

```cpp
NkString NkReplaceAll(NkStringView str, NkStringView from, NkStringView to)
```

Remplace toutes les occurrences d'une sous-chaîne

### NkReplaceInPlace

```cpp
void NkReplaceInPlace(NkString &str, NkStringView from, NkStringView to)
```

Remplace la première occurrence in-place

### NkReplaceAllInPlace

```cpp
void NkReplaceAllInPlace(NkString &str, NkStringView from, NkStringView to)
```

Remplace toutes les occurrences in-place

### NkReplaceFirst

```cpp
NkString NkReplaceFirst(NkStringView str, NkStringView from, NkStringView to)
```

Remplace uniquement la première occurrence (alias pour NkReplace)

### NkReplaceLast

```cpp
NkString NkReplaceLast(NkStringView str, NkStringView from, NkStringView to)
```

Remplace uniquement la dernière occurrence

### NkReplaceFirstInPlace

```cpp
void NkReplaceFirstInPlace(NkString &str, NkStringView from, NkStringView to)
```

Remplace la première occurrence in-place (alias)

### NkReplaceLastInPlace

```cpp
void NkReplaceLastInPlace(NkString &str, NkStringView from, NkStringView to)
```

Remplace la dernière occurrence in-place

### NkReplaceCallback

```cpp
template <typename Callback> NkString NkReplaceCallback(NkStringView str, NkStringView pattern, Callback callback)
```

Remplace les occurrences via callback de transformation

### NkStartsWith

```cpp
bool NkStartsWith(NkStringView str, NkStringView prefix)
```

Vérifie si une chaîne commence par un préfixe donné

### NkStartsWithIgnoreCase

```cpp
bool NkStartsWithIgnoreCase(NkStringView str, NkStringView prefix)
```

Vérifie le préfixe en ignorant la casse ASCII

### NkEndsWith

```cpp
bool NkEndsWith(NkStringView str, NkStringView suffix)
```

Vérifie si une chaîne se termine par un suffixe donné

### NkEndsWithIgnoreCase

```cpp
bool NkEndsWithIgnoreCase(NkStringView str, NkStringView suffix)
```

Vérifie le suffixe en ignorant la casse ASCII

### NkContains

```cpp
bool NkContains(NkStringView str, NkStringView substring)
```

Vérifie si une chaîne contient une sous-chaîne donnée

### NkContainsIgnoreCase

```cpp
bool NkContainsIgnoreCase(NkStringView str, NkStringView substring)
```

Vérifie la présence d'une sous-chaîne (case-insensitive)

### NkContainsAny

```cpp
bool NkContainsAny(NkStringView str, NkStringView characters)
```

Vérifie si str contient au moins un des caractères donnés

### NkContainsNone

```cpp
bool NkContainsNone(NkStringView str, NkStringView characters)
```

Vérifie si str ne contient AUCUN des caractères donnés

### NkContainsOnly

```cpp
bool NkContainsOnly(NkStringView str, NkStringView characters)
```

Vérifie si str contient UNIQUEMENT les caractères donnés

### NkFindFirstOf

```cpp
usize NkFindFirstOf(NkStringView str, NkStringView characters, usize start = 0)
```

Trouve la première occurrence d'un caractère parmi un ensemble

### NkFindLastOf

```cpp
usize NkFindLastOf(NkStringView str, NkStringView characters)
```

Trouve la dernière occurrence d'un caractère parmi un ensemble

### NkFindFirstNotOf

```cpp
usize NkFindFirstNotOf(NkStringView str, NkStringView characters, usize start = 0)
```

Trouve le premier caractère N'APPARTENANT PAS à un ensemble

### NkFindLastNotOf

```cpp
usize NkFindLastNotOf(NkStringView str, NkStringView characters)
```

Trouve le dernier caractère N'APPARTENANT PAS à un ensemble

### NkCount

```cpp
usize NkCount(NkStringView str, NkStringView substring)
```

Compte le nombre d'occurrences d'une sous-chaîne

### NkCount

```cpp
usize NkCount(NkStringView str, char character)
```

Compte le nombre d'occurrences d'un caractère

### NkFindIgnoreCase

```cpp
usize NkFindIgnoreCase(NkStringView str, NkStringView substring, usize start = 0)
```

Recherche insensible à la casse d'une sous-chaîne

### NkFindLastIgnoreCase

```cpp
usize NkFindLastIgnoreCase(NkStringView str, NkStringView substring)
```

Recherche arrière insensible à la casse d'une sous-chaîne

### NkSubstringBetween

```cpp
NkStringView NkSubstringBetween(NkStringView str, NkStringView startDelim, NkStringView endDelim)
```

Extrait la sous-chaîne située entre deux délimiteurs

### NkSubstringBetweenCopy

```cpp
NkString NkSubstringBetweenCopy(NkStringView str, NkStringView startDelim, NkStringView endDelim)
```

Extrait la sous-chaîne entre délimiteurs (copie possédante)

### NkSubstringBefore

```cpp
NkStringView NkSubstringBefore(NkStringView str, NkStringView delimiter)
```

Extrait tout ce qui précède un délimiteur

### NkSubstringAfter

```cpp
NkStringView NkSubstringAfter(NkStringView str, NkStringView delimiter)
```

Extrait tout ce qui suit un délimiteur

### NkSubstringBeforeLast

```cpp
NkStringView NkSubstringBeforeLast(NkStringView str, NkStringView delimiter)
```

Extrait tout ce qui précède le DERNIER délimiteur

### NkSubstringAfterLast

```cpp
NkStringView NkSubstringAfterLast(NkStringView str, NkStringView delimiter)
```

Extrait tout ce qui suit le DERNIER délimiteur

### NkFirstChar

```cpp
char NkFirstChar(NkStringView str)
```

Retourne le premier caractère d'une chaîne

### NkLastChar

```cpp
char NkLastChar(NkStringView str)
```

Retourne le dernier caractère d'une chaîne

### NkFirstChars

```cpp
NkStringView NkFirstChars(NkStringView str, usize count)
```

Extrait les N premiers caractères (retourne une vue)

### NkLastChars

```cpp
NkStringView NkLastChars(NkStringView str, usize count)
```

Extrait les N derniers caractères (retourne une vue)

### NkMid

```cpp
NkStringView NkMid(NkStringView str, usize start, usize count = NkStringView::npos)
```

Extrait une sous-chaîne à partir d'une position (alias pour SubStr)

### NkCapitalize

```cpp
NkString NkCapitalize(NkStringView str)
```

Met la première lettre en majuscule, le reste inchangé

### NkCapitalizeInPlace

```cpp
void NkCapitalizeInPlace(NkString &str)
```

Capitalise la première lettre in-place

### NkTitleCase

```cpp
NkString NkTitleCase(NkStringView str)
```

Met la première lettre de chaque mot en majuscule

### NkTitleCaseInPlace

```cpp
void NkTitleCaseInPlace(NkString &str)
```

Applique le title case in-place

### NkReverse

```cpp
NkString NkReverse(NkStringView str)
```

Inverse l'ordre des caractères

### NkReverseInPlace

```cpp
void NkReverseInPlace(NkString &str)
```

Inverse la chaîne in-place

### NkRemoveChars

```cpp
NkString NkRemoveChars(NkStringView str, NkStringView charsToRemove)
```

Supprime toutes les occurrences des caractères spécifiés

### NkRemoveCharsInPlace

```cpp
void NkRemoveCharsInPlace(NkString &str, NkStringView charsToRemove)
```

Supprime les caractères spécifiés in-place

### NkRemoveDuplicates

```cpp
NkString NkRemoveDuplicates(NkStringView str, char duplicateChar)
```

Supprime les occurrences consécutives d'un caractère

### NkRemoveDuplicatesInPlace

```cpp
void NkRemoveDuplicatesInPlace(NkString &str, char duplicateChar)
```

Supprime les doublons consécutifs in-place

### NkRemoveExtraSpaces

```cpp
NkString NkRemoveExtraSpaces(NkStringView str)
```

Remplace les séquences d'espaces multiples par un seul espace

### NkRemoveExtraSpacesInPlace

```cpp
void NkRemoveExtraSpacesInPlace(NkString &str)
```

Normalise les espaces in-place

### NkInsert

```cpp
NkString NkInsert(NkStringView str, usize position, NkStringView insertStr)
```

Insère une sous-chaîne à une position donnée

### NkInsertInPlace

```cpp
void NkInsertInPlace(NkString &str, usize position, NkStringView insertStr)
```

Insère une sous-chaîne in-place

### NkErase

```cpp
NkString NkErase(NkStringView str, usize position, usize count)
```

Supprime une plage de caractères

### NkEraseInPlace

```cpp
void NkEraseInPlace(NkString &str, usize position, usize count)
```

Supprime une plage de caractères in-place

### NkParseInt

```cpp
bool NkParseInt(NkStringView str, int32 &out)
```

Tente de parser une chaîne comme entier 32 bits signé

### NkParseInt64

```cpp
bool NkParseInt64(NkStringView str, int64 &out)
```

Tente de parser comme entier 64 bits signé

### NkParseUInt

```cpp
bool NkParseUInt(NkStringView str, uint32 &out)
```

Tente de parser comme entier non-signé 32 bits

### NkParseUInt64

```cpp
bool NkParseUInt64(NkStringView str, uint64 &out)
```

Tente de parser comme entier non-signé 64 bits

### NkParseFloat

```cpp
bool NkParseFloat(NkStringView str, float32 &out)
```

Tente de parser comme flottant 32 bits

### NkParseDouble

```cpp
bool NkParseDouble(NkStringView str, float64 &out)
```

Tente de parser comme flottant 64 bits

### NkParseBool

```cpp
bool NkParseBool(NkStringView str, bool &out)
```

Tente de parser comme valeur booléenne texte

### NkToHex

```cpp
NkString NkToHex(int32 value, bool prefix = false)
```

Convertit un entier signé 32 bits en hexadécimal

### NkToHex

```cpp
NkString NkToHex(int64 value, bool prefix = false)
```

Convertit un entier signé 64 bits en hexadécimal

### NkToHex

```cpp
NkString NkToHex(uint32 value, bool prefix = false)
```

Convertit un entier non-signé 32 bits en hexadécimal

### NkToHex

```cpp
NkString NkToHex(uint64 value, bool prefix = false)
```

Convertit un entier non-signé 64 bits en hexadécimal

### NkParseHex

```cpp
bool NkParseHex(NkStringView str, uint32 &out)
```

Tente de parser une chaîne hexadécimale en uint32

### NkParseHex

```cpp
bool NkParseHex(NkStringView str, uint64 &out)
```

Tente de parser une chaîne hexadécimale en uint64

### NkCompareIgnoreCase

```cpp
int NkCompareIgnoreCase(NkStringView lhs, NkStringView rhs)
```

Compare deux chaînes en ignorant la casse ASCII

### NkEqualsIgnoreCase

```cpp
bool NkEqualsIgnoreCase(NkStringView lhs, NkStringView rhs)
```

Teste l'égalité de deux chaînes (case-insensitive ASCII)

### NkCompareNatural

```cpp
int NkCompareNatural(NkStringView lhs, NkStringView rhs)
```

Compare deux chaînes avec tri "naturel" (nombres comparés numériquement)

### NkCompareNaturalIgnoreCase

```cpp
int NkCompareNaturalIgnoreCase(NkStringView lhs, NkStringView rhs)
```

Compare avec tri naturel en ignorant la casse

### NkIsWhitespace

```cpp
bool NkIsWhitespace(char ch)
```

Vérifie si un caractère est un espace blanc ASCII

### NkIsDigit

```cpp
bool NkIsDigit(char ch)
```

Vérifie si un caractère est un chiffre décimal (0-9)

### NkIsAlpha

```cpp
bool NkIsAlpha(char ch)
```

Vérifie si un caractère est une lettre alphabétique ASCII

### NkIsAlphaNumeric

```cpp
bool NkIsAlphaNumeric(char ch)
```

Vérifie si un caractère est alphanumérique ASCII

### NkIsLower

```cpp
bool NkIsLower(char ch)
```

Vérifie si un caractère est une minuscule ASCII

### NkIsUpper

```cpp
bool NkIsUpper(char ch)
```

Vérifie si un caractère est une majuscule ASCII

### NkIsHexDigit

```cpp
bool NkIsHexDigit(char ch)
```

Vérifie si un caractère est un chiffre hexadécimal

### NkIsPrintable

```cpp
bool NkIsPrintable(char ch)
```

Vérifie si un caractère est imprimable ASCII

### NkIsAllWhitespace

```cpp
bool NkIsAllWhitespace(NkStringView str)
```

Vérifie si une chaîne ne contient que des espaces blancs

### NkIsAllDigits

```cpp
bool NkIsAllDigits(NkStringView str)
```

Vérifie si une chaîne ne contient que des chiffres décimaux

### NkIsAllAlpha

```cpp
bool NkIsAllAlpha(NkStringView str)
```

Vérifie si une chaîne ne contient que des lettres ASCII

### NkIsAllAlphaNumeric

```cpp
bool NkIsAllAlphaNumeric(NkStringView str)
```

Vérifie si une chaîne est alphanumérique ASCII

### NkIsAllHexDigits

```cpp
bool NkIsAllHexDigits(NkStringView str)
```

Vérifie si une chaîne ne contient que des chiffres hexadécimaux

### NkIsAllPrintable

```cpp
bool NkIsAllPrintable(NkStringView str)
```

Vérifie si une chaîne ne contient que des caractères imprimables ASCII

### NkIsNumeric

```cpp
bool NkIsNumeric(NkStringView str)
```

Vérifie si une chaîne représente un nombre valide (entier ou flottant)

### NkIsInteger

```cpp
bool NkIsInteger(NkStringView str)
```

Vérifie si une chaîne représente un entier valide

### NkIsPalindrome

```cpp
bool NkIsPalindrome(NkStringView str, bool ignoreCase = false)
```

Vérifie si une chaîne est un palindrome

### NkPadLeft

```cpp
NkString NkPadLeft(NkStringView str, usize totalWidth, char paddingChar = ' ')
```

Remplit à gauche avec un caractère pour atteindre une largeur cible

### NkPadRight

```cpp
NkString NkPadRight(NkStringView str, usize totalWidth, char paddingChar = ' ')
```

Remplit à droite avec un caractère pour atteindre une largeur cible

### NkPadCenter

```cpp
NkString NkPadCenter(NkStringView str, usize totalWidth, char paddingChar = ' ')
```

Centre la chaîne avec remplissage symétrique

### NkRepeat

```cpp
NkString NkRepeat(NkStringView str, usize count)
```

Répète une sous-chaîne N fois

### NkRepeat

```cpp
NkString NkRepeat(char ch, usize count)
```

Répète un caractère unique N fois

### NkEscape

```cpp
NkString NkEscape(NkStringView str, NkStringView charsToEscape, char escapeChar = '\\')
```

Échappe les caractères spéciaux avec un caractère d'échappement

### NkUnescape

```cpp
NkString NkUnescape(NkStringView str, char escapeChar = '\\')
```

Déséchappe une chaîne précédemment échappée

### NkCEscape

```cpp
NkString NkCEscape(NkStringView str)
```

Échappe une chaîne pour usage dans du code C/C++

### NkCUnescape

```cpp
NkString NkCUnescape(NkStringView str)
```

Déséchappe une chaîne C-style

### NkHTMLEscape

```cpp
NkString NkHTMLEscape(NkStringView str)
```

Échappe une chaîne pour insertion sûre dans du HTML

### NkHTMLUnescape

```cpp
NkString NkHTMLUnescape(NkStringView str)
```

Déséchappe les entités HTML

### NkURLEncode

```cpp
NkString NkURLEncode(NkStringView str)
```

Encode une chaîne pour inclusion dans une URL (percent-encoding)

### NkURLDecode

```cpp
NkString NkURLDecode(NkStringView str)
```

Décode une chaîne URL-encodée (percent-decoding)

### NkHashFNV1a

```cpp
uint64 NkHashFNV1a(NkStringView str)
```

Calcule un hash FNV-1a 64 bits d'une chaîne

### NkHashFNV1aIgnoreCase

```cpp
uint64 NkHashFNV1aIgnoreCase(NkStringView str)
```

Calcule un hash FNV-1a case-insensitive

### NkHashDJB2

```cpp
uint64 NkHashDJB2(NkStringView str)
```

Calcule un hash DJB2 64 bits d'une chaîne

### NkHashSDBM

```cpp
uint64 NkHashSDBM(NkStringView str)
```

Calcule un hash SDBM 64 bits d'une chaîne

### NkToAscii

```cpp
NkString NkToAscii(NkStringView str, char replacement = '?')
```

Convertit UTF-8 en ASCII avec remplacement des caractères non-ASCII

### NkIsValidAscii

```cpp
bool NkIsValidAscii(NkStringView str)
```

Vérifie si une chaîne contient uniquement des caractères ASCII valides

### NkGetFileName

```cpp
NkStringView NkGetFileName(NkStringView path)
```

Extrait le nom de fichier depuis un chemin

### NkGetFileNameWithoutExtension

```cpp
NkStringView NkGetFileNameWithoutExtension(NkStringView path)
```

Extrait le nom de fichier sans extension

### NkGetDirectory

```cpp
NkStringView NkGetDirectory(NkStringView path)
```

Extrait le répertoire parent depuis un chemin

### NkGetExtension

```cpp
NkStringView NkGetExtension(NkStringView path)
```

Extrait l'extension de fichier (avec le point)

### NkChangeExtension

```cpp
NkString NkChangeExtension(NkStringView path, NkStringView newExtension)
```

Remplace l'extension d'un chemin par une nouvelle

### NkCombinePaths

```cpp
NkString NkCombinePaths(NkStringView path1, NkStringView path2)
```

Combine deux composantes de chemin avec le séparateur approprié

### NkNormalizePath

```cpp
NkString NkNormalizePath(NkStringView path, char separator = '/')
```

Normalise les séparateurs de chemin vers un caractère cible

### NkIsAbsolutePath

```cpp
bool NkIsAbsolutePath(NkStringView path)
```

Vérifie si un chemin est absolu

### NkReplaceTemplates

```cpp
template <typename Map> NkString NkReplaceTemplates(NkStringView str, const Map &replacements)
```

Remplace les placeholders {{key}} par des valeurs depuis une map

### NkRemoveComments

```cpp
NkString NkRemoveComments(NkStringView str, NkStringView commentMarkers = "//#"); /** * @brief Normalise les fins de ligne vers un format cible * * @param str Vue de chaÃ®ne source avec fins de ligne potentiellement mixtes * @param newline SÃ©quence de fin de ligne cible (dÃ©faut: "\n") * @return Nouvelle instance NkString avec fins de ligne uniformisÃ©es * * @note ReconnaÃ®t et convertit : \r\n (Windows), \n (Unix), \r (Mac classique). * Utile pour : portabilitÃ© entre plateformes, gÃ©nÃ©ration de fichiers cohÃ©rents. */ NkString NkNormalizeLineEndings(NkStringView str, NkStringView newline = "\n"); /** * @brief Compte le nombre de lignes dans une chaÃ®ne * * @param str Vue de chaÃ®ne Ã analyser * @return Nombre de lignes (dÃ©fini par le nombre de sauts de ligne + 1 si non vide) * * @note Une chaÃ®ne vide contient 0 ligne. * "a\nb\nc" -> 3 lignes, "a" -> 1 ligne, "" -> 0 ligne. */ usize NkCountLines(NkStringView str); /** * @brief Extrait une ligne spÃ©cifique par numÃ©ro (0-indexÃ©) * * @param str Vue de chaÃ®ne multi-lignes Ã parcourir * @param lineNumber Index de la ligne Ã extraire (0 = premiÃ¨re ligne) * @return Vue sur la ligne demandÃ©e, ou vue vide si lineNumber hors limites * * @note Les sauts de ligne ne sont pas inclus dans le rÃ©sultat. * Parcours sÃ©quentiel : complexitÃ© O(n) pour accÃ©der Ã la ligne N. */ NkStringView NkGetLine(NkStringView str, usize lineNumber); // ===================================================================== // SECTION : MANIPULATIONS DIVERSES DE CHAÃNES // ===================================================================== /** * @brief Remplit une chaÃ®ne mutable avec un caractÃ¨re rÃ©pÃ©tÃ© * * @param str RÃ©fÃ©rence vers la chaÃ®ne Ã remplir * @param ch CaractÃ¨re Ã rÃ©pÃ©ter * @param count Nombre de rÃ©pÃ©titions * * @note Redimensionne str Ã count caractÃ¨res puis remplit avec ch. * Ãquivalent Ã : str.Resize(count); std::fill(str.begin(), str.end(), ch); */ void NkFill(NkString &str, char ch, usize count); /** * @brief CrÃ©e une nouvelle chaÃ®ne remplie d'un caractÃ¨re rÃ©pÃ©tÃ© * * @param ch CaractÃ¨re Ã rÃ©pÃ©ter * @param count Nombre de rÃ©pÃ©titions * @return Nouvelle instance NkString contenant ch rÃ©pÃ©tÃ© count fois * * @note Alias pratique pour NkRepeat(ch, count) : mÃªme fonctionnalitÃ©. */ NkString NkFillCopy(char ch, usize count); /** * @brief Nettoie une chaÃ®ne : trim + suppression espaces multiples * * @param str Vue de chaÃ®ne source * @return Nouvelle instance NkString nettoyÃ©e * * @note Combine : NkTrim() + NkRemoveExtraSpaces() * Ex: " a b " -> "a b" */ NkString NkClean(NkStringView str); /** * @brief Nettoie une chaÃ®ne in-place * * @param str RÃ©fÃ©rence vers la chaÃ®ne Ã nettoyer * * @note Applique TrimInPlace + RemoveExtraSpacesInPlace sÃ©quentiellement. */ void NkCleanInPlace(NkString &str); /** * @brief Remplit une chaÃ®ne avec un caractÃ¨re pour atteindre une longueur cible * * @param str Vue de chaÃ®ne source * @param fillChar CaractÃ¨re de remplissage * @param totalLength Longueur finale souhaitÃ©e * @param left true pour padding Ã gauche, false pour padding Ã droite * @return Nouvelle instance NkString avec remplissage appliquÃ© * * @note Alias sÃ©mantique pour NkPadLeft/NkPadRight selon le paramÃ¨tre left. */ NkString NkFillMissing(NkStringView str, char fillChar, usize totalLength, bool left = true); // =====================================================================
```

Supprime les commentaires d'une chaîne source

### NkNormalizeLineEndings

```cpp
NkString NkNormalizeLineEndings(NkStringView str, NkStringView newline = "\n")
```

Normalise les fins de ligne vers un format cible

### NkCountLines

```cpp
usize NkCountLines(NkStringView str)
```

Compte le nombre de lignes dans une chaîne

### NkGetLine

```cpp
NkStringView NkGetLine(NkStringView str, usize lineNumber)
```

Extrait une ligne spécifique par numéro (0-indexé)

### NkFill

```cpp
void NkFill(NkString &str, char ch, usize count)
```

Remplit une chaîne mutable avec un caractère répété

### NkFillCopy

```cpp
NkString NkFillCopy(char ch, usize count)
```

Crée une nouvelle chaîne remplie d'un caractère répété

### NkClean

```cpp
NkString NkClean(NkStringView str)
```

Nettoie une chaîne : trim + suppression espaces multiples

### NkCleanInPlace

```cpp
void NkCleanInPlace(NkString &str)
```

Nettoie une chaîne in-place

### NkFillMissing

```cpp
NkString NkFillMissing(NkStringView str, char fillChar, usize totalLength, bool left = true)
```

Remplit une chaîne avec un caractère pour atteindre une longueur cible

### NkReplaceChar

```cpp
NkString NkReplaceChar(NkStringView str, char from, char to)
```

Remplace toutes les occurrences d'un caractère par un autre

### NkReplaceCharInPlace

```cpp
void NkReplaceCharInPlace(NkString &str, char from, char to)
```

Remplace un caractère par un autre in-place

### NkReplaceAllChars

```cpp
NkString NkReplaceAllChars(NkStringView str, char from, char to)
```

Alias pour NkReplaceChar (nom alternatif)

### NkReplaceAllCharsInPlace

```cpp
void NkReplaceAllCharsInPlace(NkString &str, char from, char to)
```

Alias pour NkReplaceCharInPlace (nom alternatif)

### NkRemoveAt

```cpp
NkString NkRemoveAt(NkStringView str, usize position)
```

Supprime le caractère à une position donnée

### NkRemoveAtInPlace

```cpp
void NkRemoveAtInPlace(NkString &str, usize position)
```

Supprime le caractère à une position in-place

### NkInsertChar

```cpp
NkString NkInsertChar(NkStringView str, usize position, char ch)
```

Insère un caractère unique à une position donnée

### NkInsertCharInPlace

```cpp
void NkInsertCharInPlace(NkString &str, usize position, char ch)
```

Insère un caractère unique in-place

### NkMatchesPattern

```cpp
bool NkMatchesPattern(NkStringView str, NkStringView pattern)
```

Vérifie si une chaîne correspond à un pattern avec wildcards

### NkIsEmail

```cpp
bool NkIsEmail(NkStringView str)
```

Vérifie si une chaîne a un format d'email valide (basique)

### NkIsURL

```cpp
bool NkIsURL(NkStringView str)
```

Vérifie si une chaîne a un format d'URL valide (basique)

### NkIsIdentifier

```cpp
bool NkIsIdentifier(NkStringView str)
```

Vérifie si une chaîne est un identifiant valide (style C/C++)

### NkRandomString

```cpp
NkString NkRandomString( usize length, NkStringView charset = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")
```

Génère une chaîne aléatoire de longueur donnée

### NkGenerateUUID

```cpp
NkString NkGenerateUUID()
```

Génère un UUID version 4 (aléatoire) au format standard

### NkObfuscate

```cpp
NkString NkObfuscate(NkStringView str, uint32 seed = 0)
```

Applique une obfuscation simple réversible à une chaîne

### NkDeobfuscate

```cpp
NkString NkDeobfuscate(NkStringView str, uint32 seed = 0)
```

Désobfusque une chaîne précédemment obfusquée

### NkLevenshteinDistance

```cpp
usize NkLevenshteinDistance(NkStringView str1, NkStringView str2)
```

Calcule la distance de Levenshtein entre deux chaînes

### NkSimilarity

```cpp
float64 NkSimilarity(NkStringView str1, NkStringView str2)
```

Calcule un score de similarité normalisé [0.0 - 1.0] entre deux chaînes

### NkMakeView

```cpp
NkStringView NkMakeView(const char *data, usize length)
```

Crée une vue de chaîne à partir de données brutes + longueur

### NkMakeView

```cpp
NkStringView NkMakeView(const char *cstr)
```

Crée une vue de chaîne à partir d'une C-string terminée par null

### NkSafeCopy

```cpp
usize NkSafeCopy(char *dest, usize destSize, NkStringView src)
```

Copie une vue de chaîne dans un buffer avec vérification de bornes

### NkSafeConcat

```cpp
usize NkSafeConcat(char *dest, usize destSize, NkStringView src)
```

Concatène une vue de chaîne à un buffer existant avec vérification de bornes

