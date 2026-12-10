---
titre: Unkeny : des os et une peau
resume: Plier une image comme un vrai bras. Tu poses des os sur le dessin, l'image devient une peau qui les suit, et le coude garde son épaisseur. À la souris, par commande, ou dans un script (C++, Lua, Python, C#, AngelScript, Blueprint).
ordre: 54
menu: Des os et une peau
rubrique: scene
cles: unkeny os squelette peau rig rigging skinning skeleton2d bone2d spriteskin maillage poids plier coude genou bras jambe buste pantin personnage volume setbonerotation setbones getboneposition resetbones animation script
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Plier un bras dessiné d'un seul morceau

Un personnage fait de petites images qui tournent montre ses coutures : au coude, on voit deux morceaux. Ici, le bras est **une seule image**, et elle se plie. Il faut deux choses :

- des **os** : des traits invisibles posés sur le dessin. L'un va de l'épaule au coude, l'autre du coude au poignet ;
- une **peau** : l'image, découpée en petits triangles qui suivent les os.

**Ce qu'il te faut** : l'image d'un bras **presque droit**, sur un fond transparent.

**Pas 1.** Pose l'image dans la scène, choisis l'objet, puis clique sur **Ajouter** dans les **Détails**. Écris `squelette` et clique sur **Squelette 2D vide (os à poser)**. La page **Maillage et squelette** s'ouvre. L'image y est déjà découpée en triangles.

**Pas 2.** Prends l'outil **Os** (touche B). Glisse de l'épaule au coude : le premier os est posé. Avec **Maj** enfoncée, glisse du coude au poignet : le deuxième est accroché au premier. Donne-leur un nom clair, `haut` et `bas`.

**Pas 3.** Prends l'outil **Poids** et clique sur **Plis : garder l'épaisseur**. Unkeny ajoute des points au coude, partage la peau entre les deux os et choisit le bon calcul.

**Pas 4.** Fais tourner l'os `bas`. Le bras se plie, le coude reste plein. Pour revenir au dessin, clique sur **Revenir au repos**. Ctrl+Z annule chaque geste.

## Linéaire ou volume gardé

Deux calculs existent, et le choix est sous le bouton **Plis** :

- **Linéaire** : le calcul habituel. À angle droit, le coude perd près d'un tiers de son épaisseur, comme un tuyau qu'on pince. Il convient à une queue, une corde, une herbe ;
- **Volume gardé** : le coude garde son épaisseur jusqu'à 120 degrés. Il convient à un bras, une jambe, un buste.

Une scène faite avant ce choix reste en linéaire : rien n'y change.

**Sa limite** : au-delà de 120 degrés, l'intérieur du pli rentre dans lui-même. Un vrai coude s'arrête vers 145 degrés : pour un pli aussi fermé, prévois une deuxième image.

## Faire bouger les os dans un script

Un os se désigne par son **nom**. Les angles se comptent **depuis le dessin** : 0, l'os est comme sur l'image. Ils sont en **radians** (un angle droit vaut 1,5708), et un angle positif tourne dans le sens inverse des aiguilles d'une montre.

Pose ce script sur l'objet du bras. Il salue :

```lua
local Salut = Unkeny.Script("Salut")

function Salut:BeforeFirstFrame()
  self.moi = Unkeny.Self()
  self.t = 0
end

function Salut:EveryFrame(dt)
  self.t = self.t + dt
  -- toute la pose en un appel : un nom, un angle, un nom, un angle...
  Unkeny.SetBones(self.moi, "haut", 1.2, "bas", 0.8 + 0.4 * math.sin(self.t * 8))
end
```

Les mêmes fonctions existent dans tous les langages :

| Ce que tu veux | La fonction |
|---|---|
| plier un os | `SetBoneRotation(e, "bas", 1.57)` |
| plier plusieurs os d'un coup | `SetBones(e, "haut", 0.4, "bas", 1.2)` ; 7 os au plus par appel en Lua, Python, C# et AngelScript ; une liste de noms et une liste d'angles en C++ |
| lire l'angle d'un os | `GetBoneRotation(e, "bas")` |
| déplacer un os (en mètres, depuis le dessin) | `SetBoneOffset(e, "haut", 0, 0.05)`, `GetBoneOffset` |
| étirer un os (1 : sa taille) | `SetBoneScale(e, "haut", 1.1, 0.9)`, `GetBoneScale` |
| revenir au dessin | `ResetBones(e)` |
| savoir où est un os dans la scène | `GetBonePosition(e, "bas")` pour son début, `GetBonePosition(e, "bas", 1)` pour son bout |
| savoir de combien il a tourné | `GetBoneWorldRotation(e, "bas")` |
| faire la liste des os | `HasSkeleton(e)`, `GetBoneCount(e)`, `GetBoneName(e, 0)` |

En Blueprint, ce sont les nœuds de la catégorie **Skeleton**. Cherche « os », « coude » ou « plier ».

Un nom d'os qui n'existe pas ne casse rien : la fonction rend faux, les autres os bougent, et le Journal dit une fois quel nom manque.

## Accrocher une main ou une tête

Une main, un pied, une tête ont souvent plusieurs dessins (poing fermé, main ouverte). Garde-les en **images séparées** et fais-les suivre le bout d'un os :

```lua
local SuisOs = Unkeny.Script("SuisOs")

function SuisOs:BeforeFirstFrame()
  self.moi = Unkeny.Self()
  self.bras = Unkeny.FindByName("Bras")
end

function SuisOs:AfterEveryFrame(dt)
  local p = Unkeny.GetBonePosition(self.bras, "bas", 1)
  if p ~= nil then
    Unkeny.Teleport(self.moi, p)
    Unkeny.SetRotation(self.moi, Unkeny.GetBoneWorldRotation(self.bras, "bas"))
  end
end
```

Mets le **pivot** de l'image de la main à l'endroit du poignet : c'est ce point qui se pose au bout de l'os.

## Savoir où en est l'animation

Quand un contrôleur d'animation joue les clips d'os, un script lit où il en est, sans compter les secondes à côté :

| Ce que tu veux | La fonction |
|---|---|
| l'état joué (« Sol/marche ») | `GetAnimState(e)` |
| où en est son clip, en secondes | `GetAnimTime(e)` : replié si le clip boucle, arrêté à sa durée sinon |
| la durée de ce clip | `GetAnimLength(e)` (0 pour un état sans clip) |
| savoir si un fondu se joue, et vers quoi | `GetAnimNextState(e)` : l'état d'arrivée, rien hors fondu |
| où en est le clip d'arrivée | `GetAnimNextTime(e)` |

Pendant un fondu de A vers B, `GetAnimState(e)` rend déjà B, et `GetAnimTime(e)` le temps du clip de B : le clip de B part de 0 au début du fondu. La condition `apres:1` d'une transition qui quitte B compte, elle aussi, depuis le début du clip de B. Exemple, attendre la fin d'un coup de pied :

```lua
if Unkeny.GetAnimState(moi) == "Coup" and Unkeny.GetAnimTime(moi) >= Unkeny.GetAnimLength(moi) then
  -- le coup de pied est fini
end
```

En Blueprint : les nœuds **Get Anim Time**, **Get Anim Length**, **Get Anim Next State** et **Get Anim Next Time** (catégorie **Animation**).

## Sans souris : par commande

Tout se fait aussi dans un fichier `.nkcmd` (un texte, une commande par ligne) :

```
ajouter-composant Bras sprite Contenu/Textures/bras.png
maillage Bras densite=8
os Bras haut de=(92,40) a=(95,300) repere=image
os Bras bas parent=haut de=(95,300) a=(90,560) repere=image
peau Bras
poser-os Bras bas=90
enregistrer-scene
```

Avec `repere=image`, les places sont des **pixels** de l'image, lus dans n'importe quel logiciel de dessin. Sans lui, ce sont des mètres autour du pivot de l'objet.

**Un vrai coude, un vrai genou.** Ce troisième calcul se choisit par commande : `melange=articule`. Le dehors du pli garde son arrondi, et les deux chairs se touchent dans le creux au lieu de se traverser. Il est éprouvé jusqu'à 120 degrés :

```
maillage Bras densite=10 marge=1
peau Bras melange=articule
poser-os Bras bas=110
verifier-peau Bras melange=articule retournes=0 etire=2.5
```

- `marge=1` : le bord de la peau dépasse l'image d'un pixel. Le contour que tu vois est alors celui du dessin, lisse, et non celui des triangles ;
- `retournes=0` et `etire=2.5` : la commande échoue si, **dans la pose du moment**, un triangle est retourné ou si une arête est étirée de plus de 2,5 fois.

**Cacher un membre dans un script** : `SetVisible` cache et montre la peau. L'image d'origine, que la peau remplace, reste masquée.

## Pour aller plus loin

- **Qui a le dernier mot** : à chaque image du jeu, l'animation passe d'abord, ton script ensuite. Si les deux bougent le **même** os, c'est le script qui gagne, et l'animation garde les autres. Tu peux donc animer un personnage entier et laisser un script viser avec un seul bras.
- **Combien d'os** : 32 par objet, 128 points et 240 triangles par peau. Un corps entier se fait en plusieurs objets : un buste, deux bras, deux jambes.
- **Dessiner pour plier** : un membre presque droit, d'épaisseur régulière autour du joint, sans ombre peinte dans le creux du coude.
- **Les réglages du pli** : `peau Bras zone=1.8 colonnes=7`. La zone est la longueur qui plie, en épaisseurs du membre. Plus courte, le coude est plus sec ; trop courte, il se froisse.
- **Les preuves** : `UnkenyEditor --banc-squelette` (le pli) et le banc des scripts (`--selftest`, cas a24).
