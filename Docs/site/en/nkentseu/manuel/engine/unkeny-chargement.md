---
titre: Unkeny: the loading screen (startup and opening a project)
resume: When Unkeny starts and when a project opens, a small card with no title bar tells what the editor is loading (window and rendering, fonts, interface and scene, project, first frame) instead of a black screen or a frozen window. The same card as NKCode, in Unkeny's colors.
ordre: 54
menu: Loading screen
rubrique: demarrer
cles: unkeny loading loading screen loader startup splash open project launcher home steps fonts rendering scene first frame frozen window black screen nkcode theme
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page redone on the model of unkeny-guide-essai (07/12/2026). The old animation is removed from the display; its file stays in images/:
- ![Animation: the loading screen, its bar moving and its steps (reading the project, images, scripts, ready).](images/unkeny-chargement-ecran.svg)
  Reason: an animated diagram, not the real card; the real capture, below, shows what you will see.
-->

# Unkeny's loading screen

This page shows you the small card that appears while Unkeny gets ready, so you know nothing is stuck.

## At startup

When you start Unkeny, a small card appears in the middle of the screen, with no title bar. It says what you asked for and the current step, with a bar that moves.

The title depends on what you start. With nothing, it says "Démarrage" (startup). With a project, it says "Ouverture de Foret" (opening Foret). For a new project, it says "Création de Neige" (creating Neige).

![The real card at startup: the title "Démarrage", the step "Fenêtre et rendu…" and its bar.](images/unkeny-chargement-capture.webp)

The steps then go by: the window and rendering, the fonts, the interface, the project, the first frame.

When the editor has drawn its first two frames, it appears and the card closes. You never get a black screen.

## When you open a project

The same card shows over the editor when you open from the Accueil (Home), the launcher or the **Fichier** (File) menu. It says "Ouverture de" and the project name. It keeps moving while the editor loads.

A small project opens so fast that the card does not appear: it only comes after 150 ms (milliseconds) of loading. Once shown, it stays at least 0.4 s, so it does not flicker.

## Going further

### When it does not show

Never in the modes with no window (`--selftest`, `--construire=`, `--cuire=`, `--jouer-essai=`), nor with `--fenetre-cachee` or `NK_FENETRE_CACHEE=1`. Outside Windows for now, the window shows as before.

The card is NKCode's, in the colors of Unkeny's theme (dark, or light under `--theme=clair`). It lives on its own thread: it keeps moving even when the editor is busy.

### The command lines

| You start | The title |
| --- | --- |
| `UnkenyEditor.exe` | Démarrage |
| `UnkenyEditor.exe --projet=D:/Jeux/Foret` or a double-click on `Foret.nkprojet` | Ouverture de Foret |
| `UnkenyEditor.exe --nouveau-projet=D:/Jeux/Neige` | Création de Neige |
| `UnkenyEditor.exe --scene=…/Niveau1.nkscene` | Ouverture de Niveau1 |

### The bench

The console keeps each event with its time: `[chargeur]   412 ms : etape ecran=1 Polices…`. The bench `Tests/agents_14-10/unkeny-chargeur-1/banc.sh` (with `NK_ECRAN_CHARGEMENT_ESSAI=1`) checks that the card opens before the window, the steps in order, the closing after two frames and no card under `--selftest` or without a window. Each witness has its counter-test through `NK_CHARGEUR_MUTATION`: `jamais-ferme`, `tard`, `partout`, `etape-oubliee`, `trop-tot`.

The 150 ms and 0.4 s rule has its own bench (`unkeny-chargeur-2/banc.sh`, with `NK_CHARGEUR_ATTENTE_MS=250`) and its counter-tests `sans-delai`, `sans-minimum` and `demarrage-sans-carte`.
