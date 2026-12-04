# Unkeny: changing scenes during play

How an Unkeny script (C++ or Blueprint) loads another scene during play, how the scene name is resolved, what happens when two scripts ask in the same frame, and how the built game carries all your scenes.


## What it is for

A game has several scenes: a menu, levels, an ending. A script asks for the next scene, and Unkeny loads it after the
current frame, never while scripts are being called. It is Unreal's "Open Level" and Unity's "LoadScene". The same rule
holds in the editor (in Play) and in the built game (UnkenyPlayer, the APK).

## Asking for it

- In Blueprint: the **Charger la scène (Open Level)** node, Game category, with its "scène" input.
- In C++: `LoadScene("Niveau2")` in a class derived from `Unkeny::Script`. It returns `false` for an empty name, during
  EveryDrawInEditor, or with a host that is too old.

The request is read after the frame. The scripts of the scene being left receive their end (WhenDeactivated, then
WhenRemoved) while it is still there; those of the new scene wake up on the next frame.

## How the name is resolved

You give a name or a Content path; the `.nkscene` extension is optional.

| You write | Unkeny looks for |
|---|---|
| `Niveau2` | `Contenu/Scenes/Niveau2.nkscene`, then `Contenu/Niveau2.nkscene`, then the only scene of the Content named `Niveau2.nkscene`, at any depth |
| `Monde1/Niveau3` | `Contenu/Scenes/Monde1/Niveau3.nkscene`, then `Contenu/Monde1/Niveau3.nkscene` |
| `Contenu/Scenes/Monde1/Niveau3` | that very path |

A refused request never crashes the game: the Log says why, and the game goes on with its scene.

- Two scenes with the same name in two folders: "ambiguous", both are named; then give the Content path.
- An absolute path (`C:/...`, `/...`) or a `..`: refused, the built game only knows its Content.
- Case matters: `niveau2` does not find `Niveau2`, as on Android.

## Two requests in the same frame

The last request wins, as in Unreal and Unity. The replaced request is named in the Log. The order between two
entities is not a contract: if two scripts may ask in the same frame, that is a flaw in your game, and the Log shows it.

## Stop, in the editor

Stop gives back the scene you were editing, even if the game changed scenes in between: the snapshot taken at Play
stays, like Unreal's PIE.

## The built game

Building the game bakes the open scene (as it is in memory) and ALL the other scenes of the Content (as saved), with
their textures and their Blueprints. The game summary (`jeu.json`) names them in its `scenes` table. A game baked before
that table only has its starting scene: a request there is refused, and said.

A limit to know: a texture of another scene is baked only if the editor has it in memory; otherwise the build report
names it.

## Transitions

A transition dresses up the move from one scene to another: a fade to black, a wipe. It is a script class like any
other, in C++ or in Blueprint, and you can write your own. You ask for it this way:

- in Blueprint: the **Charger la scène avec une transition (Open Level)** node, inputs "scène", "transition" (the
  class reference) and "durée" in seconds;
- in C++: `LoadScene("Level2", "cpp:Unkeny.FadeToBlack", 0.5f)`.

An empty transition or a zero duration gives a cut, like `LoadScene("Level2")`. The request is refused, and said in
the Log, if the transition is unknown, if another transition is running, or during EveryDrawInEditor.

Unkeny ships five: `cpp:Unkeny.Cut`, `cpp:Unkeny.FadeToBlack`, `cpp:Unkeny.CrossFade`, `cpp:Unkeny.Wipe` and
`cpp:Unkeny.Slide`. They are written with the public script API only (their source includes nothing but
`NkUnkenyScriptABI.h`): yours can do everything they do.

### What a transition receives

Unkeny spawns a "Transition" entity carrying your class. It receives, in order:

1. **WhenTransitionStarts** (When Transition Starts): the scene left, the scene requested, the duration, and whether
   both scenes are kept. The exit phase starts.
2. **WhileTransitionRuns** (While Transition Runs), every frame, after EveryDraw: progress from 0 to 1, the phase
   (0 exit, 1 enter) and the progress within the phase. This is where it draws.
3. **WhenSceneLoaded** (When Scene Loaded): the arrival scene is loaded, halfway through. While loading, progress stays
   at 0.5: the screen stays covered.
4. **WhenTransitionEnds** (When Transition Ends): done, the entity goes away right after.

A transition is **stateless**: its entity dies with the scene left and is born again in the new one; everything it
needs comes in the event. An exposed boolean variable `keepsBothScenes` set to true (the cross-fade) loads the scene
right at the start: the transition then lives only in the arrival scene, over the whole duration.

### Drawing on the screen

Coordinates are fractions of the view (0 to 1; 0, 0 at the top left), colors are 0xRRGGBBAA: `DrawScreenRectangle`,
`DrawScreenLabel` and `DrawDepartureImage` in C++; **Draw Screen Rectangle**, **Draw Screen Label** and **Draw
Departure Image** in Blueprint. These shapes go over everything.

A fade to black written by hand:

```cpp fragment
#include "Unkeny/Script/NkUnkenyScriptABI.h"

class MyFade : public Unkeny::Script {
	public:
		void WhileTransitionRuns(float, int phase, float phaseProgress, float) override {
			const float veil = phase == 0 ? phaseProgress : 1.f - phaseProgress;
			const uint32_t alpha = static_cast<uint32_t>(veil * 255.f + 0.5f);
			DrawScreenRectangle(Unkeny::Vec2(0.f, 0.f), Unkeny::Vec2(1.f, 1.f), alpha, true);
		}
};
```

Then `LoadScene("Level2", "cpp:MyFade", 0.6f)`. In Blueprint, the same: **While Transition Runs** wired to **Draw
Screen Rectangle**, and the file reference (`Contenu/Scripts/MyFade.nkbp`) in the "transition" input.

### What stays solid

- Another scene request during a transition is refused, and said.
- Stop during a transition gives back the edited scene, without transition.
- If a script destroys the transition entity, the scene still changes (a cut), and the Log says so.
- A scene not found: the transition ends without changing scene, and the Log says why.
- The transition class can be hot-reloaded while it plays.

The cross-fade shows the REAL image of the scene left: just before the load, the editor and the player keep the game
area of the last presented image in a texture, and `DrawDepartureImage` draws it, its alpha going down; the new scene
plays underneath. A graphics backend that cannot read its image back (the read-back is made for DX11) falls back on
a black veil of the same alpha, and the Log says so once: the cross-fade then becomes a fade from black. Proven in
the editor by `--banc-scenes` (s27), and in the real `UnkenyPlayer` (DX11): the old image, frozen, fades over the new
scene in one second.

## The scene script

Each scene can have ONE script of its own: Unreal's Level Blueprint, the GameMode. It holds what belongs to the scene
rather than to an object: the score, the clock, the winning rule, the next scene.

- In the editor: the **World** tab of the Details, field **Scene script**. Put a class reference there (`cpp:MyLevel`,
  or `Contenu/Scripts/MyLevel.nkbp`). The editor creates the "ScriptDeScene" entity that carries it; an empty field
  removes the script. The gesture can be undone (Ctrl+Z) like the others.
- The scene script is a script like the others: it receives BeforeFirstFrame, EveryFrame, messages and timers, and it
  is saved with the scene.

### Finding it from any script

- In C++: `SceneScript()` returns its entity, `SceneScriptAs<MyLevel>()` returns the object itself, or `nullptr` when
  there is none or when it is not a `MyLevel`. You then call its methods directly:

```cpp fragment
#include "Unkeny/Script/NkUnkenyScriptABI.h"

class MyLevel : public Unkeny::Script {
	public:
		int score = 0;
		void AddPoints(int points) { score += points; }
};

class Coin : public Unkeny::Script {
	public:
		void WhenContactStarts(Entity) override {
			if (MyLevel *level = SceneScriptAs<MyLevel>()) {
				level->AddPoints(10);
			}
		}
};
```

- In Blueprint: the **Get Scene Script** node (Game category) returns the entity of the scene script. Wire it into the
  "target" input of a **Send Message**: the scene script receives it in its message event.

What stays solid: without a scene script, `SceneScript()` returns a null entity and `SceneScriptAs` returns `nullptr`,
never a crash; if a script destroys the scene script's entity, later calls return null; if two entities carry the mark
(a scene merged by hand), the oldest wins and the Log says so; the class can be hot-reloaded during play.

## Blueprint inheritance

A Blueprint can have a **parent**: another Blueprint, or a C++ class. It receives its variables, functions and events,
and can redefine them.

- In the editor: select the class (Class Settings), field **Parent class**. Put the parent's reference there
  (`Contenu/Scripts/BaseLevel.nkbp` or `cpp:BaseLevel`); empty, the parent is the base 2D Script.
- **Inherited variables and functions** show in the graph menu; a parent's "Set a" node keeps its meaning in the child.
- **Redefining a function**: create in the child a function with the same name and signature. Calls, even the
  parent's, go to the child's version (a virtual function). The parent's version stays callable as `<Parent>.<Function>`.
- **Redefining an event**: place the same event in the child (BeginPlay, Tick...). The parent's no longer runs, unless
  the child calls it with the **Call Parent Event** node, placed in the chain of the redefined event, like Unreal's
  "Parent: BeginPlay".
- **A C++ parent**: the events the Blueprint does not have go to the parent's C++ object; those it has redefine them.
  `SceneScriptAs<BaseLevel>()` returns the parent's C++ object.

Errors are named at compile time, never a crash: an inheritance loop, a parent not found, a redefinition with another
signature. A Blueprint from before inheritance (no parent) opens and saves as before.

A limit to know: with a C++ parent, **Call Parent Event** does not call the C++ parent's event yet; the compiler says so.

## The example: two scenes, two transitions, an inherited level

`UnkenyEditor --exemple-scenes=MyFolder` writes a complete project and opens the Foret scene:

- `NiveauDeBase.nkbp`, the base scene script: at start, a line in the Log and the "Partir" timer (1 s); when it fires,
  its `Partir` function, empty;
- `NiveauForet.nkbp` inherits from it: its start calls the base's (**Call Parent Event**) then says its own; its
  `Partir` function loads `Desert` through the C++ transition `cpp:Rideau`;
- `NiveauDesert.nkbp` inherits from it too and goes back to `Foret` through the Blueprint transition `VoileBleu.nkbp`;
- `Rideau.cpp`, the hand-written transition: two curtains close during the exit, the scene changes behind them, then
  they open during the entry.

```cpp fragment
class Rideau : public Unkeny::Script {
    public:
        void WhileTransitionRuns(float, int phase, float phaseProgress, float) override {
            const float closed = (phase == 0 ? phaseProgress : 1.f - phaseProgress) * 0.5f;
            DrawScreenRectangle(Unkeny::Vec2{0.f, 0.f}, Unkeny::Vec2{closed, 1.f}, 0x7A1F2BFFu, true);
            DrawScreenRectangle(Unkeny::Vec2{1.f - closed, 0.f}, Unkeny::Vec2{1.f, 1.f}, 0x7A1F2BFFu, true);
        }
};
```

The scene name rule (a short name, a Content path, an ambiguous name, an unknown scene) is written once, in
`NkResoudreScene` (`Unkeny/Livraison/NkUnkenyScenesJeu.h`).

## Randomness and sweeping (ABI minor 13)

- **The host's randomness**: `Random()` (a real in [0; 1[), `RandomRange(min, max)` (bounds included, unbiased),
  `SetRandomSeed(seed)`. Each game has its own generator; the same seed replays the same sequence (the compiled
  example `Engine/Unkeny/exemples/hasard_rejouable.cpp`, in Unkeny's repository, checked by its own test bench).
- **Move By with sweeping**: `SweepBy(delta, &result)` moves the entity by sweeping its collider's shape and stops it
  at the first body hit, even at very high speed: a wall is no longer crossed. The result gives the movement done, the
  entity hit and the normal. Zones (triggers) do not stop it; neither does a body already overlapped at the start, so
  that one can get out of a wall.
