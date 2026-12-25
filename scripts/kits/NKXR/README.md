# NKXR kit {VERSION}: virtual and augmented reality for Nkentseu

(French version: `LISEZMOI.md`.)

For Windows x86_64 (clang 18 and libc++, the NKCode compiler, llvm-mingw), for macOS (Apple's compiler, libc++;
Apple silicon and Intel Macs, see "On a Mac") and for Linux x86_64 (clang and the system libstdc++, see "On Linux"),
in Debug and Release.
NKXR opens an XR session, gives the pose of the head and of each eye, and submits the images to the headset. Without
a headset, it starts in **simulator** mode (a virtual head): everything builds and runs on an ordinary computer.

## This kit, or the R3D kit?

- **You draw with NKRenderer** (the 3D rendering courses): take the **R3D kit**. It holds NKXR since its version
  1.1.0, with a `MonProjetVR` example. Do not add this kit.
- **You draw yourself with NKRHI, or without rendering**: this kit is enough (NKXR and its dependencies, down to
  NKWindow).

Loaded together in one project, R3D and NKXR only mix when they come from the **same delivery** (same version
number): Jenga then links each module once. Two different deliveries are refused, with the message
`Le module NKCore vient de deux constructions differentes`.

## What changed since the previous version

Version {VERSION} replaces NKXR 1.0.0 (22 October 2026):

- Built with the December 2026 engine, in the same delivery as R3D {VERSION}.
- The kit number shows: Jenga prints `[kit NKXR {VERSION}] charge depuis <folder>` when it loads the kit.
- The "one module, one origin" guard (see above).
- This README (where to put the kit, how the project finds it, what to do when it is not found).

## Where to put the kit, how the project finds it

Put the `NKXR` folder in the `Kits` folder of your project (`MonProjet/Kits/NKXR/NKXR.jenga`), or once for all your
projects in `%LOCALAPPDATA%\Jenga\kits\`. Then, in `MonProjet.jenga`:

```python
from Jenga import *

with workspace("MonProjet", location="."):
    configurations(["Debug", "Release"])
    loadkit("NKXR")
    with project("MonProjet"):
        consoleapp()
        language("C++")
        cppdialect("C++17")
        location(".")
        files(["src/**.cpp"])
        usenkxr()
```

Do not write `dependson(["NKCore"])`: the modules are the libraries of the kit, `usenkxr()` links them.

## Useful variables

- `NK_XR_BACKEND=openxr`: a real headset through OpenXR (otherwise, the simulator).
- `NK_XR_SIM_POSE="yaw,pitch,x,y,z"`: freezes the simulator head.
- `NK_GFX_BACKEND` (vulkan, opengl, dx11, dx12) and `NK_GPU` (nvidia, amd, intel, dediee, integree, or a number):
  the API and the graphics card.

## "Not found": what to do

`loadkit: kit 'NKXR' introuvable`: Jenga lists every folder it searched. Check that one of them holds
`NKXR/NKXR.jenga` (and not `NKXR/NKXR/NKXR.jenga`), or give the path: `loadkit("C:/Course/Kits/NKXR")`.

## What the kit needs

On Windows: the NKCode compiler (clang 18, libc++) or llvm-mingw 18, and Jenga 2.12.0 or later: the one in NKCode
1.7.2. On a Mac: macOS 12 or newer, Xcode's tools and Jenga 2.12.1 or later (see "On a Mac"). On Linux: x86_64,
glibc 2.35 or newer (Ubuntu 22.04 or newer), clang or gcc, a few packages and Jenga 2.12.1 or later (see "On
Linux").

## On a Mac (macOS 12 or newer)

**Limit: this macOS kit was tested on GitHub's macOS machines (Apple silicon and Intel), not yet on a real Mac. On a
Mac, VR runs in the simulator, without a headset**: `NK_XR_BACKEND=openxr` is refused there with the message
"Backend OpenXR non porté sur cette plateforme" (the program says so, it does not crash).

- Your Mac's archive (Apple menu, "About This Mac"): Apple chip, `...-macos-arm64-...zip`; Intel processor,
  `...-macos-x86_64-...zip`.
- Xcode's tools (`xcode-select --install`) and Jenga 2.12.1 or later: the `jenga` command of NKCode for Mac's
  terminal, or `python3 -m Jenga` with https://github.com/Rihen-Universe/Jenga in `PYTHONPATH`.
- The `NKXR` folder in `MyProject/Kits/`, or once for all your projects in `~/.jenga/kits/`. The `.jenga` file above
  does not change. Then `jenga build` and `jenga run`.
- The simulator runs even without a window: each eye's pose and field of view come from `LocateViews`, as with a
  headset.

Tested on GitHub's machines with this kit alone and the published Jenga: a VR project written from scratch (built,
run, the image of both eyes checked: the gap between the eyes shows).

## On Linux (x86_64)

**Limit: this Linux kit was tested on GitHub's Ubuntu 22.04 and 24.04 machines, not yet on a learner's computer. On
Linux, VR runs in the simulator, without a headset**: `NK_XR_BACKEND=openxr` is refused there with the message
"Backend OpenXR non porté sur cette plateforme" (the program says so, it does not crash).

- The archive: `NKXR-{VERSION}-linux-x86_64-...zip`, for a 64-bit Linux with glibc 2.35 or newer (Ubuntu 22.04 or
  newer; only Ubuntu was tested).
- System packages, once, in a terminal (Ubuntu, Debian, Mint):

```text
sudo apt update
sudo apt install clang python3 git unzip libx11-dev libxrandr-dev libxext-dev libgl1-mesa-dev libasound2-dev
```

- Jenga 2.12.1 or later: `git clone --branch v2.12.1 https://github.com/Rihen-Universe/Jenga ~/Jenga`, then
  `export PYTHONPATH=~/Jenga`; the command is `python3 -m Jenga` (or `alias jenga="python3 -m Jenga"`). The R3D
  kit README (section 9) says it step by step.
- The `NKXR` folder in `MonProjet/Kits/`, or once for all your projects in `~/.jenga/kits/`. The `MonProjet.jenga`
  above does not change. Then `jenga build` and `jenga run`. gcc works too: alone, Jenga takes it; with clang,
  `jenga build --toolchain host-gcc`.
- The simulator runs even without a window: each eye's pose and field of view come from `LocateViews`, as with a
  headset.

Tested on GitHub's Ubuntu machines with this kit alone, the packages above and the published Jenga: a VR project
written from scratch (built, run, the image of both eyes checked: the gap between the eyes shows).
