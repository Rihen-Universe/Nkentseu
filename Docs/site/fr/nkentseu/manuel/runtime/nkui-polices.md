---
titre: NKUI : les polices, par NKFont ou par un chargeur de l'application
resume: NkUIFontBridge remplit l'atlas et la police de NKUI à partir d'un fichier, d'un tampon en mémoire, ou de cinq fonctions fournies par l'application.
ordre: 55
cles: nkui police polices font atlas glyphes nkfont pont bridge chargeur loader plages unicode
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

> NKUI est dépréciée depuis le 16/08/2026 au profit de NKGui ; cette page sert à maintenir ce qui en dépend encore.

## Ce que c'est

`NkUIFontBridge` (`NKUI/NkUIFontBridge.h`) est le pont entre les polices de NKUI et NKFont : il remplit un atlas
`NkUIFontAtlas` et une `NkUIFont` à partir d'un fichier de police, d'un tampon en mémoire, ou de fonctions fournies
par l'application.

## Deux chemins vers la même police

- Le chemin par défaut passe par NKFont : `InitFromFile` ou `InitFromMemory` lisent la police, dessinent les glyphes
  des plages demandées dans l'atlas et remplissent les métriques de la `NkUIFont`.
- Le chemin personnalisé passe par `InitCustom` et un `NkUIFontLoaderDesc` : l'application fournit cinq fonctions
  (`LoadFont`, `GetGlyph`, `GetBBox`, `GetMetrics`, `Destroy`) et un pointeur `userData` qui leur est rendu.
  `NkUIFontLoaderDesc::IsValid` dit si les cinq sont posées.

Les plages de caractères se donnent par un tableau de paires (début, fin) terminé par 0. `nullptr` prend
`RangesDefault()`, c'est-à-dire l'ASCII et le Latin-1 imprimables.

```cpp
NkUIFontAtlas atlas;
NkUIFont police;
NkUIFontBridge pont;
if (pont.InitFromFile(&atlas, &police, "Resources/Fonts/Roboto.ttf", 16.f, NkUIFontBridge::RangesDefault())) {
    // police est prête : NkUIFont::RenderText s'en sert.
}
pont.Destroy();
```

Ce fragment n'est pas encore compilé. L'ancien commentaire de l'en-tête, qui citait une fonction `Init` et des
signatures de rappel qui n'existent plus, est gardé tel quel dans `Docs/exemples/Runtime/NKUI/a_compiler/NkUIFontBridge.md`.
