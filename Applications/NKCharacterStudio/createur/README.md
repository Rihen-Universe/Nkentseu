# NKCsCreateur, les outils du créateur de personnages

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen. Créé le 24/12/2026.

Un exécutable en ligne de commande, à part de `NKCharacterStudio` (le visage, le rig, la source B), pour les fonctions
qui manquaient au studio (le tableau d'écart est dans le dossier de travail).
Lot 1 : **les cheveux en mèches**, entièrement calculés (aucune coiffure scannée), sur n'importe quel corps du studio,
raides, ondulés, bouclés ou crépus.

## Les commandes

```text
NKCsCreateur --meches <corps.obj> <coiffure.nkcoiffure> <sortie.nkmeches> [lignes.obj]
NKCsCreateur --couleur-cheveux <eumelanine> <pheomelanine>
NKCsCreateur --apercu-meches <corps.obj> <meches.nkmeches|cartes.obj|-> <sortie.ppm> <face|profil|dos|trois> [taille]
NKCsCreateur --cartes <corps.obj> <meches.nkmeches> <sortie.obj> [nombre de cartes] [coiffure.nkcoiffure]
```

- `--meches` fait pousser une coiffure sur un corps (OBJ en mètres, Y en haut, face vers +Z, comme la sortie de
  `NKCharacterStudio --source-mh`) et écrit le fichier binaire `.nkmeches` (et, si on le demande, les mèches en lignes
  OBJ lisibles par tout modeleur 3D).
- `--couleur-cheveux` imprime la couleur d'un cheveu pour deux concentrations de mélanine.
- `--apercu-meches` rend une image du corps et de sa coiffure sur le processeur (sans carte graphique) ; avec un
  `.obj` de `--cartes` à la place des mèches, il rend les cartes texturées par leur atlas.
- `--cartes` (lot 2) tire d'une coiffure calculée quelques centaines de cartes (des rubans texturés, pour le temps
  réel) : `<sortie.obj>`, `<sortie>_atlas.ppm` (couleur sRGB) et `<sortie>_atlas_alpha.pgm` (couverture). Par défaut,
  une carte pour 80 mèches (entre 64 et 1024). Avec la `.nkcoiffure`, les mèches sont lissées sur une spire avant la
  ligne du milieu : la carte suit le trajet, sa texture porte les boucles.

Les coiffures livrées sont dans `../donnees/coiffures/` (raide et longue, ondulée, bouclée, crépue, et depuis le lot 3
nattes pendantes et nattes collées). Une coiffure à nattes (`nattes` > 0) tresse ses mèches au lieu de les peigner :
clés `nattes`, `natte_type` (0 pendantes, 1 collées), `largeur_natte`, `pas_natte` (entre deux croisements),
`affinement_natte`, `queue_natte` ; `--meches` écrit alors aussi `<sortie>_nattes.txt` (la ligne de chaque natte et
les mèches de ses trois brins).

## Un fichier, un rôle

| Fichier | Rôle |
| --- | --- |
| `main.cpp` | les commandes |
| `NKCsCreateur/NkCsMaillage.h/.cpp` | le corps : lecture OBJ, normales, grille, point le plus proche |
| `NKCsCreateur/NkCsMeches.h/.cpp` | la coiffure : repère du crâne, ligne des cheveux, racines, guides, touffes, boucles, couleur |
| `NKCsCreateur/NkCsApercu.h/.cpp` | l'aperçu : corps en tampon de profondeur, mèches éclairées (Kajiya et Kay), cartes en coupe alpha |
| `NKCsCreateur/NkCsCartes.h/.cpp` | les cartes : groupes de mèches (k-moyennes), ruban moyen, largeur par composantes principales, atlas |
| `NKCsCreateur/NkCsNattes.h/.cpp` | les nattes : sections ou bandes du cuir chevelu, ligne de natte, tresse à trois brins |

La chaîne de calcul est décrite pas à pas en tête de `NkCsMeches.h`.

## Sources d'inspiration et licences

- Couleur par la mélanine : Chiang, Bitterli, Tappan, Burley, « A Practical and Controllable Hair and Fur Model for
  Production Path Tracing » (2016) ; les coefficients d'absorption et le polynôme sont ceux que reprend un moteur de
  rendu libre de référence (licence BSD). Aucune ligne n'en est copiée : la formule est réécrite.
- Éclairage de l'aperçu : Kajiya et Kay, « Rendering fur with three dimensional textures » (1989), un article.
- Guides, interpolation et touffes : l'organisation générale des outils de cheveux (mèches guides, enfants
  interpolés, touffes), écrite ici à notre façon.

## Les bancs

Critères écrits avant le code : `Tests/agents_14-10/nkavatar_createur/criteres_meches.json`. Les contre-épreuves
passent par `NK_CS_MECHES_MUTATION` (collision, visage, boucle, gravite, couleur, densite, racine).

Lot 2, les cartes : `criteres_cartes.json` et `banc_cartes.py` au même endroit ; contre-épreuves par
`NK_CS_CARTES_MUTATION` (largeur, poussee, longueur, uv, atlas).

Lot 3, les nattes : `criteres_nattes.json` et `banc_nattes.py` ; contre-épreuves par `NK_CS_MECHES_MUTATION`
(natte_phase, natte_serre, natte_crane, natte_epaisseur, natte_raie). Les bancs lisent le dossier des corps de test dans
`NK_CS_TETES`.
