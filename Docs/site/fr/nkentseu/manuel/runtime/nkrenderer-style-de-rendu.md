---
titre: NKRenderer : le style de rendu (réaliste, dessiné, personnalisé) et la main sur les lumières
resume: Un style par scène. Réaliste garde la courbe de film ACES, au bit près. Dessiné sort la couleur de la scène telle quelle, pour que la palette d'un toon arrive à l'écran sans être éclaircie. Personnalisé laisse choisir la courbe (ACES, neutre, Reinhard, aucune), l'exposition, le contraste et la saturation. Un matériau dessiné peut garder ses couleurs exactes dans une scène réaliste. Les couleurs et intensités du soleil, de l'ambiance et de chaque lumière.
ordre: 54
cles: nkrenderer style rendu realiste dessine toon cartoon personnalise courbe tons tonemap aces neutre khronos reinhard exposition contraste saturation palette couleurs exactes soleil ambiance ciel sol lumiere couleur intensite nkcraft
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Pourquoi un style

Une image passe toujours par une **courbe de tons** avant l'écran : elle ramène la lumière de la scène (qui peut valoir
bien plus que 1) dans les 256 niveaux d'un pixel. NKRenderer employait une seule courbe pour tout, celle de film ACES.
Elle est belle sur une scène réaliste, mais elle **éclaircit une palette dessinée** : la feuille `#8BC53D` d'un arbre
cartoon sortait en `(165, 210, 59)`, plus pâle que son sprite. Tu choisis donc le style de ta scène.

| Style | Ce qui arrive à la couleur de la scène |
| --- | --- |
| **Réaliste** (le défaut) | La chaîne d'avant, au bit près : exposition, halo, SSAO, courbe ACES, saturation si l'étalonnage est actif. |
| **Dessiné** | Elle sort **telle quelle**, bornée à [0, 1] et encodée en sRGB exact : la palette d'un toon arrive à l'écran. Ni courbe, ni exposition, ni halo, ni SSAO, ni saturation, ni table, ni vignette, ni grain. |
| **Personnalisé** | La courbe que tu choisis, ton exposition, ton contraste et ta saturation ; halo, SSAO, table, vignette et grain comme tu les as réglés. |

Les courbes du Personnalisé :

- **ACES** : la courbe de film, contrastée, qui écrase doucement les lumières fortes.
- **Neutre** : la courbe « PBR Neutral » de Khronos. Les couleurs de base restent intactes jusqu'à 0,76, puis elles sont
  compressées sans changer de teinte. Bonne pour montrer un produit ou une palette avec un peu de lumière forte.
- **Reinhard** : `x / (1 + x)`, douce, sans pied.
- **Aucune** : la couleur bornée à [0, 1]. Ce que tu mets dans la scène est ce que tu vois, tant que rien ne dépasse 1.

Le **contraste** agit en échelle logarithmique autour du gris moyen 0,18, sur la luminance, sans changer les rapports
entre les canaux (une couleur ne change pas de teinte). La **saturation** rapproche ou éloigne chaque canal de la
luminance (0 : niveaux de gris).

## En C++

```cpp fragment
renderer::NkPostConfig pp = rendu->GetConfig().postProcess;
pp.styleRendu = renderer::NkStyleRendu::NK_StyleRendu_Dessine;      // ou _REALISTE, _PERSONNALISE
// pour le Personnalisé :
pp.courbe     = renderer::NkOperateurTons::NK_OperateurTons_Neutre;         // _ACES, _REINHARD, _AUCUNE
pp.exposure   = 1.3f;
pp.contrast   = 1.15f;
pp.saturation = 1.2f;
rendu->SetPostConfig(pp);   // pris en compte à l'image suivante, sans reconstruire le graphe
```

Revenir au Réaliste rend l'image d'avant au bit près, quels que soient les réglages posés entre-temps : le style décide
seulement de la fin de la chaîne (`pp_tonemap`), il n'efface aucun réglage enregistré.

## Des couleurs exactes pour un seul matériau

Dans une scène réaliste, un personnage ou un arbre dessiné peut garder sa palette exacte :

```cpp fragment
NkMaterial *arbre = NkMaterial::Create(materiaux, NkMaterialType::NK_MaterialType_Toon);
arbre->SetToonPalette(seuils, couleurs, 4);
arbre->SetCouleursExactes(true);   // ses aplats sortent tels quels, le reste de l'image garde ACES
```

Comment c'est fait, et pourquoi : le toon de ce matériau écrit sa couverture **plus 1** dans le canal alpha de l'image
HDR ; la passe des tons reconnaît ces pixels (alpha au-dessus de 1,5) et les sort bruts, puis rend la couverture
d'origine. On n'a pas choisi de « pré-compenser » la couleur (lui appliquer l'inverse d'ACES dans le matériau) : elle
dépendrait de l'exposition réellement appliquée, que l'exposition automatique calcule sur la carte, et le halo ou le
SSAO s'y ajouteraient encore. On n'a pas non plus ajouté un masque à part : il aurait fallu une texture de plus dans
la passe des tons, sur les quatre dorsaux. Le drapeau est exact quelle que soit la courbe et ne coûte aucune cible.
Limites : seulement un toon **à palette** et **opaque** ; le trait d'encre de ce matériau, lui, passe par la courbe ;
avec le **TAA**, l'option ne passe pas (le TAA réécrit l'alpha de l'image HDR) : le style Dessiné, lui, marche.

## La main sur les lumières

Ce qui existe et fonctionne :

| Lumière | Couleur | Intensité | Où |
| --- | --- | --- | --- |
| Chaque lumière (`NkLightDesc`) | `color` | `intensity`, et `exposure` (en diaphragmes) | NKCraft : la lumière sélectionnée ; `temperatureK` donne une couleur de corps noir |
| Le soleil | celle de sa lumière directionnelle | son `intensity` | Le **disque** et le ciel physique : `NkSkyParams::sunColor`, `sunIntensity` |
| L'ambiance | `NkRender3D::SetIBLColor` | `NkRender3D::SetIBLStrength` | NKCraft : Ambiance (intensité, couleur) |
| Ciel et sol de l'ambiance | dégradé haut, horizon, sol | | NKCraft : le ciel d'environnement (`Demo3DHostSetEnvSky`) ; le ciel physique a son sol (`ground`) |

Attention : les champs `ambientColor` et `ambientIntensity` de `NkSceneContext` ne sont lus par personne ; utilise
`SetIBLColor` et `SetIBLStrength`.

Mesuré par le banc `NkRenduDessineProbe` (style Personnalisé, courbe aucune, sortie ramenée en linéaire) : un soleil de
couleur (1 ; 0,5 ; 0,25) donne des rapports vert / rouge et bleu / rouge de 0,5 et 0,25 ; une ambiance
(0,3 ; 0,6 ; 1) donne les mêmes rapports sur une surface grise ; deux fois la puissance donne deux fois la lumière ;
des murs clairs (albédo 0,8) renvoient plus de lumière que des murs sombres (0,3) : 0,0869 contre 0,0329 ; sans
lumière ni ambiance, l'image est noire.

Attention, matériau PBR : à l'écran, sa couleur vient de l'appel de dessin (`NkDrawCall3D::tint`, multiplié par la
texture d'albédo), sa rugosité et son métal de `NkDrawCall3D::roughness` et `::metallic`. `SetAlbedo`,
`SetRoughness` et `SetMetallic` sur un matériau PBR ne servent qu'au traceur de chemins : poser 0,8 ou 0,3 par
`SetAlbedo` rend la même image. Le toon, lui, lit bien la couleur de son matériau.

Ce qui manque : sans environnement chargé, l'ambiance est **uniforme** (une seule couleur, pas de ciel au-dessus et de
sol au-dessous) ; le style vaut pour toute la scène, pas encore par caméra.

## Dans NKCraft

Propriétés, groupe **Style de rendu** : Style (Réaliste, Dessiné, Personnalisé) ; en Personnalisé, Courbe, Contraste et
Saturation. L'exposition est celle du groupe de rendu. L'étalonnage (groupe suivant) s'ajoute par-dessus.

## Ce que le banc vérifie

`NkRenduDessineProbe` (sans fenêtre, DX11 et OpenGL) : en Dessiné, chaque couleur de la palette de l'arbre sort à
1/255 près (écart mesuré : 0) ; avec `SetCouleursExactes` dans une scène réaliste, pareil, et le reste de l'image ne
change pas d'un bit ; revenir au Réaliste rend l'image d'avant au bit ; chaque courbe et chaque réglage du
Personnalisé suivent leur formule à 2/255 près. Contre-épreuves : `NK_RD2_MUTATION=courbe_ignoree` et
`contraste_ignore` font rougir le banc ; `NK_RD_MUTATION=sans_exacte` rougit les couleurs exactes,
`lumiere_ignoree` la couleur du soleil, `albedo_par_instance` les murs clairs.
