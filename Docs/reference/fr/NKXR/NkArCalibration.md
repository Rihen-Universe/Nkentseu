---
classe: NkArCalibration
---
# NkArCalibration

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

La géométrie de l'objectif (focales, centre optique) mesurée sur une planche de marqueurs filmée sous plusieurs angles.

## Description

Mesurer la GÉOMÉTRIE RÉELLE de l'objectif, au lieu de la supposer.

### Pourquoi ce fichier existe

Jusqu'ici la chaîne AR devinait la focale à partir d'un champ de vision « probablement 60° ». Cette supposition se paie partout : la distance annoncée est fausse de plusieurs pour cent, la perspective ne colle pas à l'image, et l'inclinaison des objets pivote, ce que Rihen résume d'un « l'orientation et la perspective ne sont pas vraiment top ». Aucun filtrage ne rattrape une focale fausse : il faut la MESURER.

### La méthode, et pourquoi celle-ci

On montre à la caméra une planche PLANE dont on connaît la géométrie, sous plusieurs angles. Chaque vue donne une homographie entre le plan de la planche et l'image ; deux contraintes s'en déduisent sur la matrice de l'objectif, et trois vues suffisent à la résoudre (méthode de Zhang).

La planche est faite de NOS marqueurs, à positions connues, pas d'un damier. Deux raisons : le détecteur de marqueurs existe déjà et il est éprouvé, et surtout chaque marqueur porte son IDENTITÉ, donc on sait quel coin est lequel même si la planche est partiellement visible ou tournée. Un damier, lui, exige de retrouver l'ordre des coins, un problème de plus, sans rapport avec ce qu'on cherche.

### Ce que la calibration NE fait PAS

elle ne corrige pas la DISTORSION de l'objectif (les lignes droites qui s'incurvent près des bords). C'est un second chantier ; sur un téléphone moderne à champ modéré, elle reste sous le pour cent au centre de l'image, là où on regarde un marqueur.

## Membres

### `SetAssumeCenteredPrincipalPoint`

Supposer le centre optique au milieu de l'image n'est pas un renoncement, c'est le bon compromis. Avec une planche
plane et une poignée d'angles, le centre optique est de loin le paramètre le plus mal contraint : mesuré sur le
téléphone de Rihen, il sortait à -186 pixels pour une image large de 720, une valeur qui n'a aucun sens physique et qui
empoisonne la pose. Un capteur de téléphone est centré à quelques pour cent près ; supposer le centre coûte donc bien
moins que de le deviner mal. À rouvrir le jour où l'on saura recueillir vingt vues franchement inclinées.
