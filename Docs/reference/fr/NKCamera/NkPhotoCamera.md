---
classe: NkPhotoCamera
---
# NkPhotoCamera

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

L'appareil photo d'un jeu : permission, ouverture, vue droite, changement de caméra, photo, pause et reprise, sur le
dorsal de la plateforme ou sur un dorsal fourni.

## Description

Rien n'attend : `Open()` rend tout de suite, et `Update()`, appelé une fois par image du jeu, fait avancer l'état
([[NkPhotoCameraState]]) : question de permission, ouverture, vue en direct, suspension, échec. Un seul fil l'utilise.

La permission se demande au moment de s'en servir. Un refus passé ne décide pas du présent : `Open()` redemande, et
c'est le système qui tranche. Chaque refus porte son code ([[NkPhotoCameraError]]), pour un message juste au joueur.

La vue (`GetPreview()`) est en RGBA8, DROITE quelle que soit la tenue du téléphone : l'angle vient de
`NkPhotoUprightAngle()` (inclinaison du capteur, rotation de l'écran, côté de la caméra). Elle est en miroir si
`mirrorFront` est vrai et si la caméra n'est pas celle du dos, comme dans une glace ; la photo (`TakePhoto()`) n'est
JAMAIS en miroir. La version de la vue augmente à chaque image neuve : on ne renvoie à la carte graphique que ce qui a
bougé.

Quand l'application passe derrière une autre, la caméra est RÉELLEMENT fermée, pour qu'une autre application puisse la
prendre : par `OnPause()`, ou, si le jeu l'oublie, par `Update()` lui-même. Au retour, elle se rouvre, sauf si la
permission a été retirée entre-temps.

Pour un banc, un aperçu d'éditeur ou un émulateur sans caméra, on donne au constructeur un
[[NkSyntheticCameraBackend]] : une scène connue (quatre quartiers de couleur et un disque noir), un capteur simulé et
des refus réglables. Exemple compilé et lancé : `Docs/exemples/Runtime/NKCamera/camera_synthetique.cpp`.

## Membres

### `Open`

Prépare le dorsal, puis ouvre si la permission est accordée, sinon pose la question. Vrai si la caméra s'ouvre ou si
la question est partie ; la suite se lit après `Update()`.

### `Update`

Avance l'état : arrière-plan, réponse de permission, panne du dorsal, délai de la première image, puis vue neuve.

### `TakePhoto`

La dernière image, droite et sans miroir. Faux si la vue n'est pas en direct.

### `OnPause`

Ferme la caméra pendant l'arrière-plan, sauf pendant la question de permission, qui met elle-même l'application en
pause.
