/**
 * @file NkLegacyNamesNKXR.h
 * @brief Les anciens noms publics du module NKXR, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKXR_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKXR_H__

#define NK_AR_ANCHOR_PERSISTENT NK_ArAnchorMode_Persistent
#define NK_AR_ANCHOR_TRACKED NK_ArAnchorMode_Tracked
#define NK_AR_BGRA8 NK_ArImageFormat_BGRA8
#define NK_AR_GRAY8 NK_ArImageFormat_Gray8
#define NK_AR_RGBA8 NK_ArImageFormat_RGBA8
#define NK_ArImageFormat_Gray_8 NK_ArImageFormat_Gray8
#define NK_XR_ACTION_BOOL NK_XrActionType_Bool
#define NK_XR_ACTION_FLOAT NK_XrActionType_Float
#define NK_XR_ACTION_HAPTIC NK_XrActionType_Haptic
#define NK_XR_ACTION_POSE NK_XrActionType_Pose
#define NK_XR_ACTION_VEC2 NK_XrActionType_Vec2
#define NK_XR_BACKEND_OPENXR NK_XrBackendType_OpenXR
#define NK_XR_BACKEND_SIMULATOR NK_XrBackendType_Simulator
#define NK_XR_EVENT_NONE NK_XrEventType_None
#define NK_XR_EVENT_STATE_CHANGED NK_XrEventType_State_Changed
#define NK_XR_EYE_LEFT NK_XrEye_Left
#define NK_XR_EYE_RIGHT NK_XrEye_Right
#define NK_XR_HAND_LEFT NK_XrHandSide_Left
#define NK_XR_HAND_RIGHT NK_XrHandSide_Right
#define NK_XR_SPACE_LOCAL NK_XrSpaceType_Local
#define NK_XR_SPACE_STAGE NK_XrSpaceType_Stage
#define NK_XR_SPACE_VIEW NK_XrSpaceType_View
#define NK_XR_STATE_EXITING NK_XrSessionState_Exiting
#define NK_XR_STATE_FOCUSED NK_XrSessionState_Focused
#define NK_XR_STATE_IDLE NK_XrSessionState_Idle
#define NK_XR_STATE_READY NK_XrSessionState_Ready
#define NK_XR_STATE_STOPPING NK_XrSessionState_Stopping
#define NK_XR_STATE_SYNCHRONIZED NK_XrSessionState_Synchronized
#define NK_XR_STATE_VISIBLE NK_XrSessionState_Visible
#define NK_XR_USAGE_AIM_POSE NK_XrActionUsage_Aim_Pose
#define NK_XR_USAGE_AIM_POSE_LEFT NK_XrActionUsage_Aim_Pose_Left
#define NK_XR_USAGE_GRAB NK_XrActionUsage_Grab
#define NK_XR_USAGE_GRAB_LEFT NK_XrActionUsage_Grab_Left
#define NK_XR_USAGE_GRIP_POSE NK_XrActionUsage_Grip_Pose
#define NK_XR_USAGE_GRIP_POSE_LEFT NK_XrActionUsage_Grip_Pose_Left
#define NK_XR_USAGE_HAPTIC NK_XrActionUsage_Haptic
#define NK_XR_USAGE_HAPTIC_LEFT NK_XrActionUsage_Haptic_Left
#define NK_XR_USAGE_MENU NK_XrActionUsage_Menu
#define NK_XR_USAGE_MOVE NK_XrActionUsage_Move
#define NK_XR_USAGE_MOVE_RIGHT NK_XrActionUsage_Move_Right
#define NK_XR_USAGE_SELECT NK_XrActionUsage_Select
#define NK_XR_USAGE_SELECT_LEFT NK_XrActionUsage_Select_Left

#if defined(__clang__)
#pragma clang deprecated(NK_AR_ANCHOR_PERSISTENT, "ancien nom, remplacé par NK_ArAnchorMode_Persistent")
#pragma clang deprecated(NK_AR_ANCHOR_TRACKED, "ancien nom, remplacé par NK_ArAnchorMode_Tracked")
#pragma clang deprecated(NK_AR_BGRA8, "ancien nom, remplacé par NK_ArImageFormat_BGRA8")
#pragma clang deprecated(NK_AR_GRAY8, "ancien nom, remplacé par NK_ArImageFormat_Gray8")
#pragma clang deprecated(NK_AR_RGBA8, "ancien nom, remplacé par NK_ArImageFormat_RGBA8")
#pragma clang deprecated(NK_ArImageFormat_Gray_8, "ancien nom, remplacé par NK_ArImageFormat_Gray8")
#pragma clang deprecated(NK_XR_ACTION_BOOL, "ancien nom, remplacé par NK_XrActionType_Bool")
#pragma clang deprecated(NK_XR_ACTION_FLOAT, "ancien nom, remplacé par NK_XrActionType_Float")
#pragma clang deprecated(NK_XR_ACTION_HAPTIC, "ancien nom, remplacé par NK_XrActionType_Haptic")
#pragma clang deprecated(NK_XR_ACTION_POSE, "ancien nom, remplacé par NK_XrActionType_Pose")
#pragma clang deprecated(NK_XR_ACTION_VEC2, "ancien nom, remplacé par NK_XrActionType_Vec2")
#pragma clang deprecated(NK_XR_BACKEND_OPENXR, "ancien nom, remplacé par NK_XrBackendType_OpenXR")
#pragma clang deprecated(NK_XR_BACKEND_SIMULATOR, "ancien nom, remplacé par NK_XrBackendType_Simulator")
#pragma clang deprecated(NK_XR_EVENT_NONE, "ancien nom, remplacé par NK_XrEventType_None")
#pragma clang deprecated(NK_XR_EVENT_STATE_CHANGED, "ancien nom, remplacé par NK_XrEventType_State_Changed")
#pragma clang deprecated(NK_XR_EYE_LEFT, "ancien nom, remplacé par NK_XrEye_Left")
#pragma clang deprecated(NK_XR_EYE_RIGHT, "ancien nom, remplacé par NK_XrEye_Right")
#pragma clang deprecated(NK_XR_HAND_LEFT, "ancien nom, remplacé par NK_XrHandSide_Left")
#pragma clang deprecated(NK_XR_HAND_RIGHT, "ancien nom, remplacé par NK_XrHandSide_Right")
#pragma clang deprecated(NK_XR_SPACE_LOCAL, "ancien nom, remplacé par NK_XrSpaceType_Local")
#pragma clang deprecated(NK_XR_SPACE_STAGE, "ancien nom, remplacé par NK_XrSpaceType_Stage")
#pragma clang deprecated(NK_XR_SPACE_VIEW, "ancien nom, remplacé par NK_XrSpaceType_View")
#pragma clang deprecated(NK_XR_STATE_EXITING, "ancien nom, remplacé par NK_XrSessionState_Exiting")
#pragma clang deprecated(NK_XR_STATE_FOCUSED, "ancien nom, remplacé par NK_XrSessionState_Focused")
#pragma clang deprecated(NK_XR_STATE_IDLE, "ancien nom, remplacé par NK_XrSessionState_Idle")
#pragma clang deprecated(NK_XR_STATE_READY, "ancien nom, remplacé par NK_XrSessionState_Ready")
#pragma clang deprecated(NK_XR_STATE_STOPPING, "ancien nom, remplacé par NK_XrSessionState_Stopping")
#pragma clang deprecated(NK_XR_STATE_SYNCHRONIZED, "ancien nom, remplacé par NK_XrSessionState_Synchronized")
#pragma clang deprecated(NK_XR_STATE_VISIBLE, "ancien nom, remplacé par NK_XrSessionState_Visible")
#pragma clang deprecated(NK_XR_USAGE_AIM_POSE, "ancien nom, remplacé par NK_XrActionUsage_Aim_Pose")
#pragma clang deprecated(NK_XR_USAGE_AIM_POSE_LEFT, "ancien nom, remplacé par NK_XrActionUsage_Aim_Pose_Left")
#pragma clang deprecated(NK_XR_USAGE_GRAB, "ancien nom, remplacé par NK_XrActionUsage_Grab")
#pragma clang deprecated(NK_XR_USAGE_GRAB_LEFT, "ancien nom, remplacé par NK_XrActionUsage_Grab_Left")
#pragma clang deprecated(NK_XR_USAGE_GRIP_POSE, "ancien nom, remplacé par NK_XrActionUsage_Grip_Pose")
#pragma clang deprecated(NK_XR_USAGE_GRIP_POSE_LEFT, "ancien nom, remplacé par NK_XrActionUsage_Grip_Pose_Left")
#pragma clang deprecated(NK_XR_USAGE_HAPTIC, "ancien nom, remplacé par NK_XrActionUsage_Haptic")
#pragma clang deprecated(NK_XR_USAGE_HAPTIC_LEFT, "ancien nom, remplacé par NK_XrActionUsage_Haptic_Left")
#pragma clang deprecated(NK_XR_USAGE_MENU, "ancien nom, remplacé par NK_XrActionUsage_Menu")
#pragma clang deprecated(NK_XR_USAGE_MOVE, "ancien nom, remplacé par NK_XrActionUsage_Move")
#pragma clang deprecated(NK_XR_USAGE_MOVE_RIGHT, "ancien nom, remplacé par NK_XrActionUsage_Move_Right")
#pragma clang deprecated(NK_XR_USAGE_SELECT, "ancien nom, remplacé par NK_XrActionUsage_Select")
#pragma clang deprecated(NK_XR_USAGE_SELECT_LEFT, "ancien nom, remplacé par NK_XrActionUsage_Select_Left")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKXR_H__
