---
classe: NkGraphDocument
---
# NkGraphDocument

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un document de plusieurs graphes nommés : des sous-graphes réutilisables, et le plan aplati qu'on évalue.

## Description

### Pourquoi un document plutôt qu'un graphe qui en contient d'autres

Un sous-graphe n'est pas « un graphe rangé dans un nœud » : c'est une BRIQUE NOMMÉE, définie une fois et INSTANCIÉE
plusieurs fois. Tu corriges le groupe une fois, et ses cinq instances se corrigent avec lui. Un nœud d'instance
porte le nom du graphe appelé dans son champ `subgraph`.

Techniquement, cela évite aussi qu'un [[NkNodeGraph]] se contienne lui-même : un type récursif que `NkVector` ne
peut pas instancier proprement.

### Les trois clés de structure

`NK_NODE_INSTANCE`, `NK_NODE_GROUP_IN` et `NK_NODE_GROUP_OUT` ne sont pas du « métier » (le cœur n'en a aucun) :
elles décrivent la structure DU GRAPHE lui-même, où il commence, où il finit, où il est instancié. Les nœuds
d'entrée et de sortie forment la frontière intérieure du groupe. Le cœur interdit les types du DOMAINE (texture, os,
son), pas la grammaire du graphe.

### Le plan aplati est le vrai livrable

Un consommateur ne veut pas parcourir des frontières de groupes à chaque évaluation. Il veut une liste linéaire où
les instances et les frontières ONT DISPARU, et où chaque entrée pointe directement sur l'étape qui produit sa valeur,
même si la source se trouve trois groupes plus loin. C'est ce que rend `BuildPlan`. Un plan qui garderait les
frontières obligerait chaque consommateur à refaire ce travail, et à le refaire autrement.

Une entrée libre a pour source `NK_EVAL_NO_SOURCE` (`0xFFFFFFFF`), et non 0 : 0 est l'index valide de la première
étape, et une sentinelle à 0 ferait lire la sortie de la première étape à chaque entrée libre, un défaut qui produit
un résultat plausible.

### Les erreurs

En cas d'échec, `NkEvalPlan::errorDetail` dit QUEL socket, DANS QUEL groupe : un code seul obligerait à chercher
soi-même dans un document qui peut compter des dizaines de groupes. `NK_PlanError_Interface_Mismatch` signale un nœud d'instance
dont les sockets ne correspondent plus à l'interface du groupe (nom absent, en trop, ou type différent). Ce cas
arrive dès qu'un groupe est modifié APRÈS avoir été instancié ; sans ce contrôle, une entrée se débrancherait sans
bruit.

### Regrouper et dégrouper (NkGraphGroup.h)

Rodolf l'a demandé le 22/08/2026 : « un groupe est un groupement de nœuds que l'utilisateur peut empaqueter pour
réutiliser à volonté comme des fonctions », et « le groupe résultat a des entrées et des sorties ». Ces entrées et
ces sorties ne se DÉCLARENT pas : elles se DÉDUISENT des fils qui traversent la frontière de la sélection
(`NkGroup`). `NkUngroup` fait l'inverse exact : grouper puis dégrouper rend le graphe identique, aux identifiants
près. `NkPlaceInstance` est la porte par laquelle une instance doit entrer : elle refuse la récursion tout de suite.

Pourquoi dans le cœur, et pas chez le consommateur : regrouper est une opération d'AUTORAT. Elle ne regarde que des
nœuds, des prises et des liens ; elle ne demande jamais ce qu'un type SIGNIFIE, seulement s'il est le même.

Pourquoi un fichier à part, et pas une méthode de plus de `NkGraphDocument` : ce fichier est le seul à savoir ce
qu'est « grouper ». Le document sait instancier et aplatir ; il n'a pas à savoir d'où viennent les groupes.

Le piège qui n'est pas dans l'énoncé : CHAQUE GRAPHE TIENT SON PROPRE REGISTRE DE TYPES ET SES PROPRES CONVERSIONS.
Un sous-graphe créé vide refuserait, à l'intérieur, un lien réel vers couleur que le parent acceptait, et le
regroupement perdrait un fil sans que rien ne le dise (`Connect` rend une erreur que personne ne lirait). Le registre
et les conversions sont donc RECOPIÉS avant tout le reste. Les identifiants de types ne sont pas garantis égaux d'un
graphe à l'autre : le contrôle d'interface compare les NOMS.

L'ordre des prises du groupe vient d'une propriété DU GRAPHE, jamais de l'ordre des clics : position verticale du
nœud interne, puis horizontale, puis l'indice de la prise, puis l'identifiant du nœud. Grouper deux fois la même
sélection donne donc deux nœuds de même forme.

`NkUngroup` ne supprime PAS la définition du sous-graphe : d'autres instances peuvent la désigner, et surtout le
document range ses graphes dans un vecteur indexé. En retirer un décalerait les index de tous les suivants, et chaque
`graph` déjà rangé dans un `NkEvalStep` désignerait le mauvais graphe. La purge des définitions inutilisées est une
opération à part.

Attention en écrivant ce genre d'opération : `AddGraph` peut réallouer la table des graphes, et toute référence
obtenue par `GraphAt` AVANT cet appel devient pendante. Redemande le graphe après la création.

## Membres

### `BuildPlan`

Aplatit le document à partir de la racine (`SetRoot`). Les nœuds d'instance et de frontière disparaissent du plan.
En cas d'échec, les étapes sont vidées (un plan partiel serait pire qu'aucun plan) mais le message de
`errorDetail` est gardé : c'est tout ce qui reste à montrer.

### `Serialize`

Le texte commence par `nkgraphdoc 1`, puis `racine <index>`. Chaque graphe est précédé d'une ligne `graphe <nom>`,
et son contenu reste EXACTEMENT le format `.nkgraph` d'un graphe seul, en-tête comprise : un document se découpe en
graphes autonomes, qu'on peut extraire et relire un par un.

### `Deserialize`

Vide le document, puis relit le texte écrit par `Serialize`. Rend faux seulement si le texte est nul ou ne commence
pas par `nkgraphdoc`. Attention : le résultat de chaque graphe relu n'est pas regardé. Un graphe mal formé reste VIDE
(`NkNodeGraph::Deserialize` vide tout en cas de refus), et le document rend pourtant vrai. Un nom déjà lu reprend
la même place (voir `AddGraph`) : le graphe relu ensuite remplace le premier.
