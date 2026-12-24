---
classe: NkWindowPlace
---
# NkWindowPlace

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Place retenue d'une fenêtre principale : écran, position et taille normales, état agrandi, enregistrés à la fermeture et rendus à l'ouverture.

## Description

```text
NkWindowPlace.h — LA PLACE RETENUE D'UNE FENETRE (21/12/2026, fenetres-place-1)
POURQUOI (Rodolf, 20/12 05:11) : « pourquoi quand vscode [est] ferme sur l'autre ecran, si je l'ouvre il s'ouvre sur
l'autre ecran, pareil que l'explorateur et plusieurs autres applications, mais c'est pas le cas pour nos
applications ? », puis « retienne la position et la taille, maximiser ou non etc. ». NKWindow ne retenait rien :
chaque ouverture recentrait la fenetre sur l'ecran principal (GetWindowPlacement ne servait qu'au plein ecran).
CE QUI EST RETENU, par application et par fenetre principale : l'ecran (son nom systeme et son rectangle), la
position et la taille NORMALES (celles d'avant l'agrandissement), l'etat agrandi.
OU : <reglages de l'utilisateur>/<application>/fenetre_<cle>.place. C'est le dossier ou nos applications rangent
  deja leurs reglages : NkDirectory::GetAppDataDirectory (%APPDATA% sous Windows, ~/.config ailleurs), puis le nom
  de l'application (Unkeny y a %APPDATA%/UnkenyEditor/, le lanceur du kit %APPDATA%/<application>/
  recents_lanceur.cfg). Jamais dans Documents. <cle> : le `name` de la configuration (deux fenetres principales
  d'une meme application ont donc deux places si elles ont deux noms).
⚠️ AUCUN CHAMP NEUF DANS NkWindowConfig NI DANS NkWindowData : leurs en-tetes sont lus par tout le depot, et un champ
   de plus aurait fait reconstruire chaque application pour une donnee que le dorsal sait garder seul. L'agrandi en
   attente d'une fenetre nee cachee vit dans une propriete Win32 de la fenetre, comme la place d'avant le plein ecran
   (NkWin32Window.cpp). Une application qui ne veut pas de place pose NK_PLACE=0 ; une fenetre fixe n'en a pas.
QUAND : enregistree par Close (donc aussi par le destructeur), rendue par Create avant la premiere apparition.
LA GARDE : une place entierement visible sur les ecrans branches est rendue telle quelle. Sinon : si l'ecran retenu
  n'existe plus, la fenetre revient sur l'ECRAN PRINCIPAL (Rodolf, 28/09 : « quand plusieurs ne sont pas branches, la
  mettre sur l'ecran principal ») ; s'il existe mais que la fenetre en debordait, elle y est ramenee ENTIEREMENT,
  bornee a sa zone de travail (sans la barre des taches). `NkPlaceRestore` est une fonction PURE : le banc lui donne
  une liste d'ecrans simulee (deux, puis un seul).
QUI N'EN A PAS :
  - une fenetre qui n'est pas principale : externe, enfant, outil, modale, plein ecran, sans activation, transparente,
    toujours devant, traversee par la souris, ou non redimensionnable (les ecrans de demarrage, les outils fixes) ;
  - une application qui impose sa taille : `--taille=` sur sa ligne de commande ;
  - un banc ou une sonde : NK_FENETRE_CACHEE, NK_SONDE, NK_FENETRE_TAILLE. Ils ne lisent ni n'ecrivent la place de
    l'utilisateur. NK_PLACE_DOSSIER=<dossier> : un banc lit et ecrit SA place dans ce dossier, jamais ailleurs ;
  - tout le monde si NK_PLACE=0.
CONTRE-EPREUVES (NK_PLACE_MUTATION) : `sans-sauvegarde` (Close n'ecrit rien), `sans-ramener` (la place retenue est
  rendue telle quelle, meme hors des ecrans).
PAR SYSTEME : Win32 la tient dans son dorsal (GetWindowPlacement, la zone de travail de chaque ecran, l'agrandi
  rendu a la premiere apparition). X11 et macOS passent par `NkPlaceReturnGeneric` / `NkPlaceRetainGeneric`,
  ecrites avec l'interface publique de NkWindow seule (EnumerateMonitors, GetPosition, SetSize...) : la taille y est
  celle de la zone client, et une fenetre fermee agrandie garde la taille normale de sa place precedente. Wayland
  n'en a pas : le compositeur place les fenetres, un client ne le peut pas.
```

## Exemple compilé

`Docs/exemples/Runtime/NKWindow/place.cpp` : compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée au fichier `.attendu` voisin.
