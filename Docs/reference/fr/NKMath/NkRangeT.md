---
classe: NkRangeT
---
# NkRangeT

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un intervalle de valeurs entre une borne basse et une borne haute : une durée, une plage de hasard, une zone sur un axe.

## Description

`NkRangeT<T>` garde deux bornes, toujours dans l'ordre : la basse, puis la haute. Prends un nom court : `NkRange` (ou
`NkRangeFloat`) pour des `float32`, `NkRangeDouble`, `NkRangeInt` et `NkRangeUInt`.

Il sert à tester si une valeur est dedans (`Contains`), à la ramener dedans (`Clamp`), à combiner deux intervalles
(`Intersect`, `Union`) et à tirer un nombre au hasard dedans avec [[NkRandom]].

## Membres

### `NkRangeT#1`

Crée l'intervalle [0, 0].

### `NkRangeT#2`

Crée l'intervalle entre deux bornes, dans n'importe quel ordre : `NkRange(5.0f, 2.0f)` donne [2, 5].

### `NkRangeT#3`

Copie un intervalle.

### `operator=`

Copie un intervalle.

### `GetMin`

La borne basse.

### `GetMax`

La borne haute.

### `SetMin`

Change la borne basse. Si elle dépasse la borne haute, les deux bornes s'échangent.

### `SetMax`

Change la borne haute. Si elle passe sous la borne basse, les deux bornes s'échangent.

### `Length`

La longueur : max - min.

### `Len`

Le même calcul que `Length`.

### `Center`

Le milieu : (min + max) / 2. Avec des entiers, la division arrondit vers zéro.

### `IsEmpty`

Dit si l'intervalle a une longueur nulle (min égal à max). Il contient alors encore une valeur.

### `Contains#1`

Dit si la valeur est dans l'intervalle, bornes comprises.

### `Contains#2`

Dit si l'autre intervalle tient tout entier dans celui-ci.

### `Overlaps`

Dit si les deux intervalles se touchent ou se chevauchent (un seul point commun suffit).

### `Clamp`

Ramène la valeur dans l'intervalle : sous min, rend min ; au-dessus de max, rend max.

### `Shift`

Décale l'intervalle entier : ajoute `delta` aux deux bornes.

### `Expand`

Agrandit l'intervalle de `margin` de chaque côté. Une marge négative le rétrécit ; plus grande que la moitié de la
longueur, elle inverse les bornes.

### `Intersect`

La partie commune aux deux intervalles. S'ils ne se chevauchent pas, le résultat est l'écart entre eux (les bornes
sont remises dans l'ordre) : vérifie `Overlaps` d'abord.

### `Union`

Le plus petit intervalle qui contient les deux, trou compris s'ils ne se touchent pas.

### `Hull`

Le même calcul que `Union`.

### `Split`

Coupe l'intervalle en deux à `cutPoint` : [min, cutPoint] et [cutPoint, max]. Si `cutPoint` est dehors, les deux
sorties reçoivent une copie de l'intervalle.

### `operator==`

Dit si les deux bornes sont exactement égales (sans tolérance, même pour des flottants).

### `operator!=`

L'inverse de `operator==`.

### `ToString`

Le texte de l'intervalle, sous la forme `[min, max]`.
