---
classe: NkFontSizeCache
---
# NkFontSizeCache

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une police à plusieurs tailles dans le même atlas : chaque taille nouvelle s'ajoute, puis l'atlas se reconstruit.

## Description

Le cache attache une police (un fichier) à un [[NkFontAtlas]] que tu possèdes. Une taille déjà présente (à 0,25 px
près) se rend tout de suite. Une taille nouvelle s'ajoute à l'atlas, mais `GetFont` rend `nullptr` cette fois-là : il
faut appeler `BuildAtlasIfNeeded`, renvoyer la texture à la carte graphique (`NeedsGpuUpload`, puis
`ClearGpuUploadFlag`), et redemander la taille.

Pas à pas, avec les vrais noms :

```cpp
NkFontAtlas atlas;
NkFontSizeCache cache;
cache.Init(&atlas, "Resources/Fonts/Roboto-Regular.ttf");

NkFont *f18 = cache.GetFont(18.f);   // nullptr : la taille vient d'être ajoutée
cache.BuildAtlasIfNeeded();          // l'atlas se reconstruit
if (cache.NeedsGpuUpload()) {
    // renvoyer atlas à la carte graphique (GetTexDataAsRGBA32), puis :
    cache.ClearGpuUploadFlag();
}
f18 = cache.GetFont(18.f);           // la police, servie par le cache
```

Une police à pixels voit sa taille calée sur un multiple de sa taille native ([[NkFontDetector]]).

### Limite

L'atlas garde seize polices au plus et n'en retire jamais. Quand le cache évince une taille (la moins récemment
servie, au-delà de seize), la police reste dans l'atlas : après seize tailles ajoutées, une taille nouvelle n'a plus
de place et `GetFont` rend `nullptr`.

### Texte d'origine, gardé

L'en-tête portait cet exemple, qui cite `NeedsAtlasRebuild` et `ClearRebuildFlag` (qui n'existent pas ; ce sont
`NeedsGpuUpload` et `ClearGpuUploadFlag`) et suppose que `GetFont` rend la police dès le premier appel :

```cpp
NkFontSizeCache cache;
cache.Init(&atlas, "Roboto-Regular.ttf");

// Première fois : rastérise 18px et rebuild l'atlas
NkFont* f18 = cache.GetFont(18.f);

// Deuxième fois : retourne depuis le cache, pas de rebuild
NkFont* f18b = cache.GetFont(18.f);

// Nouvelle taille : rebuild
NkFont* f24 = cache.GetFont(24.f);
if (cache.NeedsAtlasRebuild()) {
    // Re-upload la texture GPU
    UploadAtlasToGPU(cache.GetAtlas());
    cache.ClearRebuildFlag();
}
```
