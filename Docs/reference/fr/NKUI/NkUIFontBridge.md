---
classe: NkUIFontBridge
---
# NkUIFontBridge

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Le pont entre les polices de NKUI et NKFont : il remplit un atlas `NkUIFontAtlas` et une `NkUIFont` à partir d'un
fichier de police, d'un tampon en mémoire, ou de fonctions fournies par l'application.

## Description

Deux chemins mènent à la même police NKUI.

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

L'ancien commentaire de l'en-tête, qui citait une fonction `Init` et des signatures de rappel qui n'existent plus,
est gardé tel quel dans `archives/NkUIFontBridge_ancien_entete.txt`.
