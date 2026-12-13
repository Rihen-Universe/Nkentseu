---
titre: Build, run and debug with Jenga
resume: Choose the target, build, run, debug, read the errors, run the tests, and build for the web and for a phone.
ordre: 60
cles: build run start debug jenga target project configuration release platform compiler output problems tests clean rebuild breakpoint web mobile android apk
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

NKCode does not compile by itself: it asks **Jenga** to do it, then shows you the result. This whole chapter assumes that a workspace with a `.jenga` file is open. See [Open or create a project](@/manuel/ouvrir-un-projet).

## Choose the target

![The build bar: the target pill, Run, Debug, Build, Rebuild all, Clean and Tests.](images/barre-construire.webp)

In the picture, from left to right: **1** the target pill; **2** Run; **3** Debug; **4** Build; **5** Rebuild all; **6** Clean; **7** Tests.

The **target pill**, in the top bar, tells what **Run** will build and start. A click opens it. It offers four choices:

- the **project**: a workspace sometimes holds several, like a library, a tool and a game. Pick the one to build, or all of them;
- the **configuration**: **Debug** to look for errors (breakpoints, checks), **Release** for speed, or both one after the other;
- the **platform**: Windows, Linux, Android, Web… and the target processor (x86_64, arm64). Jenga builds for this pair;
- the **compiler** that Jenga uses. **Auto** takes the best one it found on your machine.

Esc closes the selector, and the pill shows your choice. NKCode keeps it with the workspace.

## Build

The **hammer** (or **Ctrl+B**) compiles the chosen target with Jenga. The bottom panel shows each step and each error. In a terminal, the same thing is written `jenga build`.

## Run

The **green triangle** (or **Ctrl+R**) rebuilds what changed, then starts your program. What your program prints arrives in the **Output** panel. The **Stop** entry of the **Run** menu stops the build or the program started by NKCode.

## Debug

**F5** starts your program under the debugger (`jenga gdb`), with your breakpoints. Set a breakpoint with a click in the editor gutter, or with **F9** on the line. The **Debug** menu also offers **Debug and Run Immediately**, **Toggle Breakpoint** and **Remove All Breakpoints**.

## The other buttons

| Button | What it does |
|---|---|
| **Rebuild all** | Cleans, then recompiles the whole target. Useful when a change does not seem to take effect. |
| **Clean** | Deletes the objects and the programs of the target. |
| **Tests** | Builds, then runs the tests of the project. The results open in a window. The button stays off if there is no test. |

The **Run** menu holds the same gestures with their full names: **Run**, **Stop**, **Run Build Task**, **Rebuild**, **Clean**, **Run Tests**, and **Extract a Kit…**.

## Read the output and the problems

![The Problems panel open: the filter, the error and warning counters, the list by file and the error count in the status bar.](images/problemes-panneau.webp)

In the picture: **1** the filter; **2** the number of errors and warnings; **3** the list, grouped by file; **4** the panel button, with the total; **5** the errors, repeated in the status bar.

Both panels are in the small strip at the bottom left.

- **Output**: Jenga's log (each compiled file, each error), and, below it, what your program prints when **Run** starts it.
- **Problems**: each error and each warning of the last build, grouped by file. A click takes you to the line. The field filters, and the buttons sort by severity. A badge counts the errors. **F8** goes to the next problem in the code, **Shift+F8** to the previous one.
- **Profiling**: what your program measures (frames per second, durations) while it runs.

Only one bottom panel is open at a time: the strip switches from one to the other.

## Build for the web

The **Run** menu contains **Web: serve a folder or open a local address…**. It opens the Web panel.

1. Choose a folder: the web output of a Jenga project, or any website.
2. NKCode serves it on `127.0.0.1`, never anywhere else. You stop it when you want.
3. The **Preview** shows the page inside NKCode.

If a server is already running, for example on `http://127.0.0.1:3000`, give its address: it opens as it is. For a Jenga project, `jenga run --platform web`, in the terminal, does the same in one command.

## Build for a phone

The **Run** menu contains **Mobile: devices, ABIs and emulators…**. It opens the Mobile panel.

- Choose the phone or the emulator that will receive your application, and its architecture (ABI). The **Build and run** button makes the APK (Android) or the HAP (HarmonyOS), installs it and starts it.
- A phone plugged in by USB, with USB debugging turned on, shows in the list, like the Android and HarmonyOS emulators. You can start them, stop them and delete them.
- The **certificate** signs the application: the debug one to try it, yours to publish it.
- The panel also tells what is missing to build (the SDK, the NDK) and how to install it.

Enlarge the panel to see everything. The device pill, next to the target, changes the device without reopening the panel.

## If the build fails

1. Open the **Problems** panel and read the first error: the next ones often come from it.
2. Try **Rebuild all**.
3. Check the **target pill**: the right project, the right platform, the right configuration.
4. See whether your compiler is detected: **Home > Toolchains**.
5. If Jenga seems too old for your `.jenga` file, update it: see [Update NKCode and Jenga](@/manuel/mettre-a-jour).
