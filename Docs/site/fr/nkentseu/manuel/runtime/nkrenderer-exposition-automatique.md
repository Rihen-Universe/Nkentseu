---
titre: NKRenderer : l'exposition automatique et les captures reproductibles
resume: Comment la passe PP_AutoExposure mesure la scène et adapte l'exposition, ses réglages dans NkPostConfig, l'amorçage sur une texture noire, et ce qu'il faut pour qu'une capture donne la même image d'une course à l'autre (NK_AUTOEXP_PAS et un nombre d'images fixe).
ordre: 54
cles: nkrenderer nkpostconfig exposition automatique autoexposure luminance adaptation hysteresis tolerance amorcage capture reproductible banc taa gigue pas fixe
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Ce que fait la passe

La passe `PP_AutoExposure` (`NKRenderer/Tools/PostProcess/NkPostProcessExposure.cpp`, `RunAutoExposure`) lit 256 points de
l'image HDR, pondérés vers le centre, et en tire la luminance moyenne logarithmique. Elle l'écrit dans une cible de 1 x 1
pixel. Deux cibles se relaient d'une image à l'autre : on écrit dans l'une, on lit l'autre, qui garde la valeur de
l'image d'avant. La valeur avance vers la mesure comme l'œil qui s'habitue : à chaque image elle fait la part
`1 - exp(-dt x vitesse)` du chemin. Le rendu des tons choisit ensuite l'exposition qui ramène cette moyenne sur la clé
(`autoExposureKey`, le gris moyen 0,18).

## Les réglages, dans NkPostConfig

| Champ | Défaut | Rôle |
| --- | --- | --- |
| `autoExposureStrength` | `0` | 0 : pas d'exposition automatique ; 1 : elle remplace l'exposition de l'utilisateur |
| `autoExposureKey` | `0,18` | la luminance visée |
| `autoExposureSpeed` | `2` | la vitesse d'adaptation, par seconde (2 : 63 % du chemin en une demi-seconde) |
| `autoExposureMinLuma`, `autoExposureMaxLuma` | `0,002`, `8` | les bornes de la luminance mesurée |
| `autoExposureMinExp`, `autoExposureMaxExp` | `0,05`, `40` | les bornes de l'exposition qui en sort |
| `autoExposureToleranceIL`, `autoExposureArretIL` | `0`, `0,05` | l'hystérésis : l'exposition ne repart que si la mesure s'écarte de plus de la tolérance, puis va jusqu'à moins de l'arrêt (en IL). 0 : l'adaptation continue. Noge pose 0,25 et 0,05 |

Les variables `NK_AUTOEXP=<0..1>`, `NK_AUTOEXP_SPEED=<v>` et `NK_AUTOEXP_TOLERANCE=<IL>` restent des outils de mesure :
posées, elles l'emportent sur la configuration.

## L'amorçage lit un zéro

À la toute première image, la cible qu'on lit n'a encore jamais été rendue : son contenu n'est pas défini. Depuis le
02/12/2026, la passe y lie la texture noire des ressources. La valeur lue vaut donc 0, et le nuanceur reconnaît
l'amorçage : il prend directement la mesure de l'image. Avant, il partait de ce qui traînait dans la mémoire. Sur les
rendus mesurés (NKCraft sur quatre dorsaux, PV3DE, NogeDemo sans TAA), l'image reste identique au bit. La variable
`NK_AUTOEXP_AMORCAGE_MUTATION=1` remet l'ancienne liaison : c'est la contre-épreuve du banc.

## Une capture reproductible

L'adaptation suit le temps réel qui sépare deux images. Pour un jeu, c'est voulu. Pour un banc ou une capture, deux
courses doivent pourtant donner la même image. La variable `NK_AUTOEXP_PAS=<secondes>` fait avancer l'adaptation d'un pas
fixe à chaque image (par exemple `0.0166667`, une image à 60 Hz), quel que soit le rythme réel. Absente, rien ne change.

Ce pas fixe est nécessaire, mais il ne suffit pas toujours. Mesure du 02/12/2026 sur `NogeDemo --capture` : même avec
`NK_AUTOEXP_PAS`, et même sans exposition automatique, l'image change d'une course à l'autre. Elle tombe dans une petite
famille d'images qui reviennent. La cause est la gigue du TAA : sa phase avance d'une position à chaque image, sur un
cycle de 8 (`NkRender3D`, suite de Halton). Or NogeDemo capture après 3 secondes de temps réel, donc après un nombre
d'images qui varie. Le TAA coupé (`NK_NOGE_TAA=0`), trois courses donnent la même image au bit. Pour une capture
reproductible avec le TAA, il faut donc les deux : capturer après un nombre d'images fixe, et poser `NK_AUTOEXP_PAS`.

## Dans un programme

Les champs se posent dans la `NkPostConfig` que l'application passe à `NkRenderer::SetPostConfig`. Passer
`autoExposureStrength` de 0 à une valeur positive ajoute la passe au graphe (le graphe se reconstruit à l'image
suivante) ; les autres champs se lisent à chaque image.
