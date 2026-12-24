---
classe: NkFontAtlas
---
# NkFontAtlas

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une texture qui réunit les glyphes de plusieurs polices et tailles, prête à envoyer à la carte graphique.

## Description

Tu ajoutes une ou plusieurs polices (`AddFontFromFile`, `AddFontFromMemory`, `AddFontFromMemoryOwned`), puis tu appelles
`Build` : l'atlas rasterise tous les glyphes demandés dans une seule image. Tu lis cette image avec
`GetTexDataAsAlpha8` ou `GetTexDataAsRGBA32`, tu l'envoies à ta carte graphique, et tu ranges l'identifiant de ta
texture dans `texID`. Chaque [[NkFont]] rendue par l'atlas donne ensuite, pour chaque caractère, son quad et ses
coordonnées de texture.

L'atlas possède ses polices : elles vivent jusqu'à `Clear` ou jusqu'à la destruction de l'atlas. Un seul fil à la fois
rasterise (le verrou `nkfont::NkFontLock`), mais un atlas ne se partage pas entre fils sans ton propre verrou.

### Pourquoi l'atlas n'est pas une NKIResource

`NKIResource` (NKStream/NKIResource.h) modélise « un fichier, un état » (NkImage, NkAudioSample...). Un `NkFontAtlas`
est au contraire fait pour plusieurs ressources : `AddFontFromFile` et `AddFontFromMemory` s'appellent N fois pour
empiler plusieurs polices et tailles dans la même texture, puis `Build` rasterise l'ensemble. Forcer `NKIResource` avec
un seul `LoadFromFile` imposerait des défauts arbitraires (taille en pixels, plage de glyphes) et perdrait cet usage.

[[NkFont]] (la police produite) ne se suffit pas à elle-même : elle est détenue par son `containerAtlas`, qui lit le
fichier TTF et fournit les glyphes et la texture. Une `NkFont` seule ne « se charge » pas.

Pour le cas simple « charge cette police en mémoire et fais-moi une texture », utilise directement `AddFontFromFile`
puis `Build`, ou une enveloppe côté rendu (par exemple `renderer::NkFont` de NKCanvas). Décision du 29/05/2026.

## Membres

### `texAdjustedHeight`

(09/12/2026) Vrai : la texture n'a que la hauteur des rangées utilisées, au lieu d'un carré. Les glyphes sont les
mêmes ; seule la place inutilisée disparaît (un carré de 4096 x 4096 pour les quinze polices du Markdown de NKCode
coûtait 67 Mo de mémoire graphique chacun). Faux (défaut) : le carré d'avant, à l'identique.
