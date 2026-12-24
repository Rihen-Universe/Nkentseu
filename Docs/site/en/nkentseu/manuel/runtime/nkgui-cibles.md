---
titre: NKGui: one design per platform in the same document
resume: The platform attribute picks, at run time, the widgets and the layouts of a .nkgui document for desktop, mobile, web, console or embedded. The choice is made on reading and not at compile time, which makes the mobile preview possible from a PC.
ordre: 66
versions: dev
cles: nkgui target platform desktop mobile web console embedded responsive preview nkuidesign document
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The request

Rodolf, on September 27th, 2026: "the system should normally be able to have designs specific to each platform, for
example we can conditionally include designs for web, mobile and PC, since Nkentseu is multiplatform […] and since
responsive is also defined, it could bring even more to the system."

## Picked at run time, not at compile time

A `.nkgui` is read at run time: there is nothing to compile. That is lucky. A compile-time selection would have made
the preview impossible: NkUIDesign must be able to **show** the mobile design from a PC, and an interface editor that
does not show the interface is not one. By choosing at run time, you get everything the request wanted, plus the
preview, at no cost: the branch that does not match is simply not mounted.

The current target has two sources, in this order: the compiled platform (the default, without anyone having to say
anything) and the host, which can replace it for the preview. The default comes from `NkPlatform.h`.

## A taxonomy not invented here

`NkPlatform.h` already names the families: `NkIsDesktop`, `NkIsMobile`, `NkIsConsole`, `NkIsEmbedded`, `NkIsWeb`.
Writing another list would have made two truths about "what is a platform". The file only adds the words of the
format, because a document is written in words: `Bureau` (or `Desktop`), `Mobile`, `Web`, `Console`, `Embarque`.

## A single door: the `platform` attribute

The format learns **one transverse attribute**, accepted wherever an attribute is already read:

```text
Panel "tiroir"  { platform = Mobile        ... }   // mobile only
HBox  "barre"   { platform = [Bureau, Web] ... }   // two targets
Panel "detail"  { ... }                            // everywhere (the default)
layout "defaut" { platform = Mobile
  dock "outils" bottom 0.3
}
```

Why not a qualifier `Panel(Mobile) "tiroir"`, like `appearance(Hover)`? Because an appearance state **qualifies** the
style of a widget, while a target **decides whether the widget exists**. The first picks colours, the second mounts a
whole subtree or not. With the same spelling, one would think they combine the same way.

And an attribute works on containers without adding anything: `platform = Mobile` on a `VBox` drops the box **and**
its descendants, because the mounter does not go down into what it does not mount.

## Silence is counted

A document can become empty without being wrong: write `platform = Mobile` everywhere and, on a PC, you get an empty
window without any message, because nothing is invalid. The mounter report therefore counts `ecartesParPlateforme`,
next to the invisible widgets: without that number, "my interface vanished" is searched by hand.

An unknown target name does not drop: `platform = Mobil` (a typo) does not make the panel vanish. The unknown word is
counted (`ciblesInconnues`) and the widget is **mounted**. It is the reverse of an unknown role, which makes the whole
document refused, and the difference is justified: an unknown role makes the document unmountable, an unknown target
leaves a mountable document in which one intention is lost.

## With responsive

Responsive does not change: `sizeRel`, `minSize`, `maxSize` adapt the **size** to the window; `platform` picks the
**structure**. Both compose, for example a mobile `VBox` whose children use `sizeRel = (1, 0)`.
