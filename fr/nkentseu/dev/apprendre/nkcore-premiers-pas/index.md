# Ton premier programme avec NKCore

En cinq étapes, tu choisis des types de taille fixe, tu lis leurs limites, tu rends une valeur qui peut manquer, tu stockes un type parmi plusieurs, puis tu manipules des bits.


Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKPlatform](@/apprendre/nkplatform-premiers-pas). Il ajoute NKCore à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKCore", "NKPlatform", "NKContainers", "NKMemory"])
```

## Étape 1 : des types dont la taille est connue

Choisis un type `nk_*` quand la taille compte : un champ de fichier, un message réseau, un tableau lu par une autre machine.

```cpp
// Un type nk_* a la même taille sur tous les systèmes.
NkPrintln("nk_int8 : {} octet, nk_int32 : {} octets, nk_int64 : {} octets",
          sizeof(nk_int8), sizeof(nk_int32), sizeof(nk_int64));
NkPrintln("nk_float32 : {} octets, nk_float64 : {} octets", sizeof(nk_float32), sizeof(nk_float64));
// nk_size a la taille d'un pointeur : 8 octets sur une machine 64 bits.
NkPrintln("nk_size est aussi large qu'un pointeur : {}", sizeof(nk_size) == sizeof(void *) ? "oui" : "non");
```


`nk_size` a la taille d'un pointeur : c'est le type des tailles et des index.

## Étape 2 : connaître les limites d'un type

Avant d'additionner deux grands nombres, demande jusqu'où ton type peut aller. Au-delà, le résultat est faux.

```cpp
// NkNumericLimits donne les bornes d'un type, sans rien inclure d'autre.
NkPrintln("nk_int32 va de {} à {}", NkNumericLimits<nk_int32>::min(), NkNumericLimits<nk_int32>::max());
NkPrintln("nk_uint8 va de {} à {}", NkNumericLimits<nk_uint8>::min(), NkNumericLimits<nk_uint8>::max());
NkPrintln("nk_int32 a un signe : {}", NkNumericLimits<nk_int32>::is_signed ? "oui" : "non");
```


Un nombre écrit dans le code peut porter son type grâce à un suffixe :

```cpp
// Un suffixe donne à un nombre écrit en dur le type voulu, sans conversion à écrire.
const nk_uint8 octet = 200_u8;
const nk_int64 grand = 5000000000_i64;
const nk_float32 reel = 1.5_f32;
NkPrintln("octet = {}, grand = {}, reel = {}", octet, grand, reel);
```


## Étape 3 : une valeur qui peut manquer

Une fonction qui cherche quelque chose doit pouvoir répondre « je n'ai rien trouvé ». Avec [[NkOptional]], elle le dit sans code spécial :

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


Et tu lis la réponse ainsi :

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


Le programme complet :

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


> [!attention] Teste avant de lire
> Lire une boîte vide avec `*boite` est un comportement indéfini. Utilise `HasValue()` ou `ValueOr()`.

## Étape 4 : un type parmi plusieurs

Un [[NkVariant]] contient UN type de sa liste. On le lit avec `GetIf`, qui rend `nullptr` si le type est autre, ou avec `Visit`, qui choisit la bonne fonction.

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


Voici ce que le programme complet affiche :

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


## Étape 5 : les bits

Un entier peut porter plusieurs drapeaux, un par bit. [[NkBits]] et les macros de masque les manipulent :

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


## Et maintenant

- Lis [NKCore : les types et les outils de base](@/manuel/foundation/nkcore) pour les atomiques, les assertions et les pièges.
- Cherche un nom dans la [référence de NKCore](@/reference/foundation/nkcore) (raccourci : `Ctrl` `K`).
