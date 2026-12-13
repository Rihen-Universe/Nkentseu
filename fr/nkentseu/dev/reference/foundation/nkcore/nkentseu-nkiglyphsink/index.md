# nkentseu::NkIGlyphSink



`#include "NKCore/Text/NkIGlyphSource.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### ~NkIGlyphSink

```cpp
virtual ~NkIGlyphSink() = default
```



### GlyphMoveTo

```cpp
virtual void GlyphMoveTo(float32 x, float32 y) noexcept = 0
```

Ouvre un contour. Un glyphe en a un ou plusieurs (le « o » en a deux).

### GlyphLineTo

```cpp
virtual void GlyphLineTo(float32 x, float32 y) noexcept = 0
```



### GlyphQuadTo

```cpp
virtual void GlyphQuadTo(float32 cx, float32 cy, float32 x, float32 y) noexcept = 0
```

Bezier quadratique (TrueType).

### GlyphCubicTo

```cpp
virtual void GlyphCubicTo(float32 c1x, float32 c1y, float32 c2x, float32 c2y, float32 x, float32 y) noexcept = 0
```

Bezier cubique (CFF / PostScript).

### GlyphClose

```cpp
virtual void GlyphClose() noexcept = 0
```

Ferme le contour courant. TOUJOURS appele avant d'en ouvrir un autre et a la fin du glyphe : un contour laisse ouvert fait fuir un remplissage nonzero sur toute la ligne.
