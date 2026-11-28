# NkAnima — Roadmap (outil d'animation physiquement correct + IA)

> 📦 **DÉPLACÉ LE 2026-09-02, sans rien perdre.** Ce document vivait dans
> `Applications/NkAnima/`, **un dossier qui ne contenait que lui** : zéro ligne
> de code, aucun `.jenga`, absent du registre `Nkentseu.jenga`. Ce n'était pas
> une application, c'était un document mal rangé. Il est désormais **à côté de la
> bibliothèque qu'il pilote**, `Kernel/Runtime/NKAnima/`, sous le nom
> `ROADMAP_PRODUIT.md` — le voisin `ROADMAP.md` décrit le **module**, celui-ci
> décrit le **parcours produit** (jalons M0→M5, IK, physique de pose, IA de
> direction). Le dossier `Applications/NkAnima/`, devenu vide, a été retiré.
> **L'application, elle, s'appelle `Applications/NkAnimaEditor`.**
>
> ⚠️ Les blocs datés ci-dessous **n'ont pas été réécrits** : quand l'un d'eux dit
> « `Applications/NkAnima/` ne contient à ce jour que ce fichier », il décrit
> l'état du jour où il a été écrit — et c'est exactement ce constat qui a motivé
> le déplacement. On ne corrige pas un journal, on le date.

> **Cap actuel de Rihen côté moteur** (depuis 2026-06-27). Fichier de pilotage de
> la nouvelle direction. À LIRE au démarrage d'une session NkAnima.
> Nom de travail **NkAnima** (à valider). Lié depuis `CLAUDE.md`.

> **État honnête au 2026-07-23** (audit avant increment) : M0 (IK) ✅ terminé.
> M1 (pose/timeline) très avancé, quelques items UI restants. M2 (blend
> 1D/2D + HFSM) **était marqué ⏳ mais en fait déjà implémenté et self-testé**
> dans `NkAnimationSystem` — correction de doc faite ci-dessous. M3
> (physique de pose façon Cascadeur) ✅ terminé, 6/6 briques, 9/9 tests headless.
> M4 (IA auto-pose) non commencé. **M4bis (couche acteur/directeur) : 1re brique
> sur 5 livrée aujourd'hui — `NkRoleContext` (contexte de rôle + schéma strict),
> testée headless, 10/10 suites OK** (voir détail dans la section M4bis).
> Le pont directeur (inférence LLM réelle, ex-mal-nommé "NKAI" dans des docs
> antérieures — bien distinct du vrai module Kernel/AI/NKAI) n'est PAS câblé :
> seule la structure de données + validation qui le recevra existe. M5 non
> commencé (`Applications/NkAnima/` ne contient à ce jour que ce fichier).

> **⚠️ CORRECTION DU 2026-08-14 — le retargeting était livré depuis le 6 août.**
> La phrase corrigée ci-dessus mettait « retargeting » et « mouvement
> secondaire » **dans la même clause** (« restent, eux, réellement non
> commencés »). Les deux n'ont pas le même état, et l'amalgame a survécu à la
> livraison du premier :
> - **Retargeting : ✅ LIVRÉ.** `NKAnima/NkAnimRetarget.{h,cpp}`,
>   **660 lignes** (174 + 486), exercé par `Applications/NkAnimPhysTest`.
>   Commit `7a1f7d81`, dont le message dit lui-même « (M2, etait « non
>   commence ») ». L'en-tête du module l'écrit aussi, l. 13-14 : « elle était
>   explicitement notée « réellement non commencée » dans la roadmap NkAnima ».
>   Le code annonçait sa propre livraison ; la feuille de route ne l'a pas
>   entendue pendant huit jours.
> - **Mouvement secondaire : ⏳ toujours non commencé.** Vérifié le 14/08 :
>   aucune occurrence de `spring`, `jiggle` ou `NkSpring` dans
>   `Tools/Animation/`. Le blend **additif** non plus (aucune occurrence de
>   `additi*`).
>
> Leçon de méthode, applicable à toute cette roadmap : **ne jamais grouper deux
> items d'état différent dans une même phrase.** Le jour où l'un des deux avance,
> la phrase devient fausse en bloc et personne ne sait laquelle des deux moitiés
> corriger.

> ### 🦴 EXTRACTION DU 2026-08-14 — les substrats ne vivent PLUS dans le renderer
> Les modules cités dans cette feuille de route ont **changé d'adresse**, en
> application du bloc de décision « SUBSTRATS ANIMATION ET COMPORTEMENT »
> (`CLAUDE.md` du répertoire parent). Les chemins ci-dessous sont à jour ; les
> messages de commit antérieurs, non.
>
> | ce que c'est | où c'est maintenant | espace de noms | volume |
> |---|---|---|---|
> | modèle d'animation (clips, blend 1D/2D, HFSM), reciblage, éditeur de pose-clés, motion path | `Kernel/Runtime/NKAnima` | `nkentseu::anim` | **3 456 l.** |
> | masse/COM, équilibre, contacts, correction de pose et de clip (M3.1 → M3.6) | `Kernel/Runtime/NKAnimPhysics` | `nkentseu::animphys` | **1 621 l.** |
> | ce qui DESSINE : façade `NkAnimationSystem`, `NkPoseDebugDraw` | `NKRenderer/Tools/Animation` | `nkentseu::renderer` | **492 l.** |
>
> ⚠️ **`NkPhysAnimBridge` s'appelle désormais `NkClipBalancePass`.** Son ancien nom
> annonçait un pont et de la physique, alors qu'il ne fait ni l'un ni l'autre :
> aucune dynamique, aucune force, aucune référence à NKPhysics. C'est une passe
> d'équilibre non destructive sur un clip. Le vrai pont physique↔animation existe
> ailleurs et s'appelle `NKPhysics/NkRagdoll`.
>
> ⚠️ **`NKAnimPhysics` ne dépend PAS de NKPhysics** — mesuré, pas supposé : aucun
> de ses six fichiers ne référence NKPhysics, NKCollision ni NkRagdoll. Le jour où
> ce lien sera créé, il passe **par `NkRagdoll`**, jamais par un second pont.
>
> ✅ **Ce que ça change pour NkAnima** : l'application peut désormais animer **sans
> tirer le renderer**. M5 (app standalone) n'a plus cette dette d'entrée, et une
> application 2D — que la règle d'exclusivité NKCanvas/NKRenderer empêchait
> d'animer du tout — le peut aussi.
>
> ⏳ **Ce qui reste à ÉCRIRE dans NKAnima, pas à y déplacer** : squelette,
> hiérarchie et bind pose en **T+R+S séparés** (`PRINCIPES_CONCEPTION.private.md`),
> et le **rig facial volet animation** — `Noge/Facial/NkFacialRig.h` en est la
> spécification, 528 lignes sans un seul corps de fonction.

## Vision

Un outil d'animation **physiquement correct + assisté par IA**, à la **Cascadeur**,
natif Nkentseu. Il sert directement deux objectifs profonds :
- **PV3DE** — animation corporelle réaliste du patient virtuel.
- **NKAI** — amorce concrète de l'IA from-scratch (auto-pose, physics-aware).

Différenciateur : intégré au moteur (NKRenderer pour le rendu, le skinning GPU déjà
livré, NKCollision orienté anim pour la physique), pas un outil externe.

> 📐 **SPEC D'INTERFACE (cible long terme)** : `Applications/NkAnimaEditor/important/
> interface.md` — 23 sections façon Cascadeur+Blender (Viewport 3D + Pose Mode/IK drag/
> gizmos · Timeline/Dope Sheet/Graph Editor F-Curves · Outliner · Propriétés · AI Director ·
> Physics · Motion Library · Render · Node Editor · Caméra/ciné · raccourcis). On construit
> **incrémentalement** vers cette spec. État actuel (NkAnimaEditor) = embryon : Timeline §3
> (transport+keyframes+scrub) + aperçu squelette 2D (préfigure Viewport §2/§7).

### Les trois familles d'animation (décision de Rodolf, 20/10/2026)

Rodolf : « ajoute donc dans le système d'animation l'animation style Unreal ; donc on a les animations style
Cascadeur, Character Animator et Unreal, qui vont nous permettre de définir des animations globales et variées,
procédurales aussi, et qui pourront être pilotées par des agents d'IA ». NKAnima porte les trois familles, sur un
même squelette et un même modèle de pose :

| Famille | Ce qu'elle apporte | Où elle vit déjà, ou viendra |
| --- | --- | --- |
| **Cascadeur** : la pose-clé et la physique | Des poses reliées par des trajectoires continues ; la physique dosable de 0 à 100 % (le centre de masse balistique, l'équilibre) ; l'exagération après coup, sur la déformation | M1, M3 (livrés en partie) |
| **Character Animator** (Adobe) : la performance | Le personnage joué en direct : le visage et les lèvres suivis depuis la voix ou la caméra, des déclencheurs de gestes, des comportements automatiques (respirer, cligner, marcher avec un style : fier, furtif, pressé) | À ouvrir : relie le rig facial (unités d'action, 52 courbes ARKit) et la voix (visèmes) |
| **Unreal** : l'animation procédurale à l'exécution | Machines à états et espaces de mélange, IK du corps entier, Control Rig (un rig piloté par du code), motion matching, animation physique ; le visage de MetaHuman piloté par les mêmes courbes ARKit | M2 (machines à états, mélanges, reciblage), M0 (IK) ; le reste à ouvrir |

**Ce que les trois servent ensemble : des animations globales, variées pour chaque personnage.** Une animation
globale (marcher, courir, sauter, sourire, grimacer de douleur) a un **noyau commun**, ce qui fait qu'on la
reconnaît, et chaque personnage y ajoute sa **signature** : un petit vecteur de paramètres (longueur du pas,
balancement des bras, penche du tronc, boiterie ; poids des unités d'action, asymétrie, vitesse d'apparition et de
retour, raideur de base). La signature est tirée une fois à la création du personnage (pour PV3DE, par la
civilisation, comme ses traits) et figée par sa graine : le même personnage sourit et marche toujours à sa façon, et
deux personnages ne le font pas pareil. Les outils des trois familles exécutent la signature ; ils ne la décident
pas. Origine : la lecture du mémoire PV3DE (20/10), où Rodolf demande « des styles de marche, de course, de saut, de
mimique variés selon les patients, chacun ayant sa manière, alors qu'on retrouve les mêmes (le sourire, la douleur)
sur plusieurs individus ».

**Pilotées par des agents d'IA** : un agent choisit l'animation globale, son intensité et son moment (la couche
acteur et directeur, M4bis : le modèle de langue hors de la boucle temps réel, une sortie structurée validée par
schéma) ; la famille qui l'exécute et la signature du personnage font le reste. Ordre : après le mémoire PV3DE et le
chantier des formes correctives de pose ; rien n'est ouvert avant que Rodolf le place dans la file.

## Contexte de décision (2026-06-27)

- L'autre IA tient **NKCode + NKReflection**. Rihen est libre sur le reste.
- Choix entre (Noge/Nogee · app animation · Tier 2/3 moteur) → **app animation via
  ses fondations**, car ses 1res briques SONT le meilleur Tier 2/3 (IK, anim avancée),
  c'est non bloqué, aligné PV3DE + NKAI, et visible vite.
- **Editor Kit** déjà bien avancé et **utilisé dans NKCode** → la couche UI (M5) est
  moins bloquée que prévu.
- Acquis utiles déjà en place : **skinning GPU 4 backends** (VK/GL/DX11/DX12, livré
  cette session), **loaders glTF** (géométrie + matériaux + skinning + anim), système
  **Animation** (tracks/blend) et système **IK** (API complète mais solveur orphelin).

## Milestones

### M0 — IK FONCTIONNEL *(✅ TERMINÉ 2026-06-27)*
Brancher `NkIKSystem` ↔ pose squelette réelle. Le solveur FABRIK/CCD/Two-Bone
existait mais tournait sur des **placeholders {0,0,0}** et **ne lisait/écrivait jamais
les bones** (cf audit ROADMAP NKRenderer Tier 2 #8).

**✅ FAIT (2026-06-27)** — cœur FABRIK rendu FONCTIONNEL (`NkIKSystem.{h,cpp}`,
compile NKRenderer OK) :
- `NkIKRig::SetWorldPose(worldMats, count)` : l'appelant fournit la pose MONDE
  courante (matrices par os) AVANT `Solve()`.
- `SolveChain_FABRIK` : lit les positions monde réelles `bones[boneIdx].position`
  (au lieu de {0,0,0}), `root` = racine réelle, déduit les longueurs de segment de
  la pose si absentes, **réécrit** les positions résolues dans `bones[boneIdx].position`.
  (L'algo forward/backward FABRIK était déjà correct.)

**✅ DÉMO M0a FAITE (2026-06-27)** — `Applications/Sandbox/src/Demo/DemoIK.cpp`
(`renderdemo --demo=14`). Chaîne 5 os procédurale, cible **animée** (lemniscate),
FABRIK temps réel : la chaîne se plie et l'effecteur ATTEINT la cible. Validé
visuellement (capture RenderDoc thumb). Rendu en **sphères mesh PBR** (joints cyan,
racine verte, os orange, cible rouge) — car le debug-draw NkRender3D est un STUB
(cf ci-dessous). Éclairage : 2 directionnelles + IBL neutre.

**✅ (b) FAIT (2026-06-27) — write-back avec ROTATION orientée-enfant** :
`SolveChain_FABRIK` écrit désormais la **matrice monde complète** de chaque os =
`Translate(pos[i]) * q.ToMat4()`, où `q = NkQuatf(restDir, dirSegment)` (rotation
minimale from-to, ctor `NkQuat.h:168/762`). `dirSegment = normalize(pos[i+1]-pos[i])`,
dernier os = rotation identité. La colonne translation reste `pos[i]` → DemoIK
(qui ne lit que `.position`) est inchangé, mais l'IK produit maintenant des
transforms utilisables par le **skinning GPU**. Compile NKRenderer OK.

**✅ (d) FAIT (2026-06-27) — IK sur un VRAI squelette glTF** :
- Nouvelle API réutilisable `EvaluateGLTFWorldJoints(data, animIdx, t, outWorld,
  outParentJoint)` (`NkGLTFLoader.{h,cpp}`) : sort les transforms **MONDE** par
  joint (= `globalTransform`, SANS l'inverseBind, contrairement à `EvaluateGLTFPose`)
  + le **parent en indice de joint** (remonte la hiérarchie de nodes jusqu'au 1er
  ancêtre qui est aussi un joint). Position monde d'un joint = colonne translation.
- Démo `Applications/Sandbox/src/Demo/DemoIKChar.cpp` (`renderdemo --demo=15`,
  `NK_SKIN_MODEL` override) : charge **CesiumMan** (19 joints), sélectionne
  AUTOMATIQUEMENT un membre (plus longue chaîne feuille→racine, ici 5 os, feuille
  joint=9, reach 0.77m), fait suivre une cible animée à l'effecteur via FABRIK
  (le reste du squelette reste en bind pose), rend le **squelette complet en
  debug-lines** (membre IK orange vif, reste gris, joints en sphères debug, cible
  rouge). Vérifié fonctionnellement (log : load + extract 19 joints + chaîne 5 os
  + Solve + 150 frames + sortie propre). Capture pixel différée (injection
  RenderDoc HS sur cette machine — échoue AUSSI sur le démo=14 déjà validé ;
  le render-path debug-line a déjà été validé visuellement sur DemoIK).

**✅ (d-bis) FAIT (2026-06-27) — RE-SKIN GPU : le MESH se déforme** :
`DemoIKChar` charge maintenant le mesh GPU skinné de CesiumMan (+ matériaux glTF
via `BuildGLTFMaterials`, calque DemoSkin) et le **déforme** avec l'IK. Chaque
frame : on recompose le **global** de chaque joint — joint de la chaîne = global
IK (res) ; descendant d'un joint résolu = `delta(ancêtre) * bindGlobal(j)` avec
`delta = resGlobal(a) * bindGlobal(a)^-1` (la main suit le poignet) ; joint non
affecté = bind — puis `skin[j] = global[j] * inverseBind[j]` → `SubmitSkinned`
(même chemin éprouvé que DemoSkin). `NK_IKCHAR_NOMESH=1` repasse au squelette
seul. Vérifié : `mesh=1`, 150 frames, sortie propre. Limite connue : le write-back
(b) oriente depuis `{0,1,0}` (pas la convention bind exacte) → léger twist près du
membre ; fidélité d'orientation = raffinement (préserver le frame bind local).

**✅ (b+) FAIT (2026-06-27) — orientation BIND-FIDÈLE (twist supprimé)** :
`SolveChain_FABRIK` compose désormais la rotation IK comme un **delta monde**
`NkQuatf(bindDir, newDir)` appliqué sur la **rotation bind locale** de l'os
(`bones[bi]` privé de sa translation), au lieu d'imposer `{0,1,0}→segDir`. On
capture les positions BIND (`bindPos = pos` avant résolution) pour `bindDir`.
Résultat : le twist d'origine de chaque os est PRÉSERVÉ → plus de vrille du membre
re-skinné. En bind pose (dir inchangée) le delta = identité → matrice bind exacte.
L'effecteur (sans segment fils) suit le delta de son parent (`lastDelta`). DemoIK
(--demo=14, lit `.position`) et DemoIKChar (--demo=15) tournent clean.

**✅ (c) FAIT (2026-06-27) — Two-Bone + CCD branchés (3 solveurs)** :
factorisation de deux helpers partagés (`BuildChainPositions` = positions monde +
déduction longueurs ; `WriteBackBindFidele` = write-back (b+)) consommés par les
3 solveurs. **CCD** : passes effecteur→racine, pivote le sous-bras autour de chaque
joint via `NkQuatf(dirEff,dirCible)` (rotations rigides → longueurs préservées).
**Two-Bone** : analytique (loi des cosinus) sur racine/milieu/effecteur, coude
orienté par le `poleVector` (ou direction bind), joints surnuméraires prolongés.
Sélecteur démo `NK_IK_SOLVER=fabrik|ccd|twobone` (défaut fabrik) → les 3 tournent
clean sur CesiumMan (--demo=15, EXIT=0). FABRIK refactorisé sur les mêmes helpers.

**✅ (a') FAIT (2026-06-27) — effecteur draggable à la souris** :
`DemoIKChar` : clic gauche maintenu = la cible suit le curseur. Unprojection
écran→monde via `inv(cam.GetViewProj())` (rayon caméra→curseur) intersecté avec le
plan passant par l'ancre du membre (normale = visée caméra), point clampé dans le
rayon d'atteinte (IK reste solvable). L'orbite caméra se **gèle** pendant le drag ;
une fois déplacée, la cible reste posée (`hasManual`). Input via
`NkEvents().AddEventCallback<NkMouseMove/ButtonPress/Release>` (header
`NKWindow/Core/NkWESystem.h`). **La logique souris vit dans la démo** — le solveur
`NkIKSystem` (engine) reste pur et réutilisable jeu+app. Buildé, EXIT=0 ; drag à
valider en interactif (non testable en headless).

**✅ FIX MAJEUR (2026-06-27) — déchirure du mesh = bug `NkMat4::Inverse()`** :
le re-skin déchirait (étirement d'arête jusqu'à 83×). Diagnostic CPU (metric
d'étirement d'arêtes, gated `NK_IK_TEAR_DIAG`) → isolé : ni le skinning ni l'anim
native (5.9×), mais **`NkMat4::Inverse()` retournait la TRANSPOSÉE de l'inverse**
(adjugée non transposée, `NkMat.h:1019` `Cofactor(row,col)`→`Cofactor(col,row)`).
Faux dès qu'il y a translation/scale (OK seulement rotations pures). **Corrigé dans
NKMath** → impact moteur LARGE : `normalMatrix = Inverse().Transpose()` (éclairage,
les normales étaient transformées par Rᵀ au lieu de R sur les objets tournés !) +
`invViewProj` caméra (SSR/SSAO/fog) sont désormais CORRECTS partout. Re-skin refait
en **aim-FK hiérarchique** (`ComputeIKWorld` : chaque joint de chaîne pivote pour
placer son enfant sur la position FABRIK, FK cohérente racine→feuilles) → **0
déchirure** (étirement max 1.34×, < l'anim native). Démos 2/3/13/15 non régressées.

**M0 = TERMINÉ.** L'IK est fonctionnel de bout en bout : 3 solveurs (FABRIK/CCD/
Two-Bone), write-back bind-fidèle, debug-line renderer réel, sur chaîne procédurale
(DemoIK) ET sur un vrai personnage skinné (DemoIKChar : CesiumMan, squelette + mesh
déformé SANS déchirure, effecteur draggable). API engine réutilisable jeu (Noge) +
app (NkAnima).

**✅ CHANTIER TRANSVERSE FAIT (2026-06-27) — vrai debug-line renderer** :
`NkRender3D::FlushDebug` était un STUB ; maintenant il REND vraiment. Toute l'API
`DrawDebugLine/Sphere/Grid/Axes/AABB/Arrow/Circle` dessine (utile à TOUT le moteur).
Impl : shader `DebugLine` (`Resources/.../DebugLine/NkSL/debugline.{vert,frag}.nksl`,
pos+couleur → CameraUBO.viewProj), `EnsureDebugLinePipeline` (topologie `NK_LINE_LIST`,
vertex stride 28 = pos vec3 + color vec4, descriptor set 0 = CameraUBO), VBO dynamique
réuploadé/frame (`VertexDynamic` + `WriteBuffer`), flush dans la passe Geometry
(`FlushDebug(cmd, currentRP, gs)`). **Fix accumulation** : `DrawDebugLine` life<=0 =
"une frame" → rendue PUIS purgée (avant : floor 0.016 → accumulait à haut FPS).
DemoIK utilise désormais les vraies lignes (os + grille + ligne d'aide racine→cible).
Validé visuellement GL (capture RenderDoc). À tester sur VK/DX (le shader NkSL est
transpilé partout — vérifier comme pour les autres).
- Câbler `NkIKSystem::Solve` : lire les **positions monde** des bones depuis la pose
  courante (NkAnimationSystem), résoudre vers la cible, **réécrire** rotations/positions
  dans la pose → le skinning GPU (déjà fonctionnel) reflète l'IK.
- **Démo** Sandbox : membre skinné (ou bras de CesiumMan) + **effecteur 3D draggable**,
  FABRIK temps réel qui suit la souris.
- **État audit (2026-06-27)** : `Tools/IK/NkIKSystem.{h,cpp}` — API solide :
  `NkIKRig`/`NkIKChainDesc`/`NkIKBone`(boneIdx+length+constraint+restDir)/`NkIKTarget`
  (position+rotation+pole), solveurs `NK_TWO_BONE/NK_CCD/NK_FABRIK`, `GetBoneMatrices()`.
  `NkIKRig` a `mSkeletonId` mais le lien skeleton→positions monde n'est pas fait.
  Pose/bones : `Tools/Animation/NkAnimationSystem` + `mSkinned[].boneMatrices` (consommé
  par `NkRender3D` → `mUBOBonesRing`). À cartographier précisément (suite de l'audit).

### M1 — Pose & timeline *(EN COURS)*
Éditer des poses-clés, timeline, interpolation, save/load `.nkanim`.

**✅ M1.d — ANIMATION PAR TRAÇAGE DE COURBE (2026-07-10)** — module
`NKAnima/NkMotionPath.{h,cpp}` (pur Foundation, AUCUN GPU). On trace une **courbe**
dans la scène (points de contrôle) et une cible la suit :
- `NkMotionCurve` — spline **Catmull-Rom** (passe par les points), `SamplePosition/SampleTangent(t)`,
  `Length`, **reparamétrage par longueur d'arc** (`SampleByDistance`/`DistanceToT` = vitesse constante),
  ouverte ou fermée.
- `NkPathFollow` — playhead : `Advance(dt)` à `speed`, modes **loop/once/ping-pong**. Renvoie un
  **TRANSFORM COMPLET** : **translation** (courbe) + **rotation** (`NkQuatf::LookAt(tangente, up)`, orientée
  sur le chemin) + **échelle** (profil `scaleProfile` le long de la courbe × `baseScale`). Modes cible :
  `NK_GLOBAL_ROOT` (rig entier), `NK_SINGLE_BONE` (un os), `NK_IK_EFFECTOR` (but d'effecteur → **NkIKSystem
  fait suivre la chaîne d'os naturellement**).
Testé HEADLESS (`NkAnimPhysTest` → **NkMotionPath OK** : la spline passe par les points, longueur/tangente
d'une droite exactes, path-follow loop/once/finished, **échelle interpolée + rotation valide/constante**).
⏳ Reste : câblage éditeur (tracer/éditer la courbe au gizmo + rendu debug de la spline), rotation par
`NkAnimationTrack` (clés T/R/S), banking/roll sur la courbe.

**Audit (2026-06-27)** : le système d'anim `Tools/Animation/NkAnimationSystem` est
DÉJÀ riche — `NkAnimationClip` (boneTracks `NkAnimationTrack<NkMat4f>` par os +
morph/UV/material/transform/caméra/lumière/PP), sampling avec 9 modes d'easing,
`NkAnimationPlayer` (Play/Update/GetState/**BlendTo** crossfade/markers),
`NkAnimationSystem::ApplySkinnedMesh`/**ApplyOnionSkin** (pelure d'oignon = clé pour
l'édition Cascadeur). M1.a (modèle + sampler) était donc DÉJÀ là.

**✅ M1.b FAIT (2026-06-27) — format BINAIRE `.nkanim` + import glTF + démo** :
- **`NkAnimationClip::SaveBinary/LoadBinary`** : format compact versionné `NKAN`
  (header magic+version+name+dur+fps+loop, puis tracks d'os : nom+enabled+clés
  [time+mat4+interp]). PAS de JSON (anim = beaucoup de floats → binaire = compact +
  chargement rapide sans parsing). Extensible (header versionné → morph/transform
  plus tard). `GetKey()` ajouté à `NkAnimationTrack` pour la sérialisation.
- **`NkAnimationClip::BakeFromGLTF(data, animIdx, fps)`** : échantillonne
  `EvaluateGLTFPose` sur toute la durée → keyframes par os éditables + sauvables.
  Engine-level (jeu Noge + app NkAnima).
- **Démo `DemoAnim` (`renderdemo --demo=16`)** : CesiumMan → bake → save `.nkanim`
  → **RELOAD** → `NkAnimationPlayer` → `SubmitSkinned`. Round-trip VÉRIFIÉ
  (`match=1`, 19 os, 61 frames @30fps, .nkanim de 80 Ko) + **visuellement** (le perso
  MARCHE depuis le clip rechargé, mesh propre, 144 FPS).

**Améliorations NkMath FAITES (2026-06-27, autorisées par Rihen, conservées)** :
- **`NkQuat::SLerp` RÉPARÉ** : dépendait d'un `operator^` au linkage friend↔template
  cassé (jamais exercé avant → `undefined reference` dès qu'on l'utilise). Réécrit en
  formule de Shoemake directe `sin((1-t)θ)/sinθ·a + sin(tθ)/sinθ·b`.
- **`NkMat4::DecomposeTRS`** ajouté (translation+rotation-matrice+scale, n'existait pas).

**⚠️ Interp TRS-slerp sur les boneTracks = REVERTÉE (mauvaise approche)** : appliquer
décompose+SLERP sur les **matrices de SKINNING bakées** (`global×inverseBind`, scale
composite + réflexions possibles) donne des poses FAUSSES (marche cassée, signalé par
Rihen). Retour au lerp matriciel direct, correct à 30fps (clés rapprochées). Le slerp
TRS appartient au niveau **bone-LOCAL** → cf RESTE M1 (stocker les tracks en TRS local
+ FK au sample). NkMath SLerp/DecomposeTRS restent prêts pour ça.

**✅ REFACTO TRS-LOCAL + FK FAITE (2026-06-27)** : `BakeFromGLTF` bake maintenant des
matrices **bone-LOCAL** (relatives au parent joint) + le squelette (`jointParent`,
`jointInverseBind`, `jointTopo`, flag `skeletalLocal`). Le player fait **FK**
(`ApplyFKSkinning` : global=parent×local, skin=global×inverseBind) au sample. `.nkanim`
v2 (section squelette). **Validé visuellement** (NK_ANIM_NOSLERP : marche propre).
Avantages : interp correcte sur transforms rigides locaux, retargetable, base d'édition
de pose. **Améliorations NkMath au passage** : `NkMat4::DecomposeTRS` + `NkQuat::SLerp`
réparé + **ctor `NkQuat(NkMat4)` RÉPARÉ** (utilisait `LookAt(forward,up)` = convention
CAMÉRA, faux pour une rotation d'os → réécrit en trace-based Mike Day standard ;
inutilisé ailleurs donc sûr).
- **✅ Interp DÉFAUT = TRS-NLerp** (décompose, lerp T/S, **NLERP la rotation** = lerp de
  quaternions bone-local + normalize, chemin court). **Marche propre validée**. C'est le
  mode de production (debug : `NK_ANIM_LERPMAT` = lerp matriciel direct).
- **ctor `NkQuat(NkMat4)` RÉPARÉ pour de bon** : le trace-based avait les **signes des
  termes-différence inversés** (la convention moteur `quat→matrix` donne `R(2,1)-R(1,2)=
  +4wx`) → corrigé. Round-trip `q=NkQuat(R); R'=q.ToMat4()` vérifié **err=2e-9**.
- **`NkQuat::SLerp` (pur) reste BUGGÉ sur sa branche trigonométrique** (grosses rotations,
  dot<1-ε) → mesh ballonné. La branche near-identity (NLerp fallback) est OK. Isolé via
  test : decompose/recompose/quat/NLerp tous corrects, seul le `SLerp` trig échoue malgré
  une formule de Shoemake apparemment standard. **Non bloquant** (on utilise NLerp).
  À reprendre : instrumenter `SLerp` trig vs NLerp sur un cas dot~0.99.

**✅ M1.c LOGIQUE FAITE (2026-06-27) — éditeur de timeline SANS UI** :
`NkAnimationEditor` (`Tools/Animation/NkAnimationEditor.{h,cpp}`) = couche moteur
réutilisable/testable sans interface. Modèle « pose-clé » à la Cascadeur (un keyframe =
un temps où TOUS les os ont une clé). Fournit : curseur/playhead + snap, sélection,
`InsertPoseKey`/`DeletePoseKeyAt`/`MovePoseKey`/`MoveSelected`/`DeleteSelected`, **undo/redo**
(pile de commandes inversibles), et lecture pour l'UI (`GetPoseKeyTimes`/`GetCursor`/
`Duration`/`Fps`). + mutations sur `NkAnimationTrack` (`FindKeyAtTime`/`RemoveKeyAt`/
`MoveKey`/`SetKeyInterp`). **Self-test headless validé** (`NK_ANIM_EDITTEST`) :
insert→62, delete→61, undo/redo cohérents, move OK, restauration exacte (==init).
→ L'UI NKGui n'aura qu'à appeler ces méthodes + dessiner depuis `GetPoseKeyTimes`.

**✅ M1.c UI DÉMARRÉE (2026-06-27) — app NkAnimaEditor** :
`Applications/NkAnimaEditor` = vraie app éditeur sur **NKEditorKit** (shell dockable,
thème, menus, palette), comme NKCode. Panneaux : **Timeline** (Play/Pause, Insérer clé,
Supprimer, Annuler/Refaire + zone de keyframes/playhead, scrubbing/sélection/drag souris)
et **Aperçu squelette 2D** (le squelette de CesiumMan dessiné via le draw list NKGui à la
pose courante — humanoïde propre). Branché sur `NkAnimationEditor`/`NkAnimationPlayer`.
**RUN VALIDÉ** (squelette 2D rendu, timeline + boutons). **Piège résolu** : NKRenderer ET
NKCanvas (Editor Kit) définissent tous deux `nkentseu::renderer::NkBlendMode`/`NkVertex2D`
→ conflit ; isolé via un **`AnimBridge`** (NKRenderer confiné à `AnimBridge.cpp`, interface
en types foundation, les panneaux n'incluent que l'Editor Kit).

**✅ POSE EDITING FAIT (2026-06-27, §2 Pose Mode) — l'éditeur devient un OUTIL** :
NkAnimaEditor permet d'**éditer la pose** : clic sur un os du squelette 2D = sélection,
**drag = IK** (FABRIK sur une chaîne de 3 os via l'IK M0, dans le bridge), bouton
**Enregistrer pose** = ré-écrit la pose-clé au curseur (`InsertPoseKey` avec la pose éditée).
API bridge `AnimBeginPoseEdit`/`AnimDragJoint`/`AnimCommitPoseKey`/`AnimEndPoseEdit` ;
pose de TRAVAIL (`worldEdit`) recompose monde↔local (bindGlobal=inverse(inverseBind), aim-FK).
**Self-test headless validé** (`NK_POSE_TEST`) : le joint se rapproche de la cible + la clé
est ré-écrite. (Drag interactif à valider à la souris.)

**RESTE M1.c / vers la spec** (`interface.md`) :
- Gizmos rotation/translation (§22) + édition FK (rotation d'os directe) ; multi-sélection.
- Dope Sheet (§3) ; Graph Editor F-curves (§4) ; Outliner (§5) ; Propriétés (§6).
- Viewport 3D réel (rendu NKRenderer offscreen → texture → panneau) au lieu du squelette 2D.
- (option) finir de débugger la branche trig de `NkQuat::SLerp` (NLerp suffit en pratique).
- **M1.c — timeline/scrubbing + édition de clés** : UI sur **NKGui** (prêt, on conçoit
  les interfaces ; PAS NKUI — directive Rihen). Widget timeline à créer, branché sur
  `NkAnimationClip`/`NkAnimationPlayer` (le mode TRS-local rend l'édition naturelle).

⚠️ **BUILD bloqué (2026-06-27)** : `NKFont/Embedded/NkFontEmbedded.cpp` (WIP autre IA,
modifié) référence des symboles `sNotoSans*` inexistants → renderdemo ne link pas.
NKRenderer compile (mon code OK). Demo à relancer une fois le font réparé par l'autre IA.
- ~~**Superposer l'IK (M0) sur l'anim**~~ **✅ FAIT (2026-06-27)** : démo `DemoAnimIK`
  (`renderdemo --demo=17`) — le corps MARCHE (clip rejoué) ET un bras atteint une cible
  via IK FABRIK, EN MÊME TEMPS (= signature Cascadeur). Pipeline : `player.Update` →
  pose animée (skinning) → `animGlobal = animSkin × bindGlobal` (transforms monde
  animés) → FABRIK sur la chaîne du bras → aim-FK cohérente (base = pose animée) →
  `skin = world × inverseBind`. **Piège résolu** : `bindGlobal` DOIT être
  `inverse(inverseBind[j])` (PAS `EvaluateGLTFWorldJoints`, dont le global diffère du
  global implicite des inverseBind → sinon pose contorsionnée). Validé visuellement
  (perso debout qui marche + bras IK, 146 FPS). Bypass diagnostic `NK_ANIMIK_NOIK`.

### M2 — State machine / blend tree / retargeting
Transitions, blend de poses, appliquer une anim à un autre rig (retargeting).
(= NKRenderer Tier 3 #10 « animation avancée ».)
Détail cible (fusion corpus IA 2026-07-09) :
- **✅ CORRECTION D'AUDIT (2026-07-23)** : cette section était marquée ⏳ partout
  mais le code existe déjà et est SELF-TESTÉ — la doc n'avait simplement pas été
  remise à jour. Vérifié en lisant `NkAnimationSystem.h/.cpp` (pas seulement les
  déclarations) :
  - **✅ `NkBlendTree1D`** — blend space 1D (N clips sur un axe, TRS-NLerp
    bone-local AVANT FK, phases synchronisées sur durée interpolée).
  - **✅ `NkBlendTree2D`** — blend space 2D (pondération inverse-distance/Shepard,
    même discipline bone-local + phases synchro).
  - **✅ `NkAnimStateMachine`** — HFSM : états (clip OU blend tree 1D/2D),
    transitions par condition (bool / seuil float), crossfade bone-local
    `fadeDur`, callback début/fin de transition, any-state transitions (from=-1).
    > ⚠️ **CORRECTION DU 2026-09-29 — « HFSM » était FAUX.** Ce qui est décrit
    > juste au-dessus est exact, et c'est précisément une machine **plate** : un
    > niveau, trois conditions, aucune sous-machine. Le « H » n'existait pas.
    > Il existe depuis le commit `d0cb1cedc` (branche `comble/nkanima-hfsm`) :
    > sous-machines et état d'entrée, any-state par niveau, déclencheurs
    > consommés, conditions combinées, priorités, fondu entre niveaux,
    > paramètres partagés, `.nkanim` v3 (devenu `.nkanimctl` le 30/09, décision
    > de Rihen : la machine a son extension) — détail dans `ROADMAP.md` (bloc du
    > 29/09). Les lignes datées de ce document qui disent « HFSM » (l'état
    > honnête du 23/07, le tableau du 14/08) décrivaient donc une promesse ;
    > elles restent telles quelles, comme tout journal.
  Self-tests headless dans `Applications/Sandbox/src/Demo/DemoAnim.cpp`
  (gate `NK_ANIM_SMTEST`, nécessite un modèle multi-anim type Fox) : state
  machine idle→walk→retour idle + comptage d'événements OK, blend 2D mix/exact
  OK. **Reste de M2** (état revérifié fichier par fichier le 2026-08-14) :
  - ✅ **Retargeting — LIVRÉ le 2026-08-06** (commit `7a1f7d81`).
    `NKAnima/NkAnimRetarget.{h,cpp}`, **660 lignes**. Les
    trois règles sont dans l'en-tête, avec leur raison : transfert du **delta à
    la pose de repos** (`cible_locale = repos_cible × repos_source⁻¹ ×
    source_locale`) et non du transform absolu ; **rotations seules**, sauf la
    racine dont la translation est mise à l'échelle du rapport de taille ; un os
    **non apparié garde sa pose de repos** plutôt que l'identité, qui
    l'effondrerait sur son parent. CPU pur, zéro GPU, testé headless par
    `NkAnimPhysTest`. Hors périmètre assumé et écrit : verrouillage de pied au
    sol, appariement par analyse de morphologie, correction de volume.
  - 🔶 **Édition visuelle** (anim graph node-based) — le **substrat est livré**,
    c'est le **consommateur anim** qui manque. `Kernel/Runtime/NKGraph` :
    1 519 lignes, briques P1 (modèle nœud/broche typée/lien), P2 (tri
    topologique, sous-graphes, plan aplati) et P3 (`.nkgraph`, annuler/refaire)
    ✅ depuis le 2026-07-31. Restent P4 (widget canevas NKEditorKit) et les
    consommateurs. **Rien à construire en silo ici** : cf. le bloc de décision
    NKGraph du `CLAUDE.md`.
  - ⏳ Blend ADDITIF (couches locomotion + overlay haut du corps) — les 1D/2D
    actuels sont des blends de REMPLACEMENT, pas additifs. Vérifié absent
    le 14/08.
  - ⏳ Mouvement secondaire : jiggle/spring bones, ragdoll partiel→complet
    (transition anim→physique via NKPhysics), cloth verlet léger, LOD physique.
    Vérifié absent le 14/08 (aucun `spring`/`jiggle` dans `Tools/Animation/`).

### M3 — Physique d'animation : solveur de pose façon Cascadeur
Contraintes/ragdoll + **trajectoires physiquement correctes** (centre de masse
balistique, équilibre — la signature Cascadeur). ⚠️ Le substrat existe déjà :
**NKPhysics est COMPLET M0→M13** (contacts/frottement, joints + moteurs PD,
ragdoll actif générique, COM/moments, CCD, déterminisme) — M3 est une **couche
mince au-dessus**, pas une réécriture.

Architecture cible (fusion corpus IA 2026-07-09 — ordre STRICT, non négociable :
équilibre statique → contacts → optimisation → auto-posing) :
1. ✅ **Distribution de masse + COM (2026-07-09)** — module `NKAnimPhysics/NkPoseMass.{h,cpp}`
   (pur Foundation, AUCUN GPU). Masse relative par joint : `SetUniform` (barycentre) OU `SetAnthropometric`
   (fractions type Dempster déduites du NOM des joints — head/spine/hip/arm/leg... mots-clés, fallback
   résiduel). `ComputeCOM(jointWorld, count)` = Σ masse·position / Σ masse (position = colonne translation
   monde). Testé HEADLESS : app console `NkAnimPhysTest` → `NkPoseMass::SelfTest` **1/1 OK** (barycentre,
   cas pondéré 1.5, monotonie, tête>main & bassin>tête, garde-fous count incohérent). Affichage debug du
   COM (sphère/croix via `DrawDebugSphere`) = côté démo/éditeur (module reste pur, réutilisable jeu+app).
   ⏳ Reste : ajustement par morphologie (créature/stylisé), câblage dans NkAnimaEditor.
2. ✅ **Solveur d'équilibre (2026-07-09)** — module `NKAnimPhysics/NkBalance.{h,cpp}`
   (pur Foundation, AUCUN GPU). `EvaluateStatic(com, supportPts, count, groundNormal)` : projette
   COM + appuis sur le plan du sol, construit le **polygone de support** (enveloppe convexe, Andrew
   monotone chain), teste **proj(COM) ∈ polygone** et calcule une **marge signée** (distance
   COM→bord ; >0 dedans, <0 dehors) = mesure de stabilité. Gère 0/1/2 (segment)/≥3 points.
   `TipDirection(comVelocity)` = début du déséquilibre dynamique (sens de bascule). Testé HEADLESS
   (`NkAnimPhysTest` → **M3.2 2/2 OK** : dedans marge~1, dehors marge~-1, sur le bord marge~0, 2 pieds
   = segment, direction de bascule). ⏳ Reste : déséquilibre dynamique complet (accélération COM),
   câblage éditeur. ⚠️ Appuis ponctuels (2 pieds = segment) → fournir
   les COINS des appuis (≥3 pts) pour une vraie aire d'équilibre latéral.
   • **Viz debug (2026-07-10)** — helper réutilisable `NKRenderer/Tools/Animation/NkPoseDebugDraw.{h,cpp}`
     (`NkPoseDebugDraw::Draw(r3d, jointWorld, count, mass, supportPts, supportCount, ...)`) : dessine via les
     primitives `NkRender3D::DrawDebug*` le **COM** (sphère VERT/ROUGE selon l'équilibre), le **polygone de
     support** (arêtes + coins), la **projection au sol** (fil d'aplomb + cercle) et la **direction de bascule**
     (flèche option). Le calcul (NkPoseMass/NkBalance) reste pur ; seul ce helper touche au rendu. Compile OK ;
     **validation VISUELLE à faire par Rihen** (câblage dans une démo/éditeur, quand le GPU se libère).
3. ✅ **Solveur de contacts (2026-07-09)** — module `NKAnimPhysics/NkContactDetector.{h,cpp}`
   (pur Foundation, AUCUN GPU). `DetectPlane(foot, planePoint, planeNormal, threshold)` : contact si
   distance signée au sol ≤ seuil, point = extrémité projetée, pénétration signée. `DetectSupportPoints`
   collecte les extrémités EN CONTACT → **alimente directement NkBalance (M3.2)**. Ferme la boucle
   **pose → COM (M3.1) + contacts (M3.3) → équilibre (M3.2)**. Testé HEADLESS avec un **test d'INTÉGRATION**
   des 3 briques (`NkAnimPhysTest` → **M3.3 3/3 OK** : figure debout = équilibrée, penchée +1 m = déséquilibrée).
   V1 = sol PLAN. ⏳ Reste : raycast heightfield/collision (pentes, escaliers), foot-locking temporel
   (anti-glissement, stateful), multi-points quadrupède/escalade.
4. 🔶 **Optimiseur de pose sous contrainte (V1 — 2026-07-09)** (le cœur) — module
   `NKAnimPhysics/NkPoseBalancer.{h,cpp}` (pur Foundation, AUCUN GPU).
   `BalanceByShift(jointWorld, count, mass, supportPts, supportCount, strength, groundNormal)` :
   ramène le **COM (M3.1)** au-dessus du **polygone de support (M3.2/M3.3)** par correction
   horizontale vers le centroïde des appuis, **pondérée par `strength` ∈ [0,1]** = le curseur
   **réalisme ↔ intention artistique** (0 = pose intacte, 1 = COM sur le centroïde). Renvoie
   l'état avant/après (`wasBalanced`/`nowBalanced`) + la marge avant/après + le décalage appliqué.
   Testé HEADLESS (`NkAnimPhysTest` → **M3.4 OK** : pose déséquilibrée → équilibrée à strength 1,
   correction monotone 0<0.5<1, pose déjà équilibrée préservée). **Boucle M3 fermée bout-en-bout**
   (pose → COM+contacts → équilibre → **correction**).
   • **V2 (2026-07-10)** — `BalanceByUpperShift(jointWorld, count, mass, plantedMask, supportPts, …, maxIters)` :
     correction **« pieds plantés »** = ne déplace QUE les joints NON plantés (haut du corps), itérativement,
     pour amener le COM au-dessus du support **sans bouger les appuis** (réaliste : on balance bassin/tronc,
     pieds au sol). Convergence quasi-linéaire (gain = masse totale / masse mobile). + **`NkBalanceSmoother`**
     = lissage MULTI-FRAME (borne la vitesse de variation du décalage → anti-à-coups). Testés HEADLESS
     (pieds inchangés, haut du corps déplacé, équilibre atteint ; lissage borné). ⏳ Reste : **limites d'angle
     articulaires (NkIKSystem)**, correction du moment DYNAMIQUE (pas seulement statique).
5. 🔶 **Auto-posing (V1 — 2026-07-10)** — `NKAnimPhysics/NkAutoPose.{h,cpp}`
   (pur Foundation, AUCUN GPU). `BlendBalanced(poseA, poseB, count, t, mass, plantedMask, supportPts, …,
   balanceStrength, out)` : interpole (lerp) entre deux clés PUIS passe par le correcteur d'équilibre (M3.4)
   → l'entre-deux reste **physiquement plausible** (ne bascule pas). Curseur `balanceStrength` (0 = lerp brut,
   1 = COM ramené sur le support), pieds plantés optionnels. Testé HEADLESS (`NkAnimPhysTest` → **M3.5 OK** :
   lerp brut à t=0.7 = déséquilibré → BlendBalanced = équilibré, pieds inchangés, bornes t=0→A / t=1→B).
   ⏳ Reste : transferts de poids (bascule pied à pied), plusieurs variantes proposées → choix humain,
   interpolation en ROTATIONS (slerp) quand on aura le squelette hiérarchique.
6. 🔶 **Pont vers l'anim existante (V1 — 2026-07-10)** — `NKAnimPhysics/NkClipBalancePass.{h,cpp}`
   (pur Foundation, AUCUN GPU). `Correct(posesIn, frameCount, jointCount, mass, plantedMask, supportPts, …,
   strength, smoothMaxDeltaPerFrame, posesOut)` : applique la correction d'équilibre (M3.4) en **post-traitement
   NON DESTRUCTIF** sur une SÉQUENCE de poses (clip) — chaque frame ramenée en équilibre, **lissage temporel**
   (`NkBalanceSmoother`) pour éviter les à-coups, pieds plantés respectés. L'entrée n'est pas modifiée (toggle
   par personnage/scène). Renvoie le nb de frames équilibrées. Testé HEADLESS (`NkAnimPhysTest` → **M3.6 OK** :
   clip qui bascule progressivement → sans lissage 6/6 frames équilibrées, pieds fixes ; avec lissage serré la
   variation du décalage par frame est bornée). ⏳ Reste : brancher sur le blend M2 réel + export en clips
   `.nkanim` éditables (M1.c), coût/perf par personnage.

> **✅ MILESTONE M3 (physique d'animation, signature Cascadeur) — BOUCLE COMPLÈTE (2026-07-10)** : masse/COM (M3.1)
> → équilibre (M3.2) → contacts (M3.3) → **optimiseur de pose V1+V2 pieds plantés** (M3.4) → **auto-posing** (M3.5)
> → **pont anim non destructif** (M3.6), le tout **from-scratch, zero-STL, GPU-free, 9/9 tests headless**
> (`NkAnimPhysTest`). Prochaine grande étape : M4 (IA auto-pose) et câblage éditeur (viz + gizmos de courbe).

> **✅ LE VERDICT D'ÉQUILIBRE S'ALLUME (2026-08-17) — XBot Mixamo, premier rig aux pieds nommés.**
> Rodolf a déposé `Resources/Models/XBot/` (XBot.glb + « X Bot.fbx », idem YBot). Mesuré :
> - les noms traversent : `mixamorig:LeftFoot` / `mixamorig:RightFoot` reçus par `SetAnthropometric`
>   (65 joints, 65/65 nommés) ; régime anthropométrique PRIS (masses 1→15) ;
> - 6 appuis détectés par nom (Foot/ToeBase/Toe_End × 2 — mots-clés foot/ankle/toe) ;
> - **à l'écran : « COM anthropometrique — EQUILIBRE (COM au-dessus des appuis) »**, sphère verte,
>   polygone jaune — pose debout, vert attendu, vert obtenu. Capture :
>   `Captures/2026-08-17_xbot_glb_verdict_equilibre_vert.png`. Témoin figé : `NkAnimPhysTest`
>   suite « CABLAGE XBot verdict » (14/14).
> - ⚠️ **DETTE M3 mesurée en passant — le TALON n'a pas de joint.** Au sol physique (plan au pied
>   le plus bas), le joint Foot (cheville) est à ~0.10 du sol, au-delà du seuil de 4 % : il ne
>   reste que les 4 orteils, polygone entièrement EN AVANT du COM (z=-0.01) → verdict ROUGE sur
>   une pose debout. Le vert à l'écran tient au sol de l'éditeur (floorY = centre.y - rayon/2,
>   pieds SOUS le plan, tout projeté talon compris). Trouvée par l'usage (premier rig à pieds),
>   pas par relecture. Remèdes candidats, à trancher : point talon dérivé du joint Foot projeté
>   au sol, ou seuil de contact par famille de joint. Le témoin épingle le fait, il ne gate pas dessus.
> - Au passage : chemin du modèle en argument de NkAnimaEditor (arg sans tiret, défaut CesiumMan)
>   + `NK_SHOW_COM` (famille NK_POSE_TEST) pour allumer le COM au lancement — captures reproductibles.

> **📤 PARITÉ FBX/glb MESURÉE (2026-08-17) — transmise à NKRenderer (canal, Q30).** Le même
> personnage Mixamo dans les deux formats (« X Bot.fbx » vs XBot.glb, idem YBot), chargeur FBX de
> `feat/nkrenderer-dettes` (`a25ee024`) exercé dans un worktree témoin détaché `Nkentseu-fbxtemoin`.
> Résultat : le banc CesiumMan stock est tout vert, mais **le Mixamo natif ne tient pas** —
> squelette effondré en bâton (PreRotation non composée : tous les joints à x=z≈0), inverseBind
> des Cluster fausses (les deux pieds au même point), animations perdues (0 lues, 384 courbes dans
> le binaire), joints feuilles absents des Cluster (XBot 64/65, YBot 52/65). Le correctif appartient
> à NKRenderer (`NkFBXLoader.cpp`) ; les instruments (sonde v3, inspecteur Python du glb, dumps)
> sont conservés dans `Captures/2026-08-17_fbx_parite/` et rejouent en ~2 min. Tant que ce n'est
> pas corrigé : **le .glb reste le SEUL format d'entrée prouvé pour NkAnima** (consigne Q29 inchangée).

### M4 — IA auto-pose
Petit modèle qui **prédit des poses plausibles** (pose→pose / physics-aware) =
1er vrai morceau de **NKAI**. S'appuie sur l'auto-posing M3.5 pour garantir que
les poses prédites restent physiquement crédibles (même squelette obs→policy→
action que la modélisation IA, cf. `Kernel/AI/ROADMAP.md` étape 5).

### M4bis — Couche acteur / directeur IA (fusion corpus IA 2026-07-09)
Le personnage reçoit un **rôle** et le joue. Principe clé : **le modèle de
langage reste HORS de la boucle temps réel** — appelé une fois par « beat » de
scène, jamais par frame ; sortie **structurée validée par schéma** (jamais du
texte libre) ; cache + fallback règles si indisponible.
- **✅ Contexte de rôle (V1 — 2026-07-23)** — module
  `NKRenderer/Tools/Director/NkRoleContext.{h,cpp}` (pur Foundation, AUCUN GPU,
  AUCUN réseau/LLM ici). `NkRoleContext` : nom de rôle, traits de personnalité
  nommés `[0,1]`, état émotionnel (`NkEmotion` — 6 émotions + neutre, cf. bullet
  "Traducteur de performance" ci-dessous qui en consommera 5-6), objectif de
  scène (description + priorité + urgence), **historique COURT FIFO** borné
  (`maxHistory`, le plus ancien événement est éjecté). Sérialisation
  (NKSerialization) : `ToArchive/FromArchive` (`NkArchive`) + `ToJSON/FromJSON`
  (texte, via `NkJSONWriter/NkJSONReader` — la forme que produirait/consommerait
  le futur pont directeur). **`NkRoleContextSchema::Validate`** = validateur de
  schéma STRICT (champs requis + bornes numériques + émotion whitelist) —
  c'est la porte anti-texte-libre : toute sortie IA malformée (champ manquant,
  valeur hors `[0,1]`, émotion halluciné type "furieux" au lieu de "anger",
  JSON syntaxiquement invalide) est **rejetée avec message d'erreur**, jamais
  silencieusement acceptée. Testé HEADLESS (`NkAnimPhysTest` → **M4bis.1 OK** :
  FIFO d'historique, round-trip Archive ET JSON texte, schéma accepte le
  bien-formé, rejette 5 variantes malformées distinctes). Build vérifié
  (`jenga build --target NkAnimPhysTest`, 0 erreur/0 warning) + exécution réelle
  (`NkAnimPhysTest.exe` → 10/10 suites OK, exit code 0).
  ⏳ Reste (hors scope V1) : bibliothèque de rôles réutilisables (presets),
  câblage éditeur (inspecteur de rôle), historique multi-personnage partagé.
- ❌ **Pont directeur** — inférence **locale via NkGPT** (NKAI, souverain,
  from-scratch) en priorité ; API externe optionnelle. Asynchrone (thread dédié,
  ne bloque jamais le rendu), cache de réponses, fallback règles. PRODUIRA le
  JSON que `NkRoleContext::FromJSON` + `NkRoleContextSchema::Validate`
  consomment déjà (brique ci-dessus prête à recevoir une vraie sortie LLM).
- ❌ **Traducteur de performance** (la pièce charnière) — sortie IA → paramètres
  concrets : intention → sélection clip/blend tree (M2), émotion → poids de blend
  + posture, timing/beats → durées de transition. Démarrer avec 5-6 émotions →
  5-6 profils de blend ; gestion de conflits entre directives.
- ❌ **Directeur de scène** — orchestration multi-acteurs (2 d'abord : dialogue,
  regard mutuel, timing croisé), puis N (priorisation, focus caméra).
- ❌ **Enregistreur de performance** — capture des paramètres générés → export
  `.nkanim` éditable (« l'IA propose, l'humain dispose »), versionning des
  générations d'une même scène.

### M5 — App standalone
`Applications/NkAnimaEditor` complète + UI timeline/viewport via **Editor Kit** (déjà
utilisé dans NKCode).

**📋 DIRECTIVE DE RODOLF (2026-08-17) — l'interface de NkAnimaEditor se conforme
à la facture Nogee / NKCraft.** File d'ordre APRÈS le chantier XBot (verdict
+ parité FBX/glb) :
1. Le shell est déjà monté (120 l. dans `main.cpp`) mais il n'y a que 2 panneaux
   (Timeline, Preview). Cible : barre de titre style NKCraft, panneaux
   ancrés, barre d'état via les hooks du kit (`SetFooter`/`SetFooterLights`,
   `SetStatusBarFn`).
2. **Les planches de `Applications/Nogee/design/` sont la cible visuelle
   EXACTE** (règle au corpus) — surtout `…SequencerTimeline.png` (ligne de
   temps) et `…EditorVueprincipale.png` (disposition). Les lire (Read) avant
   d'écrire. Couleurs par jetons de thème NKGui, jamais en dur. « Aetherion »
   ne s'écrit nulle part.
3. **Pas de duplication** : récupérer les patrons de panneaux NKGui de Nogee
   (`Panels/` + modèles extraits dans `Model/`) et les recolorer. La spec 06
   (`NkAnimaEditor/design/`) complète ce que les planches ne montrent pas.
4. Ordre : Timeline conformée à la planche d'abord (panneau signature), puis la
   vue d'ensemble (disposition des 2 panneaux existants), puis les panneaux
   manquants par priorité de la spec 04. Trois nombres par panneau : lignes,
   temps, surprise.

## Dépendances / liens
- Rendu + skinning GPU : NKRenderer (`Tools/Render3D`, `Tools/Animation`, `Tools/IK`).
- Physique (M3) : **NKCollision (13 vagues, 107 tests) + NKPhysics (M0→M13, 56
  tests, ragdoll actif + COM/moments) sont LIVRÉS** — M3 est une couche de pose
  au-dessus, pas un démarrage à zéro.
- IA (M4/M4bis) : NKAI est du **code qui tourne** (Tier 1 complet GPU-résident,
  NkGPT génère du texte, NKMeshAITest 98.8% — cf `Kernel/AI/ROADMAP.md`).
- UI (M5) : Editor Kit (Engine/NKEditorKit, utilisé dans NKCode).
- Cibles applicatives : PV3DE (animation corps), démos Sandbox.
