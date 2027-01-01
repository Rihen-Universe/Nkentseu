---
titre: Unkeny: cameras (main, secondary, minimap)
resume: One main camera and as many secondary cameras as you want. Split screen, minimap, switching from one camera to another (cut, crossfade or slide), swapping, cameras that follow, rotate, tilt and shake. With or without scripts.
ordre: 43
menu: 2D cameras
rubrique: cameras
cles: unkeny camera main secondary minimap split screen follow zoom rotation tilt shake roll transition crossfade slide swap
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![On the left, the main camera and a minimap placed in a corner; on the right, a screen split between two players.](images/unkeny-cameras-2d-ecrans.svg)
  Raison : a diagram or an animation at the top of the page, which does not show the interface.
-->

## Adding a camera and setting it up

This page teaches you to add a **camera** (what the player sees of the world) to your scene. You also learn to add a **mini-map** (a small view in a corner of the screen).

A camera is an object of the scene that carries a block of settings. Only one is the **main** camera: the one the player looks through.

**Step 1.** Open the **Placer des acteurs** (Place actors, the list of objects to add) panel. Click **Caméra** (Camera), or **Mini-carte** (Mini-map) for the small view.

![The Placer des acteurs panel: the Caméra and Mini-carte lines are outlined.](images/unkeny-cameras-2d-p1-placer.webp)

The first camera of the scene is the main one. The next ones are **secondary**: they are drawn on top. Ctrl+Z removes the camera you added.

**Step 2.** Click the camera in the **Outliner** (the list of the objects in the scene). In the **Détails** (Details, the right-hand panel), open the **Camera** block.

The **Principale** (Main) box says whether the player looks through this camera. Only one camera has it at a time.

![The Details of a camera: the Principale line of the Camera block is outlined.](images/unkeny-cameras-2d-p2-principale.webp)

**Zone min** (area, minimum corner) and **Zone max** (area, maximum corner) give the part of the screen where the camera is drawn. The top left corner is (0 ; 0). The bottom right one is (1 ; 1). **Zoom** is 1 for the normal view and 2 for twice as close.

![The Camera block: the Zone min, Zone max and Zoom lines are outlined.](images/unkeny-cameras-2d-p3-zone.webp)

In the editor view, each camera shows its frame, what it will see in play. It is orange for the main camera and blue for a secondary one.

![The editor view: the blue frame of a secondary camera is outlined in pink.](images/unkeny-cameras-2d-p4-cadres.webp)

## Switching from one camera to another

A camera becomes the main one at once, with a cross fade or with a slide. A cross fade makes the new view appear little by little. A secondary camera that covers the whole screen is not drawn: it waits for its turn.

## Good to know

Untick **Peut devenir principale** (Can become main) on a mini-map. It can no longer be made the main camera. The **Journal** (the log, the list of editor messages) says why. Turning or tilting a camera does not spoil the clicks.

## Going further

**A camera is an entity**
In Unkeny, a camera is an entity that carries the **Camera 2D** component (`NkCamera2D`). You add it like any other
component: **Add component**, then type `camera`.

- Its **position** is the point of the world it looks at.
- Its **rotation** turns the view around the viewing axis. The rotation gizmo, an animation track or a script turn
  it: nothing new to learn.
- The component says the rest: its area of the screen, its zoom, its tilt, the target it follows, its bounds and
  its effects.

**Placing a camera from the menus**
Shorter than adding the component by hand: the view's **Add** menu and the **Place** panel have two ready-made
entries.

- **Camera** (« Caméra »): a "Camera" entity at the centre of the view. In a scene with no camera yet, it is the
  **main** one; otherwise it is secondary (there is only ever one main camera).
- **Minimap** (« Mini-carte », in Add: « Mini-carte (caméra secondaire) »): a secondary camera already set in the
  top right of the screen (`zoneMin` (0.74; 0.04), `zoneMax` (0.97; 0.30)), seen from further away (`zoom` 0.35),
  `priorite` 10. Everything can then be tuned in the Details.

The new camera is selected; **Ctrl+Z** removes it. In the editor view, each camera shows its frame, what it will see
in the game: orange for the main one, blue for the secondary ones.

**The main camera and the secondary ones**
ONE camera is the **main** one (the `principale` box). It is drawn first, in its area. It is also the one that
clicks, scripts and the game interface (HUD) read.

The **secondary** cameras whose area does not cover the whole screen are drawn on top, from the smallest
`priorite` to the largest. That is how you make:

| What you want | The settings |
| --- | --- |
| A minimap at the top right | `zoneMin` (0.75; 0), `zoneMax` (1; 0.25), `zoom` 0.25, `priorite` 10 |
| A two-player split screen | the main camera (0; 0)-(0.5; 1) following player 1, a secondary one (0.5; 0)-(1; 1) following player 2 |
| A cutscene camera | a full-screen secondary camera: it waits until it is made main |

The area is read in fractions of the game screen: (0; 0) at the top left, (1; 1) at the bottom right. The `zoom`
multiplies the game's zoom: 1 shows what the game showed without cameras, 2 twice as close.

A secondary camera drawn on top has its **background** (`fond`, as 0xRRGGBBAA, dark by default): the view below does
not show through the minimap. An alpha of 0 makes it transparent.

A **full-screen** secondary camera is not drawn: it waits to become the main one. That is what lets you switch
from one camera to another without turning anything off.

**Switching cameras**
Making a camera the main one, in game or in the editor, is done in three ways:

- **cut** (transition 0);
- **crossfade** (transition 1): the new view appears on top of the old one;
- **slide** (transition 2): the view slides from the old one to the new one (position, zoom, rotation, area and
  tilt), smoothed at both ends.

Each camera keeps its settings when it stops being the main one: taking it back finds it as it was.

**Who may become main.** Untick `peutDevenirPrincipale` on a camera (a minimap, for instance): making it main is
then refused, the Log says why, and the main camera does not change. Ticking its `principale` box by hand is
refused the same way.

**Swap.** Swapping two cameras exchanges their areas and priorities: the minimap becomes the big view, and the old
big view goes to the corner. If one was the main camera, the other one becomes main; if it may not, the whole swap
is refused and nothing moves.

**The main camera destroyed.** If the main camera disappears (destroyed, or turned off), the highest-priority
camera that may become main replaces it at once, and the Log says so once. If none is left, the game keeps its
view from before the cameras.

**The event.** Each change of main camera carries a number that grows by one: scripts get the event « the main
camera changed » with the old camera and the new one.

**Follow, bound, have fun**
| Setting | What it does |
| --- | --- |
| `cible`, `amortissement` | the camera follows this entity; damping (seconds) makes it catch up smoothly, 0 sticks |
| `decalage` | the point aimed at, from the target (for example a little above the head) |
| `anticipation` | seconds of look-ahead in the direction of movement |
| `borner`, `bornesMin`, `bornesMax` | the view stays inside the level; larger than it, it is centred on it |
| entity rotation | turns the view (in degrees in the Details) |
| `incliner`, `inclinaison`, `distance` | tilts the view like the 2.5D: 90 from above, 30 grazing; distance gives perspective |
| `secousse`, `secousseDuree`, `secousseFrequence` | a shake that dies out by itself (an impact, an explosion) |
| `roulis`, `roulisFrequence` | a soft, permanent roll (a boat, a dream) |
| `aCoup`, `aCoupDuree` | a zoom kick: 0.2 adds 20 %, then falls back |

The tilt acts on the entities placed in depth (the **Depth 2D** component, see the 2.5D page): a minimap from above
(tilt 90) and a tilted big view can show the same board. Flat entities stay in the image plane, like the interface.

**Zoom around a fixed point.** Zooming while keeping a world point under the same pixel (the wheel under the mouse)
is done by `NkZoomCamera2D(scene, camera, zoom, point)`.

**Clicks stay right**
Rotating or tilting a camera does not break clicks: the conversion from the screen to the world goes through the
same view as the drawing, rotation and tilt included. `NkCameraSousEcran2D` says which camera is under a point (a
minimap above the big view), and `NkEcranVersMondeCamera2D` gives the world point, and the ground point in 2.5D.

**In C++**
```cpp fragment
#include "Unkeny/Game/NkUnkenyCameras.h"

// A minimap at the top right that may not become main.
const ecs::NkEntityId mini = scene.Creer("Mini-carte", NkVec2f(0.f, 0.f));
NkCamera2D c;
c.zoneMin = NkVec2f(0.75f, 0.f);
c.zoneMax = NkVec2f(1.f, 0.25f);
c.zoom = 0.25f;
c.priorite = 10;
c.peutDevenirPrincipale = false;
scene.Monde().Add<NkCamera2D>(mini, c);

NkSuivreCamera2D(scene, mini, heros, 0.f);       // it follows the hero
NkRendrePrincipale2D(scene, cinematique, 2u, 1.5f);   // a 1.5 s slide towards the cutscene camera
NkSecouerCamera2D(scene, principale, 0.3f, 0.4f);   // a 0.3-unit shake that dies out in 0.4 s
```

The player draws every view through `NkDessinerCameras2D`; a host of your own can do the same with its own drawing
function.

**What is proven**
The `UnkenyEditor --banc-cameras` bench measures each behaviour of this page on the real scene and the real
drawing, each witness with its counter-test (a deliberate mutation makes it fail).

The **Camera** and **Minimap** entries are proven by `UnkenyEditor --banc-vue-25d` (section C): the first camera is
the main one, the second is secondary, the minimap lands in its place in the top right, Ctrl+Z removes it, and a
click on the line of the Add menu places it (counter-tests `placer-sans-camera` and `menu-ajouter-sans-camera`).

