---
titre: NKGui : rendre une liste de dessin sans GPU
resume: NkGuiDrawListRaster rend une NkGuiDrawList en pixels RGBA8 sur le processeur, sans fenêtre ni carte graphique, avec les mêmes découpes et les mêmes modes de mélange que le dorsal OpenGL. Pour les bancs, les sondes et l'export PNG.
ordre: 61
versions: dev
cles: nkgui rasterisation logiciel cpu drawlist pixels rgba8 export png banc sonde melange bilineaire clip
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Pourquoi il existe

NkUIDesign exporte une page en PNG (05/09/2026). Ce qu'il exporte, c'est ce que la toile dessine : une
`NkGuiDrawList`. La liste appartient à NKGui ; ce qui la rend en pixels sans GPU appartient donc à NKGui aussi, la
couche du dessous, et pas à l'application qui en a eu besoin la première.

Avant de l'écrire, on a mesuré ce qui existait. NKCanvas a bien un dorsal logiciel et une cible hors écran, mais son
contexte s'initialise sur une fenêtre (`NkSoftwareContext::Initialize(const NkWindow &, ...)`). Sans fenêtre, il n'y
avait rien à réutiliser. Ce rasteriseur reste petit : il ne remplace pas le dorsal, il rend ce qu'une sonde ou un
export doit pouvoir prouver sans écran.

## Ce qu'il fait

- un triangle par triplet d'indices, testé par fonctions d'arête au centre du pixel, avec la règle haut-gauche : une
  arête partagée n'est couverte qu'une fois, donc un quad semi-transparent n'a pas de diagonale plus sombre ;
- la couleur et les uv interpolées par barycentre ; les textures échantillonnées en bilinéaire, bord répété (le filtre
  que le dorsal pose sur les polices et les images) ; une texture à un canal se lit comme un alpha sur du blanc ;
- la découpe par commande (`clipRect`), comme le dorsal ;
- les six modes de `NkGuiBlend`, avec les facteurs du dorsal OpenGL : Screen (ONE, ONE_MINUS_SRC_COLOR), Darken (MIN),
  Lighten (MAX), PlusLighter (ONE, ONE), Multiply (DST_COLOR, ZERO). Le mode Alpha est le « dessus » en alpha droit :
  sur une destination opaque (une page), il donne le même résultat que le GPU ; sur une destination transparente (une
  sélection exportée), il garde une couleur juste là où la formule du GPU assombrirait.

## Ce qu'il ne fait pas

- aucun anticrénelage de ses propres arêtes (le dorsal GPU n'en fait pas non plus sur ces listes) ;
- pas de mipmaps ;
- les textures sont référencées, pas copiées : garde-les vivantes jusqu'à la fin de `Rasteriser`.
