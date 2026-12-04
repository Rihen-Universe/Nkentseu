---
titre: Unkeny: tags and layers
resume: Several tags and one layer per entity, like Unity. Names are set in the project (64 tags, 32 layers and the collision matrix); scenes and prefabs keep them by name. Details, Outliner, scripts (C++, Lua, C#, Blueprint) and physics.
ordre: 52
cles: unkeny tag tags layer layers mask layermask matrix collision filter outliner details findbytag findwithtag hastag comparetag addtag removetag getlayer setlayer raycast ray physics trigger prefab rename
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is

An entity carries **several tags** ("Ennemi", "Volant", "Boss") and **one layer** ("Défaut", "Eau", "Joueur"). A tag
is for **finding** and **recognising**: "every enemy", "is what I hit a bonus?". A layer is for **filtering**:
physics (who meets whom) and rays (what a ray sees).

This is Unity's model (`tag`, `layer`, the collision matrix), with one difference: an entity can carry **as many
tags as you like** (64 names in a project).

## Project settings

**Window > Project settings: tags and layers**:

- **Tags**: the project's tag list (64 at most). "Renommer" renames everywhere; "Retirer" also removes it from the
  entities of the open scene (Ctrl+Z gives them back).
- **Layers**: 32 slots. Layer 0, "Défaut" (default), is fixed; "Ignorer les rayons" (ignore raycast, 2), "Eau"
  (water, 4) and "Interface" (UI, 5) are ready, as in Unity. Clearing a slot's name frees it.
- **Collision matrix**: one box per pair of layers. An empty box: those two layers **pass through** each other.
  "Tout touche tout" restores a new project's matrix.

These settings live in the `.nkprojet` (keys `tags.liste`, `calques.liste`, `calques.sansContact`, `tags.alias`).

## In the editor

**Details**, under the entity's name, a single row as in Unity:

- on the left, the **Tags**: one chip per tag, its cross removes it; **+** opens a list with a search field (type the
  name: a tag that does not exist yet is created, "Créer le tag …");
- on the right, the **Calque** (layer): the project's layers, and "Modifier les tags et les calques…".

**Outliner**: the **Filtre** button, left of "Entité", shows only the entities of one tag or one layer.

Every action (add, remove, change layer) is undone with **Ctrl+Z**.

## In files: always by name

A scene writes `"tags": "Ennemi;Volant"` and `"calque": "Eau"`, never a number. As a result:

- **renaming** a tag or a layer breaks nothing: the old name is kept (an alias), a scene written before finds it
  under the new one;
- **reordering** the project's list changes nothing in scenes;
- a scene without tags opens and saves **identically**: nothing new is written.

A **prefab** passes its tags and layer to its instances. An instance can **override** them: updating the prefab keeps
the override (like any other field).

The player does not read the `.nkprojet`: each scene carries the project table (the `tagsCalques` block), written by
the editor when the project has tags or layers.

## In scripts

| what you want | C++ (`Unkeny::Script`) | Lua, Python, C#, AngelScript (`Unkeny.`) | Blueprint |
|---|---|---|---|
| the first entity of a tag | `FindByTag("Ennemi")` | `FindByTag("Ennemi")` | Find By Tag (tag, rank 0) |
| all of them | `FindAllByTag(tag, array, max)` (returns the count) | `FindAllByTag(tag)` returns the count; `FindByTag(tag, i)` the i-th | Count With Tag, then Find By Tag (tag, i) |
| does it carry a tag? | `HasTag(e, "Boss")`, `HasTag("Boss")` (self) | `HasTag(e, "Boss")` | Has Tag |
| add, remove | `AddTag(e, t)`, `RemoveTag(e, t)` | `AddTag(e, t)`, `RemoveTag(e, t)` | Add Tag, Remove Tag |
| the layer | `GetLayer(e)` (number), `GetLayerName(e, ...)` | `GetLayer(e)` (the name) | Get Layer (name, number) |
| change layer | `SetLayer(e, "Eau")` | `SetLayer(e, "Eau")` | Set Layer |
| a mask by names | `LayerMask("Sol, Eau")` | `LayerMask("Sol, Eau")` | Layer Mask |
| a filtered ray | `Raycast(ox, oy, dx, dy, distance, mask)` | `Raycast(ox, oy, dx, dy, distance [, mask])` | Raycast 2D By Layers |

The entities of a tag come **by increasing identity**: the same order in every play.
A ray's default mask: **every layer except "Ignorer les rayons"** (in Blueprint, a mask of 0).
A layer is created in the project settings, not by a script: `SetLayer` with an unknown name returns false.

```lua
local Turret = Unkeny.Script("Turret")
function Turret:EveryFrame(dt)
  -- aim at the first enemy; the ray sees neither water nor the interface
  local target = Unkeny.FindByTag("Ennemi")
  local seen = Unkeny.Raycast(0, 0, 1, 0, 20, Unkeny.LayerMask("Défaut, Sol"))
  if Unkeny.IsAlive(seen) and Unkeny.HasTag(seen, "Ennemi") then
    Unkeny.Print("in sight")
  end
end
```

## Physics

The project's matrix is applied by the solver: two bodies whose layers do not touch **pass through** each other, and
a **trigger** does not report a body of a layer it does not touch. Changing an entity's layer (Details, script)
rebuilds its body at once, velocities kept.

A collider's "couches" (Details > Collision, sixteen per scene) stay what they were: a fine setting of one shape. The
two filters add up: two bodies meet only if they pass both.

## Cameras and lights

A **camera** draws only its layers (Details > Camera, "Calques dessinés", the culling mask): a minimap without the
UI, a view without the ghosts. A **light** lights only its layers (Details > Light, "Calques éclairés"): a sprite of
another layer keeps the ambient light. Both masks are written by name, like the rest; every layer by default. A
sprite's share of light is computed at its centre: a very large sprite gets a single tint.

## Proofs

`UnkenyPlayer --banc-tags` and `UnkenyEditor --banc-tags-editeur` (the table, round trip, renaming, old file,
prefabs, physics; Details, Outliner, settings, Ctrl+Z), and the scripts bench (`--selftest`, case a20: the nine
functions in C++, Lua, Python, C#, AngelScript and Blueprint).
