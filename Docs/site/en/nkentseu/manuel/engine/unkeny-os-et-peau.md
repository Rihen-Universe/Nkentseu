---
titre: "Unkeny: bones and a skin"
resume: Bend a picture like a real arm. You lay bones on the drawing, the picture becomes a skin that follows them, and the elbow keeps its thickness. With the mouse, with commands, or in a script (C++, Lua, Python, C#, AngelScript, Blueprint).
ordre: 54
menu: Bones and a skin
rubrique: scene
cles: unkeny bones skeleton skin rig rigging skinning skeleton2d bone2d spriteskin mesh weights bend elbow knee arm leg torso puppet character volume setbonerotation setbones getboneposition resetbones animation script
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Bend an arm drawn in one piece

A character made of small pictures that turn shows its seams: at the elbow, you see two pieces. Here the arm is **a single picture**, and it bends. It takes two things:

- **bones**: invisible lines laid on the drawing. One goes from the shoulder to the elbow, the other from the elbow to the wrist;
- a **skin**: the picture, cut into small triangles that follow the bones.

**What you need**: a picture of an **almost straight** arm, on a transparent background.

**Step 1.** Place the picture in the scene, select the object, then click **Ajouter** (Add) in the **Détails** panel. Type `squelette` and click **Squelette 2D vide (os à poser)**. The mesh and skeleton page opens. The picture is already cut into triangles.

**Step 2.** Take the **Os** (Bone) tool (B key). Drag from the shoulder to the elbow: the first bone is there. Hold **Shift** and drag from the elbow to the wrist: the second one is attached to the first. Give them clear names, `haut` (upper) and `bas` (lower).

**Step 3.** Take the **Poids** (Weights) tool and click **Plis : garder l'épaisseur** (Folds: keep the thickness). Unkeny adds points at the elbow, shares the skin between the two bones and picks the right calculation.

**Step 4.** Turn the `bas` bone. The arm bends, the elbow stays full. To go back to the drawing, click **Revenir au repos**. Ctrl+Z undoes every step.

## Linear or volume kept

There are two calculations, and the choice sits below the **Plis** button:

- **Linéaire** (linear): the usual one. At a right angle the elbow loses almost a third of its thickness, like a pinched hose. Good for a tail, a rope, grass;
- **Volume gardé** (volume kept): the elbow keeps its thickness up to 120 degrees. Good for an arm, a leg, a torso.

A scene made before this choice stays linear: nothing changes in it.

**Its limit**: beyond 120 degrees, the inside of the fold goes into itself. For a fold that tight, plan a second picture.

## Move the bones in a script

You name a bone by its **name**. Angles are counted **from the drawing**: 0 means the bone is as in the picture. They are in **radians** (a right angle is 1.5708), and a positive angle turns counterclockwise.

Put this script on the arm. It waves:

```lua
local Salut = Unkeny.Script("Salut")

function Salut:BeforeFirstFrame()
  self.moi = Unkeny.Self()
  self.t = 0
end

function Salut:EveryFrame(dt)
  self.t = self.t + dt
  -- the whole pose in one call: a name, an angle, a name, an angle...
  Unkeny.SetBones(self.moi, "haut", 1.2, "bas", 0.8 + 0.4 * math.sin(self.t * 8))
end
```

The same functions exist in every language:

| What you want | The function |
|---|---|
| bend a bone | `SetBoneRotation(e, "bas", 1.57)` |
| bend several bones at once | `SetBones(e, "haut", 0.4, "bas", 1.2)`; up to 7 bones per call in Lua, Python, C# and AngelScript; a list of names and a list of angles in C++ |
| read the angle of a bone | `GetBoneRotation(e, "bas")` |
| move a bone (in meters, from the drawing) | `SetBoneOffset(e, "haut", 0, 0.05)`, `GetBoneOffset` |
| stretch a bone (1: its size) | `SetBoneScale(e, "haut", 1.1, 0.9)`, `GetBoneScale` |
| go back to the drawing | `ResetBones(e)` |
| know where a bone is in the scene | `GetBonePosition(e, "bas")` for its start, `GetBonePosition(e, "bas", 1)` for its end |
| know how far it has turned | `GetBoneWorldRotation(e, "bas")` |
| list the bones | `HasSkeleton(e)`, `GetBoneCount(e)`, `GetBoneName(e, 0)` |

In Blueprint, these are the nodes of the **Skeleton** category.

A bone name that does not exist breaks nothing: the function returns false, the other bones move, and the Journal says once which name is missing.

## Attach a hand or a head

A hand, a foot, a head often have several drawings (closed fist, open hand). Keep them as **separate pictures** and make them follow the end of a bone:

```lua
local SuisOs = Unkeny.Script("SuisOs")

function SuisOs:BeforeFirstFrame()
  self.moi = Unkeny.Self()
  self.bras = Unkeny.FindByName("Bras")
end

function SuisOs:AfterEveryFrame(dt)
  local p = Unkeny.GetBonePosition(self.bras, "bas", 1)
  if p ~= nil then
    Unkeny.Teleport(self.moi, p)
    Unkeny.SetRotation(self.moi, Unkeny.GetBoneWorldRotation(self.bras, "bas"))
  end
end
```

Put the **pivot** of the hand picture at the wrist: that point lands on the end of the bone.

## Knowing where the animation is

When an animation controller plays the bone clips, a script reads where it is, without counting seconds on the side:

| What you want | The function |
|---|---|
| the state being played ("Sol/marche") | `GetAnimState(e)` |
| where its clip is, in seconds | `GetAnimTime(e)`: wrapped if the clip loops, held at its length otherwise |
| the length of that clip | `GetAnimLength(e)` (0 for a state without a clip) |
| whether a blend is playing, and towards what | `GetAnimNextState(e)`: the arrival state, nothing outside a blend |
| where the arrival clip is | `GetAnimNextTime(e)` |

During a blend from A to B, `GetAnimState(e)` already returns B, and `GetAnimTime(e)` the time of B's clip: B's clip starts from 0 when the blend begins. The `apres:1` condition of a transition leaving B also counts from the start of B's clip. Example, waiting for a kick to end:

```lua
if Unkeny.GetAnimState(moi) == "Coup" and Unkeny.GetAnimTime(moi) >= Unkeny.GetAnimLength(moi) then
  -- the kick is over
end
```

In Blueprint: the **Get Anim Time**, **Get Anim Length**, **Get Anim Next State** and **Get Anim Next Time** nodes (category **Animation**).

## Without a mouse: commands

Everything can also be done in a `.nkcmd` file (a text, one command per line):

```
ajouter-composant Bras sprite Contenu/Textures/bras.png
maillage Bras densite=8
os Bras haut de=(92,40) a=(95,300) repere=image
os Bras bas parent=haut de=(95,300) a=(90,560) repere=image
peau Bras
poser-os Bras bas=90
enregistrer-scene
```

With `repere=image`, the places are **pixels** of the picture, read in any drawing program. Without it, they are meters around the pivot of the object.

**A real elbow, a real knee.** This third calculation is chosen by command: `melange=articule`. The outside of the fold stays round, and the two sides touch in the crease instead of crossing. It is tested up to 120 degrees:

```
maillage Bras densite=10 marge=1
peau Bras melange=articule
poser-os Bras bas=110
verifier-peau Bras melange=articule retournes=0 etire=2.5
```

- `marge=1`: the edge of the skin goes one pixel beyond the picture. The outline you see is then the one of the drawing, smooth, and not the one of the triangles;
- `retournes=0` and `etire=2.5`: the command fails if, **in the current pose**, a triangle is flipped or an edge is stretched more than 2.5 times.

**Hide a limb in a script**: `SetVisible` hides and shows the skin. The original picture, which the skin replaces, stays hidden.

## To go further

- **Who has the last word**: in each frame of the game, the animation goes first, your script next. If both move the **same** bone, the script wins, and the animation keeps the others. So you can animate a whole character and let a script aim with one arm.
- **How many bones**: 32 per object, 128 points and 240 triangles per skin. A whole body is made of several objects: a torso, two arms, two legs.
- **Draw for bending**: an almost straight limb, of even thickness around the joint, with no shadow painted in the crease of the elbow.
- **The fold settings**: `peau Bras zone=1.8 colonnes=7`. The zone is the length that bends, in limb thicknesses. Shorter makes a sharper elbow; too short and it crumples.
- **The proofs**: `UnkenyEditor --banc-squelette` (the fold) and the script bench (`--selftest`, case a24).
