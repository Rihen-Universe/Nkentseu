---
titre: L'Explorateur, le défilement épinglé et le dossier conteneur (NKCode 1.7.2)
resume: La racine du dossier ouvert en tête de l'arbre, les portées qui restent en haut de l'éditeur, et les bons drapeaux de compilation quand tu ouvres le dossier qui contient ton workspace.
ordre: 40
cles: explorateur racine sticky scroll défilement épinglé portée conteneur workspace clangd drapeaux instance unique unkeny scripts compile_commands angelscript barre d'état icône
---

# L'Explorateur, le défilement épinglé et le dossier conteneur

## La racine en tête de l'arbre

L'Explorateur commence par le **dossier que tu as ouvert**, comme VS Code : son nom, une flèche pour le replier, puis
ses dossiers et ses fichiers en retrait dessous. Un clic sur la racine la replie ou la déplie. Le clavier (flèches,
Début, Page haut) va du premier enfant au dernier : la racine joue le rôle d'un en-tête.

## Le défilement épinglé

Quand tu défiles dans une fonction, les lignes qui la déclarent restent **en haut de l'éditeur** : l'espace de noms,
la classe ou la structure, puis la fonction. Seules les **portées** s'épinglent ; un `if`, un `for`, une lambda ou une
initialisation `= {` ne s'épinglent pas. L'accolade seule sur sa ligne (style Allman) est rattachée à la déclaration
juste au-dessus. Cinq lignes au plus.

Un clic sur une ligne épinglée y amène le curseur, et la fait défiler juste sous les portées qui la contiennent.

## Le dossier conteneur

![Un dossier conteneur ouvert : la liste des workspaces détectés dans les sous-dossiers, au-dessus de l'arbre.](images/conteneur.webp)

Sur l'image : **1** les workspaces détectés dans les sous-dossiers ; **2** l'arbre du dossier conteneur.

Tu ouvres un dossier qui **contient** ton workspace sans en être un (par exemple `D:/Travail/Nkentseu`, dont le
workspace est `Nkentseu/Nkentseu.jenga`). Avant la 1.7.2, NKCode passait alors en mode « fichier seul » : clangd sans
aucun chemin d'inclusion, et des dizaines de fausses erreurs (« 'Noge/Core/NkApplication.h' file not found », puis
« NkDirectory non déclaré »...).

Depuis la 1.7.2, le fichier que tu ouvres suit les drapeaux du **workspace détecté le plus proche** qui le contient :
NKCode les lit dans `<ce workspace>/.jenga/compileflags.jcdb`, les fait recalculer par
`jenga compile-flags --jenga-file <ce .jenga>`, puis relance clangd. Le journal le dit :
`[flags] dossier conteneur : « ...Nogee.cpp » suit les drapeaux du workspace « .../Nkentseu.jenga »`.
Un fichier rangé hors de tout workspace reste en mode « fichier seul ».

## Les scripts d'un projet Unkeny (compile_commands.json)

Un projet Unkeny vit souvent hors de l'arbre Nkentseu, sans `.jenga` : quand UnkenyEditor ne trouve pas le dépôt (une
copie de l'éditeur rangée ailleurs), NKCode s'ouvrait sur le dossier du projet sans aucun drapeau et soulignait des
erreurs fausses sur un script juste : `'Unkeny/Script/NkUnkenyScriptABI.h' file not found`, puis `KeepOnReload` et
`Print` non déclarés.

Depuis la 1.7.2, UnkenyEditor écrit `compile_commands.json` à la racine du projet, à l'ouverture du projet et à
l'ouverture de chaque script : les mêmes dossiers d'en-têtes que sa propre compilation (les en-têtes de l'ABI, le
`Contenu`, les paquets), `-std=c++17`, une entrée par script. Il cherche les en-têtes de l'ABI dans son dépôt, sinon
dans le dossier courant s'il en est un (une copie lancée depuis la racine `Nkentseu`), sinon dans un dossier `include`
à côté de son exécutable.

NKCode, quand le dossier ouvert n'a pas de workspace Jenga, cherche ce fichier dans les dossiers parents du fichier
ouvert : clangd le lit, et la vérification à l'enregistrement en prend les `-I`, `-D` et `-std`. Le journal le dit :
`[lsp] clangd lit le compile_commands.json du projet : ...`. Une vraie faute (un `Prnt` pour `Print`) reste signalée.

Le même fichier sert à VS Code avec l'extension clangd, à CLion ou à Qt Creator. Avec l'extension C/C++ de Microsoft,
indique-le dans le réglage `C_Cpp.default.compileCommands`.

La compilation des scripts par UnkenyEditor lui-même cherche le dépôt dans cet ordre : la variable `NK_UNKENY_DEPOT`
si elle est posée (elle fait foi, même fausse) ; puis en remontant depuis l'exécutable ; puis en remontant depuis le
dossier courant, s'il est dans un dépôt Nkentseu. Une copie de l'éditeur rangée hors du dépôt compile donc les scripts
quand elle est lancée depuis la racine `Nkentseu`. Le Journal de l'éditeur dit lequel a été pris et pourquoi :
`[C++] dépôt Nkentseu des scripts : D:/.../Nkentseu/ (pris en remontant depuis le dossier courant ...)`, et la même
ligne est gardée dans `Intermediaire/Scripts/depot.txt` du projet. Sans dépôt trouvable, rien ne compile, l'éditeur
continue, et le Journal dit quoi faire : lancer l'éditeur depuis la racine du dépôt, ou poser
`NK_UNKENY_DEPOT=<racine du dépôt>`.

## Les scripts AngelScript (.as)

Un fichier `.as` (AngelScript, le langage texte d'Unkeny, à côté du C++, du Lua, du Python et du C#) est coloré comme
du code : mots-clés (`class`, `funcdef`, `shared`...), types (`int64`, `string`...), commentaires `//`. La barre d'état
le nomme **AngelScript** (avant la 1.7.2, elle disait « Texte »), et l'Explorateur lui donne l'icône d'un script, celle
du `.lua`, dans les jeux d'icônes Pastilles et Trait (dans Actuel : l'icône d'un fichier de code), au lieu de l'icône
d'un fichier quelconque.

## Une fenêtre par espace de travail

Une NKCode lancée sur un dossier déjà ouvert dans une autre fenêtre lui transmet le fichier, la ligne et la colonne
(`--ligne=N`, `--colonne=N`), puis se ferme ; `--nouvelle-fenetre` force une autre fenêtre. Chaque lancement l'écrit
dans `logs/app_*.log` (`instance : transmis a l'instance ...`, ou `aucune fenetre n'ecoute pour ...`, avec les
fenêtres qui ont ce dossier sans écouter, comme une NKCode d'avant la 1.7.2). Ces lignes sont écrites tout de suite,
pas à la fermeture : la fenêtre qui reçoit une demande l'écrit (`demande du processus ...`) même si elle tombe après.

## Les bancs

- `tools/banc_racine_epingle.sh` : la racine en tête, le retrait, les trois portées épinglées ; contre-épreuves
  `explorateur-sans-racine`, `editeur-sans-epingle`.
- `NKCode --selftest`, témoins (ep1) à (ep4) : ce qui s'épingle et ce qui ne s'épingle pas.
- `NKCode --selftest`, témoins (sy1) et (sy2) : la coloration du `.as`, puis le nom « AngelScript » dans la barre
  d'état ; contre-épreuves `syntaxe-sans-angelscript`, `barre-sans-angelscript`.
- `tools/banc_bande_icones.sh`, témoin (i4) : l'icône d'un script pour le `.as` dans les trois jeux d'icônes ;
  contre-épreuve `icone-sans-angelscript`.
- `tools/banc_conteneur.sh` : un workspace rangé dans un conteneur, zéro diagnostic ; contre-épreuve
  `conteneur-fichier-seul`.
- `tools/banc_scripts_unkeny.sh` : le vrai UnkenyEditor (une copie hors du dépôt) crée puis ouvre un projet, écrit
  `compile_commands.json` ; NKCode ouvre le script : zéro diagnostic, et la faute `Prnt` reste signalée ;
  contre-épreuves `sans-cdb-projet` (NKCode) et `sans-compile-commands` (UnkenyEditor, `NK_WS_MUTATION`).
- `tools/banc_unkeny_depot.sh` : des copies du vrai UnkenyEditor compilent un script, hors du dépôt lancée depuis la
  racine (p1), par la variable (p3), depuis l'exécutable (p4) ; sans dépôt (p2) ou avec une variable fausse (p5), rien
  ne compile, sans plantage, et le message dit quoi faire ; contre-épreuve `depot-sans-courant` (`NK_WS_MUTATION`).
- `tools/banc_menu_explorateur.sh` : le menu de la racine, par sa ligne (x4, e4) et par le vide dessous (v4) ;
  contre-épreuves `explorateur-sans-racine`, `explorateur-vide-sans-menu`.
- Les bancs qui cliquent l'arbre (`banc_explorateur`, `banc_hierarchie`, `banc_saisies`, `banc_fichiers`) visent une
  ligne par son **nom** (`d:@a_premier.txt` dans `NK_EVENEMENTS`), ou par son rang (`@#6`), plus par une ordonnée :
  la ligne racine avait décalé tout l'arbre. Un nom introuvable saute le pas et le dit ; contre-épreuve
  `banc-nom-introuvable`.
