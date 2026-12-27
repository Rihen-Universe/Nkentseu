---
titre: NKGui: the immediate interface and the .nkgui format
resume: The interface module of Nkentseu. One context per instance, immediate widgets (buttons, fields, windows, docks, tables, menus), a draw list independent of the backend, and the .nkgui format that describes an interface in a file, mounted without recompiling.
ordre: 60
versions: dev
cles: nkgui interface ui widgets immediate context drawlist font input nkgui format document mounter dock window
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is

NKGui is the interface of the Nkentseu family, rewritten from scratch with new names. You include it in one go:

```cpp fragment
#include "NKGui/NKGui.h"
using namespace nkentseu::nkgui;
```

This header brings the immediate mode. The headers of the `.nkgui` format (in `NKGui/Doc/`) are included separately,
by the application that mounts documents, because they need NKSerialization.

The module has two floors:

- **the immediate mode**: on every frame, you call `Button`, `Checkbox`, `Begin`… and the widget draws itself and
  answers you in the same call. All the state lives in a `NkGuiContext` (one per instance);
- **the `.nkgui` format**: a file describes the interface (widgets, look, behaviours, languages, theme). The mounter
  reads it and calls the same immediate widgets. You change the file, the interface changes, without recompiling.

## The pieces of the immediate mode

| Header | Role |
| --- | --- |
| `Core/NkGuiTypes.h` | the base types: identifiers, geometric aliases of NKMath, enumerations |
| `Core/NkGuiInput.h` | the input state of one frame, which your application fills from its events |
| `Core/NkGuiContext.h` | the context: identifiers, theme, inputs, draw lists, layout, windows, docks |
| `Core/NkGuiDrawList.h` | the draw list: vertices, indices and commands (clipping, texture), consumed by the backend |
| `Core/NkGuiFont.h` | the font: a thin wrapper over NKFont, which builds the atlas the backend uploads |
| `Widgets/NkGuiWidgets.h` | the immediate widgets |

The draw list knows no backend: NKCanvas in 2D or NKRHI in 3D consume it. The software renderer
(`NkGuiDrawListRaster.h`) also renders it without a GPU, for benches and exports.

## Linking NKGui: the four modes

`NkGuiApi.h` reuses the NKPlatform macros, without duplicating them, on the model of `NkCoreApi.h`. You pick the mode
with a single macro: `NKENTSEU_NKGUI_BUILD_SHARED_LIB`, `NKENTSEU_NKGUI_STATIC_LIB`,
`NKENTSEU_NKGUI_USE_SHARED_LIB` or `NKENTSEU_NKGUI_HEADER_ONLY`. With none, linking is static and the symbols are not
decorated. `NkGuiExport.h` includes `NkGuiApi.h` and also carries the X11 remedy (below).

## The X11 trap on Linux

On Linux, `<X11/X.h>` does `#define None 0L`, while NKGui declared `None` in several enumerations
(`NkGuiButtonFlags::NK_GuiButtonFlags_None`, `NkGuiInteract::NK_GuiInteract_None`, `NkGuiEdge::NK_GuiEdge_None`…; since the December 2026 renaming, these values
are called `NK_GuiButtonFlags_None` and so on, which the macro no longer touches). NKWindow pulls X11 in, and the compiler then
said "expected identifier" on correct lines, far from the real cause: before September 1st, 2026 (measured under
WSL2), NKGui had never compiled on Linux.

The remedy lives in `NkGuiExport.h`, which the `Core/` headers include: it is the door of NKGui. It first includes
`<X11/X.h>` (if it exists), then erases `None`. The include guard of X.h makes any later inclusion inert: the order of
your `#include` lines no longer matters. Two attempts failed before it:

- a `push_macro`/`pop_macro` around `NkGuiTypes.h`: `NkGuiContext.h` uses `None` AFTER the restore. The problem is one
  of scope, not of a single file;
- a lone `#undef`: it only holds if X11 comes before NKGui. On September 24th, `NkEditorShell.cpp` included NKGui
  then NKEvent, which pulls X11: `None` came back, and NKCode no longer compiled on Linux or macOS.

`NKGui.h` also includes `NKPlatform/NkX11Clean.h`, which erases `None` the same way.

What it costs: a unit that includes NKGui loses the X11 `None`. The XLib backend uses it, but none of its files
includes NKGui; if one of them ever did, it would write `0L` instead of `None`.

## Going further

- the `.nkgui` format: [the mounter](@/manuel/runtime/nkgui-monteur), [interaction](@/manuel/runtime/nkgui-interaction),
  [components and inclusions](@/manuel/runtime/nkgui-composants), [events](@/manuel/runtime/nkgui-evenements);
- the tooling: [introspection](@/manuel/runtime/nkgui-introspection), [the software renderer](@/manuel/runtime/nkgui-rendu-logiciel),
  [focus navigation](@/manuel/runtime/nkgui-navigation).
