---
classe: NkVfxLightGroup
---
# NkVfxLightGroup

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un groupe de braises devenu une seule lumière : au barycentre de leur énergie, de la somme de leur énergie.

## Description

`NkVfxLightGroup` sort de [[NkVfxGroupEmissions]], l'un des trois calculs purs du noyau 2D des effets (avec la
distorsion de chaleur, [[NkVfxDistortionOffset]], et le ruban, [[NkVfxBuildRibbon]]). Ces calculs n'ont aucun hôte :
ni scène, ni ECS, ni liste de dessin, ni GPU ; NKCore et NKMath seulement. Un dessin léger sur CPU comme NKVFX sur GPU
s'en servent.

**Pourquoi regrouper.** Des centaines de braises ne peuvent pas être des centaines de lumières : une carte de lumière
n'en garde que quelques dizaines. On les regroupe par cellules carrées : un groupe donne une lumière, placée au
barycentre de l'énergie de ses braises, d'énergie la somme des leurs.

**Rien ne s'éteint en silence.** L'énergie est CONSERVÉE même quand le plafond de groupes mord : le groupe écarté
rejoint le groupe gardé le plus proche (une braise ne s'éteint pas parce qu'un compteur est plein).
[[NkVfxGroupingStats]] compte les braises retenues, les groupes rendus, fusionnés et débordés.

**Déterministe.** Même entrée, mêmes octets : l'ordre des groupes est celui des cellules, pas celui de l'arrivée des
points. Aucune allocation : le travail tient dans des tableaux de taille fixe et la sortie vient de l'appelant.

La distorsion de chaleur est un champ de déplacement borné dans un rectangle, EXACTEMENT nul sur son bord (fondu
smoothstep), qui monte avec le temps ; le noyau ne sait pas ce qu'on déplace (sommets, UV ou pixels). Le ruban
transforme une polyligne et des demi-largeurs en deux bords, onglets bornés ; les points confondus sont sautés (aucun
NaN). Banc : `tests/test_kernel.cpp` (critères N1 à N7).

## Membres

### `weight`

`r + g + b` : c'est elle qui ordonne les groupes quand le plafond mord (les plus lourds sont gardés).
