---
titre: NKGui : le graphe nodal compilé, et le registre d'images
resume: Un behavior écrit en graphe nodal se compile en texte de script, exécuté par le même évaluateur que le script écrit à la main ; un graphe qui ne compile pas n'est pas exécuté et le dit. Le registre d'images donne à chaque nom de fichier un texId téléversé une seule fois.
ordre: 71
versions: dev
cles: nkgui graphe nodal node wire compilation script evaluateur refus e-graphe image registre texid televersement chargeur integrations
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Le graphe nodal : il se compile, il ne s'interprète pas

```text
behavior "x" graph { node … wire … }
```

Décision du 27/09/2026 (document 2, § 6.2) : le graphe est **compilé** vers la représentation du script et exécuté par
**le même** évaluateur, avec les mêmes garanties. Un graphe tourne dans l'application exactement comme le script
équivalent : pas d'interpréteur de graphe séparé, donc pas de divergence possible.

C'est la raison d'être de `NkGuiGraphe.h`. Un second interpréteur aurait eu ses propres priorités d'opérateurs, sa
propre idée de « vide », sa propre façon de comparer deux jetons, et le jour où les deux divergent, personne ne sait
lequel a raison. Ici, le graphe produit du **texte de script** que l'[évaluateur](@/manuel/runtime/nkgui-interaction)
existant exécute : un seul moteur, donc une seule vérité.

### Pourquoi il lit une tranche brute

`behavior "x" graph { … }` n'arrive jamais comme un bloc : le mot `graph` s'intercale entre l'identifiant et
l'accolade, et le lecteur d'archive, purement syntaxique, garde cette forme en source verbatim. C'est la même situation
que `include "x"` et `dock "scene" left 0.16`, et c'est la même lecture. L'exécution portait déjà une garde pour ce cas
(« un graphe évalué à moitié est pire que pas évalué du tout ») et comptait `grapheIgnore` ; la compilation l'a
remplacée.

### Ce qui est compilé

Un graphe qui ne compile pas n'est **pas exécuté**, et il le dit. Le refus porte sur le graphe **entier**, pas sur le
nœud fautif : exécuter la moitié d'un comportement donnerait un état que personne n'a décrit. Chaque refus nomme son
nœud et sa cause (`E-GRAPHE`).

Le catalogue de nœuds de la spécification est vaste ; seul le sous-ensemble qui a un **équivalent exact** dans le script
est compilé. Le reste est refusé avec son nom, jamais approximé.

## Le registre d'images

Mesure du 27/09 : `image` et `source` étaient au schéma de `Image`, `ImageButton` et `Tile`, les documents en
écrivaient, et le monteur se contentait de les compter comme attributs non honorés. Une image demandée était reconnue,
validée, comptée, et jamais dessinée. Rodolf : « ajoute icon et image si possible », puis « oui je le veux » pour le
crochet de rendu.

### Le cache ici, le décodage dans les intégrations

Laisser chaque application décoder, mettre en cache et numéroter ses textures aurait donné quatre implémentations du
même mécanisme (NKUIDesign, NkAnimaEditor, NKCraft, Nogee). Mais le décodage ne peut pas vivre dans NKGui :
`NkImage.h` tire `NKStream`, qui n'est pas dans les chemins de NKGui, et l'élargir pour une image aurait fait payer
NKStream à tout ce qui affiche un bouton. Le partage est donc :

- **NKGui** (`NkGuiImages.h`) : le cache `nom -> texId`, la numérotation, les comptes ;
- **les intégrations** : le chargeur, qui décode avec NKImage et téléverse par le dorsal.

Un seul chargeur pour toutes les applications, et aucune dépendance nouvelle dans le noyau. C'est le même partage que
pour les polices et les icônes : le kit tient la table, le dorsal envoie les pixels.

### Les numéros de texture ne se choisissent pas au hasard

L'espace des `texId` est partagé, et une collision ne provoque aucune erreur : elle dessine la mauvaise texture, ce qui
se remarque des semaines plus tard sur une capture.

| Numéros | Usage |
| --- | --- |
| 0 | l'atlas de la police |
| 16 et plus | les icônes |
| 4096 | le viewport 3D hors écran (`nk3d::kViewportTexId`) |
| 8192 et plus | les images (`kNkGuiImageTexId0`) |

Partir de 8192 laisse quatre mille numéros au viewport, pour plusieurs vues 3D dans une même fenêtre.
