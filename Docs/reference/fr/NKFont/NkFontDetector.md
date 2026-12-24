---
classe: NkFontDetector
---
# NkFontDetector

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Reconnaît si une police est faite de pixels (bitmap) ou de courbes (vectorielle), et en tire les réglages d'un atlas.

## Description

`Analyze` regarde un échantillon de caractères ASCII (ou ceux que tu donnes) et compte ceux dont le contour a au moins
une courbe de Bézier. Moins de 10 % : la police est rangée `Bitmap` (un texel par pixel, glyphes posés sur des pixels
entiers, filtre au plus proche voisin) ; sinon `Vector` (deux texels par pixel en largeur, filtre linéaire). Une police
CFF est rangée `NK_FontKind_Vector_Cff` sans examen.

`ApplyOptimalConfig` recopie ces réglages dans un [[NkFontConfig]] ; `SnapSize` cale la taille d'une police bitmap sur
un multiple entier de sa taille native.

L'exemple compilé est `Docs/exemples/Runtime/NKFont/premier_atlas.cpp`.

### Textes d'origine, gardés

L'en-tête portait cet exemple, qui cite une fonction `MakeOptimalConfig` qui n'existe pas (la vraie est
`ApplyOptimalConfig`, qui remplit une configuration au lieu d'en rendre une) :

```cpp
NkFontProfile profile = NkFontDetector::Analyze(&faceInfo);
NkFontConfig cfg = NkFontDetector::MakeOptimalConfig(profile, 18.f);
NkFont* font = atlas.AddFontFromFile("myfont.ttf", 18.f, &cfg);
```

`NkFontKind::NK_FontKind_Vector_Cff` portait cette limite, qui n'est plus vraie depuis le 06/10/2026 (NkFontCff.h exécute les
subroutines) : « Police vectorielle OTF/CFF Type 2 (contours décodés via l'interpréteur charstring de
NkFontParser.cpp). Limitation connue : callsubr/callgsubr ne sont pas exécutés (subroutines locales/globales non
résolues) — voir NKFont/ROADMAP.md, section « CFF — état réel ». »
