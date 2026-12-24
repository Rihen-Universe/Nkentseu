<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkQuat.h

Explications détaillées sorties des commentaires de `NkQuat.h` (les commentaires gardent le court).

## `Right`

`Forward() = +Z` et `Up() = +Y` IMPOSENT `Right() = −X` : dans un
repère direct, un observateur qui regarde +Z avec +Y en haut a sa
droite en −X. Une convention est UN choix ; il y en avait DEUX qui
s'excluaient dans le même fichier.

L'autorité est le rendu : `NkCamera3D::GetRight()` (NkCamera.cpp:203)
calcule `cross(forward, up)`. C'est ce que l'utilisateur VOIT.
Coût du défaut : les flèches gauche/droite de la voiture étaient
inversées à l'écran, et aucun des neuf bancs ne pouvait le voir — ils
partent tous d'une consigne de braquage DÉJÀ SIGNÉE. Mesure : produit
scalaire entre cet axe et celui de la caméra = **−1,0000**.

⚠️ CONSÉQUENCE À CONNAÎTRE : le triplet ORDONNÉ (Right, Up, Forward)
est INDIRECT (déterminant −1), comme dans la convention « droite /
haut / avant » à la DirectX. Ce n'est pas une contradiction : la base
du MONDE (X, Y, Z) reste directe. Qui attend `cross(Right, Up) =
Forward` obtiendra `−Forward` ; les identités vraies sont cycliques
dans l'ordre (Forward, Up, Right) et le banc NkSystemsRevivalTest les
vérifie sur des orientations QUELCONQUES, pas seulement à l'identité.

