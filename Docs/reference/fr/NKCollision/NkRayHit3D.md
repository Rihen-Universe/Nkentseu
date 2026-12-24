---
classe: NkRayHit3D
---
# NkRayHit3D

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Ce qu'un rayon 3D a touché : la distance, le point, la normale, le corps, et sur un triangle les coordonnées
barycentriques du point touché.

## Description

Les tests de rayon de NKCollision (`NkRaySphere`, `NkRayOBB3D`, `NkRayTriangle3D`, `NkRayHeightfield3D`...) et les
requêtes de [[NkWorld]] (`Raycast3D`, `ShapeCast`, `SweepBody`) remplissent cette structure. `t` est une distance le
long de la direction du rayon, que l'on suppose unitaire.

## Membres

### `u`

Les coordonnées barycentriques du point touché sont `u` et `v`. `NkRayTriangle3D` les calcule de toute façon pour
rejeter les rayons qui passent hors du triangle : il les rend au lieu de les jeter.

Elles servent à retrouver n'importe quel attribut de sommet au point touché, par interpolation. Le plus demandé est la
coordonnée de texture :

```text
uv = (1 - u - v) * uv0 + u * uv1 + v * uv2
```

C'est ce qui permet de poser une interface sur une surface quelconque : on convertit le point touché en pixels de la
texture, et le clic devient une position dans le panneau. Sur les volumes (sphère, boîte, capsule), `u` et `v` restent
à zéro : la notion n'a pas de sens hors d'un triangle.

### `v`

La deuxième coordonnée barycentrique, celle du troisième sommet. Voir `u`.

### `triangleIndex`

L'indice du triangle touché, quand l'appelant parcourt un maillage. `NkRayTriangle3D` ne le connaît pas (il ne reçoit
que trois sommets) : c'est la boucle appelante qui le pose. Il vaut `kNoTriangle` tant que personne ne l'a rempli ;
aucune fonction de NKCollision ne le remplit aujourd'hui.
