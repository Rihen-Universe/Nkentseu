# nkentseu::NkIGlyphSink



`#include "NKCore/Text/NkIGlyphSource.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### ~NkIGlyphSink

```cpp
virtual ~NkIGlyphSink() = default
```



### GlyphMoveTo

```cpp
virtual void GlyphMoveTo(float32 x, float32 y) noexcept = 0
```

Opens a contour. A glyph has one or more (the letter "o" has two).

### GlyphLineTo

```cpp
virtual void GlyphLineTo(float32 x, float32 y) noexcept = 0
```



### GlyphQuadTo

```cpp
virtual void GlyphQuadTo(float32 cx, float32 cy, float32 x, float32 y) noexcept = 0
```

Quadratic Bezier curve (TrueType).

### GlyphCubicTo

```cpp
virtual void GlyphCubicTo(float32 c1x, float32 c1y, float32 c2x, float32 c2y, float32 x, float32 y) noexcept = 0
```

Cubic Bezier curve (CFF / PostScript).

### GlyphClose

```cpp
virtual void GlyphClose() noexcept = 0
```

Closes the current contour. ALWAYS call it before you open another one and at the end of the glyph: a contour left open makes a nonzero fill leak across the whole line.
