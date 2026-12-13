# nkentseu::NkIGlyphSource



`#include "NKCore/Text/NkIGlyphSource.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### ~NkIGlyphSource

```cpp
virtual ~NkIGlyphSource() = default
```



### SelectFace

```cpp
virtual bool SelectFace(const char *family, int32 weight) noexcept = 0
```

Chooses the font to use for the next calls.

### ActiveFamily

```cpp
virtual const char *ActiveFamily() const noexcept = 0
```

The name of the font that is really active (so that you can tell about a fallback).

### Advance

```cpp
virtual float32 Advance(uint32 codepoint, float32 fontSize) const noexcept = 0
```

The horizontal advance of the code point, in user units, for a given size. @p fontSize is the EM, as in CSS and SVG.

### ActiveWeight

```cpp
virtual int32 ActiveWeight() const noexcept
```

The weight that is really active (400 by default). A caller that asked for 700 and gets 400 knows it must fake the weight, or give up. Not pure: a source that has only one cut has nothing to declare.

### Metrics

```cpp
virtual bool Metrics(float32 fontSize, float32 &ascent, float32 &descent) const noexcept
```

The vertical metrics of the active font, for a given size: @p ascent above the baseline (positive), @p descent below it (also positive). Used for `dominant-baseline`.

### Outline

```cpp
virtual bool Outline(uint32 codepoint, float32 fontSize, float32 penX, float32 baselineY, NkIGlyphSink &sink) const noexcept = 0
```

Emits the contours of the code point into @p sink. The origin is (@p penX, @p baselineY), Y POINTING DOWN.
