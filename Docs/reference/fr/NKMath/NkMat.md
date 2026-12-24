<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkMat.h

Explications détaillées sorties des commentaires de `NkMat.h` (les commentaires gardent le court).

## `DecomposeTRS`

Suppose une matrice affine sans shear/projection (cas transforms).
Indispensable pour interpoler des transforms (slerp la rotation
plutôt que lerp les 16 éléments, qui déforme la rotation).

## `TransformVector`

⚠️ REPAREE LE 2026-09-13. Le corps rendait `(*this) * NkVec4T(v, 0)`,
donc un NkVec4T, la ou la signature promet un NkVec3T : erreur de type
franche. Elle a dormi parce que TransformVector est un MODELE -- tant
que personne ne l'INSTANCIE, le corps n'est pas verifie. Trois sites
l'avaient contournee sans la corriger, chacun en recopiant sa propre
version (NkGLTFLoader.cpp:179 « conversion ambigue », Demo3DMannequin.cpp:86
« NE COMPILE PAS », et la sonde VEHICULE de Demo3D). Le correctif est
`.xyz()`, comme TransformPoint juste au-dessus. Une INSTANCIATION vit
desormais dans NkSystemsRevivalTest : sans elle, la panne se reperdrait
au prochain appelant au lieu de rougir ici.

## `RotationX`

  | 0  cos  -sin 0 |  <- M[1][1]=cos, M[1][2]=-sin
  | 0  sin  cos  0 |  <- M[2][1]=sin,  M[2][2]=cos
  | 0  0    0    1 |
En storage column-major : mat[col][row] = M[row][col]. Donc
  mat[1][2] = M[2][1] = +sin
  mat[2][1] = M[1][2] = -sin
L'ancienne version inversait les deux signes (matrice transposee
= rotation -angle au lieu de +angle).

