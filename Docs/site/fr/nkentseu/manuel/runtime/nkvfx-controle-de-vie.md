---
titre: NKVFX : le contrôle de vie, « ça s'exécute » et pas seulement « ça s'enregistre »
resume: NkMeasureLiveness chronomètre un tick opaque à deux résolutions, en alternant, et rend le rapport des médianes. Un système vivant suit sa complexité (près de 4 quand on double les deux côtés d'une grille) ; un système qui n'enregistre que le paramètre reste près de 1.
ordre: 81
versions: dev
cles: nkvfx controle de vie liveness tick resolution rapport mediane chronometre banc sonde declare honore
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Le défaut maison, et le seul témoin qui le sépare

Plusieurs fois dans ce dépôt, un paramètre **déclaré** n'était pas **honoré** : un système enregistré que rien
n'exécutait, une valeur écrite que personne ne lisait. Un compteur d'appels ne le voit pas : il compte des intentions.
Un seul témoin sépare les deux :

> Si le temps par image ne bouge pas quand tu doubles la résolution, le système ne tourne pas.

`NkVfxLiveness.h` mesure exactement cela, pour **n'importe quel** hôte : le producteur nu dans un banc, ou un monde ECS
entier dans une sonde. Il ne connaît pas ce qu'il chronomètre : tu lui donnes un tick opaque (`NkLivenessTick`) et
deux résolutions.

## Ce qu'il rend, et ce qu'il ne rend pas

`NkMeasureLiveness` rend un **rapport** (temps à haute résolution sur temps à basse résolution), jamais un seuil
absolu en millisecondes : une machine chargée ou une construction Debug lente déplacent les deux mesures ensemble, pas
leur rapport.

- Les deux résolutions sont **alternées** à chaque échantillon (A, B, A, B…), pour que la dérive de fréquence du
  processeur frappe les deux de la même manière.
- C'est la **médiane** qui est retenue, pas la moyenne : une interruption du système d'exploitation ne fait pas mentir
  une médiane.
- Un tick de chauffe à chaque résolution précède la mesure : le premier appel paie ses défauts de cache et ne doit pas
  peser.
- Au plus 32 échantillons ; un `ticksPerSample` nul vaut 1 ; un tick nul ou zéro échantillon rend un rapport vide
  (`samples = 0`, `ratio = 0`).

Pour une grille de (cols+1)(rows+1) sommets, doubler `cols` **et** `rows` quadruple le travail : un tick vivant rend
un rapport proche de 4, un tick qui n'enregistre que le paramètre un rapport proche de 1. Le seuil de jugement
t'appartient : toi seul connais la complexité de ce que tu mesures.

## Un en-tête qui compile seul

L'en-tête inclut `NKMath/NkFunctions.h`, qui définit `NK_FORCE_INLINE`. Sans cette inclusion, un programme qui
n'incluait **que** `NkVfxLiveness.h` ne compilait pas (relevé le 21/10/2026 par l'épreuve des kits). Le banc
`NKVFX/tests/test_entete_liveness.cpp` le garde.
