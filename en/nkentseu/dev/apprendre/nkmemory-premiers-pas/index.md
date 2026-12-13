# Your first program with NKMemory

In five steps, you let a pointer free your memory, you share an object, you choose an allocator, you copy bytes and you count the memory in use.


All the code in this tutorial is real: these are programs from `Docs/exemples/`, built and run every time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKMemory to the list:

```jenga
with project("MyFirstProgram"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Step 1: a pointer that frees by itself

Here is a class that says when it is created and when it is destroyed:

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


With a [[NkUniquePtr]], it is destroyed at the end of the block. You never write `delete`.

```cpp
NkPrintln("entrée dans le bloc");
{
	NkUniquePtr<Ressource> r = NkMakeUnique<Ressource>(1);
	NkPrintln("  numéro lu par ->  : {}", r->Numero());
	NkPrintln("  valide : {}", r.IsValid() ? "oui" : "non");
} // r est détruit ici : la Ressource est libérée sans que tu écrives delete
NkPrintln("sortie du bloc");
```


## Step 2: give the object to someone else

A [[NkUniquePtr]] cannot be copied: it is moved.

```cpp
// Un NkUniquePtr ne se copie pas : il se déplace. Le nouveau propriétaire prend la ressource.
NkUniquePtr<Ressource> premier = NkMakeUnique<Ressource>(2);
NkUniquePtr<Ressource> second = static_cast<NkUniquePtr<Ressource> &&>(premier);
NkPrintln("premier est vide après le déplacement : {}", premier.IsValid() ? "non" : "oui");
NkPrintln("second possède la ressource {}", second->Numero());
```


## Step 3: share an object

When several parts of the program use the same object, take a [[NkSharedPtr]]. The object is destroyed when the last owner leaves.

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


## Step 4: choose an allocator

A [[NkLinearAllocator]] gives memory one block after another, and gives it all back at once with `Reset()`.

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


> [!attention] Test the result
> When there is no room, `Allocate` returns `nullptr`.

```cpp
// Quand la place manque, Allocate rend nullptr : teste toujours le résultat.
void *trop = image.Allocate(5000);
NkPrintln("bloc de 5000 octets dans 1024 : {}", trop == nullptr ? "refusé (nullptr)" : "accordé");
```


## Step 5: count the memory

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


## What next

- Read [NKMemory: memory, its owners and its allocators](@/manuel/foundation/nkmemory) for pools, arenas, byte functions and pitfalls.
- All the complete examples are in [The NKMemory examples](@/guides/exemples-nkmemory).
