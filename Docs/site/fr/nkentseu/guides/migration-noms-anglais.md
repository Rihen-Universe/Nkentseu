---
titre: Passer aux noms anglais : le guide de migration
resume: Chaque ancien nom de Nkentseu et son nouveau nom, module par module, tirés des tables de renommage.
ordre: 90
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le code de Nkentseu est passé aux noms anglais : les types et les fonctions gardent le préfixe `Nk`, et chaque valeur d'énumération s'écrit `NK_<Type>_<Mots>` (par exemple `NkSLStage::NK_SLStage_Vertex`).

Ce guide donne, module par module, chaque ancien nom que ton projet peut écrire et son nouveau nom. Il est produit par `Tools/EnglishNaming/nk_migration_guide.py` à partir des tables de renommage (`Tools/EnglishNaming/tables/`) : il ne s'écrit pas à la main, il est donc toujours d'accord avec le code.

Pour migrer ton projet, remplace chaque ancien nom par le nouveau. Cherche une valeur d'énumération avec son type devant (`NkSLStage::NK_VERTEX`) : le même mot court peut exister dans plusieurs énumérations. Un en-tête renommé change ta ligne `#include`.

## Les modules

| Module | Noms | En-têtes |
|---|---|---|
| [NKAnima](@/guides/migration/nkanima) | 258 | 1 |
| [NKAudio](@/guides/migration/nkaudio) | 131 | 0 |
| [NKCamera](@/guides/migration/nkcamera) | 107 | 0 |
| [NKCanvas](@/guides/migration/nkcanvas) | 321 | 3 |
| [NKCollision](@/guides/migration/nkcollision) | 26 | 0 |
| [NKContainers](@/guides/migration/nkcontainers) | 28 | 0 |
| [NKConverse](@/guides/migration/nkconverse) | 715 | 9 |
| [NKCore](@/guides/migration/nkcore) | 107 | 1 |
| [NKECS](@/guides/migration/nkecs) | 137 | 0 |
| [NKEvent](@/guides/migration/nkevent) | 675 | 1 |
| [NKFileSystem](@/guides/migration/nkfilesystem) | 5 | 0 |
| [NkFluidGridProbe](@/guides/migration/nkfluidgridprobe) | 183 | 0 |
| [NKFont](@/guides/migration/nkfont) | 62 | 1 |
| [NKGeometry](@/guides/migration/nkgeometry) | 33 | 0 |
| [NKGraph](@/guides/migration/nkgraph) | 795 | 10 |
| [NKGui](@/guides/migration/nkgui) | 1213 | 0 |
| [NKGuiInteractTest](@/guides/migration/nkguiinteracttest) | 88 | 7 |
| [NKGuiMonteTest](@/guides/migration/nkguimontetest) | 55 | 0 |
| [NKImage](@/guides/migration/nkimage) | 114 | 1 |
| [NKLogger](@/guides/migration/nklogger) | 34 | 0 |
| [NkMatGraphCheck](@/guides/migration/nkmatgraphcheck) | 187 | 0 |
| [NKMath](@/guides/migration/nkmath) | 49 | 0 |
| [NKMedia](@/guides/migration/nkmedia) | 316 | 3 |
| [NKMemory](@/guides/migration/nkmemory) | 74 | 0 |
| [NKNavigation](@/guides/migration/nknavigation) | 1 | 0 |
| [NKNetwork](@/guides/migration/nknetwork) | 174 | 0 |
| [NKPhysics](@/guides/migration/nkphysics) | 389 | 2 |
| [NKPlan](@/guides/migration/nkplan) | 321 | 5 |
| [NKPlatform](@/guides/migration/nkplatform) | 42 | 0 |
| [NKReflection](@/guides/migration/nkreflection) | 73 | 0 |
| [NKRenderer](@/guides/migration/nkrenderer) | 1469 | 43 |
| [NKRHI](@/guides/migration/nkrhi) | 415 | 4 |
| [NKScripting](@/guides/migration/nkscripting) | 39 | 6 |
| [NKSerialization](@/guides/migration/nkserialization) | 24 | 0 |
| [NKSL](@/guides/migration/nksl) | 484 | 0 |
| [NkSLCheck](@/guides/migration/nkslcheck) | 10 | 0 |
| [NkTexGrapheBanc](@/guides/migration/nktexgraphebanc) | 20 | 1 |
| [NKThreading](@/guides/migration/nkthreading) | 6 | 0 |
| [NKUI](@/guides/migration/nkui) | 239 | 0 |
| [NKVFX](@/guides/migration/nkvfx) | 26 | 0 |
| [NKVFXCore](@/guides/migration/nkvfxcore) | 232 | 5 |
| [NKWindow](@/guides/migration/nkwindow) | 324 | 9 |
| [NKXR](@/guides/migration/nkxr) | 42 | 0 |
