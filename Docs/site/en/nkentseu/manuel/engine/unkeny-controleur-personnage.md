---
titre: Unkeny: the character controller
resume: The component that makes a character walk, jump and climb. It shows in "Add a component" and in Details (settings, Ctrl+Z); scripts read and set it (C++, Lua, Python, C#, AngelScript, Blueprint).
ordre: 53
cles: unkeny character controller charactercontroller charactermovement player walk jump climb speed factor slow hascharactercontroller addcharactercontroller removecharactercontroller getcharactercontrollervalue setcharactercontrollervalue details component script
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is

The **character controller** reads the player's actions (horizontal axis, jump, climb) and drives the dynamic body
of its entity: it walks, jumps, climbs. The character from **Place > Character** already has one, and so does the
one the AI creates (`creer_forme` with the "personnage" or "capsule" shape).

It is Unity's `CharacterController`, or Unreal's `CharacterMovement`.

## In the editor

- **Add a component > Physics > Character controller**: on an entity that does not have one. The line is greyed out
  if the entity already has one, if it is a soft body, or if it already has a soft-body controller.
- **Details > Character controller**: max speed, acceleration, braking, air control, jump speed, coyote time, jump
  buffer, max slope, falling (gravity, hang time, max fall, heavy fall), climb speed, corner correction, and the three
  actions it listens to. The header checkbox turns it off.
- **Ctrl+Z** undoes an add, a removal (⋮ menu > Remove), a reset, a paste or a dragged setting.

## In scripts

| what you want | C++ (`Unkeny::Script`) | Lua, Python, C#, AngelScript (`Unkeny.`) | Blueprint |
| --- | --- | --- | --- |
| does it have one? | `HasCharacterController(e)`, `HasCharacterController()` (self) | `HasCharacterController(e)`; no argument: self | Has Character Controller |
| add one | `AddCharacterController(e)` | `AddCharacterController(e)` | Add Character Controller |
| remove it | `RemoveCharacterController(e)` | `RemoveCharacterController(e)` | Remove Character Controller |
| read a setting | `GetCharacterControllerValue(e, "vitesseMax", fallback)` | `GetCharacterControllerValue(e, "vitesseMax")` (nil if refused) | Get Character Controller Value (value, read) |
| change a setting | `SetCharacterControllerValue(e, "facteurVitesse", 0.5f)` | `SetCharacterControllerValue(e, "facteurVitesse", 0.5)` | Set Character Controller Value |

Setting names are the engine's: `vitesseMax`, `acceleration`, `freinage`, `controleAir`, `vitesseSaut`, `coyote`,
`tamponSaut`, `penteMax`, `coupureSaut`, `graviteChute`, `flottement`, `seuilFlottement`, `chuteMax`,
`vitesseGrimper`, `correctionCoin`, `chuteLourde`, `repriseLourde`, `actif` (0 or 1), the actions `actionX`,
`actionSauter`, `actionMonter` (integers), and the two **in-game factors** `facteurVitesse` and `facteurSaut`.
`auSol`, `grimpe` and `sauts` are read-only. An unknown name, a non-finite value or a read-only setting: the function
returns false, and the Journal says why.

```lua
local Mud = Unkeny.Script("Mud")
function Mud:EveryFrame(dt)
  -- the hero walks at half speed in the mud
  local h = Unkeny.FindByName("Heros")
  if Unkeny.HasCharacterController(h) then
    Unkeny.SetCharacterControllerValue(h, "facteurVitesse", 0.5)
  end
end
```

## What is saved

The scene keeps the **settings** (those in Details). The two **factors** are never saved: they start at 1 on every
play. An entity that fears the cold (Heat, stiffness threshold) has its factors rewritten at each step: for it, change
the settings instead.

## Proof

`UnkenyEditor --banc-controle` (the list, the card, Ctrl+Z and Ctrl+Y, Remove, the menu character and the AI one,
Save then Open) and the scripts bench (`--selftest`, case a22: C++, Lua, Python, C#, AngelScript and Blueprint, then
the scene written and read back).
