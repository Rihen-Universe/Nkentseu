# NkExplique : les vidéos explicatives de Rihen

Auteur : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen.

Des vidéos courtes qui présentent nos logiciels, **rendues par notre moteur** : des objets 3D sobres sur un fond
sombre, des vues éclatées dont les couches s'écartent, le texte dit en haut mot par mot avec le mot courant dans un
cadre à poignées d'angle, des étiquettes reliées par un trait fin, des pastilles, des cartes de code. Chaque vidéo
sort en **deux formats** : vertical (réseaux courts) et horizontal (YouTube), chacun avec sa propre mise en page.

## Comment ça marche

```
gabarit .nkexplique ──► NkExplique --preparer ──► liste de l'atelier (une vue 3D par image)
                                                        │
                                   NKCraft (atelier, fenêtre cachée) : les images 3D, par notre moteur
                                                        │
                        NkExplique --monter ◄───────────┘  composition 2D + film H.264 (NkH264Encoder)
```

1. **Le gabarit** (`.nkexplique`, texte) décrit les formats, les plans (scène, caméra, durée), les mouvements des
   parties de la scène, les mots dits et les éléments posés par-dessus.
2. **L'atelier de NKCraft** (`NK_ATELIER=<liste>`, `Applications/NKCraft/src/NKCraft/Shell/NkModelerAtelier.h`) pose
   le document `.nkscene` et rend chaque image par la porte de « Rendre l'image » (sans les aides de l'éditeur). Il a
   reçu pour cet outil le mot `decaler <partie> dx dy dz` (une partie déplacée pour une vue) et des vues sans borne de 6.
3. **NkExplique** compose chaque image (le rendu 3D, une vignette, les mots, les étiquettes projetées avec la même
   caméra que l'atelier, les pastilles, les cartes de code, les fondus) et encode le film avec notre encodeur H.264.
   Aucun outil extérieur n'est nécessaire ; les images composées peuvent aussi être écrites en PNG.

Tout se lance depuis la racine de `Nkentseu\`. Le script fait les trois étapes pour chaque format :

```
bash Tools/NkExplique/tools/rendre.sh Tools/NkExplique/exemples/notre_moteur/notre_moteur.nkexplique E:/travail
PAS=15 bash Tools/NkExplique/tools/rendre.sh <gabarit> <travail> vertical     # un aperçu : une image sur 15
```

Les formats passent l'un après l'autre (jamais deux NKCraft en même temps). NKCraft garde environ 33 Mo par image
rendue en 1080x1920 : il est relancé toutes les `LOT` vues (50 par défaut), et avant chaque lot le script vérifie la
mémoire de la machine (`MEMOIRE_MIN`, 8 Go libres ; `ENGAGEE_MAX`, 50 Go engagés), sinon il s'arrête. Relancé, il
reprend où il en était (les images déjà rendues restent) ; `REPRENDRE=0` refait tout. Après un changement de caméra,
déplacer les images des vues changées hors de `<travail>/<format>/rendus` puis relancer : seules celles-là sont refaites.

Commandes de l'outil : `NkExplique --formats <gabarit>`, `--preparer <gabarit> <travail> [--format=<nom>] [--pas=<n>]`,
`--monter <gabarit> <travail> [--format=<nom>] [--sans-3d] [--images=<dossier>] [--planche=<png>] [--seule=<image>]
[--sans-mp4]`, `--projeter <gabarit> <image> x y z [--format=<nom>]`, `--banc=<dossier>`.

## Le format du gabarit

Une ligne par ordre ; `#` commence un commentaire ; les guillemets gardent les espaces. Les nombres sont lus
strictement (le point ou la virgule) : une ligne illisible fait refuser le gabarit, avec son numéro de ligne.

### Les deux formats

```
format vertical 1080 1920 30        # nom, largeur, hauteur, images par seconde
format horizontal 1920 1080 30
```

Une ligne préfixée `vertical:` ou `horizontal:` ne vaut que pour ce format ; une ligne sans préfixe vaut pour tous.
On écrit donc pour chaque format ses caméras, ses étiquettes et ses cartes (la mise en page s'adapte, on ne recadre
pas l'un dans l'autre), et une seule fois ce qui est commun (les mots, les mouvements, les durées). Les positions des
pastilles, des cartes et de la ligne des mots acceptent des pour cent (`50%`) : la même ligne sert aux deux formats.
Les tailles (texte, traits) sont écrites pour un petit côté de 1080 px et suivent le format. Avec plusieurs formats,
le film reçoit `_<format>` dans son nom (`notre_moteur_vertical.mp4`).

### Les réglages

| ordre | rôle |
| --- | --- |
| `sortie <chemin.mp4>` | le film : un nom relatif va dans le dossier de travail (jamais à côté du gabarit) |
| `qualite <qp>` | 0 à 51, petit = plus fin (16 à 20 conseillé) |
| `fond <RRGGBB haut> <RRGGBB bas>` | le dégradé des plans sans scène |
| `vignette <0..1>` | l'assombrissement des bords |
| `polices <texte> <grasse> <code>` | `inter`, `cousine` (embarquées) ou un chemin `.ttf`/`.otf` ; une grasse égale au texte est épaissie |
| `mots <y> <taille> <passés> <courant> <cadre>` | la ligne des mots : hauteur (px ou %), taille (px), trois couleurs |
| `atelier_fond r g b`, `atelier_sol r g b` ou `aucun` | le fond et le sol de la scène 3D (couleurs linéaires 0 à 1) |

### Les plans et leurs éléments

```
plan <nom> <durée s> [scene <document.nkscene>|aucune] [fondu <s>]
camera <t> ox oy oz cx cy cz [focale <mm>] [arret]       # une clé : l'œil, le point visé (m), la focale (36 mm)
decaler <partie> <t0> <t1> dx dy dz                      # la partie va au décalage d (m) entre t0 et t1, et le garde
dit <t0> <t1> "Les mots | coupés en morceaux"            # les mots se partagent la durée selon leur longueur
etiquette <t0> <t1> "texte" ax ay az [suit <partie>] [vers dx dy] [couleur RRGGBB]
pastille <t0> <t1> "texte" x y [couleur RRGGBB]
code <t0> <t1> x y l h "titre" [couleur RRGGBB]
| une ligne de code                                      # les lignes « | » qui suivent une carte
```

* Les temps d'un plan sont **relatifs à son début**. Un plan sans `scene` garde celle du plan d'avant : des plans
  consécutifs sur le même document forment un **groupe**, où la caméra est UNE courbe douce (Hermite, tangentes de
  Catmull-Rom, départ et arrivée adoucis) et où les décalages se cumulent d'un plan à l'autre.
* `decaler` vise une partie du document par son nom, ou toutes celles d'un préfixe (`sys_*`). Huit noms au plus par
  scène (la borne d'une vue de l'atelier).
* `dit` : `|` coupe le texte en morceaux ; un seul morceau est affiché à la fois, centré en haut ; les mots passés
  sont gris, le mot courant est en gras dans le cadre à poignées. Un morceau trop large est coupé en lignes.
* `etiquette` : l'ancre est un point du document (mètres) ; `suit` lui ajoute le décalage d'une partie ; `vers` place
  le texte en pixels depuis le point projeté (le trait se trace pendant l'entrée). Un texte qui sortirait de l'image
  passe de l'autre côté du trait, puis se range contre la marge. `vers 0 <dy>` trace un trait vertical et centre le
  texte au-dessus (dy < 0) ou au-dessous (dy > 0) de son bout : au format vertical, la place manque sur les côtés.
  `"Titre · suite"` s'écrit sur deux lignes : le titre en gras, la suite plus petite et grise dessous (un bloc étroit).
* `atelier_sol aucun` : le fond du rendu 3D est uni ; sa couleur est remplacée par le dégradé `fond` (choisir
  `atelier_fond` proche du milieu du dégradé, en linéaire : les bords des objets gardent leur mélange avec lui). Avec un
  sol, l'horizon peut se voir en haut de l'image verticale.
* Les cartes de code colorent mots-clés, fonctions, nombres, chaînes et commentaires. Un bloc de documentation
  (`/**`, ` * ...`, ` */`) est un commentaire sur toute sa ligne, ses balises (`@brief`, `@param`, `@return`, `@note`)
  prennent la couleur des fonctions, et un nom tout en capitales (`DEG_TO_RAD`) celle des nombres. Le texte grandit pour remplir
  la largeur `l` de la carte (de 22 à 44 px pour un petit côté de 1080) et la carte se resserre sur ses lignes : `h`
  est une hauteur maximale. Quand deux cartes se suivent (une par format), les lignes `|` qui suivent valent pour les
  deux.

### Les documents de scène

Un `.nkscene` ordinaire de la création de NKCraft (`partie <nom> forme cube taille ... biseau ... centre ... couleur
...`). **Il doit être centré (x et z symétriques) et posé au sol (y min = 0)** : l'atelier recentre tout objet qu'il
pose ; un document déjà centré n'est pas déplacé, et les ancres des étiquettes tombent juste. `repete N dx dy dz`
ajoute N copies (`_r1` à `_rN`).

## Règles de contenu

* Aucun chiffre inventé : un nombre dit se compte dans le dépôt, et la façon de le compter s'écrit dans le gabarit.
* Aucun logo ni nom de marque d'un tiers. Rien n'est publié sans l'accord de Rodolf.

## Les bancs

* `NkExplique --banc=<dossier>` (sans GPU) : formats et préfixes, nombre strict, mots, caméra douce, décalage gardé,
  projection, cadre du mot courant, liste de l'atelier, encodage relu, film écrit dans le dossier de travail, fond
  remplacé par le dégradé quand il n'y a pas de sol, trait d'étiquette raccourci avant le texte, couleurs du code (bloc
  de documentation, balises, constantes) (13 critères, b1 à b13). Contre-épreuves dans le même binaire : `NK_EXPLIQUE_MUTATION=mot-fige | camera-marches |
  decalage-non-garde | projection-sans-aspect | cadre-muet | liste-sans-decaler | une-image-de-moins |
  film-a-cote-du-gabarit | fond-uni | trait-entier |
  commentaire-bloc-muet` (chacune doit rougir le banc).
* `Applications/NKCraft/tools/banc_atelier_decaler.py` : le mot `decaler` et les neuf vues dans le vrai NKCraft
  (contre-épreuves `NK_ATELIER_SANS=decaler` et le binaire d'avant).
* `Tools/NkExplique/tools/banc_projection.py` : la projection des étiquettes comparée au rendu réel de l'atelier.

## Les fichiers

| fichier | rôle |
| --- | --- |
| `src/NkExpliqueGabarit.*` | la lecture du gabarit |
| `src/NkExpliqueTemps.*` | images, caméra, décalages, projection, mots |
| `src/NkExplique2D.*` | la peinture 2D (formes adoucies, texte, PNG) |
| `src/NkExpliqueComposition.*` | la liste de l'atelier, la composition, l'encodage |
| `src/NkExpliqueBanc.cpp` | le banc |
| `tools/rendre.sh` | les trois étapes pour chaque format |
| `exemples/notre_moteur/` | la première vidéo : « On a écrit notre propre moteur » (`notre_moteur.nkexplique`), et sa v2 (`notre_moteur_v2.nkexplique` sur `couches_v2.nkscene` : le noyau, Noge et Unkeny côte à côte, leurs éditeurs, NKCode et NKCraft sur le noyau, puis une vraie fonction de NKMath) |
