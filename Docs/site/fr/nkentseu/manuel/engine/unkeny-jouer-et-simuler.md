---
titre: Unkeny : Jouer et Simuler
resume: Jouer, c'est prendre le pion et regarder par la caméra du jeu ; Simuler, c'est laisser le monde tourner sous la caméra de l'éditeur, sans pion, en gardant la sélection, le glisser et l'inspecteur. Le passage de l'un à l'autre en cours de partie, la pause, l'arrêt qui rend la scène d'avant, et ce qu'un script en sait.
ordre: 48
menu: Jouer et Simuler
rubrique: demarrer
cles: unkeny éditeur jouer simuler simulation simulate in editor play in editor pie sie pause arrêter éjecter f8 alt+s pion possession caméra minuterie modedejeu isplaying issimulating
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle de unkeny-guide-essai (07/12/2026) : de vraies captures de l'éditeur, chacune juste après la
phrase qu'elle montre, sa légende dessous. L'ancienne figure est retirée de l'affichage ; son fichier reste dans images/ :
- ![Depuis l'édition, Jouer prend le pion et la caméra du jeu ; Simuler fait tourner le monde sous la caméra de l'éditeur.](images/unkeny-jouer-et-simuler.svg)
  Raison : un schéma, pas l'interface ; les vraies captures montrent les boutons, le bord de la vue et la barre d'état.
-->

# Jouer et Simuler

Cette page t'apprend à lancer ta scène dans l'éditeur, de deux façons : **Jouer** et **Simuler**.

Avec **Jouer**, tu joues : le jeu prend le **pion** (l'objet que tu diriges) et la caméra du jeu. Avec **Simuler**, le monde tourne, mais personne ne joue. Tu gardes la caméra de l'éditeur.

| | Jouer (Espace) | Simuler (Alt+S) |
| --- | --- | --- |
| Le monde avance (physique, scripts, animations, minuteries) | oui | oui |
| Les touches et la souris vont au jeu | oui | non |
| La vue | la caméra du jeu | la caméra de l'éditeur |
| Tu peux choisir et glisser un objet | non | oui |
| Arrêter rend la scène d'avant | oui | oui |

## Les boutons de lecture

Dans la barre du haut, six boutons lancent la lecture. Ils n'ont pas de texte : pose la souris sur l'un d'eux et une bulle dit ce qu'il fait. Jouer est le triangle vert, Simuler est le dernier bouton à droite.

![La barre du haut : le bouton Jouer (triangle vert) et le bouton Simuler (à droite), encadrés.](images/unkeny-jouer-et-simuler-barre.webp)

Entre les deux, quatre boutons : la pause, l'arrêt, le pas et l'éjection de la caméra. Voici leurs bulles.

![Les quatre bulles : « Mettre le jeu en pause », « Arrêter le jeu et revenir à l'édition », « Avancer d'une image (jeu en pause) » et « Éjecter la caméra du joueur » (F8).](images/unkeny-jouer-et-simuler-bulles.webp)

## Jouer

Clique sur le triangle vert. Sa bulle dit « Jouer la scène ».

La vue prend un bord vert, et un bandeau dit « LE JEU A LA MAIN ». Échap rend la main à l'éditeur.

![Pendant Jouer : le bord de la vue est vert et le bandeau « LE JEU A LA MAIN » est encadré, comme le bouton Jouer.](images/unkeny-jouer-et-simuler-jouer.webp)

## Simuler

Clique sur le bouton Simuler, ou appuie sur Alt+S. Sa bulle dit « Simuler la scène sans joueur ».

Le bord de la vue devient sarcelle (un bleu-vert). Ni les touches ni les clics n'arrivent au jeu : la molette zoome et le bouton du milieu déplace la vue.

![Pendant Simuler : le bord de la vue est sarcelle et le bouton Simuler, encadré, est allumé.](images/unkeny-jouer-et-simuler-simuler.webp)

Tu peux choisir un objet qui tombe et le glisser ailleurs. Tu peux aussi changer sa position dans les **Détails** (le panneau qui montre les valeurs de l'objet choisi).

## Passer de l'un à l'autre

- De Jouer à Simuler : appuie sur Alt+S. Tu lâches le pion et la partie continue.
- De Simuler à Jouer : appuie sur Espace, sur F8 ou sur Jouer. Tu reprends le pion là où il en est.

Rien ne repart de zéro : les positions, les vitesses et les minuteries continuent.

## La pause et l'arrêt

Clique sur le bouton jaune, celui de la pause (« Mettre le jeu en pause »), pour figer le monde. Le bord de la vue devient ambre (un jaune orangé).

![En pause pendant une simulation : le bord de la vue est ambre et le bouton de pause, encadré, est allumé.](images/unkeny-jouer-et-simuler-pause.webp)

La barre d'état, en bas à gauche, dit où tu en es : « EN JEU », « SIMULATION » ou « SIMULATION EN PAUSE ».

![La barre d'état dans les trois cas : EN JEU, SIMULATION et SIMULATION EN PAUSE.](images/unkeny-jouer-et-simuler-etats.webp)

Le bouton carré rouge (« Arrêter le jeu et revenir à l'édition ») rend la scène d'avant le lancement, exactement comme elle était. C'est vrai que tu aies joué, simulé ou passé de l'un à l'autre.

## Pour aller plus loin

### Ce qu'un script en sait

L'hôte des scripts dit le mode à chaque script : 0 en édition, 1 en Jouer, 2 en Simuler (la pause garde le mode qu'elle
suspend). L'éditeur le pose à chaque image, avant le pas du monde (`NkEditeurModeDeJeu`, puis
`NkHoteScripts2D::PoserModeDeJeu`) ; le jeu exporté dit toujours 1. Les scripts le lisent par `ModeDeJeu()`,
`IsPlaying()` et `IsSimulating()` (mineure 16 de l'interface des scripts, dans les cinq langages texte), et en Blueprint
par les nœuds « Is Playing » et « Is Simulating ». Un script qui ne doit agir que pour un joueur (un tutoriel, une caméra
qui suit le pion) teste `IsPlaying()`.

### Le banc

`UnkenyEditor --banc-simuler` le prouve sur le vrai chemin de l'éditeur : en Simuler un corps tombe, un script compte
ses images, une touche ou un clic n'arrive pas au script et le jeu n'a pas la main (en Jouer, la même touche arrive), la
caméra est celle de l'éditeur, le glisser déplace le corps qui tombe ; l'arrêt rend la scène au bit ; Jouer, Simuler,
Jouer garde la partie et la minuterie ; la pause fige ; 300 gestes mélangés, l'entité choisie détruite et le Blueprint
rechargé à chaud ne cassent rien. Ses contre-épreuves : `NK_WS_MUTATION=simuler-livre-entrees` (Simuler livre les
entrées) et `NK_WS_MUTATION=simuler-sans-restaurer` (l'arrêt garde la scène simulée) font rougir leur témoin.
