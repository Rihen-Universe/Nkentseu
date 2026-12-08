---
titre: Unkeny : le dash, le fantôme et la traînée
resume: Trois capacités 2D prêtes à poser sur un personnage. Le Dash (une ruée courte, ses charges et sa recharge, droit en l'air), le Fantôme (traverser les murs des couches choisies, sans être chassé du mur à la sortie) et la Traînée (un ruban qui suit l'entité et s'efface). En Blueprint comme en C++.
ordre: 42
menu: Dash, fantôme, traînée
rubrique: rendu
cles: unkeny dash ruée charge recharge fantôme traverser mur couche collision traînée ruban effet capacité plateforme corgi
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation : le dash se rue en vidant une charge, le fantôme traverse un mur, la traînée suit l'entité et s'efface.](images/unkeny-capacites-2d.svg)
  Raison : un schéma ou une ancienne capture en tête de page, remplacés par les figures de cette page.
-->

## Donner un dash à ton personnage

Cette page t'apprend à donner trois capacités 2D à ton personnage : le dash, le fantôme et la traînée.

Le **dash** (une ruée courte et rapide) le fait foncer. Le fantôme lui fait traverser certains murs. La traînée dessine un ruban derrière lui. Chacune est un **composant** (un bloc de réglages posé sur l'objet).

**Pas 1.** Clique sur ton personnage dans l'**Outliner** (la liste des objets de la scène).

**Pas 2.** Dans les **Détails** (le panneau de droite), clique sur **Ajouter un composant** (ajouter un bloc de réglages). Tape « dash », puis choisis la ligne.

**Pas 3.** Règle le bloc **Dash**. **Vitesse** dit à quelle vitesse il fonce. **Duree** dit combien de secondes dure la ruée. **Recharge** dit combien de secondes pour retrouver une charge.

![Le bloc Dash dans les Détails : les lignes Vitesse, Duree, Recharge, Charges et Declencher sont encadrées.](images/unkeny-capacites-2d-p1-dash.webp)

Coche **Declencher** pour lancer le dash. Il part, puis la case se décoche toute seule.

## Bon à savoir

Le fantôme et la traînée s'ajoutent de la même façon.

Le fantôme ne traverse que les murs des couches choisies. Ici, le personnage fonce vers un mur. Fantôme éteint, le mur l'arrête. Fantôme actif, il passe de l'autre côté et se dessine à demi transparent.

![Avant et après : sans le fantôme, le personnage s'arrête contre le mur ; avec le fantôme actif, il le traverse et se dessine à demi transparent. Sous chaque vue, la ligne Actif du panneau Détails.](images/unkeny-capacites-2d-p2-fantome.webp)

La traînée est un effet visuel : la physique ne la voit pas. Active, elle laisse un ruban derrière le personnage qui fonce.

![Avant et après : sans la traînée, rien derrière le personnage ; avec la traînée active, un ruban bleu le suit. Sous chaque vue, la ligne Actif du panneau Détails.](images/unkeny-capacites-2d-p3-trainee.webp)

## Pour aller plus loin

**Trois capacités, trois composants**
Un jeu de plateforme 2D a besoin de capacités qui reviennent d'un jeu à l'autre. Unkeny en donne trois, chacune un composant que tu ajoutes à ton personnage (**Ajouter un composant**, puis tape `dash`, `fantôme` ou `traînée`) :

- **Dash 2D** : une ruée courte et rapide dans une direction ;
- **Fantôme 2D** : tant qu'il est actif, ton personnage traverse les murs des couches que tu as choisies ;
- **Traînée 2D** : un ruban qui suit ton personnage et s'efface derrière lui. C'est un effet visuel : la physique ne le voit pas.

Les trois passent dans « Jouer » et « Arrêter », dans le fichier de la scène et dans le jeu construit. Les scripts lisent et écrivent leurs champs par leur nom (par exemple `NkDash2D` et `declencher`).

La liste de ces capacités a été lue dans les extensions libres d'un moteur de plateforme connu (licence MIT, du C# pour Unity). Rien n'en est recopié : la forme est celle d'Unkeny.

**Le dash**
Pose **Déclencher** à vrai : le dash part au pas de physique suivant, puis la case retombe toute seule.

- **Vitesse** (14 unités par seconde) et **Durée** (0,15 s) : la distance parcourue est vitesse × durée, ici 2,1 unités ;
- **Direction** : où aller, par exemple l'axe que le joueur tient. Laisse (0 ; 0) pour aller du côté où le personnage regarde : à gauche si son **Miroir 2D** est retourné, sinon à droite ;
- **Charges** (1 à 8) : les dashs possibles d'affilée. Chaque charge revient après **Recharge** secondes (0,6 s) ;
- **Sans gravité** : coché, un dash en l'air file droit, sans tomber ;
- **Élan à la fin** : la part de la vitesse gardée quand le dash finit (0 : arrêt net).

Pendant le dash, la case **En dash** est vraie. Un second **Déclencher** pendant un dash, ou sans charge, est refusé et compté dans **Refus** : une avalanche d'appuis ne fait jamais qu'un dash à la fois.

Comment il avance : à chaque pas de physique, le dash pose la **vitesse** du corps rigide. C'est donc le solveur qui le déplace, et il l'arrête contre un mur, comme une marche. Il ne téléporte pas. La gravité est compensée d'avance (le solveur l'ajoute, puis déplace le corps), si bien que la chute pendant un dash aérien reste sous le millimètre. Sans corps rigide, le dash passe par la vitesse simple de l'entité, sans collision.

**Le fantôme**
Le fantôme laisse ton personnage traverser certains murs, pas tous. Tu choisis lesquels par leur **couche de collision** :

1. mets les murs qu'on peut traverser sur une autre couche, par exemple la couche 2 (le collisionneur du mur, **Couche** = 2) ;
2. sur le fantôme, **Couches** = 2 (un bit par couche : 2 pour la deuxième, 6 pour la deuxième et la troisième) ;
3. coche **Actif** : il traverse ces murs, et seulement eux. Les autres l'arrêtent toujours.

Autres réglages :

- **Durée** : le fantôme s'éteint tout seul après ce temps (0 : il reste actif tant qu'on ne l'éteint pas) ;
- **Pendant le dash** : il est actif pendant le dash de la même entité, et seulement à ce moment. Un dash à travers un mur, puis le personnage redevient solide ;
- **Opacité** : le dessin du personnage pendant qu'il traverse (0,5 : à moitié transparent).

**La sortie sûre.** Éteint au milieu d'un mur, ton personnage serait chassé du mur d'un coup par le solveur, souvent très loin. Le fantôme attend donc d'être sorti : il reste fantôme (la case **Coincé** est vraie) tant que sa boîte touche encore un mur traversé, puis redevient solide.

Le collisionneur de ton personnage n'est jamais modifié : c'est le masque donné au solveur qui perd les couches choisies. La scène que tu enregistres reste donc juste, même si tu l'arrêtes au milieu d'une traversée.

**La traînée**
- **Points** (2 à 32) et **Vie** (0,3 s) : combien de points le ruban garde, et combien de temps chacun reste avant de s'effacer ;
- **Épaisseur au début** et **Épaisseur à la fin** : large au pied du personnage, fine au bout de la queue ;
- **Couleur** : l'opacité diminue jusqu'au bout de la queue ;
- **Décalage** : où le ruban s'accroche, depuis l'origine de l'entité ;
- **Pendant le dash** : le ruban ne prend des points que pendant un dash (la traînée d'une ruée) ;
- **Couche** : l'ordre de dessin, comme pour un sprite.

Un personnage immobile ne remplit pas le ruban : il s'efface en une vie.

**Depuis un script**
En Blueprint, le nœud **Set Component Field (Boolean)** pose `declencher` sur le composant `NkDash2D` ; **Get Component Field (Boolean)** lit `enDash`. Un dash du côté où il regarde (le Miroir 2D) :

1. l'action `Dash` pressée (`Is Action Pressed`) → un `Branch` ;
2. Vrai → `Set Component Field (Boolean)` : composant `NkDash2D`, champ `declencher`, valeur cochée.

En C++, la direction peut suivre l'axe 2D que le joueur tient :

```cpp fragment
// Un dash vers l'axe tenu ; sans axe (0 ; 0), du cote ou il regarde.
SetFieldVec2(Self(), "NkDash2D", "direction", Vec2(GetActionValue("Deplacer"), GetActionValue("Deplacer.y")));
if (IsActionPressed("Dash")) {
    SetFieldBool(Self(), "NkDash2D", "declencher", true);
}
// Un fantome le temps d'une porte : il s'eteint seul apres 2 secondes.
SetFieldFloat(Self(), "NkFantome2D", "duree", 2.f);
SetFieldBool(Self(), "NkFantome2D", "actif", true);
```

**Ce qui est prouvé**
Le banc `UnkenyEditor --banc-capacites` vérifie, chaque témoin avec sa contre-épreuve :

- le dash : 2,1 unités au sol puis l'arrêt ; en l'air, une chute sous 5 mm (24 mm si la gravité n'était pas compensée) ; un seul dash à la fois et la recharge ; deux charges ; le côté du miroir ; l'arrêt contre un mur ;
- le fantôme : le mur de la couche choisie traversé, celui d'une autre couche non ; éteint, il est arrêté ; éteint dans un mur, il attend d'en sortir sans être chassé ; sa durée ; pendant le dash seulement ; « Jouer » puis « Arrêter » au milieu d'une traversée ; son dessin à demi transparent ;
- la traînée : elle suit l'entité, large et opaque au pied, fine et pâle au bout ; immobile, elle s'efface ; « pendant le dash » ;
- la robustesse : une entité détruite pendant son dash, 64 entités qui déclenchent à chaque pas pendant 10 s avec des valeurs absurdes (NaN, négatives), le fichier de la scène.

