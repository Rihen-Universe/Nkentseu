# NKXR kit {VERSION}: virtual and augmented reality for Nkentseu

(French version: `LISEZMOI.md`.)

For Windows x86_64, built with clang 18 and libc++ (the NKCode compiler, llvm-mingw), in Debug and Release.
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

The NKCode compiler (clang 18, libc++) or llvm-mingw 18, and Jenga 2.12.0 or later: the one in NKCode 1.7.2.
