---
titre: NKReflection : lire et modifier tes classes sans les connaître
resume: Rendre une classe visible à l'exécution, lister ses membres, les lire et les écrire par leur nom, appeler une méthode, créer un objet à partir d'un nom, nommer les valeurs d'une énumération.
ordre: 80
versions: dev
cles: réflexion reflection introspection type classe propriété méthode variant inspecteur énumération enum registre usine factory
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## À quoi il sert

En C++, une classe n'existe que pendant la compilation. Une fois le programme lancé, personne ne sait plus que `Monstre` a un membre `vie`. NKReflection garde cette information. Avec lui, ton programme peut :

- **lister** les membres d'une classe et dire leur type ;
- **lire et écrire** un membre à partir de son nom, écrit dans un texte ;
- **appeler** une méthode à partir de son nom ;
- **créer** un objet à partir du nom de sa classe ;
- **nommer** les valeurs d'une énumération.

C'est ce qu'il faut pour un panneau d'édition (l'inspecteur d'un éditeur), pour sauvegarder un objet sans écrire le code à la main (c'est le travail de [NKSerialization](@/manuel/system/nkserialization)), ou pour brancher un langage de script.

Le prix à payer : tu dois dire toi-même quelles classes et quels membres sont visibles. NKReflection ne lit pas ton code, il lit ce que tu lui déclares avec quelques macros.

## Quand l'utiliser

- Tu écris un éditeur et tu veux afficher les réglages d'un objet sans écrire un panneau par classe : l'inspecteur.
- Tu veux sauvegarder ou charger des objets : NKSerialization s'appuie sur NKReflection.
- Tu veux qu'un fichier de données dise « crée un `Monstre` » : l'usine.

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKReflection"])
```

Dans un fichier C++, un seul en-tête donne l'essentiel. Les trois suivants servent aux valeurs, à l'inspecteur et aux énumérations :

```cpp fragment
#include "NKReflection/NkReflection.h"        // types, classes, propriétés, méthodes, registre, macros
#include "NKReflection/NkReflectVariant.h"    // NkReflectVariant, une valeur sans type fixe
#include "NKReflection/NkInspector.h"         // lister et modifier les propriétés par leur nom
#include "NKReflection/NkEnumDescriptor.h"    // NKENTSEU_REFLECT_ENUM, NkEnumToString

using namespace nkentseu;
using namespace nkentseu::reflection;   // NkType, NkClass, NkProperty, NkMethod, NkRegistry...
```

Les types de NKReflection vivent dans `nkentseu::reflection`. Les macros n'ont pas d'espace de noms.

## Les types et les valeurs

Un [[NkType]] est la fiche d'un type : sa taille (`GetSize()`), son alignement (`GetAlignment()`) et sa catégorie (`GetCategory()`), une valeur de [[NkTypeCategory]] comme `NK_INT32`, `NK_FLOAT32`, `NK_STRING` ou `NK_CLASS`. `NkTypeOf<T>()` rend la fiche de `T`. `IsPrimitive()`, `IsClass()`, `IsEnum()`, `IsPointer()`, `IsReference()` et `IsArray()` répondent par oui ou non.

{{extrait:System/NKReflection/types_et_valeurs#types}}

Le registre, [[NkRegistry]], garde ces fiches. `NkRegistry::Get()` rend l'unique registre du programme. `GetType<T>()` rend la fiche de `T`, et `FindType(nom)` la cherche par son nom.

{{extrait:System/NKReflection/types_et_valeurs#registre}}

### NkReflectVariant : une valeur sans type fixe

Un [[NkReflectVariant]] garde une valeur et sa catégorie. On l'utilise quand on ne connaît pas le type à l'avance, par exemple pour lire un membre dont on ne sait que le nom.

- `NkReflectVariant::From<T>(valeur)` le crée.
- `Get<T>(sortie)` rend `true` et remplit `sortie` si le type est bon.
- `GetOr<T>(defaut)` rend la valeur, ou ton défaut si le type ne convient pas.
- `ToInt64()`, `ToFloat64()`, `ToBool()` et `ToString()` convertissent.
- `IsValid()` dit s'il contient une valeur. `Clear()` le vide.

{{extrait:System/NKReflection/types_et_valeurs#variant}}

La copie d'un variant est profonde : changer ou vider la source ne touche pas la copie.

{{extrait:System/NKReflection/types_et_valeurs#chaine}}

{{exemple:System/NKReflection/types_et_valeurs}}

## Rendre une classe visible

Trois macros suffisent.

- `NKENTSEU_REFLECT_CLASS(Classe)` se met au début de la classe. Elle ajoute `GetStaticClass()` (la fiche de la classe) et `GetClass()` (la même, mais virtuelle, donc juste même à travers une référence de base).
- `NKENTSEU_REFLECT_PROPERTY(membre)` se met juste après la déclaration d'un membre. `NKENTSEU_PROPERTY(Type, membre)` fait les deux d'un coup : elle déclare le membre et le rend visible.
- `NKENTSEU_REGISTER_CLASS(Classe)` met la classe dans le registre. Écris-la dans un fichier `.cpp`, jamais dans un en-tête.

> [!attention] Remets `public:` après chaque macro
> `NKENTSEU_REFLECT_CLASS` termine par `private:`. Écris `public:` avant chaque membre, comme dans l'exemple.

> [!attention] Un avertissement de clang à taire autour de la classe
> `NKENTSEU_REFLECT_CLASS` ajoute une méthode virtuelle. La classe n'est plus de « disposition standard », et clang écrit l'avertissement `-Winvalid-offsetof` pour chaque membre rendu visible. Entoure la classe de `NKENTSEU_DISABLE_WARNING_PUSH`, `NKENTSEU_DISABLE_WARNING_CLANG("-Winvalid-offsetof")` et, après elle, `NKENTSEU_DISABLE_WARNING_POP`. Les décalages restent justes pour une classe sans base virtuelle.

{{extrait:System/NKReflection/classes_et_proprietes#classe}}

Une fois la classe inscrite, on la trouve par son nom avec `NkRegistry::Get().FindClass("Monstre")`. Une classe inconnue donne un pointeur nul : teste toujours avant d'utiliser. Une [[NkClass]] donne son nom (`GetName()`), sa taille (`GetSize()`), le nombre de ses propriétés (`GetPropertyCount()`) et chacune d'elles (`GetPropertyAt(i)`, ou `GetProperty("nom")`).

{{extrait:System/NKReflection/classes_et_proprietes#liste}}

Une [[NkProperty]] connaît son nom (`GetName()`), son type (`GetType()`) et sa place dans l'objet (`GetOffset()`). Pour lire ou écrire sans connaître le type, passe par un variant : `GetValueGeneric(&objet)` rend la valeur, `SetValueGeneric(&objet, variant)` l'écrit et rend `true` si l'écriture a eu lieu. Un nombre écrit dans un membre d'un autre type de nombre est converti.

{{extrait:System/NKReflection/classes_et_proprietes#valeurs}}

### L'héritage

Une classe dérivée déclare seulement ses propres membres. Pour qu'elle connaisse sa base, appelle une fois `SetBaseClass`. Ensuite `GetProperty` cherche aussi dans la base, `GetTotalPropertyCount()` compte tout, et `IsSubclassOf` répond à la question « est-ce une sorte de ? ».

> [!attention] La fiche d'une classe est constante
> `GetStaticClass()` rend une référence constante. Pour appeler `SetBaseClass`, `AddMethod`, `SetConstructor` ou `SetDestructor`, il faut retirer le `const` avec `const_cast<NkClass&>(...)`, comme dans les exemples. Fais-le au début du programme, avant que d'autres fils lisent la classe.

{{extrait:System/NKReflection/classes_et_proprietes#heritage}}

{{exemple:System/NKReflection/classes_et_proprietes}}

## Appeler une méthode par son nom

Une [[NkMethod]] décrit une méthode : son nom, le type qu'elle rend (`GetReturnType()`), ses paramètres (`GetParameterCount()`, `GetParameterType(i)`) et si elle est constante (`IsConst()`).

`NkMethod::MakeFromClassMember(&Classe::Methode, "Nom", NkTypeOf<Type>())` la crée, liée à la classe. Une seule méthode sert alors tous les objets : tu donnes l'objet à chaque appel. Pour une méthode qui ne rend rien, le troisième argument est `NkTypeOf<void>()`.

Pour l'appeler :

- `Invoke(&objet, arguments)` prend un tableau de pointeurs vers les arguments et rend un pointeur brut vers le résultat (ou `nullptr`). C'est à toi de savoir quel type il désigne.
- `InvokeVariant(&objet, variants, nombre)` prend et rend des [[NkReflectVariant]]. C'est le plus sûr, et c'est ce qu'emploient les scripts.

{{extrait:System/NKReflection/methodes_et_usine#methodes}}

{{extrait:System/NKReflection/methodes_et_usine#variant}}

Pour retrouver une méthode par son nom, range-la dans sa classe avec `AddMethod`, puis cherche avec `GetMethod("Nom")`. Un nom inconnu donne `nullptr`.

> [!attention] Garde la méthode vivante
> `AddMethod` garde l'adresse de ta [[NkMethod]], elle ne la copie pas. Déclare-la `static`, comme dans l'exemple, ou garde-la dans une variable qui vit aussi longtemps que le programme.

{{extrait:System/NKReflection/methodes_et_usine#dans_la_classe}}

## Créer un objet à partir d'un nom

Pour que `CreateInstanceByName("Vie")` fonctionne, donne à la classe un constructeur et un destructeur avec `SetConstructor` et `SetDestructor`. Chacun est une petite fonction : l'un rend un `void*` vers un objet neuf, l'autre détruit un objet. `DestroyInstanceByName(nom, objet)` détruit avec le destructeur de la classe. Un nom inconnu donne `nullptr`.

{{extrait:System/NKReflection/methodes_et_usine#usine}}

{{exemple:System/NKReflection/methodes_et_usine}}

Quelques fonctions de contrôle existent aussi : `Initialize()` (facultative : le registre se prépare tout seul), `GetRegisteredClassCount()`, `GetRegisteredTypeCount()`, `ValidateRegistry()` qui vérifie que le registre est cohérent, et `DumpRegistry()` qui l'écrit dans le journal.

## L'inspecteur : lister et modifier par le nom

Les fonctions de `NkInspector.h` servent aux éditeurs. `EnumerateEditableProperties(objet)` rend, pour chaque propriété visible de l'objet (et de ses bases), un [[NkEditableProperty]] : le nom (`name`), le nom d'affichage (`displayName`), la catégorie, une copie de la valeur (`value`), et les détails utiles à un panneau : `hasRange` avec `rangeMin` et `rangeMax`, `tooltip`, `group`, `readOnly`, `hidden`.

Les détails viennent de drapeaux, des valeurs de [[NkReflectMeta]] que tu passes avec `NKENTSEU_PROPERTY_FLAGS(Type, nom, drapeaux)`, par exemple `NK_REFLECT_RANGE`, `NK_REFLECT_READONLY` ou `NK_REFLECT_HIDE_EDITOR`. Tu règles la plage, l'aide et le nom d'affichage sur la fiche de la propriété, avec `SetRange`, `SetTooltip` et `SetDisplayName`. La fiche s'obtient par `Classe::Get<nom>Property()` : pour un membre `volume`, c'est `Classe::GetvolumeProperty()`.

{{extrait:System/NKReflection/inspecteur_et_enums#classe}}

{{extrait:System/NKReflection/inspecteur_et_enums#details}}

La liste ne contient pas les propriétés marquées `NK_REFLECT_HIDE_EDITOR`.

{{extrait:System/NKReflection/inspecteur_et_enums#lister}}

Pour lire et écrire par le nom : `GetPropertyByName(objet, "nom")` rend un variant (invalide si le nom est inconnu), `SetPropertyByName(objet, "nom", variant)` et `SetPropertyValue(objet, "nom", valeur)` rendent `true` si l'écriture a eu lieu. Une propriété inconnue ou en lecture seule rend `false` et ne change rien. Pour une propriété en lecture seule, un avertissement est aussi écrit dans le journal.

{{extrait:System/NKReflection/inspecteur_et_enums#modifier}}

## Les énumérations

Une énumération se déclare visible avec `NKENTSEU_REFLECT_ENUM(Type, valeur1, valeur2, ...)`, dans un fichier `.cpp`. La liste va jusqu'à 16 valeurs. `NkEnumToString(valeur)` rend le nom (ou `nullptr` si la valeur est inconnue), `NkEnumFromString("nom", sortie)` fait le chemin inverse et rend `true` si le nom existe. Le [[NkEnumDescriptor]] de l'énumération, que donne `NkEnumRegistry::Get().FindFor<Type>()`, liste les valeurs avec `GetCount()` et `GetEntryAt(i)`.

{{extrait:System/NKReflection/inspecteur_et_enums#enums}}

{{exemple:System/NKReflection/inspecteur_et_enums}}

## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKReflection](@/apprendre/nkreflection-premiers-pas) construit un programme pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKReflection](@/guides/exemples-nkreflection).
- La [référence de NKReflection](@/reference/system/nkreflection) liste chaque type et chaque fonction, avec sa signature.
