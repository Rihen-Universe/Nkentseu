# NKCamera : Roadmap

Documentation du code (30/12/2026) : chaque déclaration publique des en-têtes
porte son bloc Doxygen ; le relevé du module rend 0 déclaration sans `@brief`.
Les surcharges des dorsaux renvoient à l'interface par `@copydetails`.
Reste à faire : remettre les accents dans les commentaires écrits sans accents.

État actuel (mai 2026) : module **livré** sur P1+P2. Capture caméra physique cross-platform avec backend par OS sélectionné via macros. Backends production sur Windows (Media Foundation), Linux (V4L2), Android (Camera2 NDK + MediaCodec), macOS (AVFoundation), iOS (AVFoundation + CMMotionManager), **Web (getUserMedia + Asyncify)**. Conversion formats unifiée RGBA8/BGRA8/RGB8/YUYV/NV12/**YUV420 I420**/**MJPEG** (via NkJPEGCodec). `SaveFrameToFile` réactivé via NKImage (PNG/JPG/BMP/TGA/QOI). Mode `NK_Mode_Image_Sequence_Only` cross-platform implémenté dans `NkCameraSystem` (sauve chaque frame en PNG/JPG numérotée). Interface renommée `NkICameraBackend`. Manquent encore : contrôles manuels avancés (ISO, exposition manuelle, balance custom), HDR multi-frame, filtres temps réel, détection visages/QR.

---

## Synthèse

| Phase / Composant | Statut | Effort | Priorité |
|-------------------|--------|--------|----------|
| Interface NkICameraBackend (contrat) | Livré | - | - |
| NkCameraTypes (device, config, frame, photo result, video config) | Livré | - | - |
| Pixel formats (RGBA8, BGRA8, RGB8, YUV420, NV12, YUYV, MJPEG) | Livré | - | - |
| Énumération devices + hot-plug callback | Livré | - | - |
| NkCameraSystem singleton + frame queue thread-safe | Livré | - | - |
| NkMultiCamera (plusieurs caméras simultanées) | Livré | - | - |
| Mapping caméra physique -> NkCamera2D virtuelle (IMU) | Livré | - | - |
| Smoothing yaw/pitch + sensitivity config | Livré | - | - |
| Backend Win32 (Media Foundation) | Livré | - | - |
| Backend Linux (V4L2) | Livré | - | - |
| Backend Android (Camera2 NDK + MediaCodec H.264) | Livré | - | - |
| Backend macOS (AVFoundation + AVAssetWriter) | Livré | - | - |
| Backend iOS (AVFoundation + CMMotionManager IMU) | Livré | - | - |
| Backend Emscripten (getUserMedia + canvas + ASYNCIFY) | Livré | - | - |
| Backend Noop (headless, tests) | Livré | - | - |
| Capture photo (CapturePhoto + CapturePhotoToFile) | Livré | - | - |
| Enregistrement vidéo (StartVideoRecord) | Livré | - | - |
| Mode NK_Mode_Image_Sequence_Only (fallback PNG/JPG cross-platform) | Livré | - | - |
| Contrôles : AutoFocus, AutoExposure, AutoWhiteBalance | Livré | - | - |
| Contrôles : Zoom, Flash, Torch, FocusPoint | Livré (mobile) | - | - |
| Conversion frame -> RGBA8 (ConvertToRGBA8) | Livré | - | - |
| Conversion YUV420 I420 / NV12 / YUYV / MJPEG -> RGBA8 | Livré | - | - |
| Orientation IMU (mobile/XR) | Livré (iOS/Android/Linux IIO) | - | - |
| Save frame to file (PNG/JPG/BMP/TGA/QOI via NKImage) | Livré | - | - |
| Exposition manuelle / ISO / shutter speed | TODO | L | P2 |
| Balance des blancs custom (température, teinte) | TODO | M | P3 |
| HDR multi-frame (bracket exposure) | TODO | L | P3 |
| Filtres temps réel (denoise, sharpen, color grade) | TODO | L | P3 |
| Détection visages / QR / AR markers | TODO | L | P3 |
| Tests unitaires complets par backend | Partiel | M | P2 |

Légende : Livré · Partiel · En cours · TODO · Abandonné

---

## Tableau plateforme × backend

| Plateforme | Backend | Statut | API native | Vidéo recording | Photo | IMU | LOC |
|------------|---------|:------:|------------|:---:|:---:|:---:|----:|
| Windows desktop | NkWin32CameraBackend | Livré | Media Foundation (mf/mfplat/mfreadwrite) | Livré | Livré | non | 443 |
| Linux | NkLinuxCameraBackend | Livré | V4L2 (videodev2) | Livré (ffmpeg pipe ou RAW fallback) | Livré | Partiel (sysfs IIO) | 761 |
| Android | NkAndroidCameraBackend | Livré | Camera2 NDK + MediaCodec + MediaMuxer (JNI) | Livré | Livré | Livré (Android Sensor) | 836 |
| macOS | NkCocoaCameraBackend | Livré | AVFoundation + AVAssetWriter | Livré (H.264) | Livré | non | 99 |
| iOS | NkUIKitCameraBackend | Livré | AVFoundation + CMMotionManager | Livré | Livré | Livré | 80 |
| Emscripten / Web | NkEmscriptenCameraBackend | Livré | getUserMedia + canvas.getImageData + ASYNCIFY (setInterval pump) | NK_Mode_Image_Sequence_Only uniquement | Livré (depuis frame courante) | non | ~310 |
| Autre / serveur / UWP / Xbox | NkNoopCameraBackend | Stub (toujours échec) | aucune | non | non | non | 39 |

Total backends : 7 ; tous compilent et fonctionnent sur leur cible. UWP et Xbox utilisent actuellement le Noop.

---

## Tableau formats de capture

| Format pixel | Lecture native | Conversion vers RGBA8 | Notes |
|--------------|:--:|:--:|-------|
| RGBA8        | Livré | identité | Output cible canonique |
| BGRA8        | Livré (macOS/iOS) | Livré | swap canaux |
| RGB8         | Livré | Livré | ajout alpha 255 |
| YUV420 (I420 planar) | Livré (Linux V4L2, Android) | Livré | Y plane + U plane + V plane, BT.601 |
| NV12         | Livré (Android, Windows MF) | Livré | semi-planar Y + UV entrelacé, BT.601 |
| YUYV / YUY2  | Livré (Linux V4L2, Win32 MF) | Livré | packed Y0 U Y1 V, BT.601 |
| MJPEG        | Livré (V4L2, MF) | Livré | décodage via NkJPEGCodec (NKImage) : sortie RGB24/GRAY8 puis padding alpha |
| NV21         | Possible côté Android | À côté de I420 | swap U/V avant appel à ConvertToRGBA8 |

---

## Livré

### Phase 1 : Types et contrat
- `NkICameraBackend` interface complète : cycle de vie, énumération, streaming, photo, vidéo, contrôles, infos session, orientation IMU, [NkICameraBackend.h](src/NKCamera/NkICameraBackend.h)
- `NkCameraDevice` avec modes (width × height × fps × format)
- `NkCameraConfig` avec presets (QVGA, VGA, HD, FHD, 4K) + auto-focus / exposure / white balance
- `NkCameraFrame` avec timestamp, stride, accès pixel RGBA helper
- `NkVideoRecordConfig` avec modes NK_Mode_Auto / NK_Mode_Video_Only / NK_Mode_Image_Sequence_Only
- `NkCameraState` machine d'état (CLOSED / OPENING / STREAMING / RECORDING / PAUSED / ERROR)
- Callbacks : `NkFrameCallback`, `NkCameraHotPlugCallback`

### Phase 2 : Système central
- `NkCameraSystem` singleton avec sélection backend à la compilation : [NkCameraSystem.h](src/NKCamera/NkCameraSystem.h)
- `NkCameraSystem::EnumerateDevices` + hot-plug callback
- Streaming avec callback + queue thread-safe (`EnableFrameQueue`, `DrainFrameQueue`)
- `GetLastFrame` mutex-protégé
- `NkMultiCamera` pour ouvrir plusieurs caméras simultanément (un backend par stream)

### Phase 3 : Mapping caméra virtuelle (IMU -> NkCamera2D)
- `SetVirtualCameraTarget` + `SetVirtualCameraMapping`
- `VirtualCameraMapConfig` : yawSensitivity, pitchSensitivity, translationScale, invertX/Y, smoothing factor
- Référence d'orientation capturée à l'activation -> mouvements relatifs
- Lissage exponentiel `mSmoothedYaw / mSmoothedPitch` via lerp
- `UpdateVirtualCamera(dt)` à appeler chaque frame

### Phase 4 : Backends natifs production-ready
- **Windows / Media Foundation** : énumération `MFEnumDeviceSources`, sélection par index via `ActivateObject`, IMFSourceReader, threading dédié, formats négociés
- **Linux / V4L2** : scan `/dev/video*`, `VIDIOC_QUERYCAP`, mmap buffers, IMU via `/sys/bus/iio/devices/iio:device*`, vidéo via pipe ffmpeg (fallback RAW)
- **Android / Camera2 NDK** : `ACameraManager`, `ACameraCaptureSession`, `AImageReader` (RGBA_8888 / YUV_420_888), encodage H.264 via MediaCodec + MediaMuxer JNI, capteurs Android pour IMU
- **macOS / AVFoundation** : `AVCaptureSession` + `AVCaptureVideoDataOutput`, enregistrement H.264 via `AVAssetWriter`, delegate Objective-C dans `.mm`
- **iOS / AVFoundation + CMMotionManager** : pipeline AVCapture similaire macOS + IMU yaw/pitch/roll via Core Motion, photo capture + focus point + torch + zoom

### Phase 5 : Capture photo + enregistrement vidéo
- `CapturePhoto` : frame courante capturée vers `NkPhotoCaptureResult`
- `CapturePhotoToFile` (mobile / desktop natif)
- `StartVideoRecord` / `StopVideoRecord` avec config codec (h264 / aac / mp4 par défaut)
- Le mode NK_Mode_Auto choisit la meilleure voie native disponible
- `GetRecordingDurationSeconds`

### Phase 6 : Contrôles caméra physique
- AutoFocus, AutoExposure, AutoWhiteBalance (toggle)
- Zoom (level multiplicatif)
- Flash + Torch (mobile)
- FocusPoint normalisé (tap-to-focus mobile)
- `GetOrientation` retourne yaw/pitch/roll + accel x/y/z

---

## En cours / TODO immédiat

### Conversion YUV haute performance
- Chemin SIMD (SSE2 / NEON / WASM SIMD) pour YUYV / NV12 / YUV420 : actuellement scalaire 100% portable
- Support BT.709 (HD) explicite : actuellement BT.601 par défaut (correct SD mais légèrement off pour HD)
- Path de conversion intégrée NV21 (variante Android où U et V sont inversés par rapport à I420)

### Démos
- 3 démos livrées sous `Applications/NkCameraDemos/` : Viewer (1 caméra plein écran), Multi (2x2 split-screen via NkMultiCamera), FormatTest (génération + conversion YUYV/NV12/YUV420/MJPEG cross-format)
- Validation runtime restante : tester chaque démo sur Win32 / Linux V4L2 / Android Camera2 / Emscripten getUserMedia

### Documentation
- Migration nommage interface : `INkCameraBackend` -> `NKICameraBackend` (convention `NKI` pour interfaces moteur), puis `NkICameraBackend` (30/12/2026, refonte : le préfixe `NkI` des autres interfaces). Le doc historique `docs/NKENTSEU_PRODUCTION_ANALYSIS_2026.md` n'a pas été mis à jour (snapshot temporel).

---

## À venir / À ajouter (futur proche)

### Contrôles manuels avancés
- Exposition manuelle (shutter speed)
- ISO / gain manuel
- Balance des blancs custom (température Kelvin + teinte)
- Plage focus manuel (loin / proche)
- HDR multi-frame (bracket exposure puis fusion)

### Pipeline post-traitement
- Filtres temps réel (denoise NLM, sharpen unsharp mask, vignette)
- Color grading (LUT 3D 17×17×17)
- Stabilisation logicielle (optical flow basique)

### Audio sync
- Capture micro synchronisée pour l'enregistrement vidéo (actuellement `captureAudio` dans config mais pas implémenté partout)
- Lien avec NKAudio pour capture micro unifiée

### Détection / analyse
- Détection de visages (Haar cascades ou modèle léger)
- Lecture QR code / codes-barres
- Détection AR markers (ArUco)
- Background segmentation pour effet "green screen"

### Backends additionnels
- Backend libuvc générique cross-platform (USB Video Class direct)
- Backend OpenCV pour prototype rapide (optionnel)
- Backend NDI / Spout pour capture flux réseau

### Quirks restants
- Le mapping IMU -> caméra 2D n'utilise pas la translation (translationScale=0 par défaut) : la rotation seule fonctionne
- `SaveFrameToFile` détecte le format depuis l'extension via `NkImage::Save` ; les formats reconnus sont PNG, JPG, BMP, TGA, PPM, HDR, QOI, GIF, WebP, SVG. Une extension inconnue échoue silencieusement (retour `false`).

---

## Bugs / quirks connus

### ✅ DETTE PAYÉE (2026-08-15) : la plage est DÉCLARÉE, plus déduite

`NkCameraFrame::range` porte désormais l'étendue des composantes, et
`ConvertToRGBA8` choisit sa formule **par la plage, jamais par le format**.

**Trois états, et le troisième est le plus important.** `NkColorRange` vaut
`FULL`, `VIDEO` ou **`UNKNOWN`**. Un choix binaire aurait obligé chaque
producteur à mentir : celui qui ne déclare rien aurait reçu silencieusement
l'une des deux valeurs, et l'on aurait remplacé une coïncidence par une autre.
Avec `UNKNOWN`, un producteur qui n'a pas déclaré **se voit** : journalisé une
fois par format, jamais deviné. *Une valeur par défaut qui a l'air d'une mesure
est pire que pas de valeur.*

Déclaré à ce jour : le backend **Android** annonce `FULL` pour son YUV_420_888
ce que le décodage faisait déjà, donc **rien ne change à l'écran**. Les backends
poste de travail n'émettent pas de YUV420 (établi) ; leurs YUYV/NV12 restent
**non déclarés à dessein** : leur plage réelle n'a pas été mesurée, et
l'inventer serait exactement le défaut qu'on vient de corriger. Ils tombent donc
sur un repli explicitement historique, avec avertissement.

**Vérification** `NkCameraDemos --demo=format`, les quatre formats convertis,
et les PNG produits **bit pour bit identiques** avant et après (comparaison
d'empreintes MD5 sur un binaire reconstruit dans chaque état, pas un
raisonnement).

⚠️ **Cette première comparaison passait pour une raison insuffisante**, et c'est
noté ici parce que le piège est réutilisable : les trames synthétiques avaient
U = V = 128, donc **les termes de chrominance étaient multipliés par zéro**. Les
PNG étaient bit pour bit identiques : ils l'auraient été aussi avec les
coefficients de chrominance cassés. Un contrôle qui réussit pour une raison qui
n'est pas celle qu'on croit.

✅ **Comblé le jour même.** Les trois trames YUV de `--demo=format` sont
désormais en deux moitiés : moitié haute à chrominance neutre (contrôle de
LUMINANCE, tel qu'à l'origine), moitié basse à chrominance variable : U suit la
verticale, V suit l'horizontale (contrôle de CHROMINANCE). Valeurs tenues dans
[96, 160], **luminance comprise, pour qu'aucune sortie n'écrête** : un écrêtage
rendrait le même 0 ou le même 255 pour deux formules différentes et masquerait
l'écart cherché.

Refait avec ces trames, l'ancien et le nouveau convertisseur : deux binaires
reconstruits : rendent des sorties **identiques sur les quatre formats,
chrominance comprise**. Et les formats ne se confondent plus entre eux
(YUYV ≠ NV12 désormais : leur sous-échantillonnage chroma diffère réellement),
ce qui montre que la trame discrimine.

---

### Historique : l'énoncé de la dette, avant qu'elle soit payée

Depuis le 2026-08-14, l'**I420** est décodé en **plage complète**
(`R = Y + 1,402·(V−128)`, `NkCameraSystem.cpp:573`) alors que **YUYV** (l. 451) et
**NV12** (l. 525) restent en **plage réduite** (le `−16` et le `×1,164`). Rien
dans la signature n'exprime ce choix : la plage est déduite du format, en
silence.

**C'est correct aujourd'hui, et faux par construction.** Correct parce qu'un seul
producteur émet du YUV420 : le backend Android, qui livre bien de la plage
complète (établi, pas supposé : `grep NK_PIXEL_YUV420`, aucun autre émetteur).
Faux parce que rien ne le garantit : le jour où un second producteur livrera de
l'I420 en plage vidéo, l'image sera délavée et personne ne saura pourquoi. **Un
défaut latent, c'est exactement ça : juste par coïncidence de producteurs, pas
par construction.**

Ce qui a révélé la chose : avoir **lancé** `NkCameraDemos --demo=format` après
coup. Relire le correctif ne le montrait pas.

**Correctif prévu, non fait** : porter la plage dans `NkCameraFrame` (un champ
`NkColorRange { FULL, VIDEO }` renseigné par le backend) et faire choisir la
formule par la **plage**, jamais par le format. Différé volontairement pour ne
pas élargir un diff en cours de fusion : différé, pas abandonné.

### 🚫 ZÉRO-STL : la cible est « 0 STL », PAS « 0 `std::` » (2026-08-16)

⚠️ **Ne mesurez pas ce chantier avec `grep -c "std::"`.** Il compte deux
populations différentes, et le prochain agent lirait « il reste 30 occurrences »
sur un chantier terminé.

- **STL : à retirer** : ce qui alloue et gère des durées de vie à votre place
  conteneurs, chaînes, algorithmes, fils, verrous, `std::function`, pointeurs
  intelligents, `std::move`.
- **Bibliothèque C : tolérée** : `snprintf`, `time`, `fwrite`, `size_t`… Ce sont
  des fonctions et types **C**, simplement exposés dans `std` par les en-têtes
  `<cXXX>`. Le dépôt l'a déjà tranché : `NkChrono.cpp` revendique en tête de
  fichier « aucune dépendance STL : uniquement `<cstdio>` pour snprintf ».

**L'instrument juste : `tests/audit_stl.sh`**, deux colonnes, les deux listes de
motifs énumérées en clair, code de sortie 1 tant qu'il reste de la STL. Il
**ignore les commentaires** (un fichier converti qui explique ce qu'il a remplacé
cite forcément le nom retiré : le backend Win32 sortait à « 1 STL » alors qu'il
est à zéro : l'instrument mesurait sa propre documentation), et il **liste ce
qu'il n'a pas su classer** plutôt que de le compter au hasard.

**LA CIBLE, en toutes lettres : la colonne STL doit passer de 138 à 0. Les 30
occurrences de bibliothèque C RESTENT** : elles ne sont pas de la dette, et
personne ne doit lire « il reste 30 » comme un chantier inachevé.

**Relevé initial au 2026-08-16, commit `ba9cffa0`** *(occurrences, pas lignes : l'ancien
chiffre de « 140 » comptait des lignes ; deux prédicats différents ne se
comparent pas)* :

| fichier | STL | libC |
|---|---|---|
| `NkCameraSystem.cpp` | 42 | 0 |
| `Backend/NkLinuxCameraBackend.h` | 25 | 29 |
| `Backend/NkAndroidCameraBackend.h` | 24 | 0 |
| `Backend/NkEmscriptenCameraBackend.h` | 14 | 1 |
| `Backend/NkUIKitCameraBackend.mm` | 10 | 0 |
| `NkCameraSystem.h` | 7 | 0 |
| `Backend/NkCocoaCameraBackend.mm` | 6 | 0 |
| `Backend/NkUIKitCameraBackend.h` | 5 | 0 |
| `Backend/NkCocoaCameraBackend.h` | 3 | 0 |
| `NkCameraTypes.h` | 2 | 0 |
| **`Backend/NkWin32CameraBackend.h`** | **0** ✅ | 0 |
| **TOTAL** | **138** | 30 |

**✅ TERMINÉ : 138 → 0 au 2026-08-17. `audit_stl.sh` rend 0.**

⚠️ **Trois colonnes, et l'écart entre les deux dernières est le sujet.** Quand
tout le module sera converti, quelqu'un lira « module converti » et croira le
travail vérifié. *Converti* veut dire « le code est écrit » ; *compilé* veut dire
« un compilateur l'a lu » ; *exercé* veut dire « ça a tourné ». Les trois ne se
remplacent pas.

| fichier | STL | converti | compilé | exercé |
|---|---|---|---|---|
| `Backend/NkWin32CameraBackend.h` | **0** | ✅ | ✅ Windows | ✅ **oui** : 4 empreintes MD5 identiques, débit inchangé, Debug + Release |
| `Backend/NkAndroidCameraBackend.h` | **0** | ✅ | ✅ APK multi-ABI | ❌ **non** : téléphone absent d'`adb` |
| `Backend/NkLinuxCameraBackend.h` | **0** | ✅ | ❌ **non** : V4L2 absent de cette machine | ❌ non |
| `Backend/NkEmscriptenCameraBackend.h` | **0** | ✅ | ❌ **non** : chaîne Emscripten non installée | ❌ non |
| `Backend/NkCocoaCameraBackend.{h,mm}` | **0** | ✅ | ❌ **non** : Objective-C++ + SDK Apple | ❌ non |
| `Backend/NkUIKitCameraBackend.{h,mm}` | **0** | ✅ | ❌ **non** : idem | ❌ non |
| `NkCameraSystem.{h,cpp}` + `NkCameraTypes.h` | **0** | ✅ | ✅ Windows + Android | ✅ **oui** : c'est le code commun, exercé par le viewer et `--demo=format` |
| **TOTAL** | **0** *(+ 29 libC, qui restent et doivent rester)* | | | |

**Le point commun en dernier, et ce qu'il a demandé** : `std::queue` → `NkQueue`,
`std::unique_ptr` / `make_unique` → `memory::NkUniquePtr` / `NkMakeUnique`,
`std::function` (les deux rappels publics) → `NkFunction`, plus les verrous et
transferts. Le compilateur a signalé chaque écart de nom (`empty`→`Empty`,
`pop`→`Pop`, `get`→`Get`) : c'est le bon genre d'erreur, celle qui se voit.

⚠️ **Ce que vaut la vérification des quatre backends non compilables.** Je ne peux
ni les compiler ni les exercer ici. Ce que j'ai fait à la place, et qui ne le
remplace pas : un fichier de contrôle qui **appelle toutes les API du moteur
employées dans ces backends** `NkPath::GetDirectory/Combine`,
`NkDirectory::CreateRecursive`, `NkFile::ReadAllText`, `NkSort`, `NkMutex`,
`NkScopedLock`, `NkThread`, `NkVector::Assign`, `traits::NkMove` avec les mêmes
signatures. Il passe en analyse syntaxique.

*Cela prouve que les appels que j'ai écrits existent. Cela ne prouve pas que ces
backends compilent* : leurs en-têtes système (V4L2, Emscripten, SDK Apple) sont
absents de cette machine, et une erreur dans le code qui les entoure ne serait
pas vue. **La colonne « compilé » reste donc à NON pour ces quatre.**

**Ce que la conversion a exhumé, backend par backend :**

- **Android et UIKit portaient chacun une `std::condition_variable` notifiée mais
  JAMAIS attendue** `mPhotoCv`. Aucun `Wait` nulle part ; l'attente est une
  boucle de sommeil qui ne la consulte pas. *Une dépense pour personne* :
  l'inverse exact du réglage déclaré-et-non-honoré, et plus difficile à voir,
  parce qu'un `notify` a l'air de travailler. Retirées avec leur notification
  le comportement ne peut pas changer, puisque rien n'écoutait.
- **Deux `std::unique_lock` (Android, UIKit) servaient des boucles qui relâchent
  VOLONTAIREMENT le verrou** pendant leur sommeil, pour laisser un autre fil
  publier. Traduits en `Lock()`/`Unlock()` explicites : un verrou de portée les
  aurait tenus pendant l'attente et **aurait empêché exactement ce qu'on
  attend**. Ça aurait compilé, et ça aurait figé sous charge.
- **Linux** : `std::filesystem` → `NkPath` + `NkDirectory::CreateRecursive`,
  `std::ifstream` → `NkFile::ReadAllText`, `std::copy` → `memcpy`.
- **`std::sort` n'avait aucun équivalent** : `NkVector` ne sait pas trier, et le
  dépôt appelait `std::sort` jusque **dans NKContainers lui-même**. Ajouté à sa
  place `NKContainers/Utilities/NkSort.h` plutôt que contourné localement.

**Ordre convenu** : Win32 (fait), Android (fait, non exercé), puis les
non-exerçables, puis `NkCameraSystem` **en dernier** : 42 occurrences, le plus
gros du lot, et le point commun des six backends : le casser les bloque tous.
Avant de le déclarer fini, **vérification syntaxique des cinq backends non
exerçables**.

### 🔎 AUDIT DES RÉGLAGES FANTÔMES : *qui lit ce champ ?* (2026-08-15)

Trois réglages déclarés-mais-ignorés ont été trouvés en deux jours **sans les
chercher** : chacun révélé par un utilisateur qui butait dessus. Ce n'est plus
une série d'incidents, c'est une propriété du module : **ses réglages sont
déclarés avant d'être câblés, et rien ne le signale.** D'où cette passe, faite
une fois, champ par champ : *qui le lit ?*

| champ de `NkCameraConfig` | lecteurs | verdict |
|---|---|---|
| `deviceIndex`, `width`, `height`, `fps` | 15 / 42 / 39 / 12 | ✅ câblés |
| `preset` | `Resolve()` | ✅ câblé *(faux positif du premier relevé : `Resolve()` vit dans `NkCameraTypes.h`, que le filtre excluait)* |
| `facing` | 5 | ✅ câblé |
| `flipHorizontal` | 5 | ✅ **câblé le 2026-08-15** (voir ci-dessous) |
| `autoFocus` | 2 | ⚠️ **Android seulement** : ignoré sur Windows (voir plus bas) |
| **`outputFormat`** | **0** | ❌ **FANTÔME** |
| **`autoExposure`** | **0** | ❌ **FANTÔME** |
| **`autoWhiteBalance`** | **0** | ❌ **FANTÔME** |

⚠️ **`outputFormat` est le plus trompeur des trois.** Il n'est lu par personne,
mais **trois applications l'écrivent** `NKARDemo`, `CameraViewerDemo`,
`CameraMultiDemo` posent toutes `NK_PIXEL_RGBA8`. Elles croient donc demander du
RGBA8 ; les backends livrent du NV12 ou du YUV420, et chaque consommateur doit
appeler `ConvertToRGBA8` lui-même. Un champ que personne ne lit est un mensonge
d'API ; un champ que **plusieurs applications écrivent** en est un qui a déjà des
victimes.

`autoExposure` et `autoWhiteBalance` : jamais lus à l'ouverture du flux. Les
méthodes `SetAutoExposure()` / `SetAutoWhiteBalance()` existent et fonctionnent
ce sont les **champs de configuration** qui ne mènent nulle part.

**Verdict après enquête** (la mesure décide de la réparation, pas l'inverse) :

- **`outputFormat` → RETIRER, ne pas honorer.** Les trois applications testent
  `frame.format` et appellent `ConvertToRGBA8` : elles fonctionnent **par
  conception**, pas par accident. Et le format est **imposé par la plateforme**
  NV12 (Windows), YUV420 (Android), BGRA8 (Cocoa/UIKit), YUYV/MJPEG (Linux) :
  aucun backend ne peut livrer du RGBA8 sans convertir. « Honorer » reviendrait
  donc à refaire dans le système ce que le consommateur fait déjà, en le cachant.
  Le format réellement livré se lit sur `NkCameraFrame::format`.
- **`autoExposure` / `autoWhiteBalance` → câbler ou retirer.** Réglages morts :
  personne ne les écrit, personne ne les lit. Les méthodes
  `SetAutoExposure()` / `SetAutoWhiteBalance()` font le travail.

En attendant l'arbitrage, les trois champs portent **dans l'en-tête** un
avertissement disant ce qu'ils ne font pas. Un commentaire ne casse rien et
cesse de mentir immédiatement.

### 🔧 Le mécanisme, et son prix `tests/audit_reglages.sh`

Corriger quatre fantômes un par un ne dit rien du cinquième. Le moins cher qui
les transforme en bruit : **un script qui compte, pour chaque champ public,
combien de fois il est ÉCRIT et combien de fois il est LU.**

**Prix mesuré : 7,4 s d'exécution, ~55 lignes, aucun build.**

**Ce qu'il attrape** (rejoué sur l'état d'avant) : `outputFormat`,
`autoExposure`, `autoWhiteBalance`, et `flipHorizontal` soit **les quatre**.

⚠️ **Sa première version les manquait**, et c'est instructif : elle comptait
lectures et écritures ensemble, si bien que `outputFormat` sortait à
« 3 lecteurs, ok ». **Un grep ne distingue pas lire d'écrire**, et le pire cas du
module passait au vert. La séparation écrit/lu est tout l'intérêt du script :
*un champ écrit mais jamais lu est le mensonge le plus coûteux : il a déjà des
victimes, contrairement à un champ mort que personne ne touche.*

**Ce qu'il n'attrape PAS, écrit dans son en-tête pour qu'on ne s'y fie pas trop :**
- un champ **lu mais mal utilisé** : la plage de couleur était lue, seulement
  *déduite* du format ; il l'aurait déclarée saine ;
- un champ honoré sur une plateforme et ignoré sur une autre (`autoFocus`) : il
  le signale seulement comme « peu de lecteurs, à vérifier » ;
- **un faux positif sur 11 champs** : `preset` sort à 0 lecteur parce qu'il est
  lu par `Resolve()`, dans le fichier de déclaration que le script exclut. Le
  script **imprime son périmètre et son exclusion au-dessus de chaque résultat**,
  précisément pour que ce zéro soit relu et non cru.

### ✅ `flipHorizontal` est enfin APPLIQUÉ (2026-08-15)

Le champ existait dans `NkCameraConfig` depuis l'origine, se réglait, et
**personne ne l'appliquait** : vérifié, zéro consommateur dans tout le dépôt.
Deuxième réglage fantôme du module, après `autoFocus`.

Il fonctionne désormais par le même relais que la plage de couleur : **la
configuration le demande, la trame le transporte** (`NkCameraFrame::flipHorizontal`),
**la conversion l'applique** : donc quel que soit le format d'origine, sans
dupliquer le retournement dans les huit branches de `ConvertToRGBA8`.

Le drapeau **retombe à faux une fois appliqué**, et ce détail compte : une image
miroitée deux fois est identique à l'originale. Sans cette remise à zéro, une
double conversion ferait conclure que le réglage ne marche pas : alors qu'il
marche deux fois.

**Faux par défaut, et c'est un choix** : l'image brute d'un capteur est
géométriquement vraie, et c'est la seule utilisable pour de l'AR, de la
calibration ou de la mesure. Le miroir est un confort d'affichage de soi (la
convention des applications de visio), pas une correction. `NkCameraDemos
--demo=viewer --miroir` le montre ; validé à l'écran par Rihen.

### ⚠️ Windows `autoFocus` est une promesse d'API NON TENUE (2026-08-15)

`NkCameraConfig::autoFocus` vaut `true` par défaut et **le backend Win32 ne
contient aucun code de mise au point** (`grep Focus` sur
`NkWin32CameraBackend.h` : zéro occurrence). Le réglage est donc **ignoré en
silence** : pas refusé, pas journalisé : ignoré. Sur une webcam à focale fixe
(la plupart des portables) ça ne change rien, et c'est pourquoi personne ne l'a
vu ; sur une webcam externe capable de faire la mise au point, on ne lui demande
rien. À traiter via `IAMCameraControl` (DirectShow) ou
`KSPROPERTY_CAMERACONTROL_FOCUS`.

*Découvert en cherchant pourquoi l'image d'un portable paraissait floue : elle
l'était pour une autre raison (capteur à focale fixe), mais la recherche a
exhumé celle-ci.*

### ✅ Windows : la résolution NÉGOCIÉE est enfin annoncée (2026-08-15)

Media Foundation **ne refuse pas** un type qu'il ne sait pas servir : il en
choisit un proche, en silence. Le backend lisait bien la taille réellement
obtenue (`MFGetAttributeSize` sur le type courant) mais **ne l'annonçait nulle
part** : une application pouvait croire filmer en 720p, recevoir du 640×480, et
n'avoir comme seul symptôme qu'une image « floue » : en réalité étirée à la
taille de la fenêtre.

`StartStreaming` imprime désormais **le demandé ET l'obtenu**, en avertissement
quand ils diffèrent. Même angle mort que celui qui a coûté une calibration
entière sur Android le 12/08 (intrinsèques calculées sur la résolution
demandée) ; il est maintenant fermé des deux côtés.

- UWP et Xbox tombent sur Noop (pas de backend dédié)
- Emscripten : nécessite HTTPS (ou localhost) pour `getUserMedia` ; le pump est via `setInterval` JS, donc le FPS effectif dépend du throttling navigateur (cap ~60 Hz, baisse en arrière-plan)
- macOS backend déclare `NK_PIXEL_BGRA8` en sortie (cohérent avec CoreVideo) `ConvertToRGBA8` swap les canaux côté CPU avant upload GPU
- Android requiert `android.permission.CAMERA` + `SetJNIEnv` avant `Init()`
- Linux IMU dépend de la présence d'un device IIO accéléromètre (laptops convertibles surtout) : pas garanti
- Le backend Web ne supporte pas l'enregistrement vidéo natif : utiliser `NkVideoRecordConfig::Mode::NK_Mode_Image_Sequence_Only` (chaque frame sauvée individuellement)

---

## Dépendances
- **Couches en dessous (utilisées)** : NKCore (types, atomics, plateforme), NKContainers (NkVector, NkString), NKTime (NkChrono), NKLogger, NKMath, NKWindow (NkTypes / NkPixelFormat), NKPlatform (détection OS), **NKImage** (codecs JPEG/PNG pour conversion MJPEG et SaveFrameToFile)
- **Couches OS** : Media Foundation, V4L2, Camera2 NDK, AVFoundation, CMMotionManager, getUserMedia + Asyncify
- **Modules au-dessus qui en dépendent** : runtime XR / AR (mapping IMU caméra), `Applications/NkCameraDemos` (3 démos référence), application MR Nkentseu
