<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkProjectedGrid.h

Explications détaillées sorties des commentaires de `NkProjectedGrid.h` (les commentaires gardent le court).

## `NkVertexInRange`

LES DEUX CONDITIONS BORNENT L'ÉTENDUE, et aucune n'est un réglage.
1. RATER LE PLAN : au-dessus de l'horizon, le rayon ne rencontre rien —
   un sommet posé là n'est pas imprécis, il n'existe pas.
2. TROP LOIN : près de l'horizon, la déprojection est quasi singulière et
   quelques centièmes de NDC valent des milliers de kilomètres au sol.
   Mesuré : sans cette borne, l'empreinte atteignait 1,1·10¹³ m² — onze
   millions de km² pour un océan qu'on regarde à 2 km — et 92 % des
   sommets tombaient hors champ. La borne n'est pas choisie à l'œil : on
   ne maille pas plus loin que le point d'eau le plus lointain que le
   tronc de vue du RENDU atteint réellement.

## `NkWaterViewMargin`

le retrait continu : un booléen ne peut que sauter au franchissement, une
marge signée permet de rabattre d'une quantité qui tend vers zéro au seuil.
On garde la meilleure des trois hauteurs : c'est celle qui décide si la
houle peut rendre ce point visible.

## `NkProjectedGridBuild`

Un parametre qu'on peut donner ne se devine pas.

⚠️ LA PROJECTION ET LA VUE SONT DEMANDÉES SÉPARÉMENT, et non leur produit.
Ce n'est pas de la cosmétique : la caméra de portée doit réutiliser la
PROJECTION du rendu (même ouverture, même rapport d'image, mêmes plans)
avec une AUTRE orientation. Un produit déjà fait ne se défait pas, et le
re-factoriser à coups d'inversions serait payer pour reconstituer ce que
l'appelant tient déjà dans la main.

## `NkProjectedGridVertex`

Rend faux quand le rayon de ce sommet ne rencontre pas le plan (il regarde
au-dessus de l'horizon) — un cas RÉEL au bord supérieur de l'écran, et qui
se dit au lieu de rendre un point à mille kilomètres.

