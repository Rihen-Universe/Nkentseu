---
titre: Unkeny: Play and Simulate
resume: Play takes the pawn and looks through the game camera; Simulate lets the world run under the editor camera, with no pawn, while selection, dragging and the inspector stay live. Switching between them during a session, pause, the stop that restores the scene, and what a script knows about it.
ordre: 48
menu: Play and Simulate
rubrique: demarrer
cles: unkeny editor play simulate simulation simulate in editor play in editor pie sie pause stop eject f8 alt+s pawn possession camera timer modedejeu isplaying issimulating
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page rebuilt on the model of unkeny-guide-essai (07/12/2026): real editor captures, each right after the sentence it
shows, caption below. The old figure is no longer displayed; its file stays in images/:
- ![From edit mode, Play takes the pawn and the game camera; Simulate runs the world under the editor camera.](images/unkeny-jouer-et-simuler.svg)
  Reason: a diagram, not the interface; the real captures show the buttons, the view border and the status bar.
-->

# Play and Simulate

This page shows you how to run your scene in the editor, in two ways: **Jouer** (Play) and **Simuler** (Simulate).

With **Jouer** (Play), you play: the game takes the **pawn** (the object you steer) and the game camera. With **Simuler** (Simulate), the world runs but nobody plays. You keep the editor camera.

| | Jouer (Space) | Simuler (Alt+S) |
| --- | --- | --- |
| The world advances (physics, scripts, animations, timers) | yes | yes |
| Keys and mouse go to the game | yes | no |
| The view | the game camera | the editor camera |
| You can select and drag an object | no | yes |
| Stop restores the previous scene | yes | yes |

## The playback buttons

In the top bar, six buttons control playback. They have no text: hover one and a bubble tells what it does. Jouer (Play) is the green triangle, and Simuler (Simulate) is the last button on the right.

![The top bar: the Jouer button (green triangle) and the Simuler button (on the right), boxed.](images/unkeny-jouer-et-simuler-barre.webp)

Between them are four buttons: pause, stop, step and eject the camera. Here are their bubbles.

![The four bubbles: "Mettre le jeu en pause", "Arrêter le jeu et revenir à l'édition", "Avancer d'une image (jeu en pause)" and "Éjecter la caméra du joueur" (F8).](images/unkeny-jouer-et-simuler-bulles.webp)

## Play

Click the green triangle. Its tooltip says "Jouer la scène" (Play the scene).

The view gets a green border, and a banner says "LE JEU A LA MAIN" (the game has control). Esc gives control back to the editor.

![During Jouer: the view border is green and the banner "LE JEU A LA MAIN" is boxed, like the Jouer button.](images/unkeny-jouer-et-simuler-jouer.webp)

## Simulate

Click the Simuler button, or press Alt+S. Its tooltip says "Simuler la scène sans joueur" (Simulate the scene without a player).

The view border turns teal (a blue-green). Keys and clicks do not reach the game: the wheel zooms and the middle button pans the view.

![During Simuler: the view border is teal and the Simuler button, boxed, is lit.](images/unkeny-jouer-et-simuler-simuler.webp)

You can pick a falling object and drag it elsewhere. You can also change its position in the **Détails** (Details, the panel that shows the values of the picked object).

## Switching between them

- From Jouer to Simuler: press Alt+S. You let go of the pawn and the session continues.
- From Simuler to Jouer: press Space, F8 or Jouer. You take the pawn back where it is.

Nothing restarts from zero: positions, velocities and timers keep going.

## Pause and stop

Click the yellow button, the pause one, to freeze the world. The view border turns amber (an orange-yellow).

![Paused during a simulation: the view border is amber and the pause button, boxed, is lit.](images/unkeny-jouer-et-simuler-pause.webp)

The status bar, at the bottom left, tells you where you are: "EN JEU" (playing), "SIMULATION" or "SIMULATION EN PAUSE" (paused simulation).

![The status bar in the three cases: EN JEU, SIMULATION and SIMULATION EN PAUSE.](images/unkeny-jouer-et-simuler-etats.webp)

The red square button stops the game. It restores the scene from before the launch, exactly as it was. This is true whether you played, simulated or switched between them.

## Going further

### What a script knows

The script host tells each script the mode: 0 in edit mode, 1 in Play, 2 in Simulate (a pause keeps the mode it
suspends). The editor sets it every frame, before the world steps (`NkEditeurModeDeJeu`, then
`NkHoteScripts2D::PoserModeDeJeu`); an exported game always says 1. Scripts read it through `ModeDeJeu()`,
`IsPlaying()` and `IsSimulating()` (minor version 16 of the script interface, in the five text languages), and in
Blueprint through the "Is Playing" and "Is Simulating" nodes. A script that should act only for a player (a tutorial, a
camera that follows the pawn) tests `IsPlaying()`.

### The test bench

`UnkenyEditor --banc-simuler` proves it on the editor's real path: in Simulate a body falls, a script counts its
frames, a key or a click does not reach the script and the game does not have the input (in Play, the same key
arrives), the camera is the editor's, dragging moves the falling body; stopping restores the scene bit for bit; Play,
Simulate, Play keeps the session and the timer; pause freezes; 300 mixed actions, the selected entity destroyed and the
Blueprint hot-reloaded break nothing. Its counter-checks: `NK_WS_MUTATION=simuler-livre-entrees` (Simulate delivers
input) and `NK_WS_MUTATION=simuler-sans-restaurer` (stop keeps the simulated scene) turn their witness red.
