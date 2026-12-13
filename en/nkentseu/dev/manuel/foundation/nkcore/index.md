# NKCore: the basic types and tools

Types whose size never changes, limits, an optional value, a variant, bit operations, atomic variables, assertions and a few macros. Everything you need before you write code that runs everywhere.


## What it is for

NKCore is the basic toolbox of Nkentseu. Almost every other module uses it. It depends only on NKPlatform and does not use the C++ standard library.

You find six families of tools in it.

- **Types of fixed size.** [[nk_int32]], [[nk_uint8]], [[nk_float64]]... A `nk_int32` is 4 bytes everywhere. A C++ `int` can change size from one system to another.
- **The limits of a type.** [[NkNumericLimits]] gives the smallest and the largest number of a type.
- **Special values.** [[NkOptional]] is a value that can be missing. [[NkVariant]] is a value that has one type among several.
- **Bits.** [[NkBits]] counts, rotates and searches bits. Macros such as [[NK_SET_BIT]] and [[NK_TEST_BIT]] raise and test a flag.
- **Several threads.** [[NkAtomic]] is a value that several threads change without conflict. [[NkSpinLock]] protects a small piece of code.
- **Safety checks.** Assertions ([[NKENTSEU_ASSERT]], [[NKENTSEU_VERIFY]]) stop the program when a condition that had to be true is false.

## When to use it

- You want a number to have the same size on Windows, Linux, Android and macOS: use a `nk_*` type.
- You write a function that may find nothing: return an `NkOptional<T>`, not a special code such as `-1`.
- You write a file or network format: the `nk_*` types fix the size of each field.
- You share a counter between two threads: use `NkAtomic`, not an ordinary variable.

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKCore"])
```

In a C++ file:

```cpp fragment
#include "NKCore/NKCore.h"    // types, limits, traits, bits, assertions, macros
#include "NKCore/NkOptional.h" // NkOptional: include it separately
#include "NKCore/NkAtomic.h"   // NkAtomic and NkSpinLock: include them separately
```

> [!attention] NKCore.h does not contain everything
> `NKCore/NKCore.h` includes the types, [[NkNumericLimits]], the traits, [[NkVariant]], [[NkBits]], the assertions, the macros and the version. It does not include `NkOptional.h`, `NkAtomic.h`, `NkEnumeration.h` or the files of the `Text/` folder: include them yourself.

## Types of fixed size

The `nk_*` types have a name that tells their size: `nk_int8`, `nk_int16`, `nk_int32`, `nk_int64` (with a sign), `nk_uint8`, `nk_uint16`, `nk_uint32`, `nk_uint64` (without a sign), `nk_float32`, `nk_float64`. `nk_size` has the size of a pointer. `nk_bool` is a boolean, `nk_char` a character.

They also exist without the prefix (`int32`, `uint8`, `float32`...) and in a short form (`i32`, `u8`...). In this documentation, we write the `nk_*` form.

```cpp
// Un type nk_* a la même taille sur tous les systèmes.
NkPrintln("nk_int8 : {} octet, nk_int32 : {} octets, nk_int64 : {} octets",
          sizeof(nk_int8), sizeof(nk_int32), sizeof(nk_int64));
NkPrintln("nk_float32 : {} octets, nk_float64 : {} octets", sizeof(nk_float32), sizeof(nk_float64));
// nk_size a la taille d'un pointeur : 8 octets sur une machine 64 bits.
NkPrintln("nk_size est aussi large qu'un pointeur : {}", sizeof(nk_size) == sizeof(void *) ? "oui" : "non");
```


[[NkNumericLimits]] gives the bounds of a type:

```cpp
// NkNumericLimits donne les bornes d'un type, sans rien inclure d'autre.
NkPrintln("nk_int32 va de {} à {}", NkNumericLimits<nk_int32>::min(), NkNumericLimits<nk_int32>::max());
NkPrintln("nk_uint8 va de {} à {}", NkNumericLimits<nk_uint8>::min(), NkNumericLimits<nk_uint8>::max());
NkPrintln("nk_int32 a un signe : {}", NkNumericLimits<nk_int32>::is_signed ? "oui" : "non");
```


A suffix gives the type of a number written in the code: `200_u8`, `5000000000_i64`, `1.5_f32`. The suffixes are in the `nkentseu` namespace: a `using namespace nkentseu;` makes them available.

```cpp
// Un suffixe donne à un nombre écrit en dur le type voulu, sans conversion à écrire.
const nk_uint8 octet = 200_u8;
const nk_int64 grand = 5000000000_i64;
const nk_float32 reel = 1.5_f32;
NkPrintln("octet = {}, grand = {}, reel = {}", octet, grand, reel);
```


The complete program:

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKCore) : les types de taille fixe, leurs limites et les suffixes de littéraux.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à types_et_limites.attendu.

#include "NKCore/NkTypes.h"
#include "NKCore/NkLimits.h"
#include "NKCore/NkTypeUtils.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// Un type nk_* a la même taille sur tous les systèmes.
	NkPrintln("nk_int8 : {} octet, nk_int32 : {} octets, nk_int64 : {} octets",
	          sizeof(nk_int8), sizeof(nk_int32), sizeof(nk_int64));
	NkPrintln("nk_float32 : {} octets, nk_float64 : {} octets", sizeof(nk_float32), sizeof(nk_float64));
	// nk_size a la taille d'un pointeur : 8 octets sur une machine 64 bits.
	NkPrintln("nk_size est aussi large qu'un pointeur : {}", sizeof(nk_size) == sizeof(void *) ? "oui" : "non");

	// NkNumericLimits donne les bornes d'un type, sans rien inclure d'autre.
	NkPrintln("nk_int32 va de {} à {}", NkNumericLimits<nk_int32>::min(), NkNumericLimits<nk_int32>::max());
	NkPrintln("nk_uint8 va de {} à {}", NkNumericLimits<nk_uint8>::min(), NkNumericLimits<nk_uint8>::max());
	NkPrintln("nk_int32 a un signe : {}", NkNumericLimits<nk_int32>::is_signed ? "oui" : "non");

	// Un suffixe donne à un nombre écrit en dur le type voulu, sans conversion à écrire.
	const nk_uint8 octet = 200_u8;
	const nk_int64 grand = 5000000000_i64;
	const nk_float32 reel = 1.5_f32;
	NkPrintln("octet = {}, grand = {}, reel = {}", octet, grand, reel);

	return 0;
}
```

Sortie :

```text
nk_int8 : 1 octet, nk_int32 : 4 octets, nk_int64 : 8 octets
nk_float32 : 4 octets, nk_float64 : 8 octets
nk_size est aussi large qu'un pointeur : oui
nk_int32 va de -2147483648 à 2147483647
nk_uint8 va de 0 à 255
nk_int32 a un signe : oui
octet = 200, grand = 5000000000, reel = 1.5
```


## A value that can be missing: NkOptional

A search can find nothing. Returning `-1` forces you to remember what `-1` means. [[NkOptional]] says it clearly: it holds a value, or nothing.

- An [[NkOptional]] with no argument, or equal to `NkNullOpt`, is empty.
- `HasValue()` and `Empty()` answer the question "is there a value?".
- `*box` or `Value()` read the value.
- `ValueOr(fallback)` returns the value, or `fallback` if the box is empty.
- `GetIf()` returns a pointer to the value, or `nullptr`.
- `Reset()` empties the box, `Emplace(...)` builds the value in place.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKCore) : NkOptional, une valeur qui peut être absente.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à optionnel.attendu.

#include "NKCore/NkOptional.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Une fonction qui peut ne rien trouver rend un NkOptional au lieu d'un code spécial comme -1.
static NkOptional<nk_int32> ChercherPosition(const nk_int32 *valeurs, nk_int32 nombre, nk_int32 cherchee) {
	for (nk_int32 i = 0; i < nombre; ++i) {
		if (valeurs[i] == cherchee) {
			return i;
		}
	}
	return NkNullOpt;
}

int main() {
	const nk_int32 valeurs[] = {10, 20, 30};

	NkOptional<nk_int32> trouve = ChercherPosition(valeurs, 3, 20);
	if (trouve.HasValue()) {
		NkPrintln("20 est à la position {}", *trouve);
	}

	NkOptional<nk_int32> absent = ChercherPosition(valeurs, 3, 99);
	NkPrintln("99 trouvé : {}", absent.HasValue() ? "oui" : "non");
	// ValueOr donne une valeur de secours : aucun test à écrire.
	NkPrintln("position de 99, ou -1 : {}", absent.ValueOr(-1));

	NkOptional<nk_int32> boite;
	NkPrintln("au départ, vide : {}", boite.Empty() ? "oui" : "non");
	boite = 7;
	NkPrintln("après = 7, contient {}", *boite);
	boite.Reset();
	NkPrintln("après Reset, vide : {}", boite.Empty() ? "oui" : "non");

	return 0;
}
```

Sortie :

```text
20 est à la position 1
99 trouvé : non
position de 99, ou -1 : -1
au départ, vide : oui
après = 7, contient 7
après Reset, vide : oui
```


> [!attention] Reading an empty box
> `*box` and `Value()` check nothing. On an empty box, the behavior is undefined. Test `HasValue()` first, or use `ValueOr()`.

## One type among several: NkVariant

`NkVariant<nk_int32, nk_float32, bool>` holds an integer, or a real number, or a boolean. Never two at once. It is useful for a setting whose type depends on its name.

- `Index()` gives the number of the held type (0 for the first of the list).
- `HoldsAlternative<T>()` asks whether the held type is `T`.
- `GetIf<T>()` returns a pointer to the value, or `nullptr` if the type is another one: this is the safe way to read.
- `Visit(visitor)` calls the right function for the held type.
- `Emplace<T>(...)` and `Reset()` replace or empty the content.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKCore) : NkVariant, une valeur qui est d'UN type parmi plusieurs.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à variant.attendu.

#include "NKCore/NkVariant.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Un visiteur est un objet avec un operator() par type possible : le bon est appelé selon le contenu.
struct Afficheur {
	void operator()(nk_int32 v) const { NkPrintln("un entier : {}", v); }
	void operator()(nk_float32 v) const { NkPrintln("un réel : {}", v); }
	void operator()(bool v) const { NkPrintln("un booléen : {}", v ? "vrai" : "faux"); }
};

int main() {
	// Ce NkVariant contient soit un entier, soit un réel, soit un booléen, jamais deux à la fois.
	NkVariant<nk_int32, nk_float32, bool> v(42);
	NkPrintln("numéro du type contenu : {}", v.Index());
	NkPrintln("contient un entier : {}", v.HoldsAlternative<nk_int32>() ? "oui" : "non");
	NkPrintln("contient un réel : {}", v.HoldsAlternative<nk_float32>() ? "oui" : "non");

	// GetIf rend un pointeur vers la valeur si le type est le bon, sinon nullptr : c'est la lecture sûre.
	if (const nk_int32 *entier = v.GetIf<nk_int32>()) {
		NkPrintln("valeur lue : {}", *entier);
	}
	const nk_float32 *reel = v.GetIf<nk_float32>();
	NkPrintln("lecture comme réel : {}", reel == nullptr ? "nullptr (ce n'est pas un réel)" : "ok");

	v.Visit(Afficheur{});
	v = 2.5f;
	v.Visit(Afficheur{});
	v = true;
	v.Visit(Afficheur{});

	return 0;
}
```

Sortie :

```text
numéro du type contenu : 0
contient un entier : oui
contient un réel : non
valeur lue : 42
lecture comme réel : nullptr (ce n'est pas un réel)
un entier : 42
un réel : 2.5
un booléen : vrai
```


> [!attention] Get is not GetIf
> `Get<T>()` does not check the type: if the variant holds something else, the behavior is undefined. `GetChecked<T>()` checks in Debug only. For a read that is safe in every case, use `GetIf<T>()` or `Visit`.

## Bits: NkBits and the mask macros

[[NkBits]] is a class of static functions: `NkBits::CountBits(x)` counts the bits set to 1, `CountTrailingZeros`, `CountLeadingZeros`, `FindFirstSet`, `FindLastSet`, `RotateLeft`, `RotateRight`, `ByteSwap32`, `IsPowerOfTwo`, `NextPowerOfTwo`, `Log2`, `ExtractBits`, `InsertBits`, `ReverseBits`.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKCore) : NkBits, les opérations sur les bits, et les macros de masque.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à bits.attendu.

#include "NKCore/NkBits.h"
#include "NKCore/NkTypeUtils.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	const nk_uint32 valeur = 0xAAu; // en binaire : 1010 1010
	NkPrintln("bits à 1 dans 0xAA : {}", NkBits::CountBits(valeur));
	NkPrintln("zéros de fin de 0x100 : {}", NkBits::CountTrailingZeros(static_cast<nk_uint32>(0x100u)));
	NkPrintln("0xAA est une puissance de deux : {}", NkBits::IsPowerOfTwo(valeur) ? "oui" : "non");
	NkPrintln("64 est une puissance de deux : {}", NkBits::IsPowerOfTwo(static_cast<nk_uint32>(64u)) ? "oui" : "non");

	// NextPowerOfTwo arrondit vers le haut : pratique pour dimensionner un tampon.
	NkPrintln("plus petite puissance de deux >= 1000 : {}", NkBits::NextPowerOfTwo(static_cast<nk_uint32>(1000u)));
	NkPrintln("plus petite puissance de deux >= 3 : {}", NkBits::NextPowerOfTwo(static_cast<nk_uint32>(3u)));

	// Une rotation fait tourner les bits ; ceux qui sortent d'un côté rentrent de l'autre.
	const nk_uint32 x = 0x12345678u;
	const nk_uint32 tourne = NkBits::RotateLeft(x, 8);
	NkPrintln("0x{:08X} tourné de 8 bits à gauche : 0x{:08X}", x, tourne);
	NkPrintln("et remis dans l'autre sens : 0x{:08X}", NkBits::RotateRight(tourne, 8));

	// Les macros NK_BIT, NK_SET_BIT, NK_CLEAR_BIT, NK_TEST_BIT et NK_TOGGLE_BIT travaillent sur un entier.
	nk_uint32 drapeaux = 0;
	NK_SET_BIT(drapeaux, 0);
	NK_SET_BIT(drapeaux, 3);
	NkPrintln("après SET_BIT 0 et 3 : {}", drapeaux);
	NkPrintln("le bit 3 est levé : {}", NK_TEST_BIT(drapeaux, 3) ? "oui" : "non");
	NK_CLEAR_BIT(drapeaux, 3);
	NkPrintln("après CLEAR_BIT 3 : {}", drapeaux);
	NK_TOGGLE_BIT(drapeaux, 1);
	NkPrintln("après TOGGLE_BIT 1 : {}", drapeaux);

	return 0;
}
```

Sortie :

```text
bits à 1 dans 0xAA : 4
zéros de fin de 0x100 : 8
0xAA est une puissance de deux : non
64 est une puissance de deux : oui
plus petite puissance de deux >= 1000 : 1024
plus petite puissance de deux >= 3 : 4
0x12345678 tourné de 8 bits à gauche : 0x34567812
et remis dans l'autre sens : 0x12345678
après SET_BIT 0 et 3 : 9
le bit 3 est levé : oui
après CLEAR_BIT 3 : 1
après TOGGLE_BIT 1 : 3
```


## Atomic variables: NkAtomic and NkSpinLock

If two threads do `counter++` at the same time on an ordinary variable, one addition can be lost. [[NkAtomic]] solves this problem: each operation is indivisible. Shortcuts exist: `NkAtomicInt32`, `NkAtomicUInt32`, `NkAtomicInt64`, `NkAtomicBool`, `NkAtomicSize`...

The main methods: `Load()`, `Store(v)`, `Exchange(v)`, `FetchAdd(v)`, `FetchSub(v)`, `CompareExchangeStrong(expected, wanted)`. The last optional argument is the memory order ([[NkMemoryOrder]]); without it, you get the safest one: `NK_SEQCST`.

[[NkSpinLock]] is a lock that waits in a loop. It suits a very short piece of code. [[NkScopedSpinLock]] takes it when it is created and gives it back when it is destroyed: even if you leave the block with a `return`, the lock is given back.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKCore) : NkAtomic et NkSpinLock.
// Un seul fil d'exécution ici, pour que la sortie soit toujours la même : ce qui est montré est l'API.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à atomiques.attendu.

#include "NKCore/NkAtomic.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// Un NkAtomic est une valeur que plusieurs fils peuvent lire et changer sans se marcher dessus.
	NkAtomicInt32 compteur(0);
	compteur.Store(10);
	const nk_int32 avant = compteur.FetchAdd(5); // rend la valeur d'AVANT l'ajout
	NkPrintln("avant : {}, maintenant : {}", avant, compteur.Load());
	++compteur;
	NkPrintln("après ++ : {}", compteur.Load());

	// CompareExchangeStrong change la valeur seulement si elle est celle qu'on attend.
	nk_int32 attendu = 16;
	const nk_bool reussi = compteur.CompareExchangeStrong(attendu, 100);
	NkPrintln("16 devient 100 : {}, valeur : {}", reussi ? "oui" : "non", compteur.Load());
	attendu = 16; // la valeur est maintenant 100, pas 16 : l'échange échoue
	const nk_bool rate = compteur.CompareExchangeStrong(attendu, 200);
	NkPrintln("16 devient 200 : {}, la valeur lue est {}", rate ? "oui" : "non", attendu);

	// Un NkSpinLock protège un petit morceau de code. NkScopedSpinLock le prend à sa création et le rend à sa fin.
	NkSpinLock verrou;
	nk_int32 partage = 0;
	{
		NkScopedSpinLock garde(verrou);
		partage += 1;
		// Pendant que la garde existe, TryLock échoue : le verrou est pris.
		NkPrintln("TryLock pendant la garde : {}", verrou.TryLock() ? "pris" : "refusé");
	}
	NkPrintln("TryLock après la garde : {}", verrou.TryLock() ? "pris" : "refusé");
	verrou.Unlock();
	NkPrintln("partage = {}", partage);

	return 0;
}
```

Sortie :

```text
avant : 10, maintenant : 15
après ++ : 16
16 devient 100 : oui, valeur : 100
16 devient 200 : non, la valeur lue est 100
TryLock pendant la garde : refusé
TryLock après la garde : pris
partage = 1
```


> [!attention] A lock that waits in a loop
> An `NkSpinLock` keeps the processor busy while it waits. Keep the protected section very short, with no file reading and no waiting. For long work, use a lock from the NKThreading module.

## Useful macros

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKCore) : les petites macros de NkMacros.h et NkTypeUtils.h, et leur piège.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à macros_utiles.attendu.

#include "NKCore/NkMacros.h"
#include "NKCore/NkTypeUtils.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	NkPrintln("NK_MIN(3, 8) = {}", NK_MIN(3, 8));
	NkPrintln("NK_MAX(3, 8) = {}", NK_MAX(3, 8));
	NkPrintln("NK_CLAMP(15, 0, 10) = {}", NK_CLAMP(15, 0, 10));
	NkPrintln("NK_CLAMP(-4, 0, 10) = {}", NK_CLAMP(-4, 0, 10));
	NkPrintln("NK_ABS(-7) = {}", NK_ABS(-7));

	// Une macro recopie ses arguments : un argument qui a un effet (comme ++) est évalué DEUX fois.
	nk_int32 i = 5;
	const nk_int32 r = NK_MAX(i++, 0);
	NkPrintln("NK_MAX(i++, 0) rend {} et i vaut {}", r, i);

	const nk_int32 notes[] = {12, 15, 9, 18};
	NkPrintln("le tableau a {} éléments", NK_ARRAY_SIZE(notes));
	NkPrintln("NK_ALIGN_UP(13, 8) = {}", NK_ALIGN_UP(13, 8));
	NkPrintln("NK_ALIGN_UP(16, 8) = {}", NK_ALIGN_UP(16, 8));
	NkPrintln("NK_BIT(5) = {}", NK_BIT(5));

	nk_int32 a = 1;
	nk_int32 b = 2;
	NK_SWAP(a, b, nk_int32);
	NkPrintln("après NK_SWAP : a = {}, b = {}", a, b);

	return 0;
}
```

Sortie :

```text
NK_MIN(3, 8) = 3
NK_MAX(3, 8) = 8
NK_CLAMP(15, 0, 10) = 10
NK_CLAMP(-4, 0, 10) = 0
NK_ABS(-7) = 7
NK_MAX(i++, 0) rend 6 et i vaut 7
le tableau a 4 éléments
NK_ALIGN_UP(13, 8) = 16
NK_ALIGN_UP(16, 8) = 16
NK_BIT(5) = 32
après NK_SWAP : a = 2, b = 1
```


> [!attention] A macro evaluates its arguments twice
> `NK_MAX(i++, 0)` writes `i++` twice: `i` grows by two, and the result is wrong. Give these macros simple values, never a function call or a `++`.

## Writing text into a buffer

[[NkSnprintf]] writes formatted text into a character array of fixed size, like the C function `snprintf`, but without the C library. It never writes more than the given size, and it returns the length the whole text would have had.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKCore) : NkSnprintf, écrire du texte formaté dans un tampon à toi.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à texte_formate.attendu.

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// NkSnprintf écrit dans un tampon de taille fixe, et ne déborde jamais de cette taille.
	char tampon[32];
	const int n = NkSnprintf(tampon, sizeof(tampon), "niveau %d, vie %5.1f%%", 3, 87.5);
	NkPrintln("écrit : {} (longueur {})", tampon, n);

	// Si le tampon est trop petit, le texte est coupé, terminé par un zéro,
	// et la valeur rendue dit la longueur qu'il AURAIT fallu.
	char petit[8];
	const int voulu = NkSnprintf(petit, sizeof(petit), "%s", "bonjour tout le monde");
	NkPrintln("gardé : {}, longueur voulue : {}", petit, voulu);

	return 0;
}
```

Sortie :

```text
écrit : niveau 3, vie  87.5% (longueur 20)
gardé : bonjour, longueur voulue : 21
```


To print on the screen, `NkPrintln` (NKContainers module) is simpler.

## Assertions

An assertion says: "at this place, this condition is true". If it is false, the program stops with a message that names the file and the line.

```cpp fragment
NKENTSEU_ASSERT(index < size);                          // stops if false, in Debug only
NKENTSEU_ASSERT_MSG(index < size, "index out of range"); // with a message
NKENTSEU_VERIFY(Open(file));                            // the expression is ALWAYS evaluated
NKENTSEU_STATIC_ASSERT(u32_size, sizeof(nk_uint32) == 4, "nk_uint32 must be 4 bytes");
```

- [[NKENTSEU_ASSERT]] and [[NKENTSEU_ASSERT_MSG]] do something only in Debug (when `NKENTSEU_ENABLE_ASSERTS` is defined). In Release, they disappear: the expression is not evaluated.
- [[NKENTSEU_VERIFY]] always evaluates its expression. Only the check disappears in Release. Use it when the expression has an effect (opening a file, for example).
- [[NKENTSEU_STATIC_ASSERT]] checks at compile time: the program does not build if the condition is false.
- [[NkAssertHandler]] lets you choose what happens when an assertion fails. `NkAssertHandler::SetCallback(f)` registers your function. It receives an [[NkAssertionInfo]] (expression, message, file, line, function) and returns an [[NkAssertAction]]: `NK_CONTINUE`, `NK_BREAK`, `NK_ABORT` or `NK_IGNORE`.

> [!attention] No side effect inside NKENTSEU_ASSERT
> `NKENTSEU_ASSERT(Open(file))` opens nothing in Release. If the expression must always run, use `NKENTSEU_VERIFY`.

## The version

[[NKENTSEU_VERSION_CORE_STRING]] is the version of NKCore as text. `NKENTSEU_VERSION_AT_LEAST(major, minor, patch)` is true if the version is at least the given one: useful to keep code that exists only in a recent version.

## Going further

- The tutorial [Your first program with NKCore](@/apprendre/nkcore-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKCore examples](@/guides/exemples-nkcore).
- The [NKCore reference](@/reference/foundation/nkcore) lists every type, function and macro, with its signature.
