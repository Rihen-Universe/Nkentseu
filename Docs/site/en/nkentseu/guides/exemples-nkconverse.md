---
titre: The NKConverse examples
resume: Complete programs, compiled and run on every build of the documentation, with what they print.
ordre: 90
versions: dev
cles: examples programs ai conversation backend specification json sha256 fingerprint
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Each example is a file of `Docs/exemples/System/NKConverse/`. Jenga builds it as a console program, then `jenga docs exemples` runs it and compares its output with what is expected. An example that no longer compiles, or no longer prints the same thing, blocks the build of the site.

None of these examples calls the network or a model: their backends return a reply known in advance.

## Write your backend, hold a conversation, draw a specification

{{exemple:System/NKConverse/conversation}}

## Read, walk and rewrite JSON

{{exemple:System/NKConverse/json}}

## The SHA-256 fingerprint

{{exemple:System/NKConverse/empreinte}}
