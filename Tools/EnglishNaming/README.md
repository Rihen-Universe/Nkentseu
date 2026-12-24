# EnglishNaming : des noms anglais pour le code de Nkentseu, par un renommage rejouable

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## À quoi ça sert

Le code de Nkentseu doit pouvoir être repris demain par n'importe quel développeur. Les noms du code (classes,
structures, énumérations, fonctions, méthodes, variables) passent donc en anglais ; les commentaires de documentation
restent en français (décision de Rodolf du 24/12/2026 : la documentation publiée aura des versions en plusieurs
langues, tirées du français).

Le renommage se prépare dans un arbre à part (branche `documentation-anglais`) pendant que le travail continue sur
`main`. On ne fusionne pas les renommages : au moment du rattachement, on REJOUE l'outil sur le code du jour, avec la
même table. Les usages écrits entre-temps sont renommés comme les anciens.

## Les fichiers

| Fichier | Rôle |
|---|---|
| `rename_table.tsv` | La table de correspondance : module, genre, ancien nom qualifié, nouveau nom, portée, note. |
| `nk_rename.py` | Applique la table (`apply --module <M>`, obligatoire depuis le 24/12 ; `--all-modules` pour un rejeu), ou liste les anciens noms encore présents (`check`). Le repli texte (code que le compilateur ne voit pas) REFUSE un nom dans une directive (`#if defined(X)`, `#ifdef`, `#undef`...), comme nom ou paramètre de `#define`, ou qualifié par un type qui n'est pas le sien (`NkCullMode::NK_BACK`) ; un nom que le compilateur a vu désigner autre chose, ou défini par `#define`, n'est plus renommé comme texte. Dans les commentaires, une valeur d'énumération écrite comme un mot (`ProggyClean`) ne se remplace que qualifiée (`NkFontId::ProggyClean`). Le rapport (`--report`) liste `refused` et `not_distinctive` : à reprendre à la main s'il le faut. Banc : `banc_nk_rename.py [--tool ...]`. |
| `nk_survey.py` | Inventaire d'un module : ses déclarations, les mots de ses noms (marque `FR`), et la couverture de la documentation de son interface publique. Sert à remplir la table. |
| `nk_syntax_check.py` | `clang -fsyntax-only` sur les unités d'un dossier : erreurs et avertissements comptés (règle : zéro). |
| `nk_same_objects.py` | Banc d'équivalence : chaque unité compilée en objet (sans débogage) avant et après un changement de documentation ou de mise en forme ; les objets doivent être identiques octet pour octet. |
| `file_table.tsv`, `nk_rename_files.py` | Les noms de FICHIERS : `git mv` de chaque ligne et correction de toutes les mentions de son chemin (`#include`, `.jenga`, scripts, documents) ; `check` liste ce qui cite encore un ancien chemin. Un en-tête inclus hors des modules finis peut garder un renvoi à l'ancien nom (colonne `alias`). |
| `nk_doc_format.py` | Le FORMAT de la documentation (règle de Rodolf du 25/11) : `check` contrôle, au-dessus de chaque symbole public, un bloc `/** @brief ... */`, un `@param` par paramètre nommé, et un `@return` pour chaque fonction qui rend une valeur. Il rend 1 s'il manque quelque chose et sert de garde à la fusion. `skeleton` réécrit les blocs fautifs et ajoute les balises qui manquent avec le texte `À ÉCRIRE`, que `check` refuse : le texte s'écrit à la main. |
| `nk_author.py` | L'AUTEUR, partout (règle de Rodolf du 24/12) : `nk_author.py <racine> --module <M> [--check]` ramène chaque ligne d'auteur des fichiers maison du module (et de ses exemples sous `Docs/exemples/`) à « TEUGUIA TADJUIDJE Rodolf Séderis », en gardant la forme de la ligne et sa suite (licence), et ajoute `// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen` (`#` en Python, jenga, shell) en tête des fichiers qui n'en ont pas. Jamais le code tiers (dossiers sdk/, external/, vendor/, third_party/..., licence étrangère, autre auteur) ; un fichier qui n'est pas en UTF-8 valide est refusé (code 1). La ligne ajoutée décale les numéros de ligne : un objet qui garde `__LINE__` (assertions des tests) change, sans autre différence. Banc : `banc_nk_author.py` (18 cas). |
| `nk_enum_values.py` | Les VALEURS d'énumération à la convention (CONVENTIONS_CODE.md § 5.1, rappel de Rodolf du 24/12) : `NK_<Type sans Nk>_<Mots en Upper_Snake>`, même dans une `enum class`, sigles dans leur écriture (OpenGL, DX11, IK, UI, GPU). `nk_enum_values.py <racine> --module <M> [--db ... --db-root ...] [--header-include dir]` lit les constantes par le compilateur et écrit `tables/rename_<M>_enum.tsv` (second passage de nk_rename, appelants compris) ; `--check` rend 0 seulement si toutes les valeurs du module suivent la règle : c'est une condition de fusion. Le préfixe d'origine est retiré (`NK_`, le nom du type, un préfixe commun comme `MB_` : noté dans la ligne) ; une énumération enveloppée (`struct NkEventType { enum Value }`) prend le nom de sa structure ; une valeur écrite dans une chaîne du module est notée (la chaîne ne change pas : le format écrit reste lisible). Banc : `banc_nk_enum_values.py` (56 contrôles). |
| `tables/` | Une table par module pour les agents qui travaillent en parallèle (`rename_<Module>.tsv`, `files_<Module>.tsv`), passée par `--table` ; aucun conflit de fusion sur la table commune. |
| `french_words.txt` | Les mots français déjà repérés dans des noms ; se complète module par module. |
| `nk_clang.py`, `nk_compile_db.py` | Accès au compilateur (libclang) et à la base de compilation de Jenga. |

## Prérequis

- Le Python de MSYS2 : `C:/msys64/ucrt64/bin/python` (il a `clang.cindex` et `libclang.dll`) ;
- une base de compilation à jour : `Build/compile_commands.json`, écrite par Jenga à chaque construction.

## Comment le renommage décide

1. Les fichiers candidats sont ceux qui contiennent un ancien nom (recherche de mot entier, dans la portée de la ligne).
2. Le compilateur analyse chaque candidat avec les réglages de la vraie construction. Pour chaque référence ou
   déclaration de l'arbre syntaxique qui porte un ancien nom, on prend la position où le nom est ÉCRIT (même dans un
   argument de macro comme `ASSERT_TRUE(Egal(a, b))`), et on ne renomme que si la déclaration désignée est celle de la
   table (même nom qualifié, même genre). Un homonyme d'une autre classe n'est pas touché.
3. Le constructeur et le destructeur suivent leur classe ; une méthode virtuelle redéfinie dans une classe dérivée
   suit la méthode de base (sinon la redéfinition casserait en silence).
4. Ce que le compilateur ne voit pas (code d'une autre plateforme écarté par `#if`, corps de macro, fichier hors de
   la base) : renommé comme texte seulement si l'ancien nom est composé et distinctif (`LectureAnsi`, pas `valeur`).
   Sinon, le contexte écrit juste avant le nom décide, s'il ne laisse qu'un seul nouveau nom possible : `Proprio::nom`
   (membre ou énumérateur de `Proprio`), `x.nom` ou `p->nom` (membre d'une ligne portée par ce fichier), ou un nom
   nu (variable ou paramètre d'une ligne portée par ce fichier). Sinon encore, signalé « unresolved » dans le
   rapport, pour une décision humaine.
5. Les commentaires : seuls les noms composés et distinctifs y sont remplacés (un mot simple comme `valeur` est aussi
   un mot du français des commentaires).
6. Les remplacements s'écrivent en octets : encodage et fins de ligne restent tels quels.

## Rejouer au rattachement

Depuis n'importe quel dossier :

```
C:/msys64/ucrt64/bin/python Tools/EnglishNaming/nk_rename.py apply D:/Projets/2026/Nkentseu/Nkentseu --report rapport.tsv
C:/msys64/ucrt64/bin/python Tools/EnglishNaming/nk_syntax_check.py D:/Projets/2026/Nkentseu/Nkentseu Kernel/Foundation
```

Puis lire les lignes `unresolved` et `parse_error` du rapport, construire, et lancer les bancs.
`--dry-run` calcule sans rien écrire ; `--module NKPlatform` limite à un module.

Pas d'alias de transition (`using AncienNom = NouveauNom`) : le code écrit entre-temps avec les anciens noms, dans
`main` ou dans les branches des autres chantiers, se corrige en rejouant l'outil sur cet arbre-là. La table est la
seule source.

Dans l'arbre à part, qui ne construit pas tel quel, on prend la base de l'arbre de travail et on réécrit ses
chemins : `--db D:/Projets/2026/Nkentseu/Nkentseu/Build/compile_commands.json --db-root D:/Projets/2026/Nkentseu/Nkentseu`.

## Remplir la table pour un nouveau module

1. `nk_survey.py <racine> Kernel/<Couche>/<Module> <dossier_sortie>` ;
2. lire `<Module>_words.tsv` : les mots français y sautent aux yeux ; les ajouter à `french_words.txt` ;
3. chercher leurs noms dans `<Module>_declarations.tsv` (nom qualifié exact, genre, emplacement) ;
4. écrire une ligne par nom dans `rename_table.tsv` (les variables locales et paramètres exigent une portée) ;
5. `nk_rename.py apply ... --module <Module> --dry-run`, puis sans `--dry-run` ;
6. `nk_syntax_check.py` sur le module et ses appelants, puis construction et bancs.

Noms de fichiers : une ligne par fichier dans `file_table.tsv` (ou `tables/files_<Module>.tsv`), puis
`nk_rename_files.py apply <racine> [--table ...] --dry-run`, sans `--dry-run`, et `check`. Les bancs suivent avec
`--file-table` : `nk_syntax_check.py` cherche les unités renommées sous leur nouveau nom, `nk_same_objects.py` compile
la référence sous l'ancien. Un en-tête opt-in qui inclut un module non déclaré (`NkMathReflect.h`) se relève avec
`nk_survey.py ... --header-include Kernel/Foundation/NKMath/src`.

## Genres de la table

`class`, `struct`, `union`, `enum`, `enumerator`, `function`, `method`, `field`, `variable`, `local`, `parameter`,
`typedef`, `macro`, `namespace` : résolus par le compilateur. `token` : un jeton remplacé tel quel dans sa portée,
sans le compilateur (par exemple le nom d'un cas de banc passé à la macro `TEST_CASE`).

## Piège : `--module` ne voit pas les appelants (24/12/2026)

`--module <Module>` limite le renommage aux fichiers de ce module : les appelants situés dans d'autres modules
(NKImage, NKRenderer, Applications, Tools...) gardent l'ancien nom. Pour un module dont les noms sont utilisés
ailleurs, lancer `apply` SANS `--module` (en un seul passage : si l'en-tête est déjà renommé, le compilateur ne
résout plus l'ancien nom chez les appelants). Dans ce cas :

1. mettre une portée VIDE (colonne « portée ») aux noms publics déclarés dans un en-tête : une portée donnée au
   fichier de la déclaration exclut les appelants ; les locales, paramètres et noms d'espace anonyme gardent leur fichier ;
2. l'outil rejoue alors TOUTE la table et touche des fichiers d'autres modules (lignes qui ne sont pas les vôtres) :
   relire `git status`, remettre ces fichiers (`git checkout -- <fichier>`) avant de commiter ;
3. les champs lus par accès (`p.valeurs`) dans un fichier qui ne se compile pas (en-tête de sous-module absent) restent
   « non résolus » : les chercher par `grep` et les corriger à la main, puis le noter dans l'ETAT.
