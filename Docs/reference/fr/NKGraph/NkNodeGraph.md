---
classe: NkNodeGraph
---
# NkNodeGraph

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un graphe de nœuds à sockets typés : le modèle de données PUR, partagé par les matériaux, les effets, le script
visuel, la modélisation procédurale et l'animation.

## Description

### Un seul système de graphe, trois couches

Il n'y a qu'UN système de graphe pour tout l'écosystème : matériaux, effets, script visuel, modélisation
procédurale, graphes d'animation, et demain le rig. Il a trois couches, et la séparation EST la règle :

1. CE MODULE : le modèle pur (nœuds, sockets, liens, types, valeurs, ordre d'évaluation, fichier `.nkgraph`) ;
2. l'édition : le canevas, dans NKEditorKit ;
3. le sens métier : chez chaque consommateur (bibliothèques de nœuds, moteurs d'exécution).

« On unifie l'AUTORAT (modèle, sérialisation, interface), JAMAIS l'EXÉCUTION. » Les matériaux se COMPILENT vers
NkSL à l'édition ; la modélisation PRODUIT DES COMMANDES rejouables ; les effets ÉVALUENT un plan aplati à chaque
image. Ces besoins sont incompatibles : le cœur fournit l'ordre d'évaluation et les types, chaque domaine fournit ses
nœuds et ce qu'il en fait.

Garde-fou n°1 : AUCUN TYPE MÉTIER dans le cœur. Pas de « texture », pas d'« os », pas de « son ». Les types de
sockets sont des IDENTIFIANTS enregistrés par les consommateurs (`RegisterType`). Un `if (type == …)` métier dans le
cœur signerait la fin de l'architecture.

Pourquoi « NkNodeGraph » et non « NkGraph » : `nkentseu::NkGraph<V, Alloc>` existe déjà dans NKContainers (le graphe
pondéré générique : sommets, arêtes, parcours). Ce module est un graphe de NŒUDS à SOCKETS TYPÉS ; le conteneur ne
l'est pas et ne doit pas être détourné.

Le module est fait d'EN-TÊTES PURS, sans cible de construction : un banc peut le tester sans rien lier. Il n'emploie
que `NkVector` et `NkString`, jamais la bibliothèque standard.

### L'identité d'un type : le nom qualifié et l'empreinte de structure

Décision de Rodolf (23/08/2026) : « on fait comme en C++, et si possible avec des espaces de noms et des portées. »
Elle est adoptée, et complétée, parce que les espaces de noms SEULS ne suffisent pas :

```text
graphe A :  Rihen::Difficulte { Facile, Normal, Difficile }
graphe B :  Rihen::Difficulte { Facile, Normal, Difficile, Expert }
```

Même espace, même nom, CONTENU DIFFÉRENT : on brancherait un fil de l'un à l'autre sans rien dire. Le C++ n'a pas ce
problème parce que son éditeur de liens refuse deux définitions différentes du même nom. Un graphe de nœuds n'a
AUCUNE étape de liaison : les graphes sont écrits séparément, sauvés, et chargés par une application qui n'a jamais vu
l'autre. Cette garantie, il faut ici la CONSTRUIRE :

- le NOM QUALIFIÉ (`espace::nom`) répond « lequel » : il règle les collisions ;
- l'EMPREINTE DE STRUCTURE répond « est-ce encore le même qu'à la sauvegarde ».

L'empreinte ne concerne que les types qui portent une charge utile (`NK_TypeKind_Enum`, `NK_TypeKind_Struct`, `NK_TypeKind_Union`). Une
feuille (`reel`, `booleen`) n'en a pas besoin : SON NOM EST SA DÉFINITION. Lui en donner une obligerait à inventer un
contenu à ce qui n'en a pas : « rien » ne se représente pas par « zéro ». `TypeFingerprint` rend donc `false` pour
une feuille, il ne rend pas 0.

Dans un `NkTypeMember`, le champ `type` est VIDE pour un énumérateur, et ce n'est pas un oubli : un énumérateur ne
porte pas de type, il EST une valeur. Le `kind` du type dit lequel des deux sens s'applique.

### Des identifiants stables

`NkNodeId` et `NkLinkId` survivent aux suppressions et aux réordonnancements : une sauvegarde, une courbe
d'animation ou une annulation peut désigner un nœud sans se casser au premier remaniement. Un nœud supprimé reste
dans la table, marqué mort (`alive == false`) ; son identifiant n'est jamais réattribué.

### La valeur portée par le graphe

Le cœur doit pouvoir LIRE, ÉCRIRE, COMPARER et SÉRIALISER une valeur ([[NkGraphValue]]) sans jamais savoir ce
qu'elle SIGNIFIE. Son type est un `NkTypeId` du même registre que les sockets ; le cœur ne fait que le transporter et
le comparer.

La charge utile est volontairement PAUVRE : N réels et un texte. Tout ce qu'un éditeur de nœuds manipule y entre : un
scalaire, un vecteur (3 réels), une couleur (4), une matrice (16), un chemin de fichier, une clé d'énumération. Un
variant riche obligerait le cœur à connaître des cas, donc à en oublier un. Les fabriques `NkValueReal`, `NkValueVec`
et `NkValueText` évitent de remplir `numbers` à la main : un tableau rempli de travers donne une valeur plausible.

« Jamais renseignée » et « renseignée à vide » sont DEUX ÉTATS DIFFÉRENTS. L'état « jamais renseignée » a UNE SEULE
représentation, `type == NK_TYPE_INVALID`, et il ne s'écrit pas du tout dans le fichier : ce qui n'existe pas ne
produit aucune ligne, donc ne peut pas revenir en valeur par défaut silencieuse.

`Equals` compare bit à bit, sans tolérance : cette égalité sert à l'aller-retour de fichier et à l'annulation, où une
tolérance ferait passer pour identiques deux états que l'utilisateur distingue.

Une PROPRIÉTÉ de nœud ([[NkGraphProp]]) est ce qui n'est pas une entrée : l'opération d'un nœud Math, les arrêts
d'une rampe de couleurs, le chemin d'une image. Son nom est une CLÉ stable, jamais un libellé. Le modèle la porte, sans
quoi elle finirait dans un fichier à côté, désynchronisé.

### La famille d'une socket : un axe séparé du type

Un TYPE dit CE QUI PASSE. Une FAMILLE (`NkSocketFamily`) dit COMMENT ÇA SE BRANCHE. Elle commande trois
comportements : la compatibilité, l'arité d'une entrée, l'arité d'une sortie.

Le piège ressemble à une bonne idée : le registre de types est plat, on pourrait y enregistrer un type « exec » et
brancher exec sur exec sans toucher au cœur. Cela marcherait assez pour qu'on l'adopte, et pas assez pour servir :
l'entrée garderait « une seule source », la sortie « autant qu'on veut », et un croisement s'appellerait refus de
« type » au lieu de « famille ». Rien ne le signalerait.

`NK_SocketFamily_Data = 0` exprès : toute socket existante garde son sens, et un fichier ancien se relit inchangé.

L'acyclicité est UNIVERSELLE (Rodolf, 23/08/2026, le soir) : elle ne consulte pas la famille. Une boucle et une
machine à états sont des NŒUDS ; un fil d'exécution qui revient en arrière est refusé comme un fil de données
(`NkLinkError::NK_LinkError_Would_Cycle`).

La valeur d'une entrée non connectée (`NkSocket::defaultValue`) est rangée dans la socket, pas dans les propriétés du
nœud : rangée dans un sac de nœud, elle ne se retrouverait que par une CONVENTION DE NOMMAGE, qui finit toujours par
être violée (par un consommateur, un import, un renommage). Ici le lien entre la socket et sa valeur est structurel.

### Un lien désigne sa socket par son index : la mesure

La question a été posée le 23/08/2026 (« faire gagner des sockets à un nœud repointerait-il en silence les liens
suivants ? ») et MESURÉE (cas `graphe/index-de-prise-contre-nom` de NkMatGraphCheck). La réponse a deux moitiés :

- EN MÉMOIRE, la crainte est infondée : `AddSocket` ajoute à la fin, et aucune opération ne retire ni n'insère une
  socket. Un index attribué ne bouge pas.
- DANS LE FICHIER de version 1, elle était exacte : les sockets s'écrivaient dans l'ordre, et les lignes `lien` et
  `def` ne portaient QUE des nombres. Une socket glissée avant une autre décalait tout, sans que rien ne puisse s'en
  apercevoir. Depuis la version 2, liens et valeurs par défaut désignent leur socket par son NOM.

Versions du format `.nkgraph` (`NK_NKGRAPH_VERSION`, la version du MODÈLE, pas un détail de l'écrivain) :

| Version | Ce qu'elle ajoute |
|---|---|
| 1 | liens et valeurs par défaut désignent leur socket par son INDEX (encore lue, plus jamais écrite) |
| 2 | ils la désignent par son NOM |
| 3 | les types COMPOSITES portent leur définition : genre, membres ordonnés, empreinte (lignes `typec`, `typem`) |
| 4 | les sockets portent leur FAMILLE (ligne `sockf`, écrite seulement quand elle n'est pas `NK_SocketFamily_Data`) |
| 5 | les LIENS peuvent être qualifiés : `liensg` (graphe de condition) et `lienp` (réglages), écrits s'ils existent |

### Le lien qualifié

Une transition d'animation porte un paramètre, une condition, un seuil, une durée de fondu, et veut un mini-graphe de
condition. Deux besoins distincts : la CONDITION est un CALCUL (une référence de sous-graphe, `NkLink::subgraph`), les
RÉGLAGES sont des VALEURS (`NkLink::props`). Pas d'union typée : elle grossirait à chaque consommateur et casserait le
format de fichier à chaque ajout. Une indirection ne grossit pas. Le mécanisme de valeur est celui des nœuds,
réutilisé tel quel.

### Refuser en disant pourquoi

`Connect` rend une raison ([[NkLinkError]]), jamais un simple booléen : l'interface doit pouvoir DIRE pourquoi elle
refuse. Un croisement de familles n'est jamais un `NK_LinkError_Type_Mismatch` : les deux sockets peuvent porter le même type, et
parler de type enverrait l'auteur chercher une conversion qui n'existe pas.

### La validation : une passe, jamais une précondition

Jusqu'au 22/08/2026, le module avait deux portes qui ne disaient pas la même chose : `Connect` refusait cycle, type
et sens (l'invalide était impossible à construire par l'API), mais `Deserialize` ajoutait les liens sans contrôle
(l'invalide entrait librement par le FICHIER). C'est l'inverse de ce qu'il faut : un éditeur passe son temps dans des
états intermédiaires, et un fichier entré sans contrôle donne un graphe d'apparence saine qui échoue plus tard,
ailleurs. Le sens visé : l'invalide REPRÉSENTABLE et DÉTECTÉ. `Validate` rend des DIAGNOSTICS ([[NkGraphDiag]]), tous
à la fois, chacun désignant son nœud ou son lien.

## Membres

### `RegisterType`

Idempotent : deux consommateurs peuvent déclarer le même type, ils reçoivent le même identifiant. L'identifiant 0
reste réservé à « invalide ».

### `RegisterCompositeType`

Idempotent SI la structure est identique. En cas de conflit (même nom, autre structure, ou nom déjà déclaré comme
feuille), rend `NK_TYPE_INVALID` et nomme la différence dans `outErreur` : jamais un écrasement silencieux, qui ferait
dépendre le sens du graphe de l'ordre d'enregistrement. Un genre `NK_TypeKind_Leaf` est refusé.

### `IsValidQualifiedName`

Un nom qualifié s'écrit `espace::sous_espace::nom`, chaque partie commençant par une lettre ou `_`. Le cœur ne fait
que VÉRIFIER la forme : il ne résout rien, ne cherche pas dans un espace englobant, et n'a pas de `using`. Une
résolution implicite ferait changer de sens un même fichier selon l'espace ouvert au chargement.

### `AllowConversion`

Le consommateur déclare qu'un type peut en alimenter un autre (un flottant alimente un vecteur). Le cœur n'invente
jamais de conversion : la deviner donnerait des graphes qui « marchent » et calculent autre chose. Conversion
DIRIGÉE ; ignorée si l'un des types est invalide ou si les deux sont égaux.

### `ConversionAt`

L'énumération des conversions existe pour une raison précise : un sous-graphe créé pour un groupe tient son PROPRE
registre, et doit pouvoir relire les conversions du parent. Lecture seule.

### `AddSocket`

Refuse (rend faux) un nœud absent, un nom nul, un type invalide, ou un nom déjà pris dans la même direction. La
famille vaut `NK_SocketFamily_Data` par défaut : les appelants existants gardent leur sens.

### `RemoveNode`

Supprime le nœud ET toutes ses connexions : des liens pendants seraient pires qu'un refus, le graphe paraîtrait
valide et s'évaluerait faux.

### `SetSocketDefault`

La socket se désigne par son NOM et son SENS, jamais par son index. Le type de la valeur n'est PAS contrôlé ici :
`Validate` le signale (`NK_GraphIssue_Default_Type_Mismatch`).

### `SocketDefault`

Deux cas distincts : `nullptr` si le nœud ou la socket n'existe pas ; une valeur dont `IsSet()` est faux si la socket
existe sans valeur par défaut.

### `SetProp`

Poser deux fois la même clé REMPLACE : deux propriétés homonymes rendraient la lecture dépendante de l'ordre
d'insertion. Un nom vide est refusé.

### `RawNodeCount`

Parcours BRUT, nœuds morts compris, réservé aux traitements qui doivent voir toute la table (validation,
outillage). `NodeCount` ne compte que les vivants.

### `Connect`

Une entrée de DONNÉES n'accepte qu'une source : brancher une seconde REMPLACE la première. Une sortie
d'EXÉCUTION n'a qu'une suite : une seconde est refusée (`NK_LinkError_Exec_Output_Already_Bound`). Une entrée d'exécution peut
recevoir plusieurs fils.

### `LinkFamily`

La famille d'un lien est celle de sa socket source. Elle n'a plus d'appelant dans le cœur (l'acyclicité ne la
consulte pas) : ce qui en a besoin est dehors, le canevas, qui ne dessine pas un fil d'exécution comme un fil de
données.

### `LinkSubgraph`

`nullptr` si le lien n'existe pas ; chaîne vide s'il n'a pas de condition. Les deux cas sont distincts.

### `TopoSort`

Les producteurs avant les consommateurs. Rend faux s'il existe un cycle : c'est un REFUS, pas un ordre approché.
Évaluer un graphe cyclique boucle, ou donne un résultat qui dépend de l'ordre d'insertion.

### `Validate`

Rend le NOMBRE de problèmes (0 = sain) et les décrit TOUS, pas seulement le premier : réparer un fichier en le
rechargeant dix fois pour découvrir dix défauts est un supplice qu'aucun format ne mérite.

### `Serialize`

Format TEXTE, une directive par ligne : un graphe se relit, se compare avec `git diff` et se répare à la main. Un
format binaire ferait gagner des octets sur des fichiers de quelques kilo-octets.

### `Deserialize`

En cas de refus, `outErreur` NOMME ce qui manque (la socket demandée et son nœud), et le graphe est VIDÉ : un graphe
à moitié chargé porterait des nœuds justes et des liens faux. Une version de fichier inconnue est refusée en se
nommant.

### `Clear`

Retire nœuds, liens, conversions et noms de types, et remet les compteurs d'identifiants à 1. Attention (relevé le
24/12/2026, non corrigé ici) : la table interne des DÉFINITIONS de types composites n'est pas vidée. Après `Clear`,
un type ré-enregistré peut relire la définition qu'avait son index avant.
