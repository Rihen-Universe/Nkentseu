---
titre: NKGui: mounting a document in an application, and its layouts
resume: The shell is the part every application shares to mount a .nkgui document (bands, named actions, host zones). The layout section writes the docking layouts in the document; NKGui reads and exposes it, the host applies it.
ordre: 68
versions: dev
cles: nkgui shell coquille host actions zones band layout dock docking workspace nkeditorkit header only
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The shell

`NkGuiCoquille.h` mounts a `.nkgui` document in an application: a band, its named actions, its named zones. It is the
part every application shares.

It was born in NkAnimaEditor on September 25th, 2026, where it proved the whole thread: a document on disk becomes an
interface on screen, without recompiling. On September 26th, the same wiring was granted to Nogee. Copying it would
have been a mistake: two copies of the same semantics end up diverging. We share, we do not duplicate.

### Why it lives in NKGui, and not in NKEditorKit

This file knows **nothing** of the editor shell, and that is a condition: NKGui is **below** NKEditorKit in the
dependency graph. A NKGui header that included NKEditorKit would invert the layers. What knows `NkEditorFrameContext`
and `NkEditorPanel` stays in each application, in a few lines: the band hooks and the panel subclass. That border is
checked: the split script refuses to run if a single NKEditorKit name crosses it.

### Header only

Like the mounter, the shell is **header only**, not compiled: `NKGui.jenga` compiles `src/**.cpp`, a `.h` adds nothing
to it, and NKGui gains no dependency. The application that includes it declares NKSerialization and NKFileSystem.

## Layouts: the `layout` section

The specification asks, word for word:

```text
layout "animation" {
  dock "vue"         center
  dock "scene"       left   0.16
  dock "details"     right  0.22
  dock "sequenceur"  bottom 0.30
}
```

"A workspace **is** a layout. Today it would live in the C++; it must live in the document, like the rest."

### Who reads, who applies

`NkGuiDispositions.h` **reads** the section, exposes it and counts its refusals. It places no panel: docking means
deciding the place of a panel, and an application panel is an object the document does not know. The host holds its
panels, as it holds the actions, the zones, the theme and the icons. The split is the same as for `Host`: the document
says **where**, the application keeps **when** and **how**.

For the zones the document declares itself, the mounter applies the layout: it reads the layouts once per document
(`Preparer`), keeps them in its state, and a `DockSpace` of the document splits its zone according to the active
layout (`Amarrage`: first the sides, then the centres and the zones it does not name).

Mind the history: from the morning of September 27th until that wiring, `NkGuiLireDispositions` had only one caller,
a bench. A document that wrote `dock "outils" left 0.16` was parsed, validated, counted, and ignored. A bench that
proves its own reader does not prove that the product uses it.
