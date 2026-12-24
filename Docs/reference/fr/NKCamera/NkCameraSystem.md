---
classe: NkCameraSystem
---
# NkCameraSystem

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

La façade unique de la capture caméra : un dorsal de plateforme, une caméra ouverte à la fois, la dernière image, une
file d'images, la photo, l'enregistrement et la caméra virtuelle.

## Description

Le dorsal est choisi à la compilation (`NkCameraBackend`) : Media Foundation sous Windows, AVFoundation sous macOS et
iOS, Camera2 du NDK sous Android, ohcamera sous HarmonyOS, V4L2 sous Linux, getUserMedia sur le Web, et un dorsal vide
ailleurs. L'application appelle elle-même `Init()` puis `Shutdown()` : personne ne le fait pour elle.

Une caméra s'ouvre par son rang dans la liste de `EnumerateDevices()` (champ `deviceIndex` de [[NkCameraConfig]]).
Pour changer de caméra : `StopStreaming()` puis `StartStreaming()` avec le nouveau rang. Pour en ouvrir plusieurs à la
fois : [[NkMultiCamera]], qui donne un dorsal indépendant à chaque caméra.

Les images arrivent sur le fil du dorsal. Trois façons de les lire :

- `GetLastFrame()` copie la dernière image, sous verrou ;
- `SetFrameCallback()` appelle une fonction pour chaque image, sur le fil du dorsal ;
- `EnableFrameQueue()` puis `DrainFrameQueue()` : la file garde les dernières images, et la lecture rend la plus
  RÉCENTE puis vide la file.

Le format des pixels est IMPOSÉ par la plateforme (NV12 sous Windows, YUV420 sous Android, BGRA8 sous macOS et iOS,
YUYV sous Linux) ; `ConvertToRGBA8()` convertit sur place et applique une seule fois le miroir demandé par
`NkCameraConfig::flipHorizontal`.

L'enregistrement suit [[NkVideoRecordConfig]] : en suite d'images, `NkCameraSystem` écrit lui-même chaque image par
NKImage (`<chemin>_NNNNNN.png`, ou `.jpg` si le conteneur ou le codec vaut « jpg ») ; en vidéo, le dorsal encode ; en
mode automatique, la vidéo native est essayée d'abord, et la suite d'images la remplace si le dorsal refuse.

Défauts connus, laissés pour après la refonte : les images de la file ne portent pas la demande de miroir ;
`ConvertToRGBA8()` suppose des lignes serrées pour BGRA8, RGB8, YUYV et NV12 (le pas `stride` n'est pas lu).

Exemple compilé et lancé : `Docs/exemples/Runtime/NKCamera/camera_synthetique.cpp`.

## Membres

### `Init`

Prépare le dorsal et branche la réception des images. Sans effet si le système est déjà prêt.

### `StartStreaming`

Complète le réglage par `NkCameraConfig::Resolve()`, retient la demande de miroir pour chaque image, puis ouvre la
caméra `deviceIndex`. Rend faux si le système n'est pas prêt ou si le dorsal refuse ; la cause se lit par
`GetLastError()`.

### `DrainFrameQueue`

Rend l'image la plus récente de la file, puis vide la file : un lecteur lent ne prend pas de retard, il saute des
images.

### `CapturePhotoToFile`

Prend une photo par le dorsal, ou à défaut reprend la dernière image reçue, puis l'écrit par `SaveFrameToFile()`. Un
chemin vide devient `GenerateAutoPath("photo", "png")`.

### `UpdateVirtualCamera`

À appeler une fois par image. Le premier appel après l'activation prend l'orientation de référence ; les suivants
appliquent l'écart de lacet et de tangage, avec sensibilités, inversions et lissage, à la caméra 2D liée : en position
si `translationScale` est positif, sinon en rotation.
