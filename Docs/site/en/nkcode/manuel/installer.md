---
titre: Install NKCode and start it
resume: Where to download NKCode, how to install it without administrator rights, what to do if Windows or your antivirus complains, and what you see the first time you start it.
ordre: 10
cles: install installation download setup exe windows smartscreen antivirus defender version first start jenga compiler
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What you install

NKCode is a code editor. You use it to write, build and run programs. It runs on your machine, and writing code needs no account: everything works offline.

NKCode brings its own **Jenga**, the tool that builds the projects of the Nkentseu family. You do not need to install Jenga separately, and you do not need Python.

## Download

The versions of NKCode are published on the releases page: `github.com/Rihen-Universe/NKCode-Beta/releases`. You can also open it from NKCode, with the menu **Help > Release Notes**.

Each release contains the following files:

| File | For whom |
|---|---|
| `NKCode-win64.zip` | 64-bit Windows. An archive: you extract it, you start the program. |
| `NKCode-linux-x86_64.tar.gz` | 64-bit Linux. |
| an installer that ends with `win64-setup.exe` | Windows, when the release offers one: you double-click it. |

> [!note] Two variants of the installer
> The **complete** installer also contains a C and C++ compiler. Pick it if you have no compiler on your machine yet. The simple installer uses the ones NKCode finds on your machine.

## Install

![The path of an installation in four steps: download, install, accept the Windows warning if needed, first start.](images/installer-chemin.webp)

Read the steps from left to right. Step **3** only happens if Windows or your antivirus objects.

**With the archive** (Windows):

1. Extract `NKCode-win64.zip` into a folder where you can write, for example in your personal folder. Avoid `Program Files`: NKCode could not update itself there.
2. Open the `NKCode` folder, then double-click `NKCode.exe`.

**With the archive** (Linux): `tar xzf NKCode-linux-x86_64.tar.gz`, then start the program in the `NKCode` folder.

**With the installer**: double-click the file, follow the screens, then start NKCode from the Start menu. The installation is **per user**: it does not ask for administrator rights.

## If Windows or your antivirus complains

NKCode is not yet signed by a publisher that Windows knows. So two things can happen.

- **SmartScreen**, the Windows filter, shows a blue screen that speaks of an unknown publisher. Click **More info**, then **Run anyway**.
- **Your antivirus** puts the installer or the built-in compiler in quarantine. This is a false alarm: the name of the detection often ends with `!ml`, which means a statistical model guessed, without recognizing a known virus. If you downloaded the file from the releases page, you can restore it from your antivirus quarantine.

Always download NKCode from the releases page named above, never from another address.

## The first start

![The NKCode Home page at the first start, with the version and the Guide button marked.](images/installer-accueil.webp)

In the picture: **1** the NKCode and Jenga versions; **2** the **Guide** button.

When it starts, NKCode opens the **Home** page. You see quick actions there: create a workspace, open a folder, clone a Git repository, open an example. The chapter [Open or create a project](@/manuel/ouvrir-un-projet) explains them one by one.

To know your version, open **Help > About NKCode**. You can also run `NKCode --version` in a terminal: NKCode prints its version without opening a window.

## The built-in guides

NKCode contains interactive guides. They show each part of the program, step by step, and they resume where you left them. Open them with **Help > Interactive guides…**, or with the **Guide** button on the Home page. A guide points at things: it never clicks for you.

## Next

- [The NKCode window](@/manuel/la-fenetre): where everything is.
- [Open or create a project](@/manuel/ouvrir-un-projet).
