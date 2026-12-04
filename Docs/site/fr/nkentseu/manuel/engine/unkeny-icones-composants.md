---
titre: Unkeny : les icônes des composants
resume: Un seul endroit choisit l'icône d'un type de composant (les Détails, le menu « + Ajouter » et l'Outliner la reçoivent de lui), avec un jeu d'icônes interchangeable. Le défaut est le choix de Rodolf : la famille D pour l'interface, la famille A pour le Contenu, lues depuis les SVG ; le jeu d'avant et les tracés « rihen1 » restent derrière une variable.
ordre: 49
cles: unkeny éditeur icônes composants détails outliner menu ajouter jeu d'icônes rihen1 nk_unkeny_icones nkediteuricones famille couleur 16 px
---

# Les icônes des composants

Un composant se voit à trois endroits de l'éditeur : l'en-tête de sa carte (et l'arbre des composants) dans les
**Détails**, sa ligne dans le menu **« + Ajouter un composant »**, et, pour son entité, la ligne de l'**Outliner**.
Les trois demandent son icône au même module, `Editeur/NkEditeurIcones.h` : il n'y a qu'un endroit où l'icône d'un
type se choisit, et qu'un point de dessin.

## Ce que le module choisit

- `NkEditeurIconeDeCarte` : l'icône d'une carte des Détails (Transform, Sprite, Collisionneur, Corps...).
  `NkEditeurIconeDeCarteSur` regarde aussi l'entité : un corps **statique** a l'icône du décor.
- `NkEditeurIconeDeLibelle` : l'icône d'une ligne du menu ou d'un composant décrit du jeu, par son nom (« Sprite »,
  « Corps mou : Gelée », « Script : Porte.nkbp » pour un Blueprint, « Camera », « Ui ecran »...). Un nom inconnu
  rend la pièce de puzzle, l'icône des composants du jeu.
- `NkEditeurIconeDeEntite` : l'icône d'une entité dans l'Outliner, celle de son composant **principal**, comme la
  classe d'un acteur chez Unreal : l'interface et la caméra d'abord, puis la lumière, l'émetteur, le corps (rigide,
  statique ou mou), le son, le dessin, le script ; une entité nue a le cube.
- `NkEditeurDessinerIcone(dl, icone, case)` dessine l'icône dans une case (16 unités : à 16 px, une unité vaut un
  pixel). Une icône hors de l'énumération dessine la pièce de puzzle.

## Le jeu d'icônes

`NkJeuIcones` dit quel jeu est en service :

| Jeu | Comment il s'allume | Ce qu'on voit |
|---|---|---|
| `NK_RIHEN_AD` | le défaut | la famille D (le trait) pour l'interface : un SVG par type, lu dans `Applications/UnkenyEditor/data/icones/D/` (`composant_<nom>.svg`, et `composant_<nom>_16.svg` au-dessous de 28 px) ; le Contenu reste en famille A |
| `NK_AVANT` | `NK_UNKENY_ICONES=avant` | les icônes d'avant : les glyphes blancs des cartes, l'icône de la catégorie dans le menu, six « natures » dans l'Outliner |
| `NK_RIHEN1` | `NK_UNKENY_ICONES=rihen1` | 37 icônes tracées, une par type, une couleur par famille (rendu, physique, audio, animation, effets, interface, scripts, divers) |

Rodolf a choisi le 02/12/2026 : « A et D, exactement comme INDEX.html ». La famille A (la bande de couleur) habille le
Contenu, la famille D (le trait) l'interface ; les deux ont les mêmes couleurs, le même trait et les mêmes badges. Le
registre des textures de l'éditeur est branché une fois, à l'initialisation (`NkEditeurIconesBrancherTextures`) :
chaque SVG y est rasterisé une seule fois. Un SVG qui manque retombe sur le tracé « rihen1 », et l'éditeur le dit une
fois. `NkEditeurDessinerIconeInterface(dl, nom, case)` peint n'importe quelle icône D de l'inventaire par son nom
(« menu_annuler », « outil_deplacer »...) : c'est la porte des autres endroits de l'interface.
`NK_UNKENY_ICONES_DOSSIER=<svg_final>` lit une livraison telle quelle (`A\` et `D\` dedans).

## Toute l'interface en famille D

Depuis le 02/12/2026, TOUTE l'interface passe par cette porte unique : la barre de titre (réduire, agrandir, fermer),
l'onglet de la scène (le point de la scène modifiée, la croix), la barre d'outils (chaque bouton porte son icône devant
son libellé, et la marque des listes déroulantes est `outil_menu`), les boutons de lecture, les bascules de la vue, le
rail « Placer des acteurs » (ses onglets, chaque acteur, forme, effet, volume et matière simulée), l'Outliner (l'œil, le
cadenas, la racine « Scène »), les Détails (les pastilles des catégories, la case « actif », le menu « ⋮ », les gestes
des scripts), les onglets des panneaux, la barre d'état (le mode, les compteurs), chaque entrée de menu qui a une ligne
dans l'inventaire, la page Animateur, et l'éditeur de Blueprint (sa barre, Simuler, Fermer, la barre du débogage).

- Une entrée de menu, un acteur du rail ou un onglet de panneau trouve son icône par son LIBELLÉ :
  `NkEditeurIconeInterfaceDeLibelle(libelle)` (une table, d'après l'inventaire ; le libellé entier, ou son début pour
  les entrées qui varient, comme « Importer ici… »). Un nom préfixé `A/` est lu dans la famille A : c'est le cas du
  menu Appareil, que l'inventaire range en A.
- `NkEditeurDessinerBoutonIcone(dl, police, case, nom, libelle, couleur)` peint l'icône et le libellé, centrés ensemble.
- Hors de la famille D (`NK_UNKENY_ICONES=avant` ou `rihen1`), chaque endroit garde son dessin ET sa place d'avant :
  aucun bouton ne s'élargit pour une icône qu'il ne peint pas.
- Ce qui reste écrit : le pied de la barre d'état (Tutoriel, Capture, Direct, Mise à jour) est peint par le kit commun
  (NKEditorKit), que NKCode partage ; ses icônes viendront avec lui. Les flèches de repli de l'arbre de l'Outliner sont
  aussi peintes par le kit. Les nœuds du Blueprint (le point d'arrêt sur un nœud) sont dans le canevas du kit.

Le jeu choisi s'ajoute en un seul endroit : une valeur
de `NkJeuIcones`, puis son dessin dans `NkEditeurDessinerIcone`. Les Détails, le menu et l'Outliner n'ont rien à
changer. Les icônes des **fichiers** du Contenu se choisissent, elles aussi, à un seul endroit :
`NkEditeurNatureFichier` (`Editeur/NkEditeurContenu.cpp`).

Ce sont nos dessins : des traits, des disques et des triangles, sans image ni police. On reprend l'esprit d'Unity et
d'Unreal (une silhouette simple par type, une couleur par famille), jamais leurs icônes, qui sont protégées.

## Le banc

`UnkenyEditor --banc-icones` prouve :

- chaque icône du jeu « rihen1 » a des pixels à 16 px et reste dans sa case, et deux icônes diffèrent d'au moins
  8 pixels ;
- sur la vraie trame, les Détails, le menu et l'Outliner peignent l'icône que le module choisit, et la même : le
  corps rigide se retrouve au pixel dans les trois endroits ;
- par défaut, le jeu A + D : les trois endroits peignent les icônes du module (`NK_UNKENY_ICONES=avant` : aucune) ;
- une entité détruite, une icône hors de l'énumération, un libellé nul et l'avalanche (2 000 dessins) tiennent.

`UnkenyEditor --banc-icones-inventaire` prend l'inventaire de la livraison (`data/icones/INVENTAIRE_ICONES.md`, à côté
des SVG) pour référence, et prouve :

- chaque icône de l'inventaire est trouvée (ses deux fichiers) et chaque SVG des dossiers est dans l'inventaire ;
- chacune se rasterise non vide, et pas pleine, à 16 et à 32 px ;
- chaque extension que l'inventaire écrit dans une ligne du Contenu reçoit l'icône de cette ligne : aucune ne retombe
  sur l'icône de fichier quelconque ;
- les 37 composants sont peints par leur SVG D (la variante 16 dans une case de 16 px), sur la vraie trame aussi
  (Détails, Outliner) ;
- le crochet des dossiers du kit (`vignetteDossierApp`) peint chaque dossier du Contenu en famille A ;
- un nom inconnu, nul, une case vide sont refusés sans texture, et 10 000 dessins de plus n'en créent aucune.

`UnkenyEditor --banc-icones-interface` prouve, sur la vraie trame et avec le registre des textures de l'éditeur :

- (I1) chaque emplacement de l'inventaire peint SON icône D : la trame (titre, onglet, barre d'outils, vue, rail,
  Outliner, Détails, panneaux, barre d'état), la scène modifiée, les onglets Lumières, Formes, Effets, Volumes et Tout
  du rail, les huit menus et la page Animateur ; pour chacune : demandée, peinte, sa texture dans la liste de dessin
  de la trame, sa case dans l'écran ;
- (I2) l'éditeur de Blueprint : sa barre, Simuler, Fermer et la barre du débogage ;
- (I3) chaque icône peinte est une ligne de l'inventaire, et le banc dit combien sont posées ;
- (I4) une avalanche de 2 000 demandes fausses ne peint rien ; le registre débranché ne peint rien, puis tout revient ;
  l'entité choisie détruite ne casse rien.

Contre-épreuves : `NK_WS_MUTATION=icones-avant` (le jeu d'avant partout) fait rougir I1 et I2 ;
`NK_WS_MUTATION=icones-avant:<nom>` remet la SEULE icône `<nom>` à son dessin d'avant : son emplacement rougit, les
autres restent verts. Avec `NK_BPR_CAPTURES=<dossier>` : `interface_D_trame.png` (l'éditeur entier),
`interface_D_menu_fichier.png`, `interface_D_blueprint.png`.

Contre-épreuves : `icones-d-absents` (le dossier D introuvable), `icones-d-decale` (la table décalée d'un rang),
`contenu-scripts-fichier` (le Contenu d'avant, où .cpp, .cs et .as étaient des « Fichier »),
`contenu-dossier-sans-crochet` (le crochet non posé) : chacune fait rougir son témoin.

Contre-épreuves : `NK_WS_MUTATION=icones-avant` (le jeu d'avant toujours en service) fait rougir le témoin des trois
endroits ; `NK_WS_MUTATION=icones-confondues` (deux types, un dessin) fait rougir celui des icônes différentes.
Avec `NK_BPR_CAPTURES=<dossier>`, le banc écrit la planche : la grille du jeu (16 px sur fond sombre et clair, et
agrandie quatre fois pixel pour pixel) et la même trame dans les deux jeux.
