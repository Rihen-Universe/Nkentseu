# Unkeny: component icons

A single place chooses the icon of a component type (the Details panel, the "+ Add" menu and the Outliner all receive it from there), with an interchangeable icon set. By default: family D for the interface, family A for the Content browser, read from the SVG files; the former set and the "rihen1" tracings stay behind a variable.


## Recognising a component by its icon

This page teaches you to read the small pictures, the **icons**, of the editor. Each **component** (a block of settings stuck on an object) has its own, and it is the same everywhere.

You find it in three places.

**Place 1.** In the **Ajouter** (Add) menu of the **Détails** (Details, the right-hand panel), each line has the icon of its component.

![The Add menu: the icon of each component (Sprite, Light, Rigid body, Sound, Render...) is outlined.](../images/unkeny-icones-composants-p1-menu.webp)

**Place 2.** In the **Outliner** (the list of the objects in the scene), each object carries the icon of its main component. A bare object has a cube.

![The Outliner: the icon of each object (Scène, De, Mur, Capsule) is outlined.](../images/unkeny-icones-composants-p2-outliner.webp)

**Place 3.** In the Détails, the component tree of an object shows an icon before each component.

![The component tree of the object De: Transform, Sprite and Contrôleur de personnage (character controller), each with its icon outlined.](../images/unkeny-icones-composants-p3-details.webp)

A colour marks a family: rendering, physics, sound, animation, effects, interface, scripts. A puzzle piece means a game component with no icon of its own.

## Going further

- **One place picks the icon**: the module `Editeur/NkEditeurIcones.h`. `NkEditeurIconeDeCarte` serves the cards, `NkEditeurIconeDeLibelle` the menu lines, `NkEditeurIconeDeEntite` the Outliner.
- **The icon set** (`NkJeuIcones`): `NK_RIHEN_AD` by default (family D, a line style, read from SVGs in `Applications/UnkenyEditor/data/icones/D/`), `NK_AVANT` with `NK_UNKENY_ICONES=avant`, `NK_RIHEN1` with `NK_UNKENY_ICONES=rihen1`.
- **The chosen set**, on 02/12/2026: family A (the colour band) for the Contenu (Content), family D (the line) for the interface.
- **Painting an icon** by its name: `NkEditeurDessinerIconeInterface(dl, "menu_annuler", slot)`.
- **Reading a delivery** as it is: `NK_UNKENY_ICONES_DOSSIER=<svg_final>`.
