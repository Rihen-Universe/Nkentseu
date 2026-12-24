---
titre: NKGui: the mounter, from a .nkgui document to widgets
resume: The mounter reads a .nkgui archive and calls the immediate widgets NKGui already has, frame after frame. It mounts the resting state, the containers, the drawing roles and the host zones; what it cannot honour, it counts and names. It is header only: NKGui gains no dependency.
ordre: 73
versions: dev
cles: nkgui mounter mounting document archive nkgui role container host zone report counters header only nkserialization panel
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The missing door

As of September 14th, 2026, the `.nkgui` format was specified, illustrated by some twenty hand-written files, read
(`NkGuiArchive`), rewritten to the byte and validated by role, but **never mounted**. The only readers of the archive
measured the round trip or issued diagnostics; no file included both the archive and the widgets. A format that
nothing instantiates describes interfaces nobody sees.

`NkGuiMonteur.h` is that door, and nothing else: it reads a `NkArchive` produced by `NkGuiArchive::Read` and calls the
widgets NKGui **already** has. It does not write one more widget: each role of the format had its function in
`NkGuiWidgets.h` before the first line of the mounter.

## Header only

NKGui does not depend on NKSerialization. Adding that dependency would pull NKReflection and NKFileSystem into all its
users, the mistake NKEditorKit fixed on September 1st by removing NKCanvas from its jenga. The mounter is therefore
**header only**, not compiled (`NKGui.jenga` compiles `src/**.cpp`), and the application that includes it declares
NKSerialization. No dependency added to NKGui, and no cycle.

## What it mounts

- the **resting state** of the document: the containers (`Window`, `Panel`, `VBox`, `HBox`, `Group`), their `gap`,
  their `align` and `justify`, the `Spacer`, and the drawing roles;
- the **host zone** (`Host`, since September 17th): a rectangle the application fills through the `RemplirHote` hook.
  It is the border of the format: the document says **where** and **what**, the host keeps **when** and **how**. A
  zone nobody fills **reports itself** (hatching and name) instead of vanishing;
- the [layouts](@/manuel/runtime/nkgui-coquille) of a `DockSpace` of the document, the
  [target](@/manuel/runtime/nkgui-cibles) of each widget, the [images](@/manuel/runtime/nkgui-graphe-images), the
  [tokens and languages](@/manuel/runtime/nkgui-jetons-langues).

The non-resting appearance states (`Hover`, `Pressed`, `Focus`, `Disabled`), the behaviours, the `Callback` and `bind`
belong to the [interaction layer](@/manuel/runtime/nkgui-interaction). What the mounter cannot honour, it counts in its
report (`rolesInconnus`, `etatsNonAppliques`, `attributsNonHonores`, `invisibles`, `ecartesParPlateforme`…): a
document that mounts badly says so instead of keeping quiet.

## Two choices to know

- **The `Panel` does not open `BeginPanel`.** `BeginPanel` sets a clip; a document nests panels, and a clip would cut
  the measurement instead of rendering it. The mounter therefore paints the background (`PanelBackground`, the same
  primitive) and leaves the content in the flow.
- **`items = [a, b]` and `values = [1, 2, 3]` are bare tokens.** The archive reader says so itself: a tool that wants to
  iterate over them must parse them. The mounter does it, on the consumer side; the format is not touched.
