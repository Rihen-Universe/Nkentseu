---
fichier: NkPlanSurfaces.h
module: NKPlan
---
# NkPlanSurfaces.h : les murs déduits des pièces et les surfaces nettes

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Les murs se déduisent des pièces ; la surface nette d'une pièce est son aire moins tous les murs du niveau.

## Description

La loi est celle du prototype Python des maisons (geo.py, 22/12/2026), reprise à l'identique :

1. les lignes candidates sont les bords de tous les rectangles du niveau (une grille en x, une grille en y) ;
2. sur chaque segment de la grille, on regarde la pièce de chaque côté (sonde à 0,01 m ; aucune pièce : dehors) ;
3. même pièce, ou paire `sans_mur` : pas de mur ; paire `muret` : un muret (épaisseur ext) ;
   deux logements différents : un mur (ext), sauf entre deux pièces ouvertes dont l'une est `commun` (hors `vide`) ;
   deux côtés ouverts (dehors, terrasse, loggia...) : rien, sauf contre un `vide` (mur ext) ;
   un seul côté ouvert : un mur (ext) ; deux pièces fermées : une cloison (int) ;
   un `plein` force un mur ext entre sa pièce et dehors sur sa ligne ;
4. les segments voisins de même ligne, même genre et mêmes pièces se fusionnent ;
5. chaque mur est un rectangle de demi-épaisseur de part et d'autre de sa ligne, prolongé d'une demi-épaisseur à
   chaque bout (les angles sont pleins) ;
6. la surface nette d'une pièce est l'aire de l'union de ses rectangles moins l'union de TOUS les murs du niveau.

## Tout en entiers

Les coordonnées sont doublées (la demi-épaisseur tombe juste) et les aires sont en « quarts » : 1 quart = 0,25 unité²,
soit 0,25e-8 m² (`NK_PLAN_QUARTERS_PER_M2`). Le résultat ne dépend d'aucun flottant. `NkPlanQuartersText` écrit un
nombre de quarts en m² pour les relevés (« 45.552 »), `NkPlanQuartersFr` à la française, à deux décimales, pour les
phrases (« 45,55 »).
