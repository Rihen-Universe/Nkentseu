---
classe: NkNavMesh
---
# NkNavMesh

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un NavMesh en triangles, tiré d'un sol quelconque, et la recherche d'un chemin A* d'un point à un autre.

## Description

### La génération (`Build`)

`Build()` lit un `NkNavMeshBuildDesc` et procède en trois étapes.

1. **La sonde verticale.** Une grille régulière de sommets couvre la zone `areaMin..areaMax` (en x et en z), au pas
   `cellSize`. Sous chaque sommet, un rayon vertical descend de `areaMax.y + probeHeight` à `areaMin.y - probeHeight`
   et touche le sol source (une soupe de triangles que l'appelant possède). Le test rayon-triangle est celui de
   NKCollision (`collision::NkRayTriangle3D`), sans réécriture locale. Le sommet prend le point d'impact le plus haut ;
   un sommet sans impact est un trou.
2. **Les triangles et leurs filtres.** Chaque case de la grille donne deux triangles. Un triangle est rejeté si l'un
   de ses sommets est un trou, s'il est dégénéré, si sa pente dépasse `maxSlopeDeg`, ou si son centre tombe dans
   l'empreinte au sol (x, z) d'un obstacle élargie de `agentRadius`.
3. **Le graphe des voisins.** Deux triangles qui partagent une arête sont voisins. Une table de hachage des arêtes les
   relie ; elle vaut pour n'importe quelle triangulation, pas seulement pour la grille.

`Build()` efface d'abord l'ancien NavMesh, et ne garde pas `desc` : les tableaux du sol et des obstacles peuvent être
libérés juste après l'appel. Les sommets de la grille sont tous gardés, même sous un trou : `VertexCount()` vaut
`(colonnes + 1) x (lignes + 1)`.

### La recherche de chemin (`FindPath`)

A* sur le graphe des triangles : le coût d'un pas est la distance entre les centres de deux triangles voisins,
l'heuristique est la distance au centre du triangle d'arrivée. Les points de passage rendus sont le point de départ
exact, le milieu de chaque arête franchie (le « portail » entre deux triangles), puis le point d'arrivée exact.

### Les limites de cette version

- **Pas de lissage en entonnoir.** Le chemin passe par le milieu des arêtes : il est juste et contourne les obstacles,
  mais il peut zigzaguer dans un couloir large au lieu de couper au plus court.
- **Obstacles posés au sol.** Seule l'empreinte au sol d'un obstacle compte, pas sa hauteur : on ne passe pas sous un
  pont ou une arche.
- **Point hors du NavMesh.** `FindTriangle()` se replie sur le triangle dont le centre est le plus proche : un point
  très loin du NavMesh est accepté, et `FindPath()` ne rend jamais `NK_PathStatus_Start_Out_Of_Mesh` ni `NK_PathStatus_Goal_Out_Of_Mesh`
  aujourd'hui.
  Vérifie toi-même la distance si elle compte.
- **Liste ouverte linéaire.** A* cherche le meilleur triangle par un balayage ; une file de priorité serait
  l'optimisation naturelle pour un très grand NavMesh.

Les requêtes sont `const` : plusieurs fils peuvent chercher en même temps, tant que personne n'appelle `Build()` ou
`Clear()`.

L'exemple compilé `Docs/exemples/Runtime/NKNavigation/navmesh.cpp` génère un sol plat avec un mur, trouve le chemin
qui le contourne, puis montre les échecs (passage fermé, NavMesh vide) et le piège du point hors du NavMesh.

## Membres

### `FindTriangle`

L'indice du premier triangle qui contient le point vu de dessus (bords compris) ; sinon, celui dont le centre est le
plus proche en x et z ; -1 seulement si le NavMesh est vide.

### `FindPath`

Rend `NK_PathStatus_Success`, `NK_PathStatus_Empty_Mesh` ou `NK_PathStatus_Unreachable`. Si le départ et
l'arrivée sont dans le même triangle, le chemin ne contient qu'eux deux.
