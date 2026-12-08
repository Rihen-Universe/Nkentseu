---
titre: Unkeny : les caméras depuis un script
resume: Ce qu'un script d'Unkeny (C++ et Blueprint, bientôt les langages de script) peut faire des caméras : rendre une caméra principale avec ou sans transition, inverser deux caméras, suivre, secouer, zoomer, tourner, incliner, placer une caméra dans un coin de l'écran, passer de l'écran au monde, et réagir quand la principale change. Avec les règles qui protègent la partie.
ordre: 44
menu: Caméras par script
rubrique: cameras
cles: unkeny caméra camera script abi principale secondaire setmaincamera swapcameras shakecamera zoomcamera screentoworld worldtoscreen événement principale changée whenmaincamerachanges refus journal
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation : un script choisit un geste (suivre, secouer, zoomer, tourner) ; le cadre de la caméra tremble.](images/unkeny-cameras-scripts-secousse.svg)
  Raison : un schéma ou une animation en tête de page, qui ne montre pas l'interface.
-->

## Commander les caméras avec un script

Cette page t'apprend à faire bouger les caméras pendant la partie avec un **script** (un petit programme posé sur un objet). Un script peut changer de caméra, la suivre, la secouer ou la zoomer.

**Pas 1.** Choisis l'objet qui commande les caméras. Ici, c'est l'objet Regisseur. Clique dessus dans l'**Outliner** (la liste des objets).

**Pas 2.** Dans les **Détails** (le panneau de droite), regarde sa liste de blocs : le bloc **Scripts** porte le script de l'objet.

![Les Détails de l'objet Regisseur : le bloc Scripts, qui porte son script, est encadré.](images/unkeny-cameras-scripts-p1-script.webp)

**Pas 3.** Dans le script, appelle un geste : rendre une caméra principale, la suivre, la secouer ou la zoomer. L'exemple en C++ est en bas de page.

En **Blueprint** (un script fait de blocs reliés), ces gestes sont des nœuds de la catégorie **Camera**. Set Main Camera et Shake Camera en sont deux.

## Bon à savoir

Un geste rend « vrai » s'il est fait. Il rend « faux » sans jamais planter, dans trois cas. La caméra n'existe plus, une valeur est absurde, ou la caméra n'a pas le droit. Le refus est écrit une fois au **Journal** (la liste des messages de l'éditeur).

Quand la principale change, chaque script reçoit un événement à la fin de l'image.

## Pour aller plus loin

Cette page complète [les caméras](@/manuel/engine/unkeny-cameras-2d).

**Exemple en C++** : la caméra du boss prend la main en glissant, puis l'écran tremble.

```cpp fragment
NkUnkEntite boss = FindByName("CameraBoss");
if (SetMainCamera(boss, NK_UNK_CAMERA_GLISSEMENT, 1.5f)) {
	ShakeCamera(boss, 0.2f, 0.6f);
}
```

**Les gestes**
Chaque geste vise une caméra, c'est-à-dire une entité qui porte le composant caméra. Le nom entre parenthèses est
l'entrée de la table.

| Geste | En C++ | Ce qu'il fait |
| --- | --- | --- |
| Rendre principale (`RendrePrincipale`) | `SetMainCamera(cam, transition, durée)` | La caméra devient la principale, d'un coup (0), en fondu (1) ou en glissement (2). Une durée nulle ou négative fait une coupure. |
| La principale (`CameraPrincipale`) | `GetMainCamera()` | Rend la principale, ou l'entité nulle s'il n'y en a pas. |
| Inverser (`InverserCameras`) | `SwapCameras(a, b)` | Échange leurs zones d'écran, leur ordre de dessin et, si l'une est principale, ce rôle. |
| Suivre (`SuivreCamera`) | `CameraFollow(cam, cible, amortissement)` | La caméra suit la cible ; une cible nulle arrête le suivi. |
| Secouer (`SecouerCamera`) | `ShakeCamera(cam, amplitude, durée, fréquence)` | Une secousse qui remplace celle en cours ; une durée nulle l'arrête. |
| Zoomer (`ZoomCamera`) | `ZoomCamera(cam, zoom, pivot)` | Le zoom autour d'un point de la zone de la caméra (0,5 ; 0,5 : son centre) qui ne bouge pas. |
| Zone d'écran (`ZoneCamera`) | `SetCameraViewport(cam, min, max)` | La part de la fenêtre où la caméra se dessine (une mini-carte : de 0,75 ; 0 à 1 ; 0,25). |
| Tourner (`TournerCamera`) | `SetCameraRotation(cam, radians)` | La rotation autour de l'axe du regard. |
| Incliner (`InclinerCamera`) | `SetCameraTilt(cam, degrés)` | L'inclinaison, de 5 à 90 degrés (90 : de dessus). |
| Peut devenir principale (`PermettrePrincipale`) | `SetCameraCanBeMain(cam, oui)` | Ce droit ; on ne le retire pas à la principale. |
| Activer (`ActiverCamera`) | `SetCameraActive(cam, oui)` | Une secondaire inactive ne se dessine pas ; on ne désactive pas la principale. |
| Écran vers monde (`EcranVersMonde`) | `ScreenToWorld(écran, monde, cam)` | Un point de la fenêtre (en pixels) vers le sol du monde, rotation et inclinaison comprises. |
| Monde vers écran (`MondeVersEcran`) | `WorldToScreen(monde, écran, cam)` | L'inverse, pour poser une barre de vie au-dessus d'un ennemi. |

Pour les deux conversions, la caméra nulle veut dire la principale ; sans caméra du tout, c'est la vue de la scène
qui sert.

```cpp fragment
// Dans un script C++ (Unkeny::Script) : la caméra du boss prend la main en glissant, l'écran tremble.
NkUnkEntite boss = FindByName("CameraBoss");
if (SetMainCamera(boss, NK_UNK_CAMERA_GLISSEMENT, 1.5f)) {
	ShakeCamera(boss, 0.2f, 0.6f);
}
```

**Dans un Blueprint**
Les mêmes gestes sont des nœuds de la catégorie **Camera** : Set Main Camera, Get Main Camera, Swap Cameras, Camera
Follow, Shake Camera, Zoom Camera, Set Camera Viewport, Set Camera Rotation, Set Camera Tilt, Set Camera Can Be Main,
Set Camera Active, Screen To World et World To Screen. Chaque nœud d'action a une sortie **fait** : vraie si le geste
est fait, fausse s'il est refusé (le refus est nommé au Journal, comme en C++, et ce n'est jamais une faute du graphe).
La prise **transition** de Set Main Camera vaut 0 (coupure), 1 (fondu) ou 2 (glissement). On trouve une caméra par
son nom avec Find Entity By Name, ou la principale avec Get Main Camera.

Par exemple, un régisseur qui, au début de la partie, incline la caméra du moment puis passe à celle du boss :
Début, puis Set Camera Tilt (caméra : Get Main Camera, degrés : 60), puis Set Main Camera (caméra : Find Entity By
Name « CameraBoss », transition : 2, durée : 0,5).

**Les règles qui protègent la partie**
Un geste rend vrai s'il est fait. Il rend faux, sans jamais planter, si :

- la caméra est nulle ou morte, même détruite plus tôt dans la même image ;
- une valeur n'est pas un nombre fini (une division par zéro) ;
- une valeur sort de son domaine : une transition inconnue, un zoom nul ou négatif, une inclinaison hors de 5 à 90,
  une zone vide, une caméra qui se suivrait elle-même, la même caméra deux fois dans une inversion ;
- l'entité n'est pas une caméra ;
- la caméra n'a pas le droit de devenir principale ;
- l'application n'a pas de système de caméras.

Chaque refus est **nommé au Journal**, avec la caméra et la raison, par exemple
« [Caméras] Rendre principale « Minicarte » : refusé, elle n'a pas « peut devenir principale » ». Un script qui
répète le même geste refusé dix mille fois dans une image ne noie pas le Journal : le refus est compté chaque fois et
nommé une seule.

**Quand la principale change**
Chaque script de la scène reçoit l'événement « la caméra principale a changé », avec l'ancienne principale et la
nouvelle, **à la fin de l'image** où le changement a eu lieu, quelle qu'en soit la cause : un script, une inversion,
la principale détruite et remplacée. Il n'arrive jamais pendant l'appel qui l'a causé : un script qui change de
nouveau la principale en le recevant recevra le suivant à l'image d'après, sans boucle. La première principale d'une
partie, ou d'une scène qu'on vient de charger, n'est pas un changement.

Dans la table, c'est le genre JEU, sous-genre `NK_UNK_JEU_CAMERA_PRINCIPALE` : `autre` est la nouvelle principale,
`autre2` l'ancienne (elle peut être morte). Son nom dans les scripts, `WhenMainCameraChanges`, arrive avec le
vocabulaire.

**Ce qui est prouvé**
`UnkenyEditor --banc-scenes`, témoins (s26) à (s26e) : les douze refus attendus nommés, une avalanche de dix mille
refus nommée une fois, aucune caméra morte transmise au système, l'événement juste à chacun des scripts (y compris
quand un script change la principale en le recevant, et quand la principale est détruite), les valeurs transmises
intactes, et une application sans système de caméras qui refuse proprement. Le témoin (s26f) refait l'épreuve avec
le vrai composant caméra : la mini-carte refusée et nommée, la seconde caméra principale en glissement, l'événement
juste. Le témoin (s26g) joue un Blueprint : la mini-carte refusée et nommée, l'inclinaison posée sur la principale
trouvée par Get Main Camera, la seconde caméra principale, aucune faute ; et le jeu construit emporte les trois
caméras et le Blueprint. Chaque témoin a sa contre-épreuve.

