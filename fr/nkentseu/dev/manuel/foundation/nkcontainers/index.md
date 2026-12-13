# NKContainers : les conteneurs, les chaînes et l'affichage

Des tableaux qui grandissent, des listes, des tables, des ensembles, des piles et des files, une chaîne de caractères et un formatage de texte. Tout ce qu'il faut pour ranger des données et les écrire.


## À quoi il sert

Un programme range des données : des notes, des noms, des objets de jeu. NKContainers te donne les boîtes pour les ranger, et les outils pour écrire du texte.

Tu y trouves cinq familles.

- **Les séquences.** [[NkVector]] est un tableau qui grandit. [[NkArray]] est un tableau de taille fixe. [[NkList]], [[NkDoubleList]] et [[NkDeque]] sont des listes.
- **Les tables et les ensembles.** [[NkHashMap]] et [[NkMap]] associent une clé à une valeur. [[NkSet]] garde des valeurs sans doublon.
- **Les piles et les files.** [[NkStack]], [[NkQueue]], [[NkPriorityQueue]] et [[NkRingBuffer]].
- **Les groupes de valeurs.** [[NkPair]] groupe deux valeurs, `NkTuple` en groupe autant que tu veux.
- **Le texte.** [[NkString]] est la chaîne de caractères, [[NkStringView]] la regarde sans la copier, [[NkStringBuilder]] l'assemble morceau par morceau. `NkFormat` et `NkPrintln` mettent des valeurs dans un texte et l'écrivent.

Ces conteneurs remplacent ceux de la bibliothèque standard. Dans le code Nkentseu, tu n'utilises que ceux-là.

## Quand l'utiliser

- Tu as une liste de choses dont tu ne connais pas le nombre à l'avance : [[NkVector]]. C'est le bon choix par défaut.
- Le nombre est connu et ne change jamais : [[NkArray]].
- Tu cherches une valeur par son nom ou son numéro d'identifiant : [[NkHashMap]] (le plus rapide) ou [[NkMap]] (garde les clés triées).
- Tu veux savoir si une valeur est déjà connue : [[NkSet]].
- Tu traites des choses dans l'ordre d'arrivée : [[NkQueue]]. Dans l'ordre inverse : [[NkStack]]. Les plus importantes d'abord : [[NkPriorityQueue]].
- Tu gardes les N dernières valeurs (les dernières mesures, un historique) : [[NkRingBuffer]].

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKContainers"])
```

Dans un fichier C++, inclus ce dont tu as besoin :

```cpp fragment
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/CacheFriendly/NkArray.h"
#include "NKContainers/CacheFriendly/NkRingBuffer.h"
#include "NKContainers/Sequential/NkList.h"
#include "NKContainers/Sequential/NkDoubleList.h"
#include "NKContainers/Sequential/NkDeque.h"
#include "NKContainers/Associative/NkHashMap.h"
#include "NKContainers/Associative/NkMap.h"
#include "NKContainers/Associative/NkSet.h"
#include "NKContainers/Associative/NkPriorityQueue.h"
#include "NKContainers/Adapters/NkStack.h"
#include "NKContainers/Adapters/NkQueue.h"
#include "NKContainers/Heterogeneous/NkPair.h"
#include "NKContainers/Heterogeneous/NkTuple.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"       // NkPrint, NkPrintln et NkFormat

using namespace nkentseu;   // tous les noms de NKContainers vivent dans nkentseu
```

> [!attention] Les noms commencent par une majuscule
> Les méthodes s'écrivent `PushBack`, `Size`, `Empty`, pas `push_back`, `size`. Les noms en minuscules existent seulement pour `begin()` et `end()`, que la boucle `for (x : conteneur)` utilise.

## NkVector : le tableau qui grandit

Un [[NkVector]] range ses éléments les uns après les autres en mémoire. Il grandit tout seul quand tu ajoutes. Tu écris `NkVector<type>`.

```cpp
NkVector<nk_int32> notes;       // vide au départ
notes.PushBack(12);             // ajoute à la fin
notes.PushBack(15);
notes.PushBack(9);
Afficher("après trois PushBack", notes);

NkVector<nk_int32> liste = {4, 8, 15, 16, 23, 42}; // avec des valeurs de départ
Afficher("liste de départ", liste);
```


Pour lire un élément, tu as deux façons. `v[i]` est la plus rapide, mais ne vérifie pas le numéro. `v.At(i)` vérifie. `Front()` donne le premier, `Back()` le dernier.

```cpp
NkPrintln("premier : {}, dernier : {}", liste.Front(), liste.Back());
NkPrintln("liste[2] vaut {}", liste[2]);        // sans vérification (plus rapide)
NkPrintln("liste.At(3) vaut {}", liste.At(3));  // avec vérification des bornes
NkPrintln("vide : {}", liste.IsEmpty() ? "oui" : "non");
```


Pour changer le contenu :

- `PushBack(valeur)` ajoute à la fin, `PopBack()` retire le dernier.
- `Insert(position, valeur)` insère avant la position. La position est un itérateur : `v.Begin() + 1`.
- `Erase(position)` retire un élément. `RemoveAt(numéro)` fait pareil avec un numéro.
- `Clear()` retire tout.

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


Pour chercher, `Contains(valeur)` dit oui ou non, `IndexOf(valeur)` donne le numéro (ou une valeur énorme si elle manque) et `Find(valeur)` donne un itérateur (ou `End()` si elle manque).

```cpp
NkPrintln("Contains(16) : {}", liste.Contains(16) ? "oui" : "non");
NkPrintln("Contains(99) : {}", liste.Contains(99) ? "oui" : "non");
NkPrintln("IndexOf(16) : {}", static_cast<nk_int64>(liste.IndexOf(16)));
NkVector<nk_int32>::Iterator trouve = liste.Find(23);
if (trouve != liste.End()) {
	NkPrintln("Find(23) a trouvé {}", *trouve);
}
```


> [!attention] IndexOf et l'absence
> Quand la valeur manque, `IndexOf` rend le plus grand nombre possible (le type est non signé). Tu le vois comme `-1` si tu le convertis en nombre signé. Teste avec `Contains` d'abord, ou compare avec `static_cast<NkVector<T>::SizeType>(-1)`.

Pour parcourir tous les éléments, la boucle `for` suffit :

```cpp
nk_int32 somme = 0;
for (nk_int32 valeur : liste) {
	somme += valeur;
}
NkPrintln("somme des éléments : {}", somme);
```


Un vecteur a une taille (`Size()`, le nombre d'éléments) et une capacité (`Capacity()`, la place déjà réservée). Quand la capacité est pleine, il réserve plus de place et recopie tout : c'est coûteux. Si tu sais combien d'éléments viendront, appelle `Reserve(nombre)` avant.

```cpp
NkVector<nk_int32> grand;
grand.Reserve(100);                  // réserve la place d'un coup : pas de recopie ensuite
NkPrintln("après Reserve(100) : taille {}, capacité >= 100 : {}", grand.Size(), grand.Capacity() >= 100 ? "oui" : "non");
grand.Resize(5, 7);                  // 5 éléments, tous égaux à 7
Afficher("après Resize(5, 7)", grand);
grand.Clear();                       // retire tout, garde la mémoire
NkPrintln("après Clear : taille {}, capacité >= 100 : {}", grand.Size(), grand.Capacity() >= 100 ? "oui" : "non");
```


Copier un vecteur copie tous ses éléments. Les deux vecteurs sont ensuite indépendants.

```cpp
NkVector<nk_int32> original = {1, 2, 3};
NkVector<nk_int32> copie = original;  // copie complète : deux vecteurs indépendants
copie.PushBack(4);
Afficher("original", original);
Afficher("copie", copie);
NkPrintln("égaux : {}", original == copie ? "oui" : "non");
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKContainers) : NkVector, le tableau qui grandit.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à vecteur.attendu.

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

// Écrit tout le contenu d'un vecteur d'entiers sur une ligne.
static void Afficher(const char *titre, const NkVector<nk_int32> &v) {
	NkString ligne = NkFormat("{} (taille {}) :", titre, v.Size());
	for (nk_size i = 0; i < v.Size(); ++i) {
		ligne += NkFormat(" {}", v[i]);
	}
	NkPrintln("{}", ligne);
}

int main() {
	NkVector<nk_int32> notes;       // vide au départ
	notes.PushBack(12);             // ajoute à la fin
	notes.PushBack(15);
	notes.PushBack(9);
	Afficher("après trois PushBack", notes);

	NkVector<nk_int32> liste = {4, 8, 15, 16, 23, 42}; // avec des valeurs de départ
	Afficher("liste de départ", liste);

	NkPrintln("premier : {}, dernier : {}", liste.Front(), liste.Back());
	NkPrintln("liste[2] vaut {}", liste[2]);        // sans vérification (plus rapide)
	NkPrintln("liste.At(3) vaut {}", liste.At(3));  // avec vérification des bornes
	NkPrintln("vide : {}", liste.IsEmpty() ? "oui" : "non");

	liste.Insert(liste.Begin() + 1, 5);  // insère 5 à la position 1
	Afficher("après Insert", liste);
	liste.Erase(liste.Begin());          // retire le premier élément
	Afficher("après Erase", liste);
	liste.PopBack();                     // retire le dernier
	Afficher("après PopBack", liste);
	liste.RemoveAt(2);                   // retire l'élément à la position 2
	Afficher("après RemoveAt(2)", liste);

	NkPrintln("Contains(16) : {}", liste.Contains(16) ? "oui" : "non");
	NkPrintln("Contains(99) : {}", liste.Contains(99) ? "oui" : "non");
	NkPrintln("IndexOf(16) : {}", static_cast<nk_int64>(liste.IndexOf(16)));
	NkVector<nk_int32>::Iterator trouve = liste.Find(23);
	if (trouve != liste.End()) {
		NkPrintln("Find(23) a trouvé {}", *trouve);
	}

	nk_int32 somme = 0;
	for (nk_int32 valeur : liste) {
		somme += valeur;
	}
	NkPrintln("somme des éléments : {}", somme);

	NkVector<nk_int32> grand;
	grand.Reserve(100);                  // réserve la place d'un coup : pas de recopie ensuite
	NkPrintln("après Reserve(100) : taille {}, capacité >= 100 : {}", grand.Size(), grand.Capacity() >= 100 ? "oui" : "non");
	grand.Resize(5, 7);                  // 5 éléments, tous égaux à 7
	Afficher("après Resize(5, 7)", grand);
	grand.Clear();                       // retire tout, garde la mémoire
	NkPrintln("après Clear : taille {}, capacité >= 100 : {}", grand.Size(), grand.Capacity() >= 100 ? "oui" : "non");

	NkVector<nk_int32> original = {1, 2, 3};
	NkVector<nk_int32> copie = original;  // copie complète : deux vecteurs indépendants
	copie.PushBack(4);
	Afficher("original", original);
	Afficher("copie", copie);
	NkPrintln("égaux : {}", original == copie ? "oui" : "non");

	return 0;
}
```

Sortie :

```text
après trois PushBack (taille 3) : 12 15 9
liste de départ (taille 6) : 4 8 15 16 23 42
premier : 4, dernier : 42
liste[2] vaut 15
liste.At(3) vaut 16
vide : non
après Insert (taille 7) : 4 5 8 15 16 23 42
après Erase (taille 6) : 5 8 15 16 23 42
après PopBack (taille 5) : 5 8 15 16 23
après RemoveAt(2) (taille 4) : 5 8 16 23
Contains(16) : oui
Contains(99) : non
IndexOf(16) : 2
Find(23) a trouvé 23
somme des éléments : 52
après Reserve(100) : taille 0, capacité >= 100 : oui
après Resize(5, 7) (taille 5) : 7 7 7 7 7
après Clear : taille 0, capacité >= 100 : oui
original (taille 3) : 1 2 3
copie (taille 4) : 1 2 3 4
égaux : non
```


> [!attention] Les itérateurs se périment
> Après un `PushBack`, un `Insert` ou un `Reserve` qui agrandit le vecteur, les itérateurs et les pointeurs que tu avais pris sur ses éléments ne sont plus valables. Reprends-les après.

> [!attention] Un numéro hors limites
> `v[i]` avec un numéro trop grand est une faute de programme (une assertion en Debug, rien de vérifié en Release). `v.At(i)` signale l'erreur : par une exception si ton projet les active, sinon par une assertion. Dans les deux cas, ne compte pas dessus pour un cas normal.

## NkArray : la taille fixe

Un [[NkArray]] a une taille connue à la compilation, écrite dans son type : `NkArray<nk_int32, 4>`. Il ne grandit jamais et n'alloue rien. Tu l'initialises avec des accolades.

```cpp
// La taille fait partie du type : NkArray<nk_int32, 4> a toujours 4 éléments.
NkArray<nk_int32, 4> cases = {10, 20, 30, 40};
NkPrintln("taille : {}", cases.Size());
NkPrintln("cases[0] = {}, cases.At(3) = {}", cases[0], cases.At(3));
NkPrintln("premier = {}, dernier = {}", cases.Front(), cases.Back());

cases.Fill(7);  // met la même valeur partout
nk_int32 somme = 0;
for (nk_int32 valeur : cases) {
	somme += valeur;
}
NkPrintln("après Fill(7), la somme vaut {}", somme);
```


Ses méthodes : `Size()`, `Empty()`, `At(i)`, `[i]`, `Front()`, `Back()`, `Data()`, `Fill(valeur)`, `Swap(autre)`.

## NkRingBuffer : l'anneau

Un [[NkRingBuffer]] a une capacité fixe, donnée à la création. Quand il est plein, `Push` écrase le plus ancien élément. C'est idéal pour garder les N dernières valeurs.

- `Push(valeur)` ajoute. `Pop()` retire et rend le plus ancien. `PopDiscard()` le retire sans le rendre.
- `Front()` est le plus ancien, `Back()` le plus récent, `[i]` compte depuis le plus ancien.
- `IsFull()`, `Empty()`, `Size()`, `Capacity()`, `Clear()`.

```cpp
// Un anneau a une capacité fixe. Quand il est plein, Push écrase le plus ancien.
NkRingBuffer<nk_int32> anneau(3);
anneau.Push(1);
anneau.Push(2);
anneau.Push(3);
NkPrintln("taille {}, plein : {}", anneau.Size(), anneau.IsFull() ? "oui" : "non");
NkPrintln("plus ancien : {}, plus récent : {}", anneau.Front(), anneau.Back());

anneau.Push(4);  // écrase le 1
NkPrintln("après Push(4) : plus ancien {}, plus récent {}", anneau.Front(), anneau.Back());
for (nk_size i = 0; i < anneau.Size(); ++i) {
	NkPrintln("  anneau[{}] = {}", i, anneau[i]);
}

nk_int32 sorti = anneau.Pop();  // retire et rend le plus ancien
NkPrintln("Pop a rendu {}, il reste {} éléments", sorti, anneau.Size());
anneau.Clear();
NkPrintln("après Clear : vide = {}", anneau.Empty() ? "oui" : "non");
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKContainers) : NkArray (taille fixe) et NkRingBuffer (tampon circulaire).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à tableau_et_anneau.attendu.

#include "NKContainers/CacheFriendly/NkArray.h"
#include "NKContainers/CacheFriendly/NkRingBuffer.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
	// La taille fait partie du type : NkArray<nk_int32, 4> a toujours 4 éléments.
	NkArray<nk_int32, 4> cases = {10, 20, 30, 40};
	NkPrintln("taille : {}", cases.Size());
	NkPrintln("cases[0] = {}, cases.At(3) = {}", cases[0], cases.At(3));
	NkPrintln("premier = {}, dernier = {}", cases.Front(), cases.Back());

	cases.Fill(7);  // met la même valeur partout
	nk_int32 somme = 0;
	for (nk_int32 valeur : cases) {
		somme += valeur;
	}
	NkPrintln("après Fill(7), la somme vaut {}", somme);

	// Un anneau a une capacité fixe. Quand il est plein, Push écrase le plus ancien.
	NkRingBuffer<nk_int32> anneau(3);
	anneau.Push(1);
	anneau.Push(2);
	anneau.Push(3);
	NkPrintln("taille {}, plein : {}", anneau.Size(), anneau.IsFull() ? "oui" : "non");
	NkPrintln("plus ancien : {}, plus récent : {}", anneau.Front(), anneau.Back());

	anneau.Push(4);  // écrase le 1
	NkPrintln("après Push(4) : plus ancien {}, plus récent {}", anneau.Front(), anneau.Back());
	for (nk_size i = 0; i < anneau.Size(); ++i) {
		NkPrintln("  anneau[{}] = {}", i, anneau[i]);
	}

	nk_int32 sorti = anneau.Pop();  // retire et rend le plus ancien
	NkPrintln("Pop a rendu {}, il reste {} éléments", sorti, anneau.Size());
	anneau.Clear();
	NkPrintln("après Clear : vide = {}", anneau.Empty() ? "oui" : "non");

	return 0;
}
```

Sortie :

```text
taille : 4
cases[0] = 10, cases.At(3) = 40
premier = 10, dernier = 40
après Fill(7), la somme vaut 28
taille 3, plein : oui
plus ancien : 1, plus récent : 3
après Push(4) : plus ancien 2, plus récent 4
  anneau[0] = 2
  anneau[1] = 3
  anneau[2] = 4
Pop a rendu 2, il reste 2 éléments
après Clear : vide = oui
```


## Les listes : NkList, NkDoubleList, NkDeque

Une liste chaînée range chaque élément dans sa propre case, reliée à la suivante. Ajouter ou retirer aux extrémités est rapide, et rien ne bouge en mémoire. En contrepartie, on ne peut pas aller directement au numéro 5. Dans le doute, prends un [[NkVector]].

- [[NkList]] : liste simplement chaînée. `PushFront`, `PushBack`, `PopFront`, `Front`, `Back`, `Size`, `Empty`, `Clear`, `Reverse`.
- [[NkDoubleList]] : liste doublement chaînée. Mêmes ajouts, plus `PopBack`, `Insert(position, valeur)` et `Erase(position)` au milieu.
- [[NkDeque]] : ajouts aux deux bouts et accès par numéro avec `[i]`. `PushFront`, `PushBack`, `PopFront`, `PopBack`.

```cpp
// NkList : une liste simplement chaînée. Ajouts et retraits rapides au début et à la fin.
NkList<nk_int32> liste;
liste.PushBack(2);
liste.PushBack(3);
liste.PushFront(1);
NkPrintln("NkList : taille {}, premier {}, dernier {}", liste.Size(), liste.Front(), liste.Back());
NkString texte;
for (nk_int32 valeur : liste) {
	texte += NkFormat("{} ", valeur);
}
NkPrintln("parcours : {}", texte);
liste.Reverse();  // inverse l'ordre
NkPrintln("après Reverse : premier {}, dernier {}", liste.Front(), liste.Back());
liste.PopFront();
NkPrintln("après PopFront : premier {}, taille {}", liste.Front(), liste.Size());
```


```cpp
// NkDoubleList : une liste doublement chaînée. On peut aussi insérer et retirer au milieu.
NkDoubleList<nk_int32> double_liste;
double_liste.PushBack(10);
double_liste.PushBack(30);
NkDoubleList<nk_int32>::Iterator milieu = double_liste.begin();
++milieu;  // pointe sur le 30
double_liste.Insert(milieu, 20);  // insère le 20 avant le 30
NkString resultat;
for (nk_int32 valeur : double_liste) {
	resultat += NkFormat("{} ", valeur);
}
NkPrintln("NkDoubleList après Insert : {}", resultat);
```


```cpp
// NkDeque : ajouts aux deux bouts ET accès par numéro.
NkDeque<nk_int32> deque;
deque.PushBack(2);
deque.PushBack(3);
deque.PushFront(1);
NkPrintln("NkDeque : taille {}, deque[0] = {}, deque[2] = {}", deque.Size(), deque[0], deque[2]);
deque.PopBack();
deque.PopFront();
NkPrintln("après PopBack et PopFront : taille {}, reste {}", deque.Size(), deque[0]);
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKContainers) : NkList, NkDoubleList et NkDeque.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à listes.attendu.

#include "NKContainers/Sequential/NkList.h"
#include "NKContainers/Sequential/NkDoubleList.h"
#include "NKContainers/Sequential/NkDeque.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
	// NkList : une liste simplement chaînée. Ajouts et retraits rapides au début et à la fin.
	NkList<nk_int32> liste;
	liste.PushBack(2);
	liste.PushBack(3);
	liste.PushFront(1);
	NkPrintln("NkList : taille {}, premier {}, dernier {}", liste.Size(), liste.Front(), liste.Back());
	NkString texte;
	for (nk_int32 valeur : liste) {
		texte += NkFormat("{} ", valeur);
	}
	NkPrintln("parcours : {}", texte);
	liste.Reverse();  // inverse l'ordre
	NkPrintln("après Reverse : premier {}, dernier {}", liste.Front(), liste.Back());
	liste.PopFront();
	NkPrintln("après PopFront : premier {}, taille {}", liste.Front(), liste.Size());

	// NkDoubleList : une liste doublement chaînée. On peut aussi insérer et retirer au milieu.
	NkDoubleList<nk_int32> double_liste;
	double_liste.PushBack(10);
	double_liste.PushBack(30);
	NkDoubleList<nk_int32>::Iterator milieu = double_liste.begin();
	++milieu;  // pointe sur le 30
	double_liste.Insert(milieu, 20);  // insère le 20 avant le 30
	NkString resultat;
	for (nk_int32 valeur : double_liste) {
		resultat += NkFormat("{} ", valeur);
	}
	NkPrintln("NkDoubleList après Insert : {}", resultat);

	// NkDeque : ajouts aux deux bouts ET accès par numéro.
	NkDeque<nk_int32> deque;
	deque.PushBack(2);
	deque.PushBack(3);
	deque.PushFront(1);
	NkPrintln("NkDeque : taille {}, deque[0] = {}, deque[2] = {}", deque.Size(), deque[0], deque[2]);
	deque.PopBack();
	deque.PopFront();
	NkPrintln("après PopBack et PopFront : taille {}, reste {}", deque.Size(), deque[0]);

	return 0;
}
```

Sortie :

```text
NkList : taille 3, premier 1, dernier 3
parcours : 1 2 3
après Reverse : premier 3, dernier 1
après PopFront : premier 2, taille 2
NkDoubleList après Insert : 10 20 30
NkDeque : taille 3, deque[0] = 1, deque[2] = 3
après PopBack et PopFront : taille 1, reste 2
```


> [!attention] NkList n'a pas de PopBack
> [[NkList]] n'a pas `PopBack`, ni `Insert`, ni `Erase`. Pour retirer le dernier ou insérer au milieu, utilise [[NkDoubleList]].

## Les tables : NkHashMap et NkMap

Une table associe une **clé** à une **valeur**. Tu donnes la clé, elle te rend la valeur.

- [[NkHashMap]] range par hachage : la recherche est très rapide. L'ordre de parcours n'est **pas défini**.
- [[NkMap]] garde les clés **triées**. La recherche est un peu plus lente, mais le parcours suit l'ordre croissant des clés.

Les deux ont les mêmes méthodes :

- `Insert(clé, valeur)` ajoute ; si la clé existe déjà, la valeur est remplacée.
- `table[clé]` rend la valeur, et crée l'entrée si elle manque.
- `At(clé)` rend la valeur ; la clé doit exister.
- `Find(clé)` rend un **pointeur** sur la valeur, ou `nullptr` si la clé manque.
- `TryGet(clé, variable)` copie la valeur dans la variable et rend vrai si la clé existe.
- `Contains(clé)`, `Erase(clé)` (vrai si la clé a été retirée), `Size()`, `Empty()`, `Clear()`.
- `InsertOrAssign(clé, valeur)` rend vrai si la clé est nouvelle, faux si la valeur a été remplacée.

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


Quand tu parcours une table, chaque élément est une paire ([[NkPair]]) : `First` est la clé et `Second` est la valeur.

```cpp
// On parcourt des paires : First est la clé, Second est la valeur.
nk_int32 total = 0;
for (auto &paire : scores) {
	total += paire.Second;
}
NkPrintln("total des scores : {}", total);
```


```cpp
// NkMap : garde les clés TRIÉES. Le parcours suit l'ordre croissant des clés.
NkMap<nk_int32, NkString> mois;
mois.Insert(3, "mars");
mois.Insert(1, "janvier");
mois.Insert(2, "février");
for (auto &paire : mois) {
	NkPrintln("  {} : {}", paire.First, paire.Second);
}
NkPrintln("InsertOrAssign(2) : {}", mois.InsertOrAssign(2, "FEVRIER") ? "nouvelle clé" : "valeur remplacée");
NkPrintln("mois[2] = {}", mois[2]);
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKContainers) : NkHashMap (table de hachage) et NkMap (table triée).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à tables.attendu.

#include "NKContainers/Associative/NkHashMap.h"
#include "NKContainers/Associative/NkMap.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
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

	// On parcourt des paires : First est la clé, Second est la valeur.
	nk_int32 total = 0;
	for (auto &paire : scores) {
		total += paire.Second;
	}
	NkPrintln("total des scores : {}", total);

	// NkMap : garde les clés TRIÉES. Le parcours suit l'ordre croissant des clés.
	NkMap<nk_int32, NkString> mois;
	mois.Insert(3, "mars");
	mois.Insert(1, "janvier");
	mois.Insert(2, "février");
	for (auto &paire : mois) {
		NkPrintln("  {} : {}", paire.First, paire.Second);
	}
	NkPrintln("InsertOrAssign(2) : {}", mois.InsertOrAssign(2, "FEVRIER") ? "nouvelle clé" : "valeur remplacée");
	NkPrintln("mois[2] = {}", mois[2]);

	return 0;
}
```

Sortie :

```text
taille : 3
contient bruno : oui
contient david : non
alice vaut maintenant 14
chloe : 9
david trouvé : non
bruno : 15
Erase(bruno) : retiré
Erase(bruno) encore : absent
total des scores : 24
  1 : janvier
  2 : février
  3 : mars
InsertOrAssign(2) : valeur remplacée
mois[2] = FEVRIER
```


> [!attention] La clé d'un parcours ne se change pas
> `First` est constante : tu lis la clé, tu ne la modifies pas. Pour changer une clé, retire l'entrée et ajoute-la sous sa nouvelle clé.

> [!attention] At sur une clé absente
> `At(clé)` avec une clé absente est une faute de programme. Utilise `Find`, `TryGet` ou `Contains` quand tu n'es pas sûr.

## NkSet : l'ensemble

Un [[NkSet]] garde des valeurs **sans doublon**, **triées**. `Insert(valeur)` rend vrai si la valeur est nouvelle, faux si elle y était déjà. `Contains(valeur)` teste. `Erase(valeur)` retire.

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


```cpp
NkPrintln("Contains(2) : {}", ensemble.Contains(2) ? "oui" : "non");
NkPrintln("Contains(3) : {}", ensemble.Contains(3) ? "oui" : "non");
NkPrintln("Erase(2) : {}", ensemble.Erase(2) ? "retiré" : "absent");
NkPrintln("Erase(2) encore : {}", ensemble.Erase(2) ? "retiré" : "absent");
NkPrintln("taille : {}", ensemble.Size());
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKContainers) : NkSet, un ensemble sans doublons, trié.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à ensembles.attendu.

#include "NKContainers/Associative/NkSet.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
	NkSet<nk_int32> ensemble;
	NkPrintln("Insert(5) : {}", ensemble.Insert(5) ? "ajouté" : "déjà là");
	NkPrintln("Insert(2) : {}", ensemble.Insert(2) ? "ajouté" : "déjà là");
	NkPrintln("Insert(8) : {}", ensemble.Insert(8) ? "ajouté" : "déjà là");
	NkPrintln("Insert(5) : {}", ensemble.Insert(5) ? "ajouté" : "déjà là");  // un doublon est refusé
	NkPrintln("taille : {}", ensemble.Size());

	// Le parcours donne les éléments dans l'ordre croissant.
	NkString texte;
	for (nk_int32 valeur : ensemble) {
		texte += NkFormat("{} ", valeur);
	}
	NkPrintln("éléments : {}", texte);

	NkPrintln("Contains(2) : {}", ensemble.Contains(2) ? "oui" : "non");
	NkPrintln("Contains(3) : {}", ensemble.Contains(3) ? "oui" : "non");
	NkPrintln("Erase(2) : {}", ensemble.Erase(2) ? "retiré" : "absent");
	NkPrintln("Erase(2) encore : {}", ensemble.Erase(2) ? "retiré" : "absent");
	NkPrintln("taille : {}", ensemble.Size());

	return 0;
}
```

Sortie :

```text
Insert(5) : ajouté
Insert(2) : ajouté
Insert(8) : ajouté
Insert(5) : déjà là
taille : 3
éléments : 2 5 8
Contains(2) : oui
Contains(3) : non
Erase(2) : retiré
Erase(2) encore : absent
taille : 2
```


## Les piles et les files

Ces trois outils n'ont pas de parcours : tu ne vois que le bout qui sort.

- [[NkStack]] est une pile : le dernier arrivé sort le premier. `Push`, `Top` (le sommet), `Pop`.
- [[NkQueue]] est une file : le premier arrivé sort le premier. `Push`, `Front` (le prochain à sortir), `Back`, `Pop`.
- [[NkPriorityQueue]] sort toujours le plus grand élément. `Push`, `Top`, `Pop`.

Les trois ont aussi `Empty()` et `Size()`. `Pop` retire l'élément et ne rend rien : lis-le avant avec `Top` ou `Front`.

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
// Une file de priorité : Top donne toujours le plus GRAND élément.
NkPriorityQueue<nk_int32> priorite;
priorite.Push(5);
priorite.Push(42);
priorite.Push(17);
priorite.Push(8);
NkString ordre;
while (!priorite.Empty()) {
	ordre += NkFormat("{} ", priorite.Top());
	priorite.Pop();
}
NkPrintln("ordre de sortie : {}", ordre);
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKContainers) : NkStack (pile), NkQueue (file) et NkPriorityQueue (file de priorité).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à adaptateurs.attendu.

#include "NKContainers/Adapters/NkStack.h"
#include "NKContainers/Adapters/NkQueue.h"
#include "NKContainers/Associative/NkPriorityQueue.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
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

	// Une file de priorité : Top donne toujours le plus GRAND élément.
	NkPriorityQueue<nk_int32> priorite;
	priorite.Push(5);
	priorite.Push(42);
	priorite.Push(17);
	priorite.Push(8);
	NkString ordre;
	while (!priorite.Empty()) {
		ordre += NkFormat("{} ", priorite.Top());
		priorite.Pop();
	}
	NkPrintln("ordre de sortie : {}", ordre);

	return 0;
}
```

Sortie :

```text
sommet : 3, taille : 3
  dépile 3
  dépile 2
  dépile 1
devant : 10, derrière : 30
  sert 10
  sert 20
  sert 30
ordre de sortie : 42 17 8 5
```


> [!attention] Top et Front sur du vide
> Appeler `Top()`, `Front()` ou `Pop()` quand le conteneur est vide est une faute de programme. Teste `Empty()` avant.

## NkPair et NkTuple

Un [[NkPair]] groupe deux valeurs, qui peuvent avoir deux types différents. Tu lis `First` et `Second`. C'est pratique pour qu'une fonction rende deux résultats.

```cpp
// Une fonction qui rend deux valeurs d'un coup : la division et son reste.
static NkPair<nk_int32, nk_int32> Diviser(nk_int32 a, nk_int32 b) {
	return NkPair<nk_int32, nk_int32>(a / b, a % b);
}
```


```cpp
NkPair<nk_int32, nk_int32> resultat = Diviser(17, 5);
NkPrintln("17 divisé par 5 : quotient {}, reste {}", resultat.First, resultat.Second);

auto nom_age = NkMakePair(NkString("Aline"), static_cast<nk_int32>(30));
NkPrintln("{} a {} ans", nom_age.First, nom_age.Second);
```


Un `NkTuple` groupe autant de valeurs que tu veux. `NkMakeTuple(...)` le crée et `NkGet<numéro>(tuple)` lit ou modifie une valeur. Deux tuples se comparent avec `==` et `<`.

```cpp
// Un tuple regroupe autant de valeurs que tu veux, de types différents.
auto point = NkMakeTuple(static_cast<nk_int32>(10), 2.5f, NkString("A"));
NkPrintln("x = {}, y = {}, nom = {}", NkGet<0>(point), NkGet<1>(point), NkGet<2>(point));

NkGet<0>(point) = 99;  // on peut modifier une valeur
NkPrintln("x vaut maintenant {}", NkGet<0>(point));

auto a = NkMakeTuple(1, 2);
auto b = NkMakeTuple(1, 3);
NkPrintln("(1, 2) < (1, 3) : {}", a < b ? "oui" : "non");
NkPrintln("(1, 2) == (1, 3) : {}", a == b ? "oui" : "non");
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKContainers) : NkPair et NkTuple, regrouper des valeurs.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à paires.attendu.

#include "NKContainers/Heterogeneous/NkPair.h"
#include "NKContainers/Heterogeneous/NkTuple.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

// Une fonction qui rend deux valeurs d'un coup : la division et son reste.
static NkPair<nk_int32, nk_int32> Diviser(nk_int32 a, nk_int32 b) {
	return NkPair<nk_int32, nk_int32>(a / b, a % b);
}

int main() {
	NkPair<nk_int32, nk_int32> resultat = Diviser(17, 5);
	NkPrintln("17 divisé par 5 : quotient {}, reste {}", resultat.First, resultat.Second);

	auto nom_age = NkMakePair(NkString("Aline"), static_cast<nk_int32>(30));
	NkPrintln("{} a {} ans", nom_age.First, nom_age.Second);

	// Un tuple regroupe autant de valeurs que tu veux, de types différents.
	auto point = NkMakeTuple(static_cast<nk_int32>(10), 2.5f, NkString("A"));
	NkPrintln("x = {}, y = {}, nom = {}", NkGet<0>(point), NkGet<1>(point), NkGet<2>(point));

	NkGet<0>(point) = 99;  // on peut modifier une valeur
	NkPrintln("x vaut maintenant {}", NkGet<0>(point));

	auto a = NkMakeTuple(1, 2);
	auto b = NkMakeTuple(1, 3);
	NkPrintln("(1, 2) < (1, 3) : {}", a < b ? "oui" : "non");
	NkPrintln("(1, 2) == (1, 3) : {}", a == b ? "oui" : "non");

	return 0;
}
```

Sortie :

```text
17 divisé par 5 : quotient 3, reste 2
Aline a 30 ans
x = 10, y = 2.5, nom = A
x vaut maintenant 99
(1, 2) < (1, 3) : oui
(1, 2) == (1, 3) : non
```


## NkString : la chaîne de caractères

Une [[NkString]] garde du texte. Elle grandit toute seule, et se termine toujours par le caractère nul, donc tu peux la passer à une fonction C avec `CStr()`. Les petits textes sont rangés dans l'objet lui-même, sans allocation.

Pour créer et assembler :

- `NkString s = "texte";` crée. `a + b` colle deux chaînes. `s += "suite"` et `s.Append(...)` ajoutent à la fin.
- `Length()` ou `Size()` donnent le nombre de caractères, `Empty()` dit si elle est vide.

```cpp
NkString nom = "Nkentseu";
NkString phrase = nom + " est un moteur";   // + colle deux chaînes
phrase += " de jeu";                        // += ajoute à la fin
phrase.Append('.');                         // Append ajoute du texte ou un caractère
NkPrintln("{}", phrase);
NkPrintln("longueur : {}, vide : {}", phrase.Length(), phrase.Empty() ? "oui" : "non");
NkPrintln("premier caractère : {}, dernier : {}", phrase.Front(), phrase.Back());
```


Pour chercher, `Contains`, `StartsWith`, `EndsWith` répondent par oui ou non. `Find(texte)` et `RFind(texte)` rendent une position, ou `NkString::npos` quand le texte manque. `SubStr(début, nombre)` extrait un morceau.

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


Pour modifier : `Trim()` retire les espaces aux deux bouts, `ToUpper()` et `ToLower()` changent la casse, `Replace(position, nombre, texte)` remplace un morceau, `Insert(position, texte)` en ajoute, `Erase(position, nombre)` en retire. Ces méthodes changent la chaîne elle-même.

```cpp
NkString m = "  Bonjour le monde  ";
m.Trim();                          // retire les espaces au début et à la fin
NkPrintln("[{}]", m);
m.ToUpper();
NkPrintln("{}", m);
m.ToLower();
m.Replace(0, 7, "Salut");          // remplace 7 caractères à partir de la position 0
NkPrintln("{}", m);
m.Insert(0, ">> ");
m.Erase(0, 3);                     // retire 3 caractères à partir de la position 0
NkPrintln("{}", m);
```


Pour lire un nombre dans un texte, `ToInt(variable)` rend vrai si le texte est bien un nombre. `ToInt32(défaut)` rend le nombre, ou la valeur par défaut. Il existe aussi `ToFloat`, `ToDouble`, `ToBool` et d'autres.

```cpp
nk_int32 entier = 0;
if (NkString("1234").ToInt(entier)) {
	NkPrintln("« 1234 » devient le nombre {}", entier);
}
NkPrintln("« abc » est un nombre : {}", NkString("abc").ToInt(entier) ? "oui" : "non");
NkPrintln("ToInt32 avec une valeur par défaut : {}", NkString("xyz").ToInt32(-1));
```


## NkStringView : regarder sans copier

Un [[NkStringView]] est une fenêtre sur un texte qui existe déjà. Il ne copie rien et ne possède rien. C'est parfait pour lire un morceau d'un grand texte. Il a `Left(n)`, `Right(n)`, `Mid(début, nombre)`, `Trimmed()`, `Find`, `StartsWith`, et d'autres.

```cpp
// Un NkStringView regarde du texte sans le copier. Il ne possède rien : le texte doit vivre plus longtemps.
NkString source = "clé = valeur";
NkStringView vue = source.View();
nk_size egal = vue.Find('=');
NkStringView cle = vue.Left(egal).Trimmed();       // « clé »
NkStringView valeur = vue.Mid(egal + 1).Trimmed(); // « valeur »
NkPrintln("clé : [{}], valeur : [{}]", cle, valeur);
```


> [!attention] La vue ne garde rien en vie
> Si le texte d'origine est détruit ou change de place, la vue pointe dans le vide. Ne garde pas une vue plus longtemps que son texte.

> [!attention] NkString vers NkStringView
> Écrire `NkStringView vue = chaine;` est refusé par le compilateur (la conversion est ambiguë). Écris `chaine.View()`.

## Découper et assembler

Les fonctions de `NKContainers/String/NkStringUtils.h` vivent dans l'espace `nkentseu::string`. `NkSplitEach(texte, séparateur, fonction)` appelle ta fonction pour chaque morceau, sans rien allouer. `NkJoin(morceaux, séparateur)` colle des morceaux avec un séparateur.

```cpp
// NkSplitEach appelle une fonction pour chaque morceau, sans rien allouer.
nk_int32 morceaux = 0;
NkSplitEach("a,b,c,d", ',', [&morceaux](NkStringView morceau) {
	morceaux++;
	NkPrintln("  morceau {} : {}", morceaux, morceau);
});
NkStringView mots[] = {"un", "deux", "trois"};
NkPrintln("NkJoin : {}", NkJoin(mots, " + "));
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKContainers) : NkString, NkStringView et les outils de découpe.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à chaines.attendu.

#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkStringView.h"
#include "NKContainers/String/NkStringUtils.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::string;  // NkSplitEach et NkJoin vivent dans nkentseu::string

int main() {
	NkString nom = "Nkentseu";
	NkString phrase = nom + " est un moteur";   // + colle deux chaînes
	phrase += " de jeu";                        // += ajoute à la fin
	phrase.Append('.');                         // Append ajoute du texte ou un caractère
	NkPrintln("{}", phrase);
	NkPrintln("longueur : {}, vide : {}", phrase.Length(), phrase.Empty() ? "oui" : "non");
	NkPrintln("premier caractère : {}, dernier : {}", phrase.Front(), phrase.Back());

	NkString texte = "un chat, un chien, un cheval";
	NkPrintln("Contains(chien) : {}", texte.Contains("chien") ? "oui" : "non");
	NkPrintln("StartsWith(un) : {}", texte.StartsWith("un") ? "oui" : "non");
	NkPrintln("EndsWith(cheval) : {}", texte.EndsWith("cheval") ? "oui" : "non");
	NkPrintln("Find(chien) rend la position {}", texte.Find("chien"));
	NkPrintln("RFind(un) rend la position {}", texte.RFind("un"));
	NkPrintln("Find(zèbre) rend npos : {}", texte.Find("zèbre") == NkString::npos ? "oui" : "non");
	NkPrintln("SubStr(3, 4) : {}", texte.SubStr(3, 4));

	NkString m = "  Bonjour le monde  ";
	m.Trim();                          // retire les espaces au début et à la fin
	NkPrintln("[{}]", m);
	m.ToUpper();
	NkPrintln("{}", m);
	m.ToLower();
	m.Replace(0, 7, "Salut");          // remplace 7 caractères à partir de la position 0
	NkPrintln("{}", m);
	m.Insert(0, ">> ");
	m.Erase(0, 3);                     // retire 3 caractères à partir de la position 0
	NkPrintln("{}", m);

	nk_int32 entier = 0;
	if (NkString("1234").ToInt(entier)) {
		NkPrintln("« 1234 » devient le nombre {}", entier);
	}
	NkPrintln("« abc » est un nombre : {}", NkString("abc").ToInt(entier) ? "oui" : "non");
	NkPrintln("ToInt32 avec une valeur par défaut : {}", NkString("xyz").ToInt32(-1));

	// Un NkStringView regarde du texte sans le copier. Il ne possède rien : le texte doit vivre plus longtemps.
	NkString source = "clé = valeur";
	NkStringView vue = source.View();
	nk_size egal = vue.Find('=');
	NkStringView cle = vue.Left(egal).Trimmed();       // « clé »
	NkStringView valeur = vue.Mid(egal + 1).Trimmed(); // « valeur »
	NkPrintln("clé : [{}], valeur : [{}]", cle, valeur);

	// NkSplitEach appelle une fonction pour chaque morceau, sans rien allouer.
	nk_int32 morceaux = 0;
	NkSplitEach("a,b,c,d", ',', [&morceaux](NkStringView morceau) {
		morceaux++;
		NkPrintln("  morceau {} : {}", morceaux, morceau);
	});
	NkStringView mots[] = {"un", "deux", "trois"};
	NkPrintln("NkJoin : {}", NkJoin(mots, " + "));

	return 0;
}
```

Sortie :

```text
Nkentseu est un moteur de jeu.
longueur : 30, vide : non
premier caractère : N, dernier : .
Contains(chien) : oui
StartsWith(un) : oui
EndsWith(cheval) : oui
Find(chien) rend la position 12
RFind(un) rend la position 19
Find(zèbre) rend npos : oui
SubStr(3, 4) : chat
[Bonjour le monde]
BONJOUR LE MONDE
Salut le monde
Salut le monde
« 1234 » devient le nombre 1234
« abc » est un nombre : non
ToInt32 avec une valeur par défaut : -1
clé : [clé], valeur : [valeur]
  morceau 1 : a
  morceau 2 : b
  morceau 3 : c
  morceau 4 : d
NkJoin : un + deux + trois
```


> [!attention] Problème connu : NkSplit avec NkVector
> Les fonctions `NkSplit`, `NkSplitAny`, `NkSplitNoEmpty`, `NkSplitN` et `NkSplitLines` ajoutent leurs morceaux avec `push_back`, un nom que [[NkVector]] n'a pas (il a `PushBack`). Elles ne marchent donc pas avec [[NkVector]] aujourd'hui. Utilise `NkSplitEach`.

## NkFormat et NkPrintln : écrire du texte

`NkFormat("... {} ...", valeurs)` remplace chaque `{}` par une valeur, dans l'ordre, et rend une [[NkString]]. `NkPrintln` fait pareil et écrit le résultat dans la console, avec un retour à la ligne. `NkPrint` écrit sans retour à la ligne. `NkEPrint` et `NkEPrintln` écrivent dans la sortie d'erreur.

```cpp
// Chaque {} reçoit une valeur, dans l'ordre. NkFormat rend une NkString.
NkString ligne = NkFormat("{} a {} ans et mesure {} m", "Aline", 30, 1.7);
NkPrintln("{}", ligne);
NkPrintln("{0} {1} {0}", "a", "b");   // {0} et {1} choisissent la valeur par son numéro
```


Dans les accolades, tu peux ajouter un format après deux-points : `{:5}` (largeur 5), `{:<5}` (à gauche), `{:>5}` (à droite), `{:^5}` (centré), `{:05}` (zéros devant), `{:+}` (avec le signe), `{:.2f}` (deux chiffres après la virgule), `{:x}` (hexadécimal), `{:#x}` (avec `0x`), `{:b}` (binaire), `{:,}` (séparateur de milliers).

```cpp
NkPrintln("[{:5}] [{:<5}] [{:>5}] [{:^5}]", 42, 42, 42, 42);   // largeur et alignement
NkPrintln("[{:05}] [{:+}] [{:.2f}] [{:8.3f}]", 42, 42, 3.14159, 3.14159);
NkPrintln("hexa {:x}, hexa avec préfixe {:#x}, binaire {:b}", 255, 255, 5);
NkPrintln("avec séparateur : {:,}", 1234567);
```


Pour assembler un long texte morceau par morceau, un [[NkStringBuilder]] évite de recopier à chaque ajout. `Append(valeur)` accepte du texte, des nombres et des booléens. `operator<<` fait pareil. `ToString()` rend la chaîne finale.

```cpp
// NkStringBuilder assemble un long texte morceau par morceau, sans recopier à chaque ajout.
NkStringBuilder bati;
bati.Append("Score : ");
bati.Append(static_cast<nk_int32>(120));
bati.Append(" / ");
bati.Append(static_cast<nk_int32>(150));
bati << " (" << static_cast<nk_int32>(80) << " %)";
NkPrintln("{}", bati.ToString());
NkPrintln("longueur : {}", bati.Length());
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKContainers) : NkFormat, NkPrintln et NkStringBuilder.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à formatage.attendu.

#include "NKContainers/String/NkFormat.h"
#include "NKContainers/String/NkPrint.h"
#include "NKContainers/String/NkStringBuilder.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
	// Chaque {} reçoit une valeur, dans l'ordre. NkFormat rend une NkString.
	NkString ligne = NkFormat("{} a {} ans et mesure {} m", "Aline", 30, 1.7);
	NkPrintln("{}", ligne);
	NkPrintln("{0} {1} {0}", "a", "b");   // {0} et {1} choisissent la valeur par son numéro

	NkPrintln("[{:5}] [{:<5}] [{:>5}] [{:^5}]", 42, 42, 42, 42);   // largeur et alignement
	NkPrintln("[{:05}] [{:+}] [{:.2f}] [{:8.3f}]", 42, 42, 3.14159, 3.14159);
	NkPrintln("hexa {:x}, hexa avec préfixe {:#x}, binaire {:b}", 255, 255, 5);
	NkPrintln("avec séparateur : {:,}", 1234567);

	// NkStringBuilder assemble un long texte morceau par morceau, sans recopier à chaque ajout.
	NkStringBuilder bati;
	bati.Append("Score : ");
	bati.Append(static_cast<nk_int32>(120));
	bati.Append(" / ");
	bati.Append(static_cast<nk_int32>(150));
	bati << " (" << static_cast<nk_int32>(80) << " %)";
	NkPrintln("{}", bati.ToString());
	NkPrintln("longueur : {}", bati.Length());

	return 0;
}
```

Sortie :

```text
Aline a 30 ans et mesure 1.7 m
a b a
[   42] [42   ] [   42] [ 42  ]
[00042] [+42] [3.14] [   3.142]
hexa ff, hexa avec préfixe 0xff, binaire 101
avec séparateur : 1,234,567
Score : 120 / 150 (80 %)
longueur : 24
```


> [!attention] Problème connu : afficher un conteneur
> `NkPrintln("{}", vecteur)` ne compile pas aujourd'hui avec un [[NkVector]], alors que le fichier `NkFormat.h` prévoit d'écrire les conteneurs. En attendant, écris les éléments un par un, comme dans l'exemple du vecteur.

> [!attention] Un {} par valeur
> Le nombre d'accolades doit correspondre au nombre de valeurs.

## Pour aller plus loin

NKContainers contient aussi [[NkUnorderedMap]] (une autre table de hachage), [[NkPool]] (des objets de même taille), [[NkBTree]], [[NkBinaryTree]], [[NkTrie]], [[NkGraph]], [[NkQuadTree]] et [[NkOctree]], les itérateurs, `NkFunction` pour passer des fonctions, et les conversions de texte (UTF-8, UTF-16, UTF-32, Base64). Ils sont dans la référence.

- Le tutoriel [Ton premier programme avec NKContainers](@/apprendre/nkcontainers-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKContainers](@/guides/exemples-nkcontainers).
- La [référence de NKContainers](@/reference/foundation/nkcontainers) liste chaque type et chaque fonction, avec sa signature.
