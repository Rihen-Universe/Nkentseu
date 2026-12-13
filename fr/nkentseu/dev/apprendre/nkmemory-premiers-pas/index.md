# Ton premier programme avec NKMemory

En cinq étapes, tu laisses un pointeur libérer ta mémoire, tu partages un objet, tu choisis un allocateur, tu copies des octets et tu comptes la mémoire utilisée.


Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKMemory à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : un pointeur qui libère tout seul

Voici une classe qui dit quand elle est créée et quand elle est détruite :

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


Avec un [[NkUniquePtr]], elle est détruite à la fin du bloc. Tu n'écris jamais `delete`.

```cpp
NkPrintln("entrée dans le bloc");
{
	NkUniquePtr<Ressource> r = NkMakeUnique<Ressource>(1);
	NkPrintln("  numéro lu par ->  : {}", r->Numero());
	NkPrintln("  valide : {}", r.IsValid() ? "oui" : "non");
} // r est détruit ici : la Ressource est libérée sans que tu écrives delete
NkPrintln("sortie du bloc");
```


## Étape 2 : donner l'objet à quelqu'un d'autre

Un [[NkUniquePtr]] ne se copie pas : il se déplace.

```cpp
// Un NkUniquePtr ne se copie pas : il se déplace. Le nouveau propriétaire prend la ressource.
NkUniquePtr<Ressource> premier = NkMakeUnique<Ressource>(2);
NkUniquePtr<Ressource> second = static_cast<NkUniquePtr<Ressource> &&>(premier);
NkPrintln("premier est vide après le déplacement : {}", premier.IsValid() ? "non" : "oui");
NkPrintln("second possède la ressource {}", second->Numero());
```


## Étape 3 : partager un objet

Quand plusieurs parties du programme se servent du même objet, prends un [[NkSharedPtr]]. L'objet est détruit quand le dernier propriétaire part.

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


## Étape 4 : choisir un allocateur

Un [[NkLinearAllocator]] donne de la mémoire à la suite, et la rend tout d'un coup avec `Reset()`.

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


> [!attention] Teste le résultat
> Quand la place manque, `Allocate` rend `nullptr`.

```cpp
// Quand la place manque, Allocate rend nullptr : teste toujours le résultat.
void *trop = image.Allocate(5000);
NkPrintln("bloc de 5000 octets dans 1024 : {}", trop == nullptr ? "refusé (nullptr)" : "accordé");
```


## Étape 5 : compter la mémoire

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


## Et maintenant

- Lis [NKMemory : la mémoire, ses propriétaires et ses allocateurs](@/manuel/foundation/nkmemory) pour les pools, les arènes, les fonctions sur les octets et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKMemory](@/guides/exemples-nkmemory).
