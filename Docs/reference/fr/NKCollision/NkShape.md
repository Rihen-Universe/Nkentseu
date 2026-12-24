---
classe: NkShape
---
# NkShape

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une forme de collision 2D ou 3D dans une seule structure compacte, copiable sans coût, dont les champs se lisent selon
le type.

## Description

Plutôt qu'une union par type, `NkShape` garde quelques champs communs que chaque type lit à sa façon. Le plus simple
est de passer par les fabriques (`Sphere`, `Box3D`, `OBB3D`, `Capsule2D`, `Heightfield3D`...), qui posent les bons
champs. Le tableau dit ce que chaque type lit :

| Type | `p0` | `p1` | `radius` | `height` | autres |
| --- | --- | --- | --- | --- | --- |
| `NK_ShapeType_Point_2D` | le point | | 0 | | |
| `NK_ShapeType_Segment_2D` | extrémité A | extrémité B | 0 | | |
| `NK_ShapeType_Circle_2D` | centre | | rayon | | |
| `NK_ShapeType_Capsule_2D` | extrémité A | extrémité B | rayon | | |
| `NK_ShapeType_Box_2D` | centre | demi-côtés | | | `rotation` (radians) |
| `NK_ShapeType_Triangle_2D`, `NK_ShapeType_Polygon_2D` | | | 0 | | `verts`, `vertCount` (z ignoré) |
| `NK_ShapeType_Chain_2D` | | | 0 | | `verts`, `vertCount` |
| `NK_ShapeType_Sphere` | centre | | rayon | | |
| `NK_ShapeType_Capsule_3D` | extrémité A | extrémité B | rayon | | |
| `NK_ShapeType_Box_3D` | centre | demi-côtés | | | `orientation` (identité : alignée) |
| `NK_ShapeType_Cylinder_3D` | centre | axe unitaire | rayon | demi-hauteur | |
| `NK_ShapeType_Cone_3D` | centre de la base | axe unitaire (vers la pointe) | rayon de base | hauteur | |
| `NK_ShapeType_Triangle_3D`, `NK_ShapeType_Convex_3D` | | | 0 | | `verts`, `vertCount` |
| `NK_ShapeType_Plane_3D` | un point du plan | normale unitaire | 0 | | |
| `NK_ShapeType_Trimesh_3D` | | | 0 | | `verts`, `vertCount`, `indices`, `indexCount` |
| `NK_ShapeType_Heightfield_3D` | coin (x, z) le plus petit ; y s'ajoute aux hauteurs | (pas en x, 0, pas en z) | 0 | | `heights`, `rows` (le long de Z), `cols` (le long de X) |
| `NK_ShapeType_Compound` | décalage des enfants | | 0 | | `children`, `childCount` |

Les tableaux pointés (`verts`, `indices`, `heights`, `children`) n'appartiennent pas à la forme : l'appelant (le corps,
la ressource) les garde vivants tant que la forme sert. Le champ de hauteur est relu à chaque test, sans cache : on
peut le déformer en place (un sable que les roues creusent).

## Membres

### `Polygon2D`

Les sommets sont attendus dans le sens trigonométrique. Le test polygone contre polygone (`NkCollidePolygons2D`) remet
lui-même les sommets dans ce sens, mais il ne lit que les 8 premiers.

### `Heightfield3D`

Le rayon contre un champ de hauteur (`NkRayHeightfield3D`, exact depuis le 25/11/2026, monde ouvert étape 2).
Jusque-là, le rayon du monde lisait un champ de hauteur comme SA BOÎTE ENGLOBANTE (« concave non géré, boîte ») :
toute roue touchait le sommet le plus haut de la carte, et la voiture flottait.

La surface est celle du contact (`NkConvexVsHeightfield3D`), au triangle près : deux triangles par cellule,
{P00, P10, P11} là où fx >= fz et {P00, P11, P01} là où fz >= fx, séparés par la diagonale P00-P11 (fx et fz sont la
position dans la cellule, de 0 à 1).

Le parcours : les cellules traversées, en 2D dans le plan XZ, dans l'ordre du rayon (Amanatides et Woo, 1987). Le
premier zéro trouvé est donc le plus proche : on s'arrête là. Dans une cellule, « hauteur du rayon moins hauteur de la
surface » est affine par morceaux le long du rayon (deux morceaux au plus, coupés par la diagonale) : sa racine se
calcule, sans itération. Deux cellules voisines partagent leur borne en t et la surface est continue : un rayon posé
sur une arête ou un sommet ne passe pas entre deux triangles.

Les bornes en t de chaque cellule sont RECALCULÉES depuis l'indice (pas additionnées) : aucune dérive sur 4 000
cellules. Les coordonnées sont prises relativement au coin du champ, pour garder la précision loin de l'origine.

Contrat gardé : le tableau est RELU à chaque appel, comme pour le contact (`NkTerrainSable` déforme les hauteurs en
place) ; aucun cache. Double face, comme `NkRayTriangle3D` : un rayon parti sous la surface la touche en remontant, et
la normale regarde le rayon. `u` et `v` du résultat ne sont pas remplis.

Pour la contre-épreuve des bancs, `NkUseLegacyHeightfieldRay(true)` remet l'ancien chemin (la boîte englobante).

### `Plane3D`

Le plan est un demi-espace plein : le solide est du côté opposé à la normale, là où `dot(n, x - point) <= 0`.
