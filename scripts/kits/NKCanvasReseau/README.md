# NKCanvasReseau kit {VERSION}: NKCanvas, NKGui, NKAudio and NKNetwork

(French version: `LISEZMOI.md`.)

For Windows x86_64 (clang 18 and libc++, the NKCode compiler, llvm-mingw) and for macOS (Xcode AppleClang,
libc++), in Debug and Release. Take the archive for your system: `...-windows-x86_64-...zip`,
`...-macos-arm64-...zip` (Apple silicon Mac) or `...-macos-x86_64-...zip` (Intel Mac).
The kit for 2D games and tools: a window and its drawing (NKCanvas), widgets (NKGui), sound (NKAudio) and network
(NKNetwork, two players on a local network). It holds the headers (`include/`), the libraries (`lib/`), the
`usenkcanvasreseau()` usage function (`NKCanvasReseau.jenga`) and one example (`Exemples/`).

## What changed since the previous version

Version {VERSION} replaces NKCanvasReseau 1.0.1 (24 November 2026):

- Built with the December 2026 engine.
- New: the macOS kit, for Apple silicon Macs (arm64) and Intel Macs (x86_64).
- The kit number shows: Jenga prints `[kit NKCanvasReseau {VERSION}] charge depuis <folder>` when it loads the kit.
- An example ready to build: `Exemples/MonProjetCanvas` (a panel, a button, a slider, a text field).
- This README: where to put the kit, how the project finds it, what to do when it is not found.
- Two kits carrying the same modules only mix when they come from the same delivery (otherwise: refused with a clear
  message, instead of a silent mix).

## 1. Where to unzip

Unzip the archive: it holds an `NKCanvasReseau` folder. Put this folder in the `Kits` folder of your project:

```text
MonProjet/
    MonProjet.jenga
    src/main.cpp
    Kits/
        NKCanvasReseau/     <- the kit folder (it holds NKCanvasReseau.jenga)
```

A path with spaces or accents is fine. Or, for all your projects: copy the folder once into
`%LOCALAPPDATA%\Jenga\kits\`.

## 2. How the project finds the kit

```python
from Jenga import *

with workspace("MonProjet", location="."):
    configurations(["Debug", "Release"])
    loadkit("NKCanvasReseau")          # loads Kits/NKCanvasReseau/NKCanvasReseau.jenga
    with project("MonProjet"):
        consoleapp()
        language("C++")
        cppdialect("C++17")
        location(".")
        files(["src/**.cpp"])
        usenkcanvasreseau()            # headers and libraries of the kit
```

`loadkit` searches, in this order: next to the `.jenga`, in `kitpaths(...)`, in the `JENGA_KITS` variable, in
`%LOCALAPPDATA%\Jenga\kits`, at the workspace root, then in `Kits/` and `kits/`. Do not write
`dependson(["NKCanvas"])`: the modules are the libraries of the kit, `usenkcanvasreseau()` links them. There is no
`nkentseu.jenga` in the kit: that is normal, this file builds the engine, it is not needed to use it.

## 3. Try the example

1. Copy `NKCanvasReseau/Exemples/MonProjetCanvas` wherever you like.
2. Copy the `NKCanvasReseau` folder (the whole kit) into `MonProjetCanvas/Kits/`.
3. In a terminal opened in `MonProjetCanvas`:

```text
jenga build
jenga run
```

## 4. "Not found": what to do

- **`loadkit: kit 'NKCanvasReseau' introuvable. Endroits fouilles ...`**: check that one of the folders listed holds
  `NKCanvasReseau/NKCanvasReseau.jenga` (and not one folder too many), or give the path:
  `loadkit("C:/Course/Kits/NKCanvasReseau")` (with `/`, not `\`).
- **`name 'usenkcanvasreseau' is not defined`**: the `loadkit(...)` line is missing, or it comes after the project.
- **`'NKCanvas/...h' file not found`**: `usenkcanvasreseau()` is missing in the project.

## 5. Choosing the API or the card

```text
set NK_GFX_BACKEND=opengl      (or vulkan, dx11, dx12, software)
set NK_GPU=dediee              (or integree, or a number: 0, 1...)
jenga run
```

On macOS, in the Terminal: `export NK_GFX_BACKEND=metal` (or opengl, software), then `jenga run`.

## 6. What the kit needs

- Windows: the NKCode compiler (clang 18, libc++) or llvm-mingw 18, and Jenga 2.12.0 or later: the one in
  NKCode 1.7.2 (tested with this kit).
- macOS 12 or later: Xcode or its command line tools (`xcode-select --install`), Python 3 and Jenga 2.12.0 or later
  Limit: tested on GitHub's macOS machines (Apple silicon and Intel), with a project written from scratch and the
  example, not yet on a real Mac.
