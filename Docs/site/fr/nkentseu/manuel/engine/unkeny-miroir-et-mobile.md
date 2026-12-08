---
titre: Unkeny : le miroir d'un sprite, et le mode mobile de l'éditeur
resume: Retourner un personnage vers la gauche ou la tête en bas sans toucher à sa collision (le composant Miroir 2D et le nœud Set Flip), le tourner vers la direction voulue (de côté, ou en 4 directions avec l'animateur directions4, en Blueprint et en C++), et régler un jeu pour un téléphone dans l'éditeur, en voyant et en cliquant ce que le téléphone montrera.
ordre: 41
menu: Miroir et mode mobile
rubrique: rendu
cles: unkeny miroir flip flipX flipY symétrie retourner sprite direction mobile téléphone appareil aperçu sélection caméra
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation : le personnage se retourne, sa boîte de collision et l'épée qu'il porte restent en place ; à droite, le téléphone en portrait et en paysage.](images/unkeny-miroir-et-mobile.svg)
  Raison : un schéma ou une ancienne capture en tête de page, remplacés par les figures de cette page.
-->

## Retourner un sprite

Cette page t'apprend à retourner un personnage vers la gauche, ou la tête en bas. Sa collision ne bouge pas.

Ton personnage est dessiné tourné vers la droite. Quand le joueur va à gauche, tu retournes l'image. Tu n'as pas besoin d'une seconde image.

**Pas 1.** Clique sur ton objet dans l'**Outliner** (la liste des objets de la scène). Dans les **Détails** (le panneau de droite), cherche le bloc **Miroir**. S'il manque, clique sur **Ajouter un composant** (ajouter un bloc de réglages à l'objet), puis choisis **Miroir 2D**.

**Pas 2.** Coche **Horizontal**. L'image est retournée de gauche à droite : le personnage regarde de l'autre côté.

![Avant et après : la case Horizontal du bloc Miroir est cochée, la flèche regarde à gauche.](images/unkeny-miroir-et-mobile-p1-horizontal.webp)

**Pas 3.** Coche **Vertical** à la place. L'image est retournée de haut en bas.

![Avant et après : la case Vertical du bloc Miroir est cochée, la flèche est la tête en bas.](images/unkeny-miroir-et-mobile-p2-vertical.webp)

Seul le dessin se retourne. La position, la collision et les enfants de l'objet restent en place. L'image tourne autour de son **pivot** (le point d'accroche de l'image).

## Bon à savoir

Un script peut aussi retourner le sprite. Il utilise le nœud **Set Flip** (retourner un sprite) d'un **Blueprint** (un script fait de blocs reliés). Le menu **Appareil** (dans la barre du haut) pose un téléphone sur ta scène.

## Pour aller plus loin

**Le miroir d'un sprite**
Ton personnage est dessiné tourné vers la droite. Quand le joueur va à gauche, il doit regarder à gauche : tu n'as pas besoin d'une seconde image, tu le retournes. C'est le composant **Miroir 2D** (`NkMiroir2D`), le `flipX` et le `flipY` d'Unity.

- **horizontal** : l'image est retournée gauche-droite (il regarde de l'autre côté) ;
- **vertical** : l'image est retournée haut-bas.

Ce qui change, et ce qui ne change pas :

- seul le **dessin** se retourne : la position, la rotation, l'échelle, le collisionneur, le corps et les enfants de l'entité restent tels quels. Un personnage qui se tourne garde la même boîte de collision, et l'épée qu'il porte (une entité enfant) ne se retourne pas avec lui : c'est toi qui décides ;
- l'image se retourne **autour du pivot** de l'entité (son origine) : un sprite dont le pivot est sur son bord gauche s'étend, retourné, à gauche de ce pivot. Avec un pivot centré (le cas courant d'un personnage), il reste à sa place ;
- une **forme 2D** (rectangle, triangle, étoile...) se retourne de la même façon.

Dans l'éditeur : choisis l'entité, puis **Ajouter un composant > Miroir 2D** ; ses deux cases sont dans les Détails. Le miroir passe dans « Jouer » et « Arrêter », dans le fichier de la scène et dans le jeu construit.

### Depuis un script

En Blueprint, le nœud **Set Flip (Miroir)** (catégorie Sprite) prend l'entité et les deux cases. En C++, l'accès aux champs des composants par leur nom :

```cpp fragment
// Se tourner vers la direction voulue (de côté) : la dernière direction est gardée quand on lâche.
const float x = GetActionValue("Avancer"); // l'axe de marche : -1 (gauche) a 1 (droite)
if (x > 0.1f || x < -0.1f) {
    SetFieldBool(Self(), "NkMiroir2D", "horizontal", x < 0.f);
}
```

L'entité doit porter le composant Miroir 2D : sinon l'appel est refusé (il rend `false`) et le Journal nomme le composant qui manque.

**Se tourner vers la direction voulue : de côté, et en 4 directions**
`UnkenyEditor --exemple-tourner=DOSSIER` écrit un projet complet, en Blueprint, et l'ouvre :

- **de côté** (`TournerCote`) : l'action **Avancer** mène la vitesse X du corps (la vitesse Y est gardée : la gravité). Poussée vers la gauche (sous -0,1), **Set Flip** retourne le dessin ; vers la droite (au-dessus de 0,1), il le remet. Entre les deux (touche lâchée), rien ne change : il regarde toujours du dernier côté ;
- **vu de dessus, 4 directions** (`TournerRpg`, un RPG 2D) : l'axe 2D **Deplacer** (ZQSD, par la place des touches) mène la vitesse d'un corps sans gravité ; le solveur l'arrête aux murs. La direction suit l'axe le plus fort (0 bas, 1 gauche, 2 droite, 3 haut) et n'est envoyée à l'animateur (**Set Animator Parameter**, nom `direction`) que quand on bouge : lâchée, l'animateur garde la dernière, même après un rechargement à chaud du Blueprint.

Le modèle d'animateur **directions4** est fourni par Unkeny, comme **plateforme** : quatre états `bas`, `gauche`, `droite`, `haut`, d'étiquettes 0 à 3 (le clip joué est celui de l'étiquette : branche tes quatre clips), menés par le paramètre réel `direction`.

Les mêmes en C++ (la vraie interface de scripts) sont les classes `TournerCote` et `TournerRpg` de `Applications/UnkenyEditor/src/Script/NkEditeurExempleTourner.cpp` ; la troisième, `LanceurDe`, montre l'accès aux champs des composants : Espace lance le dé de la 2.5D (`SetFieldBool(de, "NkDe2D", "lancer", true)`) et fait sauter un pion (`SetFieldFloat(pion, "NkProfondeur2D", "vitesseZ", 5)`).

Pourquoi la vitesse et pas **Move By** : Move By téléporte l'entité (il n'a pas de balayage au 2 décembre 2026) ; un personnage qui marche contre un mur le traverserait.

**Le mode mobile de l'éditeur**
Le menu **Appareil** pose un téléphone, une tablette ou un navigateur sur ta scène. L'appareil est posé **dans le monde** : la molette l'agrandit avec la scène, le panoramique le déplace avec elle.

- **L'écran de l'appareil est une fenêtre sur le monde** : tu y vois la scène telle qu'elle est dessous, à la même caméra que le reste de la vue. Ce que tu vois dans l'appareil, tu le cliques, tu le choisis, tu le déplaces avec les poignées.
- **Aperçu de la caméra du jeu** (case du menu Appareil) : tout ce qui est hors de l'écran de l'appareil est caché, il ne reste que ce que le joueur verra.
- **Construire** prend l'appareil comme référence : sur cet appareil, le jeu construit montre exactement le rectangle du monde que l'écran de l'appareil couvre dans l'éditeur. Sur un autre écran, la règle de caméra du projet (tout montrer, hauteur fixe, largeur fixe, bandes, remplir) décide du reste. Sur le **Bureau**, la référence reste la vue de l'éditeur.
- **Recadrer l'appareil dans la vue** le repose au centre de ce que tu regardes : c'est aussi là que le jeu commencera.

Avant le 2 décembre 2026, l'aperçu redessinait la scène dans l'appareil à une autre caméra (centrée sur l'éditeur, avec un zoom qui variait comme le carré de celui de l'éditeur) : la scène glissait dans le téléphone pendant qu'on se déplaçait, et un clic sur ce qu'on voyait dans le téléphone ne choisissait rien.

**L'orientation du jeu sur un téléphone**
Le jeu construit pour Android (et HarmonyOS) tient l'**orientation du projet**. Elle se choisit dans **Fenêtre > Réglages du projet : rendu et écran**, rangée **Orientation** (depuis le 6 décembre 2026), ou dans la fenêtre **Construire**, rangée **Orientation** : c'est le même réglage. Le projet le retient (`.nkprojet`, clé `jeu.orientation`) et chaque fenêtre le relit à son ouverture.

Pour **forcer** une orientation, quoi que fasse le téléphone : **Portrait** ou **Paysage**. Pour que le jeu **tourne** avec le téléphone : **Selon le capteur** (même si l'utilisateur a verrouillé la rotation) ou **Libre** (le verrou de rotation du téléphone est respecté).

| Choix | Ce que fait le jeu | Android (`screenOrientation`) | HarmonyOS |
| --- | --- | --- | --- |
| **Paysage** (le défaut) | reste en paysage | `landscape` | `landscape` |
| **Portrait** | reste en portrait | `portrait` | `portrait` |
| **Selon le capteur** | tourne avec l'appareil, dans les quatre sens | `fullSensor` | `auto_rotation` |
| **Libre** | le système décide | `fullUser` | `unspecified` |

Le jeu **remplit l'écran** dans son orientation : la règle de caméra du projet (tout montrer, hauteur fixe, largeur fixe, remplir) dit ce que le monde montre au-delà du cadre de référence, et l'interface s'ancre dans la zone sûre. Des **bandes** noires n'apparaissent que si le projet choisit la règle **bandes** (garder le rapport).

En ligne de commande : `UnkenyEditor --construire=android --orientation=portrait ...` (`paysage`, `portrait`, `capteur`, `libre` ; sans l'option, celle du projet, sinon paysage).

Pourquoi le jeu le demande aussi à sa fenêtre : avant le 2 décembre 2026, le manifeste disait déjà « paysage », mais la fenêtre du jeu demandait « selon le capteur » à sa création, par-dessus le manifeste ; dans l'émulateur, sans capteur, le jeu restait en portrait et le plateau, en paysage, s'affichait en petit au milieu de l'écran.

**Quand l'écran tourne** (6 décembre 2026) : le jeu continue là où il était, sans redémarrer (le manifeste déclare `configChanges`), et son image reprend tout l'écran à la nouvelle taille. Avant, un téléphone qui recrée la surface du jeu pendant la rotation (ou un retour au jeu après avoir tourné l'appareil sur l'écran d'accueil) laissait le rendu à l'ancienne taille : écran noir en paysage, image tassée dans un carré en bas en portrait. Le banc : `rotation.sh` dans l'émulateur (rotation par `adb emu rotate`, captures avant et après, rangées et colonnes vides comptées).

**iOS** : la liste des orientations de l'application (`UISupportedInterfaceOrientations` de l'Info.plist, iPhone et iPad) vient du même réglage dès que Jenga connaît `iosorientations([...])` (lot préparé le 6 décembre 2026, en attente d'intégration) ; Portrait ou Paysage ajoute `UIRequiresFullScreen`. Avant, elle était fixe (portrait et les deux paysages). Ce qui se passe sur un iPhone n'a pas pu être vérifié sur ce poste (pas de Mac).

**Le cadre du jeu : remplir l'écran, en portrait comme en paysage**
Sans réglage, le jeu construit garde comme vue de référence le viseur de l'éditeur (ou 1280 x 720 en ligne de
commande) : sur un téléphone en portrait, un plateau carré n'en occupe alors que la moitié. Le projet peut déclarer
le rectangle du monde qu'il montre toujours en entier, son **cadre** : dans le `.nkprojet`, la clé `jeu.cadre` donne
le centre puis la taille, en mètres (`jeu.cadre=0 -0.77 11.6 10.3` pour `Labo/NKORA_Unkeny` : le plateau, le dé au
repos et la bande de la consigne). Construire en fait la vue de référence cuite et y centre la caméra ; avec la règle
de caméra « tout montrer », le cadre remplit l'écran dans sa plus petite dimension (la largeur en portrait, la hauteur
en paysage) et le monde au-delà se voit : donne au fond du jeu une taille qui couvre tout. Le Journal le dit :
« [camera] reference = le cadre du projet (jeu.cadre) ». Le banc : `Labo/NKORA_Unkeny/outils/banc_plein_ecran.sh`
(quatre écrans, lus dans les pixels ; contre-épreuve `NK_WS_MUTATION=cadre_projet_ignore`).

**Changer d'orientation pendant le jeu**
L'orientation du projet n'est que celle du **départ**. Un script peut la changer à tout moment : un menu en portrait, puis une partie en paysage, puis rendre la main au téléphone.

| Demande du script | Ce que fait l'écran | Android (`setRequestedOrientation`) |
| --- | --- | --- |
| `SetOrientation("Landscape")` (0) | passe en paysage et y reste | `SCREEN_ORIENTATION_LANDSCAPE` |
| `SetOrientation("Portrait")` (1) | passe en portrait et y reste | `SCREEN_ORIENTATION_PORTRAIT` |
| `SetOrientation("Sensor")` (2) | suit le capteur, même si le verrou de rotation du téléphone est mis | `SCREEN_ORIENTATION_FULL_SENSOR` |
| `SetOrientation("Free")` (3) | suit le capteur, mais respecte le verrou de rotation du téléphone | `SCREEN_ORIENTATION_FULL_USER` |

Quand l'écran a tourné, le jeu le dit à ses scripts par **WhenOrientationChanges(degrees)** (0, 90, 180 ou 270) ; **GetOrientation()** rend la forme vue, 0 paysage ou 1 portrait. Dans WhenOrientationChanges, GetOrientation rend déjà la nouvelle forme : celle que dit l'événement passe devant la taille de la fenêtre, qui suit un peu plus tard, jusqu'au redimensionnement suivant. La zone sûre est relue à chaque rotation : l'encoche passe d'un bord à l'autre, et l'interface du jeu la suit. Les noms des scripts sont décrits avec l'ABI 17 des scripts ; le même vocabulaire existe en C++, Lua, Python, C#, AngelScript et Blueprint.

Sur un ordinateur, la fenêtre ne tourne pas : la demande est retenue, rien ne tourne.

**L'image sous l'encoche.** Le jeu construit s'étend sous la découpe des bords courts de l'écran (l'encoche, le trou de la caméra) : en paysage, plus de bande noire du côté de l'encoche. L'interface du jeu reste dans la zone sûre, qui dit où est la découpe.

Sous le capot, dans NKWindow (`NkWindowConfig`) : `cutoutShortEdges` (la découpe, posée sur le fil de l'interface d'Android) et `autoRotateRespectsUserLock` (« libre »), tous deux faux par défaut, si bien que les autres applications ne changent pas ; sur Android, `NkWindowOrientationChangedEvent` et `NkWindowSafeAreaChangedEvent` sont émis quand l'écran tourne.

**Les bancs**
- `UnkenyEditor --banc-orientation` : les quatre noms (aller-retour, refus de l'inconnu), le workspace du jeu (une ligne `orientation` pour chacune), la fenêtre Construire sur la vraie trame (le clic choisit, le projet retient, la fenêtre relit, un autre projet garde la sienne), la robustesse (valeur illisible, deux clics, construction en cours, 200 clics) ; contre-épreuves `orientation_ignoree` et `orientation_non_retenue`. La preuve sur l'appareil : l'APK construit par `--construire=android --lancer-sur=avd:<nom>` s'ouvre en paysage dans l'émulateur.
- `UnkenyEditor --banc-miroir` : le dessin retourné autour du pivot (les sommets du dessin), la forme, la photo, le fichier, la robustesse ; contre-épreuve `NK_WS_MUTATION=miroir_ignore`.
- `UnkenyEditor --banc-tourner` : le Blueprint et le C++ jouent dans la même partie, avec les mêmes touches, et rendent les mêmes valeurs (de côté : D, Q, lâché ; vu de dessus : Z, S, Q, D, lâché, la diagonale, le mur) ; rechargement à chaud, entité détruite, 1 200 images de touches au hasard ; le dé et le pion menés par leurs champs ; le projet écrit rouvert. Contre-épreuves `tourner_cote_sans_garde` et `tourner_rpg_sans_garde`.
- `UnkenyEditor --banc-mobile` : l'image rasterisée de l'appareil (le carré est vu où il est, après la molette et le panoramique), le clic qui le choisit, l'aperçu qui cache le dehors, le jeu construit relu du disque ; contre-épreuves `mobile_apercu_recentre` et `mobile_cuisson_viseur`.

