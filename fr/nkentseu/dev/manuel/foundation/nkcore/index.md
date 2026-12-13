# NKCore : les types et les outils de base

Des types dont la taille ne change jamais, des limites, une valeur optionnelle, un variant, des opérations sur les bits, des variables atomiques, des assertions et quelques macros. Tout ce qu'il faut avant d'écrire du code qui tourne partout.


## À quoi il sert

NKCore est la boîte à outils de base de Nkentseu. Presque tous les autres modules l'utilisent. Il ne dépend que de NKPlatform et n'emploie pas la bibliothèque standard de C++.

Tu y trouves six familles d'outils.

- **Des types de taille fixe.** [[nk_int32]], [[nk_uint8]], [[nk_float64]]... Un `nk_int32` fait 4 octets partout. Un `int` de C++ peut changer de taille d'un système à l'autre.
- **Les limites d'un type.** [[NkNumericLimits]] donne le plus petit et le plus grand nombre d'un type.
- **Des valeurs spéciales.** [[NkOptional]] est une valeur qui peut être absente. [[NkVariant]] est une valeur qui a un type parmi plusieurs.
- **Les bits.** [[NkBits]] compte, tourne et cherche des bits. Des macros comme [[NK_SET_BIT]] et [[NK_TEST_BIT]] lèvent et testent un drapeau.
- **Plusieurs fils d'exécution.** [[NkAtomic]] est une valeur que plusieurs fils changent sans conflit. [[NkSpinLock]] protège un petit morceau de code.
- **Des garde-fous.** Les assertions ([[NKENTSEU_ASSERT]], [[NKENTSEU_VERIFY]]) arrêtent le programme quand une condition qui devait être vraie est fausse.

## Quand l'utiliser

- Tu veux qu'un nombre ait la même taille sur Windows, Linux, Android et macOS : prends un type `nk_*`.
- Tu écris une fonction qui peut ne rien trouver : rends un `NkOptional<T>`, pas un code spécial comme `-1`.
- Tu écris un format de fichier ou de réseau : les types `nk_*` fixent la taille de chaque champ.
- Tu partages un compteur entre deux fils : `NkAtomic`, pas une variable ordinaire.

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKCore"])
```

Dans un fichier C++ :

```cpp fragment
#include "NKCore/NKCore.h"    // les types, les limites, les traits, les bits, les assertions, les macros
#include "NKCore/NkOptional.h" // NkOptional : à inclure à part
#include "NKCore/NkAtomic.h"   // NkAtomic et NkSpinLock : à inclure à part
```

> [!attention] NKCore.h ne contient pas tout
> `NKCore/NKCore.h` inclut les types, [[NkNumericLimits]], les traits, [[NkVariant]], [[NkBits]], les assertions, les macros et la version. Il n'inclut pas `NkOptional.h`, `NkAtomic.h`, `NkEnumeration.h` ni les fichiers du dossier `Text/` : inclus-les toi-même.

## Les types de taille fixe

Les types `nk_*` ont un nom qui dit leur taille : `nk_int8`, `nk_int16`, `nk_int32`, `nk_int64` (avec signe), `nk_uint8`, `nk_uint16`, `nk_uint32`, `nk_uint64` (sans signe), `nk_float32`, `nk_float64`. `nk_size` a la taille d'un pointeur. `nk_bool` est un booléen, `nk_char` un caractère.

Ils existent aussi sans préfixe (`int32`, `uint8`, `float32`...) et en forme courte (`i32`, `u8`...). Dans la documentation, on écrit la forme `nk_*`.

```cpp
// Un type nk_* a la même taille sur tous les systèmes.
NkPrintln("nk_int8 : {} octet, nk_int32 : {} octets, nk_int64 : {} octets",
          sizeof(nk_int8), sizeof(nk_int32), sizeof(nk_int64));
NkPrintln("nk_float32 : {} octets, nk_float64 : {} octets", sizeof(nk_float32), sizeof(nk_float64));
// nk_size a la taille d'un pointeur : 8 octets sur une machine 64 bits.
NkPrintln("nk_size est aussi large qu'un pointeur : {}", sizeof(nk_size) == sizeof(void *) ? "oui" : "non");
```


[[NkNumericLimits]] donne les bornes d'un type :

```cpp
// NkNumericLimits donne les bornes d'un type, sans rien inclure d'autre.
NkPrintln("nk_int32 va de {} à {}", NkNumericLimits<nk_int32>::min(), NkNumericLimits<nk_int32>::max());
NkPrintln("nk_uint8 va de {} à {}", NkNumericLimits<nk_uint8>::min(), NkNumericLimits<nk_uint8>::max());
NkPrintln("nk_int32 a un signe : {}", NkNumericLimits<nk_int32>::is_signed ? "oui" : "non");
```


Un suffixe donne le type d'un nombre écrit dans le code : `200_u8`, `5000000000_i64`, `1.5_f32`. Les suffixes sont dans l'espace de noms `nkentseu` : un `using namespace nkentseu;` les rend disponibles.

```cpp
// Un suffixe donne à un nombre écrit en dur le type voulu, sans conversion à écrire.
const nk_uint8 octet = 200_u8;
const nk_int64 grand = 5000000000_i64;
const nk_float32 reel = 1.5_f32;
NkPrintln("octet = {}, grand = {}, reel = {}", octet, grand, reel);
```


Le programme complet :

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


## Une valeur qui peut manquer : NkOptional

Une recherche peut ne rien trouver. Rendre `-1` oblige à se souvenir de ce que `-1` veut dire. [[NkOptional]] dit la chose clairement : il contient une valeur, ou rien.

- [[NkOptional]] sans argument, ou égal à `NkNullOpt`, est vide.
- `HasValue()` et `Empty()` répondent à la question « y a-t-il une valeur ? ».
- `*boite` ou `Value()` lisent la valeur.
- `ValueOr(secours)` rend la valeur, ou `secours` si la boîte est vide.
- `GetIf()` rend un pointeur vers la valeur, ou `nullptr`.
- `Reset()` vide la boîte, `Emplace(...)` construit la valeur à sa place.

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


> [!attention] Lire une boîte vide
> `*boite` et `Value()` ne vérifient rien. Sur une boîte vide, le comportement est indéfini. Teste `HasValue()` avant, ou utilise `ValueOr()`.

## Un type parmi plusieurs : NkVariant

`NkVariant<nk_int32, nk_float32, bool>` contient un entier, ou un réel, ou un booléen. Jamais deux à la fois. C'est utile pour une valeur de réglage dont le type dépend de son nom.

- `Index()` donne le numéro du type contenu (0 pour le premier de la liste).
- `HoldsAlternative<T>()` demande si le type contenu est `T`.
- `GetIf<T>()` rend un pointeur vers la valeur, ou `nullptr` si le type est autre : c'est la lecture sûre.
- `Visit(visiteur)` appelle la bonne fonction selon le type contenu.
- `Emplace<T>(...)` et `Reset()` remplacent ou vident le contenu.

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


> [!attention] Get n'est pas GetIf
> `Get<T>()` ne vérifie pas le type : si le variant contient autre chose, le comportement est indéfini. `GetChecked<T>()` vérifie en Debug seulement. Pour une lecture sûre en toutes circonstances, prends `GetIf<T>()` ou `Visit`.

## Les bits : NkBits et les macros de masque

[[NkBits]] est une classe de fonctions statiques : `NkBits::CountBits(x)` compte les bits à 1, `CountTrailingZeros`, `CountLeadingZeros`, `FindFirstSet`, `FindLastSet`, `RotateLeft`, `RotateRight`, `ByteSwap32`, `IsPowerOfTwo`, `NextPowerOfTwo`, `Log2`, `ExtractBits`, `InsertBits`, `ReverseBits`.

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


## Les variables atomiques : NkAtomic et NkSpinLock

Deux fils qui font `compteur++` en même temps sur une variable ordinaire peuvent perdre un ajout. [[NkAtomic]] règle ce problème : chaque opération est indivisible. Des raccourcis existent : `NkAtomicInt32`, `NkAtomicUInt32`, `NkAtomicInt64`, `NkAtomicBool`, `NkAtomicSize`...

Les méthodes principales : `Load()`, `Store(v)`, `Exchange(v)`, `FetchAdd(v)`, `FetchSub(v)`, `CompareExchangeStrong(attendu, voulu)`. Le dernier argument facultatif est l'ordre de mémoire ([[NkMemoryOrder]]) ; sans lui, c'est le plus sûr : `NK_SEQCST`.

[[NkSpinLock]] est un verrou qui attend en boucle. Il convient à un morceau de code très court. [[NkScopedSpinLock]] le prend à sa création et le rend à sa destruction : même si tu quittes le bloc par un `return`, le verrou est rendu.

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


> [!attention] Un verrou qui attend en boucle
> Un `NkSpinLock` fait tourner le processeur pendant qu'il attend. Garde la section protégée très courte, sans lecture de fichier ni attente. Pour un travail long, prends un verrou du module NKThreading.

## Les macros utiles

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


> [!attention] Une macro évalue ses arguments deux fois
> `NK_MAX(i++, 0)` écrit `i++` deux fois : `i` augmente de deux, et le résultat est faux. Donne à ces macros des valeurs simples, jamais d'appel de fonction ni de `++`.

## Écrire du texte dans un tampon

[[NkSnprintf]] écrit un texte formaté dans un tableau de caractères de taille fixe, comme `snprintf` de C, mais sans la bibliothèque C. Elle n'écrit jamais plus que la taille donnée, et rend la longueur que le texte aurait eue en entier.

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


Pour afficher à l'écran, `NkPrintln` (module NKContainers) est plus simple.

## Les assertions

Une assertion dit : « à cet endroit, cette condition est vraie ». Si elle est fausse, le programme s'arrête avec un message qui nomme le fichier et la ligne.

```cpp fragment
NKENTSEU_ASSERT(index < taille);                          // arrête si faux, en Debug seulement
NKENTSEU_ASSERT_MSG(index < taille, "index hors limites"); // avec un message
NKENTSEU_VERIFY(Ouvrir(fichier));                         // l'expression est évaluée TOUJOURS
NKENTSEU_STATIC_ASSERT(taille_u32, sizeof(nk_uint32) == 4, "nk_uint32 doit faire 4 octets");
```

- [[NKENTSEU_ASSERT]] et [[NKENTSEU_ASSERT_MSG]] ne font quelque chose qu'en Debug (quand `NKENTSEU_ENABLE_ASSERTS` est défini). En Release, ils disparaissent : l'expression n'est pas évaluée.
- [[NKENTSEU_VERIFY]] évalue toujours son expression. Seul le contrôle disparaît en Release. Utilise-le quand l'expression a un effet (ouvrir un fichier, par exemple).
- [[NKENTSEU_STATIC_ASSERT]] contrôle à la compilation : le programme ne se construit pas si la condition est fausse.
- [[NkAssertHandler]] permet de choisir ce qui se passe quand une assertion échoue. `NkAssertHandler::SetCallback(f)` enregistre ta fonction. Elle reçoit une [[NkAssertionInfo]] (expression, message, fichier, ligne, fonction) et rend une [[NkAssertAction]] : `NK_CONTINUE`, `NK_BREAK`, `NK_ABORT` ou `NK_IGNORE`.

> [!attention] Pas d'effet dans NKENTSEU_ASSERT
> `NKENTSEU_ASSERT(Ouvrir(fichier))` n'ouvre rien en Release. Si l'expression doit toujours s'exécuter, utilise `NKENTSEU_VERIFY`.

## La version

[[NKENTSEU_VERSION_CORE_STRING]] est la version de NKCore sous forme de texte. `NKENTSEU_VERSION_AT_LEAST(major, minor, patch)` est vrai si la version est au moins celle donnée : utile pour garder du code qui n'existe que dans une version récente.

## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKCore](@/apprendre/nkcore-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKCore](@/guides/exemples-nkcore).
- La [référence de NKCore](@/reference/foundation/nkcore) liste chaque type, fonction et macro, avec sa signature.
