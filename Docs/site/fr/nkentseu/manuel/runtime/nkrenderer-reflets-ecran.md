---
titre: NKRenderer : les reflets dans l'écran, sur chaque dorsal
resume: Ce que font les reflets dans l'écran de NKRenderer (une passe à part, à demi-résolution), comment tu les allumes, leurs réglages, et ce qu'il a fallu pour qu'ils tournent sous OpenGL, DX11 et DX12 comme sous Vulkan.
ordre: 50
cles: nkrenderer reflets écran ssr dorsal vulkan opengl dx11 dx12 metal variables bindings
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## À quoi ils servent

Un sol ciré, une vitre, un métal reflètent ce qui les entoure. Les sondes et la carte d'environnement donnent un reflet
flou et lointain ; les reflets dans l'écran ajoutent ce que la caméra voit déjà : la baie vitrée dans le parquet, le
meuble dans le carrelage. Ils ne voient que ce qui est à l'écran : hors de l'écran, le rendu retombe sur les sondes.

## Comment ils travaillent

La passe tourne une fois par pixel, à demi-résolution, après le dessin de la scène :

1. `SsrPrep` copie l'image et sa profondeur linéaire ; `SsrNiv1` à `SsrNiv3` en font une pyramide.
2. `SsrTrace` marche le rayon réfléchi dans cette image (la normale et la rugosité viennent d'une seconde sortie de la
   passe Geometry).
3. `SsrResolve` reconstruit le reflet à pleine taille et le mélange à son historique ; `SsrStore` le garde.
4. À l'image suivante, la variante `PBRSsrP` du nuanceur PBR lit ce reflet (`Include/NkSsrLire.glsli`) : le fragment se
   reprojette dans l'image précédente et prend le reflet du pixel qu'elle voyait. Le prix : une image de retard.

## Les allumer

Sous Vulkan et sous DX11, la configuration suffit (`postProcess.ssr`, que posent `ForFilm`, `ForArchviz` et les
paliers `NK_ULTRA` et `NK_CINEMATIC`), ou la variable `NK_SSR=1`. DX11 les a par défaut depuis le 02/12/2026 : son
reflet s'écarte de celui de Vulkan de 1 % du signal. Sous OpenGL et DX12, ils ne s'allument encore que par `NK_SSR=1` :
OpenGL passera au défaut quand son écart descendra sous 2 % (il est de 2,3 % depuis le correctif du feuillage, 7 % avant), DX12 quand il sera mesuré. `NK_SSR=0` les
coupe partout. Le rendu différé ne les a pas. Metal n'est pas encore éprouvé : `NkSsrDorsalPossible` le refuse.

Une application qui ne demande pas les reflets (PV3DE, par exemple) ne change pas : hors Vulkan, les quatre textures du
reflet ne s'ajoutent au jeu global que si les reflets sont actifs (`NkRender3D::DemandeLiaisonsSsr`, appelé par
`NkRendererImpl` avant `NkRender3D::Init`).

## Les basculer en cours de route

D'ordinaire, les reflets se décident à la création du renderer : changer `postProcess.ssr` ensuite ne fait rien. Si ton
application veut une case qui les allume et les éteint, crée le renderer avec `postProcess.ssrBasculable = true`. Un
`SetPostConfig` avec un autre `ssr` les bascule alors à l'image suivante (`FlushGraphRebuilds`, avant la scène) : le
renderer attend la fin du GPU, pose ou retire la variante `PBRSsrP`, recrée les pipelines de la passe Geometry et ceux
des matériaux, puis reconstruit le graphe. La scène (maillages, matériaux, textures), la caméra et les autres réglages
restent. `RefletsEcranActifs()` te dit tout de suite s'ils seront calculés : sous OpenGL et DX12, la demande seule ne
les allume pas (il faut `NK_SSR=1`), et ta case peut le dire.

Ce que coûte la réserve : sous DX11, les quatre textures du reflet entrent dans le jeu global dès la création (sous
Vulkan, elles y sont toujours). Case décochée, l'image reste identique au bit à celle d'avant.

Dans NKCraft, c'est la case « Reflets d'écran » des réglages de rendu, sous l'occlusion ambiante : décochée par défaut,
enregistrée avec la scène (objet `reflets` du bloc `rendu` ; une scène sans cet objet les a éteints). Cocher ou
décocher affiche un court message ; `NK_SSR=1` ou `NK_SSR=0` l'emportent toujours sur la case.

| Variable | Défaut | Effet |
| --- | --- | --- |
| `NK_SSR` | (la configuration) | `1` les allume, `0` les coupe |
| `NK_SSR_EPAISSEUR` | 0,2 | l'épaisseur supposée d'un objet (m) |
| `NK_SSR_DISTANCE` | 30 | la longueur maximale du rayon (m) |
| `NK_SSR_SONDE` | 0 | `1` montre le reflet seul, `2` sa confiance |
| `NK_SSR_POIDS` | 0,2 | le poids de l'image courante dans l'historique |
| `NK_SSR_SIGNE` | 1 | `-1` retourne la convention de l'écran (une contre-épreuve de banc, jamais un réglage) |

## Le sens de l'écran

Pour passer d'un point de l'écran à son pixel, les nuanceurs reçoivent un signe dans `ssrParams.y` :
pixelY = (0,5 - 0,5 x signe x ndc.y) x hauteur. Il vaut +1 sur les quatre dorsaux : sous OpenGL aussi, la géométrie est
retournée à la compilation des nuanceurs (`flip_vert_y`), si bien que les cibles de la scène sont dans le même sens que
sous Vulkan. Seul le ciel, dessiné par une passe plein écran qui n'est pas retournée, a le signe -1 sous OpenGL
(`NkRender3D::SigneYEcran()`). Le banc l'a montré : avec -1 sous OpenGL, le reflet seul s'écartait de celui de Vulkan
de 44 % de son signal ; avec +1, de 7 %.

## Pourquoi ils ne tournaient que sous Vulkan

Le reflet se lit par quatre textures du jeu global, aux bindings 32 à 35. Vulkan a de vrais jeux de descripteurs ; les
autres dorsaux les imitent, et leurs tableaux s'arrêtaient à 32 : OpenGL rangeait les liaisons par numéro dans un
tableau de 32, DX11 gardait 32 entrées pour un jeu qui en compte 35, DX12 ne déclarait que `t0` à `t31` et `s0` à `s31`
dans sa signature racine. Ces tableaux vont maintenant jusqu'à 40, et une liaison au-delà est ignorée au lieu d'écrire
hors du tableau.

## Ce que le banc mesure

Le séjour de la maison (1920 x 1080), 32 images accumulées, sans lissage temporel :

| Dorsal | Contraste des reflets, sans / avec | Écart du reflet seul à Vulkan |
| --- | --- | --- |
| Vulkan | 1,248 / 1,471 | (la référence ; signal 13,8) |
| OpenGL | 1,246 / 1,469 | 0,31 (2,3 % du signal ; 1,03, soit 7 %, avant le correctif du feuillage du 02/12) |
| DX11 | 1,253 / 1,457 | 0,15 (1 % du signal) |
| DX12 | non mesuré | démarre depuis le 02/12 avec DXC (voir « NKRHI : DX12 et le compilateur DXC ») |

Sans `NK_SSR`, les images d'OpenGL et de DX11 sont identiques au bit à celles d'avant ; sous Vulkan, l'image avec les
reflets aussi.
