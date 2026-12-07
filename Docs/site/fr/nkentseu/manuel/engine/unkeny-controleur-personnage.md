---
titre: Unkeny : le contrôleur de personnage
resume: Le composant qui fait marcher, sauter et grimper un personnage. Il se voit dans « Ajouter un composant » et dans les Détails (réglages, Ctrl+Z) ; les scripts le lisent et le règlent (C++, Lua, Python, C#, AngelScript, Blueprint).
ordre: 53
cles: unkeny contrôleur personnage controller charactercontroller charactermovement joueur marcher sauter grimper vitesse saut facteur ralentir hascharactercontroller addcharactercontroller removecharactercontroller getcharactercontrollervalue setcharactercontrollervalue détails composant script
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Ce que c'est

Le **contrôleur de personnage** lit les actions du joueur (l'axe horizontal, sauter, monter) et pousse le corps
dynamique de son entité : il marche, saute, grimpe. Le personnage de **Placer > Personnage** l'a déjà, comme celui
que l'IA crée (`creer_forme` avec la forme « personnage » ou « capsule »).

C'est le `CharacterController` d'Unity, ou le `CharacterMovement` d'Unreal.

## Dans l'éditeur

- **Ajouter un composant > Physique > Contrôleur de personnage** : sur une entité qui ne l'a pas. La ligne est grise
  si l'entité l'a déjà, si c'est un corps mou, ou si elle a déjà un contrôleur de corps mou.
- **Détails > Contrôleur de personnage** : la vitesse max, l'accélération, le freinage, le contrôle en l'air, la
  vitesse du saut, le coyote, le tampon du saut, la pente max, la chute (gravité, flottement, chute max, chute lourde),
  la vitesse pour grimper, la correction de coin, et les trois actions qu'il écoute. La case de l'en-tête l'éteint.
- **Ctrl+Z** annule un ajout, un retrait (menu ⋮ > Retirer), une remise à zéro, un collage ou un réglage glissé.

## Dans les scripts

| ce que tu veux | C++ (`Unkeny::Script`) | Lua, Python, C#, AngelScript (`Unkeny.`) | Blueprint |
| --- | --- | --- | --- |
| l'a-t-elle ? | `HasCharacterController(e)`, `HasCharacterController()` (soi) | `HasCharacterController(e)` ; sans argument : soi | Has Character Controller |
| en ajouter un | `AddCharacterController(e)` | `AddCharacterController(e)` | Add Character Controller |
| le retirer | `RemoveCharacterController(e)` | `RemoveCharacterController(e)` | Remove Character Controller |
| lire un réglage | `GetCharacterControllerValue(e, "vitesseMax", repli)` | `GetCharacterControllerValue(e, "vitesseMax")` (nil si refusé) | Get Character Controller Value (valeur, lu) |
| changer un réglage | `SetCharacterControllerValue(e, "facteurVitesse", 0.5f)` | `SetCharacterControllerValue(e, "facteurVitesse", 0.5)` | Set Character Controller Value |

Les noms des réglages sont ceux du moteur : `vitesseMax`, `acceleration`, `freinage`, `controleAir`, `vitesseSaut`,
`coyote`, `tamponSaut`, `penteMax`, `coupureSaut`, `graviteChute`, `flottement`, `seuilFlottement`, `chuteMax`,
`vitesseGrimper`, `correctionCoin`, `chuteLourde`, `repriseLourde`, `actif` (0 ou 1), les actions `actionX`,
`actionSauter`, `actionMonter` (des entiers), et les deux **facteurs en jeu** `facteurVitesse` et `facteurSaut`.
`auSol`, `grimpe` et `sauts` se lisent seulement. Un nom inconnu, une valeur non finie ou un réglage en lecture seule :
la fonction rend faux, et le Journal dit pourquoi.

```lua
local Boue = Unkeny.Script("Boue")
function Boue:EveryFrame(dt)
  -- le héros marche deux fois moins vite dans la boue
  local h = Unkeny.FindByName("Heros")
  if Unkeny.HasCharacterController(h) then
    Unkeny.SetCharacterControllerValue(h, "facteurVitesse", 0.5)
  end
end
```

## Ce qui s'enregistre

La scène garde les **réglages** (ceux des Détails). Les deux **facteurs** ne s'enregistrent jamais : ils repartent à 1
à chaque partie. Une entité qui craint le froid (Chaleur, seuil de raideur) voit ses facteurs réécrits à chaque pas :
pour elle, règle plutôt les réglages.

## Les preuves

`UnkenyEditor --banc-controle` (la liste, la carte, Ctrl+Z et Ctrl+Y, Retirer, le personnage du menu et celui de
l'IA, Enregistrer puis Ouvrir) et le banc des scripts (`--selftest`, cas a22 : C++, Lua, Python, C#, AngelScript et
Blueprint, puis la scène écrite et relue).
