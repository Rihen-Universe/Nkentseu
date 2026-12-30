---
titre: Migration de NKXR : anciens et nouveaux noms
resume: Les anciens noms de NKXR et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkxr
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `xr::NKIXrBackend` | `xr::NkIXrBackend` | classe |
| `xr::NkArAnchorMode::NK_AR_ANCHOR_PERSISTENT` | `xr::NkArAnchorMode::NK_ArAnchorMode_Persistent` | valeur d'énumération |
| `xr::NkArAnchorMode::NK_AR_ANCHOR_TRACKED` | `xr::NkArAnchorMode::NK_ArAnchorMode_Tracked` | valeur d'énumération |
| `xr::NkArImageFormat::NK_AR_BGRA8` | `xr::NkArImageFormat::NK_ArImageFormat_BGRA8` | valeur d'énumération |
| `xr::NkArImageFormat::NK_AR_GRAY8` | `xr::NkArImageFormat::NK_ArImageFormat_Gray8` | valeur d'énumération |
| `xr::NkArImageFormat::NK_AR_RGBA8` | `xr::NkArImageFormat::NK_ArImageFormat_RGBA8` | valeur d'énumération |
| `xr::NkXrActionType::NK_XR_ACTION_BOOL` | `xr::NkXrActionType::NK_XrActionType_Bool` | valeur d'énumération |
| `xr::NkXrActionType::NK_XR_ACTION_FLOAT` | `xr::NkXrActionType::NK_XrActionType_Float` | valeur d'énumération |
| `xr::NkXrActionType::NK_XR_ACTION_HAPTIC` | `xr::NkXrActionType::NK_XrActionType_Haptic` | valeur d'énumération |
| `xr::NkXrActionType::NK_XR_ACTION_POSE` | `xr::NkXrActionType::NK_XrActionType_Pose` | valeur d'énumération |
| `xr::NkXrActionType::NK_XR_ACTION_VEC2` | `xr::NkXrActionType::NK_XrActionType_Vec2` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE` | `xr::NkXrActionUsage::NK_XrActionUsage_Aim_Pose` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE_LEFT` | `xr::NkXrActionUsage::NK_XrActionUsage_Aim_Pose_Left` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_GRAB` | `xr::NkXrActionUsage::NK_XrActionUsage_Grab` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_GRAB_LEFT` | `xr::NkXrActionUsage::NK_XrActionUsage_Grab_Left` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_GRIP_POSE` | `xr::NkXrActionUsage::NK_XrActionUsage_Grip_Pose` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_GRIP_POSE_LEFT` | `xr::NkXrActionUsage::NK_XrActionUsage_Grip_Pose_Left` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_HAPTIC` | `xr::NkXrActionUsage::NK_XrActionUsage_Haptic` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_HAPTIC_LEFT` | `xr::NkXrActionUsage::NK_XrActionUsage_Haptic_Left` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_MENU` | `xr::NkXrActionUsage::NK_XrActionUsage_Menu` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_MOVE` | `xr::NkXrActionUsage::NK_XrActionUsage_Move` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_MOVE_RIGHT` | `xr::NkXrActionUsage::NK_XrActionUsage_Move_Right` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_SELECT` | `xr::NkXrActionUsage::NK_XrActionUsage_Select` | valeur d'énumération |
| `xr::NkXrActionUsage::NK_XR_USAGE_SELECT_LEFT` | `xr::NkXrActionUsage::NK_XrActionUsage_Select_Left` | valeur d'énumération |
| `xr::NkXrBackendType::NK_XR_BACKEND_OPENXR` | `xr::NkXrBackendType::NK_XrBackendType_OpenXR` | valeur d'énumération |
| `xr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR` | `xr::NkXrBackendType::NK_XrBackendType_Simulator` | valeur d'énumération |
| `xr::NkXrEventType::NK_XR_EVENT_NONE` | `xr::NkXrEventType::NK_XrEventType_None` | valeur d'énumération |
| `xr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED` | `xr::NkXrEventType::NK_XrEventType_State_Changed` | valeur d'énumération |
| `xr::NkXrEye::NK_XR_EYE_LEFT` | `xr::NkXrEye::NK_XrEye_Left` | valeur d'énumération |
| `xr::NkXrEye::NK_XR_EYE_RIGHT` | `xr::NkXrEye::NK_XrEye_Right` | valeur d'énumération |
| `xr::NkXrHandSide::NK_XR_HAND_LEFT` | `xr::NkXrHandSide::NK_XrHandSide_Left` | valeur d'énumération |
| `xr::NkXrHandSide::NK_XR_HAND_RIGHT` | `xr::NkXrHandSide::NK_XrHandSide_Right` | valeur d'énumération |
| `xr::NkXrSessionState::NK_XR_STATE_EXITING` | `xr::NkXrSessionState::NK_XrSessionState_Exiting` | valeur d'énumération |
| `xr::NkXrSessionState::NK_XR_STATE_FOCUSED` | `xr::NkXrSessionState::NK_XrSessionState_Focused` | valeur d'énumération |
| `xr::NkXrSessionState::NK_XR_STATE_IDLE` | `xr::NkXrSessionState::NK_XrSessionState_Idle` | valeur d'énumération |
| `xr::NkXrSessionState::NK_XR_STATE_READY` | `xr::NkXrSessionState::NK_XrSessionState_Ready` | valeur d'énumération |
| `xr::NkXrSessionState::NK_XR_STATE_STOPPING` | `xr::NkXrSessionState::NK_XrSessionState_Stopping` | valeur d'énumération |
| `xr::NkXrSessionState::NK_XR_STATE_SYNCHRONIZED` | `xr::NkXrSessionState::NK_XrSessionState_Synchronized` | valeur d'énumération |
| `xr::NkXrSessionState::NK_XR_STATE_VISIBLE` | `xr::NkXrSessionState::NK_XrSessionState_Visible` | valeur d'énumération |
| `xr::NkXrSpaceType::NK_XR_SPACE_LOCAL` | `xr::NkXrSpaceType::NK_XrSpaceType_Local` | valeur d'énumération |
| `xr::NkXrSpaceType::NK_XR_SPACE_STAGE` | `xr::NkXrSpaceType::NK_XrSpaceType_Stage` | valeur d'énumération |
| `xr::NkXrSpaceType::NK_XR_SPACE_VIEW` | `xr::NkXrSpaceType::NK_XrSpaceType_View` | valeur d'énumération |
| `g_fail` | `gFail` | variable |
| `g_pass` | `gPass` | variable |
