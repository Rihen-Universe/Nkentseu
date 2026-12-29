---
titre: NKContainers : les conteneurs, les chaînes et l'affichage
resume: Des tableaux qui grandissent, des listes, des tables, des ensembles, des piles et des files, une chaîne de caractères et un formatage de texte. Tout ce qu'il faut pour ranger des données et les écrire.
ordre: 40
versions: dev
cles: conteneur vecteur tableau liste deque table hachage map set ensemble pile file priorite anneau paire tuple chaine string format print nkvector nkstring
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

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

{{extrait:Foundation/NKContainers/vecteur#creer}}

Pour lire un élément, tu as deux façons. `v[i]` est la plus rapide, mais ne vérifie pas le numéro. `v.At(i)` vérifie. `Front()` donne le premier, `Back()` le dernier.

{{extrait:Foundation/NKContainers/vecteur#lire}}

Pour changer le contenu :

- `PushBack(valeur)` ajoute à la fin, `PopBack()` retire le dernier.
- `Insert(position, valeur)` insère avant la position. La position est un itérateur : `v.Begin() + 1`.
- `Erase(position)` retire un élément. `RemoveAt(numéro)` fait pareil avec un numéro.
- `Clear()` retire tout.

{{extrait:Foundation/NKContainers/vecteur#modifier}}

Pour chercher, `Contains(valeur)` dit oui ou non, `IndexOf(valeur)` donne le numéro (ou une valeur énorme si elle manque) et `Find(valeur)` donne un itérateur (ou `End()` si elle manque).

{{extrait:Foundation/NKContainers/vecteur#chercher}}

> [!attention] IndexOf et l'absence
> Quand la valeur manque, `IndexOf` rend le plus grand nombre possible (le type est non signé). Tu le vois comme `-1` si tu le convertis en nombre signé. Teste avec `Contains` d'abord, ou compare avec `static_cast<NkVector<T>::SizeType>(-1)`.

Pour parcourir tous les éléments, la boucle `for` suffit :

{{extrait:Foundation/NKContainers/vecteur#parcourir}}

Un vecteur a une taille (`Size()`, le nombre d'éléments) et une capacité (`Capacity()`, la place déjà réservée). Quand la capacité est pleine, il réserve plus de place et recopie tout : c'est coûteux. Si tu sais combien d'éléments viendront, appelle `Reserve(nombre)` avant.

{{extrait:Foundation/NKContainers/vecteur#capacite}}

Copier un vecteur copie tous ses éléments. Les deux vecteurs sont ensuite indépendants.

{{extrait:Foundation/NKContainers/vecteur#copie}}

{{exemple:Foundation/NKContainers/vecteur}}

> [!attention] Les itérateurs se périment
> Après un `PushBack`, un `Insert` ou un `Reserve` qui agrandit le vecteur, les itérateurs et les pointeurs que tu avais pris sur ses éléments ne sont plus valables. Reprends-les après.

> [!attention] Un numéro hors limites
> `v[i]` avec un numéro trop grand est une faute de programme (une assertion en Debug, rien de vérifié en Release). `v.At(i)` signale l'erreur : par une exception si ton projet les active, sinon par une assertion. Dans les deux cas, ne compte pas dessus pour un cas normal.

## NkArray : la taille fixe

Un [[NkArray]] a une taille connue à la compilation, écrite dans son type : `NkArray<nk_int32, 4>`. Il ne grandit jamais et n'alloue rien. Tu l'initialises avec des accolades.

{{extrait:Foundation/NKContainers/tableau_et_anneau#tableau}}

Ses méthodes : `Size()`, `Empty()`, `At(i)`, `[i]`, `Front()`, `Back()`, `Data()`, `Fill(valeur)`, `Swap(autre)`.

## NkRingBuffer : l'anneau

Un [[NkRingBuffer]] a une capacité fixe, donnée à la création. Quand il est plein, `Push` écrase le plus ancien élément. C'est idéal pour garder les N dernières valeurs.

- `Push(valeur)` ajoute. `Pop()` retire et rend le plus ancien. `PopDiscard()` le retire sans le rendre.
- `Front()` est le plus ancien, `Back()` le plus récent, `[i]` compte depuis le plus ancien.
- `IsFull()`, `Empty()`, `Size()`, `Capacity()`, `Clear()`.

{{extrait:Foundation/NKContainers/tableau_et_anneau#anneau}}

{{exemple:Foundation/NKContainers/tableau_et_anneau}}

## Les listes : NkList, NkDoubleList, NkDeque

Une liste chaînée range chaque élément dans sa propre case, reliée à la suivante. Ajouter ou retirer aux extrémités est rapide, et rien ne bouge en mémoire. En contrepartie, on ne peut pas aller directement au numéro 5. Dans le doute, prends un [[NkVector]].

- [[NkList]] : liste simplement chaînée. `PushFront`, `PushBack`, `PopFront`, `Front`, `Back`, `Size`, `Empty`, `Clear`, `Reverse`.
- [[NkDoubleList]] : liste doublement chaînée. Mêmes ajouts, plus `PopBack`, `Insert(position, valeur)` et `Erase(position)` au milieu.
- [[NkDeque]] : ajouts aux deux bouts et accès par numéro avec `[i]`. `PushFront`, `PushBack`, `PopFront`, `PopBack`.

{{extrait:Foundation/NKContainers/listes#liste}}

{{extrait:Foundation/NKContainers/listes#doubleliste}}

{{extrait:Foundation/NKContainers/listes#deque}}

{{exemple:Foundation/NKContainers/listes}}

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

{{extrait:Foundation/NKContainers/tables#hachage}}

{{extrait:Foundation/NKContainers/tables#chercher}}

Quand tu parcours une table, chaque élément est une paire ([[NkPair]]) : `First` est la clé et `Second` est la valeur.

{{extrait:Foundation/NKContainers/tables#parcours}}

{{extrait:Foundation/NKContainers/tables#triee}}

{{exemple:Foundation/NKContainers/tables}}

> [!attention] La clé d'un parcours ne se change pas
> `First` est constante : tu lis la clé, tu ne la modifies pas. Pour changer une clé, retire l'entrée et ajoute-la sous sa nouvelle clé.

> [!attention] At sur une clé absente
> `At(clé)` avec une clé absente est une faute de programme. Utilise `Find`, `TryGet` ou `Contains` quand tu n'es pas sûr.

## NkSet : l'ensemble

Un [[NkSet]] garde des valeurs **sans doublon**, **triées**. `Insert(valeur)` rend vrai si la valeur est nouvelle, faux si elle y était déjà. `Contains(valeur)` teste. `Erase(valeur)` retire.

{{extrait:Foundation/NKContainers/ensembles#ensemble}}

{{extrait:Foundation/NKContainers/ensembles#parcours}}

{{extrait:Foundation/NKContainers/ensembles#tester}}

{{exemple:Foundation/NKContainers/ensembles}}

## Les piles et les files

Ces trois outils n'ont pas de parcours : tu ne vois que le bout qui sort.

- [[NkStack]] est une pile : le dernier arrivé sort le premier. `Push`, `Top` (le sommet), `Pop`.
- [[NkQueue]] est une file : le premier arrivé sort le premier. `Push`, `Front` (le prochain à sortir), `Back`, `Pop`.
- [[NkPriorityQueue]] sort toujours le plus grand élément. `Push`, `Top`, `Pop`.

Les trois ont aussi `Empty()` et `Size()`. `Pop` retire l'élément et ne rend rien : lis-le avant avec `Top` ou `Front`.

{{extrait:Foundation/NKContainers/adaptateurs#pile}}

{{extrait:Foundation/NKContainers/adaptateurs#file}}

{{extrait:Foundation/NKContainers/adaptateurs#priorite}}

{{exemple:Foundation/NKContainers/adaptateurs}}

> [!attention] Top et Front sur du vide
> Appeler `Top()`, `Front()` ou `Pop()` quand le conteneur est vide est une faute de programme. Teste `Empty()` avant.

## NkPair et NkTuple

Un [[NkPair]] groupe deux valeurs, qui peuvent avoir deux types différents. Tu lis `First` et `Second`. C'est pratique pour qu'une fonction rende deux résultats.

{{extrait:Foundation/NKContainers/paires#fonction}}

{{extrait:Foundation/NKContainers/paires#paire}}

Un `NkTuple` groupe autant de valeurs que tu veux. `NkMakeTuple(...)` le crée et `NkGet<numéro>(tuple)` lit ou modifie une valeur. Deux tuples se comparent avec `==` et `<`.

{{extrait:Foundation/NKContainers/paires#tuple}}

{{exemple:Foundation/NKContainers/paires}}

## NkString : la chaîne de caractères

Une [[NkString]] garde du texte. Elle grandit toute seule, et se termine toujours par le caractère nul, donc tu peux la passer à une fonction C avec `CStr()`. Les petits textes sont rangés dans l'objet lui-même, sans allocation.

Pour créer et assembler :

- `NkString s = "texte";` crée. `a + b` colle deux chaînes. `s += "suite"` et `s.Append(...)` ajoutent à la fin.
- `Length()` ou `Size()` donnent le nombre de caractères, `Empty()` dit si elle est vide.

{{extrait:Foundation/NKContainers/chaines#creer}}

Pour chercher, `Contains`, `StartsWith`, `EndsWith` répondent par oui ou non. `Find(texte)` et `RFind(texte)` rendent une position, ou `NkString::npos` quand le texte manque. `SubStr(début, nombre)` extrait un morceau.

{{extrait:Foundation/NKContainers/chaines#chercher}}

Pour modifier : `Trim()` retire les espaces aux deux bouts, `ToUpper()` et `ToLower()` changent la casse, `Replace(position, nombre, texte)` remplace un morceau, `Insert(position, texte)` en ajoute, `Erase(position, nombre)` en retire. Ces méthodes changent la chaîne elle-même.

{{extrait:Foundation/NKContainers/chaines#modifier}}

Pour lire un nombre dans un texte, `ToInt(variable)` rend vrai si le texte est bien un nombre. `ToInt32(défaut)` rend le nombre, ou la valeur par défaut. Il existe aussi `ToFloat`, `ToDouble`, `ToBool` et d'autres.

{{extrait:Foundation/NKContainers/chaines#nombres}}

## NkStringView : regarder sans copier

Un [[NkStringView]] est une fenêtre sur un texte qui existe déjà. Il ne copie rien et ne possède rien. C'est parfait pour lire un morceau d'un grand texte. Il a `Left(n)`, `Right(n)`, `Mid(début, nombre)`, `Trimmed()`, `Find`, `StartsWith`, et d'autres.

{{extrait:Foundation/NKContainers/chaines#vue}}

> [!attention] La vue ne garde rien en vie
> Si le texte d'origine est détruit ou change de place, la vue pointe dans le vide. Ne garde pas une vue plus longtemps que son texte.

> [!attention] NkString vers NkStringView
> Écrire `NkStringView vue = chaine;` est refusé par le compilateur (la conversion est ambiguë). Écris `chaine.View()`.

## Découper et assembler

Les fonctions de `NKContainers/String/NkStringAlgorithms.h` vivent dans l'espace `nkentseu::string`. `NkSplitEach(texte, séparateur, fonction)` appelle ta fonction pour chaque morceau, sans rien allouer. `NkJoin(morceaux, séparateur)` colle des morceaux avec un séparateur.

{{extrait:Foundation/NKContainers/chaines#decouper}}

{{exemple:Foundation/NKContainers/chaines}}

> [!attention] Problème connu : NkSplit avec NkVector
> Les fonctions `NkSplit`, `NkSplitAny`, `NkSplitNoEmpty`, `NkSplitN` et `NkSplitLines` ajoutent leurs morceaux avec `push_back`, un nom que [[NkVector]] n'a pas (il a `PushBack`). Elles ne marchent donc pas avec [[NkVector]] aujourd'hui. Utilise `NkSplitEach`.

## NkFormat et NkPrintln : écrire du texte

`NkFormat("... {} ...", valeurs)` remplace chaque `{}` par une valeur, dans l'ordre, et rend une [[NkString]]. `NkPrintln` fait pareil et écrit le résultat dans la console, avec un retour à la ligne. `NkPrint` écrit sans retour à la ligne. `NkEPrint` et `NkEPrintln` écrivent dans la sortie d'erreur.

{{extrait:Foundation/NKContainers/formatage#simple}}

Dans les accolades, tu peux ajouter un format après deux-points : `{:5}` (largeur 5), `{:<5}` (à gauche), `{:>5}` (à droite), `{:^5}` (centré), `{:05}` (zéros devant), `{:+}` (avec le signe), `{:.2f}` (deux chiffres après la virgule), `{:x}` (hexadécimal), `{:#x}` (avec `0x`), `{:b}` (binaire), `{:,}` (séparateur de milliers).

{{extrait:Foundation/NKContainers/formatage#nombres}}

Pour assembler un long texte morceau par morceau, un [[NkStringBuilder]] évite de recopier à chaque ajout. `Append(valeur)` accepte du texte, des nombres et des booléens. `operator<<` fait pareil. `ToString()` rend la chaîne finale.

{{extrait:Foundation/NKContainers/formatage#constructeur}}

{{exemple:Foundation/NKContainers/formatage}}

> [!attention] Problème connu : afficher un conteneur
> `NkPrintln("{}", vecteur)` ne compile pas aujourd'hui avec un [[NkVector]], alors que le fichier `NkFormat.h` prévoit d'écrire les conteneurs. En attendant, écris les éléments un par un, comme dans l'exemple du vecteur.

> [!attention] Un {} par valeur
> Le nombre d'accolades doit correspondre au nombre de valeurs.

## Pour aller plus loin

NKContainers contient aussi [[NkUnorderedMap]] (une autre table de hachage), [[NkPool]] (des objets de même taille), [[NkBTree]], [[NkBinaryTree]], [[NkTrie]], [[NkGraph]], [[NkQuadTree]] et [[NkOctree]], les itérateurs, `NkFunction` pour passer des fonctions, et les conversions de texte (UTF-8, UTF-16, UTF-32, Base64). Ils sont dans la référence.

- Le tutoriel [Ton premier programme avec NKContainers](@/apprendre/nkcontainers-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKContainers](@/guides/exemples-nkcontainers).
- La [référence de NKContainers](@/reference/foundation/nkcontainers) liste chaque type et chaque fonction, avec sa signature.
