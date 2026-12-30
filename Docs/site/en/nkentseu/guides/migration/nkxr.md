---
titre: Migrating NKXR: former and new names
resume: The former names of NKXR and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkxr
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `xr::NKIXrBackend` | `xr::NkIXrBackend` | class |
| `xr::NkArAnchorMode::NK_AR_ANCHOR_PERSISTENT` | `xr::NkArAnchorMode::NK_ArAnchorMode_Persistent` | enum value |
| `xr::NkArAnchorMode::NK_AR_ANCHOR_TRACKED` | `xr::NkArAnchorMode::NK_ArAnchorMode_Tracked` | enum value |
| `xr::NkArImageFormat::NK_AR_BGRA8` | `xr::NkArImageFormat::NK_ArImageFormat_BGRA8` | enum value |
| `xr::NkArImageFormat::NK_AR_GRAY8` | `xr::NkArImageFormat::NK_ArImageFormat_Gray8` | enum value |
| `xr::NkArImageFormat::NK_AR_RGBA8` | `xr::NkArImageFormat::NK_ArImageFormat_RGBA8` | enum value |
| `xr::NkXrActionType::NK_XR_ACTION_BOOL` | `xr::NkXrActionType::NK_XrActionType_Bool` | enum value |
| `xr::NkXrActionType::NK_XR_ACTION_FLOAT` | `xr::NkXrActionType::NK_XrActionType_Float` | enum value |
| `xr::NkXrActionType::NK_XR_ACTION_HAPTIC` | `xr::NkXrActionType::NK_XrActionType_Haptic` | enum value |
| `xr::NkXrActionType::NK_XR_ACTION_POSE` | `xr::NkXrActionType::NK_XrActionType_Pose` | enum value |
| `xr::NkXrActionType::NK_XR_ACTION_VEC2` | `xr::NkXrActionType::NK_XrActionType_Vec2` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE` | `xr::NkXrActionUsage::NK_XrActionUsage_Aim_Pose` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE_LEFT` | `xr::NkXrActionUsage::NK_XrActionUsage_Aim_Pose_Left` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_GRAB` | `xr::NkXrActionUsage::NK_XrActionUsage_Grab` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_GRAB_LEFT` | `xr::NkXrActionUsage::NK_XrActionUsage_Grab_Left` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_GRIP_POSE` | `xr::NkXrActionUsage::NK_XrActionUsage_Grip_Pose` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_GRIP_POSE_LEFT` | `xr::NkXrActionUsage::NK_XrActionUsage_Grip_Pose_Left` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_HAPTIC` | `xr::NkXrActionUsage::NK_XrActionUsage_Haptic` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_HAPTIC_LEFT` | `xr::NkXrActionUsage::NK_XrActionUsage_Haptic_Left` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_MENU` | `xr::NkXrActionUsage::NK_XrActionUsage_Menu` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_MOVE` | `xr::NkXrActionUsage::NK_XrActionUsage_Move` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_MOVE_RIGHT` | `xr::NkXrActionUsage::NK_XrActionUsage_Move_Right` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_SELECT` | `xr::NkXrActionUsage::NK_XrActionUsage_Select` | enum value |
| `xr::NkXrActionUsage::NK_XR_USAGE_SELECT_LEFT` | `xr::NkXrActionUsage::NK_XrActionUsage_Select_Left` | enum value |
| `xr::NkXrBackendType::NK_XR_BACKEND_OPENXR` | `xr::NkXrBackendType::NK_XrBackendType_OpenXR` | enum value |
| `xr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR` | `xr::NkXrBackendType::NK_XrBackendType_Simulator` | enum value |
| `xr::NkXrEventType::NK_XR_EVENT_NONE` | `xr::NkXrEventType::NK_XrEventType_None` | enum value |
| `xr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED` | `xr::NkXrEventType::NK_XrEventType_State_Changed` | enum value |
| `xr::NkXrEye::NK_XR_EYE_LEFT` | `xr::NkXrEye::NK_XrEye_Left` | enum value |
| `xr::NkXrEye::NK_XR_EYE_RIGHT` | `xr::NkXrEye::NK_XrEye_Right` | enum value |
| `xr::NkXrHandSide::NK_XR_HAND_LEFT` | `xr::NkXrHandSide::NK_XrHandSide_Left` | enum value |
| `xr::NkXrHandSide::NK_XR_HAND_RIGHT` | `xr::NkXrHandSide::NK_XrHandSide_Right` | enum value |
| `xr::NkXrSessionState::NK_XR_STATE_EXITING` | `xr::NkXrSessionState::NK_XrSessionState_Exiting` | enum value |
| `xr::NkXrSessionState::NK_XR_STATE_FOCUSED` | `xr::NkXrSessionState::NK_XrSessionState_Focused` | enum value |
| `xr::NkXrSessionState::NK_XR_STATE_IDLE` | `xr::NkXrSessionState::NK_XrSessionState_Idle` | enum value |
| `xr::NkXrSessionState::NK_XR_STATE_READY` | `xr::NkXrSessionState::NK_XrSessionState_Ready` | enum value |
| `xr::NkXrSessionState::NK_XR_STATE_STOPPING` | `xr::NkXrSessionState::NK_XrSessionState_Stopping` | enum value |
| `xr::NkXrSessionState::NK_XR_STATE_SYNCHRONIZED` | `xr::NkXrSessionState::NK_XrSessionState_Synchronized` | enum value |
| `xr::NkXrSessionState::NK_XR_STATE_VISIBLE` | `xr::NkXrSessionState::NK_XrSessionState_Visible` | enum value |
| `xr::NkXrSpaceType::NK_XR_SPACE_LOCAL` | `xr::NkXrSpaceType::NK_XrSpaceType_Local` | enum value |
| `xr::NkXrSpaceType::NK_XR_SPACE_STAGE` | `xr::NkXrSpaceType::NK_XrSpaceType_Stage` | enum value |
| `xr::NkXrSpaceType::NK_XR_SPACE_VIEW` | `xr::NkXrSpaceType::NK_XrSpaceType_View` | enum value |
| `g_fail` | `gFail` | variable |
| `g_pass` | `gPass` | variable |
