---
titre: Unkeny: game events in detail (reference)
resume: Reference for game and window events in scripts: damage, timers, possession, the six languages, the exported game, randomness, scenes and cameras, the interface, orientation, smoothing, script inheritance, the pointer and component fields.
ordre: 52
menu: Events: reference
rubrique: scripts
cles: unkeny event damage applydamage timer settimer possession possess pawn controller pointer mouse click onclicked onmouseenter visible onbecamevisible gesture pinch drop focus pause quit window dpi safe area component field getfield setfield python pocketpy csharp c# mono
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Reference page created on 07/12/2026: keeps the full old text of unkeny-evenements-du-jeu (shortened on the model of the trial guide). Source: archive unkeny-evenements-du-jeu_en_avant.md. The animation figure at the top is no longer displayed (its file stays in images/).
-->

# Game events in detail

This page is the reference for events and everything around them in scripts: the six languages, the exported game, randomness, scenes, the interface, messages, orientation, smoothing, inheritance, the window, the pointer and component fields. Read the short page "Game events" first, then come back here when you need a detail.

## What it is for

A Noge script receives game events (damage, a timer firing, a possessed pawn) and window events (focus, pause,
closing). Unkeny scripts receive them too, under the same names in the three languages: the C++ method of
`Unkeny::Script`, the Blueprint event node, the Lua function. Names follow the Unkeny vocabulary grammar (When,
While, Every, Before, After).

## The game

| Event | What you receive | What causes it |
| --- | --- | --- |
| `WhenDamaged(source, amount, type)` | who hits (may be null or dead), the amount, the type ("fire") | `ApplyDamage(target, amount, type)` |
| `WhenTimerFires(name)` | the timer name | `SetTimer(name, delay, repeat)`, `ClearTimer(name)` |
| `WhenBecameVisible()`, `WhenBecameInvisible()` | nothing | the entity sprite enters the camera view, or leaves it |
| `WhenPossessing(pawn)`, `WhenUnpossessing(pawn)` | the pawn (on the controller) | `Possess(pawn)`, `Unpossess()`, another controller, the pawn destroyed |
| `WhenPossessed(controller)`, `WhenUnpossessed(controller)` | the controller (on the pawn) | the same |

`GetPawn()` and `GetController()` tell the new state at once, before the events arrive. In Blueprint the nodes are
Apply Damage, Set Timer By Name, Clear Timer By Name, Possess, Unpossess, Get Controlled Pawn and Get Controller.

In Lua:

```lua
local Turret = Unkeny.Script("Turret")
function Turret:BeforeFirstFrame()
  Unkeny.SetTimer("shot", 0.5, true)
end
function Turret:WhenTimerFires(name)
  Unkeny.ApplyDamage(Unkeny.FindByName("Player"), 10, "laser")
end
```

In Python (PocketPy 2.2, a `.py` file or a `py:Turret` name): the class derives from `Unkeny.Script`, and `self`
keeps its state. A method declares only the values it reads: the event's remaining values are left aside, as in
Lua. A number is an `int` or a `float`, an entity an `int`, a vector PocketPy's `vec2` (`p.x`, `p.y`), "nothing"
is `None`.

```python
class Turret(Unkeny.Script):
    def BeforeFirstFrame(self):
        self.shots = 0
        Unkeny.SetTimer("shot", 0.5, True)
    def WhenTimerFires(self, name):
        self.shots += 1
        Unkeny.ApplyDamage(Unkeny.FindByName("Player"), 10, "laser")
```

In C# (a `.cs` file or a `cs:Turret` name): Unkeny opens Mono AT RUN TIME (nothing is linked into the game) and
compiles the script when it loads. Mono is looked for in `NK_MONO_DOSSIER`, then `%LOCALAPPDATA%\Programs\Mono\Mono`,
then `C:\Program Files\Mono`; without it, C# is refused with a message saying so, and the rest of the game runs.
Windows only for now. A public method receives the values converted to its parameters' types (`long` for an
entity, `bool`, `float` or `double`, `string`); an Unkeny function returns a value that converts by itself.

Hot reloading a `.cs` takes back the place of the script with the same name: you can rewrite and reload it as many
times as you like (the bench does it 1,000 times), it uses nothing up. A version that does not compile is refused, the
error names the file, and the old version keeps playing. An instance already born keeps its version; a new instance
takes the new one. A known limit: Mono never unloads a compiled version, each one stays in memory (a few kilobytes)
until the end of the game.

```csharp
public class Turret : Unkeny.Script {
    int shots = 0;
    public void BeforeFirstFrame() { Unkeny.SetTimer("shot", 0.5, true); }
    public void WhenTimerFires(string name) {
        shots += 1;
        Unkeny.ApplyDamage(Unkeny.FindByName("Player"), 10, "laser");
    }
}
```

In AngelScript (2.39, a `.as` file or an `as:Turret` name): the class implements `Unkeny::Script`, and its fields
keep its state. An Unkeny function takes whatever you give it (bool, integer, real, `string`, value) and returns an
`Unkeny::Valeur`: `p.x` and `p.y` for a vector, and it converts by itself to `double`, `float`, `int64` (an entity),
`int`, `bool` or `string`. A method receives the values converted to its parameters' types, at most as many as it
declares. An Unkeny function that refuses throws an exception, which `try { } catch { }` catches. An endless
recursion stops on "Stack overflow", and the game goes on.

```angelscript
class Turret : Unkeny::Script {
    int shots = 0;
    void BeforeFirstFrame() { Unkeny::SetTimer("shot", 0.5, true); }
    void WhenTimerFires(string name) {
        shots += 1;
        Unkeny::ApplyDamage(Unkeny::FindByName("Player"), 10, "laser");
    }
}
```

## Scripts in the exported game

The build carries the text scripts your scenes name (`.lua`, `.py`, `.cs`, `.as`) as they are, in the game's
`scripts/` folder, and the player loads them at startup, like the editor: the same door rises by 2 m in the editor
and in the exported game, whatever the language. A name without a file (`lua:Porte`) is refused, and says so.

One process (the editor, or the game) holds as many text script classes as its memory allows, all languages
together: there is no ceiling any more (since 02/12/2026, ABI minor 17; before, it was 64, then 4,096). The bench
loads 10,000 of them, and each one answers. Should memory run out, the next class would be refused, and the Journal
would say so, naming the script: `lua:Porte refusé : la mémoire ne donne plus de place pour une classe texte`.
Reloading a script takes back its own place; closing a project gives its places back.

How it works: since minor 17, the host creates an instance through `CreerAvecContexte(contexte)`, a new entry at the
end of `NkUnkClasseV1`, and the context designates the class. Before, `Creer()` had no context, so each class needed
its own function, hence a number fixed in advance. A C++ module compiled before 17 (in 15, in 16) does not have these
members: the host reads the module's minor and calls `Creer()`, as before. It runs without being recompiled.

Mono follows a simple rule (decided on 02/12/2026): an exported game carries Mono ONLY if it has at least one C#
script, and the build says so in the Journal ("Mono livre" or "Mono non livre"). The reason is weight: installed
Mono weighs 612 MB, and the game carries only what it needs to compile and run its C# scripts (19 MB, in `mono/`:
the runtime, mscorlib, System, System.Core, System.Xml, the mcs compiler and the configuration). The player takes
this Mono before the machine's. If you remove your last C# script, the next build removes `mono/`. This Mono needs
the Visual C++ redistributable (VCRUNTIME140.dll), present on most Windows machines.

Our C# runs on Windows and, since 03/12/2026, on ANDROID. A phone has no C# compiler: the Android build therefore
compiles each C# script AHEAD OF TIME, on your computer, with the Windows Mono, and the phone only loads them. The
game carries, in `assets/mono/`:

- `android/<abi>/`: the Mono runtime for Android (`libmonosgen-2.0.so`, `libSystem.Native.so`) and its base library
  (`System.Private.CoreLib.dll`, `mscorlib.dll`, `System.Runtime.dll`), about 8 MB per ABI, 3 MB once compressed in
  the APK. Mono exists only for `arm64-v8a` (phones) and `x86_64` (the emulator); the APK's ABIs follow
  `NK_UNKENY_ABIS`, otherwise both;
- `scripts/`: one library per C# script, named `<script>_<fingerprint>.dll`. The fingerprint (FNV-1a 64) is computed
  from the script's text and from the names of the libraries it uses: the Android player computes the same name from
  the text it loads, and never takes a library compiled for another text.

The build says so in the Journal: "Mono livre pour Android (interpreteur seul, le jeu a 12 script(s) C#) :
mono/android, 1 ABI, 8.1 Mo ; 13 bibliotheque(s) precompilee(s) dans mono/scripts". A script that does not compile
is a build ERROR, with its name. On first launch, the player copies these files into the application's internal
folder (`/data/data/<package>/files/nkmono`), then Mono opens them. Mono runs there as an INTERPRETER ONLY: no code
of the scripts is generated on the phone (Mono only prepares a few small internal relays). If a library is missing,
the player refuses that script and says so in its log, which you read with `adb logcat` ("[jeu] manque : script
« Contenu/Scripts/G10_Capacites.cs » (cs) : ... script C# non precompile : G10_Capacites
(mono/scripts/G10_Capacites_e2aa280efde4aa94.dll absent ; l'export pour Android le compile)"), and the rest of the
game runs. This only happens if the game folder was changed by hand after the build: build the game again.

What we measured in the emulator (x86_64, Android 14): chapters G01 to G09 of the guide write the same lines in C#
as in Lua, and C# adds about 3.1 MB to the APK per ABI (Mono and 13 libraries). Two known limits: Android today
accepts opening a library from the internal folder, but it LOGS this use (a future version could forbid it: the
durable path is to put the `.so` files in the APK's `lib/<abi>/`); and for the iPhone, it will be full ahead-of-time
compilation ("full AOT"), not done yet.

### Mono for Android ships with the editor

You have nothing to install or set (decided on 03/12/2026). Mono for Android (.NET 10.0.15, MIT license) lives
in the editor's data folder: `Applications/UnkenyEditor/data/mono-android/10.0.15/`, one folder per ABI, with its
license (`LICENSE.TXT`), the list of its third-party components (`THIRD-PARTY-NOTICES.TXT`) and a notice (`NOTICE.md`)
that says where it comes from: Microsoft's official NuGet packages, their SHA-512, and the size and fingerprint of
every file. The Android export finds it on its own, with no environment variable. Search order:
`NK_MONO_ANDROID_DOSSIER` if you set it (it is then the ONLY place read), otherwise the editor's folder, otherwise
`%LOCALAPPDATA%\Nkentseu\mono-android\10.0.15`.

On every export, the editor reads each Mono file again and compares its size and fingerprint with those of the
shipped version. A damaged file, or one from another version, is refused and named in the Journal ("...
System.Runtime.dll n'est pas le Mono 10.0.15 livre avec l'editeur (empreinte ...) : refuse"). Without Mono for
Android, exporting a C# game stops and says so ("Mono pour Android non livre ..."), naming the folder it searched.
The MIT license ships with every game that carries Mono (`assets/mono/android/LICENSE.TXT`).

On the phone, the player copies a file into its internal folder only when its FINGERPRINT changed (before, it only
compared sizes: a new Mono of the same size would not have been copied). It keeps a small record next to each copy
(`<file>.fnv`): on later launches, nothing is read again.

Mono's binaries never go into git: the folder ignores them; only the notice and the licenses are tracked.

### C# in the browser: the first step

On 03/12/2026, a C# script wrote its line in a browser's console. The .NET 10.0.15 Mono for the browser (WebAssembly
libraries to link), without the rest of .NET for the web, is linked by the machine's Emscripten, the one that already
builds our web player; it starts as an interpreter only, reads its base library from the page's virtual file system,
then loads the script compiled ahead of time, as on Android. The script computed a value, caught a C# exception, then
wrote its line through an internal call, the way our natives do: "[C#] bonjour du navigateur : somme des carres 1..10
= 385 ; exception attrapee : exception voulue". Measured weight: 1.6 MB of WebAssembly for Mono and 4.8 MB of C#
libraries, before compression.

One technical detail decided the path. .NET ships Mono for the web in two C++ exception variants. The "WebAssembly
exceptions" variant was compiled by Emscripten 3.1.56: its compiler calls a library function
(`_Unwind_CallPersonality`) that recent Emscripten versions no longer provide, because their compiler makes that call
itself. The "JavaScript exceptions" variant does not need it: that is the one we link. So we need neither a second
Emscripten nor a stand-in piece. What remains: plugging this Mono into the real web player (Nkentseu's C# machine,
its natives, and the "web" export that puts Mono and the scripts into the page).

The other platforms (Linux, Web, macOS, iOS, HarmonyOS) do not run our C# yet. A game built for them therefore does
NOT carry Mono, even if it has C# scripts: it would be of no use there. The build says so in the Journal ("Mono non
livre : les scripts C# ne tournent pas encore sur cette plateforme (Linux) ; 1 script(s) C# ne seront pas joues, le
reste du jeu tourne sans eux"), without an error, and the game runs without those scripts: the player refuses them
with a message, without crashing. If the output folder held a `mono/` from a build for another platform, it is
removed. The day our C# runs elsewhere, one function changes (`NkPlateformeJeuCSharp`, in
`Applications/UnkenyEditor/src/Livraison/NkEditeurConstruire.cpp`).

## Randomness and sweeping in scripts

The functions of ABI minor 13 (see [scenes](@/manuel/engine/unkeny-scenes), "Randomness and sweeping") are also those of the
text scripts and of Blueprint. The generator is the host's: C++, Blueprint and the four languages draw from the SAME
sequence, and the same seed replays it.

| What you want | Lua, Python, C#, AngelScript | Blueprint (right click, then the word) |
| --- | --- | --- |
| a real in [0; 1[ | `Random()` | Random Float ("aléatoire", "hasard", "random") |
| an integer between two included bounds | `RandomRange(min, max)` | Random Integer In Range ("range") |
| replay the same sequence | `SetRandomSeed(seed)` | Set Random Seed ("graine", "seed") |
| move without going through a wall | `SweepBy(Vec2)` or `SweepBy(entity, Vec2)`: returns the entity hit (0: none) | Move By (Sweep), "balayage" input checked; "touché" and "arrêté" outputs ("balayage", "sweep") |

In Lua (the other languages are written the same way: `Unkeny.Random()` in Python and C#, `Unkeny::Random()` in
AngelScript):

```lua
local Hasard = Unkeny.Script("Hasard")
function Hasard:BeforeFirstFrame()
  Unkeny.SetRandomSeed(42)
  local die = Unkeny.RandomRange(1, 6)       -- always the same with seed 42
  local wall = Unkeny.SweepBy(Unkeny.Vec2(100, 0))
  if Unkeny.NameIs(wall, "Mur") then Unkeny.Print("stopped at the wall") end
end
```

What stays solid: `RandomRange` refuses a non-finite bound or one outside 32-bit integers with a message (an error
that `pcall` catches); swapped bounds are exchanged; `SetRandomSeed` refuses a negative seed (it returns false);
`SweepBy` on a destroyed entity hits nothing and breaks nothing. The old Move By node keeps its signature: Move By
(Sweep) is a NEW node, and Blueprints already written are still read. On a rigid body, `SetRotation` is refused (the
solver drives it): to say a wall was hit, write to the Journal or set a field. The bench that proves it:
`UnkenyPlayer --selftest`, (h1) to (h3), with its counter-tests `sc9_graine_ignoree` and `sc9_sweep_traverse`
(NK_WS_MUTATION).

### A generator of your own, replayable: Lcg32Next and Lcg32Below

`Random()` draws from the host's sequence, which everyone shares. When an object must keep ITS OWN sequence (the die
of a match, which must replay identically from its seed, in any language), you keep the generator's STATE yourself,
an integer from 0 to 4294967295, and the engine does the computation: it is `math::NkLcg32` from NKMath, the same as
the C++ one. One single definition of the generator, so the same match in C++, Lua, Python, C# and AngelScript.

| What you want | Lua, Python, C#, AngelScript | What it means in C++ |
| --- | --- | --- |
| the next state (also the 32-bit drawn value) | `Lcg32Next(state)` | `NkLcg32 g(state); g.NextUInt32()` |
| an integer in [0 ; bound[ drawn from the state | `Lcg32Below(state, bound)` | `NkLcg32 g(state); g.NextUInt32(bound)` |

`Lcg32Below` does not change the state: you move forward yourself with `Lcg32Next`. NKORA's die in Lua
(`Labo/NKORA_Unkeny/Contenu/Scripts/Lua/De.lua`):

```lua
local De = Unkeny.Script("De")
function De.Generateur(graine) return { etat = graine & 0xFFFFFFFF } end
function De.Lancer(g)
  local face = Unkeny.Lcg32Below(g.etat, 6)   -- 0 to 5, like NkLcg32::NextUInt32(6)
  g.etat = Unkeny.Lcg32Next(g.etat)
  return face + 1
end
```

What stays solid: a state that is not an integer from 0 to 4294967295 (a string, a negative, too large or fractional
number) and a zero bound are REFUSED, with a message (an error that `pcall` catches): truncation would have lost them
silently, and the C++ would return 0 for a zero bound. Neither function needs the host: they also work outside an
event. The benches that prove it: `UnkenyEditor --selftest`, (lcg1) (the NkLcg32 values and four refusals),
counter-test `nat_lcg32_decale` (NK_WS_MUTATION); and `Labo/NKORA_Unkeny/outils/lua/banc_equivalence.sh`, which plays
the same match in Lua and in C++ and compares both logs line by line.

## Scenes and cameras in scripts

Text scripts talk to scenes and cameras with the C++ names (see [scenes](@/manuel/engine/unkeny-scenes)). In Lua, Python and C#:
`Unkeny.LoadScene(...)`; in AngelScript: `Unkeny::LoadScene(...)`.

| What you want | The call | What it returns |
| --- | --- | --- |
| change scene after the frame | `LoadScene("Level2")` | true if the request is taken |
| change scene through a transition | `LoadScene("Level2", "cpp:Unkeny.FadeToBlack", 0.3)` | true, or false (refusal said in the Journal) |
| the scene script | `GetSceneScript()` | its entity (0: none) |
| draw on screen (in a transition or EveryDraw) | `DrawScreenRectangle(Vec2(0, 0), Vec2(1, 1), 0x000000FF, true)`, `DrawScreenLabel(Vec2(0.1, 0.1), "text")`, `DrawDepartureImage(min, max, colour)` | true if drawn |
| make a camera the main one | `SetMainCamera(cam)`, or `SetMainCamera(cam, 2, 0.5)` (0 cut, 1 fade, 2 slide) | true, or false (refusal named) |
| the main camera | `GetMainCamera()` | its entity (0: none) |
| the other gestures | `SwapCameras(a, b)`, `CameraFollow(cam, target, damping)`, `ShakeCamera(cam, amplitude, duration, frequency)`, `ZoomCamera(cam, zoom, Vec2 pivot)`, `SetCameraViewport(cam, min, max)`, `SetCameraRotation(cam, radians)`, `SetCameraTilt(cam, degrees)`, `SetCameraCanBeMain(cam, yes)`, `SetCameraActive(cam, yes)` | true, or false |
| go from screen to world, and back | `ScreenToWorld(Vec2(x, y))`, `WorldToScreen(Vec2(x, y))` (a camera as second argument, otherwise the main one) | a Vec2, or nil (refusal) |

A TRANSITION can be written in a text script: a class that has `WhileTransitionRuns(progress, phase, phaseProgress,
duration)` and draws there, named as the transition by its file:

```lua
local MyVeil = Unkeny.Script("MyVeil")
function MyVeil:WhileTransitionRuns(progress, phase, phaseProgress, duration)
  Unkeny.DrawScreenRectangle(Unkeny.Vec2(0, 0), Unkeny.Vec2(1, 1), 0x000000FF, true)
end
-- elsewhere: Unkeny.LoadScene("Level2", "Contenu/Scripts/MyVeil.lua", 0.3)
```

The `WhenMainCameraChanges(oldCamera, newCamera)` event leaves at the end of the frame where the main camera changed
(the old one may be null or dead). In Blueprint, the "When Main Camera Changes" node has two outputs: "autre2" (the
old one) and "autre" (the new one). A main camera changed INSIDE the BeforeFirstFrame of the first frame is not a
change: it is the starting main camera, and the event does not leave.

In the editor, in Play, the text scripts of the Content (`.lua`, `.py`, `.cs`, `.as`) are loaded like Blueprints: a
scene that names one plays it at once, a modified file is reloaded hot (the Journal says "[Script] … relu"), and a
loading error goes to the editor's Journal. A component's vector fields are also read and written in text:
`GetFieldVec2(entity, "NkVitesse2D", "lineaire")`, `SetFieldVec2(..., Vec2(3, 4))`.

What stays solid: a scene name or a transition that is not text, a non-finite duration or camera value, a colour
outside 0 to 0xFFFFFFFF, an argument of the wrong kind: refused with a message (an error that `pcall` catches in
Lua), never a crash. A null or dead camera, or one that is not a camera: false, and the refusal is named in the
Journal. The benches: `UnkenyEditor --banc-scenes`, (s30) to (s30d) for scenes, (s31) and (s31b) for cameras, in the
four languages.

## The game interface in scripts

A UI element (a button, a text, a slider, a text field...) is an Unkeny entity, placed under a screen. Its properties
are read and written through the fields of the `NkUiElement` component (GetField / SetField: text, value, color,
visible, anchors, size). To create some, and to know what the player does with them:

| What you want | Lua, Python, C#, AngelScript | Blueprint |
| --- | --- | --- |
| create a screen | `UiCreateScreen(name)` | UI Create Screen |
| create an element under a screen or an element | `UiCreate(parent, kind, name)` (kind: 0 panel, 1 text, 2 image, 3 button, 4 toggle, 5 slider, 6 bar, 7 text field, 8 list) | UI Create |
| a click | `WhenUiClicked(element)` | When Ui Clicked |
| a value changes (toggle, slider) | `WhenUiValueChanged(element, value)` | When Ui Value Changed |
| the pointer enters (1) or leaves (0) | `WhenUiHovered(element, entering)` | When Ui Hovered |
| the focus is gained (1) or lost (0) | `WhenUiFocusChanged(element, gained)` | When Ui Focus Changed |
| a text field is submitted | `WhenUiTextSubmitted(element, text)` | When Ui Text Submitted |

An event reaches the element, THEN each of its ancestors up to the screen: one script on the screen serves all its
buttons, and `element` tells which one was touched. It arrives at the end of the frame, never during the call that
caused it. An element destroyed before delivery receives nothing. `UiCreate` refuses a null or dead parent, one that
is not part of the interface, and an unknown kind: it returns 0 and the Journal says why.

```lua
local Menu = Unkeny.Script("Menu")
function Menu:BeforeFirstFrame()
  Unkeny.UiCreate(Unkeny.Self(), 3, "Play")
end
function Menu:WhenUiClicked(element)
  if Unkeny.NameIs(element, "Play") then Unkeny.LoadScene("Level1") end
end
```

What stays solid (the `ui3` bench proves it in the five languages):

- a script may DESTROY the element during its click (`Destroy(element)`): another event of that element, already queued
  for the same frame, still reaches the screen, with a DEAD element (`IsAlive` and `NameIs` return false);
- a screen may be closed twice (the `NkUiEcran.ouvert` field written false twice) then destroyed (`Destroy(Self())`:
  yes, then no the second time); a click still queued for it no longer arrives, and its children outlive it (they
  become roots);
- a false identifier (a number never given, the element of another generation, a game entity without interface) is
  refused by `UiCreate`, and a forged event on an entity that is not part of the interface is delivered to nobody;
- an element whose ancestor is destroyed no longer bubbles up to the screen;
- an avalanche (100,000 clicks in one frame): at most 65,536 wait, the loss is told in ONE line of the Journal, with the
  count;
- a hot reload between the click and the delivery: the new version of the script receives the click.

## Messages, prefabs and dispatchers in text scripts

As in C++ and Blueprint: `Send(target, name, value)` sends a message to an entity (its `WhenMessageReceived`),
`SendToAll(name, value)` to every scripted entity, `Spawn(prefab, Vec2(x, y))` spawns a prefab (a null entity if the
prefab is unknown), `BindEvent(source, dispatcher, event)` subscribes this script to another entity's dispatcher (a
Blueprint that calls it then delivers `event`), `UnbindEvent(source, dispatcher)` unsubscribes it. A null or dead
source is refused (false).

**Send to a target that cannot be found is refused** (since 02/12/2026, ABI minor 16; before, it went to everyone).
`Send` to a null target (a `FindByName` that found nothing) returns false, nothing is sent, and the Journal says so,
naming the script, and the line in Lua and AngelScript:
`[script] Contenu/Scripts/Porte.lua, ligne 3 : Send(« Ouvre ») vers une cible introuvable (entite 0) : refuse, rien
n'est envoye ; pour envoyer a toutes les entites : SendToAll`. This holds in C++, in the four text languages and in
Blueprint (the Send node). To send to everyone, write `SendToAll`: it is explicit. A C++ module compiled before minor
16 keeps the old meaning (its `SendToAll` of the time went through target 0): rebuild it for the new one.

**Timers can be read** (minor 16): `IsTimerActive(name)` (true while it runs: set, not fired, not cleared, not
paused), `GetTimerRemaining(name)` (the seconds left; -1 if it does not exist), `PauseTimer(name)` (its time stops)
and `PauseTimer(name, false)` (it runs again). In Blueprint: Is Timer Active By Name, Get Timer Remaining By Name,
Pause Timer By Name.

**Play or Simulate** (minor 16): `IsPlaying()` is true in Play, `IsSimulating()` in Simulate (the world runs, no pawn
is possessed); in C++, `GetGameMode()` returns 0 while editing, 1 in Play, 2 in Simulate. The exported game is always
in Play. In Blueprint: Is Playing, Is Simulating. To try it, in Lua:
`if Unkeny.IsSimulating() then Unkeny.Print("I am simulating") end`.

**Calling a dispatcher from a script** (minor 17): `CallEvent(dispatcher, value)` does what a Blueprint's
`Call <dispatcher>` node does. Every script bound with `BindEvent(source, dispatcher, event)` receives ITS `event` at
the end of the frame, with the value (a real) and the caller as source; a text script receives it in
`WhenMessageReceived(name, source, value)`. The dispatcher is your entity's own; for another one's:
`CallEvent(dispatcher, value, owner)` (in C++: `CallEventOn(owner, dispatcher, value)`). The owner also receives the
dispatcher's name, like a Blueprint call. False: empty name, dead owner, or more than 256 calls waiting. To try it,
two entities: "Porte" carries `function Porte:BeforeFirstFrame() Unkeny.CallEvent("Ouverte", 1) end`, and "Lampe"
`function Lampe:WhenCreated() Unkeny.BindEvent(Unkeny.FindByName("Porte"), "Ouverte", "Allumer") end` then
`function Lampe:WhenMessageReceived(name, source, value) Unkeny.Print(name) end`: the Journal says `Allumer`.

## The screen orientation during the game

The project's Orientation setting (landscape, portrait, sensor, free) picks the starting orientation. Since
02/12/2026 (ABI minor 17), a script can CHANGE it during the game: a menu in portrait, then a match in landscape, or
handing control back to the sensor. Three words, the same in all six ways:

- `SetOrientation(o)` requests orientation `o`: 0 landscape, 1 portrait, 2 sensor (all four directions, the sensor
  decides), 3 free (the system decides, and the phone's rotation lock is respected). In text, `o` can also be a name:
  `"Landscape"`, `"Portrait"`, `"Sensor"`, `"Free"` (or `"paysage"`, `"portrait"`, `"capteur"`, `"libre"`, case
  ignored). In C++: `SetOrientation(Orientation::Portrait)`. True: the request is taken; the phone turns when it can;
  a computer keeps it without turning anything. False: a value outside 0..3, and the Journal says so, naming the
  script (and the line in Lua and AngelScript):
  `[script] Contenu/Scripts/Menu.lua, ligne 6 : SetOrientation(9) refuse : 0 paysage, 1 portrait, 2 capteur, 3 libre`.
  Requesting the same orientation again does nothing: a thousand calls in one frame turn the screen only once.
- `GetOrientation()` says what you SEE: 0 landscape (width wins) or 1 portrait (height wins), never 2 or 3, which are
  requests. On a computer, the 1280 x 720 window is landscape. Before the window has told its shape, the request
  counts: after `SetOrientation(1)`, `GetOrientation()` returns 1.
- `WhenOrientationChanges(degrees)` arrives when the screen turns: 0, 90, 180 or 270 degrees. Inside it,
  `GetOrientation()` already sees the new shape.

In Blueprint: the Set Orientation node (an "orientation" input, 0 to 3; a "fait" output) and Get Orientation (in
Game, Screen), and the When Orientation Changes event (its "degrees" pin). To try it, in Lua:

```lua
local Menu = Unkeny.Script("Menu")
function Menu:BeforeFirstFrame()
  Unkeny.SetOrientation("Portrait")
end
function Menu:WhenOrientationChanges(degrees)
  if Unkeny.GetOrientation() == 1 then Unkeny.Print("menu in portrait") end
end
```

The same in Python (`Unkeny.SetOrientation("Portrait")`, `def WhenOrientationChanges(self, degrees):`), in C#
(`public void WhenOrientationChanges(long degrees)`), in AngelScript (`void WhenOrientationChanges(int64 degrees)`) and
in C++ (`void WhenOrientationChanges(int degrees) override`). The player connects its window to the script host
through a door (`NkPorteOrientationBp`, in `Unkeny/Script/NkUnkenyScripts.h`); on Android, the request becomes
`setRequestedOrientation`. Laying out the interface per orientation (one layout in portrait, another in landscape) has
its own chapter.

## Antialiasing during the game

Antialiasing softens the slanted edges of shapes, rotated images and lines. A pixel art game turns it off; a menu can
turn it back on. It changes during the game, from a script or a Blueprint (ABI 18):

- `SetAntialiasing(n)` requests antialiasing `n`: 0 turns it off (stair-step edges, like pixel art), 2, 4 or 8 set the
  samples, -1 restores the project's setting. True: the request is taken; asking again for the same does nothing.
  Any other value is refused, and the Log names the script (and its line in Lua and AngelScript):
  `[script] Contenu/Scripts/Menu.lua, ligne 6 : SetAntialiasing(3) refuse : 0 coupe, 2, 4 ou 8 echantillons, -1 celui du projet`.
- `GetAntialiasing()` returns the antialiasing in effect: 0 off, otherwise 2, 4 or 8; -1 when nothing says it (in the
  editor, it is the last request).

In the exported game, the request acts at once under DirectX 11 and desktop OpenGL; elsewhere, line edges follow at
once and the samples at the next start (the log says so). Text keeps its smoothing; to turn it off too (stair-step
letters), start the player with `--texte-coupe`. In Blueprint: the Set Antialiasing node (an input « echantillons »; an output « fait ») and Get Antialiasing (in
Game, Screen). In Lua:

```lua
local Level = Unkeny.Script("Level")
function Level:BeforeFirstFrame()
  Unkeny.SetAntialiasing(0) -- pixel art: no antialiasing
  if Unkeny.GetAntialiasing() == 0 then Unkeny.Print("stair-step edges") end
end
```

The same in Python (`Unkeny.SetAntialiasing(0)`), in C# (`bool done = Unkeny.SetAntialiasing(0);`), in AngelScript
(`Unkeny::SetAntialiasing(0)`) and in C++ (`SetAntialiasing(0)` inside the script). The player connects its window to
the script host through a door (`NkPorteLissageBp`, in `Unkeny/Script/NkUnkenyScripts.h`), which calls
`NkCanvasApp::ChangerLissage`.

### The project's antialiasing

A game's starting antialiasing is set for the whole project: Window menu, « Réglages du projet : rendu » (project
settings: rendering). Antialiasing: Défaut (the window's own, -1), Coupé (0, pixel art), x2, x4 or x8; cut text: Non or
Oui (stair-step letters). The choice is kept in the project file (`.nkprojet`, keys `jeu.lissage` and
`jeu.texte_coupe`):

```text
jeu.lissage=0
jeu.texte_coupe=1
```

Build reads it when it builds and writes it into the game's workspace (`"lissage": 0,` and `"texte_coupe": 1,`), where
the player takes it when it is created: the exported game is born with this antialiasing (its log says so:
`[nkcanvasapp] lissage 0 : MSAA x1 ...`). On the command line, `--lissage-jeu=0` (or 2, 4, 8, -1) and
`--texte-coupe-jeu` (or `--texte-coupe-jeu=0`) win over the project. Play and Simulate, in the editor, also start from
the project's antialiasing: `GetAntialiasing()` returns it from the first frame.

### A camera's antialiasing

Each camera has a « Lissage » (antialiasing) field in the Details: Projet (-1, the project's), Coupé (0), x2, x4 or x8.
The MAIN camera decides: when the main camera changes, or its field changes, the game requests its antialiasing. A main
camera set to « Projet » leaves the project's antialiasing (and a `SetAntialiasing` in `BeforeFirstFrame` is not
undone). Between two camera changes, a script keeps control: it can change the antialiasing again, and the camera only
takes it back at its next change. The field is saved with the scene; an older scene (without this field) reads back as
« Projet ».

### An OpenGL limit

Under OpenGL, antialiasing turns off and comes back during the game as long as the window was BORN with samples (the
default, or x2, x4, x8 in the project). An OpenGL window born without antialiasing (`jeu.lissage=0`) has no samples to
turn back on: a request for 2, 4 or 8 during the game softens line edges at once, but the log says the samples will only
come at the next start (`le MSAA de ce dorsal ne change qu'au prochain demarrage ; la frange suit`). For a game that
turns antialiasing off and then back on, leave the project at Défaut and turn it off from a script or from the camera.
Under OpenGL ES (phones), the samples only change at the next start, whatever the starting antialiasing.

## Inheriting a script, from one file to another

A script can INHERIT from another script, written in another file: it receives its methods and functions, replaces
some of them, and can call the parent's (the Blueprint "Call Parent Event"). Each language does it its own way:

| Language | The link to the parent | Calling the parent's method |
| --- | --- | --- |
| Lua | `local Base = Unkeny.Class("LevelBase")` then `setmetatable(Level, {__index = Base})` | `Base.BeforeFirstFrame(self)` |
| Python | `class Level(LevelBase):` | `super().BeforeFirstFrame()` |
| C# | `public class Level : LevelBase` (the base: `public virtual`, the heir: `public override`) | `base.BeforeFirstFrame();` |
| AngelScript | `class Level : LevelBase` (the heir: `override`) | `LevelBase::BeforeFirstFrame();` |
| C++ | `class Level : public LevelBase` | `LevelBase::BeforeFirstFrame();` |
| Blueprint | Class Settings > Parent Class | Call Parent Event |

The base lives in the file that bears its name, next to the heir and in the same language
(`Contenu/Scripts/LevelBase.py` for `Contenu/Scripts/Level.py`). The order of the files does not matter: in Lua,
`Unkeny.Class` reads the class at each access; in Python, C# and AngelScript, Unkeny loads the base first (the editor
reads it from the project), otherwise the heir waits for its base and loads with it. Reloading the base reloads its
heirs: the change shows at once. A three-level chain (a base, a son, a grandson) works in the four languages; a loop
(A inherits from B which inherits from A) is refused, and the Journal says so.

**The exported game takes the whole chain with it.** When you build the game (for Windows as for Android), the scene
only has to name the heir: the build follows its parents up to the oldest ancestor (the declared class in Python, C#
and AngelScript; each `Unkeny.Class("X")` in Lua, outside comments) and takes every file. The game loads them in the
right order, whatever the order of its list. If a parent is not in the project, the build Journal says so, naming the
script, the class and the file it looked for:
`script « Contenu/Scripts/Level.py » : sa classe parente « LevelBase » n'est pas dans le projet (fichier
Contenu/Scripts/LevelBase.py cherché)`. To try it: a script `Grandson` inheriting from `Son`, inheriting from `Base`,
on an entity; build the game, then run `UnkenyPlayer --essai-scripts --jeu=<the game's assets folder>`: the three
levels speak.

```lua
-- Contenu/Scripts/LevelBase.lua
local LevelBase = Unkeny.Script("LevelBase")
function LevelBase:BeforeFirstFrame()
  self:Announce("the level starts")
end
function LevelBase:Announce(text)
  Unkeny.Print(text)
end
```

```lua
-- Contenu/Scripts/Level.lua
local LevelBase = Unkeny.Class("LevelBase")
local Level = Unkeny.Script("Level")
setmetatable(Level, {__index = LevelBase})
function Level:BeforeFirstFrame()
  LevelBase.BeforeFirstFrame(self) -- the parent's method
  self:Announce("level 1 starts") -- an inherited method
end
```

```python
# Contenu/Scripts/Level.py (the base: class LevelBase(Unkeny.Script), in LevelBase.py)
import Unkeny
class Level(LevelBase):
    def BeforeFirstFrame(self):
        super().BeforeFirstFrame()
        self.Announce("level 1 starts")
```

## The window and the new inputs

`WhenMouseDoubleClicked`, `WhenTouchCancelled` (followed by `WhenTouchEnds`), `WhenGamepadConnected`,
`WhenGamepadDisconnected`, `WhenGesture` (pincer, tourner, glisser, balayer, taper, appui_long: pinch, rotate, pan,
swipe, tap, long press), `WhenTextComposed` (input methods), `WhenDropped` (a file, a text or an image dropped on the
window, one event per file), `WhenWindowFocused`, `WhenWindowUnfocused`, `WhenPaused`, `WhenResumed`, `WhenQuitting`,
`WhenWindowResized`, `WhenDPIChanges`, `WhenOrientationChanges`, `WhenSafeAreaChanges`.

## The pointer over an object

`WhenPointerEnters`, `WhilePointerOver`, `WhenPointerLeaves`, `WhilePointerDrags` and `WhenClicked` go to the ONLY
entity under the pointer, found by its collision shape (circle, box, capsule, polygon). When shapes overlap, the one
whose sprite is drawn in front wins. A click is pressing AND releasing on the same entity; dragging goes on even when
the pointer has left the object, like Unity's `OnMouseDrag`. The first finger clicks like the mouse.

## Reading and writing a component field

A script can read and write a field of any described component of the scene, by NAME: the component (`NkVitesse2D`,
or `Vitesse2D` without the prefix) and the field (`angulaire`). Five kinds: float, integer, boolean, string, 2D vector.

| Language | Read | Write |
| --- | --- | --- |
| C++ (`Unkeny::Script`) | `GetFieldFloat(entity, "NkVitesse2D", "angulaire", value)` returns true or false | `SetFieldFloat(entity, "NkVitesse2D", "angulaire", 2.5f)` |
| Lua | `Unkeny.GetFieldFloat(e, "NkVitesse2D", "angulaire")` returns the value, or `nil` | `Unkeny.SetFieldVec2(e, "NkVitesse2D", "lineaire", Unkeny.Vec2(3, 4))` returns true or false |
| Python | the same names; `None` when reading is refused | the same; `True` or `False` |
| AngelScript | `Unkeny::GetFieldFloat(e, "NkVitesse2D", "angulaire")` returns an `Unkeny::Valeur` (empty when reading is refused) | the same; the value reads as a `bool` |
| Blueprint | `Get Component Field (Float)`: outputs value and found | `Set Component Field (Float)`: output written |

The other kinds follow the same pattern: `Int` (Integer), `Bool` (Boolean), `Text` (String), `Vec2` (Vector 2D). In
Lua, a vector is written with `Unkeny.Vec2(x, y)` or with two numbers.

A field that cannot be read returns `nil` in Lua and "found" false in Blueprint; a refused write returns false. This
happens for a dead entity (even one destroyed earlier in the same frame), an unknown component or field, a field of
another kind (a vector read as a float), an integer outside the field's range (300 in a byte) or a value that is not a
finite number. No refusal stops the script; the host names each one in the Journal. Writing never creates the
component.

## When they arrive

Game events use the message queue (the one of `Send`): they arrive at the end of the fixed step or the frame, never
during the call that causes them. A timer fires at most once per frame. Visibility is decided after `EveryDraw`.
Inputs arrive with the other raw inputs, after actions and before `EveryFrame`.

## What stays solid

- Two entities hitting each other back forever never call into each other: the queue is cut after 64 waves and the
  Log says so.
- A destroyed entity loses its timers; its controller receives `WhenUnpossessing`.
- Hitting a dead entity returns false, without error; an amount or delay that is not a finite number is refused and
  named in the Log.
- Timers and possession belong to the entity: they survive a hot reload of the class, and a scene change clears them.
- A thousand damages in the same frame all arrive, in order.

The bench that proves it: `Engine/Unkeny/src/Unkeny/Banc/NkUnkenyBancJeuScripts.cpp`, run by `UnkenyEditor --selftest`.
