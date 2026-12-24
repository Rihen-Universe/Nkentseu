---
titre: NKGui : l'interface immédiate et le format .nkgui
resume: Le module d'interface de Nkentseu. Un contexte par instance, des widgets immédiats (boutons, champs, fenêtres, docks, tables, menus), une liste de dessin indépendante du dorsal, et le format .nkgui qui décrit une interface dans un fichier, montée sans recompiler.
ordre: 60
versions: dev
cles: nkgui interface ui widgets immediat contexte drawlist police entree nkgui format document monteur dock fenetre
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Ce que c'est

NKGui est l'interface de la famille Nkentseu, réécrite de zéro avec des noms neufs. Tu l'inclus d'un seul coup :

```cpp
#include "NKGui/NKGui.h"
using namespace nkentseu::nkgui;
```

Cet en-tête apporte le mode immédiat. Les en-têtes du format `.nkgui` (dans `NKGui/Doc/`) s'incluent à part, par
l'application qui monte des documents, parce qu'ils demandent NKSerialization.

Le module a deux étages :

- **le mode immédiat** : à chaque image, tu appelles `Button`, `Checkbox`, `Begin`… et le widget se dessine et te
  répond dans le même appel. Tout l'état vit dans un `NkGuiContext` (un par instance) ;
- **le format `.nkgui`** : un fichier décrit l'interface (widgets, apparence, comportements, langues, thème). Le
  monteur le lit et appelle les mêmes widgets immédiats. Tu changes le fichier, l'interface change, sans recompiler.

## Les pièces du mode immédiat

| En-tête | Rôle |
| --- | --- |
| `Core/NkGuiTypes.h` | les types de base : identifiants, alias géométriques de NKMath, énumérations |
| `Core/NkGuiInput.h` | l'état des entrées d'une image, que ton application remplit depuis ses événements |
| `Core/NkGuiContext.h` | le contexte : identifiants, thème, entrées, listes de dessin, disposition, fenêtres, docks |
| `Core/NkGuiDrawList.h` | la liste de dessin : sommets, indices et commandes (découpe, texture), que le dorsal consomme |
| `Core/NkGuiFont.h` | la police : une enveloppe mince sur NKFont, qui construit l'atlas que le dorsal téléverse |
| `Widgets/NkGuiWidgets.h` | les widgets immédiats |

La liste de dessin ne connaît aucun dorsal : NKCanvas en 2D ou NKRHI en 3D la consomment. Le rendu logiciel
(`NkGuiDrawListRaster.h`) la rend aussi sans GPU, pour les bancs et les exports.

## Lier NKGui : les quatre modes

`NkGuiApi.h` reprend les macros de NKPlatform, sans les dupliquer, sur le modèle de `NkCoreApi.h`. Tu choisis le mode
par une seule macro : `NKENTSEU_NKGUI_BUILD_SHARED_LIB`, `NKENTSEU_NKGUI_STATIC_LIB`,
`NKENTSEU_NKGUI_USE_SHARED_LIB` ou `NKENTSEU_NKGUI_HEADER_ONLY`. Sans rien, la liaison est statique et les symboles
ne sont pas décorés. `NkGuiExport.h` n'est qu'un alias de `NkGuiApi.h`.

## Le piège de X11 sous Linux

Sous Linux, NKWindow tire `<X11/Xlib.h>`, dont le `#define None 0L` transforme `None = 0` (un membre de plusieurs
énumérations de NKGui) en `0L = 0`. Le compilateur dit alors « expected identifier » sur des lignes justes, très loin
de la vraie cause. `NKGui.h` retire donc les macros de X11 (`None`, `Bool`, `Status`…) avant toute déclaration de
NKGui. Ce point d'insertion est voulu : tout ce qui inclut NKGui reçoit des macros propres, et le code de fenêtrage X11,
qui n'inclut pas NKGui, garde les constantes dont il a besoin.

## Pour aller plus loin

- le format `.nkgui` : [le monteur](@/manuel/runtime/nkgui-monteur), [l'interaction](@/manuel/runtime/nkgui-interaction),
  [les composants et les inclusions](@/manuel/runtime/nkgui-composants), [les événements](@/manuel/runtime/nkgui-evenements) ;
- l'outillage : [l'introspection](@/manuel/runtime/nkgui-introspection), [le rendu logiciel](@/manuel/runtime/nkgui-rendu-logiciel),
  [la navigation au focus](@/manuel/runtime/nkgui-navigation).
