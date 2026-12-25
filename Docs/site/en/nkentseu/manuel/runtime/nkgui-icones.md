---
titre: NKGui: icons, a mechanism without a vocabulary
resume: NKGui draws pictograms by opaque handle, without knowing a single icon name. Your application provides its set and its name table; each glyph is an atlas cut or a vector outline that recolours and follows the scale without blur.
ordre: 62
versions: dev
cles: nkgui icons icon pictogram glyph handle atlas bitmap vector path outline theme dpi
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Why it exists

On August 18th, 2026, we measured that there was no way to draw a pictogram in NKGui. As a result, NKCraft held 102
glyphs (one texture per icon), NKCode 91 others on its side, and the resource browser of Nogee painted a coloured
rectangle where the mockup showed a pictogram. Nearly 200 glyphs defined twice, and one application doing without.

## The rule that drives the design

**NKGui knows no icon name, and never will.** No `NkGuiIcon` enumeration, no "folder", no "gear". The vocabulary
belongs to the project. Freezing an enumeration here would mean writing code to undo later.

So your application provides its set **and** its name table; the library gives you back an **opaque handle**, whose
value only has meaning in the set that produced it. You draw by handle, never by enumeration.

## Two sources, one handle

A glyph is of one nature or the other, and you do not have to care about it when drawing:

- **Bitmap**: a cut from an already rasterised atlas. It is what exists today (NKCraft, NKCode); the mechanism accepts
  it, otherwise nothing could migrate.
- **Path**: vector outlines in a unit box [0, 1]², scaled to the requested rectangle at drawing time.

Vector is the source, rasterisation an output step (Rodolf, August 18th, 2026). A `Path` glyph recolours by theme
token without shipping one atlas per colour, follows the screen scale without blur (the geometry is emitted at final
size, there is no sampling) and stays editable in NkUIDesign. It relies on two primitives of the draw list:
`AddConvexPolyFilled` and `AddPolyline`.
