---
titre: Unkeny: the character controller
resume: The component that makes a character walk, jump and climb. It shows in "Add a component" and in Details (settings, Ctrl+Z); scripts read and set it (C++, Lua, Python, C#, AngelScript, Blueprint).
ordre: 53
menu: Character controller
rubrique: scene
cles: unkeny character controller charactercontroller charactermovement player walk jump climb speed factor slow hascharactercontroller addcharactercontroller removecharactercontroller getcharactercontrollervalue setcharactercontrollervalue details component script
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![The player's actions go through the character controller, which pushes the dynamic body: it walks, jumps, climbs.](images/unkeny-controleur-personnage.svg)
  Raison : a diagram at the top of the page, which does not show the interface.
-->

## Making a character walk and jump

This page teaches you to add a **Contrôleur de personnage** (character controller). It is a **component** (a block of settings you stick on an object) that makes it walk, jump and climb. It reads the player's keys.

The character in the **Placer** (Place) menu already has one. For any other object, here are the steps.

**Step 1.** Pick the object, then click **Ajouter** (Add) in the **Détails** (Details, the right-hand panel). Type `personnage` (character) in the search and click **Contrôleur de personnage**.

![The Add menu searched for "personnage": the "Contrôleur de personnage" line is outlined.](images/unkeny-controleur-personnage-p1-ajouter.webp)

The line is grey if the object already has one, or if it is a soft body.

**Step 2.** A **Contrôleur de personnage** card appears in the Détails. Set the speed, the jump, the fall.

![The "Contrôleur de personnage" card in the Détails, with "Vitesse du saut" (jump speed) and "Tampon du saut" (jump buffer).](images/unkeny-controleur-personnage-p2-reglages.webp)

Two settings need a word:

- **Tampon du saut** (jump buffer): if you press a little too early before landing, the jump still happens;
- **Coyote**: you can jump a moment after leaving the edge of a platform.

The header checkbox turns the controller off. The **⋮** menu of the card holds "Retirer" (Remove). Ctrl+Z undoes each gesture.

## Platforms you can walk through from below

In many games you jump **up through** a slab from below, **land on top** of it, then drop back down through it. The **NkPlateforme2D** component gives any object that already has a collider and a body this behaviour.

**Step 1.** Pick the slab (an object with a collider and a body), click **Ajouter** (Add) in the **Détails** (Details) panel, type `plateforme` (platform) and click **NkPlateforme2D**.

**Step 2.** Place the slab at the height you want. Your character passes through it going up and lands on it when its feet reach the top.

**Step 3.** To come back down, stay on the slab and **press the Down key** (S on an AZERTY keyboard). The character passes through and falls. One press is enough: release the key and press it again to drop through a second slab.

Three settings:

- **actif** (active): off, the slab is solid again;
- **descendre** (drop down): off, the Down key no longer lets you leave the slab;
- **tolerance** (in metres, from 0.005 to 0.5, 0.03 by default): if the feet are slightly below the top, the slab still carries. Raise it if your character bumps against the edge and falls back; lower it if you want it to pass through more easily.

The slab also carries other dynamic objects (crates, enemies), which pass through it the same way. A tilted or rounded slab is judged by its top surface, and its steep sides stay walls.

**Its limit**: soft bodies (linked particles) and mesh parts do not pass through it yet; they meet it like a solid slab.

## A ladder, a rope, a leaning trunk

The **NkGrimpable2D** component says where the character climbs. The character needs a climbing speed: set **Vitesse pour grimper** (climbing speed) in the **Contrôleur de personnage** card (1.2 m/s suits a child).

**Step 1.** Create an empty object in the middle of the ladder, click **Ajouter** (Add), type `grimpable` and click **NkGrimpable2D**.

**Step 2.** Tick **axe** (axis). Give both ends of the line the **feet** follow, in metres from the object: **axeBas** (bottom) on the ground, **axeHaut** (top) on the upper side of the landing. For a leaning ladder, give two different `x` values. **demiTaille.x** is how far away you can grab it, on each side.

**Step 3.** At the top, place an **NkPlateforme2D** slab (see above). Run the game and hold Up: the character first walks to the line, climbs along it, passes through the slab and stands up, whether you keep the key down or not. Down takes it back along the same line. Walking sideways, on its own, leaves the ladder.

With no slab at the top (a rope), it holds on at the end of the line. Without **axe**, the area is a plain rectangle (**demiTaille**), and the character climbs wherever it stands. Do not move a climbing character with `Teleport`: it would lose its footing on the landing at every frame.

## Going further

- **In a script**, in C++, Lua, Python, C#, AngelScript and Blueprint: `HasCharacterController(e)`, `AddCharacterController(e)`, `RemoveCharacterController(e)`, `GetCharacterControllerValue(e, "vitesseMax")` and `SetCharacterControllerValue(e, "facteurVitesse", 0.5)`.
- **The setting names**: `vitesseMax`, `acceleration`, `freinage`, `controleAir`, `vitesseSaut`, `coyote`, `tamponSaut`, `penteMax`, `coupureSaut`, `graviteChute`, `flottement`, `chuteMax`, `vitesseGrimper`, `correctionCoin`, `chuteLourde`, `actif`.
- **Read-only**: `auSol`, `grimpe`, `sauts`, `penteGrimpe` (the slope of the ladder: metres sideways per metre up, to place hands and feet on it). An unknown name returns false, and the Journal says why.
- **The two in-game factors** (`facteurVitesse`, `facteurSaut`) are never saved: they restart at 1 each game.
- **The proofs**: `UnkenyEditor --banc-controle` and the script bench (`--selftest`, case a22).
