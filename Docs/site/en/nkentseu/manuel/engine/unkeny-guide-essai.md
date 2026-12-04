---
titre: Unkeny: try every feature, in Blueprint and in the four script languages
resume: The Unkeny test guide runs each feature the same way in Blueprint, C++, Lua, Python, C# and AngelScript, with the complete script, what you should see, and an editor test bench that proves every test.
ordre: 39
cles: unkeny guide test try blueprint lua python c# angelscript c++ text scripts bench banc-guide events fields random sweep scenes transitions cameras 2.5d mirror flip dash ghost trail run on
---

# Unkeny: try every feature, in Blueprint and in text scripts

## What it is for

The **test guide** takes Unkeny's features one by one and has you try each of them **in six ways**: in Blueprint, step
by step (which node, where to find it, how to wire it), then the same test in C++, Lua, Python, C# and AngelScript,
with the complete script. Each chapter says what you should see, and what it means if you do not see it.

Nothing in it is promised without proof: the editor test bench `UnkenyEditor --banc-guide` runs **every test of the
guide in the six ways** and checks the result on the scene (positions, fields, cameras) and in the Log.

The guide itself (the step by step instructions, the complete scripts, the proofs) is delivered separately, as
Markdown, printable HTML and PDF (`Guide_essai_Unkeny_02-12`), with a test folder ready to open: one `.bat` per
chapter, which runs the chapter's bench and then opens the editor on its scene, with a separate profile. After the
bench, the `.bat` offers two choices: the **ready scene** (the chapter's script already attached, in the chosen
language: you press Play) or the scene **to build yourself**. Ready scenes have another name
(`G01_Evenements_pret_lua.nkscene`, with the codes `cpp`, `lua`, `py`, `cs`, `as`, `bp`) and never replace the scene
you edit.

## The chapters

| Chapter | What it tries | The manual page |
| --- | --- | --- |
| G01 | events: the start, a timer, possession, an action (Jump) | [game events](@/manuel/engine/unkeny-evenements-du-jeu) |
| G02 | reading and writing a component field by its name | [game events](@/manuel/engine/unkeny-evenements-du-jeu) |
| G03 | replayable randomness (the seed) and moving with a sweep | [game events](@/manuel/engine/unkeny-evenements-du-jeu) |
| G04 | changing scene | [scenes](@/manuel/engine/unkeny-scenes) |
| G05 | a transition you write yourself | [scenes](@/manuel/engine/unkeny-scenes) |
| G06 | the scene script, and Blueprint inheritance (Call Parent Event) | [scenes](@/manuel/engine/unkeny-scenes) |
| G07 | cameras: the main one, the refusal, the tilt, the slide | [cameras](@/manuel/engine/unkeny-cameras-2d), [in scripts](@/manuel/engine/unkeny-cameras-scripts) |
| G08 | 2.5D: a pawn that jumps | [2.5D](@/manuel/engine/unkeny-2-5d) |
| G09 | the mirror: facing the way you go | [the mirror](@/manuel/engine/unkeny-miroir-et-mobile) |
| G10 | Dash, Ghost and Trail | [abilities](@/manuel/engine/unkeny-capacites-2d) |
| G11 | Run on a phone, an emulator or the browser | [Run on](@/manuel/engine/unkeny-lancer-sur) |
| G12 | Play and Simulate: the world running with no pawn, the stop that restores the scene, switching between them | [Play and Simulate](@/manuel/engine/unkeny-jouer-et-simuler) |

## Text scripts, in the editor

Since 2 December 2026, the editor **plays text scripts in Play**: when it scans the project, it loads the `.lua`,
`.py`, `.cs` and `.as` files of the Content folder, like the exported game. The guide's bench proves it with its
counter-test: when that scan is prevented (`NK_WS_MUTATION=sc9_editeur_sans_texte`), every text test turns red, and
the C++ and Blueprint ones stay green.

The names are the same in the five languages (`BeforeFirstFrame`, `WhenTimerFires`, `Print`, `SetTimer`...). In
Blueprint, the node title is that name split into words: `BeforeFirstFrame` becomes **Before First Frame**.

## The bench

```text
UnkenyEditor --banc-guide
```

It runs from the root of the repository, without a window (`NK_FENETRE_CACHEE=1`), with a separate profile
(`NK_UNKENY_DOSSIER_UTILISATEUR`). Its variables:

| Variable | What it does |
| --- | --- |
| `NK_GUIDE_ESSAIS` | the test folder: its scripts in `scripts\`; the bench writes the project `Projet\` there (scenes, scripts, Blueprints) |
| `NK_GUIDE_CHAPITRE` | `G03` for a single chapter |
| `NK_GUIDE_NOEUDS=1` | prints the title and category of each Blueprint node, as the editor shows them |
| `NK_WS_MUTATION=guide-sans-script` | the counter-test: no script is attached, everything must turn red |
| `NK_WS_MUTATION=guide-pret-sans-script` | the counter-test of ready scenes: saved before the script is attached, every line must turn red |

Each run also saves the chapter's **ready scene** for its language, then opens it from its file and replays it without
attaching anything: the line is `[OK]` only if the chapter's result is there too ("scene prete ... : OK"). G12 (Play
and Simulate) is a single run, in Lua.

One line per chapter and per language: `[OK]`, `[ECHEC]` (with `pourquoi :` and `chargement refuse :`), or
`INDETERMINE (Mono absent)` for C# on a machine without Mono. The exit code is 0 when everything the guide promises
holds. On 2 December 2026: 60 tests passed out of 60; without scripts, 60 failures out of 60.

## What stays solid

- The bench does not load text scripts itself: it goes through the editor's scan, the one used by Play.
- The guide's Blueprints are built node by node as the guide describes them, then saved and compiled by the editor: a
  node that changed its name or a pin makes the bench fail, and it names the Blueprint concerned.
- Randomness is checked in the six languages: with the same seed, the same draw everywhere.
