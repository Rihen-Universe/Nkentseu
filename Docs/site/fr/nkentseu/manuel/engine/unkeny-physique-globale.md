---
titre: Unkeny : la gravité de la scène, par objet et par zone
resume: Une seule gravité pour toute la scène, que tu lis et changes à tout moment ; puis ses exceptions. Par objet, l'échelle de gravité (0 l'annule, un négatif l'inverse) et la physique coupée (l'objet ne bouge plus, mais reste un obstacle). Par zone, une Zone de gravité qui remplace ou s'ajoute à celle de la scène, avec une priorité. Comme dans Unity, Godot et Unreal.
ordre: 43
menu: Gravité de la scène
rubrique: scene
cles: unkeny gravité gravity scène monde physique échelle gravityScale apesanteur inverser couper geler freeze simulated zone area2d priorité planète attraction script
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Ancienne figure, retirée de l'affichage, fichier gardé :
- ![Animation : une bille tombe sous la gravité de la scène ; par objet, l'échelle 0 la laisse en place et -1 la fait monter ; une zone la pousse de côté.](images/unkeny-physique-globale.svg)
  Raison : un schéma animé en tête de page, qui ne montre pas l'interface.
-->

## Une physique pour la scène, des exceptions pour les objets

Cette page t'apprend à régler la **gravité**, la force qui fait tomber les objets. Tu la règles pour la scène, pour un objet, puis pour un endroit.

Une scène d'Unkeny a **une seule gravité**. Elle s'applique à tout ce qui tombe : les corps rigides et la matière (corps mous, fluides, sable). Tu la règles sur la ligne **Gravité (m/s²)** de l'onglet **Monde**, visible seulement si la scène contient de la matière. Un script peut la changer.

Exceptions :

| Ce que tu veux | Unkeny | Unity | Godot | Unreal |
| --- | --- | --- | --- | --- |
| Changer la gravité de toute la scène | gravité de la scène | `Physics2D.gravity` | gravité par défaut | gravité du monde |
| Un objet sans gravité, ou qui tombe vers le haut | échelle de gravité | `gravityScale` | `gravity_scale` | Enable Gravity |
| Un objet qui ne bouge plus du tout | physique coupée | `simulated` | `freeze` | Simulate Physics |
| Une gravité différente dans un endroit | zone de gravité | (un effecteur) | `Area2D` | (un volume) |

## La gravité de la scène

Elle se mesure en mètres par seconde au carré. `(0 ; -9,81)` est celle de la Terre : Y négatif fait tomber. `(0 ; 0)`, c'est l'espace. `(3 ; 0)` pousse tout vers la droite.

Quand tu la changes, Unkeny la change **partout à la fois** : pour les corps rigides et pour la matière. Les objets endormis (posés, immobiles) sont réveillés : si tu inverses la gravité, une caisse posée part vers le haut.

Les gestes du personnage suivent la gravité **du moment**. Sur une échelle, il ne glisse pas quand la gravité change. Sa chute garde son facteur, et son dash aérien file droit.

## Par objet : l'échelle de gravité

Le **Corps rigide** (le composant qui laisse la physique bouger l'objet) a un réglage **Gravité (x)**, l'échelle de gravité. Voici où le trouver.

**Pas 1.** Choisis l'objet dans l'Outliner (la liste des objets de la scène). Dans le panneau Détails, clique sur **Ajouter**, puis sur **Corps rigide**.

![Le menu Ajouter du panneau Détails, avec « Corps rigide » encadré.](images/unkeny-physique-globale-p1-ajouter-corps-rigide.webp)

**Pas 2.** Dans la barre « Rechercher une propriété », écris `gravit`. Le réglage **Gravité (x)** apparaît, à 1 par défaut.

![Le composant Corps rigide filtré sur « gravit » : le réglage « Gravité (x) », à 1.000, encadré.](images/unkeny-physique-globale-p1-gravite-echelle.webp)

Cette valeur multiplie la gravité que l'objet subit :

- **1** : normal ;
- **0** : il ne tombe plus, mais il se laisse pousser et heurter ;
- **0,5** : il tombe deux fois moins vite, comme sur la Lune ;
- **-1** : il tombe vers le haut.

Les autres objets ne sont pas touchés. L'échelle est gardée dans le fichier de la scène.

## Par objet : la physique coupée

Ajoute le composant **Physique coupée** (ou appelle-le depuis un script) : l'objet s'arrête net, là où il est. Il reste **visible** et il reste un **obstacle** : une caisse lâchée dessus s'y pose. Rien ne le pousse plus, ni la gravité, ni les chocs.

Retire-le : l'objet repart. Avec **Garder vitesse** coché (par défaut), il reprend la vitesse qu'il avait quand tu l'as coupé, comme une pause. Décoché, il repart immobile.

Ce n'est pas la case **Actif** : un objet éteint disparaît aussi de l'écran. Un objet coupé reste là.

## Par zone : la zone de gravité

Crée une entité vide, place-la, et ajoute-lui le composant **Zone de gravité**. Tout corps rigide dont le **centre** est dedans subit sa gravité ; en sortant, il retrouve celle de la scène.

- **Forme** : 0 rectangle (**Demi taille**), 1 cercle (**Rayon**). La zone suit la position, la rotation et l'échelle de son entité ;
- **Mode** : 0 **remplace** la gravité de la scène, 1 **s'ajoute** à elle ;
- **Gravité** : sa valeur, dans le repère du monde. Par défaut `(0 ; 0)` : une zone d'apesanteur ;
- **Vers centre** : coché, la zone **attire** vers son centre avec l'**Intensité** donnée, comme une petite planète (la **Gravité** est alors ignorée) ;
- **Priorité** : quand des zones se chevauchent, la plus haute décide d'abord. Une zone qui s'ajoute laisse décider la suivante ; une zone qui remplace arrête tout (les zones plus basses et la scène ne comptent plus) ;
- **Actif** : décoché, la zone ne fait rien.

L'échelle de gravité de l'objet compte aussi dans une zone : à 0, rien ne l'attire.

Les zones agissent sur les **corps rigides**. La matière (corps mous, fluides) garde la gravité de la scène.

## Pour aller plus loin

### Dans les scripts

Un script peut **couper** la physique de son objet, la **changer pour lui seul** (son échelle de gravité), ou la
changer pour **toute la scène**. Les mêmes noms servent dans les six façons de scripter. Sans entité, la fonction
parle de **soi** (l'objet qui porte le script).

| ce que tu veux | C++ (`Unkeny::Script`) | Lua, Python, C#, AngelScript (`Unkeny.`) | Blueprint |
| --- | --- | --- | --- |
| lire la gravité de la scène | `GetSceneGravity()` (un `Vec2`) | `GetSceneGravity()` (un Vec2, `.x` et `.y`) | Get Scene Gravity |
| la changer pour toute la scène | `SetSceneGravity(Unkeny::Vec2(0, 9.81f))` | `SetSceneGravity(0, 9.81)` ou `SetSceneGravity(Vec2)` | Set Scene Gravity |
| lire l'échelle d'un objet | `GetGravityScale(e, repli)`, `GetGravityScale()` (soi) | `GetGravityScale(e)` (nil si l'objet n'a pas de corps rigide) | Get Gravity Scale (échelle, lu) |
| la changer pour un objet | `SetGravityScale(e, 0)`, `SetGravityScale(0)` (soi) | `SetGravityScale(e, 0)`, `SetGravityScale(0)` (soi) | Set Gravity Scale |
| sa physique est-elle coupée ? | `IsPhysicsFrozen(e)`, `IsPhysicsFrozen()` | `IsPhysicsFrozen(e)` ; sans argument : soi | Is Physics Frozen |
| la couper, la rétablir | `SetPhysicsFrozen(e, true)`, `SetPhysicsFrozen(false)` (soi) | `SetPhysicsFrozen(e, true)`, `SetPhysicsFrozen(false)` | Set Physics Frozen |
| la gravité en un point | `GetGravityAt(Unkeny::Vec2(x, y))` | `GetGravityAt(x, y)` ou `GetGravityAt(Vec2)` | Get Gravity At |

`GetGravityAt` compte les **zones** : c'est la gravité que subirait, en ce point, un objet d'échelle 1. Une valeur
non finie (ou plus grande que 10^30), un objet sans **Corps rigide** : la fonction rend faux, et le Journal dit pourquoi.

### Un objet qui flotte

Pose ce script sur l'objet : il ne tombe plus, mais il se laisse pousser. Les autres objets tombent comme avant.

```cpp fragment
class Flotte : public Unkeny::Script {
    public:
        void BeforeFirstFrame() override {
            SetGravityScale(0.f); // soi
        }
};
NK_UNKENY_CLASSE(Flotte)
```

```lua
local Flotte = Unkeny.Script("Flotte")
function Flotte:BeforeFirstFrame()
  Unkeny.SetGravityScale(0)
end
```

```python
import Unkeny
class Flotte(Unkeny.Script):
    def BeforeFirstFrame(self):
        Unkeny.SetGravityScale(0)
```

```csharp
public class Flotte : Unkeny.Script {
    public void BeforeFirstFrame() {
        Unkeny.SetGravityScale(0);
    }
}
```

```angelscript
class Flotte : Unkeny::Script {
    void BeforeFirstFrame() {
        Unkeny::SetGravityScale(0);
    }
}
```

En Blueprint : sous **Before First Frame**, un nœud **Set Gravity Scale** (entité : **Self**, échelle : 0).

### Un objet qui inverse la gravité de toute la scène

Pose ce script sur un objet : dès le début de la partie, tout ce qui tombait part vers le haut. Les zones de gravité,
elles, gardent la leur.

```cpp fragment
class Inverseur : public Unkeny::Script {
    public:
        void BeforeFirstFrame() override {
            const Unkeny::Vec2 g = GetSceneGravity();
            SetSceneGravity(Unkeny::Vec2(g.x, -g.y));
        }
};
NK_UNKENY_CLASSE(Inverseur)
```

```lua
local Inverseur = Unkeny.Script("Inverseur")
function Inverseur:BeforeFirstFrame()
  local g = Unkeny.GetSceneGravity()
  Unkeny.SetSceneGravity(g.x, -g.y)
end
```

```python
import Unkeny
class Inverseur(Unkeny.Script):
    def BeforeFirstFrame(self):
        g = Unkeny.GetSceneGravity()
        Unkeny.SetSceneGravity(g.x, -g.y)
```

```csharp
public class Inverseur : Unkeny.Script {
    public void BeforeFirstFrame() {
        var g = Unkeny.GetSceneGravity();
        Unkeny.SetSceneGravity(g.x, -g.y);
    }
}
```

```angelscript
class Inverseur : Unkeny::Script {
    void BeforeFirstFrame() {
        auto g = Unkeny::GetSceneGravity();
        Unkeny::SetSceneGravity(g.x, -g.y);
    }
}
```

En Blueprint : sous **Before First Frame**, **Get Scene Gravity**, puis **Set Scene Gravity** avec le vecteur dont tu
as changé le signe du Y.

Pour un levier, mets les deux mêmes lignes dans **Every Frame**, sous la condition de ton choix (une action pressée,
un contact) : chaque appui inverse la gravité de nouveau.

### Le contrôleur d'un corps mou

Un **corps mou** (une gelée, une balle molle) se pilote avec le **Contrôleur de corps mou**, comme un personnage avec
le sien. Les fonctions sont les mêmes, avec « SoftBody » à la place de « Character » :
`HasSoftBodyController(e)`, `AddSoftBodyController(e)`, `RemoveSoftBodyController(e)`,
`GetSoftBodyControllerValue(e, "vitesseMax")`, `SetSoftBodyControllerValue(e, "vitesseMax", 3.5)`, et pour les deux
noms de parties `GetSoftBodyControllerText(e, "partiePoussee")`, `SetSoftBodyControllerText(e, "partieSol", "Pieds")`
(23 caractères au plus ; "" : tout le corps). En Blueprint : **Has / Add / Remove Soft Body Controller**, **Get / Set
Soft Body Controller Value**, **Get / Set Soft Body Controller Text**.

Les réglages : `vitesseMax`, `acceleration`, `freinage`, `controleAir`, `vitesseSaut`, `coyote`, `tamponSaut`,
`penteMax`, `redressement` (de 0, il roule, à 1, il se tient droit), `actif`, `actionX`, `actionSauter` ; `auSol` et
`sauts` se lisent seulement. `facteurVitesse`, `facteurSaut`, `grimpe` et `actionMonter` n'existent que pour un
personnage : la fonction rend faux. On ne peut ajouter ce contrôleur qu'à un corps mou qui n'a pas déjà un contrôleur
de personnage.

### Ce qui est vérifié

Le banc `--banc-gravite` d'UnkenyEditor (joué aussi par `--selftest`) mesure tout cela : la chute suit la gravité écrite au millième de mètre près, un objet d'échelle 0 ne bouge pas d'un millionième pendant que son voisin tombe, un objet coupé ne bouge pas puis repart avec sa vitesse, une zone change l'accélération dedans et la rend dehors, les priorités, l'attraction vers un centre, et la règle d'une seule gravité. Chaque mesure a sa contre-épreuve : le défaut, introduit exprès, la fait échouer.
