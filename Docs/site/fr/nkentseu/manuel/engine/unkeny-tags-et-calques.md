---
titre: Unkeny : les tags et les calques
resume: Plusieurs tags et un calque par entité, comme Unity. Les noms se règlent dans le projet (64 tags, 32 calques et la matrice de collision) ; scènes et prefabs les gardent par nom. Détails, Outliner, scripts (C++, Lua, C#, Blueprint) et physique.
ordre: 52
cles: unkeny tag tags étiquette calque calques layer layers couche masque layermask matrice collision filtre outliner détails findbytag findwithtag hastag comparetag addtag removetag getlayer setlayer raycast rayon physique déclencheur prefab renommer
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Ce que c'est

Une entité porte **plusieurs tags** (« Ennemi », « Volant », « Boss ») et **un calque** (« Défaut », « Eau »,
« Joueur »). Un tag sert à **trouver** et à **reconnaître** : « tous les ennemis », « ce que je touche est-il un
bonus ? ». Un calque sert à **filtrer** : la physique (qui rencontre qui) et les rayons (ce qu'un rayon voit).

C'est le modèle d'Unity (`tag`, `layer`, la matrice de collision), avec une différence : une entité peut porter
**autant de tags que tu veux** (64 noms dans un projet).

## Les réglages du projet

**Fenêtre > Réglages du projet : tags et calques** :

- **Tags** : la liste des tags du projet (64 au plus). « Renommer » change le nom partout ; « Retirer » l'enlève
  aussi des entités de la scène ouverte (Ctrl+Z les rend).
- **Calques** : 32 places. Le calque 0, « Défaut », est fixe ; « Ignorer les rayons » (2), « Eau » (4) et
  « Interface » (5) sont prêts, comme dans Unity. Vider le nom d'une place la libère.
- **Matrice de collision** : une case par paire de calques. Une case vide : ces deux calques se **traversent**.
  « Tout touche tout » remet la matrice d'un projet neuf.

Ces réglages vivent dans le `.nkprojet` (clés `tags.liste`, `calques.liste`, `calques.sansContact`, `tags.alias`).

## Dans l'éditeur

**Détails**, sous le nom de l'entité, une seule rangée comme dans Unity :

- à gauche, les **Tags** : une puce par tag, sa croix le retire ; **+** ouvre une liste avec une recherche (tape le
  nom : un tag qui n'existe pas encore se crée, « Créer le tag … ») ;
- à droite, le **Calque** : la liste des calques du projet, et « Modifier les tags et les calques… ».

**Outliner** : le bouton **Filtre**, à gauche de « Entité », ne montre que les entités d'un tag ou d'un calque.

Chaque geste (ajouter, retirer, changer de calque) s'annule par **Ctrl+Z**.

## Dans les fichiers : toujours par nom

Une scène écrit `"tags": "Ennemi;Volant"` et `"calque": "Eau"`, jamais un numéro. Conséquences :

- **renommer** un tag ou un calque ne casse rien : l'ancien nom est retenu (un alias), une scène écrite avant le
  retrouve sous le nouveau ;
- **réordonner** la liste du projet ne change rien aux scènes ;
- une scène sans tags s'ouvre et s'enregistre **à l'identique** : rien de neuf n'est écrit.

Un **prefab** transmet ses tags et son calque à ses instances. Une instance peut les **surcharger** : une mise à
jour du prefab garde la surcharge (comme un autre champ).

Le joueur ne lit pas le `.nkprojet` : chaque scène emporte la table du projet (le bloc `tagsCalques`), écrite par
l'éditeur quand le projet a des tags ou des calques.

## Dans les scripts

| ce que tu veux | C++ (`Unkeny::Script`) | Lua, Python, C#, AngelScript (`Unkeny.`) | Blueprint |
|---|---|---|---|
| la première entité d'un tag | `FindByTag("Ennemi")` | `FindByTag("Ennemi")` | Find By Tag (tag, rang 0) |
| toutes | `FindAllByTag(tag, tableau, max)` (rend le nombre) | `FindAllByTag(tag)` rend le nombre ; `FindByTag(tag, i)` la i-ième | Count With Tag, puis Find By Tag (tag, i) |
| porte-t-elle un tag ? | `HasTag(e, "Boss")`, `HasTag("Boss")` (soi) | `HasTag(e, "Boss")` | Has Tag |
| ajouter, retirer | `AddTag(e, t)`, `RemoveTag(e, t)` | `AddTag(e, t)`, `RemoveTag(e, t)` | Add Tag, Remove Tag |
| le calque | `GetLayer(e)` (numéro), `GetLayerName(e, ...)` | `GetLayer(e)` (le nom) | Get Layer (nom, numéro) |
| changer de calque | `SetLayer(e, "Eau")` | `SetLayer(e, "Eau")` | Set Layer |
| un masque par noms | `LayerMask("Sol, Eau")` | `LayerMask("Sol, Eau")` | Layer Mask |
| un rayon filtré | `Raycast(ox, oy, dx, dy, distance, masque)` | `Raycast(ox, oy, dx, dy, distance [, masque])` | Raycast 2D By Layers |

Les entités d'un tag viennent **par identité croissante** : le même ordre à chaque partie.
Le masque d'un rayon par défaut : **tous les calques sauf « Ignorer les rayons »** (en Blueprint, un masque 0).
Un calque se crée dans les réglages du projet, pas par un script : `SetLayer` d'un nom inconnu rend faux.

```lua
local Tourelle = Unkeny.Script("Tourelle")
function Tourelle:EveryFrame(dt)
  -- viser le premier ennemi ; le rayon ne voit ni l'eau ni l'interface
  local cible = Unkeny.FindByTag("Ennemi")
  local vu = Unkeny.Raycast(0, 0, 1, 0, 20, Unkeny.LayerMask("Défaut, Sol"))
  if Unkeny.IsAlive(vu) and Unkeny.HasTag(vu, "Ennemi") then
    Unkeny.Print("en vue")
  end
end
```

## La physique

La matrice du projet est appliquée par le solveur : deux corps dont les calques ne se touchent pas **se
traversent**, et un **déclencheur** ne signale pas un corps d'un calque qu'il ne touche pas. Changer le calque d'une
entité (Détails, script) refait son corps aussitôt, vitesses gardées.

Les « couches » d'un collisionneur (Détails > Collision, seize par scène) restent ce qu'elles étaient : un réglage
fin d'une forme. Les deux filtres s'ajoutent : deux corps se rencontrent s'ils passent les deux.

## Les caméras et les lumières

Une **caméra** ne dessine que ses calques (Détails > Caméra, « Calques dessinés ») : une mini-carte sans l'interface,
une vue sans les fantômes. Une **lumière** n'éclaire que ses calques (Détails > Lumière, « Calques éclairés ») : un
sprite d'un autre calque garde l'ambiante. Les deux masques s'écrivent par nom, comme le reste ; « Tous les calques »
par défaut. La part de lumière d'un sprite se calcule à son centre : un très grand sprite reçoit une teinte unique.

## Les preuves

`UnkenyPlayer --banc-tags` et `UnkenyEditor --banc-tags-editeur` (la table, l'aller-retour, le renommage,
l'ancien fichier, les prefabs, la physique ; Détails, Outliner, réglages, Ctrl+Z), et le banc des scripts
(`--selftest`, cas a20 : les neuf fonctions en C++, Lua, Python, C#, AngelScript et Blueprint).
