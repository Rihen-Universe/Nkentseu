---
classe: NkGridPath
---
# NkGridPath

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Le plus court chemin entre deux cases d'une grille, en contournant les cases bloquées, puis lissé en lignes droites.

## Description

Une grille de `largeur x hauteur` cases ; chaque case est libre ou bloquée. Une case hors de la grille compte comme
bloquée. `FindPath()` cherche le chemin en deux étapes, indépendantes l'une de l'autre.

**1. Le parcours en largeur (BFS, Moore 1959).** On part de la case de départ et on visite les cases par « couches »
de distance croissante : d'abord les cases à 1 pas, puis à 2 pas, et ainsi de suite, avec une file. Un pas va vers
l'un des 4 voisins (droite, gauche, bas, haut) et coûte toujours autant. Sur un tel graphe, la première fois qu'on
atteint une case, c'est par un plus court chemin : le parcours est donc optimal en nombre de pas, en temps et en
mémoire proportionnels au nombre de cases, sans tas ni heuristique. A* n'apporterait rien d'utile sur une grille de la
taille d'un plateau de jeu. Chaque case retient la case d'où l'on est arrivé ; on reconstruit le chemin en remontant
du but vers le départ, puis on l'inverse.

**2. Le lissage par ligne de vue.** Le chemin du parcours suit les axes : il fait des marches d'escalier là où une
droite suffirait. On garde un point d'ancrage ; depuis lui, on cherche le point le plus lointain du chemin qu'on voit
en ligne droite, on le garde, et il devient le nouvel ancrage. La ligne de vue (`LineOfSight()`) est testée par
l'algorithme de Bresenham (1965) : il énumère, en nombres entiers, les cases traversées par le segment, avec un terme
d'erreur `e = dx - dy` mis à jour à chaque pas. Un pas en diagonale n'est accepté que si les deux cases de l'angle sont
libres : le chemin ne « coupe » jamais le coin d'un obstacle. Le chemin lissé ne contient que des cases du chemin
d'origine, dans le même ordre : il n'est jamais plus long.

La grille est possédée par l'objet (un octet par case). `FindPath()` ne modifie pas la grille : plusieurs fils peuvent
chercher en même temps, tant que personne n'appelle `Init()` ou `SetBlocked()`.

L'exemple compilé `Docs/exemples/Runtime/NKNavigation/grille.cpp` dessine une grille avec un mur, le chemin brut et le
chemin lissé.

## Membres

### `FindPath`

Rend faux, avec une liste vide, si le départ ou l'arrivée est bloqué ou hors de la grille, ou si aucun chemin
n'existe. Si le départ est l'arrivée, la liste contient cette seule case. Sans lissage, deux cases qui se suivent
sont voisines ; avec lissage, elles peuvent être éloignées, mais la ligne de vue entre elles est dégagée.

### `LineOfSight`

Vrai si toutes les cases traversées, les deux bouts compris, sont libres. Un pas en diagonale exige les deux cases de
l'angle libres.
