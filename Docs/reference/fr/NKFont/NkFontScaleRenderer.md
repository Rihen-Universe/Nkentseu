---
classe: NkFontScaleRenderer
---
# NkFontScaleRenderer

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Du texte à n'importe quelle taille sans reconstruire l'atlas : une police de référence, mise à l'échelle.

## Description

Tu rasterises une seule fois une grande taille de référence (par exemple 64 px), puis tu calcules les quads avec un
facteur d'échelle : `ComputeScale(64, 24)` vaut 0,375. Le résultat reste net quand on réduit, flou quand on agrandit.
Pour un texte net à toute taille, l'atlas sait produire un champ de distance (`NkFontAtlas::sdfMode`, à dessiner avec
le shader `kNkFontFragSDF`).

### Textes d'origine, gardés

L'en-tête disait : « Pour un rendu parfait à toute taille, il faudrait implémenter SDF (Signed Distance Fields) — voir
NkFontSdf.h (futur). » Le mode SDF existe depuis (dans NkFontAtlas ; NkFontSdf.h n'a pas été créé).

Il portait aussi cet exemple, qui cite `atlas.GetFont` et `NkFontScaleRenderer::DrawText2D`, qui n'existent pas :

```cpp
// Référence : fonte rastérisée à 64px
NkFont* fontRef = atlas.GetFont(64.f);

// Affichage à 24px par scale
float scale = 24.f / 64.f;
NkFontScaleRenderer::DrawText2D(renderer, fontRef, "Hello", px, py, scale, ...);
```
