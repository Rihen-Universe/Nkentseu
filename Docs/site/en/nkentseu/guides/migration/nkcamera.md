---
titre: Migrating NKCamera: former and new names
resume: The former names of NKCamera and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkcamera
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `NkCameraErrorCode::NK_CAMERA_ERROR_BUSY` | `NkCameraErrorCode::NK_CameraErrorCode_Busy` | enum value |
| `NkCameraErrorCode::NK_CAMERA_ERROR_DISABLED` | `NkCameraErrorCode::NK_CameraErrorCode_Disabled` | enum value |
| `NkCameraErrorCode::NK_CAMERA_ERROR_INTERNAL` | `NkCameraErrorCode::NK_CameraErrorCode_Internal` | enum value |
| `NkCameraErrorCode::NK_CAMERA_ERROR_INTERRUPTED` | `NkCameraErrorCode::NK_CameraErrorCode_Interrupted` | enum value |
| `NkCameraErrorCode::NK_CAMERA_ERROR_NO_DEVICE` | `NkCameraErrorCode::NK_CameraErrorCode_No_Device` | enum value |
| `NkCameraErrorCode::NK_CAMERA_ERROR_NONE` | `NkCameraErrorCode::NK_CameraErrorCode_None` | enum value |
| `NkCameraErrorCode::NK_CAMERA_ERROR_PERMISSION` | `NkCameraErrorCode::NK_CameraErrorCode_Permission` | enum value |
| `NkCameraFacing::NK_CAMERA_FACING_ANY` | `NkCameraFacing::NK_CameraFacing_Any` | enum value |
| `NkCameraFacing::NK_CAMERA_FACING_BACK` | `NkCameraFacing::NK_CameraFacing_Back` | enum value |
| `NkCameraFacing::NK_CAMERA_FACING_EXTERNAL` | `NkCameraFacing::NK_CameraFacing_External` | enum value |
| `NkCameraFacing::NK_CAMERA_FACING_FRONT` | `NkCameraFacing::NK_CameraFacing_Front` | enum value |
| `NkCameraPermission::NK_CAMERA_PERMISSION_DENIED` | `NkCameraPermission::NK_CameraPermission_Denied` | enum value |
| `NkCameraPermission::NK_CAMERA_PERMISSION_DENIED_FOREVER` | `NkCameraPermission::NK_CameraPermission_Denied_Forever` | enum value |
| `NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED` | `NkCameraPermission::NK_CameraPermission_Granted` | enum value |
| `NkCameraPermission::NK_CAMERA_PERMISSION_NOT_ASKED` | `NkCameraPermission::NK_CameraPermission_Not_Asked` | enum value |
| `NkCameraPermission::NK_CAMERA_PERMISSION_PENDING` | `NkCameraPermission::NK_CameraPermission_Pending` | enum value |
| `NkCameraResolution::NK_CAM_RES_4K` | `NkCameraResolution::NK_CameraResolution_4_K` | enum value |
| `NkCameraResolution::NK_CAM_RES_CUSTOM` | `NkCameraResolution::NK_CameraResolution_Custom` | enum value |
| `NkCameraResolution::NK_CAM_RES_FHD` | `NkCameraResolution::NK_CameraResolution_FHD` | enum value |
| `NkCameraResolution::NK_CAM_RES_HD` | `NkCameraResolution::NK_CameraResolution_HD` | enum value |
| `NkCameraResolution::NK_CAM_RES_QVGA` | `NkCameraResolution::NK_CameraResolution_QVGA` | enum value |
| `NkCameraResolution::NK_CAM_RES_VGA` | `NkCameraResolution::NK_CameraResolution_VGA` | enum value |
| `NkCameraState::NK_CAM_STATE_CLOSED` | `NkCameraState::NK_CameraState_Closed` | enum value |
| `NkCameraState::NK_CAM_STATE_ERROR` | `NkCameraState::NK_CameraState_Error` | enum value |
| `NkCameraState::NK_CAM_STATE_OPENING` | `NkCameraState::NK_CameraState_Opening` | enum value |
| `NkCameraState::NK_CAM_STATE_PAUSED` | `NkCameraState::NK_CameraState_Paused` | enum value |
| `NkCameraState::NK_CAM_STATE_RECORDING` | `NkCameraState::NK_CameraState_Recording` | enum value |
| `NkCameraState::NK_CAM_STATE_STREAMING` | `NkCameraState::NK_CameraState_Streaming` | enum value |
| `NkColorRange::NK_COLOR_RANGE_FULL` | `NkColorRange::NK_ColorRange_Full` | enum value |
| `NkColorRange::NK_COLOR_RANGE_UNKNOWN` | `NkColorRange::NK_ColorRange_Unknown` | enum value |
| `NkColorRange::NK_COLOR_RANGE_VIDEO` | `NkColorRange::NK_ColorRange_Video` | enum value |
| `NkLinuxCameraBackend::RecordMode::ImageSequence` | `NkLinuxCameraBackend::RecordMode::NK_RecordMode_Image_Sequence` | enum value |
| `NkLinuxCameraBackend::RecordMode::None` | `NkLinuxCameraBackend::RecordMode::NK_RecordMode_None` | enum value |
| `NkLinuxCameraBackend::RecordMode::VideoPipe` | `NkLinuxCameraBackend::RecordMode::NK_RecordMode_Video_Pipe` | enum value |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_BUSY` | `NkPhotoCameraError::NK_PhotoCameraError_Busy` | enum value |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED` | `NkPhotoCameraError::NK_PhotoCameraError_Denied` | enum value |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED_FOREVER` | `NkPhotoCameraError::NK_PhotoCameraError_Denied_Forever` | enum value |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DISABLED` | `NkPhotoCameraError::NK_PhotoCameraError_Disabled` | enum value |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERNAL` | `NkPhotoCameraError::NK_PhotoCameraError_Internal` | enum value |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERRUPTED` | `NkPhotoCameraError::NK_PhotoCameraError_Interrupted` | enum value |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_CAMERA` | `NkPhotoCameraError::NK_PhotoCameraError_No_Camera` | enum value |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_IMAGE` | `NkPhotoCameraError::NK_PhotoCameraError_No_Image` | enum value |
| `NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NONE` | `NkPhotoCameraError::NK_PhotoCameraError_None` | enum value |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_ASKING` | `NkPhotoCameraState::NK_PhotoCameraState_Asking` | enum value |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_CLOSED` | `NkPhotoCameraState::NK_PhotoCameraState_Closed` | enum value |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_FAILED` | `NkPhotoCameraState::NK_PhotoCameraState_Failed` | enum value |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE` | `NkPhotoCameraState::NK_PhotoCameraState_Live` | enum value |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_OPENING` | `NkPhotoCameraState::NK_PhotoCameraState_Opening` | enum value |
| `NkPhotoCameraState::NK_PHOTO_CAMERA_SUSPENDED` | `NkPhotoCameraState::NK_PhotoCameraState_Suspended` | enum value |
| `NkPhotoDamaged::NK_PHOTO_DAMAGED_KEEP` | `NkPhotoDamaged::NK_PhotoDamaged_Keep` | enum value |
| `NkPhotoDamaged::NK_PHOTO_DAMAGED_REFUSE` | `NkPhotoDamaged::NK_PhotoDamaged_Refuse` | enum value |
| `NkPhotoError::NK_PHOTO_ERROR_BUSY` | `NkPhotoError::NK_PhotoError_Busy` | enum value |
| `NkPhotoError::NK_PHOTO_ERROR_CORRUPT` | `NkPhotoError::NK_PhotoError_Corrupt` | enum value |
| `NkPhotoError::NK_PHOTO_ERROR_NO_PICKER` | `NkPhotoError::NK_PhotoError_No_Picker` | enum value |
| `NkPhotoError::NK_PHOTO_ERROR_NONE` | `NkPhotoError::NK_PhotoError_None` | enum value |
| `NkPhotoError::NK_PHOTO_ERROR_NOT_AN_IMAGE` | `NkPhotoError::NK_PhotoError_Not_An_Image` | enum value |
| `NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE` | `NkPhotoError::NK_PhotoError_Too_Large` | enum value |
| `NkPhotoError::NK_PHOTO_ERROR_TRUNCATED` | `NkPhotoError::NK_PhotoError_Truncated` | enum value |
| `NkPhotoError::NK_PHOTO_ERROR_UNREADABLE` | `NkPhotoError::NK_PhotoError_Unreadable` | enum value |
| `NkPhotoError::NK_PHOTO_ERROR_UNSUPPORTED` | `NkPhotoError::NK_PhotoError_Unsupported` | enum value |
| `NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED` | `NkPhotoError::NK_PhotoError_Write_Failed` | enum value |
| `NkPhotoFormat::NK_PHOTO_FORMAT_BMP` | `NkPhotoFormat::NK_PhotoFormat_BMP` | enum value |
| `NkPhotoFormat::NK_PHOTO_FORMAT_GIF` | `NkPhotoFormat::NK_PhotoFormat_GIF` | enum value |
| `NkPhotoFormat::NK_PHOTO_FORMAT_HEIF` | `NkPhotoFormat::NK_PhotoFormat_HEIF` | enum value |
| `NkPhotoFormat::NK_PHOTO_FORMAT_JPEG` | `NkPhotoFormat::NK_PhotoFormat_JPEG` | enum value |
| `NkPhotoFormat::NK_PHOTO_FORMAT_PNG` | `NkPhotoFormat::NK_PhotoFormat_PNG` | enum value |
| `NkPhotoFormat::NK_PHOTO_FORMAT_TIFF` | `NkPhotoFormat::NK_PhotoFormat_TIFF` | enum value |
| `NkPhotoFormat::NK_PHOTO_FORMAT_UNKNOWN` | `NkPhotoFormat::NK_PhotoFormat_Unknown` | enum value |
| `NkPhotoFormat::NK_PHOTO_FORMAT_WEBP` | `NkPhotoFormat::NK_PhotoFormat_WebP` | enum value |
| `NkPhotoPickState::NK_PHOTO_PICK_CANCELLED` | `NkPhotoPickState::NK_PhotoPickState_Cancelled` | enum value |
| `NkPhotoPickState::NK_PHOTO_PICK_CHOSEN` | `NkPhotoPickState::NK_PhotoPickState_Chosen` | enum value |
| `NkPhotoPickState::NK_PHOTO_PICK_IDLE` | `NkPhotoPickState::NK_PhotoPickState_Idle` | enum value |
| `NkPhotoPickState::NK_PHOTO_PICK_REFUSED` | `NkPhotoPickState::NK_PhotoPickState_Refused` | enum value |
| `NkPhotoPickState::NK_PHOTO_PICK_WAITING` | `NkPhotoPickState::NK_PhotoPickState_Waiting` | enum value |
| `NkVideoRecordConfig::Mode::AUTO` | `NkVideoRecordConfig::Mode::NK_Mode_Auto` | enum value |
| `NkVideoRecordConfig::Mode::IMAGE_SEQUENCE_ONLY` | `NkVideoRecordConfig::Mode::NK_Mode_Image_Sequence_Only` | enum value |
| `NkVideoRecordConfig::Mode::VIDEO_ONLY` | `NkVideoRecordConfig::Mode::NK_Mode_Video_Only` | enum value |
| `NkHarmonyCameraBackend::Profils` | `NkHarmonyCameraBackend::Profiles` | function |
| `NkMiroirRGBA8` | `NkMirrorRGBA8` | function |
| `NkWin32CameraBackend::Fonction` | `NkWin32CameraBackend::Function` | function |
| `NkAndroidCameraBackend::AppelActivite` | `NkAndroidCameraBackend::CallActivity` | method |
| `NkAndroidCameraBackend::AppelObjet` | `NkAndroidCameraBackend::CallObject` | method |
| `NkAndroidCameraBackend::CodeDuStatut` | `NkAndroidCameraBackend::StatusCode` | method |
| `NkAndroidCameraBackend::LireImage` | `NkAndroidCameraBackend::ReadImage` | method |
| `NkAndroidCameraBackend::PoserErreur` | `NkAndroidCameraBackend::SetError` | method |
| `NkHarmonyCameraBackend::Copier` | `NkHarmonyCameraBackend::CopyImage` | method |
| `NkHarmonyCameraBackend::Echec` | `NkHarmonyCameraBackend::Fail` | method |
| `NkHarmonyCameraBackend::Lire` | `NkHarmonyCameraBackend::Read` | method |
| `NkHarmonyCameraBackend::Ouvrir` | `NkHarmonyCameraBackend::OpenCamera` | method |
| `NkHarmonyCameraBackend::PoserErreur` | `NkHarmonyCameraBackend::SetError` | method |
| `NkHarmonyCameraBackend::SurErreurEntree` | `NkHarmonyCameraBackend::OnInputError` | method |
| `NkHarmonyCameraBackend::SurImage` | `NkHarmonyCameraBackend::OnImage` | method |
| `NkHarmonyCameraBackend::Verifier` | `NkHarmonyCameraBackend::Check` | method |
| `NkSyntheticCameraBackend::Ajouter` | `NkSyntheticCameraBackend::AddDevice` | method |
| `NkSyntheticCameraBackend::Filmer` | `NkSyntheticCameraBackend::Shoot` | method |
| `NkSyntheticCameraBackend::Tourner` | `NkSyntheticCameraBackend::Rotate` | method |
| `NkWin32CameraBackend::Adresse` | `NkWin32CameraBackend::Address` | method |
| `NkWin32CameraBackend::MediaFoundationPresente` | `NkWin32CameraBackend::MediaFoundationPresent` | method |
| `NkHarmonyCameraBackend::mEntree` | `NkHarmonyCameraBackend::mInput` | field |
| `NkHarmonyCameraBackend::mErreur` | `NkHarmonyCameraBackend::mError` | field |
| `NkHarmonyCameraBackend::mGestion` | `NkHarmonyCameraBackend::mManager` | field |
| `NkHarmonyCameraBackend::mRang` | `NkHarmonyCameraBackend::mIndex` | field |
| `NkHarmonyCameraBackend::mRecepteur` | `NkHarmonyCameraBackend::mReceiver` | field |
| `NkHarmonyCameraBackend::mSortie` | `NkHarmonyCameraBackend::mOutput` | field |
| `NkSyntheticCameraBackend::mAttente` | `NkSyntheticCameraBackend::mWaiting` | field |
| `NkHarmonyCameraBackend::sActif` | `NkHarmonyCameraBackend::sActive` | variable |
| `NkHarmonyCameraBackend::sVerrou` | `NkHarmonyCameraBackend::sLock` | variable |
