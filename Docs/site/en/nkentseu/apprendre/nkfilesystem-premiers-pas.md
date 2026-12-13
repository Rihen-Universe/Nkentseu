---
titre: Your first program with NKFileSystem
resume: In five steps, you build a path, you write and read a file, you walk through a directory and you are told about a change.
ordre: 80
versions: dev
cles: tutorial first steps file directory path read write watcher
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

All the code in this tutorial is real: these are programs from `Docs/exemples/`, compiled and run each time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKFileSystem to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKFileSystem", "NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Step 1: a path

An [[NkPath]] cuts a path into pieces without touching the disk.

{{extrait:System/NKFileSystem/chemins#decouper}}

## Step 2: join a path

The `/` sign adds a piece.

{{extrait:System/NKFileSystem/chemins#assembler}}

## Step 3: write and read a file

[[NkFile]] writes and reads a text in a single call.

{{extrait:System/NKFileSystem/fichiers#tout_d_un_coup}}

## Step 4: walk through a directory

[[NkDirectory]] creates, lists and deletes directories.

{{extrait:System/NKFileSystem/dossiers#creer}}

{{extrait:System/NKFileSystem/dossiers#lister}}

## Step 5: be told about a change

An [[NkFileWatcher]] calls your code when a file changes.

{{extrait:System/NKFileSystem/surveillance#surveiller}}

## What next

- Read [NKFileSystem: paths, files and directories](@/manuel/system/nkfilesystem) for bytes, copying, attributes and traps.
- All the complete examples are in [The NKFileSystem examples](@/guides/exemples-nkfilesystem).
