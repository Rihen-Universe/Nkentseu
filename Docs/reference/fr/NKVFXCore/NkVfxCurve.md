---
classe: NkVfxCurve
---
# NkVfxCurve

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une valeur réelle qui change sur la vie d'une particule : des clés (instant, valeur) et une interpolation.

## Description

Un émetteur porte trois courbes : `speedCurve` multiplie la vitesse, `rotationCurve` donne l'angle (en radians) et
`sizeCurve` multiplie la taille. Leur cousin [[NkVfxGradient]] fait la même chose pour la couleur RGBA, alpha compris.
NKVFXCore porte ses propres courbes : il ne dépend de rien de graphique ni d'animation.

L'instant `t` est l'âge RELATIF de la particule : 0 à sa naissance, 1 à sa mort. Trois interpolations
([[NkVfxInterpolation]]) :

- **palier** : la valeur de la clé de gauche, jusqu'à la clé suivante ;
- **linéaire** : une droite entre deux clés ;
- **lisse** : smoothstep entre deux clés ; les tangentes sont nulles aux clés et la courbe reste entre ses deux clés
  (aucun dépassement).

Avant la première clé, la courbe vaut la première clé ; après la dernière, la dernière. Une clé est atteinte AU BIT :
l'instant d'une clé ouvre son segment, où la valeur part de la clé elle-même.

Une courbe VALIDE a de 1 à `NK_VFX_KEYS_MAX` clés, d'instants dans [0, 1] strictement croissants
([[NkVfxCurveValid]]). Le format refuse une courbe invalide, à la lecture et à l'écriture. Évaluer une courbe sans clé
rend 0.

Dans le texte `.nkvfx` : `courbeTaille mode=lisse cles=0:1,0.4:1.8,1:0` ou `degrade mode=lineaire
cles=0:FFF0A0FF,1:6E140000` (instant:valeur, séparés par des virgules). Banc : `tests/test_curve.cpp` (critères C1 à
C6).

## Membres

### `present`

Faux : le module est absent, l'émetteur se comporte comme sans courbe (au bit près) et le texte n'a pas de ligne.
