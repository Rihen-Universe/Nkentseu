# NKMemory : la mémoire, ses propriétaires et ses allocateurs

Des pointeurs qui libèrent tout seuls, des allocateurs adaptés à chaque besoin, des outils pour copier des octets et un système pour compter la mémoire utilisée. Tout ce qu'il faut pour ne jamais oublier de libérer.


## À quoi il sert

Un programme demande de la mémoire, s'en sert, puis doit la rendre. Si tu oublies de la rendre, c'est une fuite : le programme grossit sans fin. Si tu la rends deux fois, il plante. NKMemory t'aide à éviter les deux.

Tu y trouves quatre familles d'outils.

- **Des pointeurs qui libèrent tout seuls.** [[NkUniquePtr]] a un seul propriétaire. [[NkSharedPtr]] en a plusieurs et libère quand le dernier part. [[NkWeakPtr]] observe un [[NkSharedPtr]] sans le garder en vie.
- **Des allocateurs.** Un allocateur donne et reprend la mémoire. Chacun a sa façon : [[NkLinearAllocator]] donne à la suite, [[NkArenaAllocator]] sait revenir en arrière, [[NkPoolAllocator]] donne des blocs de même taille, [[NkFreeListAllocator]] sait tout faire.
- **Des fonctions sur les octets.** `NkMemCopy`, `NkMemSet`, `NkMemMove`, `NkMemCompare`, `NkMemZero` remplacent `memcpy` et ses cousines.
- **Un système de suivi.** [[NkMemorySystem]] compte les allocations et peut dire lesquelles n'ont pas été rendues.

## Quand l'utiliser

- Tu crées un objet avec `new` : donne-le tout de suite à un [[NkUniquePtr]]. Tu ne peux plus oublier le `delete`.
- Plusieurs parties du programme se servent du même objet (une texture, un son) : [[NkSharedPtr]].
- Tu crées des milliers de petits objets de même taille (des particules) : [[NkPoolAllocator]].
- Tu as des données qui ne vivent que le temps d'une image : [[NkLinearAllocator]], puis `Reset()` à la fin de l'image.
- Tu cherches une fuite : [[NkMemorySystem]] et les macros `NK_MEM_NEW` et `NK_MEM_ALLOC`.

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKMemory"])
```

Dans un fichier C++, inclus ce dont tu as besoin :

```cpp fragment
#include "NKMemory/NkUniquePtr.h"    // NkUniquePtr, NkMakeUnique
#include "NKMemory/NkSharedPtr.h"    // NkSharedPtr, NkWeakPtr, NkMakeShared
#include "NKMemory/NkAllocator.h"    // les allocateurs
#include "NKMemory/NkUtils.h"        // NkMemCopy, NkMemSet, NkMemCompare...
#include "NKMemory/NKMemory.h"       // NkMemorySystem et les macros NK_MEM_*

using namespace nkentseu;
using namespace nkentseu::memory;    // les noms de NKMemory vivent dans nkentseu::memory
```

> [!attention] Deux espaces de noms
> Les types de NKMemory sont dans `nkentseu::memory`. Les types de taille fixe (`nk_int32`...) sont dans `nkentseu`. Écris les deux lignes `using namespace`, ou préfixe chaque nom.

## Un seul propriétaire : NkUniquePtr

Un [[NkUniquePtr]] possède un objet. Quand il est détruit, l'objet est détruit aussi. Tu crées l'objet avec `NkMakeUnique<T>(arguments)`. Voici une classe qui annonce sa création et sa destruction :

```cpp
// Une classe qui dit quand elle est créée et quand elle est détruite.
class Ressource {
	public:
		explicit Ressource(nk_int32 numero) : mNumero(numero) {
			NkPrintln("  Ressource {} créée", mNumero);
		}
		~Ressource() {
			NkPrintln("  Ressource {} détruite", mNumero);
		}
		nk_int32 Numero() const {
			return mNumero;
		}

	private:
		nk_int32 mNumero;
};
```


Quand le bloc se termine, la ressource est libérée sans que tu écrives `delete` :

```cpp
NkPrintln("entrée dans le bloc");
{
	NkUniquePtr<Ressource> r = NkMakeUnique<Ressource>(1);
	NkPrintln("  numéro lu par ->  : {}", r->Numero());
	NkPrintln("  valide : {}", r.IsValid() ? "oui" : "non");
} // r est détruit ici : la Ressource est libérée sans que tu écrives delete
NkPrintln("sortie du bloc");
```


Un [[NkUniquePtr]] ne se copie pas, parce qu'il n'y a qu'un seul propriétaire. Il se déplace : le nouveau propriétaire prend l'objet, l'ancien devient vide.

```cpp
// Un NkUniquePtr ne se copie pas : il se déplace. Le nouveau propriétaire prend la ressource.
NkUniquePtr<Ressource> premier = NkMakeUnique<Ressource>(2);
NkUniquePtr<Ressource> second = static_cast<NkUniquePtr<Ressource> &&>(premier);
NkPrintln("premier est vide après le déplacement : {}", premier.IsValid() ? "non" : "oui");
NkPrintln("second possède la ressource {}", second->Numero());
```


Les méthodes utiles :

- `Get()` rend le pointeur brut, sans changer de propriétaire. `*p` et `p->` donnent accès à l'objet.
- `IsValid()` dit s'il y a un objet.
- `Reset(nouveau)` détruit l'ancien objet et prend le nouveau. `Reset()` seul détruit et vide.
- `Release()` rend le pointeur brut et abandonne la propriété : c'est à toi de le détruire ensuite.
- `Swap(autre)` échange deux propriétaires.

```cpp
// Reset remplace la ressource : l'ancienne est détruite tout de suite.
second.Reset(new Ressource(3));
NkPrintln("après Reset, second possède la ressource {}", second->Numero());
// Release rend le pointeur brut et abandonne la propriété : c'est à toi de le détruire.
Ressource *brut = second.Release();
NkPrintln("après Release, second est vide : {}", second.IsValid() ? "non" : "oui");
delete brut;
```


Pour un tableau, `NkMakeUniqueArray<T>(nombre)` rend un `NkUniquePtr<T[]>` que tu lis avec `[]`.

```cpp
NkUniquePtr<nk_int32[]> nombres = NkMakeUniqueArray<nk_int32>(4);
for (nk_size i = 0; i < 4; ++i) {
	nombres[i] = static_cast<nk_int32>(i * 10);
}
NkPrintln("nombres[3] : {}", nombres[3]);
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMemory) : NkUniquePtr, un propriétaire unique qui libère tout seul.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à pointeurs_uniques.attendu.

#include "NKMemory/NkUniquePtr.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::memory;

// Une classe qui dit quand elle est créée et quand elle est détruite.
class Ressource {
	public:
		explicit Ressource(nk_int32 numero) : mNumero(numero) {
			NkPrintln("  Ressource {} créée", mNumero);
		}
		~Ressource() {
			NkPrintln("  Ressource {} détruite", mNumero);
		}
		nk_int32 Numero() const {
			return mNumero;
		}

	private:
		nk_int32 mNumero;
};

int main() {
	NkPrintln("entrée dans le bloc");
	{
		NkUniquePtr<Ressource> r = NkMakeUnique<Ressource>(1);
		NkPrintln("  numéro lu par ->  : {}", r->Numero());
		NkPrintln("  valide : {}", r.IsValid() ? "oui" : "non");
	} // r est détruit ici : la Ressource est libérée sans que tu écrives delete
	NkPrintln("sortie du bloc");

	// Un NkUniquePtr ne se copie pas : il se déplace. Le nouveau propriétaire prend la ressource.
	NkUniquePtr<Ressource> premier = NkMakeUnique<Ressource>(2);
	NkUniquePtr<Ressource> second = static_cast<NkUniquePtr<Ressource> &&>(premier);
	NkPrintln("premier est vide après le déplacement : {}", premier.IsValid() ? "non" : "oui");
	NkPrintln("second possède la ressource {}", second->Numero());

	// Reset remplace la ressource : l'ancienne est détruite tout de suite.
	second.Reset(new Ressource(3));
	NkPrintln("après Reset, second possède la ressource {}", second->Numero());
	// Release rend le pointeur brut et abandonne la propriété : c'est à toi de le détruire.
	Ressource *brut = second.Release();
	NkPrintln("après Release, second est vide : {}", second.IsValid() ? "non" : "oui");
	delete brut;

	NkUniquePtr<nk_int32[]> nombres = NkMakeUniqueArray<nk_int32>(4);
	for (nk_size i = 0; i < 4; ++i) {
		nombres[i] = static_cast<nk_int32>(i * 10);
	}
	NkPrintln("nombres[3] : {}", nombres[3]);

	NkPrintln("fin du programme");
	return 0;
}
```

Sortie :

```text
entrée dans le bloc
  Ressource 1 créée
  numéro lu par ->  : 1
  valide : oui
  Ressource 1 détruite
sortie du bloc
  Ressource 2 créée
premier est vide après le déplacement : oui
second possède la ressource 2
  Ressource 3 créée
  Ressource 2 détruite
après Reset, second possède la ressource 3
après Release, second est vide : oui
  Ressource 3 détruite
nombres[3] : 30
fin du programme
```


> [!attention] Release donne la responsabilité
> Après `Release()`, le [[NkUniquePtr]] ne détruira plus l'objet. Si tu n'appelles pas `delete` toi-même, c'est une fuite.

## Plusieurs propriétaires : NkSharedPtr et NkWeakPtr

Un [[NkSharedPtr]] garde un compteur : le nombre de propriétaires. Chaque copie l'augmente, chaque destruction le diminue. Quand il tombe à zéro, l'objet est détruit. Tu crées l'objet avec `NkMakeShared<T>(arguments)`. `UseCount()` donne le compteur, et le compteur est protégé pour plusieurs fils d'exécution.

```cpp
NkSharedPtr<Texture> a = NkMakeShared<Texture>(1);
NkPrintln("propriétaires : {}", a.UseCount());
{
	NkSharedPtr<Texture> b = a; // une copie : deux propriétaires, une seule Texture
	NkPrintln("propriétaires avec b : {}", a.UseCount());
	NkPrintln("même objet : {}", a.Get() == b.Get() ? "oui" : "non");
}
NkPrintln("propriétaires après la sortie de b : {}", a.UseCount());
```


Un [[NkWeakPtr]] regarde l'objet sans le garder en vie. Il sert à éviter deux objets qui se tiennent l'un l'autre et ne sont jamais libérés. `Expired()` dit si l'objet a disparu. `Lock()` rend un [[NkSharedPtr]] : plein si l'objet existe encore, vide sinon.

```cpp
// Un NkWeakPtr observe sans posséder : il n'empêche pas la destruction.
NkWeakPtr<Texture> observateur = a;
NkPrintln("expiré avant : {}", observateur.Expired() ? "oui" : "non");
NkSharedPtr<Texture> verrou = observateur.Lock(); // un NkSharedPtr, vide si l'objet n'existe plus
NkPrintln("Lock donne la texture {}", verrou->Numero());
verrou.Reset();
a.Reset(); // le dernier propriétaire part : la Texture est détruite
NkPrintln("expiré après : {}", observateur.Expired() ? "oui" : "non");
NkPrintln("Lock sur un objet détruit est vide : {}", observateur.Lock().IsValid() ? "non" : "oui");
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMemory) : NkSharedPtr et NkWeakPtr.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à pointeurs_partages.attendu.

#include "NKMemory/NkSharedPtr.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::memory;

class Texture {
	public:
		explicit Texture(nk_int32 numero) : mNumero(numero) {
			NkPrintln("  Texture {} créée", mNumero);
		}
		~Texture() {
			NkPrintln("  Texture {} détruite", mNumero);
		}
		nk_int32 Numero() const {
			return mNumero;
		}

	private:
		nk_int32 mNumero;
};

int main() {
	NkSharedPtr<Texture> a = NkMakeShared<Texture>(1);
	NkPrintln("propriétaires : {}", a.UseCount());
	{
		NkSharedPtr<Texture> b = a; // une copie : deux propriétaires, une seule Texture
		NkPrintln("propriétaires avec b : {}", a.UseCount());
		NkPrintln("même objet : {}", a.Get() == b.Get() ? "oui" : "non");
	}
	NkPrintln("propriétaires après la sortie de b : {}", a.UseCount());

	// Un NkWeakPtr observe sans posséder : il n'empêche pas la destruction.
	NkWeakPtr<Texture> observateur = a;
	NkPrintln("expiré avant : {}", observateur.Expired() ? "oui" : "non");
	NkSharedPtr<Texture> verrou = observateur.Lock(); // un NkSharedPtr, vide si l'objet n'existe plus
	NkPrintln("Lock donne la texture {}", verrou->Numero());
	verrou.Reset();
	a.Reset(); // le dernier propriétaire part : la Texture est détruite
	NkPrintln("expiré après : {}", observateur.Expired() ? "oui" : "non");
	NkPrintln("Lock sur un objet détruit est vide : {}", observateur.Lock().IsValid() ? "non" : "oui");

	NkPrintln("fin du programme");
	return 0;
}
```

Sortie :

```text
  Texture 1 créée
propriétaires : 1
propriétaires avec b : 2
même objet : oui
propriétaires après la sortie de b : 1
expiré avant : non
Lock donne la texture 1
  Texture 1 détruite
expiré après : oui
Lock sur un objet détruit est vide : oui
fin du programme
```


> [!attention] Lock avant de t'en servir
> N'utilise pas l'objet d'un [[NkWeakPtr]] sans passer par `Lock()`, et teste le résultat avec `IsValid()`. L'objet peut avoir disparu entre-temps.

> [!attention] Problème connu : NkIntrusivePtr
> Le fichier `NKMemory/NkIntrusivePtr.h` ne compile pas aujourd'hui : un commentaire de documentation mal fermé casse le fichier. Tant que ce n'est pas corrigé, n'inclus pas ce fichier et utilise [[NkSharedPtr]].

## Les allocateurs

Un allocateur est un objet qui donne de la mémoire (`Allocate(taille)`) et la reprend (`Deallocate(pointeur)`). Tous les allocateurs ont la même interface, [[NkAllocator]]. Tu peux donc choisir celui qui convient sans changer le reste du code.

- `Allocate(taille)` rend un pointeur, ou `nullptr` si la place manque. **Teste toujours le résultat.**
- `New<T>(arguments)` alloue et construit un objet. `Delete(pointeur)` le détruit et le rend. `NewArray<T>(nombre)` et `DeleteArray` font pareil pour un tableau.
- `Reset()` rend tout d'un coup, pour les allocateurs qui le permettent.
- `NkGetDefaultAllocator()` donne l'allocateur par défaut.

```cpp
// L'allocateur par défaut sert à créer et détruire des objets : New construit, Delete détruit.
NkAllocator &defaut = NkGetDefaultAllocator();
Particule *p = defaut.New<Particule>();
p->x = 1.5f;
p->vie = 10;
NkPrintln("particule : x {:.1f}, vie {}", p->x, p->vie);
defaut.Delete(p);
```


Quel allocateur choisir ?

- [[NkLinearAllocator]] : tu prends de la mémoire à la suite, et tu rends tout avec `Reset()`. Très rapide. Pour les données d'une image.
- [[NkArenaAllocator]] : comme le linéaire, mais `CreateMarker()` note la position et `FreeToMarker(marqueur)` revient à cette position.
- [[NkStackAllocator]] : comme une pile, on ne rend que le dernier bloc pris.
- [[NkPoolAllocator]] : des blocs de taille fixe, `NkPoolAllocator(tailleBloc, nombreBlocs)`. Un bloc rendu peut resservir. Pour des objets nombreux et identiques.
- [[NkFreeListAllocator]] : toutes les tailles, dans n'importe quel ordre. Plus lent, mais le plus souple.
- `NkNewAllocator` et `NkMallocAllocator` : passent par `operator new` et `malloc`.

```cpp
// Un allocateur linéaire donne de la mémoire à la suite. Il ne reprend rien morceau par morceau :
// Reset rend tout d'un coup. C'est idéal pour les données d'une seule image.
NkLinearAllocator image(1024);
NkPrintln("capacité : {} octets, utilisé : {}", image.Capacity(), image.Used());
void *a = image.Allocate(100);
void *b = image.Allocate(100);
NkPrintln("deux blocs différents : {}", (a != nullptr && b != nullptr && a != b) ? "oui" : "non");
// Used compte aussi le remplissage ajouté pour l'alignement : au moins 200 octets, parfois un peu plus.
NkPrintln("utilisé après deux blocs de 100 octets, au moins 200 : {}", image.Used() >= 200 ? "oui" : "non");
image.Reset();
NkPrintln("utilisé après Reset : {}", image.Used());
```


```cpp
// Quand la place manque, Allocate rend nullptr : teste toujours le résultat.
void *trop = image.Allocate(5000);
NkPrintln("bloc de 5000 octets dans 1024 : {}", trop == nullptr ? "refusé (nullptr)" : "accordé");
```


```cpp
// Une arène permet de poser un marqueur, puis de revenir à ce marqueur.
NkArenaAllocator arene(1024);
void *base = arene.Allocate(64);
const NkArenaAllocator::Marker marqueur = arene.CreateMarker();
void *temporaire = arene.Allocate(256);
NkPrintln("deux blocs accordés : {}", (base != nullptr && temporaire != nullptr) ? "oui" : "non");
arene.FreeToMarker(marqueur); // le bloc temporaire est repris, la base reste
NkPrintln("après FreeToMarker, le marqueur est retrouvé : {}", arene.CreateMarker() == marqueur ? "oui" : "non");
```


```cpp
// Un pool donne des blocs de taille fixe. Ici : 4 blocs de la taille d'une particule.
NkPoolAllocator pool(sizeof(Particule), 4);
void *blocs[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
nk_int32 accordes = 0;
for (nk_int32 i = 0; i < 5; ++i) {
	blocs[i] = pool.Allocate(sizeof(Particule));
	if (blocs[i] != nullptr) {
		++accordes;
	}
}
NkPrintln("blocs accordés sur 5 demandés : {}", accordes);
pool.Deallocate(blocs[0]); // un bloc rendu peut servir de nouveau
void *recycle = pool.Allocate(sizeof(Particule));
NkPrintln("un bloc rendu est réutilisé : {}", recycle != nullptr ? "oui" : "non");
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMemory) : les allocateurs, pour choisir comment la mémoire est donnée et reprise.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à allocateurs.attendu.

#include "NKMemory/NkAllocator.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::memory;

struct Particule {
	nk_float32 x;
	nk_float32 y;
	nk_int32 vie;
};

int main() {
	// L'allocateur par défaut sert à créer et détruire des objets : New construit, Delete détruit.
	NkAllocator &defaut = NkGetDefaultAllocator();
	Particule *p = defaut.New<Particule>();
	p->x = 1.5f;
	p->vie = 10;
	NkPrintln("particule : x {:.1f}, vie {}", p->x, p->vie);
	defaut.Delete(p);

	// Un allocateur linéaire donne de la mémoire à la suite. Il ne reprend rien morceau par morceau :
	// Reset rend tout d'un coup. C'est idéal pour les données d'une seule image.
	NkLinearAllocator image(1024);
	NkPrintln("capacité : {} octets, utilisé : {}", image.Capacity(), image.Used());
	void *a = image.Allocate(100);
	void *b = image.Allocate(100);
	NkPrintln("deux blocs différents : {}", (a != nullptr && b != nullptr && a != b) ? "oui" : "non");
	// Used compte aussi le remplissage ajouté pour l'alignement : au moins 200 octets, parfois un peu plus.
	NkPrintln("utilisé après deux blocs de 100 octets, au moins 200 : {}", image.Used() >= 200 ? "oui" : "non");
	image.Reset();
	NkPrintln("utilisé après Reset : {}", image.Used());

	// Quand la place manque, Allocate rend nullptr : teste toujours le résultat.
	void *trop = image.Allocate(5000);
	NkPrintln("bloc de 5000 octets dans 1024 : {}", trop == nullptr ? "refusé (nullptr)" : "accordé");

	// Une arène permet de poser un marqueur, puis de revenir à ce marqueur.
	NkArenaAllocator arene(1024);
	void *base = arene.Allocate(64);
	const NkArenaAllocator::Marker marqueur = arene.CreateMarker();
	void *temporaire = arene.Allocate(256);
	NkPrintln("deux blocs accordés : {}", (base != nullptr && temporaire != nullptr) ? "oui" : "non");
	arene.FreeToMarker(marqueur); // le bloc temporaire est repris, la base reste
	NkPrintln("après FreeToMarker, le marqueur est retrouvé : {}", arene.CreateMarker() == marqueur ? "oui" : "non");

	// Un pool donne des blocs de taille fixe. Ici : 4 blocs de la taille d'une particule.
	NkPoolAllocator pool(sizeof(Particule), 4);
	void *blocs[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
	nk_int32 accordes = 0;
	for (nk_int32 i = 0; i < 5; ++i) {
		blocs[i] = pool.Allocate(sizeof(Particule));
		if (blocs[i] != nullptr) {
			++accordes;
		}
	}
	NkPrintln("blocs accordés sur 5 demandés : {}", accordes);
	pool.Deallocate(blocs[0]); // un bloc rendu peut servir de nouveau
	void *recycle = pool.Allocate(sizeof(Particule));
	NkPrintln("un bloc rendu est réutilisé : {}", recycle != nullptr ? "oui" : "non");

	return 0;
}
```

Sortie :

```text
particule : x 1.5, vie 10
capacité : 1024 octets, utilisé : 0
deux blocs différents : oui
utilisé après deux blocs de 100 octets, au moins 200 : oui
utilisé après Reset : 0
bloc de 5000 octets dans 1024 : refusé (nullptr)
deux blocs accordés : oui
après FreeToMarker, le marqueur est retrouvé : oui
blocs accordés sur 5 demandés : 4
un bloc rendu est réutilisé : oui
```


> [!attention] Allocate peut échouer
> Un allocateur à capacité fixe (linéaire, arène, pool) rend `nullptr` quand il est plein. Si tu écris dans un pointeur nul, le programme plante.

> [!attention] Un allocateur linéaire ne détruit pas tes objets
> `Reset()` rend la mémoire, mais n'appelle aucun destructeur. Mets-y des données simples, ou détruis tes objets toi-même avant `Reset()`.

## Copier, remplir et comparer des octets

Ces fonctions travaillent sur des octets bruts, sans la bibliothèque C.

- `NkMemCopy(destination, source, taille)` copie. Les deux zones ne doivent pas se recouvrir.
- `NkMemMove(destination, source, taille)` copie aussi quand les zones se recouvrent.
- `NkMemSet(destination, valeur, taille)` met la même valeur dans chaque octet. `NkMemZero(destination, taille)` met zéro.
- `NkMemCompare(a, b, taille)` rend 0 si les deux zones sont égales.
- `NkIsPowerOfTwo(n)` et `NkIsAlignedPtr(pointeur, alignement)` testent une puissance de deux et un alignement.

```cpp
nk_uint8 source[8] = {1, 2, 3, 4, 5, 6, 7, 8};
nk_uint8 copie[8];
NkMemCopy(copie, source, sizeof(source));
NkPrintln("copie[0] : {}, copie[7] : {}", static_cast<nk_uint32>(copie[0]), static_cast<nk_uint32>(copie[7]));
```


```cpp
nk_uint8 tampon[8];
NkMemSet(tampon, 0xAB, sizeof(tampon));        // chaque octet vaut 0xAB
NkPrintln("tampon[3] après NkMemSet : 0x{:02X}", static_cast<nk_uint32>(tampon[3]));
NkMemZero(tampon, sizeof(tampon));             // tout à zéro
NkPrintln("tampon[3] après NkMemZero : {}", static_cast<nk_uint32>(tampon[3]));
```


```cpp
NkPrintln("source et copie sont égales : {}", NkMemCompare(source, copie, sizeof(source)) == 0 ? "oui" : "non");
copie[5] = 99;
NkPrintln("après un changement, elles sont égales : {}", NkMemCompare(source, copie, sizeof(source)) == 0 ? "oui" : "non");
```


```cpp
// NkMemMove marche aussi quand la source et la destination se recouvrent : ici on décale de deux cases.
nk_uint8 ligne[6] = {1, 2, 3, 4, 5, 6};
NkMemMove(ligne + 2, ligne, 4);
NkPrintln("après le décalage : {} {} {} {} {} {}", static_cast<nk_uint32>(ligne[0]), static_cast<nk_uint32>(ligne[1]),
          static_cast<nk_uint32>(ligne[2]), static_cast<nk_uint32>(ligne[3]), static_cast<nk_uint32>(ligne[4]),
          static_cast<nk_uint32>(ligne[5]));
```


```cpp
NkPrintln("64 est une puissance de deux : {}", NkIsPowerOfTwo(64) ? "oui" : "non");
NkPrintln("48 est une puissance de deux : {}", NkIsPowerOfTwo(48) ? "oui" : "non");
alignas(16) nk_uint8 aligne[32];
NkPrintln("aligne est aligné sur 16 : {}", NkIsAlignedPtr(aligne, 16) ? "oui" : "non");
NkPrintln("aligne + 1 est aligné sur 16 : {}", NkIsAlignedPtr(aligne + 1, 16) ? "oui" : "non");
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMemory) : copier, remplir et comparer des octets, et tester un alignement.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à outils_memoire.attendu.

#include "NKMemory/NkUtils.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::memory;

int main() {
	nk_uint8 source[8] = {1, 2, 3, 4, 5, 6, 7, 8};
	nk_uint8 copie[8];
	NkMemCopy(copie, source, sizeof(source));
	NkPrintln("copie[0] : {}, copie[7] : {}", static_cast<nk_uint32>(copie[0]), static_cast<nk_uint32>(copie[7]));

	nk_uint8 tampon[8];
	NkMemSet(tampon, 0xAB, sizeof(tampon));        // chaque octet vaut 0xAB
	NkPrintln("tampon[3] après NkMemSet : 0x{:02X}", static_cast<nk_uint32>(tampon[3]));
	NkMemZero(tampon, sizeof(tampon));             // tout à zéro
	NkPrintln("tampon[3] après NkMemZero : {}", static_cast<nk_uint32>(tampon[3]));

	NkPrintln("source et copie sont égales : {}", NkMemCompare(source, copie, sizeof(source)) == 0 ? "oui" : "non");
	copie[5] = 99;
	NkPrintln("après un changement, elles sont égales : {}", NkMemCompare(source, copie, sizeof(source)) == 0 ? "oui" : "non");

	// NkMemMove marche aussi quand la source et la destination se recouvrent : ici on décale de deux cases.
	nk_uint8 ligne[6] = {1, 2, 3, 4, 5, 6};
	NkMemMove(ligne + 2, ligne, 4);
	NkPrintln("après le décalage : {} {} {} {} {} {}", static_cast<nk_uint32>(ligne[0]), static_cast<nk_uint32>(ligne[1]),
	          static_cast<nk_uint32>(ligne[2]), static_cast<nk_uint32>(ligne[3]), static_cast<nk_uint32>(ligne[4]),
	          static_cast<nk_uint32>(ligne[5]));

	NkPrintln("64 est une puissance de deux : {}", NkIsPowerOfTwo(64) ? "oui" : "non");
	NkPrintln("48 est une puissance de deux : {}", NkIsPowerOfTwo(48) ? "oui" : "non");
	alignas(16) nk_uint8 aligne[32];
	NkPrintln("aligne est aligné sur 16 : {}", NkIsAlignedPtr(aligne, 16) ? "oui" : "non");
	NkPrintln("aligne + 1 est aligné sur 16 : {}", NkIsAlignedPtr(aligne + 1, 16) ? "oui" : "non");

	return 0;
}
```

Sortie :

```text
copie[0] : 1, copie[7] : 8
tampon[3] après NkMemSet : 0xAB
tampon[3] après NkMemZero : 0
source et copie sont égales : oui
après un changement, elles sont égales : non
après le décalage : 1 2 1 2 3 4
64 est une puissance de deux : oui
48 est une puissance de deux : non
aligne est aligné sur 16 : oui
aligne + 1 est aligné sur 16 : non
```


## Compter la mémoire : NkMemorySystem

[[NkMemorySystem]] est un système unique pour tout le programme. Tu l'atteins par `NK_MEMORY_SYSTEM`. Il compte chaque allocation faite par les macros `NK_MEM_*`, et sait dire lesquelles n'ont pas été rendues.

- `NK_MEM_NEW(T, arguments)` et `NK_MEM_DELETE(pointeur)` : comme `new` et `delete`.
- `NK_MEM_NEW_ARRAY(T, nombre)` et `NK_MEM_DELETE_ARRAY(pointeur)` : pour un tableau.
- `NK_MEM_ALLOC(octets)` et `NK_MEM_FREE(pointeur)` : comme `malloc` et `free`.
- `NK_MEMORY_SYSTEM.Initialize()` démarre le système (il démarre aussi tout seul à la première allocation).
- `NK_MEMORY_SYSTEM.GetStats()` rend un [[NkMemoryStats]] : `liveBytes` (octets vivants), `peakBytes` (le pic), `liveAllocations` (allocations vivantes) et `totalAllocations`.
- `NK_MEMORY_SYSTEM.DumpLeaks()` écrit la liste des allocations jamais rendues, avec le fichier et la ligne de chacune. `Shutdown(true)` fait pareil à l'arrêt.

```cpp
const NkMemoryStats avant = NK_MEMORY_SYSTEM.GetStats();

Monstre *m = NK_MEM_NEW(Monstre, 50); // comme new, mais l'allocation est comptée
void *tampon = NK_MEM_ALLOC(256);     // comme malloc, mais comptée aussi
NkPrintln("vie du monstre : {}", m->vie);

const NkMemoryStats pendant = NK_MEMORY_SYSTEM.GetStats();
NkPrintln("allocations vivantes en plus : {}", pendant.liveAllocations - avant.liveAllocations);
NkPrintln("au moins 256 octets en plus : {}", (pendant.liveBytes - avant.liveBytes) >= 256 ? "oui" : "non");
```


```cpp
NK_MEM_FREE(tampon);
NK_MEM_DELETE(m);
const NkMemoryStats apres = NK_MEMORY_SYSTEM.GetStats();
NkPrintln("allocations vivantes après avoir tout rendu : {}", apres.liveAllocations - avant.liveAllocations);
NkPrintln("le pic est au moins celui de la période : {}", apres.peakBytes >= pendant.liveBytes ? "oui" : "non");
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMemory) : compter la mémoire utilisée avec NkMemorySystem et les macros NK_MEM_*.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à suivi_memoire.attendu.

#include "NKMemory/NKMemory.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::memory;

struct Monstre {
	nk_int32 vie;
	explicit Monstre(nk_int32 v) : vie(v) {
	}
};

int main() {
	NK_MEMORY_SYSTEM.Initialize();

	const NkMemoryStats avant = NK_MEMORY_SYSTEM.GetStats();

	Monstre *m = NK_MEM_NEW(Monstre, 50); // comme new, mais l'allocation est comptée
	void *tampon = NK_MEM_ALLOC(256);     // comme malloc, mais comptée aussi
	NkPrintln("vie du monstre : {}", m->vie);

	const NkMemoryStats pendant = NK_MEMORY_SYSTEM.GetStats();
	NkPrintln("allocations vivantes en plus : {}", pendant.liveAllocations - avant.liveAllocations);
	NkPrintln("au moins 256 octets en plus : {}", (pendant.liveBytes - avant.liveBytes) >= 256 ? "oui" : "non");

	NK_MEM_FREE(tampon);
	NK_MEM_DELETE(m);
	const NkMemoryStats apres = NK_MEMORY_SYSTEM.GetStats();
	NkPrintln("allocations vivantes après avoir tout rendu : {}", apres.liveAllocations - avant.liveAllocations);
	NkPrintln("le pic est au moins celui de la période : {}", apres.peakBytes >= pendant.liveBytes ? "oui" : "non");

	return 0;
}
```

Sortie :

```text
vie du monstre : 50
allocations vivantes en plus : 2
au moins 256 octets en plus : oui
allocations vivantes après avoir tout rendu : 0
le pic est au moins celui de la période : oui
```


> [!attention] Une allocation par new n'est pas comptée
> Seules les allocations faites par `NK_MEM_*` (ou par un allocateur du suivi) sont comptées. Un `new` ordinaire reste invisible pour [[NkMemorySystem]].

## Pour aller plus loin

NKMemory contient aussi un ramasse-miettes ([[NkGarbageCollector]]), un suivi par catégories avec budgets, un profileur d'allocations, des tables de hachage de pointeurs et un allocateur à plusieurs niveaux. Ils sont dans la référence.

- Le tutoriel [Ton premier programme avec NKMemory](@/apprendre/nkmemory-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKMemory](@/guides/exemples-nkmemory).
- La [référence de NKMemory](@/reference/foundation/nkmemory) liste chaque type et chaque fonction, avec sa signature.
