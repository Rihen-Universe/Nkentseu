# Your first program with NKCore

In five steps, you choose types of fixed size, read their limits, return a value that can be missing, store one type among several, then work with bits.


All the code in this tutorial is real: these are programs from `Docs/exemples/`, built and run every time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKPlatform tutorial](@/apprendre/nkplatform-premiers-pas). It adds NKCore to the list:

```jenga
with project("MyFirstProgram"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKCore", "NKPlatform", "NKContainers", "NKMemory"])
```

## Step 1: types whose size is known

Choose a `nk_*` type when the size matters: a file field, a network message, an array read by another machine.

```cpp
// Un type nk_* a la même taille sur tous les systèmes.
NkPrintln("nk_int8 : {} octet, nk_int32 : {} octets, nk_int64 : {} octets",
          sizeof(nk_int8), sizeof(nk_int32), sizeof(nk_int64));
NkPrintln("nk_float32 : {} octets, nk_float64 : {} octets", sizeof(nk_float32), sizeof(nk_float64));
// nk_size a la taille d'un pointeur : 8 octets sur une machine 64 bits.
NkPrintln("nk_size est aussi large qu'un pointeur : {}", sizeof(nk_size) == sizeof(void *) ? "oui" : "non");
```


`nk_size` has the size of a pointer: it is the type of sizes and indexes.

## Step 2: know the limits of a type

Before you add two large numbers, ask how far your type can go. Beyond that, the result is wrong.

```cpp
// NkNumericLimits donne les bornes d'un type, sans rien inclure d'autre.
NkPrintln("nk_int32 va de {} à {}", NkNumericLimits<nk_int32>::min(), NkNumericLimits<nk_int32>::max());
NkPrintln("nk_uint8 va de {} à {}", NkNumericLimits<nk_uint8>::min(), NkNumericLimits<nk_uint8>::max());
NkPrintln("nk_int32 a un signe : {}", NkNumericLimits<nk_int32>::is_signed ? "oui" : "non");
```


A number written in the code can carry its type with a suffix:

```cpp
// Un suffixe donne à un nombre écrit en dur le type voulu, sans conversion à écrire.
const nk_uint8 octet = 200_u8;
const nk_int64 grand = 5000000000_i64;
const nk_float32 reel = 1.5_f32;
NkPrintln("octet = {}, grand = {}, reel = {}", octet, grand, reel);
```


## Step 3: a value that can be missing

A function that looks for something must be able to answer "I found nothing". With [[NkOptional]], it says so without a special code:

```cpp
// Une fonction qui peut ne rien trouver rend un NkOptional au lieu d'un code spécial comme -1.
static NkOptional<nk_int32> ChercherPosition(const nk_int32 *valeurs, nk_int32 nombre, nk_int32 cherchee) {
	for (nk_int32 i = 0; i < nombre; ++i) {
		if (valeurs[i] == cherchee) {
			return i;
		}
	}
	return NkNullOpt;
}
```


And you read the answer like this:

```cpp
NkOptional<nk_int32> trouve = ChercherPosition(valeurs, 3, 20);
if (trouve.HasValue()) {
	NkPrintln("20 est à la position {}", *trouve);
}

NkOptional<nk_int32> absent = ChercherPosition(valeurs, 3, 99);
NkPrintln("99 trouvé : {}", absent.HasValue() ? "oui" : "non");
// ValueOr donne une valeur de secours : aucun test à écrire.
NkPrintln("position de 99, ou -1 : {}", absent.ValueOr(-1));
```


The complete program:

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


> [!attention] Test before you read
> Reading an empty box with `*box` is undefined behavior. Use `HasValue()` or `ValueOr()`.

## Step 4: one type among several

An [[NkVariant]] holds ONE type of its list. You read it with `GetIf`, which returns `nullptr` if the type is another one, or with `Visit`, which chooses the right function.

```cpp
// Un visiteur est un objet avec un operator() par type possible : le bon est appelé selon le contenu.
struct Afficheur {
	void operator()(nk_int32 v) const { NkPrintln("un entier : {}", v); }
	void operator()(nk_float32 v) const { NkPrintln("un réel : {}", v); }
	void operator()(bool v) const { NkPrintln("un booléen : {}", v ? "vrai" : "faux"); }
};
```


```cpp
v.Visit(Afficheur{});
v = 2.5f;
v.Visit(Afficheur{});
v = true;
v.Visit(Afficheur{});
```


Here is what the complete program prints:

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


## Step 5: bits

An integer can carry several flags, one per bit. [[NkBits]] and the mask macros work with them:

```cpp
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
```


```cpp
// NextPowerOfTwo arrondit vers le haut : pratique pour dimensionner un tampon.
NkPrintln("plus petite puissance de deux >= 1000 : {}", NkBits::NextPowerOfTwo(static_cast<nk_uint32>(1000u)));
NkPrintln("plus petite puissance de deux >= 3 : {}", NkBits::NextPowerOfTwo(static_cast<nk_uint32>(3u)));
```


## What next

- Read [NKCore: the basic types and tools](@/manuel/foundation/nkcore) for atomics, assertions and pitfalls.
- Look up a name in the [NKCore reference](@/reference/foundation/nkcore) (shortcut: `Ctrl` `K`).
