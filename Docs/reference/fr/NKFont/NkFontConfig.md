---
classe: NkFontConfig
---
# NkFontConfig

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Les réglages d'une police à ajouter dans un atlas : ses octets, sa taille, ses glyphes et la façon de les rasteriser.

## Description

Tu remplis un `NkFontConfig`, puis tu le passes à [[NkFontAtlas]] (`AddFontFromFile`, `AddFontFromMemory`). Chaque
champ a une valeur par défaut qui donne l'atlas d'avant, à l'identique : tu ne changes que ce dont tu as besoin.

Les réglages de netteté (`subpixelH`, `coverageGamma`, `sharp`, `verticalSnapping`, `stemSnapping`,
`coverageContrast`) ont été ajoutés en novembre 2026 pour le texte de NKCode et de NKGui. Leur histoire est ci-dessous,
champ par champ ; elle était écrite avant dans l'en-tête `NKFont/NkFont.h`.

## Membres

### `subpixelH`

(19/11/2026) Position sous le pixel. Vrai (avec `oversampleH >= 2`) : chaque glyphe est rasterisé à `oversampleH` fois
la résolution horizontale, puis filtré par une boîte d'UN pixel écran ; chaque texel vaut alors la couverture d'un pixel
décalé de `1 / oversampleH`. Un texte peut se poser à une position fractionnaire (NkGuiDrawList ne cale plus x au pixel
pour une telle face) avec ses avances EXACTES : l'écart entre deux lettres ne varie plus d'un pixel selon l'arrondi
(à 12 px, « Diffic ile a rrivent »). Faux (défaut) : l'atlas d'avant, à l'identique.

### `contourPx`

(19/11/2026) Contour par distance. Plus grand que 0 : chaque glyphe est remplacé par le glyphe DILATÉ de `contourPx`
pixels écran : `alpha = max(couverture, clamp(contourPx + 0,5 - d))`, où `d` est la distance du centre du texel au tracé
vectoriel du glyphe. On obtient un bord anticrénelé sur un pixel, rond, sans marche, en UN quad par glyphe ; le cadre
du glyphe s'élargit d'autant (`x0`, `y0`, `x1`, `y1`). 0 (défaut) : le glyphe lui-même.

### `coverageGamma`

(27/11/2026, la netteté du texte) La courbe de couverture : chaque texel `a` devient `255 (a / 255)^(1 / coverageGamma)`
après la rasterisation (et après `rasterizerMultiply`). Plus grand que 1 : le bord anticrénelé s'épaissit (un texte
clair sur fond sombre, mélangé dans l'espace de l'écran, paraît sinon maigre et flou). 1 (défaut) : l'atlas d'avant, à
l'identique.

### `sharp`

(27/11/2026) Le texte net : UN texel par pixel (`oversampleH = 1`), que le choix « optimal » du détecteur
(`NkFontDetector::ApplyOptimalConfig`, deux texels pour une police vectorielle) ne remplace pas. Sans effet avec
`subpixelH`. Faux (défaut) : l'atlas d'avant, à l'identique.

### `verticalSnapping`

(27/11/2026, la netteté du texte) Le calage vertical sur la grille des pixels (ce que fait le hinting de Windows) :
avant la rasterisation, le contour de chaque glyphe est déformé, par morceaux linéaires en y, pour que la ligne de
base, la hauteur d'x, la hauteur des capitales, les montantes et les descendantes tombent sur des rangées ENTIÈRES de
texels (les dépassements des lettres rondes sont arrondis à part : nuls aux petites tailles). Le haut d'un « n » ou
d'un « H » devient une rangée pleine au lieu d'une rangée grise. Les avances, l'ascendant et la ligne ne changent pas.
Sans effet avec `contourPx` ou un atlas SDF. Faux (défaut) : l'atlas d'avant, à l'identique.

### `stemSnapping`

(27/11/2026) Les hampes sur la grille : les fûts verticaux de chaque glyphe (lus sur sa forme : segments presque
verticaux, flancs des rondes) tombent sur des colonnes ENTIÈRES, d'une largeur entière (au moins une) ; le reste du
glyphe suit, linéaire entre eux ; l'avance ne change pas. Un « l » de 1,3 px devient une colonne pleine au lieu de deux
grises. Seulement à un texel par pixel (`oversampleH = 1`, sans `subpixelH`), sans contour ni SDF. Faux (défaut) :
l'atlas d'avant, à l'identique.

### `coverageContrast`

(27/11/2026) Le contraste de couverture, `k` dans [0, 1] : après la courbe (`coverageGamma`), chaque texel `c` devient
`(1 - k) c + k c² (3 - 2 c)` (la courbe en S) : les gris faibles du bord baissent, les forts montent ; un bord reste
anticrénelé, mais franc (Windows, en niveaux de gris, rend presque en deux tons aux petites tailles). 0 (défaut) :
aucun, l'atlas d'avant à l'identique.
