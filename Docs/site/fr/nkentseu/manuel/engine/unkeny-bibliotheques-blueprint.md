---
titre: Unkeny : les bibliothèques de fonctions Blueprint
resume: Un Blueprint qui n'a que des fonctions, sans aucun événement, est une bibliothèque : d'autres Blueprint en héritent par la Classe parente (comme UKOutils dans UKBlob). Une fonction a 256 registres au plus : coupe-la en fonctions nommées. Un nœud renommé est redirigé vers son nom neuf à l'ouverture. Les conteneurs (tableau, dictionnaire, ensemble) y sont aussi expliqués.
ordre: 58
menu: Bibliothèques Blueprint
rubrique: scripts
cles: unkeny blueprint bibliothèque fonctions function library sans événement classe parente hériter ukoutils ukblob registres 256 trop de registres couper redirection core redirects renommer string to int or default tableau dictionnaire ensemble array map set conteneur indice clé
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Les bibliothèques de fonctions Blueprint

Cette page t'apprend à écrire un calcul une seule fois pour le réutiliser dans plusieurs Blueprint, et à garder plusieurs valeurs dans une seule variable.

Une **bibliothèque** est un Blueprint qui ne contient que des **fonctions** (des calculs que d'autres Blueprint peuvent appeler). **Hériter** d'un Blueprint, c'est reprendre ses fonctions.

Quand deux Blueprint ont besoin du même calcul (un mélange de deux valeurs, un sinus, un texte de score), tu ne le
recopies pas : tu l'écris UNE fois dans une BIBLIOTHÈQUE de fonctions, comme la Blueprint Function Library d'Unreal.

## Un Blueprint sans événement

Un Blueprint dont le panneau « Mon Blueprint » n'a que des « Fonctions », et aucun nœud « Événement », se compile :
c'est une bibliothèque. Le jeu d'exemple UKBlob en a une, UKOutils : Melange, Sin, le texte des milliers... sans un
seul événement.

Un Blueprint qui n'a ni événement ni fonction reste refusé, avec ce message :
`aucun événement : un Blueprint commence par un nœud « Événement » (une bibliothèque, elle, n'a que des fonctions)`.

Ses variables restent permises : notre format n'a pas encore de variables locales aux fonctions, et UKOutils se sert
des siennes comme de variables de travail. Elles comptent avec celles du Blueprint qui en hérite, sur la même entité.

## S'en servir : la Classe parente

Pour qu'un Blueprint appelle les fonctions de la bibliothèque, il en HÉRITE. Dans « Réglages de classe », écris son
chemin dans le champ « Classe parente » (par exemple `Contenu/Scripts/Outils.nkbp`) ; la note dessous dit alors de
qui il hérite (« Hérite de ... »). Les fonctions de la bibliothèque apparaissent au clic droit, comme les tiennes.
Dans UKBlob, Titre et Niveau héritent ainsi d'UKOutils. Un champ vide : le Blueprint hérite de Script 2D
(NkScript2D).

![Le Blueprint UsageBibliotheque appelle « Melange », une fonction d'UKOutils : ses entrées a, b, t et sa sortie r sont sur le nœud.](images/unkeny-biblio-appel-melange.webp)

## Tableaux, dictionnaires et ensembles

Une seule variable peut garder plusieurs valeurs. Un Blueprint connaît trois sortes de conteneurs, comme Array, Map
et Set chez Unreal.

| Conteneur | Ce qu'il garde | Type de la variable | Rangés dans la palette |
| --- | --- | --- | --- |
| Tableau | des valeurs dans l'ordre, numérotées à partir de 0 (l'indice) | `tableau entier` | Array |
| Dictionnaire | des paires clé et valeur (une valeur par clé) | `dictionnaire entier entier` | Map |
| Ensemble | des valeurs sans doublon | `ensemble entier` | Set |

![Les variables du Blueprint Conteneurs : « scores » est un tableau, « prix » un dictionnaire, « vus » un ensemble.](images/unkeny-biblio-variables-conteneurs.webp)

Les nœuds portent les noms d'Unreal : Add, Get, Find, Contains, Remove, Length. Le type suit entre parenthèses, par
exemple « Add (Integer) ».

**Un tableau.** Une variable `scores` de type `tableau entier`. Add 4, puis Add 5, puis Add 6. Get à l'indice 1 rend 5.
Length rend 3.

![Le nœud « Add (Integer) » ajoute une valeur au tableau « scores » : ici 4, puis 5.](images/unkeny-biblio-noeud-tableau.webp)

**Un dictionnaire.** Une variable `prix` de type `dictionnaire entier entier`. Add (Map) avec la clé 2 et la valeur 20.
Find (Map) avec la clé 2 rend 20, et « trouvé » vaut vrai. Avec la clé 7, absente, il rend 0 et « trouvé » vaut faux.

**Un ensemble.** Une variable `vus` de type `ensemble entier`. Add (Set) 5, puis encore 5 : Length (Set) rend 1, car un
ensemble ne garde pas de doublon. Contains (Set) 5 rend vrai.

### Un nœud dont personne ne lit le résultat ne fait rien

Get, Find, Contains et Length sont des nœuds purs : ils n'ont pas de fil d'exécution et ne s'exécutent que si un autre
nœud lit leur résultat. Branche donc leur sortie quelque part (une variable, un Branch, un Print String).

### Trois règles qui surprennent quand on vient du C++

Un nœud de données se lit au moment où on l'utilise, pas là où tu l'as posé. Dans un Blueprint écrit en texte,
`$x = element $t 0`, puis `poser $t 0 5`, puis un Print String de `$x` affiche 5 : l'élément est relu après
`poser`. Pour garder la valeur d'avant, fige-la dans une variable (`ecrire avant $x`, avant `poser`) et lis cette
variable ensuite.

Une fonction se déclare avant d'être appelée : écris `fonction Charger $n entier` plus haut que le premier appel à
`Charger`, sinon l'écriture du Blueprint refuse cet appel.

`entier()` arrondit vers le bas : `entier(-2.5)` vaut -3, alors que le C++ (`static_cast<int>`) tronque vers zéro et
donne -2. Pour tronquer vers zéro comme en C++, utilise `natif unkeny.conv.reel_entier` (To Int (Float, Truncate)).
Les deux s'accordent sur un nombre positif ; ils diffèrent dès qu'il est négatif, une coordonnée sous zéro par
exemple.

### Une erreur ne bloque pas le jeu

Un indice qui sort du tableau, ou une clé absente, rend 0 et « trouvé » vaut faux : le script continue. Le Journal
le dit, avec la taille du conteneur. Chaque message ne s'écrit qu'une fois par entité, même si le nœud tourne à
chaque image :

```text
[script] Inventaire sur « Heros » : indice 50 hors du tableau (taille 3) (le script continue)
[script] Inventaire sur « Heros » : clé 7 absente du dictionnaire (taille 3) (le script continue)
```

## Pour aller plus loin

Les tables de données, qui gardent les chiffres hors des fonctions, ont leur page :
[les tables de données](@/manuel/engine/unkeny-tables-de-donnees).

### La fonction de bibliothèque, sans instance

Le panneau « Mon Blueprint » a aussi une section « Bibliothèques de fonctions » (« + Ajouter », puis
« Bibliothèques de fonctions »). Une fonction rangée là n'a PAS d'instance, comme dans une Blueprint Function Library :

- elle ne lit ni n'écrit aucune variable de la classe, n'emploie pas « soi » ni un répartiteur d'événements ;
- elle n'appelle que d'autres fonctions de bibliothèque.

Sinon la compilation le dit : `la fonction de bibliothèque « Angle » n'a pas d'instance : ni variable de la classe,
ni « soi », ni répartiteur`. C'est la bonne place pour un calcul pur (un angle, une distance) que n'importe quel
Blueprint peut appeler sans rien supposer de son entité.

### 256 registres par fonction : coupe en fonctions

La machine des Blueprint donne à chaque fonction 256 registres au plus (un registre par valeur intermédiaire). Une
fonction trop longue est refusée, avec son nom et son compte :
`trop de registres (fonction « Sin » : 320 registres, 256 au plus) : coupe-la en fonctions (des fonctions nommées,
chacune sous la limite)`.

La limite ne bouge pas (le format est partagé avec Noge). La réponse est celle que conseille Unreal : couper la
fonction en fonctions NOMMÉES, chacune avec ses propres registres. C'est aussi plus lisible. UKOutils l'a fait pour
Sin : d'un seul tenant elle demandait 320 registres ; elle est devenue SinTours (retirer les tours complets),
SinUnTour (ramener entre moins pi et pi), puis la série. Les mêmes calculs dans le même ordre : les mêmes chiffres.

### Les redirections : un nœud renommé s'ouvre quand même

Quand un nœud d'Unkeny change de nom, tes Blueprint déjà écrits ne cassent pas : comme les Core Redirects d'Unreal,
Unkeny garde une table « ancien nom, nom neuf ». À l'ouverture, un nœud à l'ancien nom prend son nom neuf et son
libellé ; l'enregistrement écrit le nom neuf. Un jeu déjà compilé qui appelle l'ancien nom est redirigé de même au
chargement. Une ligne s'ajoute à chaque renommage, et aucune n'est jamais retirée.

| Ancien nœud | Nœud neuf | Pourquoi |
| --- | --- | --- |
| String To Int (`unkeny.texte.vers_entier`) | String To Int Or Default (`unkeny.texte.vers_entier_ou_defaut`) | une entrée `défaut` et une sortie `réussi` |
| String To Float (`unkeny.texte.vers_reel`) | String To Float Or Default (`unkeny.texte.vers_reel_ou_defaut`) | la même chose pour un réel |
