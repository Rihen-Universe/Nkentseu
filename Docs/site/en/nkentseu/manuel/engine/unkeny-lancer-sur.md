---
titre: Unkeny: run the game on a phone, an emulator or the browser
resume: After building for Android or for the Web, Unkeny installs and starts the game on a plugged-in phone, starts an emulator if it is asleep, or serves the page on 127.0.0.1 and opens the browser, like NKCode.
ordre: 45
menu: Run on mobile or web
rubrique: demarrer
cles: unkeny run on phone android adb emulator avd web browser local server 127.0.0.1 apk install
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

![The editor's "Run on" button sends the same game to a phone, an emulator or the browser.](images/unkeny-lancer-sur-cibles.svg)

## What "Run on" does

You built your game (**Build** window) for **Android** or for the **Web**. "Run on" puts it where you want to see it:

| The target | What Unkeny does |
| --- | --- |
| A plugged-in phone | `adb install -r` of the built APK, then `am start` of its activity |
| A running emulator | the same, on its serial (`emulator-5554`...) |
| A sleeping emulator (an AVD) | starts it, waits until it has finished booting, then installs and starts |
| The browser | a local server serves the folder of the page, on `127.0.0.1` only, then the browser opens it |

The Android identifier of the game is read from the `.jenga` file written by the build: it is the one the APK carries.
It is the one you chose in the **Application** tab of the Build window (General section, for example
`com.mystudio.mygame`, kept in the `.nkprojet` as `app.identifiant`); if you chose none, it is `com.unkeny.<project>`.
Once the game is published on Google Play, do not change it again: Google Play would see another game.

## From the Build window

When the build for Android or for the Web has **succeeded**, the **Log** tab of the Build window shows a **Run on**
band, between the log and its buttons:

1. The first line offers the targets that match your build: for an APK, every plugged-in phone and every emulator
   ("Émulateur : Pixel_7_API_34 (endormi)" when it sleeps); for the Web, the browser. Unkeny reads the list by itself
   the first time; **Actualiser** (refresh) reads it again (after plugging in a phone, for example). A phone that has not
   authorized USB debugging yet is shown greyed out, with its state.
2. Click the target, then **Lancer sur** *your target*: the second line tells what happens ("lancement…", then the
   served address, or "lancé sur emulator-5580"), in green when it is done, in red with the reason otherwise.

Nothing waits in the editor: reading the devices, starting the emulator and the server happen on the side, and the
editor stays smooth. A click while one of these tasks runs is refused (one at a time). **Closing the window stops what
it started**: the web server, and the emulator it woke up.

## From the command line

```
UnkenyEditor --construire=android --scene=MyScene.nkscene --lancer-sur=emulator-5554
UnkenyEditor --construire=android --scene=MyScene.nkscene --lancer-sur=avd:Pixel_7_API_34
UnkenyEditor --construire=web --scene=MyScene.nkscene --lancer-sur=web
```

`--servir=N` keeps the web server, or the emulator started by Unkeny, running for N seconds (600 by default), then
stops them. With `NK_FENETRE_CACHEE=1`, the emulator starts without a window and the browser does not open.

## Where Unkeny finds the tools

Like NKCode: the variable `NK_UNKENY_ADB` (or `NK_UNKENY_EMULATOR`, `NK_UNKENY_PYTHON`) forces a path; otherwise the
Android SDK, looked up in `NK_MOB_SDK`, `ANDROID_HOME`, `ANDROID_SDK_ROOT`, `%LOCALAPPDATA%/Android/Sdk`, then
`C:/Android/Sdk`. The web server is `python -m http.server` (Python is already there for Jenga).

A missing tool stops nothing: Unkeny says which one is missing and where it looked. The browser is always a target.

## What is safe

- The server only listens on `127.0.0.1`: nobody else on the network sees your game.
- Unkeny only stops what it started: the server, or the emulator it booted (`adb emu kill`, then its process). An
  emulator you had already opened stays open.
- The emulator starts with `-no-audio` and `-gpu host` (software rendering can freeze under a game).
