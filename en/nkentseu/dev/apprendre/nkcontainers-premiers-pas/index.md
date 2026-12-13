# Your first program with NKContainers

In six steps, you store numbers in a vector, you search by name in a table, you remove duplicates, you handle queues, you work with text and you format what you write.


All the code in this tutorial is real: these are programs from `Docs/exemples/`, built and run every time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKContainers to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKContainers", "NKMemory", "NKCore", "NKPlatform"])
```

## Step 1: a vector

A [[NkVector]] is a list of values that grows when you add. `PushBack` adds at the end.

```cpp
NkVector<nk_int32> notes;       // vide au départ
notes.PushBack(12);             // ajoute à la fin
notes.PushBack(15);
notes.PushBack(9);
Afficher("après trois PushBack", notes);

NkVector<nk_int32> liste = {4, 8, 15, 16, 23, 42}; // avec des valeurs de départ
Afficher("liste de départ", liste);
```


Read an element with `[number]` (the first one has number 0), or with `At(number)` which checks the number.

```cpp
NkPrintln("premier : {}, dernier : {}", liste.Front(), liste.Back());
NkPrintln("liste[2] vaut {}", liste[2]);        // sans vérification (plus rapide)
NkPrintln("liste.At(3) vaut {}", liste.At(3));  // avec vérification des bornes
NkPrintln("vide : {}", liste.IsEmpty() ? "oui" : "non");
```


## Step 2: insert, remove, search

```cpp
liste.Insert(liste.Begin() + 1, 5);  // insère 5 à la position 1
Afficher("après Insert", liste);
liste.Erase(liste.Begin());          // retire le premier élément
Afficher("après Erase", liste);
liste.PopBack();                     // retire le dernier
Afficher("après PopBack", liste);
liste.RemoveAt(2);                   // retire l'élément à la position 2
Afficher("après RemoveAt(2)", liste);
```


```cpp
NkPrintln("Contains(16) : {}", liste.Contains(16) ? "oui" : "non");
NkPrintln("Contains(99) : {}", liste.Contains(99) ? "oui" : "non");
NkPrintln("IndexOf(16) : {}", static_cast<nk_int64>(liste.IndexOf(16)));
NkVector<nk_int32>::Iterator trouve = liste.Find(23);
if (trouve != liste.End()) {
	NkPrintln("Find(23) a trouvé {}", *trouve);
}
```


## Step 3: search by name with a table

A [[NkHashMap]] links a key (here a name) to a value (here a score).

```cpp
// NkHashMap : cherche une clé très vite. L'ordre de parcours n'est PAS défini.
NkHashMap<NkString, nk_int32> scores;
scores.Insert("alice", 12);
scores.Insert("bruno", 15);
scores["chloe"] = 9;                  // operator[] crée l'entrée si elle manque
NkPrintln("taille : {}", scores.Size());
NkPrintln("contient bruno : {}", scores.Contains("bruno") ? "oui" : "non");
NkPrintln("contient david : {}", scores.Contains("david") ? "oui" : "non");

scores.Insert("alice", 14);           // clé déjà présente : la valeur est remplacée
NkPrintln("alice vaut maintenant {}", scores.At("alice"));
```


When you are not sure that the key exists, `Find` returns a pointer, or `nullptr` if it is missing.

```cpp
// Find rend un pointeur sur la valeur, ou nullptr si la clé manque.
nk_int32 *trouve = scores.Find("chloe");
if (trouve != nullptr) {
	NkPrintln("chloe : {}", *trouve);
	*trouve = 10;                     // on peut modifier la valeur par ce pointeur
}
NkPrintln("david trouvé : {}", scores.Find("david") != nullptr ? "oui" : "non");

// TryGet copie la valeur dans une variable et dit si la clé existait.
nk_int32 lu = 0;
if (scores.TryGet("bruno", lu)) {
	NkPrintln("bruno : {}", lu);
}
NkPrintln("Erase(bruno) : {}", scores.Erase("bruno") ? "retiré" : "absent");
NkPrintln("Erase(bruno) encore : {}", scores.Erase("bruno") ? "retiré" : "absent");
```


## Step 4: remove duplicates with a set

A [[NkSet]] refuses a value it already has, and is visited in increasing order.

```cpp
NkSet<nk_int32> ensemble;
NkPrintln("Insert(5) : {}", ensemble.Insert(5) ? "ajouté" : "déjà là");
NkPrintln("Insert(2) : {}", ensemble.Insert(2) ? "ajouté" : "déjà là");
NkPrintln("Insert(8) : {}", ensemble.Insert(8) ? "ajouté" : "déjà là");
NkPrintln("Insert(5) : {}", ensemble.Insert(5) ? "ajouté" : "déjà là");  // un doublon est refusé
NkPrintln("taille : {}", ensemble.Size());
```


```cpp
// Le parcours donne les éléments dans l'ordre croissant.
NkString texte;
for (nk_int32 valeur : ensemble) {
	texte += NkFormat("{} ", valeur);
}
NkPrintln("éléments : {}", texte);
```


## Step 5: a queue and a stack

A queue serves in the order of arrival. A stack serves in the opposite order.

```cpp
// Une file : le premier arrivé est le premier sorti.
NkQueue<nk_int32> file;
file.Push(10);
file.Push(20);
file.Push(30);
NkPrintln("devant : {}, derrière : {}", file.Front(), file.Back());
while (!file.Empty()) {
	NkPrintln("  sert {}", file.Front());
	file.Pop();
}
```


```cpp
// Une pile : le dernier arrivé est le premier sorti.
NkStack<nk_int32> pile;
pile.Push(1);
pile.Push(2);
pile.Push(3);
NkPrintln("sommet : {}, taille : {}", pile.Top(), pile.Size());
while (!pile.Empty()) {
	NkPrintln("  dépile {}", pile.Top());
	pile.Pop();  // Pop retire le sommet et ne rend rien
}
```


## Step 6: text

A [[NkString]] is joined with `+`, searched with `Contains` and `Find`, and formatted with `NkFormat`.

```cpp
NkString nom = "Nkentseu";
NkString phrase = nom + " est un moteur";   // + colle deux chaînes
phrase += " de jeu";                        // += ajoute à la fin
phrase.Append('.');                         // Append ajoute du texte ou un caractère
NkPrintln("{}", phrase);
NkPrintln("longueur : {}, vide : {}", phrase.Length(), phrase.Empty() ? "oui" : "non");
NkPrintln("premier caractère : {}, dernier : {}", phrase.Front(), phrase.Back());
```


```cpp
NkString texte = "un chat, un chien, un cheval";
NkPrintln("Contains(chien) : {}", texte.Contains("chien") ? "oui" : "non");
NkPrintln("StartsWith(un) : {}", texte.StartsWith("un") ? "oui" : "non");
NkPrintln("EndsWith(cheval) : {}", texte.EndsWith("cheval") ? "oui" : "non");
NkPrintln("Find(chien) rend la position {}", texte.Find("chien"));
NkPrintln("RFind(un) rend la position {}", texte.RFind("un"));
NkPrintln("Find(zèbre) rend npos : {}", texte.Find("zèbre") == NkString::npos ? "oui" : "non");
NkPrintln("SubStr(3, 4) : {}", texte.SubStr(3, 4));
```


```cpp
// Chaque {} reçoit une valeur, dans l'ordre. NkFormat rend une NkString.
NkString ligne = NkFormat("{} a {} ans et mesure {} m", "Aline", 30, 1.7);
NkPrintln("{}", ligne);
NkPrintln("{0} {1} {0}", "a", "b");   // {0} et {1} choisissent la valeur par son numéro
```


## And now

- Read [NKContainers: containers, strings and printing](@/manuel/foundation/nkcontainers) for the lists, the ring, the pairs, the tuples and the traps.
- All the complete examples are in [The NKContainers examples](@/guides/exemples-nkcontainers).
