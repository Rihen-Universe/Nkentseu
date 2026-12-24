---
classe: NkWorld
---
# NkWorld

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Le monde de collision : il garde des corps, trouve à chaque pas les paires qui se touchent, dit lesquelles entrent,
restent ou sortent, et répond aux requêtes (rayons, chevauchement, balayage d'une forme ou d'un corps).

## Description

Un corps ([[NkBody]]) porte une forme ([[NkShape]]), un identifiant et deux filtres. `AddBody` copie la forme et
l'inscrit dans la phase large, un [[NkDbvh]] persistant : chaque corps y a une feuille, mise à jour par `SetShape`.
Les tableaux qu'une forme désigne (sommets, indices, hauteurs) restent à l'appelant et doivent vivre aussi longtemps
que le corps.

Le monde mêle la 2D et la 3D : un corps est l'un ou l'autre selon sa forme, et une paire mixte 2D/3D n'est jamais
testée. Les formes 2D sont tenues dans le DBVH en tranches fines autour de z = 0.

`Step` fait, dans l'ordre :

1. la phase large : pour chaque corps actif, les feuilles du DBVH que sa boîte touche ; chaque paire n'est vue
   qu'une fois, depuis le plus petit identifiant ;
2. les filtres : `layer`/`mask` dans les deux sens, puis `filterLayer`/`filterMask` dans les deux sens, puis la
   liste des paires ignorées (`IgnorePair`), puis les boîtes serrées ;
3. la phase étroite, qui remplit le manifold (normale du plus petit identifiant vers l'autre) ;
4. les événements : une paire absente au pas précédent donne une entrée, une paire déjà présente un séjour ; une
   paire du pas précédent qui ne se touche plus donne une sortie.

Une zone de détection (`trigger`) est une paire comme les autres pour `Step` : c'est la physique au-dessus qui ne
la résout pas. Le rayon 2D peut l'ignorer (`ignoreTriggers`).

Aucune méthode n'est protégée contre l'accès de plusieurs fils d'exécution : l'appelant sérialise les écritures
avec tout le reste.

## Membres

### `GetPreviousManifold`

Rend le manifold gardé à la fin du DERNIER `Step`. Entre deux pas, c'est donc celui que donne `Pairs()` : pour s'en
servir comme manifold « précédent » (démarrage à chaud du solveur, points rapprochés par leur `id`), il faut le lire
avant le pas suivant.

### `Raycast2D`

Exact depuis le 29/09/2026 pour toutes les formes 2D (le calcul vit dans `NkColRay2D.h`), parcouru par le DBVH, et
`hit.bodyId` est rempli. Avant cette date, seul le cercle était exact : la boîte, la capsule, le polygone… étaient
touchés sur leur boîte ENGLOBANTE, et un rayon passait « dans » le coin vide d'une boîte tournée. L'ancien calcul
reste, tel quel, sous `Raycast2DBoxes` (cercle exact, autres formes sur leur boîte, sans DBVH, sans `bodyId`).

La surcharge à `ignoreTriggers` et `ignoreBodyId` répond à « qu'y a-t-il sous mes pieds, à part moi » ; celle à
`filterMask` (04/12/2026) ne voit en plus que les corps dont le second filtre est dans ce masque (les calques
d'entités d'Unkeny).

### `Raycast3D`

Exact pour la sphère, la boîte orientée, le plan, le triangle, le maillage de triangles (le plus proche), le champ
de hauteur (depuis le 25/11/2026) et toute forme convexe (lancer GJK). Une autre forme non convexe est touchée sur
sa boîte englobante. `NkUseLegacyHeightfieldRay(true)` remet le champ de hauteur sur l'ancien chemin (sa boîte),
pour la contre-épreuve des bancs seulement.

### `ShapeCast` et `SweepBody`

Les deux poussent une forme convexe le long d'une direction et rendent le premier contact avec un corps convexe 3D
(`hit.t` = distance avant l'impact). `ShapeCast` prend une forme libre et parcourt tous les corps, filtrés par la
boîte balayée ; `SweepBody` balaie un corps du monde, interroge le DBVH sur la boîte balayée, s'écarte lui-même et
respecte les paires ignorées. La physique au-dessus borne alors le déplacement à `hit.t` : un corps rapide ne passe
plus à travers un mur mince.

## Histoire

La première version de la phase large balayait toutes les paires (O(n²)) avec une marge ; le DBVH persistant l'a
remplacée. Le second filtre (`filterLayer`, `filterMask`) date du 04/12/2026 : par défaut tout passe, rien ne
change pour qui ne s'en sert pas.
