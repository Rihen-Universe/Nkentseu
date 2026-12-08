---
titre: Unkeny: scripts in the editor (open, drag, choose)
resume: Open a script in NKCode without ever starting two NKCode windows for the same project, drag a script from the Content onto an entity, pick from a filtered « Add a script » list, and recognise scripts in the Content. Compile a Blueprint (F5, without writing) and save it (Ctrl+S), even with errors.
ordre: 46
menu: Scripts in the editor
rubrique: scripts
cles: unkeny editor script nkcode single instance pipe open drag drop entity outliner add a script filter scroll content type lua python cs angelscript cpp blueprint compile save f5 ctrl+s error close unsaved
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page redone on the model of unkeny-guide-essai (07/12/2026): real captures of the editor, each right after the sentence it shows. The old animations are removed from the display; their files stay in images/:
- ![Animation: a script dragged from the Scripts panel onto the object Joueur attaches to it.](images/unkeny-scripts-editeur-glisser.svg)
  Reason: an animated diagram, not the interface; the real drag capture, below, shows the label that appears.
- ![Animation: a moved object returns to its place when you press Ctrl+Z.](images/unkeny-annuler-ctrl-z.svg)
  Reason: same diagram; the page no longer needs it, Ctrl+Z is said in one sentence.
-->

# Scripts in the editor

This page teaches you to open a script, put it on an object of your scene, and compile it.

A **script** is a small program that gives an object a behavior. Unkeny accepts six kinds: C++, Lua, Python, C#, AngelScript and **Blueprint** (a script you draw with blocks instead of writing it).

## Where your scripts are

Your scripts are in the **Contenu** (Content, the bottom panel, which shows your project's files). Open the Scripts folder: each script has an icon and its type written below, like "Script Lua" or "Blueprint".

![The Scripts folder of the Contenu: each tile is a script, with its type written below.](images/unkeny-scripts-editeur-contenu.webp)

## Open a script

Double-click a text script. It opens in NKCode (the Nkentseu family's code editor), at the right line.

NKCode keeps a single window per project. If it is already open, the script arrives there and the window comes to the front. Two quick double-clicks never make two windows.

## Put a script on an object

Take a script in the Contenu and drop it on an object. Drop it in the view, or on its line in the **Outliner** (the list of the scene's objects). While you drag, a label says what will happen.

![While dragging a Lua script onto Joueur, the label says "déjà posé sur cette entité" (already on this entity).](images/unkeny-scripts-editeur-glisser.webp)

One undo, Ctrl+Z, removes the placed script. If you drop it on empty space, nothing is placed.

You can also use the **Détails** (Details, the right panel, which shows the chosen object). Choose the object, click **+ Ajouter** (Add), then open "Scripts et Blueprints". Type a few letters to filter the list.

![The Détails of Joueur: the "+ Ajouter" button and the "Scripts et Blueprints" line are boxed.](images/unkeny-scripts-editeur-ajouter.webp)

## Compile and save a Blueprint

These are two different actions. **Compile** (F5) checks your graph and applies it to the running game right away, without writing the file. The message says "Compilé (non enregistré)" (compiled, not saved).

**Save** (Ctrl+S) writes the file. A Blueprint with an error is saved anyway: your work is never lost. The message then says "Enregistré avec erreurs" (saved with errors).

If you close an unsaved Blueprint, a box asks: Save, Don't save or Cancel.

## Going further

### Children follow the compiled parent

When you compile a parent Blueprint, its children recompile against that version, without any file moving. "Don't save" when closing the parent gives the disk version back to the parent and its children. The exported game always reads the saved version.

### How NKCode receives the script

Each NKCode that has a folder open listens on a named pipe (a local channel) specific to that folder (`Applications/NKCode/src/NKCode/Shell/NkInstanceUnique.h`). The editor computes the same name and writes the request to it (`Applications/UnkenyEditor/src/Script/NkEditeurNKCodeUnique.h`), without ever blocking the frame. After 20 seconds without an answer (an NKCode older than 1.7.2), the script opens through a new launch and the Journal says so.

### The benches

- `UnkenyEditor --banc-nkcode-unique`: two then ten openings of the same project make a single launch; counter-tests `NK_WS_MUTATION=nkcode-un-lancement-par-ouverture` and `nkcode-tube-faux`.
- `UnkenyEditor --banc-glisser-script`: counter-test `NK_WS_MUTATION=depot-script-ignore`.
- Rule: the « Ajouter un script » (Add a script) list in the Détails shows at most 8 rows of two scripts (`kLignesMax = 8u` in `NkEditeurDetails.cpp`). Beyond that it scrolls with the mouse wheel and a bar appears. With few scripts you do not see this limit.
- `UnkenyEditor --banc-liste-scripts`: the Détails list keeps the same height for 10, 100 and 1,000 scripts; counter-test `NK_WS_MUTATION=liste-scripts-sans-borne`.
- `UnkenyEditor --banc-bp-enregistrer`: F5 leaves the `.nkbp` unchanged, Ctrl+S writes it, a Blueprint with an error is written then read back with the error, closing asks. Its counter-tests (`NK_WS_MUTATION=`) run from `s0_compiler_ecrit` to `s0_ecrire_avec_le_compile`.

In the Contenu, the six kinds have the type "Script" (`.lua`, `.py`, `.cs`, `.as`, `.cpp`, `.h`, `.hpp`, `.nkbp`), counter-test `NK_WS_MUTATION=contenu-scripts-fichier`. Before 03/12/2026, Compile also wrote the file.
