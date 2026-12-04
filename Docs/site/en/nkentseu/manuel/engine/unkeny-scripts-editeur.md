---
titre: Unkeny: scripts in the editor (open, drag, choose)
resume: Open a script in NKCode without ever starting two NKCode windows for the same project, drag a script from the Content onto an entity, pick from a bounded and filtered « Add a script » list, and recognise scripts in the Content. Compile a Blueprint (F5, without writing) and save it (Ctrl+S), even with errors.
ordre: 46
cles: unkeny editor script nkcode single instance pipe open drag drop entity outliner add a script filter scroll content type lua python cs angelscript cpp blueprint compile save f5 ctrl+s error close unsaved
---

# Scripts in the editor

Unkeny accepts six ways to write a script: C++ (`.cpp`, `.h`, `.hpp`), Lua (`.lua`), Python (`.py`), C# (`.cs`),
AngelScript (`.as`) and Blueprint (`.nkbp`). The first five are text files; a Blueprint is drawn in the graph editor.
This page explains how the editor opens them, puts them on an entity and shows them.

## Opening a script in NKCode, once per project

A double-click on a text script in the Content (or « Open » in the Details) opens it in NKCode, on the project's
workspace. NKCode keeps **one window per project**:

- **NKCode already has the project open**: the script is sent to it. It opens in that window, at the right line, and
  the window comes to the front. No other NKCode is started.
- **An NKCode started by the editor for this project is still loading**: the editor does not start it again. The
  script waits and is sent as soon as NKCode is ready. Two quick double-clicks never make two windows. The same script
  requested several times is opened once.
- **No NKCode on this project**: the editor starts one, once.

Another project gets its own NKCode. If an NKCode accepts nothing within 20 seconds (a version older than 1.7.2, which
cannot receive a file), the script opens as before, by a new start, and the Journal says so.

How it works: every NKCode window with an open folder listens on a named pipe of its own for that folder
(`Applications/NKCode/src/NKCode/Shell/NkInstanceUnique.h`). The editor computes the same name and writes the request
to it (`Applications/UnkenyEditor/src/Script/NkEditeurNKCodeUnique.h`). Sending never blocks the editor's frame.

The bench: `UnkenyEditor --banc-nkcode-unique`, with a bench NKCode, without a window, on a throwaway home folder and
a pipe of its own (it never talks to the user's NKCode). Two then ten opens of the same project make one start, a
second project makes a second one, 1,000 opens make no more, and no open blocks for more than 50 ms. Counter-tests:
`NK_WS_MUTATION=nkcode-un-lancement-par-ouverture` (the old behaviour) and `nkcode-tube-faux` (the pipe name no longer
matches NKCode's).

## Dragging a script onto an entity

Take a script in the Content and drop it **on an entity**: on it in the viewport, or on its row in the Outliner. It is
added exactly as by « + Add » in the Details: the same script, in the same slot, and **a single undo** (Ctrl+Z) removes
it. A Blueprint is dragged the same way.

While you drag, the target lights up (a circle around the entity in the viewport, the Outliner's frame), and the label
under the cursor says what will happen: « script de « Porte » » (script of « Porte »), « déjà posé sur cette entité »
(already on this entity), or « lâchez-le sur une entité » (drop it on an entity). Dropped on empty space, nothing is
added and the status bar says so.

The bench: `UnkenyEditor --banc-glisser-script`, on the editor's real frame, with a bench mouse (never the real one).
Counter-test: `NK_WS_MUTATION=depot-script-ignore`.

## The « Add a script » list in the Details

Below the scripts already on the entity, the Details offer the project's scripts. The list has a **filter** at its top
(type part of the name: « porte », « .lua ») and shows only **8 rows** at a time, with its own scroll bar. The mouse
wheel over the list scrolls the list, not the Details. The Details no longer grow with the number of scripts in the
project.

The bench: `UnkenyEditor --banc-liste-scripts` (10, 100 and 1,000 scripts: the height stays the same from 8 rows on,
and the wheel reaches the last one). Counter-test: `NK_WS_MUTATION=liste-scripts-sans-borne`.

## Scripts in the Content

In the Content, the six ways have the type « Script »: `.lua`, `.py`, `.cs`, `.as`, `.cpp`, `.h`, `.hpp` and `.nkbp`.
Counter-test: `NK_WS_MUTATION=contenu-scripts-fichier` (the former « File » type for `.as`, `.cs` and C++).

## Compiling and saving a Blueprint

As in Unreal, these are two different actions.

- **Compile** (the button with the status dot, or **F5**) checks the graph, builds its module and applies it at once:
  to the script registry, to the instances in the scene and to the running game (Play or Simulate). It does **not
  write** the `.nkbp` file: the Blueprint stays marked « modified » (the dot on its tab, the dot on the floppy disk).
  The message says so: « Compilé (non enregistré) » (compiled, not saved).
- **Save** (the floppy disk, or **Ctrl+S**) writes the `.nkbp`. If the graph changed since the last compilation, it
  compiles first; otherwise it writes what was just compiled. The message says « Enregistré » (saved).
- **Simulate** compiles what you see, without writing either.

A Blueprint **with errors** is saved anyway: your work is never lost. The file keeps the graph as it is, without a
module (the game does not run it), the status dot stays red and the message says « Enregistré avec erreurs : »
(saved with errors) followed by the error. Opening it again gives back the same graph and the same error, with the
faulty node outlined.

**Closing** a Blueprint that is not saved (the cross on its tab, Ctrl+W or its Close button) opens the box « Save /
Don't save / Cancel ». If it was compiled, the box says so: the game already uses it, but the disk does not have it.
« Don't save » closes the tab and gives the disk version back to the game. Quitting the editor asks the same question
for every open Blueprint that is not saved.

**Children follow the compiled version**, as in Unreal. When you compile (F5) a parent Blueprint, its child Blueprints
(and grandchildren) are recompiled at once against that version, and no file changes: the running game plays them
with the compiled parent. Placing that parent from the Content browser also places its compiled version (its
components). « Don't save » when closing the parent gives the disk version back to the parent AND to its children.
The exported game (Build) always reads the saved version: a child you save while its parent is compiled but not saved
carries the saved parent, not the compiled one.

Before 03/12/2026, Compile also wrote the file: both buttons did the same thing, and closing a modified tab closed it
without asking.

The test bench: `UnkenyEditor --banc-bp-enregistrer` (s0a to s0l; `--banc-blueprint` runs it too). Through the
bench's probe, never the real mouse, it checks that F5 leaves the content and the date of the `.nkbp` unchanged while
the running game receives the new variable, that Ctrl+S writes, that a Blueprint with errors is written then read
back with its error, and that closing asks. Counter-tests (`NK_WS_MUTATION=`): `s0_compiler_ecrit`,
`s0_compiler_sans_registre`, `s0_enregistrer_n_ecrit_pas`, `s0_enregistrer_sans_compiler`,
`s0_enregistrer_toujours_compile`, `s0_fermer_sans_question`, `s0_erreur_refuse_ecrire`, `s0_oublier_garde_le_compile`, `s0_enfant_ne_suit_pas`, `s0_parent_du_disque`, `s0_enfant_garde_le_compile`, `s0_ecrire_avec_le_compile`, `s0_releve_sans_reappliquer`, `s0_poser_depuis_le_disque`; each one turns its check red.
