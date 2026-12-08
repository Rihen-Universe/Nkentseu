---
titre: Unkeny: 2.5D inside the 2D engine
resume: A board that recedes, pawns sorted by depth, a height with its shadow on the ground, and a rolling die, without leaving the 2D engine. One tilted camera, three components, and what each technique costs.
ordre: 40
menu: 2.5D
rubrique: rendu
cles: unkeny 2.5D perspective depth board pawn shadow jump die isometric parallax
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation: the 2.5D camera moves; the far layer slides slowly, the near layer slides fast.](images/unkeny-2-5d-parallaxe.svg)
  Raison : a diagram or an animation at the top of the page, which does not show the interface.
-->

## Tilting the camera for a 2.5D view

This page teaches you to see your scene "from three quarters" without a 3D engine. The board then runs away to the back. This is called **2.5D**. It also runs on a modest phone.

**Step 1.** Click your main camera in the **Outliner** (the list of the objects). In the **Détails** (Details, the right-hand panel), open the **Camera** block.

**Step 2.** Tick **Incliner** (Tilt). Then set **Inclinaison** (Tilt angle). It is in degrees: 90 shows the scene from above, 55 from three quarters, 30 almost flat on the ground.

![The Camera block: the Incliner and Inclinaison lines are outlined.](images/unkeny-2-5d-p1-incliner.webp)

The scene goes 2.5D. The editor and the game draw the same view: what you see is what the player sees.

**Step 3.** For an object to run away with the ground, give it the **Profondeur 2D** (Depth 2D) component. It is a block of settings that puts the object on the ground, standing or lying. Without it, the object stays flat, like the interface.

## Good to know

In the view bar, the **2.5D** button shows the tilted scene (pressed) or the flat one, seen from above (released). Flat is simpler to place your objects. The button only changes the editor view: **Jouer** (Play) always shows 2.5D. To start from a ready game: **Nouveau projet** (New project), then **Jeu 2.5D** (2.5D game).

## Going further

**What it is for**
You are making a board game, a strategy game or a "three-quarter view" game; you want the board to recede towards the back, the pawns at the back to pass behind those in front, a jumping pawn to leave its shadow on the ground, and a die that really rolls. You do not need a 3D engine for that: Unkeny does it in its 2D engine, for modest phones.

Everything fits in three components (`Profondeur/NkUnkenyProfondeur.h`):

- `NkPerspective2D`: the tilted camera of the scene. Put on any entity, it turns a 2D scene into a 2.5D scene. The first active one wins.
- `NkProfondeur2D`: an entity placed in depth. Its `NkTransform2D` becomes its place **on the ground**; the component says whether it stands (a pawn) or lies on the ground (a board), its height, its jump and its shadow.
- `NkDe2D`: a six-sided die, a true cube projected by the same camera.

They are described components: the editor shows and edits them in the Details panel ("Add a component > Perspective, Profondeur, De"), the scene saves them, a prefab carries them, an animation can move them. The editor view and the exported player draw them with the same code (`NkDessinerPartie`): what you see in the editor is what the player sees, on PC as on Android.

**The two frames**
- **The ground**: `x` to the right, `y` towards the back of the board, `z` up. This is what the transform of an entity in depth holds.
- **The image**: Unkeny's usual 2D plane. The projection goes from the ground to the image; then the view (`NkVue2D`: zoom, panning, the editor viewport) goes from the image to the screen, exactly as before.

A scene without `NkPerspective2D` does not change by a single pixel, even if its entities carry `NkProfondeur2D` (bench P11 checks it vertex by vertex).

**The tilted camera**
A pinhole camera looks at the ground with the angle `inclinaison`, from the distance `distance` of the point `foyer`. With `u = x - foyer.x`, `w = y - foyer.y`, `s = sin(inclinaison)` and `c = cos(inclinaison)`:

- height in the image: `haut = w s + z c`;
- depth: `prof = w c - z s + distance`;
- image point: `foyer + (u, haut) × distance / prof`.

This projection is **exact**: bench P1 compares it, on 588 points and four cameras, with a "look-at" camera built separately; the difference is zero within 10⁻⁴ unit.

| Setting | Effect | Default |
|---|---|---|
| `inclinaison` | 90 = top view; 55 = three-quarter; 30 = grazing. Clamped to [5, 90] | 55 |
| `distance` | small = strong perspective; large = weak; 0 = none (oblique projection: nothing shrinks, like an isometric view) | 14 |
| `foyer` | the ground point that stays in place in the image | (0, 0) |
| `subdivisions` | the cells of a ground sprite: 0 = automatic (error kept under half a pixel), 1 to 32 = forced | 0 |
| `trierProfondeur` | sort by depth inside a layer | true |

The finger on the board: `NkEcranVersSol(scene, screen, ground)` returns the ground point under a screen point (the exact inverse, bench P2). This is what you need to know which cell was touched.

The game camera can also carry the tilt itself: tick **Tilt** (« Incliner ») on the main camera (Details, Camera 2D, see [the cameras](@/manuel/engine/unkeny-cameras-2d)). The scene then becomes 2.5D with the same formulas.

**In the editor: the "2.5D" button and the template**
**Start from a ready-made 2.5D game.** In the launcher, **New project > 2.5D game** (« Jeu 2.5D ») creates a scene that is set up and playable at once: a tilted main camera following the hero, a ground lying flat, trees, crates and a die standing in the depth, and a hero walking in four directions (ZQSD or the stick). Press **Play**: the hero moves, the camera follows.

**The "2.5D" button of the view bar.** It says how the editor view shows the scene:

- **pressed** (the default): the view shows the scene as the tilted camera projects it, like the game;
- **released**: flat, the ground seen from above. This is the view for placing and aligning: a grid cell has the same size everywhere.

In both cases the click follows the drawing: you select an entity where you see it. The button only changes the editor view: **Play** always shows the game in 2.5D, and the game's clicks and scripts always read the projected ground. If the scene has no 2.5D (no tilted camera, no Perspective 2D), the button stays released and its tooltip says what to tick.

**What is not projected.** An entity without `NkProfondeur2D` is not in the depth: it keeps its place in the image, does not shrink, and goes in front of everything in the depth of its layer. To make a sprite recede with the ground, give it the Depth component.

**The techniques, their cost and their accuracy**
### The board lying on the ground

A `NkProfondeur2D` sprite in "on the ground" mode (`mode = 1`) is cut into N × N cells; each vertex is projected exactly, and the texture follows. Why cells: NKGui's draw list only knows 2D vertices, and a textured quadrilateral in one piece would make the picture slide along its diagonal. The error to the exact image drops like 1 / N² (bench P5, an 8 × 8 unit board at 64 pixels per unit, tilt 50, distance 10):

| Cells | Triangles | Maximum error |
|---|---|---|
| 1 | 2 | 58.3 px |
| 2 | 8 | 21.7 px |
| 4 | 32 | 6.8 px |
| 8 | 128 | 1.9 px |
| 16 | 512 | 0.52 px |

In automatic mode, Unkeny measures the error of a single cell on the sprite itself and picks the smallest N that brings it under half a pixel: a large near board gets many cells, a small distant tile very few.

The other way, a homography in the shader, would have required one more coordinate in NKGui's vertices and its four graphics back ends, for the whole engine: set aside.

### Standing pawns, sorted by depth

A sprite or a shape in "standing" mode (`mode = 0`) keeps facing the camera; its foot is projected, and it shrinks in the distance (`echelleProfondeur`). Inside one layer, entities in depth are drawn **from far to near**; something lying on the ground (a board) goes under everything standing in its layer; a sprite without depth goes in front, and is not projected (it keeps its place in the image). The cost: one projection and one sort key per entity.

`biais` shifts the sort key (positive = in front): a pawn standing on a tower at the same place.

### Height Z, the jump and the shadow

`hauteur` lifts the entity; its shadow stays on the ground, wider and paler as it rises (bench P6: the shadow of a pawn at height 2 stays within 1 pixel of its ground place, while its foot rises by 97 pixels). The jump: set `vitesseZ`; the scene applies `gravite` and `rebond` every frame (bench P7: the maximum height follows v² / 2g, the landing comes at 2v / g).

The shadow is two projected ground discs: a few dozen triangles per entity, the most expensive item of the 2.5D (see the cost below). Turn it off (`ombre = false`) where it is not needed.

### The rolling die

`NkDe2D` is a cube projected by the scene camera: its faces turned towards the eye, lit according to their orientation, and their pips. Set `lancer` to true: it leaves in its `direction` with its `force`, bounces, rolls, slows down, then lies flat and writes its top face into `valeur` (opposite faces add up to 7). Chance comes from `graine`: the same seed gives the same throw (bench P9). In a scene without a tilted camera, the die is seen from above.

**The imposed face** (02/12/2026). In a board game, the rules roll the die, not the physics. Set `faceImposee` between 1 and 6 before the throw: the die rolls exactly as before (same path, same time), then lands on THAT face, and `valeur` says it. At 0 (the default), it lands on its highest face, as before. The face stays set from one throw to the next: your game changes it before each throw. From a script: `Unkeny.SetFieldInt(die, "NkDe2D", "faceImposee", 5)`, then `Unkeny.SetFieldBool(die, "NkDe2D", "lancer", true)`. Bench: `UnkenyEditor --banc-2-5d`, P9h (6 faces x 8 seeds, all landing on the wanted face) and P9i (the slowest landing, 2.4 s); counter-test `NK_WS_MUTATION=de-face-libre`, P9h turns red.

Other ways for an object with volume, possible later: pictures from 8 angles (drawings to produce, fixed angles) and slice stacking (a cost per slice).

### Parallax

With a tilted camera, parallax comes from depth: when the focus slides, the near slides more than the far, in the ratio of their scales (bench P8). Unkeny's tile layers also have a `parallaxe` field, but no tile map is drawn by the engine yet.

**Cost per frame**
Measured by bench P12 (200 pawns and a board, Debug build, without a graphics card: building the draw list only, 2 December 2026):

| Scene | Time per frame | Triangles |
|---|---|---|
| 2D (no tilted camera) | 0.21 ms | 402 |
| 2.5D, pawns without shadow | 0.96 ms | 528 |
| 2.5D, pawns with shadow | 2.59 ms | 6,128 |

The shadow is the largest part (two smoothed discs per pawn); a Release build is much faster than these Debug figures.

**What is not there yet**
- Wind does not bend an entity in depth; a 2D mesh does not lie on the ground.
- (Done on 02/12/2026.) A script reads and writes the fields of `NkProfondeur2D` and `NkDe2D` by name, like those of any component of the scene (see "Reading and writing a component field" in [the game events](@/manuel/engine/unkeny-evenements-du-jeu)): `Unkeny.SetFieldFloat(Unkeny.Self(), "NkProfondeur2D", "vitesseZ", 6)` makes it jump, `Unkeny.SetFieldBool(die, "NkDe2D", "lancer", true)` throws the die, and `Unkeny.GetFieldInt(die, "NkDe2D", "valeur")` reads its face.

**The bench**
`UnkenyEditor --banc-2-5d` (the engine, then the editor: menu, settings, mouse picking, view) and `UnkenyPlayer --banc-2-5d`. `UnkenyEditor --banc-vue-25d` measures the 2.5D on the image: three squares on the ground, their place on screen compared with the camera formula (within 1.5 pixel), the "2.5D" button clicked (pressed, released, then in Play), the click that follows the drawing, and the "2.5D game" template created by the launcher then played (the hero moves, the camera follows). Each witness has its counter-proof through `NK_WS_MUTATION` (`projection-inversee`, `profondeur-sans-tri`, `profondeur-sol-affine`, `profondeur-ombre-suit`, `saut-sans-gravite`, `de-sans-arret`, `projection-sans-fuite`, `prise-sans-profondeur`).

