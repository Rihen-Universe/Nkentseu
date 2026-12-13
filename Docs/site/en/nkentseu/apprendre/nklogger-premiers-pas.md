---
titre: Your first program with NKLogger
resume: In five steps, you create a logger, write at several levels, choose the shape of the lines, write in a file and use the global logger.
ordre: 60
versions: dev
cles: tutorial first steps log logger console file level pattern
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

All the code in this tutorial is real: these are programs from `Docs/exemples/`, compiled and run each time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKLogger to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Step 1: a logger and its console

A [[NkLogger]] receives the messages. A [[NkConsoleSink]] writes them in the console.

{{extrait:System/NKLogger/premier_journal#creer}}

## Step 2: write at several levels

Each level has its function: `Trace`, `Debug`, `Info`, `Warn`, `Error`, `Critical`.

{{extrait:System/NKLogger/premier_journal#ecrire}}

The numbered braces are replaced by your values:

{{extrait:System/NKLogger/premier_journal#arguments}}

## Step 3: filter by severity

With a threshold, the less serious messages are ignored.

{{extrait:System/NKLogger/premier_journal#seuil}}

## Step 4: write in a file

Add a [[NkFileSink]], and the same logger also writes in a file.

{{extrait:System/NKLogger/fichiers#fichier}}

## Step 5: the global logger

So that you do not pass a logger everywhere, [[NkLog]] is one single logger, reached by the `logger` macro.

{{extrait:System/NKLogger/global_et_registre#global}}

## And now

- Read [NKLogger: write the log of your program](@/manuel/system/nklogger) for the patterns, the rotating files, the asynchronous logger and the traps.
- All the complete examples are in [The NKLogger examples](@/guides/exemples-nklogger).
