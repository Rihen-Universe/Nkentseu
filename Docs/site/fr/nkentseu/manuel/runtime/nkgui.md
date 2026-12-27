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

```cpp fragment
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
ne sont pas décorés. `NkGuiExport.h` inclut `NkGuiApi.h` et porte en plus le remède de X11 (ci-dessous).

## Le piège de X11 sous Linux

Sous Linux, `<X11/X.h>` fait `#define None 0L`, alors que NKGui déclarait `None` dans plusieurs énumérations
(`NkGuiButtonFlags::NK_GuiButtonFlags_None`, `NkGuiInteract::NK_GuiInteract_None`, `NkGuiEdge::NK_GuiEdge_None`… ; depuis le renommage de décembre 2026, ces
valeurs s'appellent `NK_GuiButtonFlags_None` et suivantes, que la macro ne touche plus). NKWindow tire X11, et le compilateur disait alors
« expected identifier » sur des lignes justes, loin de la vraie cause : avant le 1er septembre 2026 (mesure sous WSL2),
NKGui n'avait jamais compilé sous Linux.

Le remède vit dans `NkGuiExport.h`, que les en-têtes de `Core/` incluent : c'est la porte de NKGui. Il inclut d'abord
`<X11/X.h>` (s'il existe), puis efface `None`. La garde d'inclusion de X.h rend inerte toute inclusion suivante :
l'ordre de tes `#include` ne compte plus. Deux essais ont échoué avant lui :

- un `push_macro`/`pop_macro` autour de `NkGuiTypes.h` : `NkGuiContext.h` emploie `None` APRÈS la restitution. Le
  problème est de portée, pas d'un seul fichier ;
- un `#undef` seul : il ne tient que si X11 vient avant NKGui. Le 24 septembre, `NkEditorShell.cpp` incluait NKGui
  puis NKEvent, qui tire X11 : `None` revenait, et NKCode ne compilait plus sous Linux ni macOS.

`NKGui.h` inclut aussi `NKPlatform/NkX11Clean.h`, qui efface `None` de la même façon.

Ce que cela coûte : une unité qui inclut NKGui perd le `None` de X11. Le dorsal XLib l'emploie, mais aucun de ses
fichiers n'inclut NKGui ; si l'un d'eux le faisait un jour, il écrirait `0L` à la place de `None`.

## Pour aller plus loin

- le format `.nkgui` : [le monteur](@/manuel/runtime/nkgui-monteur), [l'interaction](@/manuel/runtime/nkgui-interaction),
  [les composants et les inclusions](@/manuel/runtime/nkgui-composants), [les événements](@/manuel/runtime/nkgui-evenements) ;
- l'outillage : [l'introspection](@/manuel/runtime/nkgui-introspection), [le rendu logiciel](@/manuel/runtime/nkgui-rendu-logiciel),
  [la navigation au focus](@/manuel/runtime/nkgui-navigation).
