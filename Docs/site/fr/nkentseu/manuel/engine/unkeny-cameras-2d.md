---
titre: Unkeny : les caméras (principale, secondaires, mini-carte)
resume: Une caméra principale et autant de caméras secondaires que tu veux. Écran partagé, mini-carte, passage d'une caméra à l'autre (d'un coup, en fondu ou en glissement), inversion, caméras qui suivent, tournent, s'inclinent et tremblent. Avec ou sans script.
ordre: 43
menu: Caméras 2D
rubrique: cameras
cles: unkeny caméra camera principale secondaire mini-carte minimap écran partagé split screen suivre zoom rotation inclinaison secousse roulis transition fondu glissement inverser
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![À gauche, la caméra principale et une mini-carte posée dans un coin ; à droite, un écran partagé entre deux joueurs.](images/unkeny-cameras-2d-ecrans.svg)
  Raison : un schéma ou une animation en tête de page, qui ne montre pas l'interface.
-->

## Poser une caméra et la régler

Cette page t'apprend à poser une **caméra** (ce que le joueur voit du monde) dans ta scène. Tu apprends aussi à poser une **mini-carte** (une petite vue dans un coin de l'écran).

Une caméra est un objet de la scène qui porte un bloc de réglages. Une seule est la **principale** : c'est celle que le joueur regarde.

**Pas 1.** Ouvre le panneau **Placer des acteurs** (la liste des objets à poser). Clique sur **Caméra**, ou sur **Mini-carte** pour la petite vue.

![Le panneau Placer des acteurs : les lignes Caméra et Mini-carte sont encadrées.](images/unkeny-cameras-2d-p1-placer.webp)

La première caméra de la scène est la principale. Les suivantes sont des **secondaires** : elles se dessinent par-dessus. Ctrl+Z retire la caméra posée.

**Pas 2.** Clique sur la caméra dans l'**Outliner** (la liste des objets de la scène). Dans les **Détails** (le panneau de droite), ouvre le bloc **Camera**.

La case **Principale** dit si le joueur regarde par cette caméra. Une seule caméra la porte à la fois.

![Les Détails d'une caméra : la ligne Principale du bloc Camera est encadrée.](images/unkeny-cameras-2d-p2-principale.webp)

**Zone min** et **Zone max** donnent la part de l'écran où la caméra se dessine. Le coin en haut à gauche est (0 ; 0). Celui en bas à droite est (1 ; 1). **Zoom** vaut 1 pour la vue normale, 2 pour deux fois plus près.

![Le bloc Camera : les lignes Zone min, Zone max et Zoom sont encadrées.](images/unkeny-cameras-2d-p3-zone.webp)

Dans la vue de l'éditeur, chaque caméra montre son cadre, ce qu'elle verra en jeu. Il est orange pour la principale et bleu pour une secondaire.

![La vue de l'éditeur : le cadre bleu d'une caméra secondaire est encadré en rose.](images/unkeny-cameras-2d-p4-cadres.webp)

## Passer d'une caméra à l'autre

Rendre une caméra principale se fait d'un coup, en fondu enchaîné (la nouvelle vue apparaît peu à peu) ou en glissement. Une secondaire qui couvre tout l'écran ne se dessine pas : elle attend son tour.

## Bon à savoir

Décoche **Peut devenir principale** sur une mini-carte. On ne pourra plus la rendre principale. Le **Journal** (la liste des messages de l'éditeur) dira pourquoi. Tourner ou incliner une caméra ne fausse pas les clics.

## Pour aller plus loin

**Une caméra est une entité**
Dans Unkeny, une caméra est une entité qui porte le composant **Caméra 2D** (`NkCamera2D`). Tu l'ajoutes comme
n'importe quel composant : **Ajouter un composant**, puis tape `caméra`.

- Sa **position** est le point du monde qu'elle regarde.
- Sa **rotation** tourne la vue autour de l'axe du regard. Le gizmo de rotation, une piste d'animation ou un script
  la font tourner : rien de neuf à apprendre.
- Le composant dit le reste : sa zone de l'écran, son zoom, son inclinaison, la cible qu'elle suit, ses bornes et
  ses effets.

**Poser une caméra depuis les menus**
Plus court que d'ajouter le composant à la main : le menu **Ajouter** de la vue et le panneau **Placer** ont deux
entrées toutes faites.

- **Caméra** : une entité « Caméra » au centre de la vue. Dans une scène qui n'a pas encore de caméra, elle est la
  **principale** ; sinon, elle est secondaire (il n'y a jamais qu'une principale).
- **Mini-carte** (dans Ajouter : « Mini-carte (caméra secondaire) ») : une caméra secondaire déjà réglée en haut à
  droite de l'écran (`zoneMin` (0,74 ; 0,04), `zoneMax` (0,97 ; 0,30)), vue de plus loin (`zoom` 0,35),
  `priorite` 10. Tout se règle ensuite dans les Détails.

La nouvelle caméra est sélectionnée ; **Ctrl+Z** la retire. Dans la vue de l'éditeur, chaque caméra montre son
cadre, ce qu'elle verra en jeu : orange pour la principale, bleu pour les secondaires.

**La principale et les secondaires**
UNE caméra est la **principale** (la case `principale`). Elle se dessine d'abord, dans sa zone. C'est aussi elle
que lisent les clics, les scripts et l'interface du jeu (HUD).

Les **secondaires** dont la zone ne couvre pas tout l'écran se dessinent par-dessus, de la plus petite `priorite`
à la plus grande. C'est ainsi qu'on fait :

| Ce que tu veux | Les réglages |
| --- | --- |
| Une mini-carte en haut à droite | `zoneMin` (0,75 ; 0), `zoneMax` (1 ; 0,25), `zoom` 0,25, `priorite` 10 |
| Un écran partagé à deux joueurs | la principale (0 ; 0)-(0,5 ; 1) qui suit le joueur 1, une secondaire (0,5 ; 0)-(1 ; 1) qui suit le joueur 2 |
| Une caméra de cinématique | une secondaire plein écran : elle attend qu'on la rende principale |

La zone se lit en parts de l'écran du jeu : (0 ; 0) en haut à gauche, (1 ; 1) en bas à droite. Le `zoom` multiplie
celui du jeu : 1 montre ce que le jeu montrait sans caméra, 2 deux fois plus près.

Une secondaire dessinée par-dessus a son **fond** (`fond`, en 0xRRGGBBAA, sombre par défaut) : la vue de dessous ne
se voit pas au travers de la mini-carte. Un alpha de 0 la rend transparente.

Une secondaire **plein écran** ne se dessine pas : elle attend de devenir principale. C'est ce qui permet de passer
d'une caméra à l'autre sans rien éteindre.

**Passer d'une caméra à l'autre**
Rendre une caméra principale, en jeu ou dans l'éditeur, se fait de trois façons :

- **d'un coup** (transition 0) ;
- **en fondu enchaîné** (transition 1) : la nouvelle vue apparaît peu à peu par-dessus l'ancienne ;
- **en glissement** (transition 2) : la vue glisse de l'ancienne à la nouvelle (position, zoom, rotation, zone et
  inclinaison), lissée aux deux bouts.

Chaque caméra garde ses réglages quand elle cesse d'être principale : la reprendre la retrouve telle quelle.

**Qui peut devenir principale.** Décoche `peutDevenirPrincipale` sur une caméra (une mini-carte, par exemple) :
la rendre principale est alors refusé, le Journal dit pourquoi, et la principale ne change pas. Cocher sa case
`principale` à la main est refusé de la même façon.

**Inverser.** Inverser deux caméras échange leurs zones et leurs priorités : la mini-carte devient la grande vue, et
l'ancienne grande vue va dans le coin. Si l'une était principale, l'autre le devient ; si elle ne le peut pas,
l'inversion entière est refusée et rien ne bouge.

**La principale détruite.** Si la principale disparaît (détruite, ou éteinte), la caméra la plus prioritaire qui
peut devenir principale la remplace aussitôt, et le Journal le dit une fois. S'il n'en reste aucune, le jeu garde
sa vue d'avant les caméras.

**L'événement.** Chaque changement de principale porte un numéro qui croît d'un : les scripts reçoivent l'événement
« la caméra principale a changé », avec l'ancienne et la nouvelle (ABI mineure 14).

**Suivre, borner, s'amuser**
| Réglage | Ce qu'il fait |
| --- | --- |
| `cible`, `amortissement` | la caméra suit cette entité ; l'amortissement (secondes) la fait rattraper en douceur, 0 la colle |
| `decalage` | le point visé, depuis la cible (par exemple un peu au-dessus de la tête) |
| `anticipation` | des secondes d'avance dans le sens de la course (la caméra regarde où l'on va) |
| `borner`, `bornesMin`, `bornesMax` | la vue reste dans le niveau ; plus grande que lui, elle s'y centre |
| rotation de l'entité | tourne la vue (en degrés dans les Détails) |
| `incliner`, `inclinaison`, `distance` | incline la vue comme la 2.5D : 90 de dessus, 30 rasant ; la distance donne la fuite |
| `secousse`, `secousseDuree`, `secousseFrequence` | une secousse qui s'éteint seule (un choc, une explosion) |
| `roulis`, `roulisFrequence` | un roulis doux et permanent (un bateau, un rêve) |
| `aCoup`, `aCoupDuree` | un zoom par à-coup : 0,2 ajoute 20 %, puis retombe |

L'inclinaison agit sur les entités placées dans la profondeur (le composant **Profondeur 2D**, voir la page sur la
2.5D) : une mini-carte de dessus (inclinaison 90) et une grande vue inclinée peuvent montrer le même plateau. Les
entités plates restent dans le plan de l'image, comme l'interface.

**Le zoom à point fixe.** Zoomer en gardant un point du monde au même pixel (la molette sous la souris) se fait
par la fonction `NkZoomCamera2D(scene, camera, zoom, point)`.

**Le clic reste juste**
Tourner ou incliner une caméra ne fausse pas les clics : la conversion de l'écran vers le monde passe par la même vue
que le dessin, rotation et inclinaison comprises. `NkCameraSousEcran2D` dit quelle caméra est sous un point (une
mini-carte par-dessus la grande vue), et `NkEcranVersMondeCamera2D` rend le point du monde, et du sol en 2.5D.

**En C++**
```cpp fragment
#include "Unkeny/Game/NkUnkenyCameras.h"

// Une mini-carte en haut à droite, qui ne peut pas devenir principale.
const ecs::NkEntityId mini = scene.Creer("Mini-carte", NkVec2f(0.f, 0.f));
NkCamera2D c;
c.zoneMin = NkVec2f(0.75f, 0.f);
c.zoneMax = NkVec2f(1.f, 0.25f);
c.zoom = 0.25f;
c.priorite = 10;
c.peutDevenirPrincipale = false;
scene.Monde().Add<NkCamera2D>(mini, c);

NkSuivreCamera2D(scene, mini, heros, 0.f);       // elle suit le héros
NkRendrePrincipale2D(scene, cinematique, 2u, 1.5f);   // glissement d'1,5 s vers la caméra de cinématique
NkSecouerCamera2D(scene, principale, 0.3f, 0.4f);   // une secousse de 0,3 unité qui s'éteint en 0,4 s
```

Le joueur dessine toutes les vues par `NkDessinerCameras2D` ; un hôte à toi peut faire de même avec sa propre
fonction de dessin.

**Ce qui est prouvé**
Le banc `UnkenyEditor --banc-cameras` mesure chaque comportement de cette page sur la vraie scène et le vrai dessin :
une seule vue quand la secondaire attend, le changement en jeu (la vue des clics suit), le glissement à mi-chemin,
le fondu enchaîné (les deux vues, la nouvelle à demi-transparente), le refus (par l'appel et par la case), l'inversion, l'écran partagé (chaque joueur au centre de
sa moitié), la mini-carte découpée à sa zone, la principale détruite remplacée par la bonne, le clic juste sur une
caméra tournée de 30 degrés et inclinée à 50, l'objet du coin d'une vue tournée qui reste dessiné, le zoom à point
fixe, le suivi et les bornes, et la robustesse (secousse, avalanche, valeurs absurdes, réentrance, fichier). Chaque
témoin a sa contre-épreuve : une mutation volontaire le fait échouer.

Les entrées **Caméra** et **Mini-carte** sont prouvées par `UnkenyEditor --banc-vue-25d` (section C) : la première
caméra est principale, la seconde secondaire, la mini-carte se pose à sa place en haut à droite, Ctrl+Z la retire,
et un clic sur la ligne du menu Ajouter la pose (contre-épreuves `placer-sans-camera` et `menu-ajouter-sans-camera`).

