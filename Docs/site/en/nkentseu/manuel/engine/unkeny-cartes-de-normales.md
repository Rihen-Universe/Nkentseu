---
titre: "Unkeny: sprite normal maps and 2D lighting"
resume: A sprite can carry a normal map. The 2D lighting then shades it by its relief, the side facing the lamp bright, the opposite side in the ambient light. The map is linked automatically when the image has its _normale.png neighbour, as in the Rihen library; you can change or remove it. Without a map, or without 2D lighting, nothing changes.
ordre: 55
menu: Normals and 2D light
rubrique: rendu
cles: unkeny 2d light lighting normal map relief sprite unlit library normale shading lamp ambient light2d normalmap
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation: a lamp moves past two brick walls; only the one with a normal map shows its relief.](images/unkeny-cartes-de-normales-lampe.svg)
- ![The editor's real view: the same brick wall and the same lamp, without a map on the left, with its map on the right.](images/unkeny-cartes-de-normales-capture.webp)
  Raison : a diagram or an old capture at the top of the page, replaced by the figures of this page.
-->

## Giving a sprite some relief

This page teaches you to give an image some relief. You need a **normal map** (an image that says which way each point faces). The lamp uses it to shade the relief.

**Step 1.** Click your object in the **Outliner** (the list of the objects of the scene). In the **Détails** (Details, the right-hand panel), open the **Sprite** block.

**Step 2.** Choose the image in **Texture**, then its map in **Carte de normales** (Normal map). The map links itself if it has the same name, followed by _normale.

**Step 3.** In the **Monde** (World) tab, tick **éclairage actif** (lighting on, to light the scene). Then put a lamp with **Placer des acteurs** (Place actors).

**Step 4.** Tick **Relief des normales** (Normals relief). The side facing the lamp lights up, the other stays dark. Untick the box to go back to the flat image.

![Before and after: the Relief des normales box is ticked, the brick wall gets some relief.](images/unkeny-cartes-de-normales-p1-relief.webp)

## Good to know

A sprite without a map is drawn as before. A scene without 2D light does not change either.

## Going further

**Why two versions of the same sprite**
In a scene **without** 2D lighting, a sprite carries its painted light: a tree already has its bright side and
its shadow. In a scene **with** 2D lighting, that painted light would fight your lamps: the tree would be bright
on the left even when the torch is on the right.

The Rihen library therefore ships every 2D element in two versions:

| file | for what |
|---|---|
| `arbre_cartoon_cote_1024.png` | the **lit** version, for scenes without 2D lighting |
| `arbre_cartoon_cote_1024_non_eclaire.png` | the **unlit** version (base colour and ink line, no light or shadow) |
| `arbre_cartoon_cote_1024_normale.png` | its **normal map**: the relief the 2D lighting reads |

The map follows the library convention: **R** to the right, **G** **up**, **B** towards you; the background is
(128, 128, 255), a surface facing you.

**Placing a sprite with its map**
1. Drag `arbre_cartoon_cote_1024_non_eclaire.png` from the Content into the scene, or pick it as a sprite's
   texture (the **Sprite** card of the Details).
2. If `arbre_cartoon_cote_1024_normale.png` sits **next to it**, it is linked **automatically**: the status bar
   says so ("with its normal map").
3. Turn on the scene's 2D lighting (**World** tab) and place a lamp (**2D Light** component).

The automatic link rule:

- `<name>_non_eclaire.png` looks for `<name>_normale.png`, then `<name>_non_eclaire_normale.png`;
- `<name>.png` looks for `<name>_normale.png`.

The file must exist; otherwise nothing is linked and the sprite stays as it is. Choosing another texture removes
the old image's map (then links the new one's, if any).

You can **change** the map or **remove** it ("None") in the Sprite card of the Details. Each action is undone
with Ctrl+Z. The map's path is saved **relative to the project**, like the texture's.

**Turning the relief off: the "Normal map relief" box**
**Both** versions of a sprite are linked to the same map automatically: `<name>.png` (lit) as well as
`<name>_non_eclaire.png`. On the lit version, the relief adds to the painted light: this is intended, and you
decide when you do not want it.

In the **Sprite** card of the Details, untick **Normal map relief**: the sprite is then drawn exactly like a sprite
without a map (to the pixel), and the map stays linked, ready to come back when you tick it again. The box is saved
with the scene and undone with Ctrl+Z; it is ticked by default.

**What the light does**
For each point of the sprite, each lamp counts according to the angle between the relief and the lamp's
direction (the **N·L** product), with its colour, range and shadows, as for the rest of the scene:

- the side **facing the lamp** receives today's light;
- the **opposite** side falls towards the **ambient** light;
- in ambient light alone, the top of the relief stays a little brighter than the bottom: the volume stays
  **readable** even far from the lamps.


A point light or a spot is seen from a height of **0.35 times its range**; a directional light comes at
45 degrees. The sprite's mirror (negative scale) and rotation flip and turn its relief.

**What does not change**
- A sprite **without** a map is drawn **exactly** as before, to the pixel.
- A scene **without** 2D lighting (or in **veil** mode) does not change: the map is not read.
- There is **no shader**: the relief is computed by the processor, then laid over the sprite. It is only
  recomputed when a lamp, a shadow or the sprite moves.

**Limits, stated**
- A sprite **bent by the wind**, or drawn in **2.5D**, has no relief yet.
- The relief is computed at **192 pixels** per side at most: at the edge of the silhouette, its transition
  spreads over one relief pixel.
- A non-uniform scale does not bend the normals; only its sign (the mirror) flips them.

