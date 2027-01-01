---
titre: "Unkeny: game and window events in your scripts"
resume: Damage, timers, visibility, possession, pointer over an object, gestures, dropped files, window focus, pause and size. What an Unkeny script (C++, Blueprint, Lua, Python, C#, AngelScript) receives, when it receives it, and what stays solid when an entity dies during the call.
ordre: 51
menu: Game events
rubrique: scripts
cles: unkeny event damage applydamage timer settimer possession possess pawn controller pointer mouse click onclicked onmouseenter visible onbecamevisible gesture pinch drop focus pause quit window dpi safe area component field getfield setfield python pocketpy csharp c# mono
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page rebuilt on the model of unkeny-guide-essai (07/12/2026): the full text (584 lines) is kept in unkeny-evenements-du-jeu-reference. The old figure is no longer displayed; its file stays in images/:
- ![Animation: game and window events (damage, timers, gestures, focus...) reach the script, in six languages.](images/unkeny-evenements-du-jeu.svg)
  Reason: an animation at the top of the page, far from the sentence it illustrates, that does not show the screen; replaced by the real capture of the trial guide's Journal, right after the sentence it shows.
-->

# Game events

This page teaches you to make a script react when something happens in your game: a timer ringing, a hit received, a character the player takes control of.

An **event** is a signal that the game sends to your script. A script is a small program attached to an object, written in C++, Blueprint, Lua, Python, C# or AngelScript. In all six, the event has the same name: `WhenTimerFires` means "when the timer rings". In Blueprint it is a node, for example **When Timer Fires**.

## Listen to an event

Write a function that has the name of the event. The game calls it when the event happens. Here is a Lua script: at the start of the game it starts a **timer** (a countdown) named `bip` and sends **damage** (a hit) to `Cible`. It also **takes control** of `Pion` (possession). Each event writes a line with `Print`.

```lua
local G01_Evenements = Unkeny.Script("G01_Evenements")
function G01_Evenements:BeforeFirstFrame()
  Unkeny.SetTimer("bip", 0.1, false)
  if Unkeny.ApplyDamage(Unkeny.FindByName("Cible"), 5, "feu") then
    Unkeny.Print("G01 degats envoyes")
  end
  Unkeny.Possess(Unkeny.FindByName("Pion"))
end
function G01_Evenements:WhenTimerFires(name)
  Unkeny.Print("G01 minuterie " .. name)
end
function G01_Evenements:WhenPossessing(pawn)
  if Unkeny.NameIs(pawn, "Pion") then
    Unkeny.Print("G01 possede Pion")
  end
end
```

## See the events arrive

Put this script on the object `Joueur` and click **Jouer** (Play). The lines written by `Print` arrive in the **Journal** tab (the list of messages from the editor and the game), at the bottom of the editor.

![The Journal during Jouer: « G01 degats envoyes », « G01 possede Pion » and « G01 minuterie bip », each after the name of the object Joueur.](images/unkeny-guide-essai-f3-journal-court.webp)

The timer rings after 0.1 second, so `G01 minuterie bip` is the last line written. The Journal puts the newest at the top.

## The game events

| Event | What you receive | What causes it |
| --- | --- | --- |
| `WhenDamaged(source, amount, type)` | who hits, the amount, the type ("fire") | `ApplyDamage(target, amount, type)` |
| `WhenTimerFires(name)` | the timer name | `SetTimer(name, delay, repeat)` |
| `WhenBecameVisible()`, `WhenBecameInvisible()` | nothing | the object enters the camera view, or leaves it |
| `WhenPossessing(pawn)`, `WhenPossessed(controller)` | the pawn, or the controller | `Possess(pawn)` |

Window events (focus, pause, closing, size), pointer-over-object events (hover, click, drag) and input events (gestures, dropped file) are listened to the same way.

## Going further

- Events arrive at the end of a step or frame, never during the call that causes them. A timer rings once per frame at most.
- Hitting a dead object returns false, with no error; an amount or a delay that is not a number is refused and named in the Journal.
- Timers and possession survive the hot reload of the script; a scene change empties them.
- The detail of each language (Lua, Python, C#, AngelScript), the exported game, randomness, scenes, the interface, orientation, smoothing, script inheritance, the pointer and component fields: [game events in detail](@/manuel/engine/unkeny-evenements-du-jeu-reference).
- To try each event in the six languages: [the trial guide](@/manuel/engine/unkeny-guide-essai).
- The bench that proves all this: `Engine/Unkeny/src/Unkeny/Bench/NkUnkenyBenchGameScripts.cpp`, run by `UnkenyEditor --selftest`.
