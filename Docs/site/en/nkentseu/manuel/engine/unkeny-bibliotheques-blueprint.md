---
titre: Unkeny: Blueprint function libraries
resume: A Blueprint with only functions and no event is a library: other Blueprints inherit from it through the Parent Class (like UKOutils in UKBlob). A function has at most 256 registers: split it into named functions. A renamed node is redirected to its new name when opened. Containers (array, map, set) are explained here too.
ordre: 58
menu: Blueprint libraries
rubrique: scripts
cles: unkeny blueprint library functions function library no event parent class inherit ukoutils ukblob registers 256 too many registers split redirect core redirects rename string to int or default array map set container index key
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Blueprint function libraries

This page teaches you to write a calculation once and reuse it in several Blueprints, and to keep several values in one variable.

A **library** is a Blueprint that contains only **functions** (calculations that other Blueprints can call). To **inherit** from a Blueprint is to take over its functions.

When two Blueprints need the same calculation (a blend of two values, a sine, a score text), you do not copy it: you
write it ONCE in a function LIBRARY, like Unreal's Blueprint Function Library.

The editor is in French: the panel and field names below are quoted as you see them, with their meaning.

## A Blueprint without an event

A Blueprint whose "Mon Blueprint" panel (My Blueprint) has only "Fonctions" (Functions), and no "Événement" (Event)
node, compiles: it is a library. The UKBlob sample game has one, UKOutils: Melange, Sin, the thousands text... without
a single event.

A Blueprint with neither an event nor a function is still refused, with this message:
`aucun événement : un Blueprint commence par un nœud « Événement » (une bibliothèque, elle, n'a que des fonctions)`
(no event: a Blueprint starts with an Event node; a library has only functions).

Its variables are still allowed: our format has no function-local variables yet, and UKOutils uses its own as
working variables. They count together with those of the Blueprint that inherits from it, on the same entity.

## Using it: the Parent Class

For a Blueprint to call the library's functions, it INHERITS from it. In "Réglages de classe" (Class Settings), write
the library's path in the "Classe parente" (Parent Class) field (for example `Contenu/Scripts/Outils.nkbp`); the note
below then says what it inherits from ("Hérite de ..."). The library's functions appear on right-click, like your
own. In UKBlob, Titre and Niveau inherit from UKOutils this way. An empty field: the Blueprint inherits from Script 2D
(NkScript2D).

![The UsageBibliotheque Blueprint calls « Melange » (Mix), a function of UKOutils: its inputs a, b, t and its output r are on the node.](images/unkeny-biblio-appel-melange.webp)

## Arrays, maps and sets

One variable can hold several values. A Blueprint knows three kinds of containers, like Array, Map and Set in Unreal.

| Container | What it holds | Variable type | Palette category |
| --- | --- | --- | --- |
| Array | values in order, numbered from 0 (the index) | `tableau entier` | Array |
| Map | key and value pairs (one value per key) | `dictionnaire entier entier` | Map |
| Set | values without duplicates | `ensemble entier` | Set |

![The variables of the Conteneurs Blueprint: « scores » is an array, « prix » a dictionary, « vus » a set.](images/unkeny-biblio-variables-conteneurs.webp)

The nodes use Unreal's names: Add, Get, Find, Contains, Remove, Length. The type follows in brackets, for example
"Add (Integer)".

**An array.** A variable `scores` of type `tableau entier`. Add 4, then Add 5, then Add 6. Get at index 1 returns 5.
Length returns 3.

![The « Add (Integer) » node adds a value to the array « scores »: here 4, then 5.](images/unkeny-biblio-noeud-tableau.webp)

**A map.** A variable `prices` of type `dictionnaire entier entier`. Add (Map) with key 2 and value 20. Find (Map) with
key 2 returns 20, and "trouvé" (found) is true. With key 7, which is missing, it returns 0 and "trouvé" is false.

**A set.** A variable `seen` of type `ensemble entier`. Add (Set) 5, then 5 again: Length (Set) returns 1, because a set
keeps no duplicates. Contains (Set) 5 returns true.

### A node whose result nobody reads does nothing

Get, Find, Contains and Length are pure nodes: they have no execution wire and only run when another node reads
their result. So connect their output somewhere (a variable, a Branch, a Print String).

### Three rules that surprise you when you come from C++

A data node is read when you use it, not where you placed it. In a Blueprint written as text,
`$x = element $t 0`, then `poser $t 0 5`, then a Print String of `$x` shows 5: the element is read again after
`poser` ("set"). To keep the value from before, freeze it in a variable (`ecrire avant $x`, before `poser`) and read
that variable afterwards.

A function is declared before it is called: write `fonction Charger $n entier` above the first call to `Charger`,
otherwise writing the Blueprint refuses that call.

`entier()` rounds down: `entier(-2.5)` is -3, whereas C++ (`static_cast<int>`) truncates towards zero and gives -2.
To truncate towards zero as in C++, use `natif unkeny.conv.reel_entier` (To Int (Float, Truncate)). Both agree on a
positive number; they differ as soon as it is negative, a coordinate below zero for example.

### A mistake does not stop the game

An index outside the array, or a missing key, returns 0 and "trouvé" is false: the script goes on. The Journal says
so, with the size of the container ("taille"). Each message is written only once per entity, even if the node runs
every frame. The Journal speaks French:

```text
[script] Inventaire sur « Heros » : indice 50 hors du tableau (taille 3) (le script continue)
[script] Inventaire sur « Heros » : clé 7 absente du dictionnaire (taille 3) (le script continue)
```

"indice 50 hors du tableau" means "index 50 is outside the array"; "clé 7 absente du dictionnaire" means "key 7 is
missing from the map"; "le script continue" means "the script goes on".

## Going further

Data tables, which keep the numbers out of the functions, have their own page:
[data tables](@/manuel/engine/unkeny-tables-de-donnees).

### The library function, without an instance

The "Mon Blueprint" panel also has a "Bibliothèques de fonctions" (Function Libraries) section ("+ Ajouter", then
"Bibliothèques de fonctions"). A function stored there has NO instance, as in a Blueprint Function Library:

- it reads and writes no class variable, and uses neither "soi" (self) nor an event dispatcher;
- it calls only other library functions.

Otherwise compiling says so: `la fonction de bibliothèque « Angle » n'a pas d'instance : ni variable de la classe,
ni « soi », ni répartiteur` (the library function has no instance: no class variable, no self, no dispatcher). It is
the right place for a pure calculation (an angle, a distance) that any Blueprint can call without assuming anything
about its entity.

### 256 registers per function: split into functions

The Blueprint machine gives each function at most 256 registers (one register per intermediate value). A function
that is too long is refused, with its name and its count:
`trop de registres (fonction « Sin » : 320 registres, 256 au plus) : coupe-la en fonctions (des fonctions nommées,
chacune sous la limite)` (too many registers; split it into named functions, each under the limit).

The limit does not move (the format is shared with Noge). The answer is the one Unreal recommends: split the function
into NAMED functions, each with its own registers. It is also easier to read. UKOutils did it for Sin: in one piece it
needed 320 registers; it became SinTours (remove the full turns), SinUnTour (bring back between minus pi and pi), then
the series. The same calculations in the same order: the same numbers.

### Redirects: a renamed node still opens

When an Unkeny node changes its name, your existing Blueprints do not break: like Unreal's Core Redirects, Unkeny
keeps an "old name, new name" table. On opening, a node with the old name takes its new name and label; saving writes
the new name. An already compiled game that calls the old name is redirected the same way when it loads. A line is
added for each renaming, and none is ever removed.

| Old node | New node | Why |
| --- | --- | --- |
| String To Int (`unkeny.texte.vers_entier`) | String To Int Or Default (`unkeny.texte.vers_entier_ou_defaut`) | a `défaut` (default) input and a `réussi` (succeeded) output |
| String To Float (`unkeny.texte.vers_reel`) | String To Float Or Default (`unkeny.texte.vers_reel_ou_defaut`) | the same for a float |
