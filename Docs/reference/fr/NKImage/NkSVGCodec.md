---
classe: NkSVGCodec
---
# NkSVGCodec

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

`NkSVGCodec` lit un fichier SVG et le rastérise en une `NkImage` RGBA32, sans bibliothèque
externe. `NkSVGImage` garde la forme vectorielle pour la rastériser autant de fois que tu veux,
à toute taille, et `NkSVGShapeView` te donne les contours de chaque forme (maillage 3D,
collision, extrusion).

## Description

### Deux façons de lire un SVG

- **En un appel** : `NkSVGCodec::Decode` ou `NkSVGCodec::DecodeFromFile` lisent, rastérisent
  et libèrent tout ; tu reçois seulement l'image.
- **En gardant le vectoriel** : `NkSVGImage::LoadFromFile` ou `NkSVGImage::LoadFromMemory`
  rendent un objet du tas. Après l'analyse, le SVG est rangé comme une liste de formes
  (chemins, styles, transformations). Chaque `Rasterize(W, H)` repart de ces formes : aucune
  perte, quelle que soit la taille.

`NkSVGImage` est une ressource du tas EXPLICITE : tu la rends par `Free()`, jamais par
`delete`. Les images rastérisées, elles, sont des valeurs qui se libèrent toutes seules.

```cpp
// Déplacé depuis le bandeau de NkSVGCodec.h (« Usage typique »).
NkSVGImage* svg = NkSVGImage::LoadFromFile("logo.svg");
if (svg) {
    NkImage img100  = svg->Rasterize(100, 50);    // petite
    NkImage img2000 = svg->Rasterize(2000, 1000); // grande
    // ... img100 et img2000 se libèrent par leur destructeur ...
    svg->Free();   // NkSVGImage reste une ressource du tas explicite
}
```

### La taille de sortie

- `Rasterize(0, 0)` : taille naturelle (attributs `width` et `height` du `<svg>`, sinon la
  `viewBox`, sinon 800 × 600).
- Un seul côté à 0 : il est déduit des proportions de la `viewBox`.
- Les deux côtés donnés : la `viewBox` est **étirée** sur chaque axe, sans garder ses
  proportions. Pour garder les proportions, donne un seul côté.

### Le texte et la source de glyphes

NKImage ne dépend pas de NKFont : qui ne veut que décoder un PNG ne paie pas les polices
embarquées (Bare, le Web). L'application qui veut du texte SVG injecte une source, une fois, au
démarrage :

```cpp
// Déplacé depuis NkSVGCodec.h (bloc « LA SOURCE DE GLYPHES PAR DEFAUT »).
static NkFontGlyphSource glyphes;              // NKFont
NkSVGCodec::SetDefaultGlyphSource(&glyphes);
```

Sans source, tout `<text>` est sauté et NOMMÉ dans la liste des choses sautées. Ce réglage est
global et sans verrou : fais-le avant de décoder depuis d'autres fils.

### Ce qui est sauté se dit

Tout ce que le décodeur ne rend pas (élément inconnu, attribut non honoré, mode de fusion autre
que multiply ou screen) est journalisé une fois et rangé : `SkippedCount()` dit combien,
`SkippedAt(i)` dit quoi. Zéro veut dire que tout ce que portait le fichier a été lu.

La liste « Pas supporté » du bandeau de `NkSVGCodec.h` date de la réécriture du 19/05/2026. Le
code traite depuis, au moins en partie, `<use>`, `<symbol>`, `<style>`, `<clipPath>`, `<mask>`
et `<pattern>`. Pour un fichier donné, la vérité est ce que disent `SkippedCount()` et
`SkippedAt()`.

### L'écriture enrobe un PNG

Depuis le 25/12/2026, `NkSVGCodec::Encode` et `NkSVGCodec::EncodeToFile` sont écrits (avant, ils
rendaient toujours `false`). L'image est encodée en PNG, sans perte, puis enrobée dans un
`<image href="data:image/png;base64,...">` de même taille : ce n'est pas une vectorisation. Une
image en flottants passe d'abord en RGBA32 ou RGB24 par `NkImage::Convert`, qui ne lit pas encore
les flottants (défaut noté le 25/12/2026) : une telle image sort fausse tant que la conversion n'est pas
corrigée. Le document se relit par `Decode` à la même taille ; ses pixels peuvent différer un peu, le
rendu de `<image>` rééchantillonne.

### Les formes et la triangulation

`NkSVGImage::GetShape(i)` rend une `NkSVGShapeView`, sans copie : ses pointeurs vivent jusqu'au
`Free()` de l'image. Les coordonnées sont en espace SVG, transformations des groupes déjà
appliquées, avant la mise à l'échelle de la `viewBox`.

`Triangulate` découpe chaque contour par oreilles (ear clipping) ; les trous ne sont pas encore
gérés. `TriangulateAll` met toutes les formes remplies dans un seul maillage, avec une couleur
par triangle rangée `R | G << 8 | B << 16 | A << 24`. L'alpha vaut
`fill.a × opacity × fill-opacity` ; les canaux R, G et B ne sont pas prémultipliés.

## Membres

### `NkSVGImage::Rasterize`

Rastérise à la taille demandée (règles plus haut). Image invalide en cas d'échec.

### `NkSVGImage::Free`

Libère les formes et l'objet. Après l'appel, le pointeur, les vues et les noms obtenus de cet
objet ne sont plus utilisables.

### `NkSVGCodec::SetDefaultGlyphSource`

Source de glyphes par défaut pour les `<text>` ; non possédée, elle doit vivre tant qu'on
décode.
