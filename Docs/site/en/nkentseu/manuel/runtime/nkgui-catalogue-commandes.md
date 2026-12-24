---
titre: NKGui: the component catalogue and the document commands
resume: The catalogue sorts the .nkgui components by family and category, grows through plugins and is checked both ways against the roles of the mounter. Commands take their label and their shortcut from the document; the C++ only keeps the function.
ordre: 65
versions: dev
cles: nkgui catalogue components family category plugin registry inheritance commands shortcut label maj shift lierraccourci
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The component catalogue

Rodolf, on September 28th, 2026: "what you do with the icons must be done with the components, sorted by category
(widget, container, window) and subcategory: button, vbox, hbox, tab, etc." Then: "users could, thanks to plugins, add
their own categories and subcategories, and add their own components that inherit or not from existing components."

That second sentence changes the nature of the object. A frozen table would have answered the first and closed the
door on the second: a plugin does not add itself to a `static const` array. `NkGuiCatalogue.h` is therefore a
**registry**; the roles of the format are its starting content, not the whole of it. Each entry carries its family,
its category, its inheritance and the snippet to paste.

### A second list, hence a named danger

The truth of the roles is `NkGuiRoleDepuisNom`: it is what the mounter consults. The built-in entries of the
catalogue are a second list of it, and two lists that can contradict each other end up doing so.
`NkGuiCatalogueVerifier` therefore checks **both ways**:

- every built-in name must resolve (otherwise it announces a dead role);
- every role of the format must be in the catalogue (otherwise it is invisible).

One way alone would not do: the first would leave a new role out of the catalogue forever. Plugin entries escape the
first way: a contributed component is a `component` of the document, not a role of the mounter.

### The registry copies the strings

A plugin unloads. If it registered `const char*` from its own module, the catalogue would point into freed memory at
the first unload, a defect that crashes elsewhere and later. Entries are therefore copied into `NkString`.

## Commands: the document is the source

On September 28th, in front of `RegisterCommand("Vue: Hiérarchie", &CmdVueHierarchie, nullptr, "Ctrl+J")`, Rodolf
asked: "I thought we went through .nkgui files?" That line glues together three things of different natures:

| Piece | Nature | Where it lives |
| --- | --- | --- |
| `&CmdVueHierarchie` | the function | the C++ |
| `"Vue: Hiérarchie"` | the displayed label | the document |
| `"Ctrl+J"` | the shortcut | the document |

The last two were already written in the `.nkgui`, so twice, and they had already diverged: in NKUIDesign, `Ctrl+L`
showed "Lock" and opened the inspector; `Ctrl+R` and `Ctrl+Shift+Z` showed nothing and acted. A shortcut written in
two places is a promise made on one side and a wiring on the other, with nobody to keep them in agreement. With
`NkGuiCommandes.h`, the document gives the label and the shortcut; the C++ only keeps the function.

### `Maj+` becomes `Shift+`

The shortcut comparator of the shell builds "Ctrl+" (plus "Shift+") and **one** character taken from the key name. A
`Ctrl+Maj+G` written in French could therefore never match: it would show and never fire. The interface says "Maj",
the comparator spells "Shift": the translation happens here, in a single place.

### What is refused, and why it is the heart

`NkGuiRaccourciPeutPartir` rejects what the comparator cannot recognise (`F1`, `Maj+1`, `Ctrl+,`, `Échap`, `Suppr`,
`Ctrl+Tab`…). The command is then registered **without** a shortcut rather than with a decorative one: a displayed
shortcut that does not fire is a broken promise (a `Ctrl+1` has already been displayed without ever triggering). The
counter `raccourcisRejetes` names them instead of hiding them.

### `lierRaccourci = false`: the document displays, someone else binds

Some gestures have a single door, and it is not the command table: `Ctrl+D`, `Ctrl+G`, `Ctrl+Maj+G` belong to the
canvas, which alone knows the edit mode, the open popup and the rename in progress. Declaring them twice has already
cost a real defect (NKUIDesign, September 5th): one press gave two copies of the object. With
`lierRaccourci = false`, the entry keeps its shortcut on display, the canvas keeps its single door, and the counter
`raccourcisNonLies` counts them.
