---
titre: Unkeny: mirroring a sprite, and the editor's mobile mode
resume: Turn a character to the left or upside down without touching its collision (the Mirror 2D component and the Set Flip node), make it face the wanted direction (side view, or 4 directions with the directions4 animator, in Blueprint and in C++), and tune a game for a phone in the editor, seeing and clicking what the phone will show.
ordre: 41
menu: Mirror and mobile mode
rubrique: rendu
cles: unkeny mirror flip flipX flipY symmetry turn sprite direction mobile phone device preview selection camera
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation: the character flips, its collision box and the sword it carries stay in place; on the right, the phone in portrait and landscape.](images/unkeny-miroir-et-mobile.svg)
  Raison : a diagram or an old capture at the top of the page, replaced by the figures of this page.
-->

## Flipping a sprite

This page teaches you to flip a character to the left, or upside down. Its collision does not move.

Your character is drawn facing right. When the player goes left, you flip the image. You do not need a second image.

**Step 1.** Click your object in the **Outliner** (the list of the objects of the scene). In the **Détails** (Details, the right-hand panel), look for the **Miroir** (Mirror) block. If it is missing, click **Ajouter un composant** (Add a component), then choose **Miroir 2D** (Mirror 2D).

**Step 2.** Tick **Horizontal**. The image is flipped left to right: the character looks the other way.

![Before and after: the Horizontal box of the Miroir block is ticked, the arrow looks left.](images/unkeny-miroir-et-mobile-p1-horizontal.webp)

**Step 3.** Tick **Vertical** instead. The image is flipped top to bottom.

![Before and after: the Vertical box of the Miroir block is ticked, the arrow is upside down.](images/unkeny-miroir-et-mobile-p2-vertical.webp)

Only the drawing flips. The position, the collision and the children of the object stay in place. The image turns around its **pivot** (the anchor point of the image).

## Good to know

A script can also flip the sprite, with the **Set Flip** node of a **Blueprint** (a script made of linked blocks). The **Appareil** (Device) menu, in the top bar, puts a phone on your scene.

## Going further

**Mirroring a sprite**
Your character is drawn facing right. When the player goes left, it must face left: you do not need a second image, you flip it. This is the **Mirror 2D** component (`NkMiroir2D`), Unity's `flipX` and `flipY`.

- **horizontal**: the image is flipped left-right (it faces the other way);
- **vertical**: the image is flipped upside down.

What changes, and what does not:

- only the **drawing** flips: the entity's position, rotation, scale, collider, body and children stay as they are. A character that turns keeps the same collision box, and the sword it carries (a child entity) does not flip with it: you decide;
- the image flips **around the entity's pivot** (its origin): a sprite whose pivot is on its left edge extends, once flipped, to the left of that pivot. With a centred pivot (the usual case for a character), it stays in place;
- a **2D shape** (rectangle, triangle, star...) flips the same way.

In the editor: select the entity, then **Add component > Mirror 2D**; its two boxes are in the Details. The mirror survives Play and Stop, the scene file and the built game.

### From a script

In Blueprint, the **Set Flip (Miroir)** node (Sprite category) takes the entity and the two boxes. In C++, the component fields by name:

```cpp fragment
// Face the wanted direction (side view): the last direction is kept when the key is released.
const float x = GetActionValue("Avancer"); // the walking axis: -1 (left) to 1 (right)
if (x > 0.1f || x < -0.1f) {
    SetFieldBool(Self(), "NkMiroir2D", "horizontal", x < 0.f);
}
```

The entity must carry the Mirror 2D component: otherwise the call is refused (it returns `false`) and the Log names the missing component.

**Facing the wanted direction: side view, and 4 directions**
`UnkenyEditor --exemple-tourner=FOLDER` writes a complete project, in Blueprint, and opens it:

- **side view** (`TournerCote`): the **Avancer** action drives the body's X velocity (the Y velocity is kept: gravity). Pushed left (below -0.1), **Set Flip** mirrors the drawing; pushed right (above 0.1), it restores it. In between (key released), nothing changes: the character keeps facing the last side;
- **top-down, 4 directions** (`TournerRpg`, a 2D RPG): the 2D axis **Deplacer** (ZQSD, by key position) drives the velocity of a body without gravity; the solver stops it at walls. The direction follows the stronger axis (0 down, 1 left, 2 right, 3 up) and is sent to the animator (**Set Animator Parameter**, name `direction`) only while moving: released, the animator keeps the last one, even after a hot reload of the Blueprint.

The **directions4** animator model ships with Unkeny, like **plateforme**: four states `bas`, `gauche`, `droite`, `haut`, tagged 0 to 3 (the clip played is the tag's clip: plug in your four clips), driven by the float parameter `direction`.

The same in C++ (the real scripting interface) are the classes `TournerCote` and `TournerRpg` in `Applications/UnkenyEditor/src/Script/NkEditeurExempleTourner.cpp`; the third one, `LanceurDe`, shows component field access: Space throws the 2.5D die (`SetFieldBool(die, "NkDe2D", "lancer", true)`) and makes a pawn jump (`SetFieldFloat(pawn, "NkProfondeur2D", "vitesseZ", 5)`).

Why the velocity and not **Move By**: Move By teleports the entity (it has no sweep as of 2 December 2026); a character walking into a wall would go through it.

**The editor's mobile mode**
The **Device** menu lays a phone, a tablet or a browser over your scene. The device lies **in the world**: the wheel enlarges it with the scene, panning moves it with the scene.

- **The device screen is a window onto the world**: you see the scene as it is underneath, with the same camera as the rest of the view. What you see in the device, you click, select and move with the handles.
- **Game camera preview** (a box of the Device menu): everything outside the device screen is hidden; only what the player will see remains.
- **Build** takes the device as its reference: on that device, the built game shows exactly the world rectangle that the device screen covers in the editor. On another screen, the project's camera rule (show all, fixed height, fixed width, bars, fill) decides the rest. On **Desktop**, the reference stays the editor view.
- **Reframe the device in the view** lays it again at the centre of what you are looking at: this is also where the game will start.

Before 2 December 2026, the preview redrew the scene inside the device with another camera (centred on the editor, with a zoom that varied as the square of the editor's): the scene slid inside the phone while moving around, and a click on what was seen in the phone selected nothing.

**The game's orientation on a phone**
A game built for Android (and HarmonyOS) keeps the **project's orientation**. It is chosen in **Window > Project settings: rendering and screen**, **Orientation** row (since December 6, 2026), or in the **Build** window, **Orientation** row: both are the same setting. The project remembers it (`.nkprojet`, key `jeu.orientation`) and each window reads it back when it opens.

To **lock** one orientation, whatever the phone does: **Portrait** or **Landscape**. For the game to **turn** with the phone: **Sensor** (even when the user locked rotation) or **Free** (the phone's rotation lock is respected).

| Choice | What the game does | Android (`screenOrientation`) | HarmonyOS |
| --- | --- | --- | --- |
| **Landscape** (the default) | stays in landscape | `landscape` | `landscape` |
| **Portrait** | stays in portrait | `portrait` | `portrait` |
| **Sensor** | turns with the device, all four ways | `fullSensor` | `auto_rotation` |
| **Free** | the system decides | `fullUser` | `unspecified` |

The game **fills the screen** in its orientation: the project's camera rule (show all, fixed height, fixed width, fill) says what the world shows beyond the reference frame, and the interface anchors in the safe area. Black **bars** only appear when the project chooses the **bars** rule (keep the aspect ratio).

From the command line: `UnkenyEditor --construire=android --orientation=portrait ...` (`paysage`, `portrait`, `capteur`, `libre`, or `landscape`, `sensor`, `free`; without the option, the project's, otherwise landscape).

Why the game also asks its window: before December 2, 2026, the manifest already said "landscape", but the game window asked for "sensor" when it was created, over the manifest; in the emulator, with no sensor, the game stayed in portrait and the landscape board was drawn small in the middle of the screen.

**When the screen turns** (December 6, 2026): the game carries on where it was, without restarting (the manifest declares `configChanges`), and its image fills the whole screen at the new size again. Before, a phone that recreates the game's surface during the rotation (or coming back to the game after turning the device on the home screen) left the rendering at the old size: a black screen in landscape, the image squeezed into a square at the bottom in portrait. The bench: `rotation.sh` in the emulator (rotation through `adb emu rotate`, captures before and after, empty rows and columns counted).

**iOS**: the application's orientation list (`UISupportedInterfaceOrientations` in Info.plist, iPhone and iPad) comes from the same setting as soon as Jenga knows `iosorientations([...])` (batch prepared on December 6, 2026, waiting for integration); Portrait or Landscape adds `UIRequiresFullScreen`. Before, it was fixed (portrait and both landscapes). What happens on an iPhone could not be checked on this machine (no Mac).

**The game's frame: filling the screen, in portrait and in landscape**
Without a setting, the built game keeps the editor's viewfinder as its reference view (or 1280 x 720 from the command
line): on a phone in portrait, a square board then covers only half of it. The project can declare the rectangle of the
world it always shows entirely, its **frame**: in the `.nkprojet`, the `jeu.cadre` key gives the centre then the size,
in metres (`jeu.cadre=0 -0.77 11.6 10.3` for `Labo/NKORA_Unkeny`: the board, the resting die and the instruction band).
Building turns it into the cooked reference view and centres the camera on it; with the "show everything" camera rule,
the frame fills the screen in its smaller dimension (the width in portrait, the height in landscape) and the world
beyond is visible: give the game's background a size that covers everything. The Journal says so:
"[camera] reference = le cadre du projet (jeu.cadre)". The bench: `Labo/NKORA_Unkeny/outils/banc_plein_ecran.sh`
(four screens, read in the pixels; counter-test `NK_WS_MUTATION=cadre_projet_ignore`).

**Changing the orientation during play**
The project's orientation is only the **starting** one. A script can change it at any time: a menu in portrait, then a match in landscape, then hand control back to the phone.

| Script request | What the screen does | Android (`setRequestedOrientation`) |
| --- | --- | --- |
| `SetOrientation("Landscape")` (0) | turns to landscape and stays there | `SCREEN_ORIENTATION_LANDSCAPE` |
| `SetOrientation("Portrait")` (1) | turns to portrait and stays there | `SCREEN_ORIENTATION_PORTRAIT` |
| `SetOrientation("Sensor")` (2) | follows the sensor, even when the phone's rotation lock is on | `SCREEN_ORIENTATION_FULL_SENSOR` |
| `SetOrientation("Free")` (3) | follows the sensor, but honours the phone's rotation lock | `SCREEN_ORIENTATION_FULL_USER` |

When the screen has turned, the game tells its scripts through **WhenOrientationChanges(degrees)** (0, 90, 180 or 270); **GetOrientation()** returns the shape seen, 0 landscape or 1 portrait. Inside WhenOrientationChanges, GetOrientation already returns the new shape: the one the event states comes before the window size, which follows a little later, until the next resize. The safe area is read again on each rotation: the notch moves from one edge to another, and the game's interface follows it. The script names are described with the scripts' ABI 17; the same vocabulary exists in C++, Lua, Python, C#, AngelScript and Blueprint.

On a computer the window does not turn: the request is kept, nothing turns.

**The picture under the notch.** The built game extends under the cutout of the screen's short edges (the notch, the camera hole): in landscape, no more black band on the notch side. The game's interface stays inside the safe area, which tells where the cutout is.

Under the hood, in NKWindow (`NkWindowConfig`): `cutoutShortEdges` (the cutout, set on Android's UI thread) and `autoRotateRespectsUserLock` ("free"), both false by default, so other applications do not change; on Android, `NkWindowOrientationChangedEvent` and `NkWindowSafeAreaChangedEvent` are sent when the screen turns.

**The benches**
- `UnkenyEditor --banc-orientation`: the four names (round trip, unknown refused), the game workspace (one `orientation` line for each), the Build window on the real frame (the click chooses, the project remembers, the window reads back, another project keeps its own), robustness (unreadable value, two clicks, build in progress, 200 clicks); counter-proofs `orientation_ignoree` and `orientation_non_retenue`. The proof on the device: the APK built by `--construire=android --lancer-sur=avd:<name>` opens in landscape in the emulator.
- `UnkenyEditor --banc-miroir`: the drawing flipped around the pivot (the drawn vertices), the shape, the snapshot, the file, robustness; counter-proof `NK_WS_MUTATION=miroir_ignore`.
- `UnkenyEditor --banc-tourner`: the Blueprint and the C++ play in the same game, with the same keys, and give the same values (side view: D, Q, released; top-down: Z, S, Q, D, released, the diagonal, the wall); hot reload, destroyed entity, 1,200 frames of random keys; the die and the pawn driven by their fields; the written project reopened. Counter-proofs `tourner_cote_sans_garde` and `tourner_rpg_sans_garde`.
- `UnkenyEditor --banc-mobile`: the rasterised image of the device (the square is seen where it is, after wheel and pan), the click that selects it, the preview that hides the outside, the built game read back from disk; counter-proofs `mobile_apercu_recentre` and `mobile_cuisson_viseur`.

