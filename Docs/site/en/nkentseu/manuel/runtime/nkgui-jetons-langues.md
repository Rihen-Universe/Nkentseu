---
titre: NKGui: theme tokens and languages
resume: A .nkgui document writes its colours as @name tokens, resolved when the colour is read, so a theme changes while the application runs. Multilingual support gives one text per key in the current language, live, with a fallback on the key; each application sets its tables.
ordre: 72
versions: dev
cles: nkgui token theme colour color @name resolution language multilingual translation key i18n override fallback live table
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Colour tokens `@name`

Rodolf, on September 27th, 2026: "we can define for each created application a theme system, so the user decides
himself to define the theme of his application". The interface specifications ask the same thing: all colours come
from theme tokens, no hard-coded colour outside the information tokens.

### Why resolution is not a pass on the archive

The two pre-mounting passes, `include` and `component`, **rewrite** the archive. The temptation was to write a third
one that replaces `@info.ecrit` with `#F79A28`. It would have destroyed what it serves:

- a document rewritten after that pass would carry the **colour** and not the **token**; the file would lose its theme
  at the first save. The token is the value the document declares; the theme is the second-order information;
- a theme changes **while the application runs**. With a pass, the document would have to be read again at each
  change. Here, you set the table again and the next frame paints the new theme.

Resolution therefore lives in **reading the colour**, and in only one place.

### A single door to read a colour

Measured on September 27th: two functions read the same colour syntax, independently (`NkGuiCouleur` for the mounter,
`NkGuiCouleurDepuisLexeme` for execution). They agreed, without anything forcing them to. Adding `@name` to both would
have doubled the divergence: the second became a forward to the first. Two parsers of the same text end up
disagreeing about what it says.

## Languages

`NkGuiLangues.h` is the multilingual mechanism of the family: a key gives a text, in the current language, live. It
comes from NKCode and was moved down into NKGui on September 27th, on Rodolf's decision: "since NKUIDesign must also
use multilingual support, it will be the first to receive the decentring, so this system goes into NKGui".

What was already right in NKCode is kept as is:

- indexing **by key** (`sb.main`), never by the displayed text;
- the **live** switch, without restarting;
- the priority: override, then the application table, then English, then the key itself;
- the fallback on the **key** rather than on an empty string: a missing label shows `sb.main`, which is ugly and gets
  fixed; an empty string shows a button without text, which goes unnoticed.

As of September 27th, NKCode counted 8 languages (including Ghɔmáláʼ), about 1,500 entries and 800 calls: a proven
mechanism, which was only on the wrong floor.

### What stays outside

NKCode loaded `.lang` files; that needs NKFileSystem, which NKGui does not have. The split is therefore:

- **NKGui**: the languages, the tables, the lookup and the overrides **in memory**, without reading files;
- **the host**: it reads the `.lang` files and pushes the overrides through `NkGuiSurcharger`.

### Each application sets its table

The NKCode entries are the labels of NKCode; NKUIDesign will have its own. Sewing them into NKGui would grow the core
with each application, and the keys would end up stepping on each other. Each application therefore **sets** its
table, as it sets its actions, its zones, its tokens, its icons and its listeners.

Several tables can coexist (the common one of the family and that of the application). The lookup walks them in the
order they were set, and the **first** that answers wins: an application can redefine a common key without touching
the common one.
