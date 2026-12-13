# Les exemples de NKCore

Des programmes complets, compilés et exécutés à chaque construction de la documentation, avec ce qu'ils affichent.


Chaque exemple est un fichier de `Docs/exemples/Foundation/NKCore/`. Jenga le construit comme un programme console, puis `jenga docs exemples` le lance et compare sa sortie à ce qui est attendu. Un exemple qui ne compile plus, ou qui n'affiche plus la même chose, bloque la construction du site.

## Les types de taille fixe, leurs limites, les suffixes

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


## Une valeur qui peut manquer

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


## Un type parmi plusieurs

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


## Les opérations sur les bits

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


## Les variables atomiques et le verrou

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


## Les petites macros, et le piège de l'évaluation double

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


## Écrire du texte formaté dans un tampon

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

