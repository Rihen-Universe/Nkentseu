---
fichier: NkPlanShapes.h
module: NKPlan
---
# NkPlanShapes.h : la géométrie des formes de la version 3, et la volée des escaliers droits

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Les salles rondes et polygonales, les murs en arc, les colonnes, les coupoles, les toits en pente et les escaliers
tournants : leurs contours et leurs mesures, calculés à un seul endroit.

## Description

Le plan reste en entiers exacts (dix-millièmes de mètre, dix-millièmes de degré). Seuls les contours courbes
passent par le flottant (sinus, cosinus de NKMath) ; ils sont ARRONDIS à la demi-unité (0,05 mm), comme le reste de
la maquette (`NkPlanRound`).

Un tour complet se découpe en `NK_PLAN_SEGMENTS_PER_TURN` segments ; un arc, au prorata, deux au moins
(`NkPlanSegments`). Le dessin, la maquette, les façades et les coupes prennent leurs contours ICI : une forme a un
seul contour, partout.

## Les demi-unités

Les contours sont en DEMI-unités (0,05 mm), comme les coordonnées doublées des murs déduits : la demi-épaisseur d'un
mur tombe juste. `NkPlanShapeOutline` rend le contour d'une salle rentré d'un retrait donné : 0 donne l'axe du mur,
l'épaisseur donne le nu intérieur, moins l'épaisseur donne le nu extérieur.

## Les côtés d'une salle polygonale

`NkPlanPolySideAt` décrit un côté dans l'ordre ÉCRIT des sommets (côté 1 : du 1er sommet au 2e) : son axe de A à B,
sa direction, sa normale vers le dehors, sa longueur, ses quatre coins pour un mur de demi-épaisseur donnée (dehors en
A, dehors en B, dedans en B, dedans en A : les onglets du contour), et la zone sans onglet `[sMin, sMax]` où une
ouverture peut se poser.

## L'aire d'une union de polygones

`NkPlanUnionAreaHalfUnits` compte une seule fois ce que plusieurs polygones couvrent ensemble (deux pièces voisines,
élargies de leur demi-mur, se recouvrent sur le mur qui les sépare). La méthode est exacte par tranches verticales :
les abscisses des sommets et des croisements de côtés bornent des tranches où la longueur couverte varie en ligne
droite ; on la lit au milieu de chaque tranche.

## La volée d'un escalier droit

`NkPlanStraightFlight` rend le rectangle de la volée (rentré du demi-mur et d'une marge, arrêté avant la zone d'une
porte), son axe et son sens de montée. Elle échoue si la pièce n'a pas la place de deux girons, ou si la volée
toucherait un mur ou une porte. Le dessin et la maquette la prennent ici (avant le 23/12 au soir, elle était calculée
dans le dessin seulement, et la maquette n'avait pas de marches). `NkPlanStraightStairSteps` compte les marches :
18 cm de hauteur au plus, 8 au moins.
