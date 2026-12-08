---
titre: Unkeny: Blueprint data tables
resume: A .nkdonnees file in Contenu/Donnees stores a game's numbers (levels, enemies, prices) as tables, like Unreal's DataTable; a Blueprint reads one cell with the Get Data Table nodes, in the editor as in the exported game, which carries the tables along.
ordre: 57
menu: Data tables
rubrique: donnees
cles: unkeny blueprint table data datatable nkdonnees contenu donnees get data table row count float integer string unkeny.donnees.lignes unkeny.donnees.reel unkeny.donnees.entier unkeny.donnees.texte levels ukblob export log
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Blueprint data tables

This page teaches you to store your game's numbers in a table, then to read them in a Blueprint.

A **Blueprint** is a script made of nodes joined by wires. A **data table** is a list of rows and columns, written in a text file: for example one row per level, with its length and its number of coins. It works like Unreal's DataTable.

A game's numbers (the length of a level, where the coins go, the strength of a bounce) do not belong in the nodes of
a Blueprint: you store them in a DATA TABLE, like Unreal's DataTable. The Blueprint keeps the logic; the table keeps
the values, and you change them without touching the graph.

## Where a table lives

A table lives in a `.nkdonnees` text file, stored in the project's `Contenu/Donnees` folder. One file holds several
tables. The UKBlob sample game has one: `Labo/UKBlob/Contenu/Donnees/Niveaux.nkdonnees` (the five levels, their
rounds, their bounces, their water).

![The « Donnees » (Data) folder of the Contenu (Content): the file Niveaux is a « Fichier » (File) there, and the status bar says « pas d'éditeur pour ce type » (no editor for this type): a table is written in a text editor.](images/unkeny-tables-fichier-donnees.webp)

In a node, a table is named "file/table": `Niveaux/Rondes1` is the `[Rondes1]` table of the file
`Contenu/Donnees/Niveaux.nkdonnees`.

## Writing a table

```text
# A line starting with # is a comment.
[Niveaux]
titre theme longueur drapeau mort pieces
"LA FORÊT" foret 150.000 145.000 -6.000 50
"LE LAC" lac 150.000 145.000 -6.000 41

[Rondes1]
x a b
52.000 48.000 58.000
88.000 80.000 96.000
```

- `[Name]` opens a table; it runs until the next table.
- The first line after `[Name]` gives the COLUMNS, separated by spaces.
- Each following line is a record; the first one is row 0.
- A text with spaces is written between quotes: `"LA FORÊT"`.
- Empty lines and comments (`#`) do not count.

## Reading a cell in a Blueprint

Right-click in the graph, then search "Data Table": four pure nodes (no execution arrow).

| Node | Inputs | Output | Native name |
| --- | --- | --- | --- |
| Get Data Table Row Count | `table` | `lignes` (integer) | `unkeny.donnees.lignes` |
| Get Data Table Float | `table`, `ligne`, `colonne` | `valeur` (float) | `unkeny.donnees.reel` |
| Get Data Table Integer | `table`, `ligne`, `colonne` | `valeur` (integer) | `unkeny.donnees.entier` |
| Get Data Table String | `table`, `ligne`, `colonne` | `valeur` (string) | `unkeny.donnees.texte` |

The pin names are the editor's (French): `ligne` is the row, `colonne` the column, `valeur` the value.

To place the coins of a level: Get Data Table Row Count on `Niveaux/Rondes1` gives the number of coins, then a loop
from 0 to that number minus one reads Get Data Table Float with `ligne` = the index and `colonne` = `x`.

![The LectureTable Blueprint: « Get Data Table Row Count » gives the number of rows of the table, « Get Data Table Float » reads one cell (row 0, column x).](images/unkeny-tables-blueprint-lecture.webp)

A number is read as in Unkeny's other languages (the text, then a double, then the game's float): the same table
gives the same numbers in Blueprint, C++ and Lua. Get Data Table Integer refuses a cell that is not an integer
(`150.000` is not one).

## Going further

### When a cell is missing

A missing table, row or column does not crash the game: the node returns 0 (or an empty string) and the Log says
why, with the `[donnees]` prefix:

- `table inconnue : « Niveaux/Rondes9 » (pas de section [Rondes9])`: the table does not exist in the file;
- `fichier introuvable : <path>`: the file is not in `Contenu/Donnees`;
- `colonne inconnue : y`; `ligne 12 hors de la table (3 lignes)`; `pas un nombre`; `pas un entier`.

### In the editor and in the exported game

There is nothing to set. In the editor, the node looks for `Contenu/Donnees` in the open project's folder. In the
exported game, it looks for it in the game's folder: the same fallback as the user interfaces (the assets folder,
set when the game loads).

The export (Build, for Windows as for Android) CARRIES the tables: every `.nkdonnees` of the Content goes with the
game, under the same path (`Contenu/Donnees/Niveaux.nkdonnees`), like the `.nkgui` interfaces. The exported game
therefore reads the same values as Play in the editor (see also [the game interface](@/manuel/engine/unkeny-interface)).

A file is read the first time a node asks for it, then kept in memory for the rest of the game. If you change a
`.nkdonnees` while the editor is open, the next Play reads it again (its date has changed): no need to restart the
editor. During a game, a table does not change.
