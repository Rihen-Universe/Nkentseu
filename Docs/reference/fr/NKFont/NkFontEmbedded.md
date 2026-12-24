---
classe: NkFontEmbedded
---
# NkFontEmbedded

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Dix polices rangées compressées dans le binaire : une police sans fichier à côté du programme.

## Description

`AddToAtlas(atlas, id, taille)` décompresse la police, choisit ses réglages avec [[NkFontDetector]] et l'ajoute à un
[[NkFontAtlas]], qui garde les octets. Tu appelles ensuite `atlas.Build()`. Sans taille (0), une police à pixels prend
sa taille native (13 px pour ProggyClean) et une police vectorielle 18 px.

Les dix polices : ProggyClean et ProggyTiny (à pixels, licence MIT), DroidSans, Karla, Roboto, Cousine,
SourceCodePro, DroidSerif, DejaVuSansMono, Inter. Toutes ont leurs données dans ce binaire (24/12/2026). La police
par défaut est ProggyClean.

`DecompressData` rend les octets TTF d'une police pour un autre usage (NkFontGlyphSource s'en sert) : tu les rends
par `FreeDecompressedData`.

L'exemple compilé est `Docs/exemples/Runtime/NKFont/premier_atlas.cpp`.

### Textes d'origine, gardés

Exemple de l'en-tête pour NkFontEmbedded :

```cpp
// Charge une police embarquée dans l'atlas
NkFont* font = NkFontEmbedded::AddToAtlas(atlas, NkEmbeddedFontId::NK_EmbeddedFontId_Proggy_Clean, 13.f);
atlas.Build();

// Vérifie la disponibilité
if (NkFontEmbedded::IsAvailable(NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Sans)) {
    NkFont* sans = NkFontEmbedded::AddToAtlas(atlas, NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Sans, 18.f);
}
```

Exemple de l'en-tête pour NkFontEmbedder (la fonction écrit aujourd'hui des octets non compressés) :

```cpp
// Génère Roboto_data.h depuis le fichier TTF
NkFontEmbedder::GenerateHeader("Resources/Fonts/Roboto-Regular.ttf",
                               "Roboto",
                               "NKFont/Embedded/Roboto_data.h");
```
