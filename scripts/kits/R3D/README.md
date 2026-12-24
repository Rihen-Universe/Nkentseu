# R3D kit {VERSION}: NKRenderer, NKAudio and NKXR

(French version: `LISEZMOI.md`.)

For Windows x86_64 (clang 18 and libc++, the NKCode compiler, llvm-mingw), for macOS (Apple's compiler, libc++;
Apple silicon and Intel Macs, see section 8) and for Linux x86_64 (clang and the system libstdc++, see section 9),
in Debug and Release.
The kit holds the headers (`include/`), the libraries (`lib/`), the runtime resources (`Resources/NKRenderer/`:
shaders and LTC tables), the `user3d()` usage function (`R3D.jenga`) and two examples (`Exemples/`). No file from
the Nkentseu repository is needed.

## What changed since the previous version

Version {VERSION} replaces the R3D kit of the 22 October 2026 courses (no number, counted as 1.0.0):

- **New: the Linux x86_64 kit** (section 9), Ubuntu 22.04 or newer; VR runs there in the simulator.
- **NKXR is in the kit.** Virtual reality builds with the R3D kit alone (example `MonProjetVR`). An NKXR kit from
  ANOTHER delivery loaded on top is refused with a clear message: two different builds of the same modules are no
  longer mixed silently.
- **The LTC tables are in the kit** (`Resources/NKRenderer/LUT`). The message "Table LTC absente ou invalide ...
  (0 octets)" came from their absence. The engine now says "introuvable" (not found) for a missing file.
- **The black window is fixed** ("Ma salle" course, steps 3 and 5). Flat drawing (`GetRender2D()`) only had a
  projection when the program called `Begin(cmd, width, height)`, and nothing said so: all 2D drawing vanished and
  the window only showed its clear colour, on every API (the offscreen capture was right). The engine now sets the
  window projection every frame; an explicit `Begin()` still takes over (2D camera). Your code does not change.
- **Choosing the graphics card**: the `NK_GPU` variable (section 6). The Vulkan log names the card it picked.
- **The kit number shows**: Jenga prints `[kit R3D {VERSION}] charge depuis <folder>` when it loads the kit.
- **Two examples ready to build**: `Exemples/MonProjetR3D` (3D) and `Exemples/MonProjetVR` (NKXR with NKRenderer).

## 1. Where to unzip

Unzip the archive: it holds an `R3D` folder. Put this folder in the `Kits` folder of your project:

```text
MonProjet/
    MonProjet.jenga
    src/main.cpp
    Kits/
        R3D/          <- the kit folder (it holds R3D.jenga)
```

A path with spaces or accents is fine (`C:\Users\First Last\Documents\Course\MonProjet`).

Or, for all your projects at once: copy the `R3D` folder once into `%LOCALAPPDATA%\Jenga\kits\` (type this path in
the address bar of the file explorer).

## 2. How the project finds the kit

In `MonProjet.jenga`, one line loads the kit, another plugs it into the project:

```python
from Jenga import *

with workspace("MonProjet", location="."):
    configurations(["Debug", "Release"])
    loadkit("R3D")                 # loads Kits/R3D/R3D.jenga
    with project("MonProjet"):
        consoleapp()
        language("C++")
        cppdialect("C++17")
        location(".")
        files(["src/**.cpp"])
        user3d()                   # headers, libraries, resources next to the exe
```

`loadkit("R3D")` searches, in this order: next to the `.jenga`, in the folders given by `kitpaths(...)`, in the
`JENGA_KITS` variable, in `%LOCALAPPDATA%\Jenga\kits`, at the workspace root, then in `Kits/` and `kits/`.

Do **not** write `dependson(["NKCore"])` or `include(".../NKCore.jenga")`: the modules (NKCore, NKRenderer...) are
not projects of your workspace, they are the libraries of the kit, and `user3d()` links them all. There is no
`nkentseu.jenga` in the kit: that is normal, this file builds the engine, it is not needed to use it.

## 3. Try the examples

1. Copy `R3D/Exemples/MonProjetR3D` wherever you like (for example in `Documents\Course\`).
2. Copy the `R3D` folder (the whole kit) into `MonProjetR3D/Kits/`.
3. In a terminal opened in `MonProjetR3D`:

```text
jenga build
jenga run
```

In NKCode: File menu, "Ouvrir un workspace (.jenga)...", pick `MonProjetR3D.jenga`, then build and run as usual
(NKCode calls the same `jenga build`). The two commands above are the tested way.

The window shows a light floor, a yellow cube and a blue sphere. `MonProjetVR` is prepared the same way: the window shows
what each eye of a simulated headset sees (no headset needed).

## 4. A project from scratch

1. Create a `MonProjet` folder, with a `src` folder and a `Kits` folder.
2. Put the `R3D` folder in `Kits`.
3. Write `MonProjet.jenga` as in section 2, and your `src/main.cpp` (start from the one in `MonProjetR3D`).
4. `jenga build`, then `jenga run`.

## 5. "Not found": what to do

- **`loadkit: kit 'R3D' introuvable. Endroits fouilles, dans l'ordre : ...`**: Jenga lists every folder it searched.
  Check that one of them holds `R3D/R3D.jenga` (and not `R3D/R3D/R3D.jenga`: unzipping may have added one folder
  too many). Or give the path: `loadkit("C:/Course/Kits/R3D")` (with `/`, not `\`).
- **`name 'user3d' is not defined`**: the `loadkit("R3D")` line is missing, or it comes after the project.
- **`'NKCore/...h' file not found`**: `user3d()` is missing in the project.
- **`depends on unknown project 'NKCore'`**: remove `dependson(["NKCore"])` (see section 2).
- **`Le module NKCore vient de deux constructions differentes`**: you load two kits from different deliveries.
  Take kits from the same delivery, or the R3D kit alone (it holds NKXR).

## 6. Black window, choosing the API or the card

With this kit, a window that only shows its clear colour no longer has the cause of 22 October (see above). To try
another API or another card, set two environment variables before starting the program (in a `cmd` terminal):

```text
set NK_GFX_BACKEND=opengl      (or vulkan, dx11, dx12)
set NK_GPU=nvidia          (or amd, intel, dediee, integree, or a number: 0, 1...)
jenga run
```

`NK_GFX_BACKEND` picks the API tried first; `NK_GPU` picks the card (useful on a laptop with two cards, Intel and
NVIDIA). The program log names the API and the card it kept. If the window stays black, send this log to your
teacher, with the kit number ({VERSION}).

## 7. What the kit needs

- On Windows: the NKCode compiler (clang 18, libc++) or llvm-mingw 18. Another compiler (MSVC, MSYS2 gcc) does not
  link these libraries.
- On a Mac: macOS 12 or newer, Xcode's tools and Jenga 2.12.1 or later (section 8).
- On Linux: x86_64, glibc 2.35 or newer (Ubuntu 22.04 or newer), clang or gcc, the packages of section 9 and Jenga
  2.12.1 or later.
- Jenga 2.12.0 or later: the one in NKCode 1.7.2 (tested with this kit).
- The "Prague" physical sky is not in the kit (19 MB): the default sky works without it.

## 8. On a Mac (macOS 12 or newer)

**The limit first: this macOS kit was tested on GitHub's macOS machines (Apple silicon and Intel), not yet on a
real Mac. On a Mac, VR runs in the simulator, without a headset.** If something fails on your Mac, send the log to
your trainer with the kit number ({VERSION}).

1. **Take your Mac's archive** (Apple menu, "About This Mac"): "Chip Apple M1, M2...":
   `R3D-{VERSION}-macos-arm64-appleclang-libcxx-statique.zip`; "Processor Intel":
   `R3D-{VERSION}-macos-x86_64-appleclang-libcxx-statique.zip`.
2. **The tools**: Xcode's, once (in Terminal: `xcode-select --install`), and Jenga 2.12.1 or later. In NKCode for
   Mac, the built-in terminal already has the `jenga` command. Without NKCode: Python 3, then
   `git clone https://github.com/Rihen-Universe/Jenga` and, in each Terminal, `export PYTHONPATH=<the cloned Jenga
   folder>`; the command is then `python3 -m Jenga` instead of `jenga`.
3. **The kit folder**: as on Windows (sections 1 and 2), the `R3D` folder in `MyProject/Kits/`, or once for all
   your projects in `~/.jenga/kits/`. The `.jenga` file of section 2 does not change.
4. **Build and run**: `jenga build`, then `jenga run`.
5. **The graphics API**: Metal first, then OpenGL, then software rendering; Vulkan is not in this kit. To try
   another one, before `jenga run`: `export NK_GFX_BACKEND=opengl` (or `metal`, `software`).
6. **VR** (`MonProjetVR` example): the NKXR simulator, the virtual head, no headset. `NK_XR_BACKEND=openxr` (a real
   headset) is refused on a Mac with the message "Backend OpenXR non porté sur cette plateforme": the program says
   so and stops cleanly.

Tested on GitHub's machines, with this kit alone and the published Jenga, in a folder with spaces and accents: a 3D
project written from scratch (built, run, its image checked), a VR project written from scratch (the simulator,
both eyes checked), both examples, and R3D loaded with the NKXR kit of the same release.

## 9. On Linux (x86_64)

**The limit first: this Linux kit was tested on GitHub's Ubuntu 22.04 and 24.04 machines (virtual screen, Mesa's
software OpenGL), not yet on a learner's computer with a real graphics card. On Linux, VR runs in the simulator,
without a headset.** If something fails, send the log to your trainer with the kit number ({VERSION}).

**The archive**: `R3D-{VERSION}-linux-x86_64-...zip` (only one for Linux), for a 64-bit PC Linux (x86_64) with glibc
2.35 or newer: Ubuntu 22.04 or newer, Linux Mint 21, Debian 12, Fedora 36... Only Ubuntu was tested. Unzip it: it
holds an `R3D` folder.

**System packages**, once, in a terminal (Ubuntu, Debian, Mint):

```text
sudo apt update
sudo apt install clang python3 git unzip libx11-dev libxrandr-dev libxext-dev libgl1-mesa-dev libasound2-dev
```

Fedora (not tested): `sudo dnf install clang python3 git unzip libX11-devel libXrandr-devel libXext-devel
mesa-libGL-devel alsa-lib-devel`.

**Jenga 2.12.1 or later**, once:

```text
git clone --branch v2.12.1 https://github.com/Rihen-Universe/Jenga ~/Jenga
echo 'export PYTHONPATH=~/Jenga' >> ~/.bashrc
echo 'alias jenga="python3 -m Jenga"' >> ~/.bashrc
```

Close the terminal and open a new one: the `jenga` command exists (it is `python3 -m Jenga`).

**The kit folder**: as on Windows (sections 1 and 2), the `R3D` folder in `MonProjet/Kits/`, or once for all your
projects in `~/.jenga/kits/`. The `MonProjet.jenga` of section 2 does not change. Then, in the project folder,
`jenga build` and `jenga run`.

**gcc instead of clang**: with only `g++` installed, Jenga takes it by itself; with both, `jenga build --toolchain
host-gcc`. The kit libraries come from clang, with the system libstdc++: gcc links them.

**Graphics API**: OpenGL (your card's driver, or Mesa), then software rendering; Vulkan is not in this kit.
`export NK_GFX_BACKEND=software` before `jenga run` tries software rendering. It is simplified: flat faces, no
edge smoothing, no shadows. The window is an X11 window: on a Wayland desktop it opens through XWayland, with
nothing to set.

**Without a graphics card on Ubuntu 22.04** (Mesa 23.2 software OpenGL, "llvmpipe"), the 3D project hangs at its
third frame: set `export NK_GFX_BACKEND=software`. On Ubuntu 24.04, Mesa's software OpenGL draws it. With a real
graphics card and its driver, this does not apply to you.

**VR** (example `MonProjetVR`): the NKXR simulator, a virtual head, no headset. `NK_XR_BACKEND=openxr` (a real
headset) is refused on Linux with the message "Backend OpenXR non porté sur cette plateforme": the program says so
and stops cleanly (code 2).

Tested on GitHub's Ubuntu 22.04 and 24.04 machines, with this kit alone, the packages above and the published
Jenga, in a folder with spaces and accents: a 3D project written from scratch (built by clang and by gcc, run with
OpenGL and with software rendering, its image checked; on 22.04, with software rendering only, see above), a VR
project written from scratch (the simulator, both eyes checked), both examples, and R3D loaded
with the NKXR kit of the same release.
