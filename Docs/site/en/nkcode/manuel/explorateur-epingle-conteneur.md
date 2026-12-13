---
titre: The Explorer, sticky scroll and the container folder (NKCode 1.7.2)
resume: The opened folder as the first node of the tree, scopes that stay at the top of the editor, and the right compile flags when you open the folder that contains your workspace.
ordre: 40
cles: explorer root sticky scroll scope container workspace clangd flags single instance unkeny scripts compile_commands angelscript status bar icon
---

# The Explorer, sticky scroll and the container folder

## The root at the top of the tree

The Explorer starts with the **folder you opened**, like VS Code: its name, an arrow to collapse it, then its folders
and files indented below. A click on the root collapses or expands it. The keyboard (arrows, Home, Page Up) goes from
the first child to the last: the root acts as a header.

## Sticky scroll

When you scroll inside a function, the lines that declare it stay **at the top of the editor**: the namespace, the
class or struct, then the function. Only **scopes** stick; an `if`, a `for`, a lambda or an `= {` initialisation do
not. A brace alone on its line (Allman style) belongs to the declaration just above. Five lines at most.

A click on a sticky line moves the cursor there and scrolls it just below the scopes that contain it.

## The container folder

![An open container folder: the list of workspaces found in the subfolders, above the tree.](images/conteneur.webp)

In the picture: **1** the workspaces found in the subfolders; **2** the tree of the container folder.

You open a folder that **contains** your workspace without being one (for example `D:/Travail/Nkentseu`, whose
workspace is `Nkentseu/Nkentseu.jenga`). Before 1.7.2, NKCode then fell back to "single file" mode: clangd with no
include path at all, and dozens of false errors ("'Noge/Core/NkApplication.h' file not found", then "NkDirectory
undeclared"...).

Since 1.7.2, the file you open follows the flags of the **nearest detected workspace** that contains it: NKCode reads
them from `<that workspace>/.jenga/compileflags.jcdb`, has them recomputed by
`jenga compile-flags --jenga-file <that .jenga>`, then restarts clangd. The log says so:
`[flags] dossier conteneur : « ...Nogee.cpp » suit les drapeaux du workspace « .../Nkentseu.jenga »`.
A file outside every workspace stays in "single file" mode.

## The scripts of an Unkeny project (compile_commands.json)

An Unkeny project often lives outside the Nkentseu tree, with no `.jenga`: when UnkenyEditor cannot find the
repository (a copy of the editor stored elsewhere), NKCode opened the project folder without any flag and underlined
false errors in a correct script: `'Unkeny/Script/NkUnkenyScriptABI.h' file not found`, then `KeepOnReload` and
`Print` undeclared.

Since 1.7.2, UnkenyEditor writes `compile_commands.json` at the root of the project, when the project opens and when
each script opens: the same header folders as its own compilation (the ABI headers, `Contenu`, the packages),
`-std=c++17`, one entry per script. It looks for the ABI headers in its repository, otherwise in the current folder if
it is one (a copy started from the `Nkentseu` root), otherwise in an `include` folder next to its executable.

When the opened folder has no Jenga workspace, NKCode looks for this file in the parent folders of the opened file:
clangd reads it, and the check on save takes its `-I`, `-D` and `-std`. The log says so:
`[lsp] clangd lit le compile_commands.json du projet : ...`. A real mistake (`Prnt` for `Print`) is still reported.

The same file serves VS Code with the clangd extension, CLion or Qt Creator. With Microsoft's C/C++ extension, point
the `C_Cpp.default.compileCommands` setting to it.

UnkenyEditor's own script compilation looks for the repository in this order: the `NK_UNKENY_DEPOT` variable when it
is set (it is authoritative, even when wrong); then walking up from the executable; then walking up from the current
directory, when it lies inside a Nkentseu repository. A copy of the editor stored outside the repository therefore
compiles scripts when it is started from the `Nkentseu` root. The editor's Journal says which one was taken and why:
`[C++] dépôt Nkentseu des scripts : D:/.../Nkentseu/ (pris en remontant depuis le dossier courant ...)`, and the same
line is kept in the project's `Intermediaire/Scripts/depot.txt`. When no repository can be found, nothing compiles,
the editor keeps running, and the Journal says what to do: start the editor from the repository root, or set
`NK_UNKENY_DEPOT=<repository root>`.

## AngelScript scripts (.as)

An `.as` file (AngelScript, Unkeny's text language, next to C++, Lua, Python and C#) is highlighted as code: keywords
(`class`, `funcdef`, `shared`...), types (`int64`, `string`...), `//` comments. The status bar names it
**AngelScript** (before 1.7.2 it said "Texte"), and the Explorer gives it a script icon, the one of `.lua`, in the
Pastilles and Trait icon sets (in Actuel: the code file icon), instead of the icon of any file.

## One window per workspace

An NKCode started on a folder already open in another window hands it the file, the line and the column
(`--ligne=N`, `--colonne=N`), then closes; `--nouvelle-fenetre` forces another window. Every start writes it into
`logs/app_*.log` (`instance : transmis a l'instance ...`, or `aucune fenetre n'ecoute pour ...`, with the windows that
have this folder without listening, such as an NKCode older than 1.7.2). These lines are written at once, not on
closing: the window that receives a request logs it (`demande du processus ...`) even if it falls right after.

## The benches

- `tools/banc_racine_epingle.sh`: the root first, the indentation, the three sticky scopes; counter-tests
  `explorateur-sans-racine`, `editeur-sans-epingle`.
- `NKCode --selftest`, witnesses (ep1) to (ep4): what sticks and what does not.
- `NKCode --selftest`, witnesses (sy1) and (sy2): the highlighting of `.as`, then the name "AngelScript" in the status
  bar; counter-tests `syntaxe-sans-angelscript`, `barre-sans-angelscript`.
- `tools/banc_bande_icones.sh`, witness (i4): a script icon for `.as` in the three icon sets; counter-test
  `icone-sans-angelscript`.
- `tools/banc_conteneur.sh`: a workspace inside a container, zero diagnostics; counter-test `conteneur-fichier-seul`.
- `tools/banc_scripts_unkeny.sh`: the real UnkenyEditor (a copy outside the repository) creates then opens a project
  and writes `compile_commands.json`; NKCode opens the script: zero diagnostics, and the `Prnt` mistake is still
  reported; counter-tests `sans-cdb-projet` (NKCode) and `sans-compile-commands` (UnkenyEditor, `NK_WS_MUTATION`).
- `tools/banc_unkeny_depot.sh`: copies of the real UnkenyEditor compile a script, outside the repository but started
  from its root (p1), through the variable (p3), from the executable (p4); with no repository (p2) or a wrong variable
  (p5), nothing compiles, nothing crashes, and the message says what to do; counter-test `depot-sans-courant`
  (`NK_WS_MUTATION`).
- `tools/banc_menu_explorateur.sh`: the root menu, from its row (x4, e4) and from the empty space below (v4);
  counter-tests `explorateur-sans-racine`, `explorateur-vide-sans-menu`.
- The benches that click the tree (`banc_explorateur`, `banc_hierarchie`, `banc_saisies`, `banc_fichiers`) aim at a
  row by its **name** (`d:@a_premier.txt` in `NK_EVENEMENTS`), or by its rank (`@#6`), no longer by a y coordinate:
  the root row had shifted the whole tree. A name not found skips the step and says so; counter-test
  `banc-nom-introuvable`.
