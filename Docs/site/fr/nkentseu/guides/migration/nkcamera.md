---
titre: Migration de NKCamera : anciens et nouveaux noms
resume: Les anciens noms de NKCamera et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkcamera
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `NkCameraErrorCode::NK_CAMERA_ERROR_BUSY` | `NkCameraErrorCode::NK_CameraErrorCode_Busy` | valeur d'énumération |
| `NkCameraErrorCode::NK_CAMERA_ERROR_DISABLED` | `NkCameraErrorCode::NK_CameraErrorCode_Disabled` | valeur d'énumération |
| `NkCameraErrorCode::NK_CAMERA_ERROR_INTERNAL` | `NkCameraErrorCode::NK_CameraErrorCode_Internal` | valeur d'énumération |
| `NkCameraErrorCode::NK_CAMERA_ERROR_INTERRUPTED` | `NkCameraErrorCode::NK_CameraErrorCode_Interrupted` | valeur d'énumération |
| `NkCameraErrorCode::NK_CAMERA_ERROR_NO_DEVICE` | `NkCameraErrorCode::NK_CameraErrorCode_No_Device` | valeur d'énumération |
| `NkCameraErrorCode::NK_CAMERA_ERROR_NONE` | `NkCameraErrorCode::NK_CameraErrorCode_None` | valeur d'énumération |
| `NkCameraErrorCode::NK_CAMERA_ERROR_PERMISSION` | `NkCameraErrorCode::NK_CameraErrorCode_Permission` | valeur d'énumération |
| `NkCameraFacing::NK_CAMERA_FACING_ANY` | `NkCameraFacing::NK_CameraFacing_Any` | valeur d'énumération |
| `NkCameraFacing::NK_CAMERA_FACING_BACK` | `NkCameraFacing::NK_CameraFacing_Back` | valeur d'énumération |
| `NkCameraFacing::NK_CAMERA_FACING_EXTERNAL` | `NkCameraFacing::NK_CameraFacing_External` | valeur d'énumération |
| `NkCameraFacing::NK_CAMERA_FACING_FRONT` | `NkCameraFacing::NK_CameraFacing_Front` | valeur d'énumération |
| `NkCameraPermission::NK_CAMERA_PERMISSION_DENIED` | `NkCameraPermission::NK_CameraPermission_Denied` | valeur d'énumération |
| `NkCameraPermission::NK_CAMERA_PERMISSION_DENIED_FOREVER` | `NkCameraPermission::NK_CameraPermission_Denied_Forever` | valeur d'énumération |
| `NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED` | `NkCameraPermission::NK_CameraPermission_Granted` | valeur d'énumération |
| `NkCameraPermission::NK_CAMERA_PERMISSION_NOT_ASKED` | `NkCameraPermission::NK_CameraPermission_Not_Asked` | valeur d'énumération |
| `NkCameraPermission::NK_CAMERA_PERMISSION_PENDING` | `NkCameraPermission::NK_CameraPermission_Pending` | valeur d'énumération |
| `NkCameraResolution::NK_CAM_RES_4K` | `NkCameraResolution::NK_CameraResolution_4_K` | valeur d'énumération |
| `NkCameraResolution::NK_CAM_RES_CUSTOM` | `NkCameraResolution::NK_CameraResolution_Custom` | valeur d'énumération |
| `NkCameraResolution::NK_CAM_RES_FHD` | `NkCameraResolution::NK_CameraResolution_FHD` | valeur d'énumération |
| `NkCameraResolution::NK_CAM_RES_HD` | `NkCameraResolution::NK_CameraResolution_HD` | valeur d'énumération |
| `NkCameraResolution::NK_CAM_RES_QVGA` | `NkCameraResolution::NK_CameraResolution_QVGA` | valeur d'énumération |
| `NkCameraResolution::NK_CAM_RES_VGA` | `NkCameraResolution::NK_CameraResolution_VGA` | valeur d'énumération |
| `NkCameraState::NK_CAM_STATE_CLOSED` | `NkCameraState::NK_CameraState_Closed` | valeur d'énumération |
| `NkCameraState::NK_CAM_STATE_ERROR` | `NkCameraState::NK_CameraState_Error` | valeur d'énumération |
| `NkCameraState::NK_CAM_STATE_OPENING` | `NkCameraState::NK_CameraState_Opening` | valeur d'énumération |
| `NkCameraState::NK_CAM_STATE_PAUSED` | `NkCameraState::NK_CameraState_Paused` | valeur d'énumération |
| `NkCameraState::NK_CAM_STATE_RECORDING` | `NkCameraState::NK_CameraState_Recording` | valeur d'énumération |
| `NkCameraState::NK_CAM_STATE_STREAMING` | `NkCameraState::NK_CameraState_Streaming` | valeur d'énumération |
| `NkColorRange::NK_COLOR_RANGE_FULL` | `NkColorRange::NK_ColorRange_Full` | valeur d'énumération |
| `NkColorRange::NK_COLOR_RANGE_UNKNOWN` | `NkColorRange::NK_ColorRange_Unknown` | valeur d'énumération |
| `NkColorRange::NK_COLOR_RANGE_VIDEO` | `NkColorRange::NK_ColorRange_Video` | valeur d'énumération |
| `NkLinuxCameraBackend::RecordMode::ImageSequence` | `NkLinuxCameraBackend::RecordMode::NK_RecordMode_Image_Sequence` | valeur d'énumération |
| `NkLinuxCameraBackend::RecordMode::None` | `NkLinuxCameraBackend::RecordMode::NK_RecordMode_None` | valeur d'énumération |
| `NkLinuxCameraBackend::RecordMode::VideoPipe` | `NkLinuxCameraBackend::RecordMode::NK_RecordMode_Video_Pipe` | valeur d'énumération |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_BUSY` | `NkPhotoCameraError::NK_PhotoCameraError_Busy` | valeur d'énumération |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED` | `NkPhotoCameraError::NK_PhotoCameraError_Denied` | valeur d'énumération |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED_FOREVER` | `NkPhotoCameraError::NK_PhotoCameraError_Denied_Forever` | valeur d'énumération |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DISABLED` | `NkPhotoCameraError::NK_PhotoCameraError_Disabled` | valeur d'énumération |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERNAL` | `NkPhotoCameraError::NK_PhotoCameraError_Internal` | valeur d'énumération |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERRUPTED` | `NkPhotoCameraError::NK_PhotoCameraError_Interrupted` | valeur d'énumération |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_CAMERA` | `NkPhotoCameraError::NK_PhotoCameraError_No_Camera` | valeur d'énumération |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_IMAGE` | `NkPhotoCameraError::NK_PhotoCameraError_No_Image` | valeur d'énumération |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NONE` | `NkPhotoCameraError::NK_PhotoCameraError_None` | valeur d'énumération |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_ASKING` | `NkPhotoCameraState::NK_PhotoCameraState_Asking` | valeur d'énumération |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_CLOSED` | `NkPhotoCameraState::NK_PhotoCameraState_Closed` | valeur d'énumération |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_FAILED` | `NkPhotoCameraState::NK_PhotoCameraState_Failed` | valeur d'énumération |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE` | `NkPhotoCameraState::NK_PhotoCameraState_Live` | valeur d'énumération |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_OPENING` | `NkPhotoCameraState::NK_PhotoCameraState_Opening` | valeur d'énumération |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_SUSPENDED` | `NkPhotoCameraState::NK_PhotoCameraState_Suspended` | valeur d'énumération |
| `NkPhotoDamaged::NK_PHOTO_DAMAGED_KEEP` | `NkPhotoDamaged::NK_PhotoDamaged_Keep` | valeur d'énumération |
| `NkPhotoDamaged::NK_PHOTO_DAMAGED_REFUSE` | `NkPhotoDamaged::NK_PhotoDamaged_Refuse` | valeur d'énumération |
| `NkPhotoError::NK_PHOTO_ERROR_BUSY` | `NkPhotoError::NK_PhotoError_Busy` | valeur d'énumération |
| `NkPhotoError::NK_PHOTO_ERROR_CORRUPT` | `NkPhotoError::NK_PhotoError_Corrupt` | valeur d'énumération |
| `NkPhotoError::NK_PHOTO_ERROR_NO_PICKER` | `NkPhotoError::NK_PhotoError_No_Picker` | valeur d'énumération |
| `NkPhotoError::NK_PHOTO_ERROR_NONE` | `NkPhotoError::NK_PhotoError_None` | valeur d'énumération |
| `NkPhotoError::NK_PHOTO_ERROR_NOT_AN_IMAGE` | `NkPhotoError::NK_PhotoError_Not_An_Image` | valeur d'énumération |
| `NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE` | `NkPhotoError::NK_PhotoError_Too_Large` | valeur d'énumération |
| `NkPhotoError::NK_PHOTO_ERROR_TRUNCATED` | `NkPhotoError::NK_PhotoError_Truncated` | valeur d'énumération |
| `NkPhotoError::NK_PHOTO_ERROR_UNREADABLE` | `NkPhotoError::NK_PhotoError_Unreadable` | valeur d'énumération |
| `NkPhotoError::NK_PHOTO_ERROR_UNSUPPORTED` | `NkPhotoError::NK_PhotoError_Unsupported` | valeur d'énumération |
| `NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED` | `NkPhotoError::NK_PhotoError_Write_Failed` | valeur d'énumération |
| `NkPhotoFormat::NK_PHOTO_FORMAT_BMP` | `NkPhotoFormat::NK_PhotoFormat_BMP` | valeur d'énumération |
| `NkPhotoFormat::NK_PHOTO_FORMAT_GIF` | `NkPhotoFormat::NK_PhotoFormat_GIF` | valeur d'énumération |
| `NkPhotoFormat::NK_PHOTO_FORMAT_HEIF` | `NkPhotoFormat::NK_PhotoFormat_HEIF` | valeur d'énumération |
| `NkPhotoFormat::NK_PHOTO_FORMAT_JPEG` | `NkPhotoFormat::NK_PhotoFormat_JPEG` | valeur d'énumération |
| `NkPhotoFormat::NK_PHOTO_FORMAT_PNG` | `NkPhotoFormat::NK_PhotoFormat_PNG` | valeur d'énumération |
| `NkPhotoFormat::NK_PHOTO_FORMAT_TIFF` | `NkPhotoFormat::NK_PhotoFormat_TIFF` | valeur d'énumération |
| `NkPhotoFormat::NK_PHOTO_FORMAT_UNKNOWN` | `NkPhotoFormat::NK_PhotoFormat_Unknown` | valeur d'énumération |
| `NkPhotoFormat::NK_PHOTO_FORMAT_WEBP` | `NkPhotoFormat::NK_PhotoFormat_WebP` | valeur d'énumération |
| `NkPhotoPickState::NK_PHOTO_PICK_CANCELLED` | `NkPhotoPickState::NK_PhotoPickState_Cancelled` | valeur d'énumération |
| `NkPhotoPickState::NK_PHOTO_PICK_CHOSEN` | `NkPhotoPickState::NK_PhotoPickState_Chosen` | valeur d'énumération |
| `NkPhotoPickState::NK_PHOTO_PICK_IDLE` | `NkPhotoPickState::NK_PhotoPickState_Idle` | valeur d'énumération |
| `NkPhotoPickState::NK_PHOTO_PICK_REFUSED` | `NkPhotoPickState::NK_PhotoPickState_Refused` | valeur d'énumération |
| `NkPhotoPickState::NK_PHOTO_PICK_WAITING` | `NkPhotoPickState::NK_PhotoPickState_Waiting` | valeur d'énumération |
| `NkVideoRecordConfig::Mode::AUTO` | `NkVideoRecordConfig::Mode::NK_Mode_Auto` | valeur d'énumération |
| `NkVideoRecordConfig::Mode::IMAGE_SEQUENCE_ONLY` | `NkVideoRecordConfig::Mode::NK_Mode_Image_Sequence_Only` | valeur d'énumération |
| `NkVideoRecordConfig::Mode::VIDEO_ONLY` | `NkVideoRecordConfig::Mode::NK_Mode_Video_Only` | valeur d'énumération |
| `NkHarmonyCameraBackend::Profils` | `NkHarmonyCameraBackend::Profiles` | fonction |
| `NkMiroirRGBA8` | `NkMirrorRGBA8` | fonction |
| `NkWin32CameraBackend::Fonction` | `NkWin32CameraBackend::Function` | fonction |
| `NkAndroidCameraBackend::AppelActivite` | `NkAndroidCameraBackend::CallActivity` | méthode |
| `NkAndroidCameraBackend::AppelObjet` | `NkAndroidCameraBackend::CallObject` | méthode |
| `NkAndroidCameraBackend::CodeDuStatut` | `NkAndroidCameraBackend::StatusCode` | méthode |
| `NkAndroidCameraBackend::LireImage` | `NkAndroidCameraBackend::ReadImage` | méthode |
| `NkAndroidCameraBackend::PoserErreur` | `NkAndroidCameraBackend::SetError` | méthode |
| `NkHarmonyCameraBackend::Copier` | `NkHarmonyCameraBackend::CopyImage` | méthode |
| `NkHarmonyCameraBackend::Echec` | `NkHarmonyCameraBackend::Fail` | méthode |
| `NkHarmonyCameraBackend::Lire` | `NkHarmonyCameraBackend::Read` | méthode |
| `NkHarmonyCameraBackend::Ouvrir` | `NkHarmonyCameraBackend::OpenCamera` | méthode |
| `NkHarmonyCameraBackend::PoserErreur` | `NkHarmonyCameraBackend::SetError` | méthode |
| `NkHarmonyCameraBackend::SurErreurEntree` | `NkHarmonyCameraBackend::OnInputError` | méthode |
| `NkHarmonyCameraBackend::SurImage` | `NkHarmonyCameraBackend::OnImage` | méthode |
| `NkHarmonyCameraBackend::Verifier` | `NkHarmonyCameraBackend::Check` | méthode |
| `NkSyntheticCameraBackend::Ajouter` | `NkSyntheticCameraBackend::AddDevice` | méthode |
| `NkSyntheticCameraBackend::Filmer` | `NkSyntheticCameraBackend::Shoot` | méthode |
| `NkSyntheticCameraBackend::Tourner` | `NkSyntheticCameraBackend::Rotate` | méthode |
| `NkWin32CameraBackend::Adresse` | `NkWin32CameraBackend::Address` | méthode |
| `NkWin32CameraBackend::MediaFoundationPresente` | `NkWin32CameraBackend::MediaFoundationPresent` | méthode |
| `NkHarmonyCameraBackend::mEntree` | `NkHarmonyCameraBackend::mInput` | champ |
| `NkHarmonyCameraBackend::mErreur` | `NkHarmonyCameraBackend::mError` | champ |
| `NkHarmonyCameraBackend::mGestion` | `NkHarmonyCameraBackend::mManager` | champ |
| `NkHarmonyCameraBackend::mRang` | `NkHarmonyCameraBackend::mIndex` | champ |
| `NkHarmonyCameraBackend::mRecepteur` | `NkHarmonyCameraBackend::mReceiver` | champ |
| `NkHarmonyCameraBackend::mSortie` | `NkHarmonyCameraBackend::mOutput` | champ |
| `NkSyntheticCameraBackend::mAttente` | `NkSyntheticCameraBackend::mWaiting` | champ |
| `NkHarmonyCameraBackend::sActif` | `NkHarmonyCameraBackend::sActive` | variable |
| `NkHarmonyCameraBackend::sVerrou` | `NkHarmonyCameraBackend::sLock` | variable |
