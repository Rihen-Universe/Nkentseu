---
titre: Unkeny: component icons
resume: A single place chooses the icon of a component type (the Details panel, the "+ Add" menu and the Outliner all receive it from there), with an interchangeable icon set. The default is Rodolf's choice: family D for the interface, family A for the Content browser, read from the SVG files; the former set and the "rihen1" tracings stay behind a variable.
ordre: 49
cles: unkeny editor icons components details outliner add menu icon set rihen1 nk_unkeny_icones nkediteuricones family colour 16 px
---

# Component icons

A component shows up in three places in the editor: its card header (and the component tree) in the **Details**
panel, its line in the **"+ Add component"** menu, and, for its entity, the **Outliner** row. All three ask the same
module, `Editeur/NkEditeurIcones.h`, for its icon: there is only one place where the icon of a type is chosen, and
only one drawing entry point.

## What the module chooses

- `NkEditeurIconeDeCarte`: the icon of a Details card (Transform, Sprite, Collider, Body...).
  `NkEditeurIconeDeCarteSur` also looks at the entity: a **static** body gets the scenery icon.
- `NkEditeurIconeDeLibelle`: the icon of a menu line or of a described game component, from its name ("Sprite",
  "Corps mou : Gelée", "Script : Porte.nkbp" for a Blueprint, "Camera", "Ui ecran"...). An unknown name returns the
  puzzle piece, the icon of game components.
- `NkEditeurIconeDeEntite`: the icon of an entity in the Outliner, the one of its **main** component, like an actor
  class in Unreal: user interface and camera first, then light, emitter, body (rigid, static or soft), sound,
  drawing, script; a bare entity gets the cube.
- `NkEditeurDessinerIcone(dl, icon, cell)` draws the icon in a cell (16 units: at 16 px, one unit is one pixel). An
  icon outside the enumeration draws the puzzle piece.

## The icon set

`NkJeuIcones` tells which set is in use:

| Set | How it is switched on | What you see |
|---|---|---|
| `NK_RIHEN_AD` | the default | family D (the stroke) for the interface: one SVG per type, read from `Applications/UnkenyEditor/data/icones/D/` (`composant_<name>.svg`, and `composant_<name>_16.svg` below 28 px); the Content browser stays in family A |
| `NK_AVANT` | `NK_UNKENY_ICONES=avant` | the former icons: white glyphs on the cards, the category icon in the menu, six "natures" in the Outliner |
| `NK_RIHEN1` | `NK_UNKENY_ICONES=rihen1` | 37 traced icons, one per type, one colour per family (rendering, physics, audio, animation, effects, interface, scripts, misc) |

Rodolf chose on 02/12/2026: "A and D, exactly like INDEX.html". Family A (the colour band) dresses the Content
browser, family D (the stroke) the interface; both share the same colours, stroke and badges. The editor's texture
registry is connected once, at start-up (`NkEditeurIconesBrancherTextures`): each SVG is rasterised only once. A
missing SVG falls back to the "rihen1" tracing, and the editor says so once. `NkEditeurDessinerIconeInterface(dl,
name, cell)` paints any family D icon of the inventory by its name ("menu_annuler", "outil_deplacer"...): it is the
door for the other places of the interface. `NK_UNKENY_ICONES_DOSSIER=<svg_final>` reads a delivery as it is (`A\`
and `D\` inside).

## The whole interface in family D

Since 02/12/2026, the WHOLE interface goes through this single door: the title bar (minimise, maximise, close), the
scene tab (the modified dot, the cross), the toolbar (each button shows its icon before its label, and the mark of the
drop-down lists is `outil_menu`), the playback buttons, the view toggles, the "Place actors" rail (its tabs, each actor,
shape, effect, volume and simulated matter), the Outliner (the eye, the padlock, the "Scene" root), the Details (the
category pills, the "active" box, the "⋮" menu, the script actions), the panel tabs, the status bar (the mode, the
counters), each menu entry that has a line in the inventory, the Animator page and the Blueprint editor (its bar,
Simulate, Close, the debugging bar).

- A menu entry, a rail actor or a panel tab finds its icon by its LABEL: `NkEditeurIconeInterfaceDeLibelle(libelle)` (a
  table, from the inventory; the whole label, or its beginning for entries that vary, such as "Importer ici…"). A name
  prefixed with `A/` is read in family A: this is the Device menu, which the inventory puts in A.
- `NkEditeurDessinerBoutonIcone(dl, police, case, nom, libelle, couleur)` paints the icon and the label, centred together.
- Outside family D (`NK_UNKENY_ICONES=avant` or `rihen1`), each place keeps its former drawing AND its former size: no
  button grows for an icon it does not paint.
- What stays written: the foot of the status bar (Tutorial, Capture, Live, Update) is painted by the shared kit
  (NKEditorKit), which NKCode shares; its icons will come with it. The fold arrows of the Outliner tree are painted by
  the kit too. The Blueprint nodes (the breakpoint on a node) are in the kit's canvas.

Rodolf chooses the editor's set among proposals. The chosen set is added in a single place: a value of
`NkJeuIcones`, then its drawing in `NkEditeurDessinerIcone`. The Details panel, the menu and the Outliner have nothing
to change. The icons of Content **files** are also chosen in a single place: `NkEditeurNatureFichier`
(`Editeur/NkEditeurContenu.cpp`).

These are our own drawings: lines, discs and triangles, with no image and no font. We take the spirit of Unity and
Unreal (one simple silhouette per type, one colour per family), never their icons, which are protected.

## The bench

`UnkenyEditor --banc-icones` proves that:

- every icon of the "rihen1" set has pixels at 16 px and stays in its cell, and two icons differ by at least 8
  pixels;
- on the real frame, the Details panel, the menu and the Outliner paint the icon the module chooses, and the same
  one: the rigid body is found pixel for pixel in all three places;
- by default, the A + D set: the three places paint the module's icons (`NK_UNKENY_ICONES=avant`: none);
- a destroyed entity, an icon outside the enumeration, a null label and the avalanche (2,000 draws) all hold.

`UnkenyEditor --banc-icones-inventaire` takes the delivery's inventory (`data/icones/INVENTAIRE_ICONES.md`, next to
the SVG files) as its reference, and proves that:

- every icon of the inventory is found (both its files), and every SVG of the folders is in the inventory;
- each one rasterises non-empty, and not full, at 16 and 32 px;
- every extension the inventory writes in a Content row receives that row's icon: none falls back to the generic
  file icon;
- the 37 components are painted by their family D SVG (the 16 variant in a 16 px cell), on the real frame too
  (Details, Outliner);
- the kit's folder hook (`vignetteDossierApp`) paints every Content folder in family A;
- an unknown name, a null one and an empty cell are refused without a texture, and 10,000 more draws create none.

`UnkenyEditor --banc-icones-interface` proves, on the real frame and with the editor's texture registry:

- (I1) each place of the inventory paints ITS family D icon: the frame (title, tab, toolbar, view, rail, Outliner,
  Details, panels, status bar), the modified scene, the Lights, Shapes, Effects, Volumes and All tabs of the rail, the
  eight menus and the Animator page; for each one: requested, painted, its texture in the frame's draw list, its cell
  on the screen;
- (I2) the Blueprint editor: its bar, Simulate, Close and the debugging bar;
- (I3) each painted icon is a line of the inventory, and the bench says how many are placed;
- (I4) an avalanche of 2,000 wrong requests paints nothing; the unplugged registry paints nothing, then everything
  comes back; the selected entity destroyed breaks nothing.

Counter-tests: `NK_WS_MUTATION=icones-avant` (the former set everywhere) turns I1 and I2 red;
`NK_WS_MUTATION=icones-avant:<nom>` puts ONLY the icon `<nom>` back to its former drawing: its place turns red, the
others stay green. With `NK_BPR_CAPTURES=<dossier>`: `interface_D_trame.png` (the whole editor),
`interface_D_menu_fichier.png`, `interface_D_blueprint.png`.

Counter-tests: `icones-d-absents` (family D folder not found), `icones-d-decale` (the table shifted by one),
`contenu-scripts-fichier` (the former Content browser, where .cpp, .cs and .as were plain "File"),
`contenu-dossier-sans-crochet` (the hook not set): each turns its witness red.

Counter-tests: `NK_WS_MUTATION=icones-avant` (the former set always in use) turns the three-places witness red;
`NK_WS_MUTATION=icones-confondues` (two types, one drawing) turns the distinct-icons witness red.
With `NK_BPR_CAPTURES=<folder>`, the bench writes the sheet: the set's grid (16 px on dark and light backgrounds, and
magnified four times pixel for pixel) and the same frame in both sets.
