---
classe: NkVfxSystem
---
# NkVfxSystem

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un effet de particules complet : ses réglages communs et jusqu'à huit émetteurs, lus et écrits en texte `.nkvfx`.

## Description

`NkVfxSystem` est LA description d'un effet, la même pour tous les hôtes (Unkeny, Noge, NkAnimaEditor, NKScena,
NKCraft). Un système porte une graine, un plafond de particules, un repère et une dimension ; il contient des
[[NkVfxEmitter]]. Chaque émetteur dit comment ses particules apparaissent, vivent, bougent, grandissent, changent de
couleur et sont peintes, et porte des modules facultatifs : traînée, lumière émise, distorsion de chaleur, courbes,
images animées, sous-émetteurs, vent, lumière liée.

Le texte `.nkvfx` a une ligne par section et des paires `clé=valeur` ; `#` commente jusqu'à la fin de la ligne. Les
mots du texte sont en français et ne changent pas avec les noms du code. Un préréglage réel (`presets/etincelles.nkvfx`) :

```
nkvfx 2
systeme graine=1 plafond=1024 espace=monde dimension=2d
emetteur nom=etincelles graine=1 max=96
apparition debit=28 duree=1 rafale=0 boucle=oui zone=point rayon=0 largeur=0 decalageX=0 decalageY=0
vie min=0.4 max=1
mouvement vitesseMin=2 vitesseMax=4.5 direction=1.5707964 dispersion=0.75 gravite=6 frein=0.3 graviteX=0
taille debut=0.06 fin=0.02
couleur debut=FFF4C0FF milieu=FFA83CFF fin=FF400000
forme type=trait additif=oui
vent prise=0.8 souffle=0
fin
```

Les sections d'un émetteur, dans l'ordre d'écriture : `apparition`, `vie`, `mouvement`, `courbeVitesse`,
`courbeRotation`, `taille`, `courbeTaille`, `couleur`, `degrade`, `forme`, `images`, `vent`, `trainee`, `lumiere`,
`eclairage`, `distorsion`, `sousNaissance`, `sousMort`. Un module facultatif n'a une ligne que s'il est présent. Les
valeurs des choix : `espace` vaut `monde` ou `local` ; `dimension` vaut `2d`, `2.5d` ou `3d` ; `zone` vaut `point`,
`disque`, `ligne` ou `boite` ; `type` vaut `douce`, `trait`, `pleine` ou `ruban` ; un booléen vaut `oui` ou `non` ; une
couleur s'écrit `RRGGBBAA`.

**Deux versions.** L'écriture rend `nkvfx 2` ; la lecture prend aussi `nkvfx 1`. Chaque section et chaque clé porte la
version qui l'a introduite : une section ou une clé de la version 2 dans un texte `nkvfx 1` est refusée. Un texte v1
relu se réécrit en v2, avec les clés ajoutées à 0 et aucune ligne de module en plus.

**À l'octet.** L'écriture est canonique (ordre fixe, tous les champs des modules présents) : écrire, relire puis
réécrire redonne les mêmes octets. La lecture rend les mêmes valeurs au bit, flottants compris : un flottant s'écrit
avec le décimal le plus court (6 à 9 chiffres) que la lecture rend au bit.

**Stricte.** Une clé inconnue, un nombre mal formé, une valeur hors domaine, un module hors d'un émetteur, une version
autre que 1 ou 2, une courbe sans clé ou aux instants désordonnés : [[NkVfxReadText]] échoue, dit la ligne et la
raison dans [[NkVfxFormatError]], et rend un système par défaut (rien de partiel). Une faute de frappe ne devient jamais
un réglage ignoré en silence.

**Sous-émetteurs.** La cible d'un [[NkVfxModuleSubEmitter]] est le NOM d'un autre émetteur du même système. Une cible
inconnue, l'émetteur lui-même ou un cycle (a vers b vers a) sont refusés à la lecture et à l'écriture : une chaîne
d'effets se termine toujours.

Sans hôte ni allocation : le texte entre et sort par un tampon de l'appelant ; ouvrir le fichier est le travail de
l'hôte. Banc : `tests/test_format.cpp` (critères F1 à F7 ; F7 lit des textes v1).

## Membres

### `seed`

La graine du système. Chaque particule tire son hasard d'un hachage de cette graine, de celle de son émetteur et de son
indice de naissance : le même système rejoue toujours les mêmes particules.

### `cap`

Le plafond de particules vivantes, tous émetteurs confondus. Le producteur le borne aussi par la mémoire qu'on lui
donne : le plafond réel est `min(cap, capacité)`.

### `emitters`

Les émetteurs, dans l'ordre du texte ; seuls les `emitterCount` premiers comptent.
