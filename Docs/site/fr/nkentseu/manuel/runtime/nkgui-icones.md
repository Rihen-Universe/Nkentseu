---
titre: NKGui : les icônes, un mécanisme sans vocabulaire
resume: NKGui dessine des pictogrammes par poignée opaque, sans connaître un seul nom d'icône. Ton application fournit son jeu et sa table de noms ; chaque glyphe est une découpe d'atlas ou un contour vectoriel qui se recolore et suit l'échelle sans flou.
ordre: 62
versions: dev
cles: nkgui icones icone pictogramme glyphe poignee atlas bitmap vectoriel path contour theme dpi
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Pourquoi il existe

Le 18/08/2026, on a mesuré qu'il n'existait aucun moyen de dessiner un pictogramme dans NKGui. Résultat : NKCraft
tenait 102 glyphes (une texture par icône), NKCode 91 autres de son côté, et le navigateur de ressources de Nogee
peignait un rectangle coloré là où la planche montrait un pictogramme. Près de 200 glyphes définis deux fois, et une
application qui s'en passait.

## La règle qui commande la conception

**NKGui ne connaît aucun nom d'icône, et n'en connaîtra jamais.** Pas d'énumération `NkGuiIcon`, pas de « dossier »,
pas d'« engrenage ». Le vocabulaire appartient au projet. Figer une énumération ici, ce serait écrire du code à défaire.

Donc ton application fournit son jeu **et** sa table de noms ; la bibliothèque te rend une **poignée opaque**, dont la
valeur n'a de sens que dans le jeu qui l'a produite. Tu dessines par poignée, jamais par énumération.

## Deux sources, une seule poignée

Un glyphe est de l'une ou l'autre nature, et tu n'as pas à t'en occuper au dessin :

- **Bitmap** : une découpe d'un atlas déjà rasterisé. C'est ce qui existe aujourd'hui (NKCraft, NKCode) ; le
  mécanisme l'accepte, sinon rien ne pourrait migrer.
- **Path** : des contours vectoriels dans une boîte unité [0, 1]², mis à l'échelle du rectangle demandé au moment du
  dessin.

Le vectoriel est la source, la rasterisation une étape de sortie (Rodolf, 18/08/2026). Un glyphe `Path` se recolore
par jeton de thème sans livrer un atlas par couleur, suit l'échelle de l'écran sans flou (on émet la géométrie à la
taille finale, il n'y a aucun échantillonnage) et reste modifiable dans NkUIDesign. Il s'appuie sur deux primitives
de la liste de dessin : `AddConvexPolyFilled` et `AddPolyline`.
