---
classe: NkSegment
---
# NkSegment

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un segment en 2D, entre deux points A et B.

## Description

`NkSegment` garde deux points en `float32` : A, l'origine, et B, l'extrémité. Il sert aux tests de collision en 2D
(projection sur un axe) et aux mesures (longueur). Les deux segments sont égaux (`==`) si leurs deux points le sont,
dans le même ordre.

## Membres

### `union`

Les deux extrémités, sous trois formes : `points[2]` (des `NkVector2f`), `x1, y1, x2, y2`, et le tableau `ptr[4]`.

### `NkSegment#1`

Crée le segment nul : A et B en (0, 0).

### `NkSegment#2`

Crée le segment de `startPoint` (A) à `endPoint` (B).

### `NkSegment#3`

Crée le segment de A(startX, startY) à B(endX, endY).

### `NkSegment#4`

Copie un segment.

### `operator=`

Copie un segment.

### `Project`

L'ombre du segment sur un axe : l'intervalle des projections de A et de B sur `axisDirection` (normalisé pour
toi). Sert au test des axes séparateurs : deux formes ne se touchent pas si leurs ombres sur un axe ne se
chevauchent pas.

### `Length`

La longueur du segment : la distance de A à B.

### `Len`

Le même calcul que `Length`.

### `Equivalent`

Dit si les deux segments sont égaux, ou s'ils ont exactement la même longueur, même placés ailleurs. Ce n'est
pas un test de position.

### `ToString`

Le texte du segment, sous la forme `NkSegment[A(x1, y1); B(x2, y2)]`.
