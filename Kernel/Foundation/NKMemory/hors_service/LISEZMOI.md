# NKMemory : en-têtes hors service

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## NkStlAdapter.h (rangé ici le 24/12/2026)

`NkStlAdapter.h` adaptait les allocateurs de NKMemory aux conteneurs de la bibliothèque standard (`std::vector`,
`std::list`, `std::map`...). Il a été déplacé hors de `src/` pendant la refonte de la documentation, sans être modifié.

**Pourquoi il est rangé là.**

- Aucune unité de compilation ne l'inclut : il ne sert à rien aujourd'hui.
- Il ne compile pas (voir les défauts ci-dessous), donc les outils de la documentation ne peuvent pas l'analyser.
- Il repose sur la bibliothèque standard (`std::allocator_traits`, `std::vector`), contre la règle de Nkentseu :
  jamais la bibliothèque standard dans le code. Le corriger, ce serait entretenir du `std`.

**Les trois défauts relevés.**

1. La spécialisation `std::allocator_traits<NkStlAdapter<...>>` est écrite DANS `nkentseu::memory` ; le C++ exige un
   espace de noms qui contient `std` (clang : « class template partial specialization of 'allocator_traits' not in a
   namespace enclosing 'std' »).
2. Une fois sortie de `nkentseu::memory`, cette spécialisation appelle `traits::NkForward` sans le qualifier
   (`nkentseu::traits::NkForward`).
3. Les alias de la section 5 (`NkContainerVector`, `NkMallocVector`, `NkPoolVector`) utilisent `std::vector` sans
   inclure `<vector>`.

**Remise en service.** Elle attend une décision de Rodolf : réparer ces trois défauts et accepter un pont vers la
bibliothèque standard, ou garder ce fichier à l'écart.
