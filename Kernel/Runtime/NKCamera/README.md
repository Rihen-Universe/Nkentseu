# NKCamera

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech -->

## En bref (24/12/2026)

**Rôle.** La capture caméra de Nkentseu, sans bibliothèque standard dans le code commun. `NkCameraSystem` liste les
caméras, ouvre un flux, livre les images (rappel ou file), prend des photos, enregistre de la vidéo là où le dorsal
le permet, convertit les images en RGBA8 et pilote une caméra virtuelle (`NkCamera2D`) par l'orientation de
l'appareil. Au-dessus : `NkPhotoCamera`, l'appareil photo d'un jeu (permission, vue droite, photo, pause et reprise) ;
`NkPhotoImport`, qui fait d'une image venue du dehors une image sûre (examinée avant d'être décodée, redressée,
réduite, réécrite neuve) ; `NkPhotoPicker`, le sélecteur d'images du système, qui survit à la mort de l'application
pendant le choix. Un dorsal par plateforme (`Backend/`) : Media Foundation (Windows), AVFoundation (macOS et iOS),
Camera NDK (Android), la caméra de HarmonyOS, V4L2 (Linux), getUserMedia (Web), plus un dorsal vide (`Noop`) et une
caméra simulée pour les bancs (`Synthetic`).

**Dépendances.** `NKCore`, `NKPlatform`, `NKMath`, `NKMemory`, `NKContainers`, `NKLogger`, `NKThreading`, `NKTime`,
`NKWindow`, `NKImage`, `NKStream`, `NKFileSystem` (déclarées dans `NKCamera.jenga` par
`nkentseudependson` ; `NKCanvas`, que NKCamera n'emploie pas, en est retiré depuis le 30/12/2026). Construction
par Jenga depuis la racine.

**Noms.** Les noms du code sont en anglais, la documentation en français (blocs `/** @brief @param @return */`
au-dessus de chaque symbole public, `@ingroup` sur chaque type). Les tables du renommage de ce module sont
`Tools/EnglishNaming/tables/rename_NKCamera.tsv` (les noms français : locales, paramètres, fonctions internes, membres
privés des dorsaux, noms des cas de banc) et `rename_NKCamera_enum.tsv` (les valeurs d'énumération, rejouables avec
`nk_rename.py apply --table`) ; les valeurs s'écrivent `NK_CameraFacing_Back`, `NK_PhotoError_Too_Large`... Les
valeurs de `NkPixelFormat` (`NK_PixelFormat_NV12`...) appartiennent à NKWindow et suivent sa table.

**Exemple** (`Docs/exemples/Runtime/NKCamera/camera_synthetique.cpp` : compilé, lié, exécuté ; sa sortie est comparée
à `camera_synthetique.attendu`) :

```cpp
#include "NKCamera/NkPhotoCamera.h"
#include "NKCamera/Backend/NkSyntheticCameraBackend.h"
#include "NKContainers/String/NkPrint.h"

int main() {
    using namespace nkentseu;

    // Une scène connue, un capteur couché à 90 degrés au dos, comme sur un téléphone courant.
    NkSyntheticCameraBackend camera;
    NkPhotoCamera photo(&camera);
    NkPhotoCameraConfig config;
    config.facing = NkCameraFacing::NK_CameraFacing_Back;
    config.width = 640;
    config.height = 480;
    photo.Open(config);                 // rend tout de suite
    for (int32 i = 0; i < 6; ++i)
        photo.Update();                 // une fois par image du jeu : la vue passe en direct

    NkImage shot;
    if (photo.TakePhoto(shot))          // droite et sans miroir : 480 x 640
        NkPrintln("photo : {} x {}", shot.Width(), shot.Height());
    photo.Close();
    return 0;
}
```

**Où lire la suite.** Le guide de chaque classe : `Docs/reference/fr/NKCamera/` (`NkCameraSystem.md`,
`NkCameraFrame.md`, `NkPhotoCamera.md`, `NkPhotoImportResult.md`). L'état et les étapes du module :
[ROADMAP](ROADMAP.md). Les bancs : `tests/test_smoke.cpp`, `tests/test_photo.cpp`, `tests/benchmark_smoke.cpp` ;
l'essai à la main : `essai/main.cpp` (NkPhotoEssai).

**Pièges.** Le format d'une image est imposé par la plateforme (NV12, YUV420, BGRA8, YUYV, RGBA8) : le lire sur
`NkCameraFrame::format`, et convertir par `NkCameraSystem::ConvertToRGBA8()`. Défauts relevés, non corrigés (voir
`Tests/agents_14-10/refonte_defauts_trouves.md`) : les images de la file (`DrainFrameQueue`) ne reçoivent pas le
miroir demandé ; `NkMultiCamera::Stream` ignore `flipHorizontal` ; la conversion en RGBA8 ne lit pas
`stride` pour BGRA8, RGB8, YUYV et NV12 ; sous Windows, `CapturePhotoToFile` écrit un PPM. Les en-têtes Android,
HarmonyOS, Linux et Web ne s'analysent pas sous Windows (leurs SDK manquent).
