---
titre: NKGui: components and inclusions
resume: A .nkgui component gives a name to a subtree with its design and its behaviour, to instantiate it several times; include turns a file of components into a shared library. Both expand on the archive, before mounting, and every refusal is counted.
ordre: 67
versions: dev
cles: nkgui component instance include inclusion library expansion root prefix recursion cycle refusal
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## A component

Rodolf, on September 26th, 2026: "a component is a graphic element or a group of graphic elements having its design
or its designs with their own behaviours, animations, events, etc."

The format already had the pieces (`widgets`, `appearance`, `behavior`, `animation`, `callback`, `controller`). The
**name** was missing: nothing allowed defining "NavigateurContenu" once and using it three times. Without a name or an
instantiation, nothing is shared, and sharing is the goal.

### Expanded before mounting

Instantiation happens on the **archive**, before the mounter sees anything:

1. **the mounter does not change**: it mounts a document where components have already been replaced by their content;
2. **it is measured without a window or a GPU**: expansion transforms an archive, and is compared to the expected text;
3. **the format round trip stays true**: a **copy** meant for mounting is expanded, and the author's file keeps its
   components.

### The contract, narrow on purpose

```text
component "BoutonOutil" {
  widgets {
    Button "bouton" {            <-- ONE root only, mandatory
      label = "?"
      appearance { radius = 4 }
    }
  }
  behavior "bouton" { ... }      <-- 0..n, its references are rewritten
}
widgets {
  HBox "barre" {
    BoutonOutil "anim.jouer" { label = "Jouer" }
  }
}
```

- **A single root, otherwise refusal.** With several roots, one would not know which one gets the identifier of the
  instance and its attributes. Guessing would give a document that mounts while showing something other than what was
  asked, the worst outcome because it is green. A component with several roots is declared with a container.
- **Identifiers are prefixed.** The root takes the identifier of the instance; its descendants become
  `<instance>.<original>`. Without that, two `BoutonOutil` would share their state, and the second checkbox would
  toggle the first.
- **The attributes of the instance win** over those of the root. Without overriding, all instances would be
  identical: one would only have renamed copy and paste.
- **Recursion is refused, not limited.** A component that instantiates itself, directly or in a loop, is a writing
  mistake. A maximum depth would make a half-expanded document, hence a silent defect.

## Inclusions

`include` had always been in the vocabulary of the format, and **nothing read it**: the validator accepted it, the
mounter skipped it. An author could write it, see the document validated, and never understand why nothing happened.
Rodolf, on September 26th: "it must be wired".

A component only has value if it is shared. `include` turns it into a **library**: a file of components, included by
everyone who uses them, fixed in a single place.

```text
// composants/boutons.nkgui
component "BoutonOutil" { widgets { Button "b" { ... } } }

// panneau.nkgui
include "composants/boutons.nkgui"
widgets { HBox "barre" { BoutonOutil "outil.deplacer" { ... } } }
```

The syntax is not new: `include "relative/path.nkgui"` is a `Type "identifier"` block like the others, whose
identifier is the path.

### What is included

All the sections of the included document (`component`, `widgets`, `behavior`…) are added, **except its version
line**, which belongs to the file and not to its content.

**Order matters, and it is the order of the text**: the included content takes the exact place of the `include`.
Written before `widgets`, it provides its components in time; written after, they arrive too late and count as
unknown roles. Nothing is reordered to rescue the author: a tool that guesses hides the mistake instead of showing it.

### The four refusals, all counted

1. **File not found**: a named refusal, with the path; never a document silently cut.
2. **Unreadable file** (syntax error): a named refusal, with the reason from the reader.
3. **Cycle** (a includes b which includes a): refused, not limited.
4. **No base folder**: `Adopter` receives a tree, not a path, and cannot resolve any inclusion. The remaining
   `include` are counted as unresolved: a tree without provenance has no "next to me".
