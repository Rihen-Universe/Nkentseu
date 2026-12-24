---
classe: NkVfxPreviewPoint
---
# NkVfxPreviewPoint

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un point de l'aperçu d'un effet : ce que peint la carte de l'effet dans le navigateur de contenu.

## Description

La carte d'un effet dans le navigateur de contenu montre l'effet LUI-MÊME, pas une icône générique.
[[NkVfxSnapshot]] calcule ce qu'elle peint, sans hôte ni dessin : les particules d'un système à un instant de leur
régime établi.

**En forme close.** Aucune simulation pas à pas, aucun état : chaque particule reçoit un âge réparti sur sa vie, une
position tirée de la zone, une vitesse tirée de la direction et de la dispersion, puis le mouvement exact sous gravité
et frein ; la taille et la couleur suivent la vie (début, milieu, fin). C'est assez pour reconnaître un feu d'une fumée
ou d'une pluie sur 64 pixels.

**La répartition.** Les points se partagent entre émetteurs selon leur régime (débit x vie moyenne, plus la rafale,
borné par leur plafond), réduit d'un même facteur si le total dépasse `max` ou le plafond du système ; un émetteur qui
émet a toujours au moins un point.

**Déterministe et sans allocation.** Même système, mêmes octets : le tirage vient des graines du système et de
l'émetteur. La sortie est fournie par l'appelant ; rien n'est gardé d'un appel à l'autre.

Le même fichier donne le résumé en clair de la carte ([[NkVfxDescribe]] : « 2 émetteurs · traînée, lumière ») et
l'effet que « Nouvel effet » écrit ([[NkVfxNewEffect]]). Repère : y vers le haut. Banc : `tests/test_preview.cpp`
(critères A1 à A5).

## Membres

### `shape`

La valeur de [[NkVfxShape]] de son émetteur, rangée sur un octet.
