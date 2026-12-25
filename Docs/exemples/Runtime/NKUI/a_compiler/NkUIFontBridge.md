<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkUIFontBridge.h

Déplacés le 24/12/2026 depuis le commentaire d'en-tête de `Kernel/Runtime/NKUI/src/NKUI/NkUIFontBridge.h` (l'architecture et deux usages). Rien ici n'est compilé, et le
texte est en partie PÉRIMÉ (noms de fonctions et signatures qui n'existent plus, dépendances oubliées) : chaque
fragment est à vérifier contre l'en-tête avant usage. Les compiler et les ranger avec les exemples compilés du
module reste à faire ; `liste_de_dessin.cpp`, à côté, l'est déjà.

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
