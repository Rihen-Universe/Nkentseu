---
classe: NkCameraFrame
---
# NkCameraFrame

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une image livrée par la caméra : taille, format imposé par la plateforme, horodatage, rang, pas de ligne, étendue des
couleurs, miroir demandé et octets.

## Description

Le format n'est jamais choisi par l'application : chaque plateforme impose le sien (NV12 sous Windows, YUV420 sous
Android, BGRA8 sous macOS et iOS, YUYV sous Linux, RGBA8 sur le Web). Il se lit sur `format`, et
`NkCameraSystem::ConvertToRGBA8()` convertit. Le réglage d'ouverture ([[NkCameraConfig]]) n'a donc plus de champ de
format : trois applications demandaient RGBA8 et recevaient autre chose.

L'étendue des couleurs ([[NkColorRange]]) est DÉCLARÉE par le producteur de l'image : pleine (0 à 255) ou réduite
(16 à 235 pour la luminance). La conversion choisit sa formule par l'étendue, jamais par le format. Une étendue non
déclarée reste « inconnue » : la conversion applique alors l'ancien choix (pleine pour YUV420, réduite pour les autres)
et l'écrit une fois par format dans le journal.

Le miroir horizontal (`flipHorizontal`) est une DEMANDE du réglage, reportée sur l'image par `NkCameraSystem` ; il
s'applique une seule fois, à la conversion en RGBA8. L'image brute d'un capteur est géométriquement vraie : c'est
la seule utilisable pour la réalité augmentée, la calibration ou la mesure.

Sur un téléphone, le capteur n'est presque jamais monté droit : son inclinaison se lit sur
`NkCameraDevice::sensorOrientation` (souvent 90 au dos d'un appareil Android). [[NkPhotoCamera]] s'en sert pour
redresser l'image.

Pour choisir un mode parmi ceux qu'annonce une caméra, `NkCameraChooseMode()` prend l'exact, sinon le mode de moindre
coût : l'écart de surface, quatre fois plus cher quand le mode est trop petit, plus une pénalité quand le rapport
largeur sur hauteur s'écarte de plus de 0,02. Un mode un peu trop petit peut donc battre un mode beaucoup plus grand
qui couvre la taille demandée. Prendre le premier de la liste donnait, sur un téléphone, la taille maximale du capteur.

## Membres

### `range`

L'étendue des composantes, déclarée par le producteur ; « inconnue » par défaut, et c'est voulu.

### `flipHorizontal`

Le miroir demandé ; remis à faux par la conversion, pour qu'une seconde conversion ne retourne pas l'image une
seconde fois.

### `stride`

Les octets d'une ligne de pixels. Attention : la conversion en RGBA8 ne le lit pas pour BGRA8, RGB8, YUYV et NV12.

### `DefaultStride`

Le pas de ligne par défaut : 4 octets par pixel en RGBA8 et BGRA8, 3 en RGB8, et 4 pour tout autre format, valeur de
repli qui ne décrit pas un format YUV.
