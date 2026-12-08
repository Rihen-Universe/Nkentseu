---
titre: Unkeny : les tables de données des Blueprint
resume: Un fichier .nkdonnees de Contenu/Donnees range les chiffres d'un jeu (niveaux, ennemis, prix) en tables, comme la DataTable d'Unreal ; un Blueprint en lit une case avec les nœuds Get Data Table, dans l'éditeur comme dans le jeu exporté, qui emporte les tables.
ordre: 57
menu: Tables de données
rubrique: donnees
cles: unkeny blueprint table données datatable nkdonnees contenu donnees get data table row count float integer string unkeny.donnees.lignes unkeny.donnees.reel unkeny.donnees.entier unkeny.donnees.texte niveaux ukblob export journal
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Les tables de données des Blueprint

Cette page t'apprend à ranger les chiffres de ton jeu dans une table, puis à les lire dans un Blueprint.

Un **Blueprint** est un script fait de nœuds reliés par des fils. Une **table de données** est une liste de lignes et de colonnes, écrite dans un fichier texte : par exemple une ligne par niveau, avec sa longueur et son nombre de pièces. Elle fonctionne comme la DataTable d'Unreal.

Les chiffres d'un jeu (la longueur d'un niveau, la place des pièces, la force d'un rebond) n'ont rien à faire dans
les nœuds d'un Blueprint : tu les ranges dans une TABLE DE DONNÉES, comme la DataTable d'Unreal. Le Blueprint garde
la logique ; la table garde les valeurs, et tu les changes sans toucher au graphe.

## Où vit une table

Une table vit dans un fichier texte `.nkdonnees`, rangé dans le dossier `Contenu/Donnees` du projet. Un fichier
porte plusieurs tables. Le jeu d'exemple UKBlob en a un : `Labo/UKBlob/Contenu/Donnees/Niveaux.nkdonnees` (les cinq
niveaux, leurs rondes, leurs rebonds, leurs eaux).

![Le dossier « Donnees » du Contenu : le fichier Niveaux y est un « Fichier », et la barre d'état dit « pas d'éditeur pour ce type » : une table s'écrit dans un éditeur de texte.](images/unkeny-tables-fichier-donnees.webp)

Dans un nœud, une table se nomme « fichier/table » : `Niveaux/Rondes1` est la table `[Rondes1]` du fichier
`Contenu/Donnees/Niveaux.nkdonnees`.

## Écrire une table

```text
# Une ligne qui commence par # est un commentaire.
[Niveaux]
titre theme longueur drapeau mort pieces
"LA FORÊT" foret 150.000 145.000 -6.000 50
"LE LAC" lac 150.000 145.000 -6.000 41

[Rondes1]
x a b
52.000 48.000 58.000
88.000 80.000 96.000
```

- `[Nom]` ouvre une table ; elle va jusqu'à la table suivante.
- La première ligne après `[Nom]` donne les COLONNES, séparées par des espaces.
- Chaque ligne suivante est un enregistrement ; la première est la ligne 0.
- Un texte qui contient des espaces s'écrit entre guillemets : `"LA FORÊT"`.
- Les lignes vides et les commentaires (`#`) ne comptent pas.

## Lire une case dans un Blueprint

Clic droit dans le graphe, puis cherche « Data Table » : quatre nœuds purs (sans flèche d'exécution).

| Nœud | Entrées | Sortie | Nom du natif |
| --- | --- | --- | --- |
| Get Data Table Row Count | `table` | `lignes` (entier) | `unkeny.donnees.lignes` |
| Get Data Table Float | `table`, `ligne`, `colonne` | `valeur` (réel) | `unkeny.donnees.reel` |
| Get Data Table Integer | `table`, `ligne`, `colonne` | `valeur` (entier) | `unkeny.donnees.entier` |
| Get Data Table String | `table`, `ligne`, `colonne` | `valeur` (texte) | `unkeny.donnees.texte` |

Pour placer les pièces d'un niveau : Get Data Table Row Count sur `Niveaux/Rondes1` donne le nombre de pièces, puis
une boucle de 0 à ce nombre moins un lit Get Data Table Float avec `ligne` = l'indice et `colonne` = `x`.

![Le Blueprint LectureTable : « Get Data Table Row Count » rend le nombre de lignes de la table, « Get Data Table Float » lit une case (ligne 0, colonne x).](images/unkeny-tables-blueprint-lecture.webp)

Un nombre est lu comme dans les autres langages d'Unkeny (le texte, puis le réel double, puis le réel du jeu) : la
même table donne les mêmes chiffres en Blueprint, en C++ et en Lua. Get Data Table Integer refuse une case qui n'est
pas un entier (`150.000` n'en est pas un).

## Pour aller plus loin

### Quand une case manque

Une table, une ligne ou une colonne absente ne plante pas le jeu : le nœud rend 0 (ou un texte vide) et le Journal
dit pourquoi, avec le préfixe `[donnees]` :

- `table inconnue : « Niveaux/Rondes9 » (pas de section [Rondes9])` : la table n'existe pas dans le fichier ;
- `fichier introuvable : <chemin>` : le fichier n'est pas dans `Contenu/Donnees` ;
- `colonne inconnue : y` ; `ligne 12 hors de la table (3 lignes)` ; `pas un nombre` ; `pas un entier`.

### Dans l'éditeur et dans le jeu exporté

Tu n'as rien à régler. Dans l'éditeur, le nœud cherche `Contenu/Donnees` dans le dossier du projet ouvert. Dans le
jeu exporté, il le cherche dans le dossier du jeu : c'est le même repli que celui des interfaces (le dossier des
actifs, posé au chargement du jeu).

L'export (Construire, pour Windows comme pour Android) EMPORTE les tables : chaque `.nkdonnees` du Contenu part avec
le jeu, sous le même chemin (`Contenu/Donnees/Niveaux.nkdonnees`), comme les interfaces `.nkgui`. Le jeu exporté lit
donc les mêmes valeurs que Jouer dans l'éditeur (voir aussi [l'interface du jeu](@/manuel/engine/unkeny-interface)).

Un fichier est lu la première fois qu'un nœud le demande, puis gardé en mémoire pendant la partie. Si tu modifies un
`.nkdonnees` pendant que l'éditeur est ouvert, le Jouer suivant le relit (sa date a changé) : inutile de relancer
l'éditeur. Pendant une partie, une table ne change pas.
