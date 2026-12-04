---
titre: Unkeny : Jouer et Simuler
resume: Jouer, c'est prendre le pion et regarder par la caméra du jeu ; Simuler, c'est laisser le monde tourner sous la caméra de l'éditeur, sans pion, en gardant la sélection, le glisser et l'inspecteur. Le passage de l'un à l'autre en cours de partie, la pause, l'arrêt qui rend la scène d'avant, et ce qu'un script en sait.
ordre: 48
cles: unkeny éditeur jouer simuler simulation simulate in editor play in editor pie sie pause arrêter éjecter f8 alt+s pion possession caméra minuterie modedejeu isplaying issimulating
---

# Jouer et Simuler

L'éditeur d'Unkeny lance une scène de deux façons, comme Unreal (« Play In Editor » et « Simulate In Editor »).

| | Jouer (Espace, ▶) | Simuler (Alt+S, ▷ évidé) |
| --- | --- | --- |
| Le monde avance (physique, scripts, animations, minuteries, effets) | oui | oui |
| Le pion est possédé : les touches, la souris et les manettes vont au jeu | oui | non |
| La vue | la caméra du jeu | la caméra de l'éditeur |
| La sélection, le glisser, le gizmo, l'inspecteur | non (la vue est au jeu) | oui, pendant que ça tourne |
| L'arrêt (Échap, ■) rend la scène d'avant | oui | oui |

La barre des boutons de lecture en a six : Jouer, Pause, Arrêter, Un pas, Éjecter, Simuler. La pastille de la barre
dit « EN JEU », « SIMULATION », « EN PAUSE » ou « SIMULATION EN PAUSE », et le bord de la vue prend sa couleur : vert en
Jouer, sarcelle en Simuler, ambre en pause.

## Simuler

Simuler depuis l'édition prend la même photo de la scène que Jouer. Le monde avance, mais personne ne joue : le jeu ne
prend jamais la main, même si tu cliques dans la vue, et ses actions restent à zéro. La caméra reste la tienne : la
molette zoome, le bouton du milieu déplace la vue. Tu peux choisir un objet qui tombe, le glisser ailleurs, ou changer
sa position dans les Détails : un corps rigide est téléporté, le solveur suit. Les Détails montrent les valeurs qui
bougent.

## Passer de l'un à l'autre en cours de partie

- De Jouer à Simuler (Alt+S, ou le bouton Simuler) : tu lâches le pion, la caméra de l'éditeur prend la main là où était
  celle du jeu, et la partie continue. Alt+S marche même quand le jeu a la main : la touche revient à l'éditeur.
- De Simuler à Jouer (Espace, F8 ou le bouton Jouer) : tu reprends le pion depuis l'état courant, et la vue revient à la
  caméra du jeu, qui a continué à part.

Rien ne repart de zéro au passage : les positions, les vitesses, les images comptées par les scripts et les minuteries
continuent. Une minuterie posée en Jouer avance aussi pendant que tu simules.

## La pause et l'arrêt

La pause vaut pour les deux. En Simuler, Alt+S met en pause et Alt+S reprend la simulation ; Espace, en pause, reprend
en Jouer. Un point d'arrêt d'un Blueprint met aussi en pause, et Continuer reprend le mode d'avant. Un pas (▶|) depuis
Simuler reste une simulation en pause.

Arrêter rend la scène d'avant le lancement, au bit près, que tu aies joué, simulé ou passé de l'un à l'autre : les
positions, les rotations, les vitesses et les variables des scripts.

## Ce qu'un script en sait

L'hôte des scripts dit le mode à chaque script : 0 en édition, 1 en Jouer, 2 en Simuler (la pause garde le mode qu'elle
suspend). L'éditeur le pose à chaque image, avant le pas du monde (`NkEditeurModeDeJeu`, puis
`NkHoteScripts2D::PoserModeDeJeu`) ; le jeu exporté dit toujours 1. Les scripts le lisent par `ModeDeJeu()`,
`IsPlaying()` et `IsSimulating()` (mineure 16 de l'interface des scripts, dans les cinq langages texte), et en Blueprint
par les nœuds « Is Playing » et « Is Simulating ». Un script qui ne doit agir que pour un joueur (un tutoriel, une caméra
qui suit le pion) teste `IsPlaying()`.

## Le banc

`UnkenyEditor --banc-simuler` le prouve sur le vrai chemin de l'éditeur : en Simuler un corps tombe, un script compte
ses images, une touche ou un clic n'arrive pas au script et le jeu n'a pas la main (en Jouer, la même touche arrive), la
caméra est celle de l'éditeur, le glisser déplace le corps qui tombe ; l'arrêt rend la scène au bit ; Jouer, Simuler,
Jouer garde la partie et la minuterie ; la pause fige ; 300 gestes mélangés, l'entité choisie détruite et le Blueprint
rechargé à chaud ne cassent rien. Ses contre-épreuves : `NK_WS_MUTATION=simuler-livre-entrees` (Simuler livre les
entrées) et `NK_WS_MUTATION=simuler-sans-restaurer` (l'arrêt garde la scène simulée) font rougir leur témoin.
