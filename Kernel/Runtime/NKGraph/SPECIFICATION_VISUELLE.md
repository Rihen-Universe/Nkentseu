# Spécification visuelle de l'éditeur nodal

> Les images de référence citées ici (images (1) à (5), captures « Screenshot », 83576832, origami, prises verticales, flux d’automatisation) montrent des outils tiers : elles sont archivées hors du dépôt depuis le 31/12/2026. Leurs noms restent comme repères.

> Écrit le 2026-08-22 à la demande de Rodolf : *« définir tous les types de nœud
> possibles avec leurs différents éléments, même les nœuds custom, et aussi tu
> donnes les couleurs des types atomiques et des types composés, je veux la
> totale : pense aussi aux tableaux, aux dictionnaires […] sans oublier le cas
> des textures et des matériaux […] même les commentaires et les blocks. »*
>
> Compagnon de `CATALOGUE_NOEUDS.md` (ce qui existe), de
> `DESIGN_EDITEUR_NODAL.md` (la référence de style) et de
> `ELEMENTS_A_DESSINER.md` (l'inventaire). **Ce document-ci est celui qui
> tranche**, ou qui dit explicitement qu'il ne tranche pas.

---

## ⚠️ RÈGLE ZÉRO : **les ratios font foi, les pixels ne font foi de rien**

> Écrit le 22/08 après mesure. **À lire avant tout le reste**, parce que c'est la
> règle qui détermine comment lire tous les nombres de ce document.

**Toute valeur en pixels écrite ici, ou relevée sur une planche, ou lue dans le
`.sketch` de Rodolf, est une valeur À UNE ÉCHELLE DONNÉE. Seuls les RAPPORTS se
transportent.**

Les trois échelles en présence, et aucune n'est « la bonne » dans l'absolu :

| document | échelle | pourquoi |
|---|---|---|
| **le `.sketch` de Rodolf** | **× 6** | c'est une **maquette d'étude** : il l'a agrandie pour pouvoir dessiner |
| **les planches 01 à 05** | **≈ × 2,1** pour les prises | à l'échelle 1, `tableau` et `dico` deviennent **indistinguables** : mesuré |
| **l'éditeur** | **× 1** | en-tête 21 px, prise 2,9 × 10,5 |

### Les trois conséquences, et elles sont des règles

1. ✅ **Les RATIOS font foi.** `prise_hauteur / en-tête_hauteur = 0,5000` est une
   décision de dessin. `prise = 63,3 px` n'en est pas une : c'est cette décision
   **à l'échelle de la maquette**. ⚠️ **Quand un nombre de ce document contredit un
   ratio, c'est le ratio qui a raison.**
2. ✅ **Chaque planche PORTE sa mention d'échelle**, en pied :
   *« ⚠ PLANCHE D'ÉTUDE : les prises y sont dessinées à environ 2,1 × leur échelle
   relative pour rester lisibles. Les RATIOS de la spécification font foi, jamais
   les pixels de cette planche. »*
   ⚠️ **Ce n'est pas une excuse, c'est le mécanisme.** Sans elle, quelqu'un
   mesurera un jour un pixel sur une planche et en fera une valeur. Avec elle,
   **la planche dit elle-même qu'elle ne doit pas être mesurée** : même dessin
   qu'un témoin d'instrument : **l'outil déclare ce qu'il ne sait pas faire.**
3. ✅ **Le seul document qui doit être à l'échelle 1 est celui qui montre
   l'ÉDITEUR.** Il n'existe pas encore ; **s'il en faut un, il sera à part et il
   le dira**. On ne mélange pas une planche d'étude et une maquette d'interface.

📌 **Pourquoi on ne « corrige » pas les planches à l'échelle 1** : essayé en bac
à sable, PNG rendu et regardé. Les segments du `tableau` tombent à **2,17 px**, la
demi-largeur du `dico` à **0,65 px**, et le panneau qui **enseigne cette
distinction** ne la montre plus. **Une planche qui perd ce qu'elle enseigne n'est
pas plus juste, elle est inutile.** Et l'échelle × 2,1 coûterait une refonte
complète de mise en page **pour rendre une propriété que personne ne lira sur une
planche.**

✅ **L'argument décisif est de Rodolf** : il a dessiné son nœud à **6 ×**. Il
savait qu'il produisait un document d'étude. **On ne rend pas les planches
« exactes » contre l'intention de celui qui a posé la référence.**

---

## 0. Comment lire ce document : trois niveaux, jamais mélangés

Chaque affirmation porte une étiquette. **C'est la règle la plus importante du
document** : une spécification qui mélange l'observé et l'inventé se fait
appliquer comme si tout était observé.

| étiquette | ce que ça veut dire |
|---|---|
| **VU** | relevé dans une référence, avec le nom du fichier. Ce n'est pas une opinion. |
| **DÉCIDÉ** | arbitrage déjà rendu par Rodolf. Non rouvert ici. |
| **PROPOSÉ** | ma proposition, **avec sa raison**. Modifiable. |
| 🔴 **NON TRANCHÉ** | aucune référence ne le montre et je n'ai pas de raison défendable. **Ne pas le deviner au codage.** |

Le relevé brut, image par image, est dans `echanges/design.questions.md`, entrée
`Q1`. Ce document en est la **synthèse** ; il ne le remplace pas.

### Périmètre du corpus

12 références distinctes dans `references/` (13 fichiers, dont
`Screenshot 2026-07-17 174628.png` qui est **le doublon exact** de
`PRINCIPALE_flux_automatisation.png`). `planche_01_noeuds.svg/.png` est **notre
production**, pas une référence. `images (1).jpg` **ne montre aucun éditeur
nodal** : c'est une capture de l'éditeur Unreal avec ses 7 zones numérotées ;
je la traite comme une contrainte de cohérence avec l'inspecteur, pas comme une
référence de style (question posée en `Q1`).


### 0.4 ⚠️ Une décision retirée est BARRÉE, jamais effacée

Ce document contient des affirmations **barrées** avec, à côté, la raison pour
laquelle on avait cru autre chose. **C'est délibéré, et c'est une règle.**

> **Une correction qui efface sa trace fait qu'on ne peut plus savoir POURQUOI
> on avait cru autre chose : et quelqu'un y reviendra, avec le même
> raisonnement, dans six mois.**

Barré et expliqué, c'est un **vaccin** : le lecteur suivant rencontre l'idée
*et* sa réfutation en même temps, au lieu de la redécouvrir seul et de la
réintroduire.

**Ce qui est barré porte donc toujours trois choses** : ce qui était affirmé, ce
qui l'a remplacé, et **ce qui rendait l'erreur plausible**. Sans la troisième, le
barré ne vaccine pas : il humilie l'auteur sans instruire le lecteur.

📌 Exemples vivants dans ce document, du 23/08 : *« l'acyclicité ne doit valoir
que pour la donnée »* (§ 19.9 et § 20.2), *« le mode états est impossible sur le
cœur »* (§ 19.3), *« le filet d'exécution vaut 2,5 px »* (§ 2.2). Et du 24/08 :
*« il n'existe aucune valeur dans NKGraph »* (§ 20.3), *« le lien adresse par
indice »* (§ 20.4).

⚠️ **Une affirmation peut se périmer sans que personne ne se soit trompé** : le
code bouge sous un document qui avait raison quand il a été écrit. C'est une
famille à part, elle a son paragraphe : **§ 0.5, la consigne de non-action**.

### 0.5 🔴 LA CONSIGNE DE NON-ACTION : une famille de défaut, nommée le 24/08

> **Une consigne qui dit « ne rien changer » se périme comme une autre : et elle
> est plus dangereuse, parce qu'elle invite à ne pas regarder.**

C'est un **cas particulier du § 0.4**, et il a fallu se faire prendre pour le
voir. Le § 20.2 portait `✅ **NE RIEN CHANGER**` en face d'une ligne dont le code
**avait déjà changé** : entre l'écriture de la consigne et sa lecture, le cœur
avait acquis l'exception qu'on venait de refuser. Le texte n'a pas bougé ; son
sens s'est inversé.

#### Pourquoi cette famille est PLUS dangereuse que la consigne d'action ordinaire

Trois propriétés, et ce sont elles qui la définissent : pas le fait qu'elle se
périme, ça, tout se périme :

| | consigne d'**action** (« ajouter un champ `family` ») | consigne de **NON-ACTION** (« ne rien changer ») |
|---|---|---|
| **ce qu'elle décrit** | un **résultat** : l'état visé | une **différence** : l'écart avec un état de départ **implicite** |
| **son état de référence** | inutile : le résultat se vérifie tout seul | **indispensable, et jamais écrit** : « rien » par rapport à quoi ? |
| **ce qu'elle demande au lecteur** | ouvrir le fichier, écrire, relire | **rien.** C'est le point : elle est satisfaite par l'inaction |
| **comment on la vérifie** | on regarde si le résultat est là | **on ne la vérifie pas** : l'absence d'action ne laisse aucune trace à examiner |
| **quand elle se périme** | elle devient **redondante** (déjà fait) : inoffensif | elle devient **l'ordre inverse** : elle protège ce qu'elle voulait interdire |

🔴 **La propriété centrale, en une phrase :** *une consigne de non-action ne
porte pas son état de référence, donc elle ne peut pas dire qu'elle a cessé
d'être vraie.* Une consigne d'action périmée coûte un travail inutile ; une
consigne de non-action périmée **couvre le défaut qu'elle prétendait empêcher**,
et elle le couvre avec une coche verte.

⚠️ **Et le lecteur pressé n'a rien à se reprocher.** C'est ce qui rend la famille
sournoise : la consigne lui dit explicitement que regarder est superflu. On ne
peut pas compter sur la conscience professionnelle pour rattraper une phrase
dont le contenu est *« inutile de vérifier »*.

#### La règle, et elle est mécanique

> **Aucune case de ce document ne doit dire « ne rien changer », « inchangé »,
> « rien à faire » ou « c'est déjà le cas ».** On écrit à la place **l'état
> attendu, sous une forme qui se mesure** : et si l'état attendu est déjà
> atteint, on l'écrit quand même, avec **la date de la mesure**.

| ❌ ce qu'on n'écrit plus | ✅ ce qu'on écrit à la place |
|---|---|
| « ne rien changer » | « `WouldCreateCycle` ne doit consulter **aucune** famille de lien : vérifié le 24/08 » |
| « inchangé pour `Data` » | « une entrée `Data` accepte **une seule** source ; la seconde remplace la première » |
| « c'est déjà le cas » | « c'était le cas au *jj/mm* ; **le contrôle n° N le maintient** » |

📌 **La reformulation ne coûte rien et elle rend trois choses :** elle est
**datée**, donc son âge se voit ; elle est **positive**, donc elle se mesure ;
et elle **oblige à ouvrir le fichier**, ce que la version négative dispensait
justement de faire.

#### La forme qui la neutralise vraiment : un CONTRÔLE, pas une phrase

Une consigne de non-action réécrite en assertion positive reste une phrase, et
une phrase ne se relit pas toute seule. La seule version qui ne se périme pas
est **un cas qui rougit** : ici, `exec/acyclicite-universelle-la-boucle-est-un-noeud`.

⚠️ **Et c'est là que la mesure du 24/08 devient un argument de conception, pas
une anecdote** : l'exemption s'écrivait à **deux endroits**, donc **aucune
mutation à un seul défaut ne la voyait**. Un état qu'on veut préserver par une
phrase se disperse ; un état qu'on veut préserver par un contrôle se concentre.
Voir § 19.9, dernier point.

#### Où cette famille frappe ailleurs, et il faut le chercher

Partout où **ce document demande du travail à quelqu'un d'autre** : c'est le cas
des § 18, 19 et 20 en entier. Une spécification lue par son auteur le jour où il
l'écrit ne connaît pas ce défaut : l'écart entre la mesure et l'application y est
nul. **C'est la délégation qui le crée**, et notre dispositif est fait de
délégation.

---

## 1. Le socle géométrique

### 1.1 Les trois valeurs du fond : **VU**, et mesurées

Échantillonnées sur `PRINCIPALE_flux_automatisation.png` (couleur dominante
d'une zone pleine, pas un pixel isolé) :

| rôle | valeur | mesure |
|---|---|---|
| fond du canevas | `#121212` | dominante sur 120 × 60 px de fond nu |
| corps du nœud | **`#212121`** | dominante sur 120 × 10 px de corps nu |
| contrôle (champ, bouton, bandeau cliquable) | **`#2B2B2B`** | dominante du champ `Enter path…` et du bandeau `+ Click to add data blocks` |
| bandeau de section repliable | `#262626` | dominante du bandeau `1 Variables` |
| en-tête neutre (nœud qui n'exécute pas) | `#2B2B2B` | dominante de l'en-tête `Evaluate` |

> ✅ **Le `#212121` choisi par Rodolf est exactement le corps de la référence
> principale.** Son dessin est déjà aligné ; il n'y a rien à arbitrer.

⚠️ **Correction à `ELEMENTS_A_DESSINER.md` A9.** Ce document annonce un champ
« en creux `#1b1b20`, plus sombre que le corps ». **La mesure dit le contraire** :
le champ est `#2B2B2B`, soit **10 niveaux au-dessus** du corps. La hiérarchie de
la référence est **montante** : fond `#121212` < corps `#212121` < contrôle
`#2B2B2B` et elle a une raison : sur un fond aussi sombre, un creux plus sombre
que le corps se confond avec le fond dès qu'on dézoome. **PROPOSÉ : adopter la
hiérarchie montante et corriger A9.** (Question ouverte en `Q1`, point 1.)

### 1.2 Rayons, épaisseurs, pas : **DÉCIDÉ** + **VU**

| élément | valeur | source |
|---|---|---|
| rayon du **corps** | **0** | DÉCIDÉ (Rodolf) : appuyé par `174000` et `174227`, qui sont à rayon 0 |
| rayon de l'**en-tête** | **5** (coins hauts seulement) | DÉCIDÉ (Rodolf) |
| filet du corps | 1 px, `#33333C` | PROPOSÉ : il faut *une* séparation avec le fond quand deux nœuds se touchent |
| filet d'exécution sous l'en-tête | **0,087 × la hauteur d'en-tête** : soit **1,8 px** à l'échelle 1, **3,8 px** à l'échelle d'étude des planches (2,1 ×) | DÉCIDÉ, corrigé le 23/08 |
| grille | **points** de 1 px, pas 22 px, `#1C1C1C` | VU (principale : points, pas ~11 px à son échelle) |

⚠️ **La grille est faite de POINTS, pas de lignes** : VU sur la principale.
`174227`, `174000`, `images (2)` et `images (5)` utilisent des lignes ; la
principale gagne, c'est elle le style.

### 1.3 La règle de contraste qui commande tout le reste : **PROPOSÉ**

**Trois plans, jamais plus** : fond, corps, contrôle. Tout élément nouveau doit
se ranger dans l'un des trois. Une quatrième valeur de gris introduit une
hiérarchie que personne ne peut lire : c'est exactement le défaut de
`83576832-…png`, qui a deux teintes de corps *et* deux teintes de colonne, et
qui est la référence la plus difficile à lire du corpus.

---

## 2. Anatomie complète du nœud : tous les micro-éléments

De haut en bas. Chaque ligne est un élément vectoriel dessinable.

```
  ┌───────────────────────────────────────────┐
  │ ▼  Multiplier                          ?  │  ← en-tête (catégorie)
  │    Maths                                  │  ← sous-titre (famille)
  ├═══════════════════════════════════════════┤  ← filet d'exécution
  │  ░░░░░░░░░ aperçu ░░░░░░░░░░░░░░░░░░░░░░  │  ← bloc d'aperçu (escamotable)
  │  ▾ Section                                │  ← en-tête de section
  │ ▌ 1.0 Valeur A          [ 0.500 ]         │  ← rangée de prise
  │ ▌ 1.0 Valeur B             branchée       │  ← rangée branchée (champ retiré)
  │      + ajouter une entrée                 │  ← rangée d'ajout
  │                        Résultat  1.0 ▐    │  ← rangée de sortie
  │  dernière évaluation : 3.5                │  ← ligne d'état
  └───────────────────────────────────────────┘
```

### 2.1 L'en-tête

| micro-élément | spécification | niveau |
|---|---|---|
| **bande** | hauteur 21 px (28 px avec sous-titre), pleine, **couleur = catégorie** | DÉCIDÉ |
| **marqueur de repli `▼`** | triangle plein, 8 px, **collé à gauche dans l'en-tête**, avant le titre. `▼` = déplié, `▶` = replié | VU (`images (3)`, `images (4)` : sur *tous* les nœuds) |
| **titre** | 12,5 px semi-gras, clair, aligné à gauche après le `▼` | VU (principale) |
| **sous-titre** | 9,5 px, **50 % d'opacité**, sur une seconde ligne sous le titre. Porte la **famille** (`Maths`, `Transform`) quand le titre porte l'**opération** (`Multiplier`, `GetWorldX`) | VU (`174227`) |
| **`?` d'aide** | cercle discret 11 px, **toujours à l'extrême droite** | VU (principale : `Evaluate`, `If`) |
| **pictogramme de famille** | 12 px, optionnel, **entre le `▼` et le titre** | VU (`174000` le met à droite, `174057` à gauche). **PROPOSÉ : à gauche**, à droite il entre en conflit avec le `?` et avec la prise de sortie d'en-tête |
| **prise de sortie sur l'en-tête** | pour un nœud à **sortie unique**, la sortie se pose à l'extrême droite de l'en-tête | VU (`images (3)`, `images (4)`) : **PROPOSÉ : on ne le reprend pas** (voir § 3.4) |

**Le sous-titre n'est pas décoratif.** `Multiplier / Maths` et `Multiplier /
Vecteur` sont deux nœuds différents que le seul titre confond. C'est la raison
pour laquelle `174227` le porte sur *tous* ses nœuds.

### 2.2 Le filet d'exécution : **DÉCIDÉ**

Trait plein collé sous l'en-tête, sur toute la largeur. ⚠️ **Son épaisseur
est un RATIO, pas un nombre de pixels** : c'est la règle zéro, et ce
paragraphe l'enfreignait :

> **filet d'exécution = 0,087 × la hauteur de l'en-tête** (mesuré :
> 11,00 / 126,64 sur le nœud de référence de Rodolf).

| | épaisseur |
|---|---|
| à l'échelle 1 de l'éditeur (en-tête 21 px) | **1,8 px** |
| à l'échelle d'étude des planches (2,1 ×, celle des prises) | **3,8 px** |

🔴 **Ce paragraphe a annoncé « 2,5 px » jusqu'au 23/08**, et ce nombre ne
venait d'aucune mesure : il précédait le relevé du `.sketch`. Les huit
planches l'ont donc dessiné à 2,5 : **ni l'une ni l'autre des deux valeurs
justes**. Corrigé dans `gen.py` (`FILET_EXEC = 3.8`), les sept planches
régénérées d'un seul geste.

Couleur :

- **orange `#F79A28`** : le nœud **exécute** (il a au moins une prise d'exécution) ;
- **pétrole `#0A555F`** : le nœud **n'exécute pas** (il calcule).

⚠️ **Un nœud de matériau porte donc TOUJOURS le filet pétrole**, sans exception
(§ 6.4). C'est le seul indice qui reste quand on a dézoomé au point de ne plus
lire les prises, et c'est ce qui permet la lecture en diagonale d'un blueprint.

### 2.3 Le corps

| micro-élément | spécification | niveau |
|---|---|---|
| **bloc d'aperçu** | pleine largeur moins 8 px de marge, **immédiatement sous le filet, AVANT la première rangée**. Escamotable : quand il disparaît, les rangées remontent et le nœud raccourcit d'autant | VU (`images (4)`, les deux états côte à côte) |
| **en-tête de section** | bandeau `#262626` pleine largeur, `▾`/`▸` à gauche, libellé, **comptage optionnel à gauche du libellé** (`1 Variables`) | VU (principale) |
| **rangée** | hauteur 24 px. Étiquette à gauche, contrôle aligné à droite | VU |
| **rangée d'ajout** | `+ ajouter une entrée`, texte centré atténué sur bandeau `#2B2B2B` | VU (principale : `+ Click to add data blocks`) |
| **ligne d'état** | 10 px, atténuée, **en pied de corps**, hors des rangées. Porte la dernière valeur évaluée | VU (`83576832` : `Last Evaluation: True`, `null`) |
| **poignée de redimensionnement** | triangle strié 8 px au coin bas-droit, **uniquement sur les nœuds redimensionnables** (aperçu, commentaire, cadre) | VU (`83576832`) |

🔴 **NON TRANCHÉ : la largeur du nœud.** Aucune référence ne dit si elle est
fixe, si elle s'adapte au plus long libellé, ou si elle est redimensionnable à la
souris. Les trois existent dans le corpus. **À décider avant le codage**, parce
que ça change la sérialisation (une largeur libre doit être enregistrée).

### 2.4 Les contrôles de rangée : la liste complète

Tous sont alignés à droite, dans **une seule colonne de contrôle**. C'est ce qui
permet à l'œil de descendre le nœud en ligne droite.

| # | contrôle | apparence | niveau |
|---|---|---|---|
| 1 | **champ numérique** | rectangle `#2B2B2B`, rayon 2, texte 10,5 px aligné à droite | VU |
| 2 | **champ de texte** | idem, texte aligné à gauche, invite atténuée (`Entrer un chemin…`) | VU (principale) |
| 3 | **liste déroulante** | idem + `▾` collé à droite | VU (`83576832` : `Equal ▾`) |
| 4 | **nuancier de couleur** | rectangle plein 36 × 14, filet 1 px clair. **Damier sous la couleur si l'alpha < 1** | VU (`images (3)`, `images (4)` : rectangle cyan plein) ; damier **PROPOSÉ**, sans lui, un noir opaque et un transparent sont identiques |
| 5 | **case à cocher** | carré 12 × 12, filet 1,5 px ; coché = carré plein + `✓`. **Occupe la colonne de contrôle**, pas une colonne à part | VU (`images (3)` : `Invert ▢` ; `images (4)` : `Invert Absor ▢`) |
| 6 | **valeur en lecture seule** | **texte gris `#6A6A6A` aligné à droite, SANS cadre et SANS fond** | VU (`images (3)`, `images (4)`, `origami`) |
| 7 | **bouton à glyphe** | carré 18 × 18 `#2B2B2B`, glyphe centré | VU (principale : bouton chaîne) |
| 8 | **bouton pleine largeur** | bandeau `#2B2B2B`, texte centré | VU (`83576832` : `Run`, `Step`) |
| 9 | **champ multiligne** | zone `#2B2B2B` de hauteur libre, coloration syntaxique | VU (principale) |
| 10 | **poignée de réordonnancement** | 6 points en 2 × 3, **à GAUCHE de l'étiquette** | VU (principale) |
| 11 | **barre d'édition** | dégradé, courbe, rampe : occupe la largeur (§ 7.5) | VU (`planche_01`), pas dans le corpus |

⚠️ **6 est le micro-élément le plus facile à rater et le plus utile.** Une
**valeur affichée** et un **champ éditable** ne doivent pas se ressembler : le
champ a un fond, la valeur n'en a pas. Dans `images (4)`, `Roughness 0.001` n'est
pas éditable sur le nœud : il faut le panneau. Le dessin le dit sans un mot.

---

## 3. Les prises

### 3.1 Géométrie : **DÉCIDÉ**, et confirmée par la mesure

**Rectangle haut et étroit** (ratio 1 : 3,7), rayon 2. ⚠️ **Deux corrections
apportées par le relevé du 22/08 dans `editeur_nodal.sketch` :**

1. ❌ **elle n'est PAS à cheval.** Le corps commence à `x = 17,3` et la prise
   occupe `[0 ; 17,3]` : elle est **entièrement à l'extérieur, collée au bord**.
   ⚠️ **La prise d'EXÉCUTION, elle, chevauche vraiment** : 33,7 px à l'intérieur du
   corps. C'est une **différence voulue** entre les deux familles : *« les prises
   d'instruction doivent bien se marier au nœud »*.
2. ❌ **`17 × 63` n'est pas une taille finale.** Le `.sketch` est à l'échelle
   **1 unité = 1 pixel** (prouvé : la capture de référence y est posée à ses
   dimensions exactes, 751 × 473), et le nœud de Rodolf y fait **1 168,5 px de
   large** : **six fois** un nœud réel. C'est une **maquette d'étude**.

✅ **La règle à retenir n'est donc pas un nombre de pixels, c'est un rapport, et
il est exact : `63,3 / 126,6 = 0,500000`.**

> **La prise de donnée fait exactement la MOITIÉ de la hauteur de l'en-tête.**

| | rapport à l'en-tête | à l'échelle finale (en-tête 21 px) |
|---|---|---|
| prise de **donnée** | **0,1367 × 0,5000** | **2,9 × 10,5 px** |
| prise d'**exécution** | 0,351 × **0,409** : *pas* la moitié | **8,6 × 10,9 px** |
| largeur du corps | **9,23** | **194 px** |
| barre d'exécution | 0,087 | **1,8 px** |

🔴 **CONSÉQUENCE à trancher, et elle touche les cinq planches : mais pas comme
ce document l'a d'abord écrit.**

⚠️ **Correction du 22/08** : j'ai annoncé « la prise est 2,095 × trop grosse et le
nœud 1,140 × trop étroit ». **Les deux moitiés étaient mal dites.**

- ❌ **Le nœud n'est pas trop étroit.** J'avais comparé **un** nœud de 170 px :
  c'est le **second plus étroit sur 38**, et **87 % des nœuds des planches sont
  PLUS LARGES** que le ratio de Rodolf (médiane 270 px). ✅ **La largeur suit le
  CONTENU, pas l'en-tête** : il n'y a aucun écart de largeur à corriger.
- ⚠️ **Le `2,095` n'est pas une prise trop grosse, c'est un MÉLANGE D'ÉCHELLES** :
  les prises des planches sont à l'échelle **0,3476** du dessin de Rodolf, leur
  en-tête à l'échelle **0,1659**. Le rapport des deux **est** 2,095. Et `0,1659`
  n'est pas une erreur : **c'est l'échelle 1 de l'éditeur réel**.

🔴 **Ce qui reste à trancher est donc l'ÉCHELLE PROPRE DES PLANCHES**, à appliquer
une seule fois à **tous** les éléments. ⚠️ **Ramener simplement les prises à
2,9 × 10,5 a été essayé en bac à sable et REGARDÉ : les formes `tableau` et `dico`
deviennent indistinguables** (segments à 2,17 px, demi-largeur à 0,65 px) et la
distinction creux / plein disparaît : **la planche 02 perd exactement ce qu'elle
enseigne.** Détail et options : `ELEMENTS_A_DESSINER.md` § A0.

📌 **Le principe qui en sort, et il vaut au-delà de ce cas** : **une planche
adopte les RATIOS de la référence, jamais ses pixels.** Rodolf a lui-même dessiné
son nœud à **6 ×** la taille réelle : un document d'étude n'est pas une capture
d'écran de l'éditeur.

### ✅ DÉCIDÉ le 22/08 : on garde ses proportions, on élargit la ZONE SENSIBLE

🔄 **Décision réversible**, prise sur l'autorité déléguée (robustesse et
modularité) en l'absence de Rodolf. **Elle ne coûte rien à défaire** : si Rodolf
retouche son nœud de référence, **seul le facteur d'échelle change** et tout le
reste de ce paragraphe reste vrai.

**Le problème posé** : à l'échelle mesurée, la prise de donnée fait **2,9 px de
large** : plus fin que ce qu'une souris attrape confortablement.

**Ce qui a été pesé, et pourquoi ça ne remet pas le dessin en cause** : `17,3 ×
63,3` est un rapport de **1 : 3,66**. Ce n'est pas un carré rétréci, c'est une
**languette fine et haute** : un parti pris de dessin courant, qui se lit très
bien comme une bande colorée sur le bord. ⚠️ **Le problème n'est donc pas la
lisibilité, c'est la SAISIE** : et confondre les deux aurait conduit à grossir le
dessin pour régler un problème qui n'est pas dans le dessin.

**La règle :**

> **La zone sensible est plus large que la forme.** La prise se DESSINE à
> `2,9 × 10,5 px` et se SAISIT sur **10 à 12 px de large**, centrée sur elle et
> débordant des deux côtés du bord.

✅ **Trois raisons de préférer ça à une prise plus grosse :**

1. **ça ne touche pas au dessin** : donc ça ne périme aucune planche, aucune
   valeur, et ça ne se contredit avec rien ;
2. **la zone sensible est de toute façon nécessaire**, même avec des prises de
   6 px : un éditeur nodal utilisable a toujours une tolérance de saisie plus
   large que ses cibles ;
3. **elle est modulable indépendamment** : on peut l'élargir au toucher ou la
   réduire à la souris de précision **sans redessiner quoi que ce soit**.

⚠️ **Deux choses à tenir avec cette règle**, sans quoi elle se retourne :

- **les zones sensibles de deux prises voisines ne doivent pas se recouvrir.** À
  10-12 px de large pour un pas de rangée de 24 px, il reste de la marge
  verticalement : mais **deux prises sur le MÊME bord à moins de 12 px l'une de
  l'autre deviendraient indiscernables au clic**. C'est le seul cas à vérifier ;
- **la zone sensible ne se dessine JAMAIS**, même au survol. Ce qui s'éclaire au
  survol, c'est la **prise** : sinon l'utilisateur apprend une cible qui n'est pas
  celle qu'il vise.

🔴 **À confirmer par Rodolf** : soit les planches s'alignent sur son nœud, soit
il retouche son nœud de référence. **Ce qu'on ne peut pas garder, c'est les deux
à la fois.** En attendant, ses proportions font foi.

> **VU** : la principale utilise des barres verticales à coins arrondis, ~5 × 14
> px à son échelle (ratio 1 : 2,8), **exactement la même famille de forme**. Le
> choix de Rodolf est plus élancé mais du même dessin. Ce n'est pas une
> invention.

**Le fil part du milieu du bord extérieur, horizontalement** : VU sur la
principale (trois paires vérifiées).

### 3.2 Les deux familles de forme : **DÉCIDÉ**

| | forme | pourquoi |
|---|---|---|
| **valeur** | rectangle 17 × 63, rayon 2 | |
| **exécution** | même rectangle **terminé par une pointe** vers la droite | DÉCIDÉ (Rodolf a tranché contre le triangle) |

⚠️ **Il faut le dire franchement : aucune référence ne montre le rectangle à
pointe.** Le corpus propose **quatre** formes d'exécution différentes : barre
colorée identique aux données (principale), double chevron `»` (`174000`),
triangle plein `▶` (`174057`, `174227`), carré-dans-carré (`83576832`). Le
rectangle à pointe est un **ajout assumé**, et il est meilleur que les quatre
pour une raison précise : **il appartient à la même famille de forme que la
prise de valeur** (donc l'œil apprend un seul objet) **tout en s'en distinguant
par la silhouette** (donc il reste lisible en vision déficiente, où la couleur
seule échoue).

### 3.3 Creux et plein : **DÉCIDÉ**

**Creux = non branché. Plein = branché.**

> **VU trois fois, de trois façons différentes** : anneau creux → disque plein
> (`images (3)`, `images (4)`, `83576832`) ; prise sombre → prise vive
> (`origami`) ; et **Octane fait les deux à la fois** : la prise passe de creuse
> à pleine **et** l'étiquette passe du gris à l'orange.

**PROPOSÉ : on reprend les deux signaux ensemble**, comme Octane. Raison : la
prise fait 17 px de large ; à 55 % de zoom, creux et plein ne se distinguent
plus. La couleur de l'étiquette, elle, tient un palier de plus.

| état | prise | étiquette |
|---|---|---|
| non branchée | contour 2 px de la couleur du type, intérieur `#212121` | `#C8CCD4` |
| branchée | rectangle plein de la couleur du type | **`#F79A28`** |

⚠️ **Et une entrée branchée perd son champ de saisie** : DÉCIDÉ. La valeur
saisie n'a plus de sens quand un fil la remplace ; la laisser visible fait croire
qu'elle compte encore. C'est ce que fait Blender, et c'est ce que fait Octane
(`Absorption`, `Scattering` et `Medium` n'ont aucune valeur affichée).

### 3.4 Où vivent les prises : **DÉCIDÉ**

| | position |
|---|---|
| **entrée d'exécution** | **toujours unique**, sur le bord gauche de **l'en-tête** |
| **sortie d'exécution unique** | bord droit de l'en-tête, avec son libellé dans la bande |
| **sorties d'exécution multiples** | **dans le corps**, une rangée chacune, dès qu'il y en a plus d'une |
| **entrées de valeur** | bord gauche du corps, une par rangée |
| **sorties de valeur** | bord droit du corps, une par rangée |

> **VU** : `174227` met exactement ça `▶` sur le bord gauche de l'en-tête,
> `Continue ▶` sur le bord droit de la même bande. C'est la référence la plus
> proche de notre cible blueprint.

**PROPOSÉ : la sortie de VALEUR ne se pose jamais sur l'en-tête**, contrairement
à Octane (`images (3)`, `images (4)`). Raison : l'en-tête est déjà occupé par le
`▼`, le titre, le sous-titre et le `?` ; et surtout, **si la valeur pouvait vivre
sur l'en-tête, l'en-tête cesserait d'être le lieu réservé à l'exécution** : or
c'est précisément ce qui permet de lire la ligne de vie en diagonale.

⚠️ **Une rangée peut porter une entrée à gauche ET une sortie à droite** : VU
(`174227` : `Value A [champ] … Set Var [champ] ■`). **PROPOSÉ : autorisé mais
jamais imposé** ; utile pour `Écrire variable` qui prend une valeur et la
renvoie.

### 3.5 La pastille de type : **DÉCIDÉ** (couleur **et** glyphe)

Petit rectangle 19 × 15, rayon 2, fond = couleur du type à 22 % d'opacité,
glyphe court centré en 8,5 px.

**Position : VU sur la principale** : **à gauche de l'étiquette pour une entrée**
(`123 Data`), **à droite pour une sortie** (`Result 123`). Autrement dit :
**toujours du côté de la prise.** Même règle pour la valeur affichée dans
`origami` (`8 Option` à gauche pour une sortie, `Bounciness 5` à droite pour une
entrée) : c'est une convention robuste, elle place l'information sur le chemin de
l'œil qui suit le fil.

---

## 4. Les types de donnée : couleur, glyphe, et la raison chiffrée

### 4.1 Le problème, mesuré avant d'être résolu

`CATALOGUE_NOEUDS.md` § 5quinquies pose la question : *« douze couleurs
discernables, c'est beaucoup »*. **Ce n'est pas « beaucoup », c'est impossible,
et on peut le chiffrer.**

J'ai construit un jeu de 16 couleurs (une par type), puis mesuré **toutes les
paires** en distance CIEDE2000, dans quatre conditions : vision normale,
**protanopie**, **deutéranopie**, **tritanopie** (simulation Viénot 1999).
Résultat : **plancher de 0,89** `réel` et `couleur` sont **indiscernables** en
protanopie. Six autres paires sous 3.

Puis j'ai cherché, par sélection gloutonne max-min sur une grille de 1 080
couleurs candidates (toutes de clarté L\* entre 58 et 88, donc lisibles sur le
corps `#212121`), **le plus grand nombre de couleurs mutuellement distinctes**.
La courbe tombe vite :

| nombre de couleurs | distance minimale garantie |
|---|---|
| 2 | 53,0 |
| 3 | 13,2 |
| 4 | 12,9 |
| 5 | 11,4 |
| 6 | 10,5 |
| 7 | 9,4 |
| 8 | 9,4 |
| 9 | 8,4 |

**Le coude est à 6.** Au-delà, on paie chaque couleur supplémentaire par une paire
qu'on ne peut plus séparer.

> **Conclusion mesurée : on ne peut pas avoir plus de six ou sept couleurs de
> prise. Donc la couleur porte la FAMILLE, et le glyphe porte le TYPE EXACT.**
> Ce n'est pas un compromis esthétique, c'est ce que la mesure autorise.

Un second essai le confirme par la négative : donner à chaque membre d'une
famille sa propre clarté (vec2 clair → transformation sombre) fait **rechuter le
plancher inter-familles à 2,2** : le vert sombre de `matrice` rejoint l'orange
d'`exécution` en deutéranopie. **Une famille = une seule couleur, plate.**

### 4.2 La palette : **PROPOSÉ**, plancher mesuré à **11,0**

| famille | couleur | ce qu'elle regroupe | raison |
|---|---|---|---|
| **exécution** | **`#F79A28`** | l'ordre d'exécution | DÉCIDÉ : orange Rihen, et déjà la couleur du filet d'exécution : le même signal partout |
| **nombre** | **`#17B2EB`** | réel, entier, booléen | ce sont les trois types **inter-convertibles** : un booléen vaut 0 ou 1, un entier est un réel. Même famille de conversion = même couleur |
| **géométrie** | **`#C0EB81`** | vec2, vec3, vec4, matrice, transformation | tout ce qui a des **composantes** et vit dans l'espace |
| **texte** | **`#F2559B`** | chaîne | seul type dont on ne fait aucune arithmétique : il mérite d'être seul |
| **apparence** | **`#D9B6A3`** | couleur, texture, matériau, shader | tout ce qui **décrit une surface**. Terre cuite : c'est la matière |
| **référence** | **`#81EBEB`** | objet, entité, actif | ce qui **désigne** au lieu de contenir |
| **quelconque** | **`#9AA3AD`** | générique, résolu au branchement | gris neutre : **l'absence de type doit ressembler à l'absence de couleur** |

**Validation, tous modes de vision confondus :**

- **plancher = 11,0** (`texte` / `quelconque`, en protanopie) ;
- paire suivante 12,1, puis 13,3 : la distribution est régulière, il n'y a pas
  une paire limite isolée ;
- **contraste minimal sur le corps `#212121` = 5,0 : 1** (`texte`), tous les
  autres au-dessus de 6,3 : 1. Une prise de 17 px de large reste visible.
- `exécution` contre `géométrie` tombe à 11,4 en deutéranopie : **mais ces deux-là
  ne se confondent jamais, parce que leur prise n'a pas la même forme.** La
  couleur est un signal redondant pour ce couple, pas le seul.

⚠️ **Le rouge d'erreur** (`#E4443C`, § 11.1) est à **7,1** de `texte` en
tritanopie. C'est faible : mais l'erreur n'apparaît **jamais sur une prise** :
elle vit sur le filet et l'en-tête, à une tout autre échelle, avec un `!`. **À
surveiller si l'erreur descendait un jour au niveau de la prise.**

### 4.3 Les types atomiques

| type | famille / couleur | glyphe | ce qu'il montre non branché |
|---|---|---|---|
| **réel** | nombre `#17B2EB` | `1.0` | champ numérique, 3 décimales |
| **entier** | nombre `#17B2EB` | `12` | champ numérique, sans décimale |
| **booléen** | nombre `#17B2EB` | `V/F` | **case à cocher** (contrôle 5), jamais un champ |
| **texte** | texte `#F2559B` | `abc` | champ de texte, invite atténuée |

**PROPOSÉ : pourquoi `1.0` et `12` et pas `f` et `i`** : le glyphe montre **la
forme de la donnée**, pas son nom savant. Un artiste lit `1.0` sans avoir appris
ce qu'est un flottant. Même raison pour `V/F` plutôt que `bool`.

### 4.4 Les types composés

| type | famille / couleur | glyphe | ce qu'il montre non branché |
|---|---|---|---|
| **vec2** | géométrie `#C0EB81` | `XY` | 2 champs sur une ligne (plié) |
| **vec3** | géométrie `#C0EB81` | `XYZ` | 3 champs sur une ligne (plié) |
| **vec4** | géométrie `#C0EB81` | `XYZW` | 4 champs (plié) |
| **couleur** | apparence `#D9B6A3` | `RVB` | nuancier + damier si alpha |
| **matrice** | géométrie `#C0EB81` | `M4` | **rien** : pas de champ (§ 4.5) |
| **transformation** | géométrie `#C0EB81` | `TRS` | 3 lignes pliées : position, rotation, échelle |
| **tableau** | *couleur du contenu* | `[ ]` | § 5 |
| **dictionnaire** | *couleur du contenu* | `{ }` | § 5 |
| **référence d'objet** | référence `#81EBEB` | `OBJ` | nom de l'objet, ou `— aucun —` |
| **texture** | apparence `#D9B6A3` | `TEX` | § 6 |
| **matériau** | apparence `#D9B6A3` | `MAT` | § 6 |
| **shader** | apparence `#D9B6A3` | `SH` | **rien** : un shader ne se saisit pas |
| **quelconque** | quelconque `#9AA3AD` | `?` | **rien** tant qu'il n'est pas résolu |

⚠️ **`couleur` n'est PAS dans la famille géométrie, alors qu'un `vec3` et une
couleur RVB ont le même contenu.** C'est délibéré, et c'est déjà écrit dans
`CATALOGUE_NOEUDS.md` § 2 : *« une couleur a un espace colorimétrique, pas un
vecteur »*. Les brancher l'un sur l'autre sans le dire est la source d'erreur la
plus classique d'un graphe de matériau : un vecteur normalisé interprété comme du
sRGB. **Deux familles de couleur différentes rendent la faute visible avant le
rendu.**

### 4.5 Les types qui n'affichent rien : **PROPOSÉ**

`matrice`, `shader`, `quelconque` non résolu : **rangée avec sa prise et son
étiquette, colonne de contrôle vide.**

Raison : une matrice 4 × 4 saisie à la main sur un nœud, ce sont **seize champs**
le nœud devient plus haut que l'écran pour une donnée que personne n'écrit à
la main. **PROPOSÉ : la matrice se produit (par un nœud `Composer transformation`)
ou se branche, elle ne se saisit pas.** Si Rodolf veut la saisie, elle va dans le
panneau latéral, jamais sur le nœud.

### 4.6 Plier / déplier une donnée composée : **DÉCIDÉ** (rappel)

`CATALOGUE_NOEUDS.md` § 5ter distingue **plier/déplier** (affichage, une seule
prise, aucun lien nouveau) de **séparer/recombiner** (structure, trois prises,
trois liens possibles). **La règle qui les sépare : est-ce que le nombre de liens
possibles change ?**

Ce que le dessin doit rendre visible, et qui n'est nulle part encore :

- **plié** → `Position  [0.0] [1.0] [0.0]` **une** prise en face de la rangée ;
- **déplié** → `Position` puis trois sous-rangées `X` `Y` `Z` **indentées de
  12 px, sans prise propre**, et **toujours une seule prise**, centrée en face du
  libellé `Position` ;
- **séparé** → trois rangées de plein rang `Position X`, `Position Y`,
  `Position Z`, **chacune avec sa prise**, et **plus aucune prise sur
  `Position`**.

⚠️ **L'indentation sans prise est le signal.** C'est elle qui dit « je regarde le
contenu » plutôt que « j'ai trois branchements ». Sans elle, déplié et séparé sont
indistinguables : et l'utilisateur croit pouvoir brancher `Y` seul.

🔴 **NON TRANCHÉ, et déjà signalé au catalogue** : que devient un lien branché sur
`Position` quand on sépare ? Unreal le **casse**. L'alternative (le router vers
les trois) rend la recombinaison ambiguë. **C'est un arbitrage de modèle, pas de
dessin** : mais le dessin doit savoir lequel montrer.

---

## 5. Les tableaux et les dictionnaires : en détail

C'est la partie que Rodolf a nommée en premier, et c'est la moins couverte par le
corpus. **Une seule image du corpus montre quelque chose qui y ressemble** :
`origami_patcher.webp`, où `Option Picker` empile `174`, `120`, `58` sous sa
première rangée, sans étiquette, en gris atténué. Elle ne montre **ni la
longueur, ni le type contenu, ni le repli**. Tout le reste de cette section est
**PROPOSÉ**.

### 5.1 Le principe : un tableau n'est pas un type, c'est une FORME

**PROPOSÉ, et c'est la décision structurante de cette section.**

Un tableau de réels reste bleu `#17B2EB`. Un tableau de couleurs reste terre
cuite `#D9B6A3`. **La couleur dit toujours ce qu'il y a dedans ; c'est la forme
de la prise qui dit combien.**

Trois raisons, dans l'ordre de force :

1. **La mesure de § 4.1 l'impose.** Six couleurs disponibles ; en donner une au
   « tableau » et une au « dictionnaire » coûterait deux familles de type, et on
   perdrait quand même l'information « tableau **de quoi** ».
2. `CATALOGUE_NOEUDS.md` § 5bis l'exige explicitement : *« il faut pouvoir
   montrer le type contenu »*. Une couleur propre au tableau le rend impossible.
3. C'est **composable** : tableau de tableaux, dictionnaire de couleurs, tableau
   de références : la forme se compose, la couleur non.

### 5.2 L'apparence de la prise

| | dessin de la prise 17 × 63 | glyphe de pastille |
|---|---|---|
| **scalaire** | rectangle plein d'un seul tenant | `1.0` |
| **tableau** | **trois segments empilés**, séparés par deux fentes de 3 px au fond du corps | `[1.0]` |
| **dictionnaire** | **grille 2 × 3** : les trois segments, plus une fente verticale au milieu (la clé à gauche, la valeur à droite) | `{1.0}` |

Le glyphe **encadre celui du contenu** : `[1.0]` se lit « tableau de réels »,
`{abc}` « dictionnaire de textes », `[[1.0]]` « tableau de tableaux de réels ».
On lit la structure sans la nommer.

⚠️ **Ce que ça donne au dézoom, et c'est le point faible à assumer** : à 55 %,
les fentes de 3 px disparaissent : **un tableau redevient visuellement un
scalaire**. Le fil, lui, tient un palier de plus (§ 5.3). **PROPOSÉ : c'est
acceptable**, parce qu'à 55 % on ne branche plus, on lit la structure ; et parce
que la seule alternative : une couleur propre, coûte plus cher (§ 5.1).

### 5.3 L'apparence du fil

| | trait |
|---|---|
| **valeur** | trait simple, 2 px, couleur du type |
| **tableau** | **trait double** : deux traits de 1,4 px espacés de 2,5 px |
| **dictionnaire** | **trait double dont le trait inférieur est pointillé** (3-3) |
| **exécution** | trait simple, **3,5 px**, toujours orange, jamais coloré par un type |

Raison du double trait plutôt qu'un trait plus épais : **l'épaisseur est déjà
prise** par l'exécution. Deux traits parallèles restent lisibles à 55 % là où une
différence d'épaisseur ne l'est plus, et ils disent visuellement « plusieurs ».

Raison du pointillé pour le dictionnaire : il faut un troisième état sur le même
axe, et **le pointillé est déjà, ailleurs, le signe de « en cours / incomplet »**
(le fil en cours de tirage). ⚠️ **Collision assumée** : mais le fil de tirage est
gris et suit le curseur ; il ne se confond pas avec un fil posé et coloré. **Si
Rodolf juge la collision trop risquée, la solution de repli est un troisième
trait plutôt qu'un pointillé** ; je ne l'ai pas prise parce que trois traits de
1,4 px font 6 px de large et se confondent avec un fil d'exécution.

### 5.4 Le nœud qui PRODUIT un tableau

**PROPOSÉ : forme n° 9 du § 7.** Un nœud de calcul dont le corps est une **liste
de rangées à charge variable** :

```
┌──────────────────────────────┐
│ ▼ Construire tableau      ?  │
├══════════════════════════════┤  filet pétrole
│ ▌ 1.0  0                     │   ← élément 0, prise + valeur
│ ▌ 1.0  1                     │
│ ▌ 1.0  2                     │
│        + ajouter un élément  │
│  3 éléments                  │   ← ligne d'état
│              tableau  [1.0] ▐│
└──────────────────────────────┘
```

- **chaque élément est une vraie prise** : il peut être branché individuellement.
  ⚠️ **Ce n'est PAS le choix du `ColorRamp`, contrairement à ce que ce paragraphe
  disait** : les arrêts d'une rampe sont une **propriété** (§ 7.5, § 17 C1), pas
  des prises. **Les deux nœuds ont l'air voisins et ne le sont pas** : un
  `Construire tableau` produit N valeurs *que l'on branche* ; une rampe porte N
  arrêts *que l'on règle*. **La ressemblance de silhouette est un piège, et je
  m'y étais pris** ;
- la rangée d'ajout et le `−` par ligne pilotent la longueur ;
- ⚠️ **repli obligatoire au-delà de 8 éléments** : les rangées 9 et suivantes sont
  remplacées par une **rangée `… et 492 autres`**, dépliable. `CATALOGUE_NOEUDS.md`
  § 5bis pose l'exigence (*« un tableau de 500 entrées détruit le canevas »*) ;
  **8 est PROPOSÉ**, pour que le nœud reste plus court que le `Principled` déplié.

**Le dictionnaire** a le même nœud avec **deux colonnes** : `clé` (champ de texte)
et `valeur` (prise + contrôle). **La clé n'a jamais de prise** : PROPOSÉ, raison :
une clé branchée rendrait la structure du dictionnaire imprévisible à
l'édition, donc non compilable pour un matériau.

### 5.5 Le nœud qui PARCOURT un tableau

**PROPOSÉ : forme n° 10.** C'est un nœud d'exécution, et **sa silhouette doit
être reconnaissable entre toutes**, parce qu'il est le seul à avoir **deux
sorties d'exécution de nature différente** :

```
┌────────────────────────────────────┐
│ ▶ ▼ Pour chaque                 ?  │  ← entrée d'exéc. sur l'en-tête
│      Boucle                        │
├════════════════════════════════════┤  filet ORANGE
│ ▌[1.0] éléments                    │
│                    corps de boucle ▶│  ← exéc., une fois PAR élément
│                         élément 1.0▐│  ← la valeur courante
│                          indice  12▐│
│                      terminé       ▶│  ← exéc., une seule fois, à la fin
│  0 / 3                             │  ← ligne d'état pendant l'exécution
└────────────────────────────────────┘
```

⚠️ **`corps de boucle` et `terminé` doivent se distinguer sans lire l'étiquette**
c'est la faute la plus commune du débutant en blueprint. **PROPOSÉ : une ligne
vide de 8 px entre les deux**, plus le fait que `terminé` est la dernière rangée.
Ce n'est pas énorme ; **je n'ai pas mieux, et je préfère le dire.**
🔴 **NON TRANCHÉ** : si Rodolf veut un signal plus fort (une teinte de rangée, un
glyphe de boucle sur la prise), c'est son appel.

### 5.6 🔴 Ce qui se passe quand on branche un tableau sur une entrée scalaire

**La question la plus importante de cette section, et le corpus n'en dit rien.**
Trois politiques existent dans l'industrie, et elles ne se ressemblent pas :

| politique | qui la pratique | conséquence |
|---|---|---|
| **A : refus sec** | Unreal | la prise s'éteint pendant le tirage, le lien ne se fait pas |
| **B : adaptation implicite** | Houdini, Blender (geometry nodes) | le nœud s'exécute N fois, une par élément. Puissant, et **invisible** |
| **C : refus utile** | - | on refuse, **et on propose le nœud qui répare** |

**PROPOSÉ : C.** Voici ce que ça donne, précisément :

1. pendant le tirage, la prise scalaire s'affiche **incompatible** (éteinte, 30 %
   d'opacité, § 11.4) ;
2. **si l'utilisateur relâche quand même dessus**, on n'annule pas le geste : on
   ouvre la **recherche de nœud filtrée** (§ 12.1) sur les seuls nœuds qui vont
   de `[T]` vers `T` `Élément à l'indice`, `Premier`, `Réduire`, `Pour chaque` ;
3. le nœud choisi **s'insère entre les deux** et les deux liens se font.

Raison du refus plutôt que de l'adaptation : **le graphe est partagé entre le
matériau et le blueprint** (`CATALOGUE_NOEUDS.md` § 7). L'adaptation implicite
est défendable dans un graphe qui s'évalue ; elle ne l'est pas dans un graphe
**qui se compile vers NkSL** : une boucle implicite de longueur inconnue à la
compilation n'a pas de traduction en shader. **Une même règle doit valoir dans les
deux mondes**, donc c'est la plus stricte qui gagne.

Raison du « refus **utile** » plutôt que du refus sec : le refus sec laisse
l'utilisateur devant un lien qui ne se fait pas, sans lui dire pourquoi ni quoi
faire. **Le moment où l'éditeur en sait le plus sur l'intention est exactement
celui où on relâche le bouton** : le gâcher est un luxe.

### 5.7 Les autres nœuds de tableau : inventaire

Nommés dans `CATALOGUE_NOEUDS.md` § 5bis, ils suivent tous des formes déjà
définies, aucun ne demande un dessin propre :

| nœud | forme | filet |
|---|---|---|
| `Longueur` | transformateur (§ 7.2) | pétrole |
| `Élément à l'indice` | transformateur | pétrole |
| `Ajouter` / `Retirer` | exécution (§ 7.7) | orange |
| `Filtrer` / `Trier` | transformateur à charge variable | pétrole |
| `Clés` / `Valeurs` (dictionnaire) | séparateur (§ 7.4) | pétrole |
| `Contient la clé` | transformateur → booléen | pétrole |

---

## 6. Textures et matériaux

### 6.1 Ce que la référence montre : **VU**, et c'est décisif

`images (4).jpg` est **la seule image du corpus qui montre le même graphe dans
deux états**, légendés `NODE PREVIEW ON` et `NODE PREVIEW OFF`. Relevé :

- **ON** : le nœud `OctSpecular1` porte, **entre l'en-tête et la première
  rangée**, une **vignette carrée** en pleine largeur moins une marge, montrant
  une sphère rendue **sur un damier** ;
- **OFF** : la vignette disparaît **entièrement**, les rangées remontent contre
  l'en-tête, le nœud **raccourcit d'autant**. Largeur, couleurs, ordre des
  rangées : identiques ;
- `images (3)` montre la même chose sur une **texture** : `ImageTexture` porte la
  vignette de l'image chargée, plus haute que large.

**Conclusions VU, sans interprétation** : l'aperçu est un **bloc de corps
escamotable en pleine largeur**, pas une décoration d'en-tête, pas une infobulle.
Et dans cette image, il se **bascule globalement** (tous les nœuds ensemble),
pas nœud par nœud.

⚠️ **Ce que la référence ne montre PAS** : ni la taille, ni le chemin, ni
l'espace colorimétrique n'apparaissent nulle part sur le nœud. Rodolf les demande
explicitement. **Tout le § 6.2 est donc PROPOSÉ.**

### 6.1bis Quels nœuds portent un aperçu : ✅ **DÉCIDÉ le 23/08** (Rodolf)

> *« il manque les prévisualisations : sur le `Principled BSDF`, sur les nœuds de
> texture, et sur le bruit de surface. »* : **Rodolf, 23/08.**

⚠️ **Il n'y a qu'UN mécanisme d'aperçu, et ce paragraphe ne l'invente pas** : le
bloc de corps escamotable du § 6.1, avec sa bascule ON/OFF, son voile de 30 % +
point qui pulse quand il est périmé (§ 6.3), et sa dégradation par palier
(§ 6.5). **Ce qui manquait n'était pas le mécanisme : c'était la liste des nœuds
qui le portent.** La voici.

| famille | ce que la vignette montre | pourquoi elle vaut son coût |
|---|---|---|
| **texture** (`Texture image`) | l'image chargée, recadrée au centre, **damier sous l'alpha** | **VU** (`images (3)`). Sans elle, un nœud de texture est un chemin de fichier : on ne sait pas ce qu'on a chargé |
| **surface** (`Principled`, `Diffus`, `Émission`, `Mélange shader`) | une **sphère rendue** avec le matériau, sur damier | **VU** (`images (4)`). C'est le seul endroit où l'on voit l'effet d'un réglage **sans compiler tout le graphe** |
| **procédural** (`Bruit`, `Damier`, `Voronoi`, `Onde`, `Briques`, `Dégradé`) | le motif engendré, **carré, en niveaux de gris pour une sortie `fac`**, en couleur pour une sortie `color` | 🔴 **c'est le cas où l'aperçu sert le PLUS.** Un bruit se règle par `échelle` / `détail` / `octaves` **trois nombres dont aucun ne se lit.** Sans vignette, on règle un bruit à l'aveugle et l'on recompile à chaque essai |
| **charge variable** (`ColorRamp`, `Courbe`) | ⚠️ **pas un aperçu : leur ÉDITEUR** (§ 7.5), la barre, le tracé | **à ne pas confondre.** L'éditeur est *interactif* et vit à la même place ; il **dégrade** en aperçu au dézoom (§ 6.5), il n'en est pas un |

**Ce qui n'en porte PAS**, et il faut le dire pour que l'absence soit lisible :
`Maths`, `Mélanger couleur`, `Séparer`/`Combiner`, `Mappage`, `Coordonnées`, les
relais, les groupes. **Raison : leur sortie n'a pas d'aspect**, l'aperçu d'un
`Maths` serait un carré uni, c'est-à-dire un mensonge coûteux.

> 📌 **La règle qui décide, et elle évite d'avoir à trancher nœud par nœud** :
> **un nœud porte un aperçu quand sa sortie a un ASPECT qu'on ne peut pas deviner
> depuis ses entrées.** Une texture, une surface, un procédural : oui. Une
> addition : non.

⚠️ **Et le coût est réel : il est déjà tranché au § 6.3, ne pas le rouvrir** :
l'aperçu se recalcule **à la fin d'un geste**, jamais pendant qu'on tire un
curseur, et il **dit qu'il est périmé** tant qu'il ne l'a pas fait. **Un aperçu
périmé qui ne le dit pas est pire que pas d'aperçu du tout**, parce qu'on lui
fait confiance.

### 6.2 Le nœud de TEXTURE : **PROPOSÉ**

```
┌────────────────────────────────────────┐
│ ▼ Texture image                     ?  │
│    Texture                             │
├════════════════════════════════════════┤  filet PÉTROLE (jamais orange)
│  ┌──────────────────────────────────┐  │
│  │                                  │  │  ← aperçu, 96 px de haut,
│  │        (l'image, recadrée)       │  │    damier sous l'alpha
│  │                                  │  │
│  └──────────────────────────────────┘  │
│  murs/beton_albedo.png             ⋯   │  ← chemin, ÉLIDÉ PAR LA GAUCHE
│  2048 × 2048 · RVBA8 · sRVB            │  ← carte d'identité, une ligne
│ ▌ XY  Coordonnées        branchée      │
│ ▌ 1.0 Gamma               [ 2.200 ]    │
│                    Couleur   RVB ▐     │
│                    Alpha     1.0 ▐     │
└────────────────────────────────────────┘
```

| élément | spécification | raison |
|---|---|---|
| **aperçu** | 96 px de haut, largeur du corps − 16, **image recadrée au centre** (jamais déformée), **damier 8 px sous l'alpha** | VU pour le principe ; le damier parce que sans lui un PNG noir opaque et un PNG transparent sont le même rectangle noir |
| **chemin** | 10 px, `#8A8A8A`, **élidé par la GAUCHE** (`⋯beton_albedo.png`) | l'information utile d'un chemin est **à la fin**. Élider par la droite cache le nom du fichier : c'est l'erreur la plus courante |
| **carte d'identité** | une seule ligne, 9,5 px, `#6A6A6A` : `taille · format · espace colorimétrique` | **trois faits sur une ligne**, parce qu'ils se lisent ensemble ou pas du tout |
| **espace colorimétrique** | `sRVB` ou `linéaire`, **en toutes lettres** | ⚠️ c'est le seul champ qui **change silencieusement le rendu**. Une normal map en sRVB donne un éclairage faux sans aucune erreur. Il doit être lisible **sans clic** |
| **filet** | **pétrole, toujours** | § 6.4 |

⚠️ **PROPOSÉ : quand l'espace colorimétrique est incohérent avec l'usage** (une
texture sRVB branchée sur une entrée `Normale`), **la ligne d'identité passe en
`#E4443C` et le nœud prend l'état « avertissement » (§ 11.2)** : pas l'état
erreur : le graphe reste valide, il est seulement probablement faux. C'est le
seul cas du document où le dessin porte un jugement métier ; il le mérite,
parce que c'est le bug le plus cher et le plus silencieux d'un graphe de
matériau.

### 6.3 Le nœud de MATÉRIAU : **PROPOSÉ**

Même bloc d'aperçu, **mais une sphère rendue avec le matériau, sur damier** : VU
sur `images (4)`.

Différences avec la texture :

- **l'aperçu est un rendu, donc il a un coût.** PROPOSÉ : il se recalcule **à la
  fin d'un geste**, jamais pendant qu'on tire un curseur, et il affiche un
  **voile de 30 % + un point qui pulse au coin haut-droit** tant qu'il n'est pas
  à jour. Sans cet état, un aperçu périmé ment.
- **pas de chemin, pas de taille** : un matériau n'est pas un fichier au sens où
  la texture l'est. **PROPOSÉ : à la place, `4 textures · 12 nœuds`**, ce qu'il
  coûte, qui est l'information qu'on cherche vraiment sur un matériau.
- ⚠️ **la sortie `Surface` porte le type `shader`** (`SH`, terre cuite), **et
  rien d'autre ne s'y branche** `CATALOGUE_NOEUDS.md` § 5quater.6 demandait
  « une forme de prise qui n'appartienne qu'à elle ». **PROPOSÉ : ce n'est PAS
  une forme propre, c'est la forme normale avec la couleur apparence et le
  glyphe `SH`.** Raison : une septième forme de prise pour un seul type est un
  vocabulaire cher pour un cas que le refus de branchement gère déjà (la prise
  s'éteint pendant le tirage, § 11.4). Si Rodolf veut la forme propre, c'est
  facile à ajouter : mais je ne la propose pas.

### 6.4 🔴 La règle absolue : **DÉCIDÉ**

**Un graphe de matériau n'a JAMAIS de fil d'exécution. Jamais.**

Conséquences pour le dessin, toutes obligatoires :

1. **tout nœud de matériau porte le filet pétrole** : un filet orange dans un
   graphe de matériau est un bug, pas un cas ;
2. **aucune prise à pointe** n'apparaît dans un éditeur de matériau ;
3. la bibliothèque de nœuds **ne propose pas** les familles à exécution quand le
   graphe est un matériau : elles ne sont pas grisées, **elles sont absentes** ;
4. l'entrée d'exécution étant sur l'en-tête, **l'en-tête d'un nœud de matériau
   n'a jamais de prise à gauche** : son bord gauche d'en-tête est net. C'est
   gratuit, et ça se voit à 25 % de zoom.

### 6.5 L'aperçu au dézoom : **PROPOSÉ**

Rodolf pose la question explicitement. Réponse par palier (§ 12.2) :

| palier | ce que devient l'aperçu | raison |
|---|---|---|
| **100 %** | vignette complète, 96 px | |
| **55 %** | **vignette conservée, réduite à 48 px**, tout le reste du corps s'efface | ⚠️ **c'est le seul élément du nœud qui GAGNE en importance relative quand on dézoome** : à 55 % on ne lit plus « Texture image », mais on reconnaît une image de brique en un coup d'œil. L'aperçu **est** l'étiquette, une fois le texte perdu |
| **25 %** | **la vignette devient la couleur moyenne de l'image**, en aplat sur tout le nœud | une image de 48 px réduite à 12 px est du bruit. Sa moyenne, non : une planche de bois reste brune, un ciel reste bleu, et **la lecture d'un graphe de matériau dézoômé se fait exactement là-dessus** |

C'est la seule exception à la règle « à 25 %, le nœud est un rectangle de la
couleur de sa catégorie » : et elle se justifie : pour une texture, **la couleur
moyenne est plus informative que la catégorie**, qu'on connaît déjà par la forme.

---

## 7. Toutes les formes de nœud

Les huit du catalogue (§ 5quater), plus les six que Rodolf demande. **La forme
suit la connectivité, jamais le nom** : c'est pour ça qu'il y en a quatorze et
pas cinquante-quatre.

| # | forme | côté gauche | côté droit | filet | exemple |
|---|---|---|---|---|---|
| 1 | **source** | **vide** | 1..n valeurs | pétrole | `RGB`, `Valeur`, `Coordonnées de texture` |
| 2 | **transformateur** | n valeurs | 1 valeur | pétrole | `Maths`, `Mélanger`, `Borner` |
| 3 | **puits** | n valeurs | **vide** | pétrole | `Sortie de matériau` |
| 4 | **séparateur** | 1..2 valeurs | n valeurs | pétrole | `Séparer XYZ`, `Texture image` |
| 5 | **charge variable** | n valeurs | 1 valeur | pétrole | `ColorRamp`, `Courbe` |
| 6 | **surface** | ~20 valeurs, en sections | 1 shader | pétrole | `Principled` |
| 7 | **exécution** | exéc. + valeurs | exéc. + valeurs | **orange** | `Si / Sinon`, `Écrire` |
| 8 | **événement** | **aucune entrée d'exéc.** | 1 exéc. + valeurs | **orange** | `Au démarrage`, `À chaque image` |
| 9 | **producteur de tableau** | n éléments | 1 tableau | pétrole | `Construire tableau` (§ 5.4) |
| 10 | **itérateur** | exéc. + tableau | **2 exéc.** + valeurs | **orange** | `Pour chaque` (§ 5.5) |
| 11 | **aperçu** | 1 valeur | 0..1 valeur | pétrole | `Texture image`, `Matériau` (§ 6) |
| 12 | **groupe** | ses entrées exposées | ses sorties exposées | selon son contenu | § 7.6 |
| 13 | **custom** | selon la déclaration | selon la déclaration | selon | § 8 |
| 14 | **inerte** | - | - | - | commentaire, cadre, relais (§ 9) |

### 7.1 La source : le côté gauche vide

**Ce qui la fait reconnaître de loin, c'est le vide à gauche**, pas son contenu.
⚠️ **PROPOSÉ : ne jamais dessiner de marge gauche « au cas où ».** Le corps
commence au ras du texte. Un nœud source doit avoir **un bord gauche parfaitement
net** : c'est un signal gratuit qu'on perdrait par simple symétrie de mise en page.

### 7.2 Le transformateur : la liste d'opération

**VU** (`174227` : `Multiply / Math` en en-tête + sous-titre). Deux emplacements
possibles pour l'opération :

- **dans le sous-titre de l'en-tête** : le titre devient `Multiplier`, le
  sous-titre `Maths` ;
- **en première rangée**, dans une liste déroulante pleine largeur.

**PROPOSÉ : le sous-titre**, et voici pourquoi c'est le meilleur des deux.
⚠️ `CATALOGUE_NOEUDS.md` § 5quater.2 note que **changer l'opération change le
nombre d'entrées** (une addition en prend 2, un `borner` en prend 3). Si
l'opération est en première rangée, **le nœud change de hauteur sous le curseur
au moment même où on clique** : la rangée qu'on visait s'est déplacée. Dans
l'en-tête, la liste ne bouge jamais.

### 7.3 Le puits : plus imposant, et unique

**PROPOSÉ** : `Sortie de matériau` prend l'en-tête **orange Rihen `#F79A28`**
(le seul de tout l'éditeur) et **un corps 20 % plus large** que les autres.
Raison : il est unique par graphe et il en est la fin ; le rendre trouvable au
premier coup d'œil dans `images (2)` trente nœuds : vaut cette exception.

⚠️ **PROPOSÉ : un second nœud de sortie dans le même graphe est une ERREUR**
(§ 11.1), pas un avertissement. Deux fins possibles, c'est un graphe qui ne
compile pas.

### 7.4 Le séparateur : deux sorties qu'on ne doit pas confondre

`CATALOGUE_NOEUDS.md` § 5quater.4 pose le problème : `Texture image` sort
**couleur ET alpha**, et on branche l'alpha en croyant brancher la couleur.

**PROPOSÉ** : les deux sorties sont **de familles de couleur différentes**
`Couleur` en apparence `#D9B6A3` (glyphe `RVB`), `Alpha` en nombre `#17B2EB`
(glyphe `1.0`). **Le problème se résout tout seul par le typage**, sans règle
spéciale : elles ne se ressemblent déjà pas. C'est le meilleur genre de solution
celle qui n'ajoute rien.

### 7.5 Le nœud à charge variable : l'éditeur EST le nœud

`ColorRamp`, `Courbe`. **PROPOSÉ**, et le corpus n'en montre aucun.

> ⚠️ **Corrigé le 23/08 sur deux points, et les deux viennent du réel** : Rodolf
> a regardé la planche 03 (*« il manque le panneau de couleur qui permet de voir
> les différents arrêts et d'en ajouter directement là »*), et la lecture de
> `NkMatGraphCheck` (§ 17, C1) a montré que **la version précédente de ce
> paragraphe décrivait un nœud que le modèle ne permet pas.**

#### ❌ Ce qui était écrit et qui est FAUX

> ~~*« chaque arrêt est une prise (déjà dans `planche_01`) : sa position **et**
> sa couleur sont pilotables »*~~

**Mesuré (§ 17, C1)** : `kColorRamp` a **exactement deux prises** `fac` en
entrée, `color` en sortie. Les arrêts vivent dans **une propriété de nœud**,
`NK_MPROP_STOPS`, une charge utile de **4 N réels** (position, r, v, b). Même
dessin pour `Float Curve` : deux prises, et les points dans `NK_MPROP_POINTS`.

> **Un arrêt n'est PAS branchable, et il ne le sera pas sans changer le modèle.**

#### 🔴 Et c'est exactement ce qui rend le panneau OBLIGATOIRE

Les deux corrections se rencontrent, et il faut le dire **parce qu'elles se
renforcent** :

- si les arrêts étaient des prises, on pourrait les éditer **par les fils**, et un
  panneau ne serait qu'un confort ;
- **puisqu'ils sont une propriété, le panneau est le SEUL moyen de les voir et de
  les modifier.**

> ✅ **« L'éditeur EST le nœud » cesse d'être une formule : c'est une nécessité
> structurelle.** Sans le panneau, `ColorRamp` est un nœud dont on ne peut rien
> régler.

#### ✅ Le dessin : DÉCIDÉ le 23/08

| élément | spécification |
|---|---|
| **la barre de dégradé** | pleine largeur du corps moins 16 px, **hauteur 20 px**, rendu continu de la rampe |
| **les poignées d'arrêt** | posées **sur** la barre, à leur position : un triangle de 7 px pointant vers le bas, **rempli de la couleur de l'arrêt**, filet blanc 1 px pour rester visible sur un dégradé clair comme sur un sombre |
| 🔴 **le panneau des arrêts** | **sous la barre**, une **rangée par arrêt** : la **position** (champ numérique, 3 décimales) et la **couleur** (nuancier, § 2.4 contrôle 4, avec damier si alpha). L'arrêt **sélectionné** porte le liseré orange `#F79A28` |
| **la rangée d'ajout** | `+ ajouter un arrêt`, bandeau `#2B2B2B` pleine largeur (§ 2.4 contrôle 8) : **et un `−` par rangée** pour retirer |
| **le compteur** | ligne d'état en pied : **`3 / 32 arrêts`** |

⚠️ **Le compteur affiche le PLAFOND, et ce n'est pas décoratif** (§ 17, C2) :
`NK_RAMP_ARRETS_MAX = 32`, et le modèle refuse au 33ᵉ **en disant le compte**
(*« 33 demandées, plafond 32 »*). **Un nœud qui ne montre pas sa limite laisse
l'auteur la découvrir par un refus.** Même règle pour `Courbe`
(`NK_CURVE_POINTS_MAX = 32`).

⚠️ **Deux prises seulement sur le bord, et il faut résister à la tentation
inverse** : la rangée d'un arrêt **n'a PAS de prise**, ni à gauche ni à droite.
C'est le même dessin que la **rangée sans point de connexion** du § 2.4 (§ 17,
N1) : *« une prise sans point dit : ce paramètre est une constante, ce qui est la
vérité »*.

#### Le dézoom, inchangé

- **à 55 %, les poignées et le panneau disparaissent, la barre reste** : elle
  devient un aperçu. Même logique que § 6.5 : **l'éditeur graphique dégrade en
  aperçu, il ne disparaît pas.** C'est ce qui distingue un nœud à charge variable
  d'un nœud ordinaire quand le texte est perdu ;
- **à 25 %, la barre devient la couleur moyenne du dégradé.**

### 7.6 Le nœud de GROUPE : ✅ **DÉCIDÉ le 22/08, et intégralement porté par le modèle**

> Rodolf, 22/08 : *« un groupe est un groupement de nœuds que l'utilisateur peut
> **empaqueter pour réutiliser à volonté comme des fonctions**. »*

⚠️ **Correction d'une erreur de ce document : le cadre et le groupe n'ont rien en
commun**, et les § 7.6 et 9.2 les traitaient en voisins. Ils ne le sont pas.

| | **cadre** (§ 9.2) | **groupe** (ici) |
|---|---|---|
| effet sur le graphe | **aucun** : il décore | **il abstrait** : N nœuds deviennent 1 |
| interface | pas d'entrées ni de sorties | **des entrées et des sorties** |
| réutilisation | un cadre entoure **un** endroit | **autant d'instances qu'on veut** |
| replié | il **cache** | il **EST un nœud** |
| identité | un titre | **un type de nœud à part entière** |

**Ce qui en découle, et qui ne relève pas du dessin :**

1. **définition + instances** : modifier la définition modifie toutes les
   instances. Il faut donc une commande **« rendre unique »** (dupliquer la
   définition pour une seule instance), sinon on n'a aucune sortie de secours ;
2. **les prises du groupe se voient DE L'INTÉRIEUR**, portées par deux nœuds
   ordinaires `Entrées du groupe` / `Sorties du groupe`. Un groupe est un graphe
   comme un autre : rien de nouveau à inventer ;
3. **la sérialisation écrit la définition une fois**, chaque instance ne portant
   qu'une **référence** ;
4. **un groupe est un type de nœud créé par l'utilisateur à l'exécution.**

#### ✅ Point 4 : MESURÉ, et la réponse est oui

C'était le point qui pouvait tout bloquer, et j'ai refusé de le supposer. Bancs
exécutés le 22/08 contre `NkNodeGraph` / `NkGraphDocument` (g++ 16.1, les 62
unités de NKCore/NKMemory/NKContainers liées ; **0 échec sur 24 vérifications**) :

| ce qui a été mesuré | résultat |
|---|---|
| type de **prise** enregistré après coup, sur un graphe déjà peuplé | ✅ identifiant neuf, prise portable, **distinct** des existants |
| conversion déclarée à l'exécution | ✅ prise en compte immédiatement |
| survie du type à l'aller-retour | ✅ **et il garde le MÊME identifiant** |
| type de **nœud** | ✅ `NkNode::type` est une chaîne libre : **il n'y a rien à enregistrer**, tout type de nœud est déjà « créé à l'exécution » |
| **le groupe lui-même** | ✅ **il existe déjà en entier** : `NK_NODE_INSTANCE`, `NK_NODE_GROUP_IN/OUT`, le champ `subgraph`, et `BuildPlan` |
| définition écrite une seule fois | ✅ mesuré : `graphe MonGroupe` **1 fois**, `sousgraphe` **2 fois** pour deux instances |
| plan aplati | ✅ instances et frontières **ont disparu** ; le corps du groupe apparaît **deux fois**, chemins `racine/Instance 1` et `racine/Instance 2` |
| définition modifiée **après** instanciation | ✅ `InterfaceMismatch`, **avec le détail** : `racine/Instance 1 : socket absent sur l'instance : V2` |
| groupe qui s'instancie lui-même | ✅ `RecursiveSubgraph` refusé, pas explosé |
| instance nommant un groupe absent | ✅ `UnknownSubgraph` |

**Conclusion : aucun point d'architecture à remonter sur le groupe.** Les points
1, 2 et 3 ne sont pas à construire : **ils sont déjà là**, et le point 2 est
*exactement* le mécanisme que le modèle a choisi. Le travail restant est **de
dessin et d'édition**, pas de modèle.

⚠️ **Un défaut trouvé au passage, et il est réel** : sur `UnknownSubgraph`,
`NkEvalPlan::errorDetail` revient **vide**, alors que l'en-tête promet qu'il est
« rempli en cas d'échec ». `InterfaceMismatch` le remplit bien. L'utilisateur
apprend donc qu'un groupe est introuvable **sans apprendre lequel** : dans un
document qui peut en compter des dizaines, c'est le cas où le détail sert le
plus. À corriger côté modèle.

#### ✅ Comment l'interface se forme : **DÉCIDÉ le 22/08, et elle est CALCULÉE**

> Rodolf : *« lorsqu'on regroupe ces nœuds en groupe, le groupe résultat a des
> entrées et des sorties qui peuvent directement se voir dans le groupe, et le
> groupe devient donc un nœud à lui seul. »*

**L'utilisateur ne déclare rien.** Il sélectionne des nœuds, il demande le
regroupement, et **ce sont les fils qui traversent la frontière de la sélection
qui deviennent les prises** :

| fil | ce qu'il devient |
|---|---|
| **dehors → dedans** | une **entrée** du groupe |
| **dedans → dehors** | une **sortie** du groupe |
| **dedans → dedans** | rien : il reste interne, entièrement |
| **dehors → dehors** | rien : il ne concerne pas le groupe |

⚠️ **Appliquée naïvement, cette règle est fausse dans quatre cas**, et chacun
produit un groupe qui *paraît* correct :

| # | le piège | la règle qui le corrige |
|---|---|---|
| 1 | une **même prise source extérieure** alimente cinq nœuds internes | ❌ cinq entrées identiques. ✅ **On déduplique par la SOURCE** : une prise de sortie extérieure donnée ne crée **qu'une** entrée, et les cinq fils internes s'y rebranchent |
| 2 | une **sortie interne** alimente trois nœuds extérieurs | ❌ trois sorties. ✅ Symétrique : **on déduplique par la prise interne**, une sortie, trois fils au-dehors |
| 3 | l'**ordre** des prises | ❌ grouper deux fois la même sélection donnerait deux nœuds de formes différentes. ✅ **L'ordre est écrit, pas émergent** : tri par **Y croissant du nœud interne**, puis X, puis **index de prise**, puis **identifiant du nœud**. ⚠️ **QUATRE clés, ce document en annonçait trois, et c'était faux** : deux nœuds peuvent partager une position au pixel près, et `(y, x, index)` serait alors à égalité. L'implantation a corrigé |
| 4 | les **noms** | ❌ deux prises internes nommées `Couleur` donnent deux prises publiques homonymes. ✅ Le nom public est celui de la prise interne ; **en cas d'homonymie, on suffixe par le libellé du nœud** (`Couleur (Mélange)`), et si ça collisionne encore, par un numéro. La désambiguïsation suit l'ordre du point 3, donc **elle est stable** |

⚠️ **Un cas de REFUS, et il faut le nommer plutôt que grouper de travers** : si
**deux fils d'exécution distincts** entrent dans la sélection en **deux points
internes différents**, le groupe aurait besoin de deux entrées d'exécution : or
une entrée d'exécution est **unique par construction** (§ 3.4, arité inversée).
**La sélection n'est pas groupable.** L'éditeur doit le dire ainsi : *« ces nœuds
ne peuvent pas être groupés : deux fils d'exécution y entrent en deux endroits
(`Si` et `Boucle`). Groupez-les avec leur point d'entrée commun. »* : **avec les
deux noms**, sinon l'utilisateur cherche.

#### ✅ Le critère d'acceptation : **nécessaire, mais PAS suffisant**

> **Grouper puis dégrouper doit rendre le graphe identique** : après
> sérialisation, aux identifiants près.

⚠️ **Ce critère seul ne prouve pas la déduplication, et il faut le dire.** Un
groupe qui créerait **cinq entrées identiques** pour une constante partagée par
cinq nœuds les redistribuerait correctement au dégroupement : **les liens se
recollent en repassant par le milieu**, et le graphe revient identique. L'erreur
survit à l'aller-retour parce qu'elle est **symétrique**.

✅ **Il faut donc regarder l'INTERFACE elle-même**, et pas seulement le graphe
qui en ressort.

#### ✅ IMPLÉMENTÉ `NkGraphGroup.h/.inl`, et le vérificateur est à 106/106

⚠️ **Ce paragraphe décrit du code qui EXISTE**, livré par l'agent du graphe de
matériaux le 22/08 (13 mutations sur 13 détectées). Il n'est pas à réécrire, et
la spécification n'a pas à en proposer une seconde version : **elle doit dire la
même chose que lui.** `NkGrouper` / `NkDegrouper`, avec `NkGroupError` qui rend
une **raison**, comme `NkLinkError` et `NkPlanError`.

**Les cinq contrôles réellement exécutés :**

| contrôle | ce qu'il attrape |
|---|---|
| `regroupement/aller-retour-identique` | la perte de contenu : par une **forme canonique** qui range les nœuds par leur **contenu**, jamais par leur rang, et décrit les liens par les **descripteurs** de leurs extrémités, jamais par des numéros |
| `regroupement/interface-deduite-et-dedupliquee` | **le complément indispensable** : une prise source qui traverse deux fois doit donner **une** entrée, pas deux. Une implantation qui compterait les **liens** au lieu des **prises sources** tombe ici, et **nulle part ailleurs** |
| `regroupement/ordre-des-prises-deterministe` | le piquet 3 : le même graphe construit par **deux histoires d'édition différentes** doit donner la même interface |
| `regroupement/refus-nommes` | qu'un refus **dise** lequel |
| `regroupement/conversions-traversent-la-frontière` | voir l'avertissement ci-dessous |

📌 **Deux finesses de l'implantation qui méritent d'être connues ici**, parce
qu'elles disent pourquoi un contrôle honnête est plus dur à écrire qu'il n'y
paraît :

1. **la comparaison n'est PAS textuelle**, alors que c'était la lettre du critère.
   Après un aller-retour les nœuds sont **recréés**, donc renumérotés **et
   réordonnés** ; renuméroter le texte par ordre d'apparition comparerait des
   nœuds qui n'ont rien à voir. Le contrôle rendrait « différent » sur un
   aller-retour parfait : puis serait relâché jusqu'à ne plus rien dire ;
2. **sa limite est écrite dans le code plutôt que tue** : si deux nœuds ont le
   même descripteur, la forme canonique ne peut plus les distinguer. Le contrôle
   le **détecte et l'annonce** (`ambigu`) au lieu de rendre un vert trompeur.
   ✅ **Un cas qui ne peut pas discriminer doit le dire, pas se taire.**

#### ⚠️ Le piège que cette spécification n'avait PAS vu : **chaque graphe a son propre registre de types**

Trouvé par l'implantation, et il aurait tout cassé en silence :

> Un sous-graphe créé vide **refuserait à l'intérieur** un lien `réel → couleur`
> que le parent acceptait : et **le regroupement perdrait un fil sans que rien ne
> le dise**, puisque `Connect` rend une erreur que personne ne lit.

Le registre **et** les conversions dirigées sont donc **recopiés du parent vers
l'enfant** avant tout le reste, et les types sont traduits **par leur nom**, les
identifiants n'étant pas garantis égaux d'un registre à l'autre.

📌 **C'est la même racine que le « registre plat » du § 5** : un `NkTypeId` est un
entier **local à un graphe**, pas une identité globale. On ne le voit pas tant
qu'il n'y a qu'un graphe.

#### 🔴 Ce qui reste à couvrir côté EXÉCUTION

`NkGroupError` couvre sélection vide, nœud inconnu, graphe inconnu, nom déjà
pris, « pas une instance », sous-graphe inconnu. ⚠️ **Il ne couvre pas le refus
décrit plus haut** : deux fils d'exécution entrant dans la sélection en **deux
points internes différents**. C'est normal : un graphe de matériaux n'a **aucun**
fil d'exécution (§ 6.4), donc l'implantation actuelle ne pouvait pas le
rencontrer. **À ajouter quand le blueprint arrivera, pas avant.**

⚠️ **Divergence mineure, signalée sans être imposée** : ce document proposait de
désambiguïser deux prises homonymes **par le libellé du nœud** (`Couleur
(Mélange)`) ; l'implantation suffixe **par un numéro** (`couleur_2`). Le numéro
est stable et suffit au modèle : **le nom lisible relève de l'affichage, pas de
la clé**, et les deux peuvent coexister : clé numérotée, étiquette parlante.

#### Effets de bord sur le dessin

- ✅ **`E6 · fil d'Ariane` cesse d'être optionnel.** Entrer dans un groupe pour
  l'éditer est le **seul** chemin ; sans fil d'Ariane on ne sait plus où l'on est
  ni comment sortir. Il passe de ⚠️ à **obligatoire**.
- ✅ La question « où aboutissent les fils entrants quand c'est replié ? » (§ 9.2)
  **ne concerne que le cadre**. Pour un groupe, les fils aboutissent à **ses
  prises**, qui existent et sont nommées.
- ⚠️ Le repli d'un groupe **n'est pas** le repli d'un nœud (§ 2.4) : replier un
  nœud cache ses rangées ; un groupe replié **ne cache rien** : c'est son état
  normal.
- ⚠️ **Les deux nœuds d'interface se dessinent comme des nœuds ordinaires**, et
  c'est voulu : ils **sont** des nœuds ordinaires. Un seul écart, ils n'ont
  qu'un côté (le `Entrées` n'a aucune entrée, le `Sorties` aucune sortie), donc
  ils tombent exactement dans les formes déjà spécifiées **source** (§ 7.1) et
  **puits** (§ 7.3). Rien de neuf à dessiner.

**PROPOSÉ pour le dessin :**

- l'en-tête porte **un pictogramme de pile** (deux rectangles décalés) à gauche
  du titre : c'est le seul élément qui dit « il y a quelque chose dedans » ;
- **double-clic pour entrer**, et le fil d'Ariane apparaît en haut du canevas
  (`Matériau mur ▸ Bruit de surface`) : VU comme mécanisme dans `images (5)` ;
- **les entrées et sorties du groupe sont celles qu'on a exposées**, et elles
  portent leur **nom public** ;
- le filet est **orange si le groupe contient au moins un nœud qui exécute**,
  pétrole sinon. Raison : sinon le repli **cache la ligne de vie**, ce qui est
  exactement ce qu'un repli ne doit jamais faire.

✅ **DÉCIDÉ le 23/08 : SUR PLACE, jamais en onglet.** *Deux mécanismes de
navigation pour une seule notion, c'est un de trop.* Le fil d'Ariane étant devenu
obligatoire (E6), l'onglet ferait double emploi avec lui : et deux chemins pour
entrer dans un groupe, c'est deux chemins pour en sortir, donc deux façons de se
perdre.

🔴 **NON TRANCHÉ :**
- **le groupe montre-t-il un aperçu de son contenu** (une miniature du
  sous-graphe) ? Séduisant, et je n'ai **aucune référence** ni aucune mesure pour
  dire si c'est lisible à 200 × 120 px.

### 7.7 Le nœud d'exécution et l'événement

**VU** (`174227`, `174000`, `174057`) et **DÉCIDÉ** pour les positions (§ 3.4).

Ce qui distingue l'**événement** du nœud d'exécution ordinaire, et qui doit se
voir sans lire : **il n'a aucune entrée d'exécution**, donc **le bord gauche de
son en-tête est net**. C'est le symétrique exact du nœud source (§ 7.1), sur
l'autre rangée. **Un événement, c'est un nœud source de temps.**

**PROPOSÉ** : et parce que c'est *un début*, l'événement porte en plus **le coin
haut-gauche de son en-tête arrondi à 12 px au lieu de 5** : une seule courbe, qui
dit « ça commence ici ». C'est le seul écart de géométrie que je propose dans tout
le document, et il ne coûte rien.

⚠️ `Si / Sinon` a **deux sorties d'exécution**. `CATALOGUE_NOEUDS.md` § 5quater.7
exige qu'elles se distinguent **par l'étiquette ET la position, jamais par la
seule couleur** : elles sont toutes les deux orange. **Elles descendent donc dans
le corps** (§ 3.4), `Vrai` puis `Faux`, dans cet ordre, toujours.

---

## 8. Les nœuds CUSTOM : et surtout : quand l'éditeur ne sait rien

C'est la demande de Rodolf la plus tournée vers l'avenir, et le corpus la couvre
mieux qu'on ne pourrait l'espérer : **`node-based-…webp` contient un `Example
node`** — trois entrées `input1..3`, deux sorties `output1..2`, aucun contenu,
aucune valeur, aucun type. **C'est exactement le squelette nu d'un nœud dont
l'éditeur ne sait rien.**

### 8.1 Les trois niveaux de connaissance : **PROPOSÉ**

L'éditeur ne connaît pas « les nœuds custom » en bloc. Il en connaît **trois
degrés**, et le dessin doit les distinguer, parce qu'ils n'engagent pas la même
confiance.

| niveau | ce que l'éditeur sait | ce qu'il dessine |
|---|---|---|
| **A : déclaré** | nom, catégorie, prises typées, valeurs par défaut, aide | **un nœud normal.** Rien ne le distingue d'un nœud livré, et c'est le but |
| **B : déclaré partiellement** | les prises et leurs noms, **pas les types** | prises en **`quelconque` gris `#9AA3AD`**, glyphe `?`, aucun champ de saisie |
| **C : inconnu** | rien qu'un nom de type lu dans le fichier | § 8.3 |

**Raison de séparer B et C** : B est un nœud qui **marchera**, il lui manque du
confort. C est un nœud **qui ne peut pas s'exécuter**. Les confondre, c'est soit
alarmer sur B, soit rassurer sur C.

### 8.2 Ce qu'une déclaration doit fournir : **PROPOSÉ**

Pour atteindre le niveau A, l'auteur d'un nœud déclare, dans cet ordre
d'importance :

1. **le nom affiché et la catégorie** → titre, sous-titre, couleur d'en-tête ;
2. **s'il exécute** → couleur du filet. ⚠️ **Non déductible** : un nœud sans
   prise d'exécution *déclarée* pourrait quand même avoir des effets de bord.
   **C'est une déclaration, pas une inférence** ;
3. **ses prises** : nom, type, sens, **et pour une entrée, sa valeur par défaut**
   sans elle, la rangée non branchée n'a rien à afficher ;
4. **son texte d'aide** → le `?` de l'en-tête. Sans lui, **PROPOSÉ : le `?` n'est
   pas dessiné du tout**, plutôt qu'un `?` qui ouvre le vide ;
5. **facultatif** : pictogramme, largeur préférée, sections de repli.

⚠️ **Ce que l'auteur ne choisit JAMAIS** : la couleur des prises (elle vient du
type), la géométrie, les rayons, l'aspect des états. **Un nœud custom qui pourrait
choisir ses couleurs détruirait le code couleur pour tout le monde** : un seul
auteur suffit. C'est le point à écrire dans l'API avant qu'elle n'existe, pas
après.

### 8.3 🔴 Le nœud INCONNU : ce que l'éditeur affiche quand il ne sait rien

Le cas arrive **tout le temps** : on ouvre un `.nkgraph` produit avec un module
absent, une version antérieure, un greffon désinstallé.

**PROPOSÉ** :

```
┌────────────────────────────────────┐
│ ▼ studio.fx.Tourbillon             │  ← en-tête GRIS RAYÉ à 45°
├════════════════════════════════════┤  ← filet gris, ni orange ni pétrole
│ ▌ ?  entree_0        (contour tireté)│
│ ▌ ?  entree_1                       │
│                       sortie_0  ? ▐ │
│  type inconnu — les liens sont      │
│  conservés                          │
└────────────────────────────────────┘
```

| choix | raison |
|---|---|
| **en-tête gris rayé à 45°** | il ne peut pas emprunter la couleur d'une catégorie qu'on ne connaît pas, et un gris uni le ferait passer pour un nœud de calcul |
| **filet gris** : ni orange ni pétrole | ⚠️ **on ne sait pas s'il exécute.** Lui donner du pétrole serait une affirmation fausse. **Le filet doit avoir un troisième état « je ne sais pas »** : c'est une conséquence de ce nœud, et personne ne l'avait vue |
| **prises en contour tireté** | ni creux (« non branché ») ni plein (« branché ») : **elles peuvent être branchées et on ne sait pas si le type est bon** |
| **les noms de prise viennent du FICHIER** | c'est tout ce qu'on a, et c'est déjà beaucoup |
| **les liens sont conservés et redessinés** | 🔴 **la règle la plus importante de ce paragraphe.** Un éditeur qui laisse tomber les liens d'un nœud inconnu **détruit le travail à la simple ouverture du fichier**, et le désastre est silencieux : on sauvegarde, et c'est perdu. Le dessin doit rendre évident que **rien n'a été jeté** |
| **ligne d'état explicite** | l'utilisateur doit savoir que c'est récupérable, pas cassé |

⚠️ **Un nœud inconnu n'est PAS un nœud en erreur.** Le rouge dit « ce graphe est
faux » ; ici le graphe est probablement juste, c'est **l'éditeur** qui est
incomplet. Utiliser le rouge d'erreur pousserait l'utilisateur à supprimer le
nœud : exactement le geste qui perd le travail.

### 8.4 Le nœud INDISPONIBLE : le rang interdit, ✅ **DÉCIDÉ le 23/08**

`CATALOGUE_NOEUDS.md` § 3.3 : `Light Path`, `Raycast`, `Ambient Occlusion`,
`Curves Info`, `Particle Info` supposent un tracé de rayons ; notre moteur
rastérise. `ELEMENTS_A_DESSINER.md` D6 le laisse ⚠️.

**PROPOSÉ : et il faut le distinguer de tout le reste** :

- **dans la bibliothèque** : présent, en **50 % d'opacité**, avec sa raison en
  seconde ligne (`nécessite un tracé de rayons`). **Présent, parce qu'un nœud
  absent se cherche indéfiniment ; un nœud refusé se comprend une fois.**
- **posé sur le canevas** (cas d'un fichier importé) : **corps hachuré à 45° en
  `#3A3A44`**, en-tête à 50 %, **prises intactes et fils conservés**.
- **la raison est écrite dans le nœud**, pas dans une infobulle : `ce moteur
  rastérise`.

⚠️ **Trois états gris à ne jamais confondre**, et c'est le piège de cette
section :

| état | ce qu'il dit | signal |
|---|---|---|
| **désactivé** (§ 11.3) | *l'utilisateur* l'a éteint | corps à 45 %, **fil traversant en pointillé** |
| **inconnu** (§ 8.3) | *l'éditeur* ne le connaît pas | **rayures d'en-tête** + filet gris |
| **indisponible** (§ 8.4) | *le moteur* ne peut pas | **hachures de corps** + raison écrite |

Trois causes, trois responsables, trois remèdes. **Un seul gris pour les trois
rendrait l'éditeur inutilisable exactement au moment où l'utilisateur a besoin
d'aide.**

---

## 9. Commentaires et blocs

### 9.1 Le commentaire libre : 🔴 rien dans le corpus

⚠️ **À dire franchement : aucune des douze références ne montre un commentaire
libre posé sur le canevas.** `node-based-…webp` montre des paragraphes de texte,
mais **logés dans le corps d'un nœud**, pas flottants.

### ✅ La règle qui commande tout le reste : **Rodolf, 23/08**

> *« je veux les commentaires présents pour que l'utilisateur ne fasse pas
> d'effort pour les lire, mais s'il veut, il active la possibilité de voir les
> commentaires au survol. »*

> 🔴 **UN COMMENTAIRE QU'IL FAUT ALLER CHERCHER N'EST PAS LU.**

**C'est le principe, et il vaut au-delà du commentaire** : tout ce qui explique
se paie en attention, et une explication qui demande un geste préalable coûte
plus cher que ce qu'elle rapporte. On la saute, puis on ne l'écrit plus, puis le
canevas n'a plus de commentaires du tout. ⚠️ **Ne pas retirer cette phrase :
sans elle, quelqu'un reproposera un jour le survol par défaut, parce que c'est
plus propre : et ce sera plus propre et illisible.**

✅ **DÉCIDÉ le 23/08** : en assumant que c'est une invention, faute de corpus :

- **du texte posé sur le fond, sans corps, sans filet, sans fond** : le
  commentaire n'est pas un nœud et ne doit pas y ressembler ;
- 13 px, `#8A8A8A`, **aligné à gauche**, retour à la ligne à une largeur qu'on
  redimensionne par une poignée (§ 2.3) ;
- 🔴 **PAR DÉFAUT, LE TEXTE EST AFFICHÉ EN PERMANENCE.** Il n'y a **aucun geste
  à faire pour le lire** ;
- **au survol**, un rectangle `#1A1A1A` à 60 % apparaît derrière : ⚠️ **il ne
  révèle rien : le texte était déjà là.** Il dit seulement **où cliquer** pour
  saisir le commentaire ;
- ✅ **et une OPTION, que l'utilisateur active s'il la veut : « n'afficher les
  commentaires qu'au survol ».** Elle est **désactivée à l'installation**, et
  elle sert le cas : réel, d'un canevas dense qu'on veut nettoyer pour une
  capture ou une relecture de structure ;
- **il ne se branche à rien**, ne se replie pas, **et il passe DEVANT les fils,
  DERRIÈRE les nœuds** ;
- au dézoom **25 %, il disparaît entièrement** : c'est le seul objet qu'on
  efface complètement. Raison : illisible, il ne serait plus qu'une tache grise
  qui brouille la lecture de structure, et **c'est justement la lecture qu'on
  fait à 25 %**. ⚠️ **Ce n'est pas une contradiction avec « visible par
  défaut »** : à 25 % le texte n'est pas *caché*, il est **illisible de toute
  façon** : on retire une tache, pas une information.

⚠️ **Ce qui a rendu la correction nécessaire, et c'est une leçon de
formulation** : ce paragraphe écrivait déjà *« au survol seulement, un rectangle
apparaît »*, et la planche 07 légendait son second panneau **« COMMENTAIRE : au
survol seulement »**. La phrase parlait du **rectangle** ; la légende s'est lue
comme si elle parlait du **commentaire**. 📌 **Une légende qui abrège une règle
en change le sujet.** Les deux disent maintenant lequel des deux apparaît.

📌 **Pourquoi cet ordre d'empilement précis : devant les fils, derrière les
nœuds : et pas l'inverse :**

| | ce qui se passerait |
|---|---|
| **derrière les fils** | un fil qui passe barre le texte en diagonale : **le commentaire devient illisible** sans que rien ne soit déplaçable |
| **devant les nœuds** | il masquerait des **valeurs éditables** : du texte fixe cacherait de l'information vivante |

✅ **Il passe donc devant ce qui est décoratif pour lui, derrière ce qui est
éditable.** C'est la même règle que partout ailleurs ici : **ce qui informe
l'emporte sur ce qui commente.**

⚠️ **Et le rectangle de survol reste un signal FAIBLE volontairement** (`#1A1A1A`
à 60 %, **au survol du commentaire déjà visible**) : plus marqué, il donnerait au
commentaire l'allure d'un nœud sans en-tête : **exactement ce que la première
ligne de ce paragraphe interdit.**

### 9.1bis La source et le puits : ✅ **DÉCIDÉ le 23/08 : ne RIEN ajouter**

`ELEMENTS_A_DESSINER.md` B6 et B7. **La tentation était de leur donner une marque
distinctive. Refusée, et pour la meilleure des raisons : ils en ont déjà une.**

| | ce qui les distingue | faut-il autre chose ? |
|---|---|---|
| **source** (`RGB`, `Value`) | **le côté gauche est vide** | ❌ non |
| **puits** (`Material Output`) | **le côté droit est vide** | ❌ non |

> ✅ **DÉCIDÉ : aucune marque supplémentaire.** L'absence de prises d'un côté est
> déjà visible **à 25 %**, où il ne reste pourtant qu'un rectangle coloré : c'est
> le seul trait de forme qui survit au dézoom maximal.

⚠️ **Ce que le catalogue autorisait et que je ne prends pas** : *« il est unique :
le dessin peut se permettre de le rendre plus imposant. »* **Un puits plus grand
coûterait une exception à la grille de largeurs pour une information que le côté
droit vide donne déjà.** On ne dépense pas une exception pour un doublon.

#### 🟡 La seule question qui reste ouverte, et elle n'est pas visuelle

Le catalogue dit le puits **unique**. Un fichier importé peut en apporter
**plusieurs, dont un seul actif** : c'est le cas chez Blender. **Je ne tranche pas
si le modèle l'autorise : c'est une question de modèle, pas de dessin.**

✅ **Mais si le cas existe, le dessin est déjà contraint, et il faut l'écrire
maintenant : c'est le puits ACTIF qui porte un signal POSITIF**, jamais les
autres un signal d'effacement.

> ⚠️ **Raison, et elle est chère payée** : marquer les puits inactifs en gris
> créerait **un QUATRIÈME gris** : après *inconnu*, *indisponible* et *désactivé*,
> qu'on vient tout juste de séparer par l'endroit (§ 11.5). Le quatrième n'aurait
> plus d'endroit libre. **On marque l'exception, jamais la règle.**

### 9.2 Le cadre : **VU**, et richement

`node-based-…webp` est la seule référence à en montrer un, et elle en montre
plus que prévu :

| micro-élément | ce qui est VU |
|---|---|
| **remplissage** | vert semi-transparent, ~8 % |
| **filet extérieur** | plein, 1,5 px, de la teinte du cadre |
| **second filet intérieur** | **pointillé**, à ~8 px du bord |
| **bandeau de titre** | plein, en haut, texte sombre sur la teinte |
| **compteur** | **`7 nodes`, aligné à droite du bandeau** |
| **teinte des nœuds contenus** | ⚠️ **les nœuds à l'intérieur prennent la teinte du cadre** (filet et en-tête verdis) alors que ceux du dehors restent bleus : ❌ **VU, et REJETÉ** : voir la décision ci-dessous |

### ✅ Les valeurs du cadre : **VALIDÉES par Rodolf le 22/08**

> *« dans la planche 05 tu as défini le bon cadre comme je veux. »*

Le cadre du panneau 9 de `planche_05_matieres.svg` **est la référence**. Ces
valeurs ne sont plus des propositions :

| élément | valeur validée |
|---|---|
| remplissage | teinte à **8 %** (`opacity="0.08"`) |
| filet extérieur | teinte pleine, **1,5 px**, `rx="6"` |
| **second filet intérieur** | **pointillé `4 4`**, 1 px, opacité 0,7, **8 px de retrait**, `rx="4"` |
| bandeau de titre | teinte **pleine**, hauteur **20 px**, coins hauts arrondis `r=6` |
| texte du titre | **sombre sur la teinte** (`#10240F` sur teinte verte), 12,5 px, graisse 600 |
| compteur de nœuds | **aligné à droite** du bandeau, 11 px, même teinte sombre |
| état replié | **le bandeau seul subsiste**, préfixé `▸`, titre et compteur sur une ligne |

⚠️ **Le double filet : plein dehors, pointillé dedans, est ce qui distingue un
cadre d'un simple rectangle de fond. Ne pas le simplifier.**

### ✅ DÉCIDÉ le 22/08 par Rodolf : **option A : la teinte n'est JAMAIS répliquée**

> *« pour mon cas je préfère A sachant que la couleur du cadre ne sera jamais
> répliquée et qu'il y ait un texte pour commentaire sur le cadre au début. »*

**Règle absolue : la teinte d'appartenance ne touche jamais le nœud**, ni son
corps, ni son en-tête, ni son filet, ni une pastille. **Le cadre entoure, et son
bandeau porte le sens.**

**La raison, en une phrase : l'en-tête porte la catégorie, et la catégorie est la
seule information qui survit au dézoom.** Au palier 25 % (§ 12.2), il ne reste du
nœud qu'un rectangle de couleur : cette couleur. La teindre en vert pour dire
« ce nœud appartient à ce cadre » **détruirait l'information la plus robuste de
l'éditeur** pour en afficher une **que le cadre dit déjà en entourant les
nœuds**. On échangerait un signal qui résiste à tout contre un signal redondant à
100 % et absent à 25 %.

✅ **Ce que la décision offre en prime : le conflit à trois disparaît.** La bordure
du nœud n'avait pas assez de place pour trois prétendants : sélection, erreur,
appartenance. Il n'en reste que deux. **C'est un cas dur de moins à spécifier, et
un de moins à coder.**

⚠️ **Contrepartie, et elle est réelle : le titre devient obligatoire.** Puisque la
couleur ne dit plus rien sur les nœuds, **le bandeau est le seul porteur du sens
du cadre**. Un cadre sans titre ne veut rien dire. Deux conséquences à trancher :

| | question ouverte |
|---|---|
| **titre vide** | 🔴 **PROPOSÉ** : à la création, le cadre naît avec le titre `Cadre` déjà sélectionné pour saisie, on ne peut pas produire un cadre anonyme sans le vouloir. Un titre effacé affiche `Sans titre` en italique atténué, **jamais rien** |
| **titre à 25 %** | 🔴 **PROPOSÉ** : sous 40 %, le texte devient illisible et le bandeau **reste**, il garde sa teinte pleine et sa hauteur. À 25 %, le cadre est donc un rectangle teinté surmonté d'une barre pleine : c'est la **silhouette** qui identifie, pas le mot. La teinte redevient utile là où le texte ne l'est plus |

### ✅ DÉCIDÉ : l'appartenance est un **lien explicite sérialisé**, pas une géométrie

C'est l'inverse de ce que ce document proposait, et **c'est le dessin lui-même qui
l'a tranché** : le cadre se replie sur son bandeau, et **un cadre replié n'a plus
de géométrie à interroger**. Le compteur `12 nœuds` du bandeau replié compte une
**liste**, pas une intersection. On ne replie pas ce qu'on ne sait pas énumérer.

**La règle :**

- **au dépôt seulement**, la géométrie décide : on lâche un nœud, on cherche le
  cadre **le plus intérieur** qui contient son **origine** : le coin haut-gauche
  de l'en-tête, **ni son centre, ni son recouvrement** : et on **écrit le lien** ;
- **ensuite le lien ne bouge plus** tant qu'on ne redépose pas le nœud ;
- **déplacer un cadre emporte ses membres**, ce qui n'est possible qu'avec un lien.

**Ce que ça règle, et qui n'a donc plus besoin de règle de rendu :**

| ancien cas dur | ce qu'il devient |
|---|---|
| `DUR_H1` un nœud dans l'**intersection** de deux cadres | ✅ **résolu** : il appartient à celui que le dépôt a écrit. Le modèle sait, il ne devine pas |
| `DUR_H2` un nœud **à cheval** sur un bord | ✅ **résolu** : dedans ou dehors est une donnée, pas une mesure |
| `DUR_H3` le conflit à trois sur la bordure | ✅ **disparu** avec l'option A |

⚠️ **Conséquence pour la sérialisation : `cadre` n'est pas seulement un rectangle
à dessiner, c'est une RELATION à écrire** (§ 16). Une appartenance recalculée à
chaque chargement changerait si un cadre a bougé d'un pixel ; un lien explicite
est stable.

**PROPOSÉ pour le reste :**

- **le cadre passe DERRIÈRE tout** : nœuds et fils ;
- **il se déplace avec son contenu** : tirer le bandeau déplace le cadre **et**
  ses membres ; tirer le corps du cadre **ne déplace que le cadre** (donc on peut
  cadrer autre chose). ⚠️ **Ces deux gestes doivent avoir deux curseurs
  différents** ;
- **le compteur `12 nœuds` est repris** : gratuit, et il dit tout de suite si un
  nœud est tombé du cadre sans qu'on le voie. Il compte désormais **la liste des
  membres**, ce qui le rend juste même quand le cadre est replié.

#### 🔴 NON TRANCHÉ : où aboutissent les fils qui entraient dans un cadre replié ?

Deux candidats, et je donne ce que chacun coûte **quand douze fils entrent** :

| | ce qu'on voit | ce que ça coûte à 12 fils |
|---|---|---|
| **A · le fil aboutit au bandeau** | chaque fil se termine sur le bord gauche du bandeau, à la hauteur où était son nœud | douze fils convergent sur **20 px de hauteur** : ils se superposent, on ne distingue plus lequel va où, et la couleur de type devient un empilement. Le lien reste visible, **mais illisible** |
| **B · le fil disparaît, le bandeau compte** | le bandeau affiche `▸ Éclairage · 12 nœuds · ⇥ 12` | rien ne se superpose et le repli tient sa promesse : mais **un fil qui disparaît ment sur la connectivité** : on croit le graphe coupé là où il ne l'est pas |

**Mon avis, et il est faible** : B pour le rendu, **à condition** que le compteur
d'entrées soit cliquable et rouvre le cadre. Un fil illisible (A) coûte plus cher
qu'un fil absent mais annoncé (B). ⚠️ **Mais je n'ai aucune référence pour ça dans
le corpus, et c'est un choix d'usage, pas de dessin : à Rodolf de trancher.**

⚠️ **Cette question ne concerne QUE le cadre.** Pour un **groupe** (§ 7.6) elle ne
se pose pas : un groupe replié **est un nœud**, et les fils aboutissent à ses
prises, qui existent.

### 9.3 Le relais (reroute)

**VU** : la puce `body.tests` de la principale, avec une découverte : elle porte
**une entrée à gauche ET une sortie à droite**, plus un **bloc-icône plein
`#2E2770` sur toute la hauteur à gauche**. Ce n'est donc pas un simple point sur
un fil : **c'est une valeur nommée qui passe.**

**PROPOSÉ : deux objets, pas un**, parce que le corpus en montre deux et qu'ils
ne servent pas à la même chose :

| | dessin | rôle |
|---|---|---|
| **relais nu** | **un rectangle 17 × 17** de la couleur du type, rayon 2, **sans corps, sans texte** | ranger un fil. Il ne dit rien qu'on ne sache déjà |
| **relais nommé** (la puce) | pilule à coins 13 px, bloc-icône coloré à gauche, libellé, prise d'entrée et prise de sortie | poser une source près de son consommateur, à l'autre bout du graphe |

⚠️ **Le relais nu est un carré, pas la prise 17 × 63.** Raison : il n'est à
cheval sur aucun bord : il **est** le point. Lui donner la silhouette d'une prise
ferait chercher le nœud auquel il appartient.

---

## 10. Les fils : **VU**, **PROPOSÉ**, et ✅ **DÉCIDÉ le 23/08** pour C5 et C6

| famille | trait | source |
|---|---|---|
| **valeur** | courbe de Bézier, **2 px**, couleur du type | VU (principale) |
| **exécution** | même courbe, **3,5 px**, **toujours orange**, jamais colorée par un type | DÉCIDÉ |
| **tableau** | **double**, 2 × 1,4 px, écart 2,5 px | PROPOSÉ (§ 5.3) |
| **dictionnaire** | double, trait inférieur **pointillé** | PROPOSÉ (§ 5.3) |
| **en cours de tirage** | **pointillé gris**, suit le curseur | VU comme convention, pas dans le corpus |

**VU sur la principale, et à reprendre tel quel :**

- **la couleur du fil est celle de la prise dont il part** : vérifié sur trois
  paires (violet → violet, ambre → ambre, blanc → blanc). **Le fil n'a pas de
  couleur propre.** ⚠️ Corollaire : quand les deux bouts sont de familles
  différentes (une conversion déclarée, § 11.5), **PROPOSÉ : dégradé de la
  couleur de départ vers celle d'arrivée** : c'est ce que semble faire
  `174000` (un fil vire de l'orange au vert entre deux prises de couleurs
  différentes), sans que je puisse l'affirmer d'une seule image ;
- **le fil sort horizontalement du bord** avant de s'infléchir. Non négociable :
  c'est ce qui rend la prise de départ identifiable quand dix fils partent du
  même nœud ;
- **les fils passent DERRIÈRE les nœuds.**

**PROPOSÉ : la cohabitation des deux familles**, qui est la question ouverte n° 2
de `CATALOGUE_NOEUDS.md` § 5quinquies. Elles se distinguent par **trois signaux
simultanés** :

1. **la couleur** : l'orange d'exécution n'est jamais une couleur de donnée ;
2. **l'épaisseur** : 3,5 contre 2 ;
3. **le point d'attache** : l'exécution part de l'**en-tête**, la donnée du
   **corps**. ⚠️ **C'est le plus fort des trois** : les fils d'exécution vivent
   sur une bande horizontale, les fils de donnée en dessous. **La ligne de vie
   d'un blueprint devient une ligne géométrique**, et c'est ce qui permet de le
   lire en diagonale.

`83576832` fait mieux sur un point qu'il faut nommer : ses fils d'exécution sont
des **polylignes à angles** quand ses fils de donnée sont des courbes. **Un
quatrième signal, gratuit, et qui survit au noir et blanc.** 🔴 **NON TRANCHÉ** :
c'est un écart de style avec la principale, qui n'a que des courbes.


### ✅ C5 · Le fil sélectionné : **MESURÉ le 23/08**, et le résultat est un NON

> Le § 10 disait : *« halo ? éclaircissement ? Je n'ai aucune référence. »*
> Banc `essai_c5.py` : CIEDE2000 sur les sept familles, planche rendue en PNG et
> **regardée** sur le fond réel du canevas.

#### La question posée, et pourquoi elle a deux contraintes et non une

Éclaircir un fil sélectionné doit **se voir**, mais **sans rapprocher les
familles entre elles** : sinon on gagne un signal d'état en détruisant le code
couleur des types, qui a coûté tout le § 4.2. Les deux se mesurent avec la même
métrique.

| éclaircissement | écart **perçu** du changement (min sur 7 familles) | séparation **entre familles** (plancher § 4.2 = **11,0**) | verdict |
|---|---|---|---|
| +20 % | **2,74** | 17,25 | ❌ imperceptible |
| **+35 %** | **5,23** | **14,26** | 🟡 visible, marge confortable |
| **+50 %** | **8,21** | **11,42** | 🟡 net, **marge de 0,42 seulement** |
| +65 % | 11,81 | **7,96** | ❌ **casse le code couleur** |
| +80 % | 16,19 | 4,58 | ❌ casse |

#### 🔴 Le résultat : **aucune valeur ne satisfait les deux**

**Le premier taux qui rendrait le changement aussi lisible qu'une différence de
type (ΔE ≥ 11,0) est +65 % : et à +65 % la séparation entre familles tombe à
7,96, donc sous ce même plancher.** Les deux contraintes se croisent **avant** de
se rencontrer.

> ⚠️ **La luminosité ne peut pas porter seule le signal de sélection.** Ce n'est
> pas un défaut de réglage, c'est une propriété de la palette : elle occupe déjà
> tout l'espace disponible.

#### ⚠️ Et je me trompais de couleur

J'avais annoncé `#9AA3AD` (quelconque) comme maillon faible parce qu'il est
« déjà clair ». **Mesuré : le maillon faible est `#81EBEB` (référence)**, un cyan
saturé : ΔE de 5,23 à +35 % contre 9,13 pour `#9AA3AD`. **Ce n'est pas la
clarté qui résiste à l'éclaircissement, c'est la saturation** : un cyan très
saturé est déjà proche du blanc en luminance, il lui reste peu de chemin.

#### ✅ Ce que le PNG regardé montre, et qu'aucun calcul n'annonçait

**Les deux poignées se voient immédiatement, à tous les taux, sur toutes les
familles : l'éclaircissement, lui, se devine.** Sur la planche d'essai, la ligne
du bas (avec poignées) se distingue de celle du haut d'un coup d'œil, y compris
là où l'éclaircissement est indétectable.

**DÉCIDÉ, et c'est l'inverse de ce que ce document proposait :**

| | rôle |
|---|---|
| **les deux poignées carrées de 7 px** aux extrémités | ✅ **le signal, et le SEUL** |
| ~~l'éclaircissement à +35 %~~ | ❌ **RETIRÉ le 23/08 : voir ci-dessous** |

### ❌ L'éclaircissement est RETIRÉ : un renfort imperceptible est un décor

J'avais gardé les +35 % comme « renfort ». **Question posée en regardant la
planche 06 : à quoi sert un renfort qui est sous le seuil de perception ?** Deux
réponses possibles, et elles ne se valent pas : *une redondance qui ne coûte
rien et couvre le cas où les poignées sont hors écran*, ou *un décor qui a l'air
d'un signal*. **Mesuré plutôt que supposé** (`essai_c5b.py`).

⚠️ **Ce que la première mesure ne pouvait pas dire** : les 5,23 valaient pour une
comparaison **temporelle** (le même fil, avant et après, de mémoire). Le cas
« poignées hors cadre » est une comparaison **spatiale et simultanée** : plusieurs
fils de même couleur à l'écran, un seul éclairci. **Le seuil n'y est pas le même,
et il ne se déduit pas.** Planche d'essai : cinq fils bleus identiques, un seul
éclairci, poignées hors cadre.

| cas | le 3ᵉ fil se repère-t-il ? |
|---|---|
| poignées visibles | ✅ **immédiatement** |
| +35 %, poignées hors cadre | ❌ **non** |
| +50 %, poignées hors cadre | ❌ non |
| +65 %, poignées hors cadre | 🟡 à peine : et à +65 % le code couleur casse |

✅ **Conclusion : le renfort ne sert ni isolément ni en comparaison simultanée.
C'est un décor.** On vient de passer une nuit à chasser ce qui ressemble à une
mesure sans en être une ; **un « renfort » imperceptible en est une.** Retiré.

### ✅ Ce qui le remplace : **la poignée ne disparaît JAMAIS**

Retirer l'éclaircissement laisserait le cas « les deux prises hors cadre » sans
aucun signal. **La solution n'est pas chromatique, elle est géométrique** : et
c'est le même raisonnement que les trois gris : *le signal n'est pas la couleur,
c'est l'endroit.*

> **Quand une extrémité sort du cadre, sa poignée se pose là où le fil COUPE le
> bord, en chevron pointant vers l'extérieur.**

✅ **Vérifié sur la planche d'essai (cas f) : le fil sélectionné se repère
immédiatement, sans aucun éclaircissement.**

**Et le chevron garde les deux propriétés qui ont fait choisir les poignées :**

1. il **reste à l'écran** quoi qu'il arrive : un signal qui peut sortir du cadre
   n'est pas un signal ;
2. il **informe encore** : sa pointe dit **de quel côté** se trouve la prise, ce
   qu'un halo ou une teinte ne diraient pas.

**Coût** : l'intersection du fil avec le bord du cadre, qui est de toute façon
calculée pour ne pas dessiner ce qui est hors champ.

📌 **Bénéfice qui n'était pas cherché, et il faut le garder écrit ICI** : les
poignées **désignent les deux prises reliées** : exactement ce qu'on veut savoir en
sélectionnant un fil dans un graphe dense. **Le signal le plus fort est aussi le
seul qui informe.**

⚠️ **C'est l'argument à opposer à toute simplification future.** Quelqu'un
proposera un jour « un simple halo » ou « juste plus clair », parce que c'est moins
de code. Ce sera plus simple **et ça n'apprendra rien** : un halo dit *ce fil est
sélectionné*, les poignées disent *ce fil relie CETTE prise à CELLE-LÀ*. On ne
remplace pas un signal qui informe par un signal qui décore.

⚠️ **Ce qui reste à vérifier au dessin** : deux fils sélectionnés dont les
poignées se superposent, et le fil très court où les deux poignées se touchent.
**Non mesuré.**

### ✅ C6 · Le croisement de fils : **DÉCIDÉ le 23/08 : ne rien faire**

Les fils se croisent, simplement. Pas de saut, pas de passage dessous.

1. **aucune des douze références du corpus ne fait de saut** ;
2. **le saut vient des schémas électriques, où les fils sont ORTHOGONAUX** : deux
   segments perpendiculaires qui se coupent sont réellement ambigus ; **nos fils
   sont des courbes de directions différentes, l'œil les suit sans aide** ;
3. **le coût croît en n²** : **190** paires à 20 fils, **1 225** à 50,
   **19 900 à 200**, et il faut recommencer à chaque déplacement de nœud.

✅ **N'empêche rien** : le saut est purement du rendu, ajoutable plus tard sans
toucher au modèle. 📌 **Garder le chiffre à côté de la décision** : c'est lui qui
évitera qu'on la rouvre tous les six mois.

---

## 11. Tous les états

### 11.1 Erreur : **PROPOSÉ**

- filet du corps `#E4443C`, 1,5 px ; corps teinté `#2A1A1A` ;
- **`!` dans l'en-tête**, à gauche du `?` ;
- ⚠️ **la raison est écrite DANS le nœud**, en pied, `#E4443C`, 10 px :
  `fichier introuvable : textures/mur_albedo.png`.

**La raison lisible sans survol n'est pas un confort.** `CATALOGUE_NOEUDS.md`
l'exige deux fois, et `images (2)` montre pourquoi : dans un graphe de trente
nœuds, **survoler trente nœuds pour trouver celui qui a un problème est une
minute perdue à chaque fois.**

### 11.2 Avertissement : **PROPOSÉ** (état nouveau)

Ni dans le corpus, ni dans nos documents. **Il manque, et le § 6.2 le prouve** :
une texture sRVB branchée sur une entrée `Normale` produit un graphe **valide et
faux**. L'erreur serait un mensonge (ça compile), le silence aussi (ça ne marche
pas).

- filet `#F79A28` **pointillé** (l'orange déjà connu, mais en pointillé pour ne
  pas se confondre avec le filet d'exécution plein) ;
- `⚠` dans l'en-tête ; raison en pied, `#F79A28`.

### 11.3 Désactivé : **PROPOSÉ**

Corps et en-tête à **45 % d'opacité**, texte à 40 %. **Les prises et les fils
restent à pleine opacité** : sinon on croit que le nœud est déconnecté alors
qu'il est seulement éteint.

⚠️ **Signal supplémentaire, et il porte tout le sens** : **le fil qui le traverse
passe en pointillé de part en part.** Un nœud désactivé dans une chaîne ne coupe
pas la chaîne, il la laisse passer ; le pointillé le dit à distance, sans lire le
nœud.

### 11.4 Survolé, sélectionné, actif : ✅ **DÉCIDÉ le 23/08** (le survol éclaircit le FILET)

`ELEMENTS_A_DESSINER.md` D7 laisse le survol ⚠️. Le corpus, lui, répond : et il
répond mieux que prévu, parce qu'il montre **trois** états là où nos documents
en prévoyaient deux.

| état | dessin | source |
|---|---|---|
| **survolé** | **filet du corps éclairci** (`#33333C` → `#5A5A68`). **Jamais le corps** | PROPOSÉ : teinter le corps au survol fait « clignoter » le canevas quand on le traverse à la souris |
| **sélectionné** | **bordure `#F79A28` de 1,6 px sur tout le nœud, en-tête comprise**, épousant les rayons (0 en bas, 5 en haut) | **VU** (`images (3)` : bordure rouge-orange ; `174057` : liseré bleu ; `node-based` : liseré bleu). **Trois références, trois couleurs, une seule convention : la bordure.** |
| **actif** | ⚠️ **en-tête ÉCLAIRCI de 15 %**, en plus de la bordure de sélection | **VU** (`images (3)` : un seul nœud a l'en-tête bleu clair, ses jumeaux l'ont bleu sombre, et tous portent la bordure rouge) |

⚠️ **`sélectionné` et `actif` sont deux états différents, et le corpus le prouve.**
Nos documents ne les distinguaient pas. Un éditeur qui ne les sépare pas **ne
sait pas à qui envoyer le clavier** quand douze nœuds sont sélectionnés.

**DÉCIDÉ** (rappel) : la sélection est **une bordure, jamais une teinte du
corps**. Raison confirmée par le corpus : la teinte du corps est déjà prise par
l'erreur et le désactivé.

### 11.5 Pendant le tirage d'un fil : **PROPOSÉ**

C'est, d'après `CATALOGUE_NOEUDS.md` § 2, *« le retour visuel le plus utile de
tout l'éditeur »*, et **aucune référence ne le montre.**

| prise | dessin |
|---|---|
| **compatible** | halo clair de 1,5 px, couleur du type, à 60 % |
| **convertible** (conversion déclarée dans ce sens) | halo **pointillé**, couleur à 35 % |
| **incompatible** | **éteinte** : `#3A3A44`, 30 % d'opacité |

⚠️ **La distinction compatible / convertible n'est pas un raffinement.**
`CATALOGUE_NOEUDS.md` § 2 le pose : *« réel → couleur existe, couleur → réel
n'existe pas »*. **Les conversions sont dirigées** : si le dessin ne montre que
deux états, l'utilisateur apprend une règle symétrique qui est fausse, et il la
découvre en tirant le fil dans l'autre sens.

**PROPOSÉ** : pendant le tirage, **les nœuds entiers dont aucune prise n'est
compatible passent à 50 %.** Raison : dans un graphe de trente nœuds
(`images (2)`), éteindre des prises de 17 px ne se voit pas ; éteindre des nœuds,
oui. **Le retour doit être visible à l'échelle où on travaille, pas à celle où on
dessine la spécification.**

### 11.6 Le graphe invalide doit rester dessinable : **DÉCIDÉ** (rappel)

`CATALOGUE_NOEUDS.md` § 6 : *« un éditeur passe son temps dans ces états. »*

| cas | dessin |
|---|---|
| **lien pendant** | fil qui s'arrête en l'air, terminé par un **petit disque creux** |
| **cycle en cours de construction** | **les fils du cycle passent en `#E4443C`**, tous ensemble : le cycle se voit comme une boucle rouge, pas comme un nœud fautif |
| **entrée obligatoire vide** | **prise creuse cerclée de `#E4443C`**, et le nœud passe en avertissement (§ 11.2), pas en erreur |

---

## 12. Le canevas

### 12.1 La recherche de nœud filtrée : **PROPOSÉ**

`ELEMENTS_A_DESSINER.md` E1, ⬜. **PROPOSÉ**, et c'est le pivot du § 5.6.

Quand on tire un fil dans le vide, le panneau s'ouvre au curseur, **filtré par le
type de la prise d'origine**, et son en-tête dit le filtre **en toutes lettres** :

```
  ┌──────────────────────────────────┐
  │ 🔍 _________________             │
  │ qui acceptent   [1.0] tableau de │  ← le filtre, écrit
  │                       réels    ✕ │  ← et retirable
  ├──────────────────────────────────┤
  │  Pour chaque            Boucle   │
  │  Longueur               Tableau  │
  │  Élément à l'indice     Tableau  │
  └──────────────────────────────────┘
```

⚠️ **Le filtre doit être écrit et retirable.** Un filtre invisible transforme
« ce nœud n'existe pas » en conclusion, alors que la vraie phrase est « ce nœud
n'accepte pas ce type ». C'est la même faute que la face n° 8 du `CLAUDE.md`
parent : **un résultat négatif sans son périmètre est une rumeur.**

### 12.2 Le dézoom : trois paliers, **DÉCIDÉ**, la mesure en plus

**DÉCIDÉ** dans `ELEMENTS_A_DESSINER.md` D11. Ce que j'ajoute, c'est **la mesure
qui justifie les seuils** : `images (2)` et `images (5)` sont deux références
prises précisément à ces échelles, et elles montrent ce qui survit.

| palier | ce qui reste | ce qui disparaît |
|---|---|---|
| **100 %** | tout | - |
| **55 %** | en-tête, titre, étiquettes de rangée, prises, filet, **aperçus (réduits)**, **barres d'édition** | **valeurs et champs de saisie** |
| **25 %** | **un rectangle de la couleur de la catégorie**, le filet exécution/pétrole, les fils, **la couleur moyenne d'un aperçu** | tout le texte, toutes les prises, les commentaires |

**La mesure qui le fonde** : dans `images (2)` un vrai graphe de trente nœuds
**les libellés sont déjà illisibles alors que les couleurs d'en-tête et les
couleurs de fil restent parfaitement lisibles.** Dans `images (5)`, plus dézoomé
encore, **seuls les fils structurent l'image**.

> ⚠️ **Conséquence, et c'est l'argument qui commande toute la palette** : à 25 %,
> **la couleur d'en-tête et la couleur de fil sont TOUT ce qu'il reste.** C'est
> pour ça que les couleurs de catégorie doivent être fortement distinctes, et
> c'est pour ça que le § 4.1 refuse d'en inventer seize.

**PROPOSÉ : l'ordre de disparition** : *valeurs → étiquettes → prises → titre*.
Raison : on dézoome pour lire la **structure**, jamais les nombres. Ce qui sert à
la structure part en dernier.

### 12.3 Le reste du canevas : ✅ **DÉCIDÉ le 23/08** (E3 reportée, E4 supprimée, fil d'Ariane adopté)

| élément | état |
|---|---|
| **sélection au lasso** | ✅ **DÉCIDÉ 23/08 par Rodolf : le pointillé est ADOPTÉ** : filet **pointillé** `#F79A28` 1,5 px + remplissage orange à **8 %**. La collision avec le cadre se résout sur **trois axes qui ne sont pas le motif**, et la collision de GESTES que j'avais invoquée **n'existait pas**. Voir § 12.4 |
| **fil d'Ariane de sous-graphe** | ✅ **DÉCIDÉ 23/08 : OBLIGATOIRE.** Bande de **24 px**, chemin d'**instanciation**, segments cliquables, **élision au milieu** au-delà de 4 niveaux, et ⚠️ **un compteur d'instances** : *on entre par UNE instance et on édite la DÉFINITION, qui est PARTAGÉE*, sans lui on croit corriger un nœud et on en corrige trois. **Cette phrase justifie le compteur : ne pas la retirer, sinon quelqu'un le retirera comme décoratif** |
| **aide contextuelle** | ligne de texte libre en haut du canevas : **VU** (`node-based-…webp`) ; **PROPOSÉ : oui, elle ne coûte rien et remplace un tutoriel** |
| **menu contextuel** | ✅ **DÉCIDÉ 23/08** : trois contenus, et **« ajouter un nœud » rouvre le panneau du § 12.1, sans filtre**, un seul mécanisme de recherche. Voir § 12.5 |
| **minicarte** | ✅ **DÉCIDÉ 23/08 : REPORTÉE.** `cadrer tout` sert le même besoin pour bien moins cher. 🔴 **Critère de réouverture** : le premier graphe réel de plus de 50 nœuds où l'on se perd |
| **barre d'outils** | ✅ **DÉCIDÉ 23/08 : AUCUNE.** Les trois actions utiles (`cadrer tout`, `zoom 100 %`, **niveau de zoom en texte**) vont à droite de la bande du fil d'Ariane, qui existe de toute façon : **coût de place nul** |

---

### 12.4 Le lasso : ✅ **DÉCIDÉ le 23/08 : le pointillé est ADOPTÉ** (Rodolf)

> *« la planche 07 dit que le pointillé est refusé, pourtant c'est pas le cas, on
> l'adopte. »* : **Rodolf, 23/08.** La décision précédente de ce paragraphe est
> **annulée** ; le recensement qui l'appuyait, lui, reste vrai et **devient
> l'argument de la solution au lieu de celui du refus.**

**Le pointillé est déjà employé six fois**, et le recensement garde toute sa
valeur :

| usage | l'endroit | la forme |
|---|---|---|
| dictionnaire (§ 5.3) | sous une **prise** | trait double, inférieur pointillé |
| fil en cours de tirage | un **fil** au curseur | pointillé gris |
| nœud désactivé (§ 11.3) | le **fil traversant** | pointillé de la couleur du fil |
| prise convertible | un **halo de prise** | pointillé |
| **cadre (§ 9.2)** | **un RECTANGLE sur le canevas** | second filet **intérieur**, pointillé `4 4` |
| **lasso** | **un RECTANGLE sur le canevas** | **filet unique, pointillé orange** |

✅ **Quatre des six ne se gênent pas** : prise, fil, halo : *le signal n'est pas
le pointillé, c'est l'endroit*, exactement comme les trois gris. **Cette moitié
du raisonnement était juste et elle ne bouge pas.**

#### ⚠️ Mon erreur, et il faut la dire avant la solution

Le paragraphe refusait le pointillé sur cette phrase :

> ~~*« tirer un rectangle sur le fond est aussi le geste qui crée un cadre. Un
> rectangle pointillé qui apparaît sous le curseur pendant ce geste dit
> littéralement : je suis en train de fabriquer un cadre. »*~~

❌ **C'est faux, et c'est mon propre § 12.5 qui le dit** : le menu contextuel du
fond porte **« créer un cadre autour de la sélection »**. **Le cadre ne se crée
pas en tirant un rectangle : il se crée par le menu, autour de ce qui est déjà
sélectionné.** Les deux gestes ne se rencontrent donc jamais : tirer un rectangle
sur le fond ne fabrique **que** du lasso.

> 📌 **J'ai mesuré une collision de FORMES et j'en ai déduit une collision de
> GESTES, sans vérifier le geste : alors que la réponse était deux paragraphes
> plus bas, dans ce document.** C'est la même faute que le § 17.6 : *avant
> d'attacher une décision à un fait, vérifier que le fait existe.*

#### ✅ Ce qui est décidé : et ce qui reste vraiment à distinguer

> **Le lasso est un rectangle à filet POINTILLÉ orange `#F79A28`, 1,5 px, avec un
> remplissage orange à 8 %.**

La collision de gestes n'existe pas ; **la collision visuelle, elle, existe
encore** : deux rectangles pointillés peuvent se trouver au même endroit du
canevas. Elle se résout sur **trois axes, dont aucun n'est le motif** :

| # | ce qui distingue | pourquoi cet axe et pas un autre |
|---|---|---|
| **1** | 🔴 **le cadre a DEUX filets, le lasso UN.** Le cadre : filet **plein** dehors + filet **pointillé** en retrait de 8 px. Le lasso : **un seul filet, pointillé**, et rien à l'intérieur | ✅ **c'est le discriminant le plus fort, et le seul qui ne dépende d'aucun choix de l'utilisateur.** Le pointillé du cadre n'est jamais sur son bord : il est *à l'intérieur*, doublé d'un trait plein. Un pointillé **sur le bord** ne peut être qu'un lasso |
| **2** | **le cadre porte TOUJOURS un bandeau de titre**, plein, 20 px, dès sa création (§ 9.2 : le titre est obligatoire depuis l'option A, et il naît sélectionné pour saisie). **Le lasso n'a jamais de bandeau** | gratuit : le bandeau existe de toute façon, et il occupe le bord haut, là où l'œil arrive |
| **3** | **l'orange `#F79A28` est réservé au lasso** ; la palette de teintes de cadre proposée à l'utilisateur **n'en propose pas** | ⚠️ **axe le plus faible, et il faut dire pourquoi : la teinte du cadre est CHOISIE par l'utilisateur.** Si rien ne l'en empêche, il prendra un jour un orange proche. C'est donc une contrainte **sur la palette offerte**, pas une propriété du dessin, et elle ne tiendrait pas seule |

⚠️ **L'ordre de ces trois axes n'est pas décoratif** : le premier tient sans
condition, le deuxième tient tant que le titre reste obligatoire, le troisième ne
tient que si personne n'élargit la palette. **Quand quelqu'un voudra un jour
laisser choisir n'importe quelle teinte, c'est le troisième qui tombe : et les
deux premiers doivent suffire. Ils suffisent.**

📌 **Et le lasso a droit à un signal simple**, pour la raison déjà admise au
§ 11.4 sur le survol : **il est transitoire et attaché au curseur.** L'utilisateur
sait ce qu'il fait pendant qu'il le fait ; c'est ce qui **reste** après le
relâchement qui doit être fort : et ce qui reste, c'est le cadre.

📌 **Le remplissage n'est pas une décoration** : sans lui, un lasso réduit à un
filet est invisible dès qu'il croise un nœud clair. **Avec lui, la zone prise est
lisible d'un coup d'œil**, ce qui est exactement l'information cherchée. Le cadre
en a un aussi, à la même opacité : mais il est **teinté**, jamais orange (axe 3).

### 12.5 Le menu contextuel : ✅ **DÉCIDÉ le 23/08**

Trois contenus, selon ce qui est sous le curseur :

| clic droit sur… | ce que le menu contient |
|---|---|
| **le fond** | *ajouter un nœud* · coller · cadrer tout · **créer un cadre autour de la sélection** |
| **un nœud** | couper/copier/dupliquer · **désactiver** · grouper en sous-graphe · supprimer |
| **un fil** | ⚠️ **insérer un nœud ICI** · supprimer le fil |

⚠️ **« Insérer un nœud ici » est la seule entrée qu'on ne peut pas obtenir
autrement.** Sans elle, insérer un nœud au milieu d'un fil demande de couper,
poser, rebrancher deux fois : quatre gestes pour un.

> ✅ **DÉCIDÉ : « ajouter un nœud » ouvre le MÊME panneau que le § 12.1, sans
> filtre.**

📌 **C'est la règle du fil d'Ariane appliquée une seconde fois** : *deux chemins
pour entrer dans un groupe, c'est deux chemins pour se perdre.* Deux panneaux de
recherche d'apparence différente : un « filtré » et un « complet », feraient
croire à deux catalogues de nœuds différents. **Il n'y en a qu'un ; le filtre est
un état du panneau, pas un autre panneau.**

### 12.6 La recherche sans résultat : ✅ **DÉCIDÉ le 23/08**

Conséquence directe de la règle du § 12.1, et elle ne s'invente pas :

> ❌ **Une liste vide est INTERDITE.** Le panneau affiche
> **« aucun nœud n'accepte *tableau de réels* »** : le type en toutes lettres
> avec le bouton ✕ qui retire le filtre **juste à côté**.

⚠️ **Une liste vide sous un filtre invisible fait lire « ce nœud n'existe pas »
alors que le fait est « ce nœud n'accepte pas ce type ».** Un résultat négatif
sans son périmètre est une rumeur : et ici la rumeur ferait abandonner un nœud
qui existe.

## 13. Récapitulatif des 🔴 NON TRANCHÉS : **14 restants sur 27**

**À lire avant tout codage.** Chacun de ces points sera décidé en passant s'il
n'est pas décidé exprès : et décidé en passant, il sera incohérent.

> ⚠️ **Recompté le 24/08 : 18 → 14.** Quatre lignes étaient **closes depuis le
> 23/08 sans que cette table le sache** : les n° 9, 10 et 12, qui **renvoient à
> une autre ligne** (« déjà ⚠️ dans C5 », « dans C6 », « dans E3, E4 ») au lieu
> de porter leur propre état, et la n° 23, dont la question était barrée mais
> pas le numéro.
>
> 🔴 **C'est une famille, et elle n'est pas celle du § 0.5 :** *une ligne qui
> renvoie son état à une autre ligne ne se met jamais à jour, parce qu'il n'y a
> rien à mettre à jour dedans.* Elle reste juste : « déjà dans C5 » est vrai
> pour toujours : **et elle devient inutile** : elle ne dit plus si c'est
> tranché. Un état délégué doit être **recopié** au moment où il change, ou la
> ligne doit être **supprimée** ; il n'y a pas de troisième voie.
>
> 📌 Le compte se refait **par lecture de la table**, jamais de mémoire : c'est
> la seule opération qui trouve ce genre de ligne.

| # | question | où | pourquoi ça coûte |
|---|---|---|---|
| 1 | **largeur du nœud** : fixe, adaptative ou redimensionnable ? | § 2.3 | une largeur libre doit être **sérialisée** |
| 2 | **séparer une struct casse-t-il le lien** existant ? | § 4.6 | touche le modèle et l'annulation |
| 3 | **fil de dictionnaire** : pointillé (collision avec le tirage) ou triple trait ? | § 5.3 | signal ambigu si mal choisi |
| 4 | **`corps de boucle` / `terminé`** : un signal plus fort qu'une ligne vide ? | § 5.5 | la faute n° 1 du débutant |
| 5 | **shader** : forme de prise propre, ou couleur + glyphe ? | § 6.3 | une septième forme de prise |
| ~~6~~ | ~~**groupe** : sur place ou en onglet ?~~ | § 7.6 | ✅ **TRANCHÉ le 23/08 : SUR PLACE, pas d'onglets.** *Deux mécanismes de navigation pour une seule notion, c'est un de trop*, et le fil d'Ariane, devenu obligatoire, rend l'onglet redondant. Le résidu ouvert de cette ligne est désormais la **ligne 19** |
| ~~7~~ | ~~**cadre** : teinte-t-il ses nœuds ?~~ | § 9.2 | ✅ **TRANCHÉ le 22/08 par Rodolf : option A : JAMAIS, nulle part.** Ni corps, ni en-tête, ni filet, ni pastille ; le bandeau porte le sens. ✅ **Fait disparaître le conflit à trois** |
| 8 | **cadre replié** : où aboutissent les fils entrants ? | § 9.2 | aucune référence. **Deux candidats chiffrés à 12 fils** au § 9.2 ; ne concerne **que** le cadre, jamais le groupe |
| ~~9~~ | ~~**fil sélectionné** : halo ou éclaircissement ?~~ | § 10 | ✅ **TRANCHÉ le 23/08 : NI L'UN NI L'AUTRE.** Les **deux poignées carrées de 7 px** sont le seul signal ; l'éclaircissement a été **retiré**, mesuré à 5,23 contre un plancher de 11,0, donc du décor. La poignée ne disparaît jamais : hors cadre, elle se pose en **chevron** là où le fil coupe le bord |
| ~~10~~ | ~~**croisement de fils** : dessus, dessous, saut ?~~ | § 10 | ✅ **TRANCHÉ le 23/08 : les fils se croisent, et le croisement se dessine tel quel.** Aucune référence du corpus ne fait de saut, et le saut coûte n² paires par image, 19 900 à 200 fils. C'est du rendu pur : **ça n'empêche rien** |
| 11 | **fils d'exécution en polylignes** à angles, ou en courbes comme la principale ? | § 10 | écart de style assumé ou non |
| ~~12~~ | ~~**minicarte** et **barre d'outils**~~ | § 12.3 | ✅ **TRANCHÉ le 23/08.** **Minicarte : reportée**, avec le critère qui la déclenchera, *le premier graphe réel de plus de 50 nœuds où Rodolf se perd*. **Barre d'outils : aucune**, ses trois actions utiles vont dans la bande du fil d'Ariane, qui existe de toute façon, donc à **coût de place nul** |
| 13 | **champ de saisie** : plus clair (mesuré sur la principale) ou plus sombre (A9 actuel) ? | § 1.1 | ⚠️ **contredit un document déjà écrit** |
| 14 | **`images (1)`** : cohérence avec l'inspecteur, ou autre attente ? | § 0 | je refuse de deviner |
| ~~18~~ | ~~**l'échelle du nœud de Rodolf**~~ | § 3.1 | ✅ **MESURÉE : 1 unité = 1 px, son dessin est une maquette à 6 ×.** L'en-tête de 21 px est déjà juste. Le résidu ouvert de cette ligne est désormais la **ligne 20** |
| ~~15~~ | ~~**appartenance à un cadre** : géométrique ou déclarée ?~~ | § 9.2 | ✅ **TRANCHÉ : lien explicite sérialisé.** La géométrie ne sert qu'au dépôt. **C'est le repli du cadre qui l'exigeait**, on ne replie pas ce qu'on ne sait pas énumérer |
| ~~16~~ | ~~**une directive inconnue casse-t-elle la relecture ?**~~ | § 16 | ✅ **MESURÉ : non, elle est ignorée**, mais elle est **perdue à la réécriture**, et une directive *mal formée*, elle, **corrompt en silence** |
| 17 | **regroupement** : entrée/sortie dédupliquée, ordre, homonymes | § 7.6 | ✅ les quatre règles sont écrites ; 🔴 **reste à EXÉCUTER le critère grouper→dégrouper** |
| 19 | **le groupe montre-t-il un aperçu de son contenu ?** | § 7.6 | résidu de la ligne 6, qui était tranchée ET ouverte à la fois |
| 20 | **qui s'aligne sur qui** : les planches, ou le nœud de référence de Rodolf ? | § 3.1 | résidu de la ligne 18. L'échelle est MESURÉE ; il reste à dire laquelle des deux bouge |
| 21 | **la PORTÉE du registre de types** : comparer la charge utile, ou remonter le registre au DOCUMENT ? | § 18.5 | 🔴 **décide où VIT le registre** : les quatre types composés en dépendent, et rien ne doit être codé avant |
| ~~22~~ | ~~**le mode ÉTATS est impossible sur le cœur**~~ | § 19.9 | ✅ **TRANCHÉ le 23/08, puis MESURÉ FAUX le 24/08** : le cas `etats/la-machine-a-etats-est-un-noeud` tourne **sans aucune API nouvelle**. **La machine à états est un NŒUD**, ses cycles vivent dans son modèle interne. `WouldCycle` n'est pas touché, le seul choix qui n'affaiblit pas une règle générale pour un cas particulier |
| ~~23~~ | ~~**NKScena** : quel domaine ?~~ | § 19.6 | ✅ **TRANCHÉ le 23/08 par Rodolf : la mise en scène cinématographique.** Trois applications distinctes, communiquant par fichiers |
| ~~24~~ | ~~**NKScena : est-elle seulement NODALE ?**~~ | § 19.8 | ✅ **TRANCHÉ le 23/08 : NON.** Une ligne de temps à **pistes**, dont les **marqueurs d'événement** entrent dans un graphe d'**exécution**. *Ce qui ordonne un séquenceur est une COORDONNÉE, pas un arc* |
| ~~25~~ | ~~**la mise en scène est écrite trois fois**~~ | § 19.7 | ✅ **DISSOUS le 23/08, et sans arbitrage** : un mot désignait deux choses. Le MOTEUR de séquence va à NkAnima, les SÉMANTIQUES de cinéma à NKScena, les outils d'animation à NkAnimaEditor. Personne ne perd |
| 26 | **`NkSequencer.h` : la SÉPARATION du séquencement pur et de ce qui l'attache à un monde** | § 19.11 | 🔴 **surtout PAS un `git mv`** : le fichier inclut `NkAnimation.h` et `NkRenderComponents.h` de Noge et emploie `NkEntityId` dix fois. Le déplacer ferait dépendre **NkAnima de Noge**, l'inversion exacte qu'on évite |
| ~~27~~ | ~~**le principe vaut-il aussi pour l'EXÉCUTION ?**~~ | § 19.9 | ✅ **OUI, TRANCHÉ le 23/08 : l'acyclicité est UNIVERSELLE.** Une règle sans exception est une règle que les outils n'ont pas à interroger ; le tri topologique reste valide sur le graphe entier ; tous les cas connus sont couverts. **Coût assumé : `Portail (aller à)` sort du catalogue** |

---

## 14. Les planches

| planche | état | contenu |
|---|---|---|
| `references/planche_01_noeuds.svg` | ✅ | les formes de base dans le style de la principale |
| `references/planche_02_types.svg` | ✅ | les 7 familles, les 16 types, pastilles, prises, **tableaux et dictionnaires** |
| `references/planche_03_formes.svg` | ✅ | les 14 formes de nœud, dont custom, groupe, itérateur, aperçu |
| `references/planche_04_etats.svg` | ✅ | tous les états, le tirage, les trois gris, les trois paliers de dézoom |
| `references/planche_05_matieres.svg` | ✅ | aperçu ON/OFF · texture · sRVB sur Normale · matériau · aperçu périmé · la règle absolue · l'aperçu au dézoom · commentaire · cadre · les deux relais |
| `references/planche_06_decisions.svg` | ✅ | **les décisions de la nuit du 22 au 23/08**, qui n'existaient nulle part en image : le **fil d'Ariane** (avec le compteur d'instances) · le **fil sélectionné** mesuré, montré à côté d'un fil normal et d'un fil d'exécution · le **nœud indisponible** · le **nœud survolé** · **les TROIS GRIS côte à côte** |
| `references/planche_07_canevas.svg` | ✅ | **le lasso contre le cadre** : refait le 23/08 : *deux rectangles pointillés au même endroit, et les trois axes qui les distinguent* · la recherche sans résultat · la source · le puits · **le commentaire, VISIBLE par défaut** · les trois menus contextuels |
| `references/essai_c5.svg` | 🟡 | **banc de mesure, pas une planche** : le même fil à +20/+35/+50 %, avec et sans poignées, sur les sept familles. Il a servi à trancher C5 et il reste consultable |
| `references/essai_c5b.svg` | 🟡 | **second banc** : cinq fils identiques, un seul éclairci, **poignées hors cadre**. Il a montré que le renfort ne sert pas non plus en comparaison simultanée, et que **le chevron sur le bord**, lui, suffit seul |

Rendu PNG : **`gen.rendre(nom, largeur, hauteur)`**, qui construit l'URL absolue,
vérifie le poids du PNG **et compare ses dimensions au `viewBox`**. ⚠️ **Ne plus
appeler `msedge` à la main** : les trois contrôles sont là pour des pannes qui se
sont réellement produites, et qui passent toutes les vérifications naïves.

⚠️ **L'URL doit être absolue et préfixée `file:///`.** Passé en chemin relatif,
Edge traite l'argument comme un **nom d'hôte**, ne trouve aucun DNS, et
**capture sa propre page d'erreur** : le PNG sort à la bonne taille, sans rien
signaler. Le seul indice est son poids : quelques dizaines de Ko au lieu de
quelques centaines.

### 14.1 Deux pièges du générateur, tous deux **silencieux**

Notés parce qu'ils ont chacun produit un fichier **valide et faux** : la pire
catégorie de panne, celle qui ne crie pas :

1. ⚠️ **Les demi-caractères étaient JETÉS, pas recombinés.** Un caractère hors
   du plan de base écrit en deux moitiés dans un script était supprimé à
   l'écriture. La planche 02 est ainsi restée **amputée de deux marqueurs** (le
   rond des points non tranchés, la loupe) sans que le SVG soit invalide une
   seule seconde. Corrigé : on recombine avant de filtrer.
2. ⚠️ **Le rendu PNG ne vérifiait pas ce qu'il capturait** (piège ci-dessus).

**Règle qui en découle : une planche n'est pas « faite » quand le script se
termine sans erreur : elle l'est quand le PNG a été REGARDÉ.** Les deux pannes
ci-dessus passent tous les contrôles automatiques : XML bien formé, taille de
fichier plausible, code de retour nul.

---

## 15. Ce que ce document N'A PAS fait

Par honnêteté, et pour que personne ne croie le contraire :

1. **Il n'a mesuré aucune lisibilité réelle.** Les distances de couleur sont
   calculées, pas observées sur un écran. La première planche rendue en PNG et
   regardée à 55 % et à 25 % peut contredire le § 12.2 : **et c'est elle qui
   aura raison.**
2. ~~**Il n'a pas vérifié que le modèle NKGraph porte ces notions.**~~ ✅ **Fait
   le 22/08** : relèvement des cinq fichiers du module **et** trois bancs de
   mesure exécutés. Résultat au **§ 16** : onze notions n'ont pas de foyer, le
   registre de types est **plat** (aucun constructeur `tableau DE`), et le
   format ne conserve pas ce qu'il ne comprend pas. ~~⚠️ **En revanche je n'ai
   toujours pas lu les CONSOMMATEURS** (`NkMatGraphCheck`), qui portent
   peut-être déjà des conventions pour une partie de ces onze.~~ ✅ **LU
   INTÉGRALEMENT le 23/08 : § 17.** Ils en portent huit, **ils en contredisent
   huit**, et ils n'ont toujours **aucune** des onze notions sans foyer. Le trou
   est fermé ; l'écart est le § 17.
3. **Il n'a pas décidé le sens de lecture.** Tout est écrit pour un graphe
   **horizontal** (la principale l'est). `secondaire_prises_verticales.png`
   montre l'autre monde, et `DESIGN_EDITEUR_NODAL.md` § 2 déconseille de mélanger
   les deux. **Rien ici ne l'interdit formellement** : mais rien ne le prévoit
   non plus.

---

## 16. ⚠️ MESURÉ : ce que la sérialisation fait de ce qu'elle ne comprend pas

> C'était la **question ouverte n° 1** de ce chantier, et la seule dont dépendait
> le logement des notions sans foyer. Je l'avais laissée non mesurée en disant
> que je ne la supposerais pas. **Elle est mesurée.**

**Protocole** : bancs `measure_unknown_directive.cpp` et `measure_malformed.cpp`
compilés contre le vrai `NKGraph` (g++ 16.1, 62 unités de NKCore / NKMemory /
NKContainers liées), exécutés le 2026-08-22. On sérialise un graphe témoin non
trivial (2 nœuds, 4 prises, 2 types, 1 conversion, 1 lien), on abîme le flux
texte d'une façon précise, on désérialise, et on **recompare octet pour octet**
la resérialisation au témoin.

### 16.1 Directive INCONNUE → **cas 1 : ignorée**, avec deux nuances

| cas | ce qu'on a inséré | résultat mesuré |
|---|---|---|
| **A** | `cadre 7 0 0 400 300 Mon Cadre` après une ligne `noeud` | ✅ `true`, graphe **identique octet pour octet** |
| **B** | `commentaire 1 50 50 …` juste après l'en-tête | ✅ identique |
| **C** | la même directive **avant** la ligne `nkgraph` | ⚠️ **`false` refusée.** L'en-tête doit rester la **première** ligne |
| **D** | `noeudcadre …` un mot-clé **préfixé** d'un mot-clé connu | ✅ non confondu avec `noeud` : la comparaison porte sur le jeton entier |
| **E** | une ligne vide | ✅ sans effet |
| **G1** | une inconnue **au niveau document**, entre `racine` et `graphe` | ✅ ignorée |
| **G2** | une inconnue dans le **corps** d'un graphe d'un document | ✅ ignorée |
| **G3** | `graphecadre` préfixe de `graphe` au niveau document | ✅ non confondu : 1 graphe, pas 2 |

### 16.2 ⚠️ Le fait qui change la conclusion : ignorée, mais **PERDUE**

| cas | mesure |
|---|---|
| **F** | on charge un fichier contenant `cadre …`, on modifie le graphe, on **annule une fois** : la directive **a disparu** |

**C'est le résultat le plus important des bancs, et il n'était dans aucun des
trois cas annoncés.** `NkGraphHistory` resérialise **depuis le modèle**, pas
depuis le texte. Une directive que le modèle ne porte pas ne survit donc **ni à
un annuler, ni à une sauvegarde** : la première écriture l'efface.

### 16.3 ⚠️ Le TROISIÈME cas existe bel et bien : il est ailleurs

Une directive **connue mais mal formée** corrompt en silence. Dans **tous** les
cas ci-dessous, `Deserialize` rend **`true`** et le graphe est resérialisé sans
un mot :

| ce qu'on donne | ce que le modèle en fait |
|---|---|
| `noeud abc 10 20 math.add A` identifiant non numérique | ❌ **un nœud d'identifiant `0`**, c'est-à-dire `NK_NODE_INVALID`, **vivant et compté** |
| `noeud 2` deux jetons au lieu de cinq | ❌ un nœud de type vide et de libellé vide, vivant ; la ligne réécrite se termine par **deux espaces** |
| `lien 1 1 0 99 0` vers un nœud absent | ❌ **le lien pendant est conservé**, vivant, et réécrit tel quel. C'est exactement ce que `RemoveNode` s'interdit de laisser : *« laisser des liens pendants serait pire qu'une suppression refusée »*, mais la relecture, elle, en fabrique |
| deux `noeud` de **même identifiant** | ❌ les deux sont acceptés ; `Find` ne rendra jamais que le premier, le second est inatteignable mais réécrit à chaque sauvegarde |
| `sock 42 …` **avant** que le nœud 42 existe | ❌ **la prise est perdue en silence**. ⚠️ Et c'est le pire des cinq : **l'ordre des prises EST leur index**, et les liens s'y réfèrent par numéro. Une prise avalée ne perd pas *une* prise, **elle décale toutes les suivantes**, et les liens pointent alors sur la mauvaise |

✅ **Un seul se répare tout seul**, et c'est celui que l'en-tête annonçait :
`compteurs` absente est reconstruite par le balayage final (mesuré : `compteurs 8`
pour un nœud d'identifiant 7). **La ligne la plus importante du fichier est aussi
la seule qui se rattrape.**

📌 **Ce que je remonte, sans le trancher** : `Deserialize` gagnerait à rendre une
**raison**, comme `Connect` et `BuildPlan` le font déjà (`NkLinkError`,
`NkPlanError`). Le modèle a ce réflexe partout ailleurs : *« on REND une raison
plutôt qu'un simple booléen »* : et c'est la relecture, là où les données
viennent du dehors, qui en aurait le plus besoin. Aujourd'hui son booléen vaut
`true` partout sauf si l'en-tête manque.

### 16.4 Les conclusions, et ce ne sont pas celles qu'on attendait

1. ✅ **Ajouter des directives est rétro-compatible dans le sens ancien → neuf.**
   Un fichier écrit par une version future se relit sans erreur dans une version
   ancienne. **Aucune migration de format n'est nécessaire.**
2. ❌ **Mais pas dans l'autre sens.** Ouvrir un fichier récent avec une version
   ancienne, puis **simplement annuler une fois ou enregistrer**, détruit tous
   les cadres, commentaires et replis. **Silencieusement** est le mot :
   `Deserialize` rend `true`, rien ne prévient, le fichier réécrit paraît sain.
   C'est le défaut que l'en-tête dénonce à propos de `compteurs` : *« un défaut
   qui ne se voit qu'au résultat, longtemps après. »*
3. ⚠️ **Donc « où loger les notions manquantes » ne se règle PAS par la
   rétro-compatibilité de lecture.** Ça se règle par **le modèle** : tant qu'une
   notion n'est pas un champ de `NkNode` / `NkNodeGraph`, l'écrire dans le
   fichier ne la conserve pas. **Il n'y a pas de raccourci par le format.**

### 16.5 Où loger les notions sans foyer

| option | ce que la mesure en dit |
|---|---|
| ranger l'état d'interface dans `NkNode::props` | ❌ **toujours refusé** : l'auteur du modèle a écrit noir sur blanc pourquoi (*« une convention de nommage finit toujours par être violée »*), et ça reste vrai |
| ajouter des directives **sans** champs de modèle | ❌ **éliminé par la mesure 16.2** : elles ne survivent pas à un annuler |
| ajouter les champs au modèle, **avec une directive dédiée par notion** | ✅ **la seule qui tienne**, et le modèle a déjà ce réflexe : `sousgraphe` est une directive dédiée plutôt qu'un champ de plus sur la ligne `noeud`, *« pour que les fichiers écrits avant restent lisibles tels quels »* |

**Les notions concernées** (relevées sur les cinq fichiers du module, zéro
occurrence de `collaps`, `repli`, `enabled`, `width`, `comment`, `frame`,
`reroute`) : largeur du nœud · repli du nœud · repli par section · tableau ·
dictionnaire · état plié/séparé d'une struct · bascule d'aperçu · drapeau
« exécute » d'un custom · commentaire libre · **cadre** · **désactivé**.

⚠️ Deux précisions qui changent la forme de la liste :

- **`cadre` y entre comme RELATION**, pas seulement comme rectangle (§ 9.2) : il
  lui faut un rectangle, un titre, une teinte, un repli **et la liste de ses
  membres** ;
- **`alive` n'est PAS « désactivé »**. `alive` marque la **suppression** et coupe
  les liens ; un nœud désactivé **reste branché** et le fil le traverse en
  pointillé. Il faut un **second booléen**, pas un détournement du premier
  sinon éteindre un nœud débrancherait ses voisins, résultat plausible et faux.

---

## 17. ✅ FERMÉ : l'écart avec `NkMatGraphCheck`, le dernier consommateur non lu

> C'était le **dernier trou déclaré** de ce chantier, et le seul endroit où cette
> spécification pouvait décrire autre chose que ce qui existe. Le § 15 point 2
> disait : *« je n'ai toujours pas lu les CONSOMMATEURS, qui portent peut-être
> déjà des conventions pour une partie de ces onze »*. **Ils en portent : et ils
> en contredisent huit.**

**Protocole (2026-08-23)** : lecture intégrale de
`Applications/NkMatGraphCheck/src/main.cpp` (**5 820 lignes**, ~120 cas), plus
les deux en-têtes qu'il consomme
`NKRenderer/Materials/Graph/NkMatGraphTypes.h` et `NkMatGraphCompile.h` dans
l'arbre `Nkentseu-matgraph`, en **lecture seule**. Chaque affirmation ci-dessous
cite le cas ou la déclaration qui la fonde. **Aucune ligne de leur code n'a été
touchée.**

⚠️ **Correction, et elle porte sur ce paragraphe lui-même.** Le message du commit
`206b3a2b` annonce *« § 17 : 148 lignes »*. **C'était faux d'un facteur 2,3**
le nombre avait été écrit de mémoire, pas compté. C'est exactement le *« nombre
plausible qui se recopie dans un rapport, puis dans une ROADMAP, puis dans une
décision »* que le banc voisin passe ses nuits à traquer.

📌 **Et la première correction est tombée dans le piège suivant** : j'ai réécrit
le compte mesuré (343) **dans le paragraphe qu'il compte**, ce qui l'a fait
passer à 350 dans le même geste. **Un document ne peut pas porter sa propre
taille.** Le chiffre est donc retiré, pas corrigé : et la règle qui reste est la
seule utile : **aucun compte non mesuré dans un message de commit, et aucun
compte auto-référent dans un document.**

⚠️ **Ce que cette lecture ne prouve pas** : ce banc mesure des **structures de
données** et du **texte de shader**. Il n'a ni GPU ni fenêtre, et il le déclare en
tête. Il ne peut donc rien dire des § 4 (palette), § 12.2 (dézoom), § 10 (fils),
§ 11.4 (survol / sélection) : **et son silence n'y est pas un avis.**

---

### 17.1 ✅ Ce que le code PORTE : la spécification dit vrai

| § | la règle | ce qui la porte |
|---|---|---|
| **12.1** | la recherche de nœud est **filtrée par le type de la prise d'origine** | ✅ **portée en entier**, par deux fonctions : `NkMatNoeudsPourPrise(reg, g, type, …)` et `NkMatNoeudsPourPriseDe(reg, g, cleNoeud, prise, …)`. Ce n'était pas une supposition de dessin : *« dans Blender, le menu de `Base Color` et celui de `Roughness` n'ont pas le même contenu »* est **la demande de Rodolf du 22/08**, et elle est implantée |
| **11.5** | les conversions sont **DIRIGÉES** `réel → couleur` existe, `couleur → réel` n'existe pas | ✅ **mesurée dans les deux sens** (`types/conversion-dirigee`) et **jusque dans le menu** (`biblio/menu-asymetrique-couleur-reel`). Le code va plus loin que ma justification : *« luminance ? moyenne ? canal rouge ? trois réponses plausibles, donc aucune par défaut »* |
| **7.4** | le séparateur : `Couleur` et `Alpha` **se distinguent par le typage**, sans règle spéciale | ✅ **mesuré, pas supposé** : `Image Texture` figure dans le menu **couleur** par `color` et dans le menu **réel** par `alpha`. *« C'est le meilleur genre de solution, celle qui n'ajoute rien »* était juste |
| **7.3** | un **second** nœud de sortie est une **ERREUR**, pas un avertissement | ✅ `NkMatGraphError::MultipleOutput` (`graphe/deux-sorties-refusees`), et le retrait du second **rend** le graphe valide |
| **11.6** | **le graphe invalide doit rester dessinable** | ✅ **le point le mieux tenu du code.** `validation/cycle-par-le-fichier` exige explicitement les deux liens chargés : *« l'invalide doit être REPRÉSENTABLE **et** DÉTECTÉ »*. Six diagnostics de lien distincts existent (`Cycle`, `LinkDirection`, `LinkTypeMismatch`, `LinkUnknownNode`, `LinkSocketOutOfRange`, `LinkDuplicateTarget`) |
| **8.3** | 🔴 « **les liens sont conservés et redessinés** » : que j'avais marquée *la règle la plus importante du paragraphe* | ✅ **portée ET mesurée** : `groupe/coeur-accepte-type-runtime` vérifie qu'un nœud d'un type inconnu se relie **dans les deux sens**, garde ses prises, **traverse le fichier mot pour mot** et **prend son rang dans le tri topologique** |
| **7.6** | le groupe : définition + instances, interface déduite, récursion refusée | ✅ porté, et **au-delà** : voir § 17.4 |
| **3.3** | une entrée branchée **perd son champ de saisie** | ✅ compatible, **avec une précision que le code rend obligatoire** : le modèle **garde** le défaut sous le lien. Le graphe d'essai du regroupement pose exprès un défaut sur une prise **câblée** (`m1.b`), avec sa raison : *« il sert dès qu'on débranche »*. ⚠️ **Le dessin CACHE le champ, il ne l'efface pas.** Cette phrase manquait au § 3.3 |

---

### 17.2 ❌ Ce que le code CONTREDIT : huit points, et deux touchent une planche

> **C'est la partie qui justifiait de ne pas cocher ce trou.**

#### C1 · 🔴 « chaque arrêt du `ColorRamp` est une prise » : **FAUX**

`kColorRamp` a **exactement deux prises** : `fac` en entrée, `color` en sortie.
Les arrêts vivent dans **une propriété**, `NK_MPROP_STOPS`, charge utile de
**4 N réels** (position, r, v, b). Idem pour `Float Curve` : `kFloatCurve` =
`fac`, `value` en entrée, `value` en sortie : les points sont dans
`NK_MPROP_POINTS`, **2 réels par point**.

> **Un arrêt n'est PAS branchable.**

⚠️ **Ça périme une affirmation de ce document ET un dessin.** Le § 7.5 écrit
*« chaque arrêt est une prise (déjà dans `planche_01`) : sa position **et** sa
couleur sont pilotables »*, et le § 5.4 s'y adosse explicitement (*« Même choix
que le `ColorRamp` de `planche_01`, où chaque arrêt est une prise »*).
**`planche_01_noeuds.svg` dessine un nœud que ce modèle ne permet pas.**

📌 **Et la conséquence est plus grande que le dessin** : si les arrêts sont une
propriété, **la barre de dégradé est le SEUL moyen de les éditer**. Le § 7.5 la
décrivait comme un confort (*« l'éditeur EST le nœud »*) ; **c'est en réalité une
nécessité**, et son absence rendrait le nœud inutilisable.

#### C2 · le plafond des charges variables est **32**, pas « au-delà de 8 »

`NK_RAMP_ARRETS_MAX = 32` et `NK_CURVE_POINTS_MAX = 32`, et le refus **dit le
compte** : *« 33 demandées, plafond 32 »* (`colorramp/refus-nommes-et-distincts`,
`courbe/refus-nommes-et-distincts`).

Mon **8** reste défendable : c'est un seuil d'**affichage**, pas de modèle. Mais
le § 5.4 illustre le repli par *« … et 492 autres »* sur un tableau de 500, et
**500 est impossible ici**. ✅ **Ce qu'il faut écrire à la place** : le nœud à
charge variable **affiche son plafond** (`28 / 32 arrêts`), parce que le refus,
lui, le dit déjà.

#### C3 · 🔴 le nœud indisponible « **présent dans la bibliothèque** » : le code fait l'INVERSE

Le § 8.4 tranche : *« dans la bibliothèque : **présent**, en 50 % d'opacité, avec
sa raison en seconde ligne. **Présent, parce qu'un nœud absent se cherche
indéfiniment ; un nœud refusé se comprend une fois.** »*

**Mesuré** : `NkMatAddNode(gReg, g, NK_MN_OBJECT_INFO)` rend `NK_NODE_INVALID`,
le prototype **n'est pas dans le registre**, et **le menu interroge le même
registre** (`groupe/catalogue-materiau-ferme` le mesure pour les quatre types de
prise). Un nœud indisponible est donc **absent de TOUS les menus**.

⚠️ **Et la table existe pourtant** : `detail::kIndisponibles[]`, avec
`{cle, pourquoiPas}` et `kIndisponiblesCount`. **Mais elle est dans
`namespace detail`, et le seul accès public est
`NkMatPourquoiIndisponible(cle)` une recherche PAR CLÉ, pas une énumération.**

> 📌 **Conclusion nette : la bibliothèque du § 8.4 n'est pas constructible avec
> l'API publique d'aujourd'hui.** Il manque exactement deux fonctions,
> `NkMatIndisponibleCount()` / `NkMatIndisponibleAt(i)`, du même dessin que
> `NkMatAttributCount()` / `NkMatAttributAt(i)` qui existent quinze lignes plus
> haut. **C'est le seul point de cet écart qui demande une ligne de code, et il
> est minuscule.** ⚠️ **Je ne l'écris pas : ce n'est pas mon dépôt.**

#### C4 · les **exemples** du § 8.4 n'existent pas, et la raison est d'une autre famille

Le § 8.4 nomme `Light Path`, `Raycast`, `Ambient Occlusion`, `Curves Info`,
`Particle Info`, et fait écrire dans le nœud la raison **`ce moteur rastérise`**.

**Aucun de ces cinq n'existe.** Le seul indisponible réel est `mat.info_objet`,
et sa raison est tout autre :

> *« aucune donnée PAR OBJET n'atteint le fragment : le shader engendré ne dispose
> que du bloc caméra et des paramètres exposés : ni matrice de modèle, ni index,
> ni couleur, ni graine d'objet. Le nœud attend un bloc uniforme par objet ;
> **il n'est pas refusé par principe**. »*

✅ **L'ÉTAT est bon : la spécification l'avait inventé et il existe.** ❌ **Mais
la raison ne s'écrit pas dans la spécification : elle vient du code**, elle est
longue, et elle porte une phrase que mon dessin doit savoir afficher : *« il n'est
pas refusé par principe »*, qui est exactement ce que le § 8.4 voulait dire par
*« un nœud refusé se comprend une fois »*. **La rangée de raison doit donc être
multiligne**, pas la ligne unique que le § 8.4 dessine.

#### C5 · l'indisponible n'est pas un état **local** : il rend le document **incompilable**

Le § 8.4 le pose comme un état de nœud (*« corps hachuré, en-tête à 50 %, prises
intactes et fils conservés »*) : ce qui reste vrai au dessin. **Mais
`rang4/object-info-indisponible-avec-sa-raison` mesure autre chose** : un graphe
qui le porte est **refusé en entier**, et `r.source` est **vide**.

> ⚠️ **Un nœud gris quelque part rend TOUT le matériau non compilable, et ma
> spécification ne le dit nulle part.** Il faut un signal **au niveau du graphe**
> : pas seulement du nœud, , sans quoi l'utilisateur voit un nœud grisé, croit
> avoir perdu une fonctionnalité locale, et ne comprend pas pourquoi rien ne rend.

#### C6 · mes trois niveaux de connaissance sont une **échelle** ; le code en fait **deux axes**

Le § 8.1 range A (déclaré) / B (prises sans types) / C (inconnu) sur une seule
ligne graduée. Le code a **deux mécanismes orthogonaux** :

| axe | code | cas |
|---|---|---|
| le **type de NŒUD** est inconnu | `NkMatGraphError::UnknownNodeType`, avec `&coupable` (l'identifiant) **et** `&quoi` (le nom du type) | `groupe/refus-du-type-inconnu-situe` |
| le **type d'une PRISE** est inconnu | `NkGraphIssue::SocketUnknownType`, **par prise**, avec son nom en détail | `validation/types-inconnus-par-fichier` |

❌ **Ils se combinent librement, et le cas dominant est le pire pour mon dessin :
un nœud de type inconnu entre avec des prises PARFAITEMENT TYPÉES** (le `sock` du
fichier porte un `typeId` que le registre connaît). **La maquette du § 8.3 dessine
toutes les prises en `?` gris : c'est faux dans ce cas-là**, et ça jette une
information qu'on a.

✅ **La règle correcte** : l'en-tête rayé dit *« je ne connais pas ce nœud »* ;
**chaque prise garde sa couleur si son type est connu**, et ne passe en `?` gris
que si `SocketUnknownType` la vise. **Deux signaux indépendants, deux causes
indépendantes.**

#### C7 · 🔴 il existe un **second puits**, et il n'est pas unique

`NK_MN_OUTPUT_VALUE` libellé `Named Output`, `kOutputValue` = deux entrées
(`value` réel, `color` couleur). Ce nœud :

- **n'est pas unique** : on en pose autant qu'on veut (`sortie/plusieurs-et-graphes-sans-sortie` en monte deux) ;
- porte un **nom public éditable**, validé (`2 mots` est refusé : *« nom absent ou invalide »*), **et unique dans le graphe** (*« deux sorties portent le nom »*) ;
- porte un **étage obligatoire SANS DÉFAUT** : l'absence est refusée, parce que *« se replier sur (a) transformerait silencieusement une sortie voulue par pixel en constante calculée une seule fois »* ;
- **une seule de ses deux entrées doit être branchée** (`aucune source` et `DEUX sources` sont deux refus distincts) ;
- et **selon son étage, il change ce que le graphe accepte en AMONT**, à distance et par contagion.

❌ **Le § 7 n'a que « 3 · puits », décrit comme unique, en-tête orange, corps 20 %
plus large.** Appliquées à `Named Output`, ces trois exceptions sont fausses : un
graphe à cinq sorties nommées aurait cinq en-têtes orange et cinq nœuds
surdimensionnés, et **l'argument même de l'exception : *« il est unique par graphe
et il en est la fin »* : tombe.**

> ✅ **À écrire : une quinzième forme, `puits nommé`.** Côté droit vide comme le
> puits, mais **en-tête ordinaire**, largeur ordinaire, **et un champ de nom en
> première rangée**. L'orange et la largeur restent réservés au `Material Output`,
> qui, lui, est bien unique.

#### C8 · « le cadre n'a **aucun effet sur le graphe** : il décore », faux dès qu'il déplace

Le tableau du § 7.6 oppose cadre et groupe par *« effet sur le graphe : **aucun**
il décore »*. Mais le § 9.2 décide que **déplacer un cadre emporte ses
membres**, et la forme canonique du contrôle de regroupement (`DecritNoeud`)
porte **`x` et `y`** : l'aller-retour grouper/dégrouper les exige **identiques**.

> **Un cadre qui déplace ses membres modifie des champs sérialisés. Il n'est pas
> décoratif : il est le seul objet d'interface qui écrit dans le modèle sans
> qu'on ait touché un nœud.** À corriger dans le tableau : et c'est un argument
> de plus pour l'appartenance par **lien explicite** (§ 9.2), déjà décidée.

---

### 17.3 🔇 Ce dont le code NE DIT RIEN : et la preuve exécutable du § 16.5

#### La liste complète des champs du modèle, écrite dans un contrôle qui tourne

`FormeCanonique()` / `DecritNoeud()` du banc énumèrent **tout ce qui définit un
nœud** pour le critère d'acceptation de R9 :

```
type · libellé · x · y · prises (nom, type, sens, valeur par défaut) · propriétés
```

**Rien d'autre.** Ni largeur, ni repli, ni repli de section, ni plié/séparé, ni
bascule d'aperçu, ni commentaire, ni cadre, ni désactivé, ni tableau, ni
dictionnaire. Vérifié aussi par relevé sur les deux en-têtes : **zéro occurrence**
de ces notions comme champ (les seules occurrences des mots sont de la prose sur
autre chose : *« repli »* y signifie **valeur de secours**, *« cadre »* y désigne
le **cadre cotangent**).

> ✅ **C'est la confirmation exécutable du § 16.5, et elle vaut mieux qu'un
> relevé** : les onze notions sans foyer **n'en ont toujours pas**, et cette fois
> c'est un contrôle vert qui le dit.

📌 **Et il y a un point de raccrochage à nommer au chantier du graphe de
matériaux** : le jour où une notion d'interface entre dans `NkNode`,
**`DecritNoeud` devra être mis à jour, sinon le contrôle d'aller-retour devient
aveugle à sa perte** : un champ absent du descripteur est un champ dont la
disparition ne fait pas rougir le contrôle. C'est exactement la famille de piège
que ce banc documente sous *« il manquait la matière »*.

#### Les trois manques qui touchent le dessin de plein fouet

`NkMatNodeProto` est **`{ key, label, sockets, socketCount, parPixel }`**. Rien
de plus. Confronté au § 8.2, qui liste ce qu'une déclaration doit fournir :

| § 8.2 | dans le prototype | conséquence pour le dessin |
|---|---|---|
| 1 · nom affiché **et catégorie** | `key` + `label` ❌ **aucune catégorie** | 🔴 **le manque le plus lourd.** Le § 2.1 fait de la **couleur d'en-tête = catégorie** la seule information qui survit au dézoom 25 % (§ 12.2), et c'est l'argument qui a fait **refuser** que le cadre teinte ses nœuds (§ 9.2, option A). **Cette couleur n'a aujourd'hui aucune source de vérité.** Tout le raisonnement du § 9.2 repose sur un champ qui n'existe pas |
| 2 · **s'il exécute** | ❌ absent | le filet orange / pétrole n'a pas de champ. Vrai **par construction** dans un graphe de matériau (aucun type d'exécution parmi `real, vector, color, shader, ramp, curve`), donc la § 6.4 tient : mais le § 8.2 exige que ce soit **une déclaration, pas une inférence**, et il n'y a rien à déclarer |
| 3 · prises : nom, type, sens | ✅ porté par `NkMatSocketDecl` | |
| 3 · **valeur par défaut** de l'entrée | ❌ pas dans le prototype : elle vit sur la **prise du nœud instancié** | ✅ **et le code a raison contre moi.** `variable/le-defaut-est-celui-de-la-prise` mesure que le défaut d'un paramètre exposé **EST** celui de la prise, *« jamais une seconde valeur rangée à côté »*, parce que *« deux sources pour une même chose divergent, et c'est alors l'éditeur qui montre l'une pendant que le moteur envoie l'autre »*. **Adopter la position du code, corriger le § 8.2** |
| 4 · **texte d'aide** | ❌ absent | ma règle *« sans aide, le `?` n'est pas dessiné du tout »* **tient** : et aujourd'hui elle vide l'en-tête de tous les nœuds |
| 5 · pictogramme, largeur préférée, sections de repli | ❌ absents | déclarés facultatifs, ils le restent |

#### L'espace colorimétrique : mon avertissement du § 6.2 est **inapplicable**

Le § 6.2 fait de l'espace colorimétrique *« le seul champ qui change
silencieusement le rendu »*, l'écrit **en toutes lettres** sur le nœud, et bâtit
sur lui **l'état « avertissement » tout entier** (§ 11.2 : *« il manque, et le
§ 6.2 le prouve »*).

❌ **`Image Texture` n'a qu'une propriété de fichier : `NK_MPROP_IMAGE`, le
chemin.** Pas d'espace colorimétrique, pas de taille, pas de format. **Ma « carte
d'identité » `2048 × 2048 · RVBA8 · sRVB` n'a de donnée que pour le chemin, et
mon déclencheur d'avertissement n'existe pas.**

⚠️ **Mais le code met à cette place exacte une propriété de la même famille, et
elle est le modèle à suivre** : `NK_MPROP_NORMAL_CONV` (`opengl` / `directx`),
avec trois propriétés que l'espace colorimétrique devrait copier mot pour mot
c'est **une donnée de provenance du fichier**, elle se convertit **à l'import et
jamais dans le shader** (`normalmap/convention-ne-change-pas-le-shader` exige les
deux sources **identiques au caractère près**), et **un mot inconnu est refusé en
le nommant**.

> 📌 **Ce que j'en retiens contre moi** : le § 6.2 a inventé un champ et lui a
> accroché un état. La convention de normales prouve que le champ **aurait** sa
> place et **quelle forme** il prendrait : mais **l'état « avertissement » du
> § 11.2 n'a, aujourd'hui, aucun déclencheur réel.** Il ne faut pas le coder
> avant que la propriété existe.

#### Ce que le banc ne peut pas dire, et il le dit lui-même

Aperçu, vignette, bascule globale (§ 6.1, § 6.3, § 6.5) : **rien**, et c'est
normal : *« AUCUN GPU, AUCUNE FENÊTRE »* est la première phrase du fichier. ✅ **Un
banc qui déclare ce qu'il ne sait pas faire est exactement le dessin du témoin
d'instrument** que la Règle Zéro impose aux planches. Son silence n'est pas un
avis.

⚠️ **Une donnée qu'il porte quand même pour le § 6.3** : le nombre de textures
d'un graphe est **borné** (`renderer::NK_MATBIND_GRAPH_SLOT_COUNT`), et le refus
dit *« ce graphe demande N textures, le plafond est M »*. Ma ligne d'identité
proposée : *« `4 textures · 12 nœuds` »*, doit donc s'écrire **`4 / M
textures`** : le plafond est une information que l'auteur cherchera, et elle
existe déjà.

---

### 17.4 ✅ Ce que le code porte et que la spécification n'avait PAS : quatorze règles

> **C'est la moitié utile de l'exercice.** Chacune est une règle de dessin qui
> manquait, et plusieurs sont écrites **dans le code lui-même**, en français, par
> l'auteur du module.

| # | ce que le code impose | où c'est écrit |
|---|---|---|
| **N1** | 🔴 **la rangée SANS point de connexion.** `NkMatSocketDecl::constanteSeulement` : certaines entrées alimentent l'**état du pipeline** et ne peuvent pas varier par pixel. **Le code écrit lui-même la règle de dessin** : *« l'interface doit NE PAS AFFICHER le point de connexion, plutôt qu'ouvrir un menu vide : un menu vide laisse croire à une panne, une prise sans point dit “ce paramètre est une constante”, ce qui est la vérité »* | `NkMatSocketDecl`, `biblio/prise-constante-seulement`. ⚠️ **Aucun prototype ne l'emploie encore, et le banc le dit.** → **douzième micro-élément du § 2.4** |
| **N2** | **`parPixel` et sa CONTAGION** : une sortie « par matériau » refuse toute source par pixel **à distance** (mesuré à **deux nœuds d'écart**), et le refus **nomme le nœud coupable**. Le même `Mapping` est accepté ou refusé **selon son amont** | `sortie/refus-par-pixel-a-deux-noeuds-en-nommant`, `sortie/mappage-par-contagion-seulement`. → **aucun de mes onze états ne sait montrer une CHAÎNE fautive** ; il faudra surligner un chemin, pas un nœud |
| **N3** | 🔴 **prise CÂBLÉE *et* EXPOSÉE = refus nommé.** Et le code dit **pourquoi c'est une commande au dessin** : *« Chez Blender le problème ne se pose pas parce que brancher un lien FAIT DISPARAÎTRE le widget : l'interface rend l'état impossible. **Nous n'avons pas d'interface**, c'est donc la validation qui doit le rendre impossible. »* | `variable/prise-connectee-et-exposee-refusee`. → **un état de rangée « en conflit » absent de ma spécification**, et à montrer **au branchement**, pas à la compilation |
| **N4** | **nommer un groupe a QUATRE refus distincts** : `NomVide`, `SansPrise`, `DejaEnregistre`, et **`DejaStatique`**, un groupe ne peut pas **éclipser** un nœud du catalogue, *« un catalogue où le dernier inscrit gagne est un catalogue dont on ne peut plus prédire le contenu »* (Rodolf, 22/08) | `groupe/refus-d-eclipse-nomme`. → **§ 12.5 : « grouper en sous-graphe » n'est pas une entrée de menu simple, c'est un geste qui ouvre une saisie de nom REFUSABLE**, avec quatre messages |
| **N5** | la **récursion est refusée À L'INSERTION**, pas seulement à l'aplatissement : *« à ce moment-là l'utilisateur sait ce qu'il vient de faire ; à l'aplatissement, l'erreur sort loin de sa cause »*, **et les deux filets restent**, parce qu'un graphe peut arriver **par un fichier**. Mesuré jusqu'à **trois maillons** (`A→B→C`, puis `C→A` refusé) | `groupe/recursion-refusee-aux-deux-portes`. → le message se dessine **au dépôt de l'instance** |
| **N6** | 🔴 **le registre de prototypes est PAR DOCUMENT** (`NkMatRegistreProtos`, depuis le 23/08). Deux documents ouverts **ne voient pas** leurs groupes, **peuvent employer le même nom**, et fermer l'un n'abîme pas l'autre | `groupe/deux-documents-ne-voient-pas-leurs-groupes`. → **un groupe n'est PAS global.** La bibliothèque et le fil d'Ariane (§ 12.3) sont **par document**, et ma § 7.6 ne le dit nulle part |
| **N7** | **le pont sous-graphe → prototype INVERSE le sens des prises** : `graph.entree` porte des prises de **sortie** (il alimente l'intérieur) qui deviennent des **entrées** sur le prototype | `groupe/pont-interface-deduite-du-sous-graphe`. ✅ Ma § 7.6 dit *« les prises du groupe se voient DE L'INTÉRIEUR »* : **c'est vrai, et l'inversion en est la conséquence non écrite** |
| **N8** | un groupe **hérite** du `parPixel` de son contenu, **côté sûr en cas de doute** (un groupe imbriqué non résolu est déclaré par pixel), parce que *« parPixel faux à tort accepte une valeur qui change à chaque pixel en la faisant passer pour celle du matériau : faux, PLAUSIBLE, jamais signalé »* | `groupe/pont-par-pixel-conservateur` |
| **N9** | ⚠️ **piège d'affichage direct sur le § 12.1** : `NkMatNoeudsPourPrise` rend **le compte VRAI** même quand elle a écrit moins que `maxOut` (`if (out && n < maxOut) out[n] = p;` puis `++n`). Un panneau qui afficherait « N nœuds » et itérerait sur le tampon **annoncerait plus qu'il ne montre** | le banc note que le tampon *« l'a été [dépassé] à 17 »* et se dimensionne désormais sur le nombre de prototypes. → **à écrire dans le § 12.1** |
| **N10** | 🔴 **le menu rend des PROTOTYPES, pas des couples (prototype, prise).** `Image Texture` est **la même entrée** dans le menu couleur (par `color`) et dans le menu réel (par `alpha`) | `biblio/menu-asymetrique-couleur-reel`. → **le § 5.6 point 3 : *« le nœud choisi s'insère entre les deux et les deux liens se font »*, ne sait pas QUELLE prise brancher.** Manque direct, et il touche le pivot du § 5.6 |
| **N11** | **les types n'ont pas de libellé** : `TypeName()` rend la **clé** (`mat.couleur`, `mat.reel`). Seul le *prototype* a un `label` | → le § 12.1 veut le filtre **« en toutes lettres »** (`qui acceptent [1.0] tableau de réels`). Il n'y a que des clés : **écrire `qui acceptent mat.couleur` serait laid et technique.** Il manque un libellé par type |
| **N12** | ⚠️ **`t.ramp` et `t.curve` ne sont JAMAIS des types de prise** : ils servent à typer une **propriété** (`NkValueText(t.ramp, "image.png")`) | → **règle à ajouter au § 4 : la couleur de type ne se lit que sur les PRISES, jamais sur les propriétés.** Sinon un chemin d'image se peindrait de la couleur « rampe » |
| **N13** | **deux régimes de diagnostic, et ma § 11.1 suppose partout le second** : `NkMatValidate` rend **UN** coupable (`&coupable`, `&quoi`) et `NkMatCompileResult::error` est **une seule chaîne** ; `Validate(diags)` du cœur rend **une liste** | → *« la raison est écrite DANS le nœud, en pied »* (§ 11.1) n'est vrai que pour les diagnostics du cœur. **La couche matériau refuse au premier fautif** : l'éditeur ne peut pas peindre tous les nœuds en erreur d'un coup |
| **N14** | ⚠️ pour le **cycle**, le diagnostic ne dit **pas quels fils** `NkGraphIssue::Cycle` rend un diagnostic et un détail | → ma § 11.6 veut *« les fils du cycle passent en `#E4443C`, tous ensemble »*. **Il faut retrouver la boucle soi-même**, coût que ma spécification ne chiffrait pas |

⚠️ **Et un piège d'API à écrire noir sur blanc avant le codage** :
**`Accepts(destination, source)`**, dans cet ordre. Le code le montre deux fois
`g.Accepts(t.color, t.real)` signifie **réel → couleur**. Inversé, tout le § 11.5
(compatible / convertible / incompatible) se dessinerait **à l'envers**, et le
résultat serait parfaitement plausible.

📌 **Une nuance sur le § 11.5, mesurée** : le modèle n'expose **qu'un booléen**.
« Compatible » et « convertible » **ne se distinguent pas par une fonction**
il faut les calculer : *compatible* = `dst == src`, *convertible* =
`dst != src && Accepts(dst, src)`. **C'est déductible, pas absent** : mais c'est à
l'éditeur de le faire, et ma § 11.5 laissait croire que le modèle rendait trois
états.

---

### 17.5 Trois points du § 13 que cette lecture ferme ou déplace

| # | question | ce que la mesure en dit |
|---|---|---|
| **1** | **largeur du nœud** : fixe, adaptative ou redimensionnable ? | ⚠️ **toujours ouverte, mais son coût est maintenant chiffré** : `DecritNoeud` porte `x` et `y` et **pas de largeur**, et l'aller-retour du regroupement exige l'identité. **Une largeur libre ne survivrait à rien aujourd'hui**, exactement comme ce document l'annonçait |
| **2** | **séparer une struct casse-t-il le lien existant ?** | ✅ **SANS OBJET côté matériau.** Le modèle n'a pas d'état « séparé » : il a **deux nœuds**, `Separate XYZ` et `Combine XYZ`. Séparer, c'est **poser un nœud**, ce qui ne casse aucun lien. 🔴 **À reposer seulement si le blueprint apporte un vrai séparateur d'affichage**, et alors ce sera une question neuve, pas celle-ci |
| **9.1bis 🟡** | *« le catalogue dit le puits unique ; un fichier importé peut en apporter plusieurs, dont un seul actif : je ne tranche pas si le modèle l'autorise »* | ✅ **FERMÉ.** Le modèle **représente** les deux (le fichier charge, le tri passe) et **les refuse** (`MultipleOutput`). **Il n'y a AUCUNE notion de puits actif.** Mon *« c'est le puits ACTIF qui porte un signal positif »* est sans objet : et le **quatrième gris** est évité, mais pour une autre raison que celle que j'écrivais : il n'y a rien à griser, il y a une erreur à montrer |

---

### 17.6 📌 Ce que cette lecture m'apprend sur ce document

**Quatre des huit contradictions ont la même forme, et il faut la nommer :
j'ai spécifié un dessin à partir d'un EXEMPLE que je n'avais pas vérifié.**

- les arrêts-prises du `ColorRamp` (C1) viennent de **ma propre planche 01** ;
- le tableau de 500 (C2) vient d'une phrase du catalogue, pas d'un modèle ;
- les cinq nœuds à tracé de rayons (C4) viennent du catalogue, et **aucun
  n'existe** ;
- l'espace colorimétrique (§ 17.3) est un champ que **j'ai inventé** pour
  justifier un état.

> ⚠️ **C'est la même famille que les pièges de la nuit du 22 au 23 : la
> connaissance existe, mais pas là où je l'ai cherchée.** Ici je ne l'ai pas
> cherchée du tout : j'ai lu le catalogue, qui décrit **une intention**, et pas le
> code, qui décrit **ce qui est**. Le catalogue est un bon document ; ce n'en est
> pas un de vérité.

✅ **La règle qui en sort, et elle vaut pour la suite** : **avant d'attacher un
état visuel à un champ, vérifier que le champ existe.** Un état sans déclencheur
(le § 11.2) et une planche sans modèle (la 01) coûtent tous les deux la même
chose : ils se codent, et ils ne peuvent pas marcher.


---

## 18. Les types COMPOSÉS : 🟡 **PROPOSÉ** : ce que chacun exige du système de types

**Demandé par Rodolf : énumérations, unions, structures, classes.** Cette section
ne dessine rien. Elle répond à une seule question, quatre fois : *qu'est-ce que
ce type-là exige du modèle qui n'y est pas ?*

### 18.0 Ce que le système de types EST aujourd'hui : mesuré, pas supposé

Sept faits, et ils commandent tout le reste.

| | ce que le code dit | où |
|---|---|---|
| un type | `using NkTypeId = uint32;` la valeur est **l'indice dans un tableau de noms** | `NkNodeGraph.h:49-54`, `NkNodeGraph.inl:56-64` |
| le registre | `NkVector<NkString> mTypeNames;` **un type est un NOM, et rien d'autre** | `NkNodeGraph.h:183` |
| la portée | `mTypeNames` est un membre d'instance **non statique** ; le document tient `NkVector<NkNodeGraph> mGraphs` → **un registre par graphe** | `NkNodeGraph.h:183`, `NkGraphDocument.h:129` |
| l'accord entre graphes | **par NOM, jamais par identifiant** : *« le numéro 1 peut désigner "flux" ici et "maillage" là »* | `NkGraphDocument.inl:72-80` |
| un socket | `name` + `type` + `dir` **trois champs**, aucun sous-champ, aucun chemin | `NkNodeGraph.h:66-70` |
| la compatibilité | `Accepts()` : **égalité d'identifiant, OU** une arête explicite dans une table de conversions **dirigée** | `NkNodeGraph.inl:87-98` |
| les valeurs | **il n'y en a aucune.** Ni variant, ni défaut, ni directive de valeur au fichier | `NkNodeGraph.h:66-85`, `NkNodeGraphIO.inl:13-19` |

> 🔴 **Le registre est PLAT, et c'est le mur unique.** Un type est une chaîne
> indexée ; une chaîne ne peut pas désigner une autre entrée du registre. Aucun
> des quatre types demandés n'est représentable tant qu'**un type ne peut pas
> porter de charge utile** : les cas d'une énumération, les champs d'une
> structure, les membres d'une union, le parent d'une classe. **C'est UN
> changement, pas quatre.**

### 18.1 L'ÉNUMÉRATION : la moins chère, et elle n'a rien de composé

Une énumération est un type **feuille** : un domaine fini de cas nommés. Elle
n'a ni champ, ni sous-prise, ni imbrication. Le branchement reste une égalité
d'identifiant, `Accepts()` fonctionne tel quel, `TopoSort` ignore la question.

**Ce qu'elle exige, et les deux manquent :**

1. **une charge utile de TYPE** : la liste ordonnée des cas. `mTypeNames` tient
   un nom ; il n'a pas de place pour une liste ;
2. **une valeur de SOCKET** : le cas choisi. Il n'existe **aucun** stockage de
   valeur dans NKGraph, pour aucun type. Ce n'est donc pas un manque propre aux
   énumérations : c'est le manque le plus général du modèle, et l'énumération
   est simplement le premier type qui le rend visible.

⚠️ **Ne pas confondre avec la liste déroulante.** Le contrôle 3 (§ 1.1, `Equal ▾`)
est un **widget**, pas un type : aujourd'hui son contenu ne peut venir que du
consommateur, parce que le graphe ne sait pas ce qu'il contient. Dessiner la
liste déroulante ne crée pas l'énumération, et l'a déjà laissé croire.

🔴 **Le piège propre à l'énumération, et il est nouveau :** l'accord entre
graphes se fait **par nom** (`NkGraphDocument.inl:72-80`). Dès qu'un type porte
une charge utile, **l'égalité des noms cesse d'impliquer l'égalité des types** :
deux graphes peuvent enregistrer `Mélange` avec des cas différents, et le
contrôle d'interface acceptera. Ce piège est commun aux quatre types ; il naît
avec le premier.

### 18.2 La STRUCTURE : la chère, et le document le savait déjà

Une structure est un type qui **en référence d'autres**, sous des noms ordonnés.
C'est le seul des quatre qui exige de la **composition**, et le seul qui touche
la **connectivité**.

**Ce qu'elle exige :**

1. **un type qui désigne d'autres types** : impossible avec un tableau de noms ;
2. **une adresse plus fine que le socket** : séparer une structure en sous-prises
   *« change la connectivité du graphe, et le fichier doit l'enregistrer »*
   (`CATALOGUE_NOEUDS.md`, *Séparer / recombiner*). La règle y est déjà écrite :
   **le nombre de LIENS possibles change → c'est de la structure, pas de
   l'affichage.**

Deux conceptions, et **elles ne sont pas équivalentes** :

| | ce que ça veut dire | ce que ça coûte |
|---|---|---|
| **(a) le nœud gagne des prises** | la liste de sockets s'allonge à la séparation | 🔴 **corrompt les liens existants** : voir ci-dessous |
| **(b) le lien porte un chemin** | `NkLink` gagne un champ *champ* | une directive de plus au fichier ; `Connect`, `TopoSort`, `Accepts` inchangés |

> 🔴 **La mesure qui tranche entre les deux, et je ne l'avais pas vue venir :**
> `NkLink` adresse ses extrémités par **INDICE** `fromSocket`, `toSocket`,
> deux `int32` (`NkNodeGraph.h:87-94`) : et la sérialisation écrit ces indices
> tels quels : `lien <id> <deNoeud> <deSock> <versNoeud> <versSock>`
> (`NkNodeGraphIO.inl:13-19`). Or `NkSocket::name` est documenté *« CLÉ stable,
> jamais un libellé »*. **L'indice n'est donc pas stable, et c'est le nom qui
> l'est** : insérer des sous-prises au milieu de la liste repointerait **en
> silence** tous les liens situés après. L'option (a) exige donc, en préalable,
> de ré-adresser les liens **par nom** : un changement du format de fichier bien
> plus large que la séparation elle-même. **L'option (b) est la moins chère, et
> pour une raison mesurée, pas par goût.**

⚠️ **La question restée ouverte** (`CATALOGUE_NOEUDS.md`) : que devient un lien
branché sur `Position` quand on sépare ? Unreal le **casse**. Sous l'option (b),
il n'a pas à être cassé : le lien sans chemin désigne la structure entière, le
lien avec chemin désigne un champ ; les deux coexistent.

### 18.3 L'UNION : représentable en ENTRÉE sans rien ajouter, pas en SORTIE

Une union est un type dont la valeur est **l'un** de n types, connu tard.

**En ENTRÉE, elle existe déjà et personne ne l'a nommée.** `Accepts()` accepte
une arête explicite par membre : `AllowConversion(membre, union)` pour chacun
suffit à faire d'une prise une union. Coût : **n déclarations, zéro code
nouveau.**

🔴 **En SORTIE, elle n'est pas représentable, et c'est structurel.** Brancher une
sortie union sur une entrée concrète est un **rétrécissement** qui ne peut être
tranché qu'à l'évaluation. Or le système n'a qu'**un seul refus de type**,
`NkLinkError::TypeMismatch`, rendu **au branchement** (`NkNodeGraph.inl:241-242`).
Il n'existe aucune notion de vérification différée, et les sept valeurs de
`NkLinkError` sont toutes des refus d'édition.

✅ **Ce qui en découle, et c'est la recommandation la moins coûteuse :** pas de
sortie union. Un nœud **discriminant** explicite : une entrée union, une sortie
par membre : rend le rétrécissement **statique**, donc vérifiable au
branchement, et ramène l'union à un type feuille plus une convention de
catalogue. **Le système de types n'a alors rien à apprendre.**

### 18.4 La CLASSE : à REFUSER comme famille de type, et voici pourquoi

Une classe, c'est quatre choses à la fois. Prises séparément, **trois sur quatre
existent déjà**, et la quatrième n'est pas une affaire de types.

| ce qu'une classe apporte | ce qu'il faut vraiment |
|---|---|
| des **champs** | c'est le § 18.2, la structure. Rien de plus |
| l'**héritage** (substituabilité) | `AllowConversion(Chien, Animal)` et la table est **DIRIGÉE**, ce qui est exactement juste : un `Chien` alimente un `Animal`, jamais l'inverse (`NkNodeGraph.h:120-123`) |
| l'**identité / le passage par référence** | la famille `ref` existe déjà comme **couleur** (glyphe `obj`). Comme il n'y a aucune valeur dans le modèle, « par référence » n'est pas encore une question que le graphe sait poser |
| les **méthodes** | **ce n'est pas un problème de système de types.** Une méthode est un **nœud** dont la première entrée est l'objet. C'est une convention de catalogue, et elle ne coûte rien au noyau |

⚠️ **Le seul vrai coût de l'héritage, et il est silencieux :** la table de
conversions est une **liste plate parcourue linéairement**, sans transitivité
(`NkNodeGraph.inl:87-98`). `Chien → Mammifère` et `Mammifère → Animal`
**n'impliquent pas** `Chien → Animal` : il faut déclarer la **fermeture
transitive** à la main, et en oublier une arête ne produit aucune erreur : juste
un branchement refusé sans raison compréhensible.

✅ **Conclusion : « classe » ne doit pas devenir une famille de type.** Elle se
décompose entièrement en trois mécanismes déjà décidés ou déjà présents. En
ajouter une cinquième famille n'achèterait rien et ajouterait un axe à
sérialiser, à comparer entre graphes et à dessiner.

### 18.5 Ce que les quatre demandent EN COMMUN : et l'ordre qui s'impose

Ils ne demandent pas quatre choses. Ils en demandent **deux**, et la seconde
commande la première.

**① UNE CHARGE UTILE PAR TYPE.** Cas d'une énumération, champs d'une structure,
membres d'une union, parent d'une classe : c'est le même manque, quatre fois.
Le tableau de noms doit devenir un registre d'**enregistrements**.

**② 🔴 LA PORTÉE DU REGISTRE : et cette décision vient AVANT le reste.** Tant
qu'un type est un nom nu, comparer les noms suffit, et
`NkGraphDocument.inl:72-80` explique très bien pourquoi c'est le bon choix
aujourd'hui. **Dès qu'un type porte une charge utile, ce raisonnement tombe :**
deux graphes peuvent enregistrer `Transform` avec des champs différents et le
contrôle d'interface les accordera. Deux issues, exclusives :

- **comparer la charge utile** et non plus le nom : le contrôle d'interface
  devient structurel, et il faut décider si l'égalité est **nominale** (même nom
  = même type, à charge égale) ou **structurelle** (mêmes champs = même type) ;
- **remonter le registre au DOCUMENT** : un seul registre, des identifiants
  partagés. ⚠️ Ce choix a déjà été écarté une fois, et pour une raison qui tient
  toujours : *« partager les identifiants rendrait la comparaison moins
  coûteuse, mais sans vérification il n'y aurait toujours rien pour refuser. »*
  Le partage ne dispense donc pas du contrôle.

**Rien ne doit être codé avant ② :** il décide où vit le registre, et les quatre
types en dépendent.

⚠️ **Et une contrainte à ne pas casser en chemin.** Le § 5 a tranché qu'*« un
tableau n'est pas un type, c'est une FORME »*, orthogonale au type contenu. Un
tableau de structures se lit donc **(forme = tableau, type = cette structure)**,
et surtout **pas** comme une structure dont les champs seraient les éléments.
Les deux axes doivent rester séparés, sinon `[1.0]` et une structure à un champ
deviennent indiscernables.

⚠️ **La sérialisation est le point de non-retour.** `type <id> <nom>` n'a que
deux jetons, et le § 16 a **MESURÉ** ce qu'un lecteur fait d'une directive qu'il
ne connaît pas : elle est **ignorée**, puis **perdue à la réécriture** ; une
directive *mal formée*, elle, **corrompt en silence**. Une définition de type
composée écrite par une version et relue par une autre **disparaîtrait sans un
mot**. Les directives des types composés doivent donc être ajoutées **avant**
que des fichiers circulent, pas après.

### 18.6 Le critère d'acceptation : mesurable, comme celui du regroupement

**Écrire → relire → réécrire doit rendre le fichier identique, octet pour
octet**, sur un document qui contient les quatre : une énumération à trois cas,
une structure à trois champs dont un branché par chemin, une union en entrée à
deux membres, et une hiérarchie à trois niveaux.

C'est bien mieux qu'un jugement : ça attrape d'un seul coup la charge utile
perdue (§ 16), les identifiants réattribués à la relecture : que
`NkNodeGraphIO.inl:226-234` promet pourtant de **respecter** : , les champs
déordonnés et la fermeture transitive incomplète. **Écrire ce contrôle avant
d'écrire les types**, pas après.


---

## 19. Les APPLICATIONS et leur mode de graphe : 🟡 **PROPOSÉ**

**Pourquoi cette section existe.** Ces planches sont une **étude** : elles servent
à voir à quoi ressembleront les éditeurs nodaux de nos applications. Mais une
étude ne dit rien tant qu'on ne sait pas, application par application, **quel
graphe elle ouvre et avec quels nœuds**. Sans ce tableau, la question se
redécouvre cinq fois : et se tranche cinq fois différemment.

⚠️ **Ce n'est pas un vœu d'architecture, c'est une décision déjà prise** :

> `Kernel/Runtime/NKGraph/ROADMAP.md:3-6` *« Décision d'architecture validée par
> Rihen le 2026-07-09. **Un seul système de graphe de nodes** pour tout
> l'écosystème : matériaux, VFX, Blueprint/Scratch, modélisation procédurale,
> anim graphs / state machines, futur rig graph. »*

Ce paragraphe ne fait qu'en tirer les conséquences, une par application.

### 19.1 Les TROIS modes, et le critère qui les sépare

La planche 08 a posé le critère. Il ne se discute pas, il se vérifie :

> **un domaine a besoin de fils d'exécution si, et seulement si, son résultat
> dépend de l'ORDRE et des EFFETS DE BORD.**

| mode | ce que porte un arc | ce qui l'ordonne | acyclique ? |
|---|---|---|---|
| **FLOT** (pur) | une **valeur** | le tri topologique le déduit : rien à énoncer | ✅ **oui, nécessairement** |
| **EXÉCUTION** | un **passage de relais** | l'auteur l'écrit, arc par arc | ❌ **non** : une boucle est légitime |
| **ÉTATS** | une **transition conditionnelle** | rien : il n'y a pas d'ordre, il y a un état COURANT | ❌ **non** : A ⇄ B est le cas normal |

⚠️ **Le mode ÉTATS est une troisième famille, pas une variante des deux autres.**
Ses arcs ne transportent rien et ne déclenchent rien : ils portent une
**condition** et une **durée de fondu**. Le ranger dans « exécution » serait une
erreur coûteuse : un graphe d'états ne « s'exécute » pas de gauche à droite : il
**est** dans un état, et il y reste.

### 19.2 Le tableau : cinq applications, ce qu'elles ouvrent

| application | mode(s) | domaine du graphe | nœuds qui lui sont propres | état réel |
|---|---|---|---|---|
| **NKCraft** | **FLOT** ×2 (deux bibliothèques, un seul canevas) | ① modélisation par opérations · ② matériaux | ① `Cube`, `Extruder`, `Chanfrein`, `Nombre`, `Résultat` fil **maillage** cyan, fil **nombre** vert · ② les 26 nœuds de matériau du catalogue | 52 795 lignes qui tournent ; **le graphe reste à écrire** |
| **NkAnima** | **FLOT**, et la machine à états est **un NŒUD** dedans (§ 19.9) | pose d'animation, et machine à états qui la choisit | **AnimGraph** (flot, type *pose*) : `Blend Poses by Bool`, `Layered Blend per Bone`, `State Machine`, `Output Pose` (final, non supprimable) · **sous-graphe d'états** : les états eux-mêmes, `Entry` non supprimable | runtime **livré** (`NkAnimStateMachine`, `NkBlendTree1D/2D`) ; **éditeur = embryon**, AnimGraph = 0 ligne |
| **NKScena** | ✅ **PAS nodale** (tranché 23/08) : une ligne de temps à pistes dont les marqueurs entrent dans un graphe d'EXÉCUTION (§ 19.8) | ✅ **la mise en scène cinématographique** (Rodolf, 23/08) : plans, caméras, déclenchements, enchaînements | ce qui existe n'est pas nodal : `NkSequence`, `NkTrack`, `NkCameraShot`, `NkMarker` des **pistes**, pas des nœuds | `Applications/NKScena/` **n'existe pas**. `NkSequencer.h` = 416 lignes, **0 `.cpp`, 0 consommateur** |
| **Nogee** | **FLOT** (matériaux) **+ EXÉCUTION** (Blueprint) | ① matériaux → NkSL · ② logique gameplay / ECS · ③ VFX | ① Material Output, non supprimable · ② `EventBeginPlay`, `EventCustom`, `PrintString`, `SwitchInt`, `AddFloat`, `Raycast`, `SpawnActor`, familles *Events · FlowControl · Math · Physics · Structs* · ③ Bruit de Perlin, Courbe, Collision, Force, Attribut de particule | coquille ; **`NkBlueprint.h` porte un vrai interpréteur, ~15 nœuds : et zéro consommateur** |
| **PV3DE** | **ÉTATS**, s'il en ouvre un un jour | état clinique / émotion | aucun nœud écrit ; ce qui existe est une FSM **codée en dur** `EmotionState` (9 états), `NkEmotionTransition`, fondu 500 ms | **le plus abouti en code** (8 210 lignes, l'UI médicale s'affiche) ; **aucune trace de graphe nodal**, et PV3DE n'est dans aucune liste de consommateurs de NKGraph |

📌 **Ce que ce tableau permet de dire, et qui manquait :** *« NkAnima ouvre
l'éditeur en mode FLOT avec la bibliothèque de pose, et son nœud `State Machine`
ouvre un sous-graphe en mode ÉTATS »* : au lieu de le redécouvrir cinq fois.

### 19.3 Trois choses que ce tableau fait apparaître, et qu'aucune planche ne montrait

**① ❌ ~~LE MODE ÉTATS EST IMPOSSIBLE SUR LE CŒUR D'AUJOURD'HUI~~ : j'avais
tort, et le § 19.9 dit pourquoi.**

Le raisonnement était : un graphe d'états va et revient (`Marche → Saut`,
`Saut → Marche`), c'est **un cycle**, et `Connect()` refuse le lien par
`NkLinkError::WouldCycle` donc l'AnimGraph ne serait pas saisissable.

🔴 **Ce qui rendait l'erreur plausible : et il faut le dire, c'est la règle du
§ 0.4 : j'avais supposé que la machine à états devait être un `NkNodeGraph`.**
La supposition n'était pas absurde : un graphe d'états *ressemble* à un graphe
des boîtes, des flèches, des cycles : et le seul objet « graphe » du cœur
s'appelle `NkNodeGraph`. Rien dans le nom ne dit qu'un objet qui ressemble à un
graphe ne doit pas en être un. **La ressemblance de forme s'est fait passer pour
une identité de nature**, et c'est de là que sortait le mur.

✅ **TRANCHÉ le 23/08 : c'est un NŒUD**, et ses cycles vivent **dans son propre
modèle**, pas dans le graphe. Le graphe extérieur ne voit jamais de cycle,
`WouldCycle` n'est pas touché, et l'`any-state` (`AddTransition(from = -1, …)`)
est une ligne de sa liste de transitions, pas un lien impossible. **Voir
§ 19.9.**

✅ **MESURÉ le 24/08 : et la mesure dit plus que la décision.** Le cas
`etats/la-machine-a-etats-est-un-noeud` tourne dans le cœur et **n'appelle
AUCUNE API nouvelle**. La conclusion « impossible sur le cœur d'aujourd'hui »
n'était donc pas seulement retirée par un arbitrage : elle est **fausse par la
mesure**, sur le cœur tel qu'il était déjà ce jour-là. 📌 *Un « impossible »
énoncé sans avoir tenté est une hypothèse, pas un constat* : celui-ci a tenu
vingt-quatre heures.

⚠️ **Un arbitrage a été pris côté cœur, et il concerne ce document.** La machine
à états est désignée par une **propriété de nœud**, **pas** par le champ
`NkNode::subgraph`. Ce champ veut dire *« un `NkNodeGraph` de ce document »*, et
une machine à états n'en est justement pas un : c'est exactement ce que ce
paragraphe vient d'établir. **Deux sens pour un même champ obligeraient tout
lecteur du modèle à savoir lequel s'applique**, ce qui est la forme précise du
défaut que le § 20.2 dénonce pour la famille (*une famille n'est pas un type*).
Même erreur, autre champ, refusée pour la même raison.

**② 🔴 UN ARC D'ÉTATS PORTE UNE CHARGE UTILE, ET `NkLink` N'EN A AUCUNE.**

Le runtime le dit exactement : `AddTransition(from, to, paramName, NkCondKind,
threshold, fadeDur)` : une transition porte **un nom de paramètre, un type de
condition, un seuil et une durée de fondu**. Et l'interface va plus loin : chaque
flèche de transition doit ouvrir *« un mini-graphe de condition »*.

Or `NkLink` ne porte que `id / fromNode / fromSocket / toNode / toSocket`. **Un
lien ne peut rien porter d'autre que ses deux extrémités**, ni valeur, ni
sous-graphe. C'est le pendant, côté LIEN, de ce que le § 18 a mesuré côté TYPE :
le modèle sait relier, il ne sait pas **qualifier**.

⚠️ Et les trois conditions qui existent sont **exactement trois**
`BOOL_TRUE`, `FLOAT_GREATER`, `FLOAT_LESS`. Ni égalité, ni intervalle, ni « et »,
ni « ou ». Une interface qui dessine un mini-graphe de condition promettrait donc
**plus que ce que le runtime sait évaluer** : soit on étend `NkCondKind`, soit on
dessine trois cas et on le dit.

**③ ✅ LA RÉPONSE À L'AXE MANQUANT EXISTE DÉJÀ : écrite dans Noge, exactement dans
la forme que la planche 08 réclame.**

La planche 08 conclut : *« ce qui manque n'est pas une exception, c'est un AXE :
le socket doit porter sa famille »*. Or `Engine/Noge/src/Noge/ECS/VisualScript/
NkBlueprint.h` porte `enum class NkPinPrimitiveType { Exec, Float, Int, String,
Vec3, GameObject }` : **`Exec` y est une valeur du type de broche**, c'est-à-dire
la solution, déjà écrite.

⚠️ Ce fichier est un **en-tête de spécification de 696 lignes sans aucun `.cpp`**,
et NKGraph demande explicitement qu'il soit **réaligné sur NKGraph** au moment de
son implémentation, *« ne pas l'implémenter en silo »*. **La bonne lecture n'est
donc pas « Noge a déjà résolu le problème » mais « les deux documents proposent la
même solution, et il faut la coder une seule fois : dans le cœur. »**

### 19.4 Deux choses qu'il faut dire franchement

**Aucun éditeur nodal ne tourne aujourd'hui, dans aucune des cinq
applications.** La couche 1 (le cœur `NKGraph`) est livrée ; la couche 2 : le
canevas d'édition dans `NKEditorKit` n'existe pas, et NKGraph n'est même pas
une cible de compilation. Ces planches décrivent donc **ce qu'il faut construire**,
pas ce qui existe. C'est légitime pour une étude, mais il ne faut pas le laisser
croire l'inverse.

⚠️ **NKScena : le domaine est désormais connu, le mode ne l'est toujours pas.**
Rodolf a répondu le 23/08 : c'est l'application de **cinéma**. Mais le domaine ne
donne pas le mode : ce qui existe en matière de séquencement n'est **pas un
graphe**, c'est une ligne de temps à **pistes**. Le § 19.6 mesure ce qui existe,
montre que les trois modes échouent, et **pose la question au lieu d'inventer la
réponse**.

### 19.6 NKScena : ✅ le domaine est connu, 🟡 le mode est PROPOSÉ (§ 19.8)

> 📌 **Ce paragraphe est la MESURE.** La décision d'attribution est au § 19.7,
> et la proposition de mode au § 19.8. On lit dans cet ordre : ce qui existe,
> puis à qui ça appartient, puis ce qu'on en fait.

**Rodolf, 23/08 :** *« C'est l'application de cinéma. À la base je voulais que
NK3DModeler soit une application tout-en-un, mais tu m'as convaincu d'en faire 3
distinctes : une pour la modélisation et la sculpture, une pour l'animation et
les VFX, et une dernière pour la mise en scène, avec une communication par
fichiers d'une application à l'autre. »*

Le domaine est donc **la mise en scène cinématographique** : plans, caméras,
déclenchements, enchaînements. La case du § 19.2 est remplie. **Celle du MODE ne
l'est pas**, et ce paragraphe explique pourquoi c'est une question, pas un oubli.

#### Ce qui existe déjà : et ce n'est pas un graphe

| ce qui existe | où | état |
|---|---|---|
| `NkSequence`, `NkTrack`, `NkClipOnTrack`, `NkKeyframeSet`, `NkPlaybackCtrl`, `NkNLATrack`, `NkCameraShot`, `NkMarker`, `NkRenderOutput` | `Engine/Noge/src/Noge/Sequencer/NkSequencer.h` (416 lignes) | 🔴 **en-tête seul : 0 `.cpp`, 0 consommateur** |
| `NkKeyframe<T>`, `NkAnimationTrack<T>`, et un `NkAnimationClip` qui porte **déjà** `cameraPosition / cameraTarget / cameraFOV / cameraDOFFocus`, les pistes de lumière et de post-traitement | `Kernel/Runtime/NKAnima/` (ex-`NKAnimation`, renommé le 02/09) | ✅ **livré et exercé** |
| une ligne de temps qui **tourne** : playhead, losanges de clés, scrubbing, glisser, annuler/refaire | `NkAnimationEditor.h` + `Applications/NkAnimaEditor/…/Panels.h` | ✅ **le seul widget de ligne de temps écrit du dépôt** |
| un format de séquence | - | ❌ **aucun.** `.nkanim` est un **clip**, pas une séquence. `NkSequence::SaveToFile/LoadFromFile` sont déclarés **sans corps** |

📌 **Le fait qui commande tout le reste : le modèle de séquencement qui existe
n'est PAS nodal. Il est en PISTES.** Une piste, un instant, une durée, un
marqueur. La ligne de temps de NkAnima est en pistes ; le `NkSequencer` est en
pistes ; les maquettes de Nogee sont en pistes.

#### Pourquoi je ne peux pas ranger NKScena dans les trois modes

Le critère de la planche 08 se vérifie mode par mode, et **les trois échouent** :

| mode | pourquoi ça ne colle pas |
|---|---|
| **FLOT** | l'ordre viendrait du tri topologique. Mais rien ne dépend de rien : le plan 2 ne consomme pas la sortie du plan 1, il commence à `t = 72` |
| **EXÉCUTION** | l'auteur écrirait l'ordre **arc par arc**. Or il ne l'écrit pas : il **pose des choses sur un axe**, et l'ordre se lit sur l'axe. Supprimer l'arc ne changerait rien ; déplacer le clip, si |
| **ÉTATS** | il n'y a pas d'état courant qui persiste jusqu'à ce qu'une condition bascule : il y a un **temps qui avance tout seul** |

🔴 **Ce qui ordonne un séquenceur, c'est une COORDONNÉE, pas un arc.** C'est une
différence de nature, et c'est la seule chose dont je sois sûr. Deux lectures
restent possibles, et **c'est à Rodolf de trancher, pas à moi** :

**① NKScena n'est PAS un éditeur nodal : et alors il n'a rien à faire dans cette
étude.** Une ligne de temps à pistes est une interface complète et connue ; le
dépôt en a déjà une qui tourne. Dans cette lecture, la case « mode » du § 19.2
reste vide **pour toujours**, et c'est la bonne réponse.

**② NKScena est nodal, et c'est une QUATRIÈME famille : le TEMPS.** Un mode où
un nœud porte un **instant** et une **durée**, où la position sur l'axe *est*
l'information, et où les arcs (s'il y en a) ne servent qu'à passer des valeurs.

⚠️ **Et il y a un indice sérieux pour la lecture ② : un point de passage déjà
écrit.** `NkSequencer.h` définit `NkTrackType::Event` et :

```cpp
struct NkMarker {
        float32 time = 0.f;
        enum class Type : uint8 { Scene, Audio, Event, Note };
        char eventFunction[128] = {};   ///< Type::Event — nom de fonction à appeler
};
```

Un marqueur **appelle une fonction à un instant**. C'est très exactement le
**franchissement** du § 4-5 de la planche 08, dans l'autre sens : la ligne de
temps ne calcule rien, elle **lance**. La forme la plus probable n'est donc ni
« un graphe » ni « pas de graphe », mais **une ligne de temps à pistes dont les
marqueurs d'événement entrent dans un graphe d'EXÉCUTION** : le même mécanisme
que le blueprint, et donc aucune quatrième famille à inventer.

✅ **C'est ce que je proposerais. Mais c'est une proposition, pas une mesure**, et
elle attend un oui. La ligne 24 du § 13 la porte.

#### ✅ Et un fait qui semblait bloquant : il est dissous au § 19.7

Le domaine de NKScena **était déjà attribué à trois autres applications**, dans
des documents écrits. ⚠️ **Ce n'était pas un conflit d'applications : c'était un
mot qui désignait deux choses** (le moteur de séquence, et les sémantiques de
cinéma). Le § 19.7 sépare les couches, et personne ne perd. Les trois documents :

1. `Engine/Noge/src/Noge/Sequencer/NkSequencer.h` le séquenceur cinéma complet,
   **rangé sous Noge** ;
2. `Applications/NkAnimaEditor/important/interface.md` un *« Sequenceur de
   Coupes (Cut Manager) »*, une *« cinématographie virtuelle »*, des transitions
   `Cut / Fade / Dissolve` **rangés sous NkAnima** ;
3. `Applications/Nogee/design/01-specification-humaine.md` *« Sequencer /
   Timeline d'animation »*, *« Icône Cinématique (ouvre Sequencer) »*, pistes
   Caméra et Événement : **rangés sous Nogee**.

✅ **Ce qu'il fallait retirer aux trois est désormais écrit au § 19.7**, et se
retire par NIVEAU, pas par arbitrage : ce qui s'évalue à un instant `t` est le
moteur et va chez NkAnima ; ce qui **nomme** une notion de cinéma va chez
NKScena.

### 19.7 ✅ **TRANCHÉ le 23/08** : les trois couches du séquencement, et pourquoi personne ne perd

**Rodolf :** *« Si NkAnima est la bibliothèque d'animation, le moteur d'animation
à la Cascadeur comme défini, alors il garde le séquenceur, car ce dernier sera
utile à l'app éditeur d'animation, au cinéma et au jeu vidéo. »*

Les trois attributions concurrentes du § 19.6 n'étaient pas un conflit
d'applications : c'était **un mot qui désignait deux choses**. Un séquenceur est
une **capacité d'exécution** : il évalue une ligne de temps, déclenche des
marqueurs, mélange des pistes. **S'il vit dans une application, les deux autres
ne peuvent pas s'en servir.** Ce qui suit ne choisit donc pas un gagnant : ça
sépare les couches.

#### La règle, une phrase par couche

| couche | elle porte | elle NE porte PAS | où elle vit |
|---|---|---|---|
| **le MOTEUR de séquence** | les pistes, les clips, les marqueurs, l'évaluation à `t`, le mélange, la lecture | **aucune sémantique de métier** : il ne sait pas ce qu'est un « plan », ni une « pose » | ✅ **NkAnima** (bibliothèque) |
| **les outils de CINÉMA** | les plans, le *Cut Manager*, le cadrage, la cinématographie virtuelle, `Cut / Fade / Dissolve` | **il n'évalue rien** : il pose du sens **sur** le moteur | ✅ **NKScena** |
| **les outils d'ANIMATION** | les courbes, les poses, les trajectoires, le *retiming* | **ni plans, ni caméras de cinéma** | ✅ **NkAnimaEditor** |

📌 **Le critère qui range n'importe quel élément futur, et il tient en une
question :** *est-ce que ça s'évalue à un instant `t` ?* Si oui, c'est le
**moteur**. Sinon, ça **nomme** une notion de métier, et ça va dans l'outil de ce
métier.

✅ **Personne ne perd, et c'est ce qui rend la décision stable :** chacun garde ce
qui appartient à sa couche. **Nogee consomme le même moteur** pour ses
cinématiques, sans dépendre ni de NKScena ni de l'éditeur d'animation.

#### Ce que ça fait des trois documents fautifs

⚠️ **Ils se corrigent en RETIRANT ce qui n'est pas de leur niveau, pas en
arbitrant** : et c'est toute la différence, parce qu'un arbitrage se rediscute
tandis qu'une couche se vérifie :

| document | ce qu'il faut en retirer | ce qui y reste, légitimement |
|---|---|---|
| `Applications/NkAnimaEditor/important/interface.md` | *« cinématographie virtuelle »*, *« Séquenceur de Coupes (Cut Manager) »*, `Cut / Fade / Dissolve` ce sont des **sémantiques de cinéma** | le **moteur** de séquence, les courbes, les poses, le rigging |
| `Applications/Nogee/design/01-specification-humaine.md` | rien à retirer par principe : Nogee **consomme** le moteur. Mais il doit dire qu'il le **consomme**, pas qu'il le **contient** | l'icône *Cinématique*, les pistes Caméra et Événement : en tant qu'**usage** |
| `Engine/Noge/src/Noge/Sequencer/NkSequencer.h` | 🔴 **il est rangé sous Noge alors qu'il EST le moteur** → il appartient à **NkAnima**. 416 lignes, 0 `.cpp`, 0 consommateur : c'est le meilleur moment pour le déplacer, il n'a encore rien cassé | - |

⚠️ **Ces trois corrections ne sont pas faites ici** : elles touchent les
documents d'autres chantiers. Elles sont écrites pour être exécutées par qui
tient ces documents.

### 19.8 📌 La règle d'ordre : et NKScena en est la démonstration

**Rodolf :** *« Le nodal vient appuyer le non nodal. Il faut toujours le non
nodal, et après définir le nodal par-dessus. »*

C'est une règle de méthode, et elle vaut au-delà du séquenceur : **on n'invente
pas un graphe pour un domaine dont le modèle non nodal n'existe pas encore.** Le
graphe est une *façon d'écrire* un modèle ; s'il n'y a pas de modèle, le graphe
écrit du vide.

✅ **NKScena en est la démonstration, et c'est ce qui rend la proposition du
§ 19.6 évidente :**

1. **le non nodal existait déjà, et je l'ai trouvé en le cherchant** `NkTrack`,
   `NkClipOnTrack`, `NkCameraShot`, `NkMarker`, et une ligne de temps à pistes
   qui **tourne** dans `NkAnimaEditor` ;
2. **il n'est pas nodal, et il n'a pas à l'être** : *ce qui ordonne un séquenceur
   est une **coordonnée**, pas un arc.* Le plan 2 ne consomme pas la sortie du
   plan 1 : il commence à `t = 72`. Supprimer un arc ne changerait rien ;
   déplacer le clip, si ;
3. **le nodal vient donc PAR-DESSUS, et seulement là où il appuie** : `NkMarker`
   porte `Type::Event` et `eventFunction[128]` **un marqueur appelle une
   fonction à un instant**. C'est le point exact où le non nodal a besoin d'être
   appuyé, et le seul.

✅ **LA PROPOSITION A ÉTÉ VALIDÉE PAR RODOLF le 23/08. Elle tient :**

> **NKScena n'ouvre pas un éditeur nodal. Elle ouvre une LIGNE DE TEMPS À
> PISTES.** Ses **marqueurs d'événement** entrent dans un graphe d'**EXÉCUTION**
> : le même mécanisme que le blueprint, décrit aux panneaux 4-5 de la planche 08,
> et **dans l'autre sens** : la ligne de temps ne calcule pas, elle **lance**.

✅ **Trois raisons de la préférer à une quatrième famille :**

1. **elle n'invente rien.** Le franchissement par appel est déjà spécifié, déjà
   dessiné, et déjà présent dans le modèle (`NkNode::subgraph`) ;
2. **elle respecte la règle d'ordre** : le modèle de temps existe d'abord, le
   graphe vient l'appuyer là où il en a besoin ;
3. **elle ne coûte rien au cœur.** Une quatrième famille aurait exigé un mode de
   plus dans `NkNodeGraph`, à sérialiser, à comparer et à dessiner : pour un
   domaine dont le modèle n'est même pas un graphe.

⚠️ **Ce qu'elle laisse ouvert, et il faut le dire** : la ligne de temps
elle-même n'est **pas** spécifiée par ce document. Elle n'est pas nodale, donc
elle n'est pas de son ressort. Ces planches décrivent le graphe **d'exécution**
dans lequel les marqueurs entrent : pas les pistes qui les portent.

### 19.9 ✅ **TRANCHÉ le 23/08** : la machine à états est un NŒUD, et l'AnimGraph n'est plus un mur

**Rodolf :** *« c'est aussi mon choix depuis le début »*, la voie d'**Unreal**
(la machine à états est un nœud du graphe d'animation), contre celle d'**Unity**
(un éditeur séparé, l'Animator).

#### L'argument décisif est technique, et il vaut d'être écrit avec la décision

Notre cœur refuse les cycles (`NkLinkError::WouldCycle`, `NkNodeGraph.inl:243`).
Et une machine à états **est** un cycle : `Marche → Saut → Marche` est le cas
**normal**, pas un cas limite. Le § 19.3 en concluait que l'AnimGraph était
**impossible sur le cœur d'aujourd'hui**. ❌ **Cette conclusion était fausse, et
c'est la décision qui le montre :**

> Si la machine à états est **un NŒUD**, ses cycles vivent **à l'intérieur** de
> lui, dans **son propre modèle** : la liste de transitions que le runtime porte
> déjà : `AddTransition(from, to, paramName, kind, threshold, fadeDur)`.
> **Le graphe extérieur ne voit jamais de cycle.**

📌 **On ne touche donc pas à `WouldCycle`**, et c'est tout l'intérêt : la
garantie qui protège **tout le reste du moteur** reste intacte. C'est **le seul
choix qui n'affaiblit pas une règle générale pour un cas particulier** : et c'est
un critère de conception, pas une commodité.

✅ **Ce que ça corrige dans ce document :** le contenu d'un nœud de machine à
états **n'est pas un `NkNodeGraph`**. C'est une liste d'états et de transitions,
avec son propre format. Le § 19.3 ① décrivait un mur ; il n'y en a plus.

⚠️ **Ce qui reste vrai du § 19.3 ②** : une transition porte toujours une charge
utile (condition, seuil, fondu). Mais elle ne la porte plus sur un `NkLink` 
elle la porte dans le modèle interne du nœud. **Le besoin de qualifier un lien
devient donc moins urgent, et il change de nature** : il n'est plus exigé par
l'animation.

#### ✅ **TRANCHÉ le 23/08** : l'acyclicité reste UNIVERSELLE

Le principe que cette décision pose est plus large que la machine à états :

> **un cycle vit à l'intérieur d'un nœud, jamais dans le graphe.**

⚠️ Ce document a d'abord proposé le contraire pour l'exécution (§ 20.2, le matin
du 23/08) : que `WouldCreateCycle` et `TopoSort` ne voient plus que les liens de
famille `Data`, **afin qu'un rebouclage d'exécution devienne traçable**. ❌ **Cette
proposition est retirée.** Elle affaiblissait une règle **générale** pour un cas
**particulier**. Elle reste écrite, barrée, au § 20.2 et sur la planche 08 : voir
§ 0.4 sur pourquoi on ne l'efface pas.

**Trois raisons rendent la décision ferme :**

1. ⚠️ **Une règle sans exception est une règle que les outils n'ont pas à
   interroger.** Le jour où l'acyclicité dépend de la famille du lien, **tout** ce
   qui parcourt un graphe doit savoir dans quelle famille il se trouve. Or on
   vient de passer trois jours sur des défauts causés par des choses qui **ne
   savaient pas à quelle famille elles appartenaient** ;
2. **le tri topologique reste valide sur le graphe ENTIER.** C'est lui qui donne
   un ordre d'évaluation défini. Autoriser un cycle **quelque part**, c'est le
   perdre **partout** ;
3. **tous les cas connus sont couverts** : boucle → nœud de boucle ; machine à
   états → nœud de machine à états. **Aucun n'exige un fil qui revienne.**

#### ✅ Une QUATRIÈME raison, trouvée le 24/08 : et personne ne l'avait prévue

Elle vient du **codage**, pas de la conception, et c'est ce qui lui donne son
poids : elle n'a pas été inventée pour défendre la décision, elle a été
**rencontrée** en l'appliquant.

> **Une règle sans exception n'est pas seulement plus simple à LIRE pour les
> outils : elle est plus simple à MESURER.**

L'exemption d'acyclicité s'écrivait à **DEUX endroits** : la condition dans
`Connect`, et le filtre dans le parcours. **Deux encodages de la même règle**,
et la conséquence est celle qu'on redoute :

| | |
|---|---|
| ce qu'on croyait | une exception = une ligne, donc une mutation la trouve |
| ce qui était vrai | **une mutation à un seul défaut ne la voyait pas** : retirer le premier encodage laissait le second faire le travail, et le cas restait vert |
| ce qu'il avait fallu | un **COUPLE** de mutations, pour mesurer ce que chacune des deux lignes achetait |
| depuis le retrait | les deux sont parties **avec** l'exception. Chacune des deux mutations **rougit désormais seule** |

📌 **La leçon dépasse l'acyclicité : une exception se DÉDOUBLE.** Une règle
générale s'écrit une fois, dans la fonction qui la porte. Une règle à exception
doit être ré-énoncée partout où le cas particulier peut apparaître : ici la
création du lien *et* le parcours : et chaque duplication **masque les autres**
à toute mesure qui ne change qu'une chose à la fois. C'est le même mécanisme
qu'un `if` recopié : ce n'est pas la duplication qui coûte, c'est qu'elle rend le
code **insensible** à l'outil qui devait le surveiller.

⚠️ **Et c'est un argument qu'on n'avait pas quand la décision a été prise.** Les
trois raisons ci-dessus sont de la conception ; celle-ci est une **mesure**. Elle
ne rend pas la décision plus juste : elle la rend **vérifiable**, ce qui n'est
pas la même chose et vaut mieux.

📌 **Unreal donne le même verdict par l'usage** : son `For Loop` a une sortie
*corps de boucle* et une sortie *terminé*, et **le corps ne revient jamais au
nœud par un fil** : le nœud itère lui-même. C'est la même règle, appliquée par le
moteur le plus utilisé du métier.

✅ **La planche 08 reçoit donc sa réponse**, celle qu'elle posait en question
depuis le début : *« est-ce voulu, le corps de boucle se referme par la
sémantique du nœud, pas par un fil : ou est-ce un mur ? »* → **c'est voulu.**

#### ⚠️ Ce que cette décision COÛTE : et il faut l'écrire, pas le taire

Le catalogue liste **`Portail (aller à)`** dans la famille *flot*
(`CATALOGUE_NOEUDS.md` § 4). **Un portail qui saute en arrière est un cycle.**
Sous cette décision, **il n'existe pas sous cette forme**.

⚠️ **Le laisser dans la liste serait exactement le défaut qu'on traque : une
capacité DÉCLARÉE que le moteur ne saura pas honorer.** Il est donc barré au
catalogue, avec ce qui le remplace :

| ce qu'on voulait en faire | ce qui le fait |
|---|---|
| **revenir en arrière** (répéter) | un **nœud de boucle** `Boucle Pour`, `Boucle Tant que`. C'est le cas que la décision tranche |
| **sauter en avant sans tirer un long fil** | le **relais** (`reroute`), déjà au catalogue § 5 : il range un fil sans rien changer au graphe |
| **sauter en avant en changeant le flot** | un fil d'exécution ordinaire vers le nœud visé : un saut avant **est** déjà exprimable, et il n'a pas besoin d'un nœud pour ça |

📌 **Aucun des trois usages n'est perdu.** C'est ce qui rend le retrait
acceptable : le portail n'apportait rien qu'un autre nœud ne fasse déjà, **sauf
le retour en arrière** : et c'est précisément ce que la décision refuse.

### 19.10 ✅ **TRANCHÉ le 23/08** : ce que le graphe d'animation porte VRAIMENT

La question a été posée pour vérifier qu'on avait compris. La réponse complète :

| | ce que ça porte | forme |
|---|---|---|
| **la LIGNE DE TEMPS** | ce qu'**EST** une animation : clés, courbes, trajectoires, physique | **pistes** |
| **le GRAPHE** | ce qui **JOUE**, et comment ça se mélange, **à chaque image** | **nœuds** |

Le graphe d'animation ne se réduit donc **pas** à « changer d'animation ». Il
porte :

- le **mélange par poids** ;
- les **calques** : le haut du corps vise pendant que les jambes courent ;
- la **cinématique inverse** : le pied qui se pose sur la pente, le regard qui
  suit une cible ;
- la **modification d'os** ;
- **et** la machine à états, comme **un nœud parmi eux** (§ 19.9).

📌 **Ça range les trois couches de Cascadeur**, et sans arbitrage : trajectoire,
physique dosable et exagération, c'est **fabriquer un clip** : donc **la ligne de
temps, dans l'éditeur**. Le graphe, lui, vit **dans le jeu** et décide **quel
clip joue**.

✅ **Et ça répond à la réserve du § 19.8** : *« si personne ne spécifie les
pistes, ce document décrira une porte sans le mur »*. **Les pistes sont
désormais nommées comme le porteur de l'animation elle-même**, pour l'animation
comme pour la mise en scène. Le mur existe ; reste à savoir qui l'écrit.


### 19.11 🔴 `NkSequencer.h` une SÉPARATION, surtout pas un `git mv`

Le § 19.7 conclut que `NkSequencer.h` **est** le moteur de séquence, et qu'il est
rangé sous Noge. ⚠️ **J'en avais déduit « à déplacer vers NkAnima ». C'était une
conclusion tirée d'une mesure incomplète** : j'avais compté ce que le fichier
**est** (416 lignes, 0 `.cpp`, 0 consommateur) sans regarder **ce dont il
dépend**.

**Ce qu'il inclut, et qui interdit le déplacement tel quel :**

| ce que le fichier tire de Noge | conséquence si on le déplace |
|---|---|
| `Noge/ECS/Components/Animation/NkAnimation.h` | |
| `Noge/ECS/Components/Rendering/NkRenderComponents.h` | |
| `NkEntityId` **employé dix fois** | 🔴 **NkAnima dépendrait de Noge** : l'inversion exacte qu'on évite, retournée |

📌 **Mais la même mesure dit comment faire, et c'est mon propre critère
(§ 19.7) qui tranche** : *est-ce que ça s'évalue à un instant `t` ?*

| | ce que c'est | où ça va |
|---|---|---|
| `NkTrack`, `NkClipOnTrack`, `NkMarker`, `NkInterpolation`, `NkNLATrack`, `NkAnimChannel` | du **séquencement pur** : une piste, un instant, une durée. **Ça s'évalue à `t`** | ✅ le **moteur**, chez **NkAnima** |
| `NkEntityId`, `NkCameraShot`, `NkCutType` | ce qui **attache** le séquencement **à un monde** : un identifiant d'entité ne s'évalue pas à `t`, **c'est une cible** | ✅ reste du côté qui connaît le monde |

✅ **Ce n'est donc pas un déplacement, c'est une coupe** : et elle tombe
exactement sur la frontière que le § 19.7 avait déjà tracée pour d'autres
raisons. Deux chemins, la même ligne : c'est ce qui la rend sûre.

⚠️ **Écrit, non exécuté.** Ce fichier appartient à un autre chantier. Et le
moment reste favorable : 0 `.cpp`, 0 consommateur, mais **le geste est une
séparation à faire avec soin, pas un `git mv` de trente secondes.**

### 19.5 La question que ce tableau rend décidable

`CATALOGUE_NOEUDS.md` la pose : *« les blueprints doivent-ils utiliser le même
canevas que les matériaux, avec des nœuds différents : ou deux éditeurs
distincts ? »*

Le tableau y répond, et pas par goût : **NKCraft ouvre déjà deux
bibliothèques dans un seul canevas, et NkAnima en imbrique deux modes dans un
seul écran.** Faire deux éditeurs obligerait à en faire quatre, puis six. ✅ **Un
seul canevas, plusieurs bibliothèques, et un MODE par graphe** : c'est le mode,
pas l'éditeur, qui change ce que le canevas autorise :

| ce que le mode décide | FLOT | EXÉCUTION | ÉTATS |
|---|---|---|---|
| cycle autorisé | ❌ | ✅ | ✅ |
| arité d'une entrée | 1 source | **plusieurs** | - |
| arité d'une sortie | n liens | **1 seul** | n transitions |
| l'arc porte une charge utile | non | non | **oui** (condition, seuil, fondu) |

🔴 **Ce tableau des modes est la vraie liste de ce qui manque au cœur** : et les
trois colonnes se corrigent par le **même** changement : que le lien et le socket
sachent à quelle famille ils appartiennent.


---

## 20. Ce que la PRISE et le LIEN doivent porter : 🟡 **PROPOSÉ**, à l'intention de qui tient `NkNodeGraph`

⚠️ **Ce paragraphe ne code rien et ne doit pas être codé depuis ici.** Il est
écrit pour l'agent qui tient le graphe de matériaux, parce que `NkNodeGraph` est
son module. Il dit **ce qu'il faut**, **pourquoi**, et **comment le vérifier**
pas comment l'écrire.

**Trois besoins, trois sections, un seul axe.** Le § 18 (types composés), le
§ 19.3 (mode états) et la planche 08 (exécution) sont arrivés au **même
manque**, par trois chemins qui ne se connaissaient pas. C'est ce qui rend ce
chantier sûr : trois mesures indépendantes désignent la même pièce.

### 20.1 ⚠️ Le point de départ, mesuré **le 23/08 au matin** : et il n'est plus l'état du code

> 🔴 **Cette en-tête disait « ce qui existe **aujourd'hui** ».** Le mot
> *aujourd'hui* dans une section qui **délègue du travail** est la même famille
> de défaut que le § 0.5 : il décrit un état sans porter sa date, donc il ment
> dès que quelqu'un applique la demande. **Tout état de départ est désormais
> daté ici.**

**État au 23/08, celui à partir duquel les trois besoins ont été chiffrés :**

```cpp
struct NkSocket { NkString name; NkTypeId type; NkSocketDir dir; };
struct NkLink   { NkLinkId id; NkNodeId fromNode; int32 fromSocket;
                  NkNodeId toNode;   int32 toSocket;   bool alive; };
```

Trois champs, cinq champs. **Aucun des deux ne savait à quelle famille il
appartenait**, et le mot `exec` n'apparaissait nulle part dans `src/NKGraph/`.

✅ **État au 24/08 : les trois besoins sont CODÉS**, par le chantier du graphe de
matériaux, qui tient `NkNodeGraph`. Mesuré dans sa branche, pas supposé :

| § | besoin | ce qui existe maintenant |
|---|---|---|
| **20.2** | la prise porte sa **famille** | `enum class NkSocketFamily : uint8 { Data = 0, Exec = 1 }`, champ `NkSocket::family`, refus nommés `NkLinkError::FamilyMismatch` et `NkLinkError::ExecOutputAlreadyBound` |
| **20.3** | le lien peut être **qualifié** | `NkLink` porte `subgraph` (la condition) et `props` (les réglages) : **sans une ligne de stockage neuve**, voir la correction ci-dessous |
| **20.4** | le lien adresse **par nom** | acquis depuis le 23/08 : le format adresse les prises par nom (v2), et les défauts aussi (v3). Format `.nkgraph` **v5** |

⚠️ **Le champ `int32 fromSocket` existe toujours dans la structure en mémoire**,
et c'est normal : c'est le **fichier** qui devait cesser d'adresser par indice,
pas l'objet vivant. Un indice en mémoire est reconstruit à chaque chargement ;
un indice écrit sur le disque survit à l'insertion d'une prise. **Ne pas lire le
`int32` comme la preuve que le § 20.4 n'est pas fait.**

### 20.2 🔴 Besoin 1 : LA PRISE DOIT PORTER SA FAMILLE

**Un champ, et il commande quatre comportements.** Proposition :

```cpp
enum class NkSocketFamily : uint8 { Data = 0, Exec = 1 };
```

`Data = 0` **exprès** : tout socket existant garde sa signification sans être
touché, et un fichier ancien se relit inchangé.

Ce que ce champ doit changer, et **rien d'autre** :

| ce qui change | aujourd'hui | ce qu'il faut |
|---|---|---|
| **compatibilité** | `Accepts()` compare des `NkTypeId` | comparer **d'abord les familles**, et refuser un croisement par une raison **nommée** `NkLinkError::FamilyMismatch`. Un fil d'exécution branché sur une prise de donnée doit se refuser **en le disant** |
| **arité d'une ENTRÉE** | une seule source ; une deuxième **remplace** la première | **Data** : une entrée accepte **une seule** source, la seconde remplace la première. **Exec** : **plusieurs sources autorisées**, dix chemins peuvent mener au même nœud |
| **arité d'une SORTIE** | autant de liens qu'on veut | **Data** : une sortie accepte **autant de liens qu'on veut**. **Exec** : **un seul**, une instruction n'a qu'une suite. Le second se refuse par `NkLinkError::ExecOutputAlreadyBound` |
| **acyclicité** | ⚠️ **plus vrai** : au 24/08, `WouldCreateCycle` et `Connect` **exemptaient** la famille `Exec`, à **deux endroits** | 🔴 **RETIRER L'EXEMPTION : et la formulation de cette case a changé, lisez la note ci-dessous.** ~~Ce document a d'abord proposé de ne voir que les liens `Data`, pour rendre un rebouclage d'exécution traçable.~~ ❌ Retiré : ça affaiblissait une règle **générale** pour un cas **particulier**. ✅ **L'acyclicité est universelle**, `WouldCycle` est global, et un cycle vit **à l'intérieur d'un nœud**, boucle et machine à états sont des nœuds. Trois raisons au § 19.9. **Fait et mesuré côté cœur le 24/08 : `WouldCreateCycle`, `Connect` et `TopoSort` ne consultent plus la famille** |

📌 **Les deux cases `Data` disaient « inchangé ».** Elles disent maintenant la
règle en entier, à l'identique de ce qu'elle était : **c'est plus long de six
mots, et ça se vérifie**. Application immédiate du § 0.5 : la reformulation ne
change rien au travail demandé, elle change ce qu'un lecteur peut en faire.

#### 🔴 CORRIGÉ le 24/08 : cette case disait « NE RIEN CHANGER », et c'était devenu FAUX

❌ **Ce qui était écrit :** *« ✅ **NE RIEN CHANGER**, TRANCHÉ le 23/08 »*, en
face d'un état de départ décrivant `WouldCreateCycle` et `TopoSort` comme voyant
**tous** les liens.

❌ **Pourquoi c'était faux :** entre l'écriture de la ligne et sa lecture, le
cœur avait **acquis** l'exemption qu'on venait de refuser : la famille `Exec`
échappait au contrôle de cycle, **à deux endroits** (la condition dans `Connect`,
le filtre dans le parcours). *La consigne n'avait pas changé de texte ; elle
avait changé de sens.* « Ne rien changer » ne voulait plus dire « l'acyclicité
reste universelle », ça voulait dire **« laissez l'exception en place »**
l'inverse exact de la décision qu'elle prétendait porter.

✅ **Ce que ça a coûté, et pourquoi il s'en est fallu de peu :** rien, parce que
le chantier voisin a lu le § 19.9 **et** le § 20.6 avant de coder, et a buté sur
leur contradiction. Un lecteur qui aurait lu cette case seule aurait coché
« rien à faire » **sans ouvrir le fichier** : et c'est précisément le
comportement qu'une consigne de non-action encourage.

⚠️ **Ce qui rendait l'erreur plausible :** j'ai écrit la case le matin, en
regardant un cœur qui n'avait **pas encore** de familles. Elle était vraie de ce
cœur-là. Le § 20.2 est une **demande de travail adressée à un autre agent** :
entre ma mesure et son application, le code bouge : et une case qui décrit un
état plutôt qu'un résultat attendu se périme à la première ligne écrite par
quelqu'un d'autre.

📌 **La forme générale de ce défaut est écrite au § 0.5** : elle ne concerne pas
que ce paragraphe, et c'est pour ça qu'elle y a sa place.

⚠️ **LE PIÈGE À NE PAS PRENDRE, et il ressemble à une bonne idée.** Le registre
de types est plat et accepte n'importe quel nom : on peut y enregistrer un type
`"exec"` et brancher exec-sur-exec **dès aujourd'hui**, sans toucher au cœur.
**Ça marcherait, et c'est exactement ce qui le rend dangereux**
`Accepts()` serait content, mais **les quatre lignes du tableau ci-dessus
resteraient fausses** : l'arité serait celle de la donnée, le cycle serait
refusé, et rien ne le signalerait. La famille **n'est pas un type**. Un type dit
*ce qui passe* ; une famille dit *comment ça se branche*.

📌 La réponse existe déjà, écrite dans l'écosystème :
`Engine/Noge/src/Noge/ECS/VisualScript/NkBlueprint.h` porte
`enum class NkPinPrimitiveType { Exec, Float, Int, String, Vec3, GameObject }`.
⚠️ **Mais ce n'est pas la bonne forme** `Exec` y est mélangé aux types, et
c'est précisément le piège ci-dessus. La bonne lecture : *le besoin est le même,
la famille doit être un **axe séparé** du type, et ça se code une fois, dans le
cœur.* Ce fichier est un en-tête sans `.cpp` ; il doit être réaligné, pas
recopié.

### 20.3 🔴 Besoin 2 : LE LIEN DOIT POUVOIR ÊTRE QUALIFIÉ

Mesuré au § 19.3 : une transition d'animation porte
`(paramName, NkCondKind, threshold, fadeDur)`, et l'interface veut en plus **un
mini-graphe de condition** par flèche. `NkLink` ne porte que ses deux extrémités.

**Ce sont deux besoins distincts, et les confondre coûterait cher :**

| | ce que c'est | ce qu'il faut | déjà représentable ? |
|---|---|---|---|
| **la condition** | un calcul booléen | une **référence de sous-graphe** portée par le lien | ✅ **oui, presque** : `NkNode` porte déjà un champ `subgraph` pour `NK_NODE_INSTANCE`. Il faut le même sur le lien |
| **les réglages de l'arc** (`threshold`, `fadeDur`) | des **valeurs** | un stockage de valeur | ❌ ~~**non** : il n'existe **aucune** valeur dans NKGraph, pour rien~~ → 🔴 **FAUX, corrigé le 24/08** : `NkGraphProp`, `SetProp` et `SetSocketDefault` existent **depuis le début**. ✅ Le besoin est donc **satisfait sans rien inventer** |

✅ **Donc : un seul mécanisme de valeur sert les deux**, et il ne faut pas en
écrire deux. Le § 18.5 le disait déjà pour les types ; le voici confirmé depuis
le mode états, qui ne connaissait pas le § 18.

#### 🔴 CORRIGÉ le 24/08 : « il n'existe aucune valeur dans NKGraph, pour rien » était FAUX

❌ **Ce qui était affirmé :** que le cœur ne savait stocker **aucune** valeur, ni
sur un nœud, ni sur une prise, ni nulle part : et que le § 18.1 (le cas choisi
d'une énumération) et le § 20.3 butaient donc sur le **même manque à créer**.

✅ **Ce qui l'a remplacé :** `NkGraphProp`, `SetProp` et `SetSocketDefault`
existent **depuis le début** et servent tous les jours : l'opération d'un nœud
`Math`, les points d'une courbe, le canal d'un `UV Map`. Le lien porte désormais
sa condition et ses réglages **sans une ligne de stockage neuve**.

⚠️ **Ce qui rendait l'erreur plausible : et c'est le point utile :** j'ai
cherché dans `NkNodeGraph.h` **ce que le LIEN portait**, et le lien ne portait
effectivement rien. J'en ai conclu que **le modèle** ne savait pas stocker de
valeur. *Une absence constatée sur une structure s'est lue comme une absence dans
le module.* 📌 **La leçon se généralise à tout ce document** : pour affirmer
qu'une **capacité** manque, il faut chercher la capacité : par son nom, dans tout
le module : et pas seulement regarder l'endroit où on voudrait la trouver.

📌Et la bonne nouvelle est double : la **conclusion** du § 20.3 (« un seul
mécanisme de valeur sert les deux ») était juste, et le mécanisme **était déjà
là**. Le § 18.1 est donc **moins cher** que ce qu'il annonce.

⚠️ **Ce qu'il ne faut PAS faire : une union typée dans `NkLink`.** Elle
grossirait à chaque consommateur : l'animation aujourd'hui, le séquenceur
demain : et chaque ajout casserait le format de fichier. Une **indirection**
(une référence, un identifiant de valeur) ne grossit pas.

⚠️ **Et il n'existe que TROIS conditions** `BOOL_TRUE`, `FLOAT_GREATER`,
`FLOAT_LESS`. Ni égalité, ni intervalle, ni « et », ni « ou ». Dessiner un
« mini-graphe de condition » promettrait donc **plus que ce que le runtime sait
évaluer**. Il faut choisir : étendre `NkCondKind`, ou dessiner trois cas et
l'écrire.

### 20.4 ✅ Besoin 3 : LE LIEN DOIT ADRESSER PAR NOM, **ACQUIS le 23/08**

> ✅ **Fait avant même que ce paragraphe soit lu** : le format `.nkgraph`
> adresse les prises par **nom** depuis la v2, et les valeurs par défaut depuis
> la v3. Le contrôle n° 4 du § 20.6 (aller-retour octet pour octet avec une
> prise insérée **au milieu**) **passe**, et il a été écrit quand même : c'est
> lui qui empêchera d'y revenir. **Le raisonnement ci-dessous est conservé
> parce qu'il reste la raison pour laquelle il ne faut pas y revenir.**

C'est la mesure du § 18.2, et elle conditionne les deux besoins précédents.

~~`NkLink` adresse ses extrémités par **INDICE**~~ : vrai à l'écriture, **plus
vrai depuis le 23/08**. `NkLink` porte toujours un `int32 fromSocket / toSocket`
**en mémoire**, ce qui est sain ; c'est le **fichier** qui écrivait ces indices
tels quels, et lui seul posait le problème. Or `NkSocket::name` est documenté
*« CLÉ stable, jamais un libellé »* : **c'est le nom qui est stable, pas
l'indice.**

Tout ce qui insère ou retire une prise **au milieu** de la liste repointe donc
**en silence** tous les liens situés après. Et les trois chantiers en cours le
font tous les trois :

- séparer une structure en sous-prises (§ 18.2) ;
- ajouter une prise d'exécution à un nœud qui n'en avait pas (§ 20.2) ;
- une arité variable (`+ ajouter une entrée`, déjà dessinée planche 01).

✅ **Ce qui a été fait, et c'est la bonne des deux options** : ré-adresser les
liens **par nom de prise**. ~~L'autre voie : interdire l'insertion ailleurs
qu'en fin de liste : était annoncée ici comme « moins chère et parfaitement
acceptable ».~~ ⚠️ **Elle ne l'était pas**, et il faut l'écrire pour que
personne ne la reprenne : une interdiction qui ne s'exprime pas dans le code est
une **convention**, et le § 20.5 comme le commentaire de `NkSocket::defaultValue`
disent la même chose : *une convention finit toujours par être violée, par un
consommateur, par un import, par un renommage*, et sans aucun message. Le nom,
lui, est **structurel** : il ne peut pas se défaire.

### 20.5 Ce qu'il ne faut **PAS** mettre sur la prise ni sur le lien

Une liste courte, mais elle évite trois erreurs classiques :

| ❌ pas dans le modèle | pourquoi | où ça vit |
|---|---|---|
| la **position**, la **couleur**, le **libellé affiché** | c'est de la vue. Le même graphe doit se dessiner en clair et en sombre, plié et déplié | le canevas |
| l'état **sélectionné / survolé / en cours de tirage** | transitoire, jamais sérialisé : sinon deux utilisateurs ouvrant le même fichier héritent de la sélection de l'autre | la session d'édition |
| la **forme** de la prise (tableau, dictionnaire) | c'est une **conséquence** du type, pas une donnée. Le § 5 l'a tranché : *un tableau n'est pas un type, c'est une FORME* | déduit du type |

### 20.6 ✅ Le critère d'acceptation : quatre contrôles, tous mesurables

**À écrire AVANT le code**, comme celui du regroupement et celui des types
composés :

1. **arité croisée.** Sur un nœud à une entrée d'exécution et une entrée de
   donnée : brancher **deux** sources d'exécution → **les deux tiennent** ;
   brancher deux sources de donnée → la seconde **remplace**. Et symétriquement
   sur les sorties, avec `ExecOutputAlreadyBound` **nommé** ;
2. **refus croisé nommé.** Brancher une sortie d'exécution sur une entrée de
   donnée rend `FamilyMismatch`, **jamais** `TypeMismatch` le message est ce
   qui distingue un refus compris d'un refus subi ;
3. ❌ ~~**cycle d'exécution accepté, cycle de donnée refusé.** Un rebouclage
   d'exécution se **trace** ; le même motif en donnée rend `WouldCycle`. C'est
   le contrôle qui prouve que `TopoSort` ne regarde plus que la donnée~~
   🔴 **CRITÈRE RETIRÉ le 24/08 : c'était le critère de la proposition que le
   § 19.9 retire.** Ce paragraphe et le § 19.9 se contredisaient, dans le même
   document ; c'est le chantier du graphe de matériaux qui l'a vu, en codant.
   ⚠️ **Ce qui rendait l'erreur plausible** : le § 20.2 a été corrigé le 23/08
   par un barré **dans sa ligne d'acyclicité**, et son critère d'acceptation,
   écrit deux paragraphes plus bas, n'a pas été relu : *une décision se retire à
   l'endroit où elle est ÉNONCÉE, mais elle a des enfants ailleurs, et ce sont
   les enfants qui survivent.* Un critère d'acceptation est précisément le genre
   d'enfant qu'on oublie : il ne répète pas la décision, il la **mesure**, donc
   il ne se laisse pas trouver en cherchant les mots de la décision.

   ✅ **Ce que le critère dit maintenant : l'acyclicité est UNIVERSELLE, et le
   besoin reste exprimable.** Deux moitiés, et la seconde est indispensable :

   - **les deux familles rendent le MÊME refus.** Un rebouclage `Exec` et le
     même motif en `Data` rendent tous deux `NkLinkError::WouldCycle`. Un
     contrôle qui ne mesurerait que ça validerait aussi un mur ;
   - **et le besoin de reboucler s'exprime par un NŒUD.** Une boucle se dit
     avec un nœud de boucle, une machine à états avec un nœud de machine à
     états, sans qu'aucun fil ne revienne. **Sans cette moitié, la règle n'est
     pas une règle : c'est un mur.**

   📌 Mesuré côté cœur le 24/08 par le cas
   `exec/acyclicite-universelle-la-boucle-est-un-noeud` ;
4. **aller-retour identique.** Écrire → relire → réécrire rend le fichier
   identique **octet pour octet**, sur un document portant les deux familles,
   une transition qualifiée et une prise insérée **au milieu** d'une liste.

⚠️ **Le quatrième est celui qui attrape le § 20.4**, et c'est le seul qui le
puisse : si les liens sont adressés par indice, l'insertion au milieu produira
un fichier **valide** et **faux**, et seuls les octets le diront.

---

## 21. ✅ **TRANCHÉ le 23/08** : un seul de nos deux graphes est un LANGAGE

**Rodolf.** La distinction est courte à écrire et elle décide beaucoup :

| | est-ce un langage ? | pourquoi |
|---|---|---|
| **blueprint** | ✅ **oui** | flot de contrôle, variables, fonctions, **effets de bord**. C'est un **programme** |
| **matériau** | ❌ **non** | c'est une **expression** : une fonction **pure**, sans état, sans ordre |

📌 C'est la même frontière que le critère de la planche 08, dite depuis l'autre
côté : *un domaine a besoin de fils d'exécution si son résultat dépend de
l'ordre et des effets de bord.* Un **programme** en a ; une **expression**, non.
Les deux formulations se recoupent : c'est ce qui donne confiance dans les deux.

### 21.1 Ce que ça décide pour les types composés : **deux réponses, pas une**

Le § 18 traitait « les types composés » comme **une** question. ❌ **C'en était
deux**, et les mélanger aurait donné une réponse fausse des deux côtés :

| | énumérations, structures, unions | pourquoi |
|---|---|---|
| **côté blueprint** | ✅ **sens plein** | un **programme tient un état** : une énumération y nomme un cas, une structure y regroupe des champs qui vivent dans le temps |
| **côté matériau** | ❌ **elles n'ont de sens que si `NkMaterial` sait les représenter : et il ne sait pas** | il porte **flottant, vecteur, couleur, entier, booléen, texture**. Ni énumération, ni structure, ni union |

⚠️ **Et ce n'est pas une limite subie, c'est une conséquence** : c'est la
formulation qui compte :

> **Ce n'est pas le graphe qui manque de types, c'est ce vers quoi il COMPILE.**

Un graphe de matériau se compile vers NkSL, puis vers un shader. Lui donner des
structures exigerait que **le shader** sache les porter. Le graphe n'est pas le
bon endroit où corriger ça, et l'y corriger créerait un type que rien ne pourrait
consommer.

✅ **Conséquence pratique, et elle simplifie le § 18 au lieu de le compliquer :**
les quatre types composés se spécifient **pour le blueprint d'abord**. Côté
matériau, la question ne se pose que si `NkMaterial` gagne un jour de quoi les
représenter : et c'est **là** qu'elle se poserait, pas ici.

📌 Le chantier du graphe de matériaux est arrivé **indépendamment** à la même
mesure. Deux chemins, une conclusion : c'est ce qui la rend sûre.

### 21.2 Où ça nous place : et c'est cohérent, pas un compromis

| | système de types dans le graphe | pourquoi |
|---|---|---|
| **Unreal** | ✅ **complet** : structures, énumérations, objets | **parce que le Blueprint EST un langage**, compilé vers un bytecode qui connaît les types du moteur |
| **Unity** | ❌ s'arrête aux types de prise | |
| **Blender** | ❌ s'arrête aux types de prise | Geometry Nodes et Shader Nodes sont des **expressions** |

✅ **Nous sommes dans le cas d'Unreal du côté blueprint, et dans celui de Blender
du côté matériau.** Ce n'est pas un demi-choix ni un compromis : **c'est la
position cohérente**, parce que nos deux graphes ne sont pas la même chose. Unreal
est le seul des trois à porter un système de types complet : et c'est
**exactement** parce que son graphe est un langage. Nous avons les deux cas ; nous
devons donc avoir les deux réponses.
