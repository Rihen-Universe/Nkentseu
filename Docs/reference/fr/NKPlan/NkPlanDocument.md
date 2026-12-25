---
fichier: NkPlanDocument.h
module: NKPlan
---
# NkPlanDocument.h : le format texte des plans (.nkplan)

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un plan de bâtiment s'écrit en texte, une instruction par ligne. `NkPlanRead` le lit dans un `NkPlanDocument`,
`NkPlanWrite` le réécrit sous sa forme canonique, sans rien perdre.

## Description

Le cœur de NKPlan est un module sans interface (décision de Rodolf, 21/12/2026) : un plan se DÉCRIT en données ; le
dessin, les surfaces, les règles et la maquette 3D en sortent. Le fichier est du texte UTF-8, une instruction par
ligne, lisible par un humain et par une IA. Les espaces en tête de ligne ne comptent pas (l'écrivain indente pour
l'œil) ; une ligne vide, ou qui commence par `#`, est ignorée.

Les mots du format restent en français (`piece`, `porte`, `fenetre`...) : ce sont des données, pas des noms du code.

Exemple (une maison inventée) :

```
nkplan 1
titre "Maison d'exemple"
etat "ESQUISSE"
date "23/12/2026"
terrain largeur 20 profondeur 30 rue 8 nord 0
murs ext 0.2 int 0.12
besoin chambres 1
regle chambre_min 10
batiment maison "La maison" emprise 5 5 15 15
  niveau rdc "Rez-de-chaussée" court "Rez" z 0 h 3
    piece sejour sejour "Séjour" rect 5 5 11 13
    piece wc eau "WC" rect 13 9 15 11 wc
    sans_mur sejour cuisine
    porte battant entre sejour ch mur v pos 11 centre 7 largeur 0.9 vers ch charniere min
    fenetre sejour mur h pos 5 centre 8 largeur 1.4 allege 0.9 hauteur 1.2 vers dehors
    cote 5 5 15 5 decalage -1
```

Un exemple compilé, lu, mesuré et réécrit : `Docs/exemples/Runtime/NKPlan/maison.cpp`.

## Les nombres, les textes, les identifiants

- LES NOMBRES sont des mètres (ou l'unité de la règle), avec un point décimal et QUATRE décimales au plus (0,1 mm).
  Ils sont gardés en entiers de dix-millièmes de mètre (`NK_PLAN_UNITS_PER_METER`) : l'aller-retour
  texte, document, texte est EXACT, sans flottant.
- LES TEXTES sont entre guillemets ; `\"`, `\\` et `\n` (retour à la ligne dans une étiquette) s'y échappent.
- LES IDENTIFIANTS (pièces, niveaux, bâtiments, types) : lettres ASCII, chiffres, `_` et `-`. `dehors` est réservé :
  c'est l'extérieur, jamais une pièce.

## Les murs et les cloisons

Ils ne s'écrivent pas : ils se DÉDUISENT des pièces (`NkPlanSurfaces.h`, `NkPlanWalls`). Entre deux pièces fermées,
une cloison (épaisseur `int`) ; entre une pièce fermée et l'extérieur ou une pièce ouverte (terrasse, loggia...), un
mur (épaisseur `ext`). Trois exceptions s'écrivent :

- `sans_mur a b` : deux pièces ouvertes l'une sur l'autre ;
- `muret a b` : un muret, à l'épaisseur `ext` ;
- `plein <piece> v|h <position>` : un mur plein entre une pièce ouverte et l'extérieur, sur la ligne donnée.

Dans `sans_mur` et `muret`, `dehors` peut être cité.

LES TYPES OUVERTS sont propres à chaque plan : `ouverts porche loggia terrasse vide galerie`. Sans cette ligne, la
liste par défaut est porche, loggia, terrasse, vide, escalier_ext, cuisine_ext (`NkPlanIsOpenType`).

LES LOGEMENTS : `logement <id>` sur une pièce. Entre deux pièces de logements différents, le mur est ÉPAIS (`ext` :
il arrête le bruit et le feu), sauf entre deux pièces ouvertes dont l'une est commune (`commun`), hors `vide`. Une
pièce peut aussi porter `matiere <id>` (son sol) et `muet` (son nom n'est pas écrit sur le dessin).

## Les ouvertures et leur sens

Une porte est posée sur un mur (`mur v` : x constant ; `mur h` : y constant) à la position `pos`, centrée sur
`centre`, de `largeur`. `vers` nomme la pièce (ou `dehors`) où le battant s'ouvre, `charniere` le côté de ses gonds
(`min` ou `max`). Une fenêtre a en plus son allège et sa hauteur.

LES COTES : `cote x0 y0 x1 y1 decalage d ["texte"]`, une ligne de cote entre deux points, décalée de `d`.

## Un fichier abîmé est refusé

Un fichier abîmé est REFUSÉ, jamais réparé en silence : `NkPlanRead` rend faux et remplit `NkPlanError` avec le
numéro de ligne et une phrase claire (« ligne 12 : la porte cite une pièce inconnue « zz » »).

## La version 3 : les formes

La version 3 (23/12, demande de Rodolf : « des formes pas seulement rectangulaires […] on doit le rendre complet »)
ajoute les FORMES d'un niveau, à côté des pièces rectangulaires. Les murs déduits des rectangles ne les voient pas :
une forme porte ses propres murs. Les angles sont en degrés (0 : vers +x, sens trigonométrique), gardés en
dix-millièmes de degré comme le nord. Une ligne par forme :

```
forme tour salle bureau "Tour" cercle 18 6 2.5             une pièce RONDE : centre et rayon de l'axe du mur
forme kiosque salle sejour "Kiosque" poly 0 0 4 0 4 3 0 3   une pièce POLYGONALE CONVEXE : ses sommets (axe du mur)
forme abside mur arc 10 4 6 180 360 ep 0.3                 un MUR COURBE : centre, rayon de l'axe, de a0 à a1 degrés
forme c1 colonne 3 3 0.2 h 2.8                             une COLONNE cylindrique (h : défaut, sous la dalle)
forme d1 coupole 18 6 2.65 ep 0.15                         une COUPOLE (demi-sphère) posée sur le haut du niveau
forme t1 toit deux_pans 0 0 12 8 pente 30 faitage x        un TOIT à deux pans (faîtage parallèle à x ou à y)
forme t2 toit quatre_pans 0 0 12 8 pente 30 debord 0.3     un TOIT à quatre pans (croupes), posé sur le niveau
forme e1 escalier tournant 18 6 0.15 1.2 depart 0 tour 360 marches 16
```

Pour l'escalier tournant : rayons intérieur et extérieur ; un `tour` négatif tourne dans le sens horaire. Une salle
porte aussi `logement`, `matiere` et `muet`, comme une pièce. Une ouverture dans un mur courbe (le mur d'une salle
ronde ou un mur en arc) se pose par l'angle de son milieu et sa largeur mesurée sur l'axe du mur :

```
ouverture fenetre sur tour angle 90 largeur 1 allege 0.9 hauteur 1.2 vers dehors
ouverture porte baie sur tour angle 270 largeur 0.9 vers dehors
```

## Les versions

`NK_PLAN_VERSION` est la version la plus récente que l'écrivain sait produire. 1 : le format du 23/12 ; 2 : la même,
plus `monte <sens>` sur une pièce (le sens de montée d'un escalier) ; 3 (23/12, soir) : les formes et les ouvertures
dans un mur courbe. Un fichier de version 1 ou 2 se lit et se réécrit TEL QUEL ; `forme` et `ouverture` y sont
refusées. L'écrivain ne passe à 2 que si une pièce porte `monte`, et à 3 que s'il y a des formes.

## Les contre-épreuves

La variable d'environnement `NK_PLAN_MUTATION` allume un défaut volontaire, pour prouver qu'un banc le voit
(`NkPlanActiveMutation`, lue une fois par processus). Ses valeurs restent en français (par exemple
`forme_cercle_diametre`) ; chacune correspond à une valeur de `NkPlanMutation`, décrite au-dessus d'elle dans
l'en-tête. Le script `Kernel/Runtime/NKPlan/banc/contre_epreuves.sh` les rejoue toutes.
