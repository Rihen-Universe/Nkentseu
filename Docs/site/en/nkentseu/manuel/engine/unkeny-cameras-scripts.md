---
titre: Unkeny: cameras from a script
resume: What an Unkeny script (C++ and Blueprint, soon the scripting languages) can do with cameras: make a camera the main one with or without a transition, swap two cameras, follow, shake, zoom, rotate, tilt, place a camera in a corner of the screen, go from the screen to the world, and react when the main camera changes. With the rules that protect the game.
ordre: 44
menu: Cameras by script
rubrique: cameras
cles: unkeny camera script abi main secondary setmaincamera swapcameras shakecamera zoomcamera screentoworld worldtoscreen event main camera changed whenmaincamerachanges refusal journal
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation: a script picks a gesture (follow, shake, zoom, rotate); the camera frame shakes.](images/unkeny-cameras-scripts-secousse.svg)
  Raison : a diagram or an animation at the top of the page, which does not show the interface.
-->

## Driving the cameras with a script

This page teaches you to move the cameras during play with a **script** (a small program stuck on an object). A script can switch camera, follow, shake or zoom.

**Step 1.** Pick the object that drives the cameras. Here it is the object Regisseur. Click it in the **Outliner** (the list of the objects).

**Step 2.** Look at the **Détails** (Details, the right-hand panel). In its list of blocks, the **Scripts** (scripts) block holds the script.

![The Details of the object Regisseur: the Scripts block, which holds its script, is outlined.](images/unkeny-cameras-scripts-p1-script.webp)

**Step 3.** In the script, call a gesture: make a camera the main one, follow, shake or zoom. The C++ example is at the bottom of the page.

In a **Blueprint** (a script made of linked blocks), these gestures are nodes of the **Camera** category. Set Main Camera and Shake Camera are two of them.

## Good to know

A gesture returns "true" when it is done. It returns "false" without ever crashing, in three cases. The camera is gone, a value is absurd, or the camera has no right to it. The refusal is written once in the **Journal** (the log, the list of editor messages).

When the main camera changes, every script receives an event at the end of the frame.

## Going further

This page completes [the cameras](@/manuel/engine/unkeny-cameras-2d).

**C++ example**: the boss camera takes over with a slide, then the screen shakes.

```cpp fragment
NkUnkEntite boss = FindByName("CameraBoss");
if (SetMainCamera(boss, NK_UNK_CAMERA_GLISSEMENT, 1.5f)) {
	ShakeCamera(boss, 0.2f, 0.6f);
}
```

**The gestures**
Each gesture targets a camera, that is an entity that carries the camera component. The name in brackets is the
table entry.

| Gesture | In C++ | What it does |
| --- | --- | --- |
| Make main (`RendrePrincipale`) | `SetMainCamera(cam, transition, duration)` | The camera becomes the main one, at once (0), with a fade (1) or a slide (2). A zero or negative duration is a cut. |
| The main camera (`CameraPrincipale`) | `GetMainCamera()` | Returns the main camera, or the null entity if there is none. |
| Swap (`InverserCameras`) | `SwapCameras(a, b)` | Exchanges their screen areas, their drawing order and, if one is the main camera, that role. |
| Follow (`SuivreCamera`) | `CameraFollow(cam, target, damping)` | The camera follows the target; a null target stops following. |
| Shake (`SecouerCamera`) | `ShakeCamera(cam, amplitude, duration, frequency)` | A shake that replaces the current one; a zero duration stops it. |
| Zoom (`ZoomCamera`) | `ZoomCamera(cam, zoom, pivot)` | The zoom around a point of the camera's area (0.5; 0.5: its centre) that does not move. |
| Screen area (`ZoneCamera`) | `SetCameraViewport(cam, min, max)` | The part of the window where the camera draws (a minimap: from 0.75; 0 to 1; 0.25). |
| Rotate (`TournerCamera`) | `SetCameraRotation(cam, radians)` | The rotation around the view axis. |
| Tilt (`InclinerCamera`) | `SetCameraTilt(cam, degrees)` | The tilt, from 5 to 90 degrees (90: from above). |
| Can become main (`PermettrePrincipale`) | `SetCameraCanBeMain(cam, yes)` | That right; it is not taken away from the main camera. |
| Activate (`ActiverCamera`) | `SetCameraActive(cam, yes)` | An inactive secondary camera is not drawn; the main camera is not deactivated. |
| Screen to world (`EcranVersMonde`) | `ScreenToWorld(screen, world, cam)` | A point of the window (in pixels) to the world's ground, rotation and tilt included. |
| World to screen (`MondeVersEcran`) | `WorldToScreen(world, screen, cam)` | The reverse, to place a health bar above an enemy. |

For both conversions, the null camera means the main one; with no camera at all, the scene's view is used.

```cpp fragment
// In a C++ script (Unkeny::Script): the boss camera takes over with a slide, the screen shakes.
NkUnkEntite boss = FindByName("CameraBoss");
if (SetMainCamera(boss, NK_UNK_CAMERA_GLISSEMENT, 1.5f)) {
	ShakeCamera(boss, 0.2f, 0.6f);
}
```

**In a Blueprint**
The same gestures are nodes of the **Camera** category: Set Main Camera, Get Main Camera, Swap Cameras, Camera Follow,
Shake Camera, Zoom Camera, Set Camera Viewport, Set Camera Rotation, Set Camera Tilt, Set Camera Can Be Main, Set
Camera Active, Screen To World and World To Screen. Each action node has a **fait** (done) output: true if the gesture
is done, false if it is refused (the refusal is named in the Journal, as in C++, and it is never a fault of the graph).
The **transition** pin of Set Main Camera is 0 (cut), 1 (fade) or 2 (slide). A camera is found by its name with Find
Entity By Name, or the main one with Get Main Camera.

For example, a director that, at the start of the game, tilts the current camera then switches to the boss camera:
Begin Play, then Set Camera Tilt (camera: Get Main Camera, degrees: 60), then Set Main Camera (camera: Find Entity By
Name "CameraBoss", transition: 2, duration: 0.5).

**The rules that protect the game**
A gesture returns true if it is done. It returns false, without ever crashing, if:

- the camera is null or dead, even destroyed earlier in the same frame;
- a value is not a finite number (a division by zero);
- a value is out of its range: an unknown transition, a zero or negative zoom, a tilt outside 5 to 90, an empty area,
  a camera that would follow itself, the same camera twice in a swap;
- the entity is not a camera;
- the camera is not allowed to become the main one;
- the application has no camera system.

Each refusal is **named in the Journal**, with the camera and the reason, for example
"[Caméras] Rendre principale « Minicarte » : refusé, elle n'a pas « peut devenir principale »". A script that repeats
the same refused gesture ten thousand times in a frame does not flood the Journal: the refusal is counted each time
and named once.

**When the main camera changes**
Every script of the scene receives the event "the main camera changed", with the old main camera and the new one,
**at the end of the frame** where the change happened, whatever caused it: a script, a swap, the main camera destroyed
and replaced. It never arrives during the call that caused it: a script that changes the main camera again when it
receives it will receive the next one in the following frame, without a loop. The first main camera of a game, or of
a scene just loaded, is not a change.

In the table, it is the JEU kind, sub-kind `NK_UNK_JEU_CAMERA_PRINCIPALE`: `autre` is the new main camera, `autre2` the
old one (it may be dead). Its name in scripts, `WhenMainCameraChanges`, comes with the vocabulary.

**What is proven**
`UnkenyEditor --banc-scenes`, witnesses (s26) to (s26e): the twelve expected refusals named, an avalanche of ten
thousand refusals named once, no dead camera passed to the system, the right event for each script (including when a
script changes the main camera on receiving it, and when the main camera is destroyed), values passed intact, and an
application without a camera system that refuses cleanly. Witness (s26f) repeats the test with the real camera
component: the minimap refused and named, the second camera made main with a slide, the right event. Witness (s26g)
plays a Blueprint: the minimap refused and named, the tilt set on the main camera found by Get Main Camera, the second
camera made main, no fault; and the built game carries the three cameras and the Blueprint. Each witness has its
counter-test.

