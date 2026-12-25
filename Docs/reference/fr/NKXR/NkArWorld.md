---
classe: NkArWorld
---
# NkArWorld

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

Un monde fondé par le premier marqueur vu, étendu par les suivants, où la caméra se situe et où les objets posés restent.

## Description

Le MONDE de l'AR : un repère commun, stable, indépendant de la caméra. Les objets y sont posés une fois et y restent, la caméra peut se déplacer, sortir, revenir : elle les retrouve à leur place.

### Le principe, sans SLAM

Une pose de marqueur seule dit « où est le marqueur PAR RAPPORT À L'OBJECTIF ». C'est insuffisant : si la caméra bouge, cette pose change alors que le marqueur n'a pas bougé. On inverse donc le raisonnement. Le PREMIER marqueur vu définit l'origine du monde. Voir un marqueur connu donne alors la pose de la CAMÉRA dans ce monde, et non l'inverse. Les objets, eux, sont rangés en coordonnées de MONDE : ils ne dépendent plus de ce que voit l'objectif à cet instant. Quand un marqueur INCONNU apparaît en même temps qu'un marqueur connu, on déduit sa place dans le monde et on l'ajoute à la carte. De proche en proche, la pièce entière devient repérable : on peut se déplacer d'un marqueur à l'autre, de planète en planète, sans jamais perdre la scène.

Ce que cela permet (et que le mode ancre simple ne permettait pas) :

- décoration d'intérieur : un meuble posé reste à SA place dans la pièce ;
- se déplacer autour d'une scène et la retrouver au retour ;
- caméra virtuelle de cinéma : la prise de vue réelle et la scène virtuelle partagent un même repère, donc les deux tiennent ensemble.

La limite, dite franchement : entre deux marqueurs visibles, la pose de la caméra n'est plus mesurée, on garde la dernière connue. Combler ces trous demande une centrale inertielle (étage 3, Android) puis du SLAM (recherche). Autrement dit : ce module rend le monde PERSISTANT, pas le suivi CONTINU.
