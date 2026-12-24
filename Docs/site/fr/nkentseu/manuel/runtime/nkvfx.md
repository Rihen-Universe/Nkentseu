---
titre: NKVFX : la maison des effets
resume: NKVFX accueille les effets (eau, braises, plus tard éclaboussures, particules, fluides) qui doivent dessiner et, tôt ou tard, rencontrer une géométrie. Il ne dépend aujourd'hui que de ce que ses fichiers emploient vraiment : NKRenderer, NKTime et NKVFXCore.
ordre: 80
versions: dev
cles: nkvfx effets vfx eau braises lumieres particules fluides dependances nkrenderer nkvfxcore controle de vie
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Pourquoi ce module existe

Un effet a besoin de **dessiner** et, tôt ou tard, de **rencontrer** une géométrie : une éclaboussure frappe un sol,
une particule rebondit, l'eau touche un terrain. Or NKRenderer ne connaît ni NKCollision ni NKPhysics, et ces deux-là
ne connaissent pas NKRenderer. Un effet qui a besoin de collision n'avait donc pas de maison. NKVFX est ce toit
commun : `NKVFX -> {NKRenderer, NKCollision, NKPhysics}` reste acyclique, aucun des trois ne remonte vers lui.

## Ce qu'il contient

| En-tête | Rôle | Page |
| --- | --- | --- |
| `NkVfxLiveness.h` | le contrôle de vie : un système tourne-t-il vraiment ? | [le contrôle de vie](@/manuel/runtime/nkvfx-controle-de-vie) |
| `NkVfxLumieresEmises.h` | des centaines de braises 3D deviennent quelques lumières | [les lumières émises](@/manuel/runtime/nkvfx-lumieres-emises) |
| `NkWaterMeshBuilder.h` | le producteur d'eau : d'une caméra à des sommets et des indices | [l'eau](@/manuel/runtime/nkvfx-eau) |

## Des dépendances honorées, pas déclarées d'avance

Le module ne déclare que ce que ses fichiers emploient : NKRenderer pour `NkVertex3D` (le producteur d'eau est de la
géométrie pure), NKTime pour le chronomètre du contrôle de vie, et NKVFXCore, le noyau sans hôte, depuis le 10/12/2026
(décision de Rodolf) pour les lumières émises. NKCollision et NKPhysics ne sont **pas** déclarées, et ce n'est pas un
oubli : une dépendance que personne n'honore force tous les consommateurs à lier pour rien. Elles viendront avec le
premier effet qui les exige.

`NkVfxLumieresEmises.h` n'inclut rien de NKVFXCore : seul son `.cpp` appelle le noyau. Un consommateur qui liste ses
chemins d'inclusion à la main (comme `Noge.jenga`) n'a donc rien à changer.

## Ce qui n'est pas encore ici

`NKRenderer/Tools/VFX/` contient déjà des effets (`NkSPHSolver`, `NkParticleStore`, `NkSplashEmitter`,
`NkVFXSystem`…) qui auraient leur place dans NKVFX. Ils n'ont pas été migrés, exprès : déplacer des fichiers sous un
chantier vivant fabrique des conflits de fusion. Leur migration est un lot à part, quand ils seront au repos.
