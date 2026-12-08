---
titre: Unkeny : la 2.5D dans le moteur 2D
resume: Un plateau qui fuit, des pions triés en profondeur, une hauteur avec son ombre au sol, et un dé qui roule, sans quitter le moteur 2D. Une caméra inclinée, trois composants, et ce que chaque technique coûte.
ordre: 40
menu: La 2.5D
rubrique: rendu
cles: unkeny 2.5D perspective profondeur plateau pion ombre saut dé isométrique parallaxe
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation : la caméra 2.5D avance ; le plan lointain glisse lentement, le plan proche glisse vite.](images/unkeny-2-5d-parallaxe.svg)
  Raison : un schéma ou une animation en tête de page, qui ne montre pas l'interface.
-->

## Incliner la caméra pour une vue en 2.5D

Cette page t'apprend à voir ta scène « de trois quarts » (un plateau qui fuit vers le fond) sans moteur 3D. On appelle cela la **2.5D**. Elle marche aussi sur un téléphone modeste.

**Pas 1.** Clique sur ta caméra principale dans l'**Outliner** (la liste des objets). Dans les **Détails** (le panneau de droite), ouvre le bloc **Camera**.

**Pas 2.** Coche **Incliner**. Règle ensuite **Inclinaison** (en degrés) : 90 montre la scène de dessus, 55 de trois quarts, 30 à ras du sol.

![Le bloc Camera : les lignes Incliner et Inclinaison sont encadrées.](images/unkeny-2-5d-p1-incliner.webp)

La scène passe en 2.5D. L'éditeur et le jeu dessinent la même vue : ce que tu vois est ce que voit le joueur.

**Pas 3.** Pour qu'un objet fuie avec le sol, ajoute-lui **Profondeur 2D** (un bloc de réglages : debout ou couché). Sans lui, l'objet reste à plat.

## Bon à savoir

Dans la barre de la vue, le bouton **2.5D** montre la scène inclinée (enfoncé) ou à plat, vue de dessus (relevé). À plat, c'est plus simple pour placer tes objets. Le bouton ne change que la vue de l'éditeur : **Jouer** montre toujours la 2.5D. Pour partir d'un jeu tout prêt : **Nouveau projet**, puis **Jeu 2.5D**.

## Pour aller plus loin

**À quoi elle sert**
Tu fais un jeu de plateau, un jeu de stratégie ou un jeu « vu de trois quarts » ; tu veux que le plateau fuie vers le fond, que les pions du fond passent derrière ceux de devant, qu'un pion qui saute laisse son ombre au sol, et qu'un dé roule vraiment. Tu n'as pas besoin d'un moteur 3D pour ça : Unkeny le fait dans son moteur 2D, pour des téléphones modestes.

Tout tient dans trois composants (`Profondeur/NkUnkenyProfondeur.h`) :

- `NkPerspective2D` : la caméra inclinée de la scène. Posée sur n'importe quelle entité, elle fait d'une scène 2D une scène 2.5D. La première active gagne.
- `NkProfondeur2D` : une entité placée dans la profondeur. Son `NkTransform2D` devient sa place **sur le sol** ; le composant dit si elle est debout (un pion) ou couchée au sol (un plateau), sa hauteur, son saut et son ombre.
- `NkDe2D` : un dé à six faces, un vrai cube projeté par la même caméra.

Ce sont des composants décrits : l'éditeur les montre et les règle dans les Détails (« Ajouter un composant > Perspective, Profondeur, Dé »), la scène les sauve, un prefab les porte, une animation peut les faire bouger. La vue de l'éditeur et le joueur exporté les dessinent par le même code (`NkDessinerPartie`) : ce que tu vois dans l'éditeur est ce que voit le joueur, sur PC comme sur Android.

**Les deux repères**
- **Le sol** : `x` vers la droite, `y` vers le loin (le fond du plateau), `z` vers le haut. C'est ce que porte le transform d'une entité en profondeur.
- **L'image** : le plan 2D habituel d'Unkeny. La projection va du sol vers l'image ; ensuite la vue (`NkVue2D` : zoom, déplacement, viseur de l'éditeur) va de l'image vers l'écran, exactement comme avant.

Une scène sans `NkPerspective2D` ne change pas d'un pixel, même si ses entités portent `NkProfondeur2D` (le banc P11 le vérifie sommet par sommet).

**La caméra inclinée**
Une caméra sténopé regarde le sol avec un angle `inclinaison`, depuis la distance `distance` du point `foyer`. Avec `u = x - foyer.x`, `w = y - foyer.y`, `s = sin(inclinaison)` et `c = cos(inclinaison)` :

- hauteur dans l'image : `haut = w s + z c` ;
- profondeur : `prof = w c - z s + distance` ;
- point de l'image : `foyer + (u, haut) × distance / prof`.

C'est une projection **exacte** : le banc P1 la compare, sur 588 points et quatre caméras, à une caméra « regarder vers » construite à part ; l'écart est nul à 10⁻⁴ unité près.

| Réglage | Effet | Défaut |
|---|---|---|
| `inclinaison` | 90 = vue de dessus ; 55 = trois quarts ; 30 = rasant. Borné à [5, 90] | 55 |
| `distance` | petite = forte fuite ; grande = faible fuite ; 0 = aucune fuite (projection oblique : rien ne rapetisse, comme une vue isométrique) | 14 |
| `foyer` | le point du sol qui reste à sa place dans l'image | (0, 0) |
| `subdivisions` | les cases d'un sprite au sol : 0 = automatique (écart visé sous le demi-pixel), 1 à 32 = imposé | 0 |
| `trierProfondeur` | trier par profondeur dans une même couche | vrai |

Le doigt sur le plateau : `NkEcranVersSol(scene, ecran, sol)` rend le point du sol sous un point de l'écran (l'inverse exacte, banc P2). C'est ce qu'il faut pour savoir quelle case a été touchée.

La caméra du jeu peut aussi porter l'inclinaison elle-même : coche **Incliner** sur la caméra principale (Détails, Caméra 2D, voir [les caméras](@/manuel/engine/unkeny-cameras-2d)). La scène passe alors en 2.5D avec les mêmes formules.

**Dans l'éditeur : le bouton « 2.5D » et le gabarit**
**Partir d'un jeu 2.5D tout prêt.** Dans le lanceur, **Nouveau projet > Jeu 2.5D** crée une scène réglée et jouable tout de suite : une caméra principale inclinée qui suit le héros, un sol couché, des arbres, des caisses et un dé debout dans la profondeur, et un héros qui marche dans quatre directions (ZQSD ou le stick). Appuie sur **Jouer** : il avance, la caméra le suit.

**Le bouton « 2.5D » de la barre de vue.** Il dit comment la vue de l'éditeur montre la scène :

- **enfoncé** (le défaut) : la vue montre la scène telle que la caméra inclinée la projette, comme le jeu ;
- **relevé** : à plat, le sol vu de dessus. C'est la vue pour placer et aligner : une case de la grille fait la même taille partout.

Dans les deux cas, le clic suit le dessin : tu sélectionnes une entité là où tu la vois. Le bouton ne change que la vue de l'éditeur : **Jouer** montre toujours le jeu en 2.5D, et les clics et les scripts du jeu lisent toujours le sol projeté. Si la scène n'a pas de 2.5D (ni caméra inclinée, ni Perspective 2D), le bouton reste relevé et sa bulle dit quoi cocher.

**Ce qui n'est pas projeté.** Une entité sans `NkProfondeur2D` n'est pas dans la profondeur : elle reste à sa place de l'image, ne rapetisse pas, et passe devant tout ce qui est dans la profondeur de sa couche. Pour qu'un sprite fuie avec le sol, donne-lui le composant Profondeur.

**Les techniques, ce qu'elles coûtent, et leur justesse**
### Le plateau couché au sol

Un sprite `NkProfondeur2D` en mode « au sol » (`mode = 1`) est découpé en N × N cases ; chaque sommet est projeté exactement, et la texture suit. Pourquoi des cases : la liste de dessin de NKGui ne connaît que des sommets 2D, et un quadrilatère texturé d'un seul tenant ferait glisser l'image le long de sa diagonale. L'écart à l'image exacte baisse comme 1 / N² (banc P5, plateau de 8 × 8 unités à 64 pixels par unité, inclinaison 50, distance 10) :

| Cases | Triangles | Écart maximal |
|---|---|---|
| 1 | 2 | 58,3 px |
| 2 | 8 | 21,7 px |
| 4 | 32 | 6,8 px |
| 8 | 128 | 1,9 px |
| 16 | 512 | 0,52 px |

En automatique, Unkeny mesure l'écart d'une seule case sur le sprite lui-même et choisit le plus petit N qui le ramène sous le demi-pixel : un grand plateau proche reçoit beaucoup de cases, une petite tuile lointaine très peu.

L'autre voie, une homographie dans le nuanceur, aurait demandé une coordonnée de plus dans les sommets de NKGui et ses quatre dorsaux graphiques, pour tout le moteur : écartée.

### Les pions debout, triés en profondeur

Un sprite ou une forme en mode « debout » (`mode = 0`) reste face à la caméra ; son pied est projeté, et il rapetisse au loin (`echelleProfondeur`). Dans une même couche, les entités en profondeur se dessinent **du loin au près** ; une chose couchée au sol (un plateau) passe sous tout ce qui est debout dans sa couche ; un sprite sans profondeur passe devant, et n'est pas projeté (il garde sa place de l'image). Le coût : une projection et une clé de tri par entité.

`biais` décale la clé de tri (positif = devant) : un pion posé sur une tour à la même place.

### La hauteur Z, le saut et l'ombre

`hauteur` soulève l'entité ; son ombre reste au sol, plus large et plus pâle à mesure qu'elle monte (banc P6 : l'ombre d'un pion à hauteur 2 reste à 1 pixel de sa place au sol, son pied monte de 97 pixels). Le saut : pose `vitesseZ` ; la scène applique `gravite` et `rebond` à chaque image (banc P7 : la hauteur maximale suit v² / 2g, l'atterrissage tombe à 2v / g).

L'ombre est deux disques du sol projetés : quelques dizaines de triangles par entité, le poste le plus cher de la 2.5D (voir le coût ci-dessous). Coupe-la (`ombre = faux`) sur ce qui n'en a pas besoin.

### Le dé qui roule

`NkDe2D` est un cube projeté par la caméra de la scène : ses faces tournées vers l'œil, éclairées selon leur orientation, et leurs points. Pose `lancer` à vrai : il part dans sa `direction` avec sa `force`, rebondit, roule, ralentit, puis se pose à plat et écrit sa face du dessus dans `valeur` (les faces opposées font 7). Le hasard vient de `graine` : la même graine donne le même lancer (banc P9). Dans une scène sans caméra inclinée, le dé se voit de dessus.

**La face imposée** (02/12/2026). Dans un jeu de plateau, ce sont les règles qui tirent le dé, pas la physique. Pose `faceImposee` entre 1 et 6 avant le lancer : le dé roule exactement comme avant (même trajectoire, même temps), puis se pose sur CETTE face, et `valeur` la dit. À 0 (le défaut), il se pose sur sa face la plus haute, comme avant. La face reste posée d'un lancer à l'autre : ton jeu la change avant chaque lancer. Depuis un script : `Unkeny.SetFieldInt(de, "NkDe2D", "faceImposee", 5)`, puis `Unkeny.SetFieldBool(de, "NkDe2D", "lancer", true)`. Banc : `UnkenyEditor --banc-2-5d`, P9h (6 faces x 8 graines, toutes posées sur la face voulue) et P9i (la pose la plus lente, 2,4 s) ; contre-épreuve `NK_WS_MUTATION=de-face-libre`, P9h rougit.

Les autres voies pour un objet en volume, possibles plus tard : des images sous 8 angles (des dessins à produire, des angles figés) et l'empilement de tranches (un coût par tranche).

### La parallaxe

Avec une caméra inclinée, la parallaxe naît de la profondeur : quand le foyer glisse, le près glisse plus que le loin, dans le rapport de leurs échelles (banc P8). Les couches de tuiles d'Unkeny ont aussi un champ `parallaxe`, mais aucune carte de tuiles n'est encore dessinée par le moteur.

**Le coût par image**
Mesure du banc P12 (200 pions et un plateau, construction Debug, sans carte graphique : la construction de la liste de dessin seule, le 02/12/2026) :

| Scène | Temps par image | Triangles |
|---|---|---|
| 2D (sans caméra inclinée) | 0,21 ms | 402 |
| 2.5D, pions sans ombre | 0,96 ms | 528 |
| 2.5D, pions avec ombre | 2,59 ms | 6 128 |

L'ombre est la plus grosse part (deux disques lissés par pion) ; une construction Release va bien plus vite que ces chiffres de Debug.

**Ce qui n'est pas encore là**
- Le vent ne penche pas une entité en profondeur ; un maillage 2D ne se couche pas au sol.
- (Fait le 02/12/2026.) Un script lit et écrit les champs de `NkProfondeur2D` et de `NkDe2D` par leur nom, comme ceux de tout composant de la scène (voir « Lire et écrire le champ d'un composant » dans [les événements du jeu](@/manuel/engine/unkeny-evenements-du-jeu)) : `Unkeny.SetFieldFloat(Unkeny.Self(), "NkProfondeur2D", "vitesseZ", 6)` fait sauter, `Unkeny.SetFieldBool(de, "NkDe2D", "lancer", true)` lance le dé, et `Unkeny.GetFieldInt(de, "NkDe2D", "valeur")` lit sa face.

**Le banc**
`UnkenyEditor --banc-2-5d` (le moteur, puis l'éditeur : menu, réglage, prise à la souris, vue) et `UnkenyPlayer --banc-2-5d`. `UnkenyEditor --banc-vue-25d` mesure la 2.5D sur l'image : trois carrés au sol, leur place à l'écran comparée à la formule de la caméra (1,5 pixel près), le bouton « 2.5D » cliqué (enfoncé, relevé, puis en Jouer), le clic qui suit le dessin, et le gabarit « Jeu 2.5D » créé par le lanceur puis joué (le héros avance, la caméra le suit). Chaque témoin a sa contre-épreuve par `NK_WS_MUTATION` (`projection-inversee`, `profondeur-sans-tri`, `profondeur-sol-affine`, `profondeur-ombre-suit`, `saut-sans-gravite`, `de-sans-arret`, `projection-sans-fuite`, `prise-sans-profondeur`).

