<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkBuoyancy.h

Explications détaillées sorties des commentaires de `NkBuoyancy.h` (les commentaires gardent le court).

## `NkBuoyancyEquilibriumSphere`

⚠️ CE QUE CETTE FONCTION EST : un OUTIL, pas un attendu de témoin. Un banc
qui s'en servirait pour fabriquer son attendu comparerait la bibliothèque à
elle-même. L'énoncé indépendant est « V_immerge = masse / densite_eau »,
qui vient d'Archimède ; le banc pose CET énoncé et résout lui-même.
V est strictement croissant en c sur [-r, r] (sa dérivée pi(r^2-c^2) est
positive), donc la bissection converge sans ambiguïté.
Rend faux si le corps est plus dense que l'eau : il n'y a PAS d'équilibre,
et rendre `c = r` en silence serait affirmer qu'il flotte au ras.

