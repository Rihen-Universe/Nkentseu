---
titre: "Unkeny: the dash, the ghost and the trail"
resume: Three 2D abilities ready to put on a character. The Dash (a short burst, its charges and cooldown, straight in the air), the Ghost (go through the walls of the chosen layers, without being thrown out of the wall when it ends) and the Trail (a ribbon that follows the entity and fades). In Blueprint as in C++.
ordre: 42
cles: unkeny dash burst charge cooldown ghost go through wall layer collision trail ribbon effect ability platformer corgi
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Three abilities, three components

A 2D platformer needs abilities that come back from one game to the next. Unkeny gives three, each a component you add to your character (**Add a component**, then type `dash`, `fantôme` or `traînée`):

- **Dash 2D**: a short, fast burst in one direction;
- **Ghost 2D** (Fantôme): while it is active, your character goes through the walls of the layers you chose;
- **Trail 2D** (Traînée): a ribbon that follows your character and fades behind it. It is a visual effect: physics does not see it.

All three go through "Play" and "Stop", the scene file and the built game. Scripts read and write their fields by name (for instance `NkDash2D` and `declencher`).

The list of these abilities was read in the free extensions of a well known platformer engine (MIT license, C# for Unity). Nothing is copied from them: the shape is Unkeny's.

## The dash

Set **Trigger** (`declencher`) to true: the dash starts at the next physics step, then the box falls back on its own.

- **Speed** (14 units per second) and **Duration** (0.15 s): the distance covered is speed × duration, here 2.1 units;
- **Direction**: where to go, for instance the axis the player holds. Leave (0; 0) to go where the character faces: left if its **Mirror 2D** is flipped, right otherwise;
- **Charges** (1 to 8): the dashes allowed in a row. Each charge comes back after **Cooldown** seconds (0.6 s);
- **No gravity**: checked, a dash in the air goes straight, without falling;
- **End momentum**: the part of the speed kept when the dash ends (0: a clean stop).

During the dash, the **Dashing** box (`enDash`) is true. A second **Trigger** during a dash, or with no charge left, is refused and counted in **Refusals**: an avalanche of presses never makes more than one dash at a time.

How it moves: at each physics step, the dash sets the **velocity** of the rigid body. So the solver moves it, and stops it against a wall, like a walk. It does not teleport. Gravity is compensated ahead of time (the solver adds it, then moves the body), so the drop during an air dash stays under a millimeter. Without a rigid body, the dash uses the entity's plain velocity, without collision.

## The ghost

The ghost lets your character go through some walls, not all of them. You choose which ones by their **collision layer**:

1. put the walls one can go through on another layer, for instance layer 2 (the wall's collider, **Layer** = 2);
2. on the ghost, **Layers** = 2 (one bit per layer: 2 for the second, 6 for the second and the third);
3. check **Active**: it goes through these walls, and only them. The others still stop it.

Other settings:

- **Duration**: the ghost turns itself off after this time (0: it stays active until it is turned off);
- **During the dash**: it is active during the dash of the same entity, and only then. A dash through a wall, then the character is solid again;
- **Opacity**: how the character is drawn while it goes through (0.5: half transparent).

**The safe exit.** Turned off in the middle of a wall, your character would be thrown out of the wall at once by the solver, often very far. So the ghost waits until it is out: it stays a ghost (the **Stuck** box, `coince`, is true) as long as its box still overlaps a wall it goes through, then becomes solid again.

Your character's collider is never modified: it is the mask given to the solver that loses the chosen layers. The scene you save stays right, even if you stop it in the middle of a crossing.

## The trail

- **Points** (2 to 32) and **Life** (0.3 s): how many points the ribbon keeps, and how long each stays before it fades;
- **Start width** and **End width**: wide at the character's feet, thin at the end of the tail;
- **Color**: the opacity decreases down to the end of the tail;
- **Offset**: where the ribbon hangs, from the entity's origin;
- **During the dash**: the ribbon only takes points during a dash (the trail of a burst);
- **Layer**: the drawing order, as for a sprite.

A character standing still does not fill the ribbon: it fades in one life.

## From a script

In Blueprint, the **Set Component Field (Boolean)** node sets `declencher` on the `NkDash2D` component; **Get Component Field (Boolean)** reads `enDash`. A dash toward the side the character faces (the Mirror 2D):

1. the `Dash` action pressed (`Is Action Pressed`) → a `Branch`;
2. True → `Set Component Field (Boolean)`: component `NkDash2D`, field `declencher`, value checked.

In C++, the direction can follow the 2D axis the player holds:

```cpp fragment
// A dash toward the held axis; with no axis (0; 0), toward the side it faces.
SetFieldVec2(Self(), "NkDash2D", "direction", Vec2(GetActionValue("Deplacer"), GetActionValue("Deplacer.y")));
if (IsActionPressed("Dash")) {
    SetFieldBool(Self(), "NkDash2D", "declencher", true);
}
// A ghost for the time of a door: it turns itself off after 2 seconds.
SetFieldFloat(Self(), "NkFantome2D", "duree", 2.f);
SetFieldBool(Self(), "NkFantome2D", "actif", true);
```

## What is proven

The bench `UnkenyEditor --banc-capacites` checks, each witness with its counter-test:

- the dash: 2.1 units on the ground then the stop; in the air, a drop under 5 mm (24 mm if gravity were not compensated); one dash at a time and the cooldown; two charges; the mirror's side; the stop against a wall;
- the ghost: the wall of the chosen layer crossed, the one of another layer not; off, it is stopped; turned off inside a wall, it waits to get out without being thrown; its duration; during the dash only; "Play" then "Stop" in the middle of a crossing; its half transparent drawing;
- the trail: it follows the entity, wide and opaque at the feet, thin and pale at the end; standing still, it fades; "during the dash";
- robustness: an entity destroyed during its dash, 64 entities triggering at every step for 10 s with absurd values (NaN, negative), the scene file.
