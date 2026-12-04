---
titre: Unkeny: Play and Simulate
resume: Play takes the pawn and looks through the game camera; Simulate lets the world run under the editor camera, with no pawn, while selection, dragging and the inspector stay live. Switching between them during a session, pause, the stop that restores the scene, and what a script knows about it.
ordre: 48
cles: unkeny editor play simulate simulation simulate in editor play in editor pie sie pause stop eject f8 alt+s pawn possession camera timer modedejeu isplaying issimulating
---

# Play and Simulate

The Unkeny editor runs a scene in two ways, like Unreal ("Play In Editor" and "Simulate In Editor").

| | Play (Space, ▶) | Simulate (Alt+S, hollow ▷) |
| --- | --- | --- |
| The world advances (physics, scripts, animations, timers, effects) | yes | yes |
| The pawn is possessed: keys, mouse and gamepads go to the game | yes | no |
| The view | the game camera | the editor camera |
| Selection, dragging, the gizmo, the inspector | no (the view belongs to the game) | yes, while it runs |
| Stop (Escape, ■) restores the scene from before | yes | yes |

The playback bar has six buttons: Play, Pause, Stop, Step, Eject, Simulate. The bar's badge reads "EN JEU",
"SIMULATION", "EN PAUSE" or "SIMULATION EN PAUSE", and the view border takes its colour: green in Play, teal in
Simulate, amber when paused.

## Simulate

Simulating from edit mode takes the same scene snapshot as Play. The world advances, but nobody plays: the game never
takes the input, even if you click in the view, and its actions stay at zero. The camera stays yours: the wheel zooms,
the middle button pans. You can pick a falling object, drag it elsewhere, or change its position in the Details: a
rigid body is teleported and the solver follows. The Details show the values as they move.

## Switching during a session

- From Play to Simulate (Alt+S, or the Simulate button): you release the pawn, the editor camera takes over where the
  game camera was, and the session goes on. Alt+S works even while the game has the input: the key comes back to the
  editor.
- From Simulate to Play (Space, F8 or the Play button): you take the pawn back from the current state, and the view
  returns to the game camera, which kept running on its own.

Nothing restarts when you switch: positions, velocities, frames counted by scripts and timers carry on. A timer set
during Play also advances while you simulate.

## Pause and stop

Pause works for both. In Simulate, Alt+S pauses and Alt+S resumes the simulation; Space, while paused, resumes in Play.
A Blueprint breakpoint also pauses, and Continue resumes the previous mode. A step (▶|) from Simulate stays a paused
simulation.

Stop restores the scene from before the launch, bit for bit, whether you played, simulated or switched between them:
positions, rotations, velocities and script variables.

## What a script knows

The script host tells each script the mode: 0 in edit mode, 1 in Play, 2 in Simulate (a pause keeps the mode it
suspends). The editor sets it every frame, before the world steps (`NkEditeurModeDeJeu`, then
`NkHoteScripts2D::PoserModeDeJeu`); an exported game always says 1. Scripts read it through `ModeDeJeu()`,
`IsPlaying()` and `IsSimulating()` (minor version 16 of the script interface, in the five text languages), and in
Blueprint through the "Is Playing" and "Is Simulating" nodes. A script that should act only for a player (a tutorial, a
camera that follows the pawn) tests `IsPlaying()`.

## The test bench

`UnkenyEditor --banc-simuler` proves it on the editor's real path: in Simulate a body falls, a script counts its
frames, a key or a click does not reach the script and the game does not have the input (in Play, the same key
arrives), the camera is the editor's, dragging moves the falling body; stopping restores the scene bit for bit; Play,
Simulate, Play keeps the session and the timer; pause freezes; 300 mixed actions, the selected entity destroyed and the
Blueprint hot-reloaded break nothing. Its counter-checks: `NK_WS_MUTATION=simuler-livre-entrees` (Simulate delivers
input) and `NK_WS_MUTATION=simuler-sans-restaurer` (stop keeps the simulated scene) turn their witness red.
