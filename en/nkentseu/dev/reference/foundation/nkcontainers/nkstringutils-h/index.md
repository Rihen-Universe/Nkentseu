# NkStringUtils.h

`#include "NKContainers/String/NkStringUtils.h"`

## Functions

### NkLength

```cpp
usize NkLength(NkStringView str)
```

Returns the length of a string view

### NkEmpty

```cpp
bool NkEmpty(NkStringView str)
```

Checks whether a string view is empty

### NkIsNotEmpty

```cpp
bool NkIsNotEmpty(NkStringView str)
```

Checks whether a string view is not empty

### NkToLower

```cpp
NkString NkToLower(NkStringView str)
```

Converts a string to lowercase (ASCII)

### NkToLowerInPlace

```cpp
void NkToLowerInPlace(NkString &str)
```

Converts a string to lowercase in place

### NkToLower

```cpp
char NkToLower(char ch)
```

Converts a single character to lowercase (ASCII)

### NkToUpper

```cpp
NkString NkToUpper(NkStringView str)
```

Converts a string to uppercase (ASCII)

### NkToUpperInPlace

```cpp
void NkToUpperInPlace(NkString &str)
```

Converts a string to uppercase in place

### NkToUpper

```cpp
char NkToUpper(char ch)
```

Converts a single character to uppercase (ASCII)

### NkToggleCase

```cpp
NkString NkToggleCase(NkStringView str)
```

Toggles the case of the characters (lowercase to uppercase and the reverse)

### NkToggleCaseInPlace

```cpp
void NkToggleCaseInPlace(NkString &str)
```

Toggles the case in place

### NkSwapCase

```cpp
NkString NkSwapCase(NkStringView str)
```

Inverts the case (alias for ToggleCase)

### NkSwapCaseInPlace

```cpp
void NkSwapCaseInPlace(NkString &str)
```

Inverts the case in place (alias for ToggleCaseInPlace)

### NkTrimLeft

```cpp
NkStringView NkTrimLeft(NkStringView str)
```

Removes the whitespace on the left (returns a view)

### NkTrimRight

```cpp
NkStringView NkTrimRight(NkStringView str)
```

Removes the whitespace on the right (returns a view)

### NkTrim

```cpp
NkStringView NkTrim(NkStringView str)
```

Removes the whitespace at both ends (returns a view)

### NkTrimLeftCopy

```cpp
NkString NkTrimLeftCopy(NkStringView str)
```

Removes the whitespace on the left (returns an owning copy)

### NkTrimRightCopy

```cpp
NkString NkTrimRightCopy(NkStringView str)
```

Removes the whitespace on the right (owning copy)

### NkTrimCopy

```cpp
NkString NkTrimCopy(NkStringView str)
```

Removes the whitespace at both ends (owning copy)

### NkTrimLeftInPlace

```cpp
void NkTrimLeftInPlace(NkString &str)
```

Removes the whitespace on the left in place

### NkTrimRightInPlace

```cpp
void NkTrimRightInPlace(NkString &str)
```

Removes the whitespace on the right in place

### NkTrimInPlace

```cpp
void NkTrimInPlace(NkString &str)
```

Removes the whitespace at both ends in place

### NkTrimLeftChars

```cpp
NkStringView NkTrimLeftChars(NkStringView str, NkStringView chars)
```

Trim with a custom set of characters (returns a view)

### NkTrimRightChars

```cpp
NkStringView NkTrimRightChars(NkStringView str, NkStringView chars)
```

Right trim with custom characters (returns a view)

### NkTrimChars

```cpp
NkStringView NkTrimChars(NkStringView str, NkStringView chars)
```

Two-sided trim with custom characters (returns a view)

### NkSplit

```cpp
template <typename Container> void NkSplit(NkStringView str, NkStringView delimiter, Container &result)
```

Splits a string by a delimiter into a container

### NkSplit

```cpp
template <typename Container> void NkSplit(NkStringView str, char delimiter, Container &result)
```

Splits a string by a delimiter character into a container

### NkSplitAny

```cpp
template <typename Container> void NkSplitAny(NkStringView str, NkStringView delimiters, Container &result)
```

Splits a string by any of the given delimiters

### NkSplitNoEmpty

```cpp
template <typename Container> void NkSplitNoEmpty(NkStringView str, NkStringView delimiter, Container &result)
```

Splits a string and leaves the empty parts out of the result

### NkSplitEach

```cpp
template <typename Callback> void NkSplitEach(NkStringView str, char delimiter, Callback callback)
```

Splits a string with a callback for immediate processing

### NkSplitN

```cpp
template <typename Container> void NkSplitN(NkStringView str, NkStringView delimiter, usize maxSplit, Container &result)
```

Splits a string and limits the number of parts produced

### NkSplitLines

```cpp
template <typename Container> void NkSplitLines(NkStringView str, Container &result, bool keepLineBreaks = false)
```

Splits a string into lines (handles \n and \r\n)

### NkJoin

```cpp
NkString NkJoin(const NkStringView *strings, usize count, NkStringView separator)
```

Joins an array of string views with a separator

### NkJoin

```cpp
template <usize N> NkString NkJoin(const NkStringView (&strings)[N], NkStringView separator)
```

Joins a static array of string views with a separator

### NkJoin

```cpp
template <typename Container> NkString NkJoin(const Container &strings, NkStringView separator)
```

Joins any container of strings with a separator

### NkJoinTransform

```cpp
template <typename Container, typename Transformer> NkString NkJoinTransform(const Container &items, NkStringView separator, Transformer transformer)
```

Joins a container with a transformation of each element

### NkReplace

```cpp
NkString NkReplace(NkStringView str, NkStringView from, NkStringView to)
```

Replaces the first occurrence of a substring

### NkReplaceAll

```cpp
NkString NkReplaceAll(NkStringView str, NkStringView from, NkStringView to)
```

Replaces all the occurrences of a substring

### NkReplaceInPlace

```cpp
void NkReplaceInPlace(NkString &str, NkStringView from, NkStringView to)
```

Replaces the first occurrence in place

### NkReplaceAllInPlace

```cpp
void NkReplaceAllInPlace(NkString &str, NkStringView from, NkStringView to)
```

Replaces all the occurrences in place

### NkReplaceFirst

```cpp
NkString NkReplaceFirst(NkStringView str, NkStringView from, NkStringView to)
```

Replaces only the first occurrence (alias for NkReplace)

### NkReplaceLast

```cpp
NkString NkReplaceLast(NkStringView str, NkStringView from, NkStringView to)
```

Replaces only the last occurrence

### NkReplaceFirstInPlace

```cpp
void NkReplaceFirstInPlace(NkString &str, NkStringView from, NkStringView to)
```

Replaces the first occurrence in place (alias)

### NkReplaceLastInPlace

```cpp
void NkReplaceLastInPlace(NkString &str, NkStringView from, NkStringView to)
```

Replaces the last occurrence in place

### NkReplaceCallback

```cpp
template <typename Callback> NkString NkReplaceCallback(NkStringView str, NkStringView pattern, Callback callback)
```

Replaces the occurrences through a transformation callback

### NkStartsWith

```cpp
bool NkStartsWith(NkStringView str, NkStringView prefix)
```

Checks whether a string starts with a given prefix

### NkStartsWithIgnoreCase

```cpp
bool NkStartsWithIgnoreCase(NkStringView str, NkStringView prefix)
```

Checks the prefix ignoring the ASCII case

### NkEndsWith

```cpp
bool NkEndsWith(NkStringView str, NkStringView suffix)
```

Checks whether a string ends with a given suffix

### NkEndsWithIgnoreCase

```cpp
bool NkEndsWithIgnoreCase(NkStringView str, NkStringView suffix)
```

Checks the suffix ignoring the ASCII case

### NkContains

```cpp
bool NkContains(NkStringView str, NkStringView substring)
```

Checks whether a string contains a given substring

### NkContainsIgnoreCase

```cpp
bool NkContainsIgnoreCase(NkStringView str, NkStringView substring)
```

Checks the presence of a substring (case-insensitive)

### NkContainsAny

```cpp
bool NkContainsAny(NkStringView str, NkStringView characters)
```

Checks whether str contains at least one of the given characters

### NkContainsNone

```cpp
bool NkContainsNone(NkStringView str, NkStringView characters)
```

Checks whether str contains NONE of the given characters

### NkContainsOnly

```cpp
bool NkContainsOnly(NkStringView str, NkStringView characters)
```

Checks whether str contains ONLY the given characters

### NkFindFirstOf

```cpp
usize NkFindFirstOf(NkStringView str, NkStringView characters, usize start = 0)
```

Finds the first occurrence of a character among a set

### NkFindLastOf

```cpp
usize NkFindLastOf(NkStringView str, NkStringView characters)
```

Finds the last occurrence of a character among a set

### NkFindFirstNotOf

```cpp
usize NkFindFirstNotOf(NkStringView str, NkStringView characters, usize start = 0)
```

Finds the first character that does NOT belong to a set

### NkFindLastNotOf

```cpp
usize NkFindLastNotOf(NkStringView str, NkStringView characters)
```

Finds the last character that does NOT belong to a set

### NkCount

```cpp
usize NkCount(NkStringView str, NkStringView substring)
```

Counts the number of occurrences of a substring

### NkCount

```cpp
usize NkCount(NkStringView str, char character)
```

Counts the number of occurrences of a character

### NkFindIgnoreCase

```cpp
usize NkFindIgnoreCase(NkStringView str, NkStringView substring, usize start = 0)
```

Case-insensitive search of a substring

### NkFindLastIgnoreCase

```cpp
usize NkFindLastIgnoreCase(NkStringView str, NkStringView substring)
```

Case-insensitive backward search of a substring

### NkSubstringBetween

```cpp
NkStringView NkSubstringBetween(NkStringView str, NkStringView startDelim, NkStringView endDelim)
```

Extracts the substring located between two delimiters

### NkSubstringBetweenCopy

```cpp
NkString NkSubstringBetweenCopy(NkStringView str, NkStringView startDelim, NkStringView endDelim)
```

Extracts the substring between delimiters (owning copy)

### NkSubstringBefore

```cpp
NkStringView NkSubstringBefore(NkStringView str, NkStringView delimiter)
```

Extracts everything before a delimiter

### NkSubstringAfter

```cpp
NkStringView NkSubstringAfter(NkStringView str, NkStringView delimiter)
```

Extracts everything after a delimiter

### NkSubstringBeforeLast

```cpp
NkStringView NkSubstringBeforeLast(NkStringView str, NkStringView delimiter)
```

Extracts everything before the LAST delimiter

### NkSubstringAfterLast

```cpp
NkStringView NkSubstringAfterLast(NkStringView str, NkStringView delimiter)
```

Extracts everything after the LAST delimiter

### NkFirstChar

```cpp
char NkFirstChar(NkStringView str)
```

Returns the first character of a string

### NkLastChar

```cpp
char NkLastChar(NkStringView str)
```

Returns the last character of a string

### NkFirstChars

```cpp
NkStringView NkFirstChars(NkStringView str, usize count)
```

Extracts the first N characters (returns a view)

### NkLastChars

```cpp
NkStringView NkLastChars(NkStringView str, usize count)
```

Extracts the last N characters (returns a view)

### NkMid

```cpp
NkStringView NkMid(NkStringView str, usize start, usize count = NkStringView::npos)
```

Extracts a substring from a position (alias for SubStr)

### NkCapitalize

```cpp
NkString NkCapitalize(NkStringView str)
```

Puts the first letter in uppercase, the rest unchanged

### NkCapitalizeInPlace

```cpp
void NkCapitalizeInPlace(NkString &str)
```

Capitalizes the first letter in place

### NkTitleCase

```cpp
NkString NkTitleCase(NkStringView str)
```

Puts the first letter of each word in uppercase

### NkTitleCaseInPlace

```cpp
void NkTitleCaseInPlace(NkString &str)
```

Applies the title case in place

### NkReverse

```cpp
NkString NkReverse(NkStringView str)
```

Reverses the order of the characters

### NkReverseInPlace

```cpp
void NkReverseInPlace(NkString &str)
```

Reverses the string in place

### NkRemoveChars

```cpp
NkString NkRemoveChars(NkStringView str, NkStringView charsToRemove)
```

Removes all the occurrences of the specified characters

### NkRemoveCharsInPlace

```cpp
void NkRemoveCharsInPlace(NkString &str, NkStringView charsToRemove)
```

Removes the specified characters in place

### NkRemoveDuplicates

```cpp
NkString NkRemoveDuplicates(NkStringView str, char duplicateChar)
```

Removes the consecutive occurrences of a character

### NkRemoveDuplicatesInPlace

```cpp
void NkRemoveDuplicatesInPlace(NkString &str, char duplicateChar)
```

Removes the consecutive duplicates in place

### NkRemoveExtraSpaces

```cpp
NkString NkRemoveExtraSpaces(NkStringView str)
```

Replaces the sequences of several spaces by a single space

### NkRemoveExtraSpacesInPlace

```cpp
void NkRemoveExtraSpacesInPlace(NkString &str)
```

Normalizes the spaces in place

### NkInsert

```cpp
NkString NkInsert(NkStringView str, usize position, NkStringView insertStr)
```

Inserts a substring at a given position

### NkInsertInPlace

```cpp
void NkInsertInPlace(NkString &str, usize position, NkStringView insertStr)
```

Inserts a substring in place

### NkErase

```cpp
NkString NkErase(NkStringView str, usize position, usize count)
```

Removes a range of characters

### NkEraseInPlace

```cpp
void NkEraseInPlace(NkString &str, usize position, usize count)
```

Removes a range of characters in place

### NkParseInt

```cpp
bool NkParseInt(NkStringView str, int32 &out)
```

Tries to parse a string as a signed 32-bit integer

### NkParseInt64

```cpp
bool NkParseInt64(NkStringView str, int64 &out)
```

Tries to parse as a signed 64-bit integer

### NkParseUInt

```cpp
bool NkParseUInt(NkStringView str, uint32 &out)
```

Tries to parse as an unsigned 32-bit integer

### NkParseUInt64

```cpp
bool NkParseUInt64(NkStringView str, uint64 &out)
```

Tries to parse as an unsigned 64-bit integer

### NkParseFloat

```cpp
bool NkParseFloat(NkStringView str, float32 &out)
```

Tries to parse as a 32-bit float

### NkParseDouble

```cpp
bool NkParseDouble(NkStringView str, float64 &out)
```

Tries to parse as a 64-bit float

### NkParseBool

```cpp
bool NkParseBool(NkStringView str, bool &out)
```

Tries to parse as a text boolean value

### NkToHex

```cpp
NkString NkToHex(int32 value, bool prefix = false)
```

Converts a signed 32-bit integer to hexadecimal

### NkToHex

```cpp
NkString NkToHex(int64 value, bool prefix = false)
```

Converts a signed 64-bit integer to hexadecimal

### NkToHex

```cpp
NkString NkToHex(uint32 value, bool prefix = false)
```

Converts an unsigned 32-bit integer to hexadecimal

### NkToHex

```cpp
NkString NkToHex(uint64 value, bool prefix = false)
```

Converts an unsigned 64-bit integer to hexadecimal

### NkParseHex

```cpp
bool NkParseHex(NkStringView str, uint32 &out)
```

Tries to parse a hexadecimal string as uint32

### NkParseHex

```cpp
bool NkParseHex(NkStringView str, uint64 &out)
```

Tries to parse a hexadecimal string as uint64

### NkCompareIgnoreCase

```cpp
int NkCompareIgnoreCase(NkStringView lhs, NkStringView rhs)
```

Compares two strings ignoring the ASCII case

### NkEqualsIgnoreCase

```cpp
bool NkEqualsIgnoreCase(NkStringView lhs, NkStringView rhs)
```

Tests the equality of two strings (ASCII case-insensitive)

### NkCompareNatural

```cpp
int NkCompareNatural(NkStringView lhs, NkStringView rhs)
```

Compares two strings with a "natural" sort (numbers compared numerically)

### NkCompareNaturalIgnoreCase

```cpp
int NkCompareNaturalIgnoreCase(NkStringView lhs, NkStringView rhs)
```

Compares with a natural sort, ignoring the case

### NkIsWhitespace

```cpp
bool NkIsWhitespace(char ch)
```

Checks whether a character is an ASCII whitespace

### NkIsDigit

```cpp
bool NkIsDigit(char ch)
```

Checks whether a character is a decimal digit (0-9)

### NkIsAlpha

```cpp
bool NkIsAlpha(char ch)
```

Checks whether a character is an ASCII alphabetic letter

### NkIsAlphaNumeric

```cpp
bool NkIsAlphaNumeric(char ch)
```

Checks whether a character is ASCII alphanumeric

### NkIsLower

```cpp
bool NkIsLower(char ch)
```

Checks whether a character is an ASCII lowercase letter

### NkIsUpper

```cpp
bool NkIsUpper(char ch)
```

Checks whether a character is an ASCII uppercase letter

### NkIsHexDigit

```cpp
bool NkIsHexDigit(char ch)
```

Checks whether a character is a hexadecimal digit

### NkIsPrintable

```cpp
bool NkIsPrintable(char ch)
```

Checks whether a character is ASCII printable

### NkIsAllWhitespace

```cpp
bool NkIsAllWhitespace(NkStringView str)
```

Checks whether a string contains only whitespace

### NkIsAllDigits

```cpp
bool NkIsAllDigits(NkStringView str)
```

Checks whether a string contains only decimal digits

### NkIsAllAlpha

```cpp
bool NkIsAllAlpha(NkStringView str)
```

Checks whether a string contains only ASCII letters

### NkIsAllAlphaNumeric

```cpp
bool NkIsAllAlphaNumeric(NkStringView str)
```

Checks whether a string is ASCII alphanumeric

### NkIsAllHexDigits

```cpp
bool NkIsAllHexDigits(NkStringView str)
```

Checks whether a string contains only hexadecimal digits

### NkIsAllPrintable

```cpp
bool NkIsAllPrintable(NkStringView str)
```

Checks whether a string contains only ASCII printable characters

### NkIsNumeric

```cpp
bool NkIsNumeric(NkStringView str)
```

Checks whether a string represents a valid number (integer or float)

### NkIsInteger

```cpp
bool NkIsInteger(NkStringView str)
```

Checks whether a string represents a valid integer

### NkIsPalindrome

```cpp
bool NkIsPalindrome(NkStringView str, bool ignoreCase = false)
```

Checks whether a string is a palindrome

### NkPadLeft

```cpp
NkString NkPadLeft(NkStringView str, usize totalWidth, char paddingChar = ' ')
```

Pads on the left with a character to reach a target width

### NkPadRight

```cpp
NkString NkPadRight(NkStringView str, usize totalWidth, char paddingChar = ' ')
```

Pads on the right with a character to reach a target width

### NkPadCenter

```cpp
NkString NkPadCenter(NkStringView str, usize totalWidth, char paddingChar = ' ')
```

Centers the string with symmetric padding

### NkRepeat

```cpp
NkString NkRepeat(NkStringView str, usize count)
```

Repeats a substring N times

### NkRepeat

```cpp
NkString NkRepeat(char ch, usize count)
```

Repeats a single character N times

### NkEscape

```cpp
NkString NkEscape(NkStringView str, NkStringView charsToEscape, char escapeChar = '\\')
```

Escapes the special characters with an escape character

### NkUnescape

```cpp
NkString NkUnescape(NkStringView str, char escapeChar = '\\')
```

Unescapes a string that was escaped before

### NkCEscape

```cpp
NkString NkCEscape(NkStringView str)
```

Escapes a string for use in C/C++ code

### NkCUnescape

```cpp
NkString NkCUnescape(NkStringView str)
```

Unescapes a C-style string

### NkHTMLEscape

```cpp
NkString NkHTMLEscape(NkStringView str)
```

Escapes a string for safe insertion in HTML

### NkHTMLUnescape

```cpp
NkString NkHTMLUnescape(NkStringView str)
```

Unescapes the HTML entities

### NkURLEncode

```cpp
NkString NkURLEncode(NkStringView str)
```

Encodes a string for inclusion in a URL (percent-encoding)

### NkURLDecode

```cpp
NkString NkURLDecode(NkStringView str)
```

Decodes a URL-encoded string (percent-decoding)

### NkHashFNV1a

```cpp
uint64 NkHashFNV1a(NkStringView str)
```

Computes a 64-bit FNV-1a hash of a string

### NkHashFNV1aIgnoreCase

```cpp
uint64 NkHashFNV1aIgnoreCase(NkStringView str)
```

Computes a case-insensitive FNV-1a hash

### NkHashDJB2

```cpp
uint64 NkHashDJB2(NkStringView str)
```

Computes a 64-bit DJB2 hash of a string

### NkHashSDBM

```cpp
uint64 NkHashSDBM(NkStringView str)
```

Computes a 64-bit SDBM hash of a string

### NkToAscii

```cpp
NkString NkToAscii(NkStringView str, char replacement = '?')
```

Converts UTF-8 to ASCII and replaces the non-ASCII characters

### NkIsValidAscii

```cpp
bool NkIsValidAscii(NkStringView str)
```

Checks whether a string contains only valid ASCII characters

### NkGetFileName

```cpp
NkStringView NkGetFileName(NkStringView path)
```

Extracts the file name from a path

### NkGetFileNameWithoutExtension

```cpp
NkStringView NkGetFileNameWithoutExtension(NkStringView path)
```

Extracts the file name without its extension

### NkGetDirectory

```cpp
NkStringView NkGetDirectory(NkStringView path)
```

Extracts the parent directory from a path

### NkGetExtension

```cpp
NkStringView NkGetExtension(NkStringView path)
```

Extracts the file extension (with the dot)

### NkChangeExtension

```cpp
NkString NkChangeExtension(NkStringView path, NkStringView newExtension)
```

Replaces the extension of a path with a new one

### NkCombinePaths

```cpp
NkString NkCombinePaths(NkStringView path1, NkStringView path2)
```

Combines two path components with the proper separator

### NkNormalizePath

```cpp
NkString NkNormalizePath(NkStringView path, char separator = '/')
```

Normalizes the path separators to a target character

### NkIsAbsolutePath

```cpp
bool NkIsAbsolutePath(NkStringView path)
```

Checks whether a path is absolute

### NkReplaceTemplates

```cpp
template <typename Map> NkString NkReplaceTemplates(NkStringView str, const Map &replacements)
```

Replaces the {{key}} placeholders with values from a map

### NkRemoveComments

```cpp
NkString NkRemoveComments(NkStringView str, NkStringView commentMarkers = "//#"); /** * @brief Normalise les fins de ligne vers un format cible * * @param str Vue de chaÃ®ne source avec fins de ligne potentiellement mixtes * @param newline SÃ©quence de fin de ligne cible (dÃ©faut: "\n") * @return Nouvelle instance NkString avec fins de ligne uniformisÃ©es * * @note ReconnaÃ®t et convertit : \r\n (Windows), \n (Unix), \r (Mac classique). * Utile pour : portabilitÃ© entre plateformes, gÃ©nÃ©ration de fichiers cohÃ©rents. */ NkString NkNormalizeLineEndings(NkStringView str, NkStringView newline = "\n"); /** * @brief Compte le nombre de lignes dans une chaÃ®ne * * @param str Vue de chaÃ®ne Ã analyser * @return Nombre de lignes (dÃ©fini par le nombre de sauts de ligne + 1 si non vide) * * @note Une chaÃ®ne vide contient 0 ligne. * "a\nb\nc" -> 3 lignes, "a" -> 1 ligne, "" -> 0 ligne. */ usize NkCountLines(NkStringView str); /** * @brief Extrait une ligne spÃ©cifique par numÃ©ro (0-indexÃ©) * * @param str Vue de chaÃ®ne multi-lignes Ã parcourir * @param lineNumber Index de la ligne Ã extraire (0 = premiÃ¨re ligne) * @return Vue sur la ligne demandÃ©e, ou vue vide si lineNumber hors limites * * @note Les sauts de ligne ne sont pas inclus dans le rÃ©sultat. * Parcours sÃ©quentiel : complexitÃ© O(n) pour accÃ©der Ã la ligne N. */ NkStringView NkGetLine(NkStringView str, usize lineNumber); // ===================================================================== // SECTION : MANIPULATIONS DIVERSES DE CHAÃNES // ===================================================================== /** * @brief Remplit une chaÃ®ne mutable avec un caractÃ¨re rÃ©pÃ©tÃ© * * @param str RÃ©fÃ©rence vers la chaÃ®ne Ã remplir * @param ch CaractÃ¨re Ã rÃ©pÃ©ter * @param count Nombre de rÃ©pÃ©titions * * @note Redimensionne str Ã count caractÃ¨res puis remplit avec ch. * Ãquivalent Ã : str.Resize(count); std::fill(str.begin(), str.end(), ch); */ void NkFill(NkString &str, char ch, usize count); /** * @brief CrÃ©e une nouvelle chaÃ®ne remplie d'un caractÃ¨re rÃ©pÃ©tÃ© * * @param ch CaractÃ¨re Ã rÃ©pÃ©ter * @param count Nombre de rÃ©pÃ©titions * @return Nouvelle instance NkString contenant ch rÃ©pÃ©tÃ© count fois * * @note Alias pratique pour NkRepeat(ch, count) : mÃªme fonctionnalitÃ©. */ NkString NkFillCopy(char ch, usize count); /** * @brief Nettoie une chaÃ®ne : trim + suppression espaces multiples * * @param str Vue de chaÃ®ne source * @return Nouvelle instance NkString nettoyÃ©e * * @note Combine : NkTrim() + NkRemoveExtraSpaces() * Ex: " a b " -> "a b" */ NkString NkClean(NkStringView str); /** * @brief Nettoie une chaÃ®ne in-place * * @param str RÃ©fÃ©rence vers la chaÃ®ne Ã nettoyer * * @note Applique TrimInPlace + RemoveExtraSpacesInPlace sÃ©quentiellement. */ void NkCleanInPlace(NkString &str); /** * @brief Remplit une chaÃ®ne avec un caractÃ¨re pour atteindre une longueur cible * * @param str Vue de chaÃ®ne source * @param fillChar CaractÃ¨re de remplissage * @param totalLength Longueur finale souhaitÃ©e * @param left true pour padding Ã gauche, false pour padding Ã droite * @return Nouvelle instance NkString avec remplissage appliquÃ© * * @note Alias sÃ©mantique pour NkPadLeft/NkPadRight selon le paramÃ¨tre left. */ NkString NkFillMissing(NkStringView str, char fillChar, usize totalLength, bool left = true); // =====================================================================
```

Removes the comments from a source string

### NkNormalizeLineEndings

```cpp
NkString NkNormalizeLineEndings(NkStringView str, NkStringView newline = "\n")
```

Normalizes the line endings to a target format

### NkCountLines

```cpp
usize NkCountLines(NkStringView str)
```

Counts the number of lines in a string

### NkGetLine

```cpp
NkStringView NkGetLine(NkStringView str, usize lineNumber)
```

Extracts a specific line by number (0-indexed)

### NkFill

```cpp
void NkFill(NkString &str, char ch, usize count)
```

Fills a mutable string with a repeated character

### NkFillCopy

```cpp
NkString NkFillCopy(char ch, usize count)
```

Creates a new string filled with a repeated character

### NkClean

```cpp
NkString NkClean(NkStringView str)
```

Cleans a string: trim + removal of multiple spaces

### NkCleanInPlace

```cpp
void NkCleanInPlace(NkString &str)
```

Cleans a string in place

### NkFillMissing

```cpp
NkString NkFillMissing(NkStringView str, char fillChar, usize totalLength, bool left = true)
```

Pads a string with a character to reach a target length

### NkReplaceChar

```cpp
NkString NkReplaceChar(NkStringView str, char from, char to)
```

Replaces all the occurrences of a character by another one

### NkReplaceCharInPlace

```cpp
void NkReplaceCharInPlace(NkString &str, char from, char to)
```

Replaces a character by another one in place

### NkReplaceAllChars

```cpp
NkString NkReplaceAllChars(NkStringView str, char from, char to)
```

Alias for NkReplaceChar (alternative name)

### NkReplaceAllCharsInPlace

```cpp
void NkReplaceAllCharsInPlace(NkString &str, char from, char to)
```

Alias for NkReplaceCharInPlace (alternative name)

### NkRemoveAt

```cpp
NkString NkRemoveAt(NkStringView str, usize position)
```

Removes the character at a given position

### NkRemoveAtInPlace

```cpp
void NkRemoveAtInPlace(NkString &str, usize position)
```

Removes the character at a position in place

### NkInsertChar

```cpp
NkString NkInsertChar(NkStringView str, usize position, char ch)
```

Inserts a single character at a given position

### NkInsertCharInPlace

```cpp
void NkInsertCharInPlace(NkString &str, usize position, char ch)
```

Inserts a single character in place

### NkMatchesPattern

```cpp
bool NkMatchesPattern(NkStringView str, NkStringView pattern)
```

Checks whether a string matches a pattern with wildcards

### NkIsEmail

```cpp
bool NkIsEmail(NkStringView str)
```

Checks whether a string has a valid email format (basic)

### NkIsURL

```cpp
bool NkIsURL(NkStringView str)
```

Checks whether a string has a valid URL format (basic)

### NkIsIdentifier

```cpp
bool NkIsIdentifier(NkStringView str)
```

Checks whether a string is a valid identifier (C/C++ style)

### NkRandomString

```cpp
NkString NkRandomString( usize length, NkStringView charset = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")
```

Generates a random string of a given length

### NkGenerateUUID

```cpp
NkString NkGenerateUUID()
```

Generates a version 4 (random) UUID in the standard format

### NkObfuscate

```cpp
NkString NkObfuscate(NkStringView str, uint32 seed = 0)
```

Applies a simple reversible obfuscation to a string

### NkDeobfuscate

```cpp
NkString NkDeobfuscate(NkStringView str, uint32 seed = 0)
```

Deobfuscates a string that was obfuscated before

### NkLevenshteinDistance

```cpp
usize NkLevenshteinDistance(NkStringView str1, NkStringView str2)
```

Computes the Levenshtein distance between two strings

### NkSimilarity

```cpp
float64 NkSimilarity(NkStringView str1, NkStringView str2)
```

Computes a normalized similarity score [0.0 - 1.0] between two strings

### NkMakeView

```cpp
NkStringView NkMakeView(const char *data, usize length)
```

Creates a string view from raw data + a length

### NkMakeView

```cpp
NkStringView NkMakeView(const char *cstr)
```

Creates a string view from a null-terminated C-string

### NkSafeCopy

```cpp
usize NkSafeCopy(char *dest, usize destSize, NkStringView src)
```

Copies a string view into a buffer with bounds checking

### NkSafeConcat

```cpp
usize NkSafeConcat(char *dest, usize destSize, NkStringView src)
```

Appends a string view to an existing buffer with bounds checking

