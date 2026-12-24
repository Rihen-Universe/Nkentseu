---
titre: NKGui: the compiled node graph, and the image registry
resume: A behavior written as a node graph compiles to script text, run by the same evaluator as hand-written script; a graph that does not compile is not run and says so. The image registry gives each file name a texId uploaded only once.
ordre: 71
versions: dev
cles: nkgui graph node wire compilation script evaluator refusal e-graphe image registry texid upload loader integrations
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The node graph: it is compiled, not interpreted

```text
behavior "x" graph { node … wire … }
```

Decision of September 27th, 2026 (document 2, § 6.2): the graph is **compiled** to the script representation and run
by **the same** evaluator, with the same guarantees. A graph runs in the application exactly like the equivalent
script: no separate graph interpreter, so no possible divergence.

That is the reason for `NkGuiGraphe.h`. A second interpreter would have had its own operator priorities, its own idea
of "empty", its own way of comparing two tokens, and the day both diverge, nobody knows which one is right. Here, the
graph produces **script text** that the existing [evaluator](@/manuel/runtime/nkgui-interaction) runs: a single engine,
so a single truth.

### Why it reads a raw slice

`behavior "x" graph { … }` never arrives as a block: the word `graph` sits between the identifier and the brace, and
the archive reader, purely syntactic, keeps that form as verbatim source. It is the same situation as `include "x"`
and `dock "scene" left 0.16`, and it is the same reading. Execution already carried a guard for that case ("a graph
evaluated by half is worse than not evaluated at all") and counted `ignoredGraph`; compilation replaced it.

### What is compiled

A graph that does not compile is **not run**, and says so. The refusal covers the **whole** graph, not the faulty node:
running half of a behaviour would give a state nobody described. Each refusal names its node and its cause
(`E-GRAPHE`).

The node catalogue of the specification is vast; only the subset that has an **exact equivalent** in the script is
compiled. The rest is refused with its name, never approximated.

## The image registry

Measured on September 27th: `image` and `source` were in the schema of `Image`, `ImageButton` and `Tile`, documents
wrote them, and the mounter merely counted them as unhonoured attributes. A requested image was recognised, validated,
counted, and never drawn. Rodolf: "add icon and image if possible", then "yes I want it" for the rendering hook.

### The cache here, decoding in the integrations

Letting each application decode, cache and number its textures would have given four implementations of the same
mechanism (NKUIDesign, NkAnimaEditor, NKCraft, Nogee). But decoding cannot live in NKGui: `NkImage.h` pulls in
`NKStream`, which is not in the paths of NKGui, and widening them for an image would have made everything that shows a
button pay for NKStream. The split is therefore:

- **NKGui** (`NkGuiImages.h`): the `name -> texId` cache, the numbering, the counts;
- **the integrations**: the loader, which decodes with NKImage and uploads through the backend.

A single loader for all applications, and no new dependency in the core. It is the same split as for fonts and icons:
the kit holds the table, the backend sends the pixels.

### Texture numbers are not picked at random

The `texId` space is shared, and a collision causes no error: it draws the wrong texture, which gets noticed weeks
later on a capture.

| Numbers | Use |
| --- | --- |
| 0 | the font atlas |
| 16 and up | the icons |
| 4096 | the offscreen 3D viewport (`nk3d::kViewportTexId`) |
| 8192 and up | the images (`kNkGuiImageTexId0`) |

Starting at 8192 leaves four thousand numbers to the viewport, for several 3D views in the same window.
