---
titre: Unkeny: tags and layers
resume: Several tags and one layer per entity, like Unity. Names are set in the project (64 tags, 32 layers and the collision matrix); scenes and prefabs keep them by name. Details, Outliner, scripts (C++, Lua, C#, Blueprint) and physics.
ordre: 52
menu: Tags and layers
rubrique: scene
cles: unkeny tag tags layer layers mask layermask matrix collision filter outliner details findbytag findwithtag hastag comparetag addtag removetag getlayer setlayer raycast ray physics trigger prefab rename
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![An entity carries several tags and a single layer; the collision matrix says which layers collide.](images/unkeny-tags-et-calques.svg)
  Raison : a diagram at the top of the page, which does not show the interface.
-->

## Labelling and sorting your objects

This page teaches you to give an object **tags** (labels) and a **layer** (a drawer). A tag finds objects: "all the enemies". A layer filters: who can touch whom, and what a ray sees.

An object has as many tags as you like, but only one layer.

**Step 1.** Pick the object in the **Outliner** (the list of the objects in the scene). In the **Détails** (Details, the right-hand panel), the **Tags** (labels) row is under its name.

**Step 2.** Click **+** and type a name. If the tag does not exist yet, click "Créer le tag" (Create the tag).

![The Tags row with its list open: "Ennemi" was typed, and the "Créer le tag" line is offered.](images/unkeny-tags-et-calques-p1-tags.webp)

**Step 3.** For the layer, open the **Calque** (Layer) list and pick one.

![The Layer list open: Défaut (default), Ignorer les rayons (ignore rays), Eau (water) and Interface.](images/unkeny-tags-et-calques-p2-calque.webp)

Every gesture can be undone with Ctrl+Z.

## Setting the project names

Click **Fenêtre** (Window), then **Réglages du projet : tags et calques** (project settings: tags and layers). There you add tags (64 at most) and name layers (32 slots).

![The settings window: the "Nouveau tag" (new tag) field and the "Ajouter le tag" (add the tag) button are outlined.](images/unkeny-tags-et-calques-p3-reglages.webp)

Further down, the **collision matrix** (a table of boxes) says which layers touch. An empty box means those two layers pass through each other.

## Using them in a script

- Find: `FindByTag("Ennemi")` returns the first object with that tag.
- Recognise: `HasTag(object, "Boss")` says whether it carries that tag.
- Change layer: `SetLayer(object, "Eau")`.
- Move in front or behind: `SetSortingOrder(object, 3)`. This is the **drawing order** (the highest number is drawn in front), not the layer: `SetLayer(object, 13)` does not change the drawing order, it refuses a number. `GetSortingOrder(object)` reads it back. On a skinned piece (bones and skin), the image and its mesh change together.

A camera only draws its own layers, and a light only lights its own: these choices are in the Détails.

## Going further

- **Names, never numbers**: a scene writes tags and layer by name, so renaming or reordering breaks nothing.
- **Prefabs** pass their tags and layer to their instances, which can override them.
- **In scripts**: `FindAllByTag`, `AddTag`, `RemoveTag`, `GetLayer`, `LayerMask("Sol, Eau")` and `Raycast` with a mask, in C++, Lua, Python, C#, AngelScript and Blueprint.
- **Physics**: two bodies whose layers do not touch pass through each other; a trigger ignores those layers too.
- **Rays** see every layer by default except "Ignorer les rayons".
- **The proofs**: `UnkenyPlayer --banc-tags`, `UnkenyEditor --banc-tags-editeur` and the script bench (`--selftest`, case a20; the drawing order: case a25).
