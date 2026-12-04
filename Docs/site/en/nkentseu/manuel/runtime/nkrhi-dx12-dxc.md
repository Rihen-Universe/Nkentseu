---
titre: NKRHI: DX12 and the DXC compiler
resume: Why the DX12 backend needs Microsoft's DXC compiler, where it comes from, how to fetch and verify it, and how an application finds it.
ordre: 51
cles: nkrhi dx12 directx dxc dxcompiler dxil fxc shaders shader model signature authenticode
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Why DX12 needs it

The DX12 backend compiles its HLSL shaders at startup. With the DXC compiler (`dxcompiler.dll`), it produces DXIL
(Shader Model 6). Without it, it falls back to the old FXC compiler (Shader Model 5.1), which only accepts 16 samplers
per stage: NKRenderer's PBR shader declares more, its compilation fails ("X4510 maximum ps_5_1 sampler register index
(16) exceeded") and the application does not start on DX12.

## Where it comes from

From Microsoft's official release, <https://github.com/microsoft/DirectXShaderCompiler>, pinned version v1.9.2609
(archive `dxc_2026_09_29.zip`). Two files are used: `bin\x64\dxcompiler.dll` and `bin\x64\dxil.dll`. License: the
DirectX Shader Compiler "Microsoft Software License Terms" (`LICENSE-MS.txt` in the archive: use on Windows,
redistribution of the distributable files under conditions), plus `LICENSE-LLVM.txt` and `LICENCE-MIT.txt`.

These DLLs never go into the git repository.

## Fetching and verifying it

```
powershell -NoProfile -ExecutionPolicy Bypass -File Tools\Dxc\recuperer_dxc.ps1 -Destination C:\Rihen\outils_ext\dxc_v1.9.2609
```

The script refuses a destination inside the repository, then checks, before any use:

1. the SHA-256 of the archive, against the one written in the script AND the one GitHub publishes for that file;
2. the Authenticode signature of each DLL: valid, signed by Microsoft Corporation (authority "Microsoft Code Signing
   PCA");
3. it writes the DLL hashes to `VERIFICATION.txt`, next to it, to compare them later.

On any failure, it erases what it extracted and returns code 1.

## How an application finds it

NKRHI (`NkDirectX12Device.cpp`) loads only ONE `dxcompiler.dll`: the one next to the executable, by its full path. It
is the one the build copied there after checking its fingerprint. Neither the `PATH`, nor a variable, nor the Vulkan SDK
are read: they loaded a DLL nobody had checked (the Vulkan SDK one is a 1.9.0 build signed by LunarG).

When it is missing, DX12 writes it once in the log, with what to do:

```
[NkRHI_DX12][ERR] DXC INTROUVABLE : <executable folder>\dxcompiler.dll absente, illisible ou sans DxcCreateInstance.
DX12 retombe sur FXC (Shader Model 5.1, 16 echantillonneurs au plus) : les nuanceurs PBR ne compileront pas. A FAIRE : ...
```

Then the DX12 device refuses to start, right away (FXC, the old fallback, refused the PBR shaders after several
minutes of attempts): the application stops cleanly, without an image. The fix:
`Tools\Dxc\recuperer_dxc.ps1`, then rebuild the application with Jenga, or run with `--backend=vulkan`.
`NK_DISABLE_DXC=1` forces FXC (a bench tool).

## In the kits

A Windows kit that contains NKRHI (`scripts/MakeKit.py`) carries the two checked DLLs and their licences in
`Externes/dxc`; its usage function copies them next to the executable after each build. The kit refuses to be made when
the source is missing or a fingerprint differs.
