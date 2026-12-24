---
titre: NKVFX : des braises 3D aux lumières de la scène
resume: Des centaines de braises ne peuvent pas être des centaines de lumières. NkVfxLumieresDesBraises les regroupe sur le plan horizontal par le noyau sans hôte de NKVFXCore ; chaque groupe devient une lumière ponctuelle, l'énergie est conservée, et rien ne disparaît sans être compté.
ordre: 82
versions: dev
cles: nkvfx lumieres emises braises regroupement cellule plan energie conservee bilan plafond nkvfxcore noyau hauteur
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Le problème

Un feu jette des centaines de braises ; le renderer ne peut pas porter des centaines de lumières. Depuis le 10/12/2026,
NKVFX les **regroupe** : c'est le premier usage de NKVFXCore par NKVFX.

## Comment ça marche

`NkVfxLumieresDesBraises` reçoit des braises (`NkVfxEmission3D` : position, y vers le haut, et énergie, c'est-à-dire
couleur linéaire × intensité × alpha) et une taille de cellule.

1. Le plan horizontal (x, z) de la scène devient le plan (x, y) du noyau sans hôte : `vfx::NkVfxRegrouperEmissions`,
   le même calcul que le dessin léger 2D, regroupe les braises par cellules carrées de `cellule`.
2. Chaque groupe devient **une** lumière ponctuelle (`NkVfxLumiere3D`), au barycentre de l'énergie de ses braises sur
   le plan, avec la somme de leur énergie et leur nombre (`nb`, fusions comprises).
3. Quand le plafond de lumières mord, l'énergie est **conservée** : le noyau verse un groupe écarté dans le plus proche
   gardé.

Les lumières sortent rangées par cellule (z puis x). La fonction rend leur nombre.

## La hauteur

Toutes les lumières d'un appel prennent la **même** hauteur : la moyenne des hauteurs des braises, pondérée par leur
énergie. Un appel, c'est un émetteur, un feu : ses braises sont à peu près au même niveau. Une braise sans énergie (ou
d'énergie NaN), ou de hauteur NaN, n'entre pas dans cette moyenne, comme elle n'entre pas dans les groupes. La hauteur
**par groupe** viendra avec la 3D du noyau : ce n'est pas un oubli, c'est une limite nommée.

## Rien ne disparaît sans être compté

Le calcul est déterministe et n'alloue rien : au plus `NK_VFX_BRAISES_3D_MAX` (1 024) braises lues par appel, le
tampon de conversion tenant sur la pile, et au plus `NK_VFX_LUMIERES_3D_MAX` (64) lumières rendues. Le bilan
(`NkVfxBilanLumieres3D`) compte tout :

| Champ | Ce qu'il compte |
| --- | --- |
| `braises` | les braises retenues par le noyau (énergie > 0) |
| `refusees` | les braises au-delà de `NK_VFX_BRAISES_3D_MAX`, non lues |
| `lumieres` | les lumières rendues |
| `fusionnees` | les groupes écartés par le plafond, versés dans le plus proche gardé |
| `debordees` | les braises tombées hors du travail du noyau (trop de cellules) |

## Le banc

`NKVFX/tests/test_lumieres_emises.cpp` (critères L1 à L4). Deux contre-épreuves vivent dans le `.cpp`, par la variable
`NK_WS_MUTATION` de tous les bancs : `vfx-lumieres-axes` échange x et z en sortie (L2 doit rougir) ;
`vfx-lumieres-hauteur` retire le poids de l'énergie dans la hauteur moyenne (L3 doit rougir).
