<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkUIFontBridge.h

Déplacés le 24/12/2026 depuis le commentaire d'en-tête de `Kernel/Runtime/NKUI/src/NKUI/NkUIFontBridge.h` (l'architecture et deux usages). Rien ici n'est compilé, et le
texte est en partie PÉRIMÉ (noms de fonctions et signatures qui n'existent plus, dépendances oubliées) : chaque
fragment est à vérifier contre l'en-tête avant usage. Les compiler et les ranger avec les exemples compilés du
module reste à faire ; `liste_de_dessin.cpp`, à côté, l'est déjà.

**Compilé le 26/12/2026** : `Docs/exemples/Runtime/NKUI/ui_pont_police.cpp` (sortie dans `ui_pont_police.attendu`, zéro
avertissement en `-Wall -Wextra`, trois courses identiques, avec contre-épreuve : un descripteur sans `GetBBox` est refusé).
NKUI est déprécié (remplacé par NKEditorKit et NKGui) : l'exemple le documente tel qu'il est, son code n'a pas été touché.
Corrections de la page d'après le vrai code : `bridge.Init(&atlas, chemin, taille)` n'existe plus ; les méthodes sont
`InitFromFile(atlas, &police, chemin, taille, plages)`, `InitFromMemory(atlas, &police, données, taille, ...)` et
`InitCustom(atlas, &police, chemin, taille, descripteur, plages)` (la police de sortie est un paramètre) ; le descripteur
de chargeur a CINQ fonctions (`LoadFont`, `GetGlyph`, `GetBBox`, `GetMetrics`, `Destroy`) et les signatures de la page
sont fausses (`GetGlyph` reçoit le tampon de l'atlas, son pas, la place allouée et la taille du glyphe, et rastérise
directement dedans ; `GetBBox` donne la taille du glyphe avant l'allocation) ; l'atlas pèse un mégaoctet, il se crée
sur le tas ; le pont écrit des messages d'information par le journal global.

## L'ancien commentaire, tel quel

```cpp
// -----------------------------------------------------------------------------
// FICHIER: NkUIFontBridge.h
// DESCRIPTION: Pont entre NKUIFont et NKFont.
//              Permet à NKUIFont d'utiliser NKFont comme backend par défaut,
//              tout en laissant l'utilisateur brancher son propre système
//              via des fonctions de callback.
//
// ARCHITECTURE :
//
//   NkUIFont (UI layer)
//       │
//       ├── Backend par défaut : NkUIFontBridge → NKFont
//       │        • Chargement TTF/OTF/WOFF
//       │        • Rastérisation vers atlas NkUIFontAtlas
//       │        • Métriques automatiques
//       │
//       └── Backend utilisateur : NkUIFontLoaderDesc (callbacks)
//                • LoadFont(path, size, ...) → opaque handle
//                • GetGlyph(handle, codepoint, ...) → NkUIGlyph
//                • GetMetrics(handle, ...) → NkUIFontMetrics
//                • DestroyFont(handle)
//
// USAGE — Backend NKFont (défaut) :
//   NkUIFontBridge bridge;
//   bridge.Init(&atlas, "Resources/Fonts/Roboto.ttf", 16.f);
//   // atlas est rempli, fonts[0].atlas = &atlas
//
// USAGE — Backend custom (FreeType, DirectWrite...) :
//   NkUIFontLoaderDesc desc;
//   desc.LoadFont   = [](const char* path, float size, void* user, void** handle) { ... };
//   desc.GetGlyph   = [](void* handle, uint32 cp, NkUIGlyph* out, void* user) { ... };
//   desc.GetMetrics = [](void* handle, NkUIFontMetrics* out, void* user) { ... };
//   desc.Destroy    = [](void* handle, void* user) { ... };
//   desc.userData   = myFreeTypeLib;
//   bridge.InitCustom(&atlas, "arial.ttf", 16.f, &desc);
// -----------------------------------------------------------------------------
```
