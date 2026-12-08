---
titre: "Unkeny: scene gravity, per object and per zone"
resume: One gravity for the whole scene, which you read and change at any time; then its exceptions. Per object, the gravity scale (0 cancels it, a negative value inverts it) and cut physics (the object stops moving but stays an obstacle). Per zone, a Gravity zone that replaces or adds to the scene gravity, with a priority. As in Unity, Godot and Unreal.
ordre: 43
menu: Scene gravity
rubrique: scene
cles: unkeny gravity scene world physics scale gravityScale weightless invert cut freeze simulated zone area2d priority planet attraction script
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Ancienne figure, retirée de l'affichage, fichier gardé :
- ![Animation: a ball falls under the scene's gravity; per object, scale 0 holds it and -1 makes it rise; a zone pushes it sideways.](images/unkeny-physique-globale.svg)
  Reason: an animated diagram at the top of the page, which does not show the interface.
-->

## One physics for the scene, exceptions for objects

This page shows you how to set **gravity**, the force that makes objects fall. You set it for the scene, for one object, then for one place.

An Unkeny scene has **one single gravity**. It applies to everything that falls: rigid bodies and matter (soft bodies, fluids, sand). You set it on the **Gravité (m/s²)** (gravity) line of the **World** tab, shown only when the scene has matter. A script can change it.

The exceptions:

| What you want | Unkeny | Unity | Godot | Unreal |
| --- | --- | --- | --- | --- |
| Change the gravity of the whole scene | scene gravity | `Physics2D.gravity` | default gravity | world gravity |
| An object without gravity, or falling upwards | gravity scale | `gravityScale` | `gravity_scale` | Enable Gravity |
| An object that no longer moves at all | cut physics | `simulated` | `freeze` | Simulate Physics |
| A different gravity in one place | gravity zone | (an effector) | `Area2D` | (a volume) |

## Scene gravity

It is measured in metres per second squared. `(0, -9.81)` is the Earth's: a negative Y makes things fall. `(0, 0)` is outer space. `(3, 0)` pushes everything to the right.

When you change it, Unkeny changes it **everywhere at once**: for rigid bodies and for matter. Sleeping objects (resting, still) are woken up: if you invert gravity, a resting crate flies upwards.

The character's moves follow the gravity **of the moment**. On a ladder, it does not slide when gravity changes. Its fall keeps its factor, and its air dash flies straight.

## Per object: the gravity scale

The **Corps rigide** (Rigid body, the component that lets physics move the object) has a **Gravité (x)** (gravity scale) setting. Here is where to find it.

**Step 1.** Pick the object in the Outliner (the list of the scene's objects). In the Détails (Details) panel, click **Ajouter** (Add), then **Corps rigide**.

![The Ajouter (Add) menu of the Détails panel, with « Corps rigide » (Rigid body) framed.](images/unkeny-physique-globale-p1-ajouter-corps-rigide.webp)

**Step 2.** In the « Rechercher une propriété » (Search a property) bar, type `gravit`. The **Gravité (x)** setting appears, at 1 by default.

![The Corps rigide (Rigid body) component filtered on « gravit »: the « Gravité (x) » setting, at 1.000, framed.](images/unkeny-physique-globale-p1-gravite-echelle.webp)

This value multiplies the gravity the object feels:

- **1**: normal;
- **0**: it no longer falls, but it can still be pushed and hit;
- **0.5**: it falls half as fast, as on the Moon;
- **-1**: it falls upwards.

Other objects are not affected. The scale is kept in the scene file.

## Per object: cut physics

Add the **Physique coupee** (cut physics) component, or call it from a script: the object stops dead, where it is. It stays **visible** and stays an **obstacle**: a crate dropped on it lands on it. Nothing moves it any more, neither gravity nor impacts.

Remove it: the object moves again. With **Garder vitesse** (keep velocity) checked (the default), it resumes the velocity it had when you cut it, like a pause. Unchecked, it restarts at rest.

This is not the **Active** box: a disabled object also disappears from the screen. A cut object stays there.

## Per zone: the gravity zone

Create an empty entity, place it, and add the **Zone gravite** (gravity zone) component. Every rigid body whose **centre** is inside feels its gravity; when it leaves, it gets the scene gravity back.

- **Forme** (shape): 0 rectangle (**Demi taille**, half size), 1 circle (**Rayon**, radius). The zone follows its entity's position, rotation and scale;
- **Mode**: 0 **replaces** the scene gravity, 1 **adds** to it;
- **Gravite**: its value, in world space. By default `(0, 0)`: a weightless zone;
- **Vers centre** (towards centre): checked, the zone **attracts** towards its centre with the given **Intensite**, like a small planet (**Gravite** is then ignored);
- **Priorite**: when zones overlap, the highest decides first. An adding zone lets the next one decide; a replacing zone stops everything (lower zones and the scene no longer count);
- **Actif**: unchecked, the zone does nothing.

The object's gravity scale also counts inside a zone: at 0, nothing attracts it.

Zones act on **rigid bodies**. Matter (soft bodies, fluids) keeps the scene gravity.

## Going further

### In scripts

A script can **cut** the physics of its object, change it **for that object alone** (its gravity scale), or change it
for **the whole scene**. The same names work in all six ways of scripting. Without an entity, the function speaks
about **self** (the object that carries the script).

| what you want | C++ (`Unkeny::Script`) | Lua, Python, C#, AngelScript (`Unkeny.`) | Blueprint |
| --- | --- | --- | --- |
| read the scene gravity | `GetSceneGravity()` (a `Vec2`) | `GetSceneGravity()` (a Vec2, `.x` and `.y`) | Get Scene Gravity |
| change it for the whole scene | `SetSceneGravity(Unkeny::Vec2(0, 9.81f))` | `SetSceneGravity(0, 9.81)` or `SetSceneGravity(Vec2)` | Set Scene Gravity |
| read an object's scale | `GetGravityScale(e, fallback)`, `GetGravityScale()` (self) | `GetGravityScale(e)` (nil when the object has no rigid body) | Get Gravity Scale (scale, read) |
| change it for one object | `SetGravityScale(e, 0)`, `SetGravityScale(0)` (self) | `SetGravityScale(e, 0)`, `SetGravityScale(0)` (self) | Set Gravity Scale |
| is its physics cut? | `IsPhysicsFrozen(e)`, `IsPhysicsFrozen()` | `IsPhysicsFrozen(e)`; no argument: self | Is Physics Frozen |
| cut it, bring it back | `SetPhysicsFrozen(e, true)`, `SetPhysicsFrozen(false)` (self) | `SetPhysicsFrozen(e, true)`, `SetPhysicsFrozen(false)` | Set Physics Frozen |
| the gravity at a point | `GetGravityAt(Unkeny::Vec2(x, y))` | `GetGravityAt(x, y)` or `GetGravityAt(Vec2)` | Get Gravity At |

`GetGravityAt` counts the **zones**: it is the gravity an object of scale 1 would feel at that point. A non-finite
value (or one larger than 10^30), an object without a **Rigid body**: the function returns false, and the Log says why.

### An object that floats

Put this script on the object: it no longer falls, but it can still be pushed. The other objects fall as before.

```cpp fragment
class Flotte : public Unkeny::Script {
    public:
        void BeforeFirstFrame() override {
            SetGravityScale(0.f); // self
        }
};
NK_UNKENY_CLASSE(Flotte)
```

```lua
local Flotte = Unkeny.Script("Flotte")
function Flotte:BeforeFirstFrame()
  Unkeny.SetGravityScale(0)
end
```

```python
import Unkeny
class Flotte(Unkeny.Script):
    def BeforeFirstFrame(self):
        Unkeny.SetGravityScale(0)
```

```csharp
public class Flotte : Unkeny.Script {
    public void BeforeFirstFrame() {
        Unkeny.SetGravityScale(0);
    }
}
```

```angelscript
class Flotte : Unkeny::Script {
    void BeforeFirstFrame() {
        Unkeny::SetGravityScale(0);
    }
}
```

In Blueprint: under **Before First Frame**, a **Set Gravity Scale** node (entity: **Self**, scale: 0).

### An object that flips the gravity of the whole scene

Put this script on an object: as soon as the game starts, everything that used to fall goes up. Gravity zones keep
their own gravity.

```cpp fragment
class Inverseur : public Unkeny::Script {
    public:
        void BeforeFirstFrame() override {
            const Unkeny::Vec2 g = GetSceneGravity();
            SetSceneGravity(Unkeny::Vec2(g.x, -g.y));
        }
};
NK_UNKENY_CLASSE(Inverseur)
```

```lua
local Inverseur = Unkeny.Script("Inverseur")
function Inverseur:BeforeFirstFrame()
  local g = Unkeny.GetSceneGravity()
  Unkeny.SetSceneGravity(g.x, -g.y)
end
```

```python
import Unkeny
class Inverseur(Unkeny.Script):
    def BeforeFirstFrame(self):
        g = Unkeny.GetSceneGravity()
        Unkeny.SetSceneGravity(g.x, -g.y)
```

```csharp
public class Inverseur : Unkeny.Script {
    public void BeforeFirstFrame() {
        var g = Unkeny.GetSceneGravity();
        Unkeny.SetSceneGravity(g.x, -g.y);
    }
}
```

```angelscript
class Inverseur : Unkeny::Script {
    void BeforeFirstFrame() {
        auto g = Unkeny::GetSceneGravity();
        Unkeny::SetSceneGravity(g.x, -g.y);
    }
}
```

In Blueprint: under **Before First Frame**, **Get Scene Gravity**, then **Set Scene Gravity** with the vector whose Y
sign you flipped.

For a lever, put the same two lines in **Every Frame**, under the condition you like (an action pressed, a contact):
each press flips the gravity again.

### The controller of a soft body

A **soft body** (a jelly, a soft ball) is driven by the **Soft body controller**, as a character is by its own. The
functions are the same, with "SoftBody" in place of "Character": `HasSoftBodyController(e)`,
`AddSoftBodyController(e)`, `RemoveSoftBodyController(e)`, `GetSoftBodyControllerValue(e, "vitesseMax")`,
`SetSoftBodyControllerValue(e, "vitesseMax", 3.5)`, and for the two part names
`GetSoftBodyControllerText(e, "partiePoussee")`, `SetSoftBodyControllerText(e, "partieSol", "Pieds")` (23 characters at
most; "": the whole body). In Blueprint: **Has / Add / Remove Soft Body Controller**, **Get / Set Soft Body Controller
Value**, **Get / Set Soft Body Controller Text**.

The settings: `vitesseMax`, `acceleration`, `freinage`, `controleAir`, `vitesseSaut`, `coyote`, `tamponSaut`,
`penteMax`, `redressement` (from 0, it rolls, to 1, it stands upright), `actif`, `actionX`, `actionSauter`; `auSol` and
`sauts` are read only. `facteurVitesse`, `facteurSaut`, `grimpe` and `actionMonter` only exist for a character: the
function returns false. This controller can only be added to a soft body that does not already carry a character
controller.

### What is checked

The UnkenyEditor bench `--banc-gravite` (also run by `--selftest`) measures all of this: the fall follows the written gravity to a millimetre, an object with scale 0 does not move by a millionth while its neighbour falls, a cut object does not move and then resumes with its velocity, a zone changes the acceleration inside and gives it back outside, the priorities, the attraction towards a centre, and the single-gravity rule. Each measurement has its counter-test: the defect, introduced on purpose, makes it fail.
