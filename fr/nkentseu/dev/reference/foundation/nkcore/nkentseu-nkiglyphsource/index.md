# nkentseu::NkIGlyphSource



`#include "NKCore/Text/NkIGlyphSource.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### ~NkIGlyphSource

```cpp
virtual ~NkIGlyphSource() = default
```



### SelectFace

```cpp
virtual bool SelectFace(const char *family, int32 weight) noexcept = 0
```

Choisit la fonte a utiliser pour les appels suivants.

### ActiveFamily

```cpp
virtual const char *ActiveFamily() const noexcept = 0
```

Le nom de la fonte reellement active (pour pouvoir dire le repli).

### Advance

```cpp
virtual float32 Advance(uint32 codepoint, float32 fontSize) const noexcept = 0
```

L'avance horizontale du point de code, en unites utilisateur, pour un corps donne. @p fontSize est le CADRATIN (em), comme en CSS et en SVG.

### ActiveWeight

```cpp
virtual int32 ActiveWeight() const noexcept
```

La GRAISSE reellement active (400 par defaut). Un appelant qui a demande 700 et recoit 400 sait qu'il doit simuler -- ou renoncer. Non pure : une source qui n'a qu'une coupe n'a rien a declarer.

### Metrics

```cpp
virtual bool Metrics(float32 fontSize, float32 &ascent, float32 &descent) const noexcept
```

Les metriques verticales de la fonte active, pour un corps donne : @p ascent au-dessus de la ligne de base (positif), @p descent en dessous (positif lui aussi). Sert a `dominant-baseline`.

### Outline

```cpp
virtual bool Outline(uint32 codepoint, float32 fontSize, float32 penX, float32 baselineY, NkIGlyphSink &sink) const noexcept = 0
```

Emet les contours du point de code dans @p sink. L'origine est (@p penX, @p baselineY), Y VERS LE BAS.
