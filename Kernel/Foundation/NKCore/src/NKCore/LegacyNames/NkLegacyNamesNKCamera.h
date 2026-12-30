/**
 * @file NkLegacyNamesNKCamera.h
 * @brief Les anciens noms publics du module NKCamera, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKCAMERA_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKCAMERA_H__

#define NK_CAMERA_ERROR_BUSY NK_CameraErrorCode_Busy
#define NK_CAMERA_ERROR_DISABLED NK_CameraErrorCode_Disabled
#define NK_CAMERA_ERROR_INTERNAL NK_CameraErrorCode_Internal
#define NK_CAMERA_ERROR_INTERRUPTED NK_CameraErrorCode_Interrupted
#define NK_CAMERA_ERROR_NONE NK_CameraErrorCode_None
#define NK_CAMERA_ERROR_NO_DEVICE NK_CameraErrorCode_No_Device
#define NK_CAMERA_ERROR_PERMISSION NK_CameraErrorCode_Permission
#define NK_CAMERA_FACING_ANY NK_CameraFacing_Any
#define NK_CAMERA_FACING_BACK NK_CameraFacing_Back
#define NK_CAMERA_FACING_EXTERNAL NK_CameraFacing_External
#define NK_CAMERA_FACING_FRONT NK_CameraFacing_Front
#define NK_CAMERA_PERMISSION_DENIED NK_CameraPermission_Denied
#define NK_CAMERA_PERMISSION_DENIED_FOREVER NK_CameraPermission_Denied_Forever
#define NK_CAMERA_PERMISSION_GRANTED NK_CameraPermission_Granted
#define NK_CAMERA_PERMISSION_NOT_ASKED NK_CameraPermission_Not_Asked
#define NK_CAMERA_PERMISSION_PENDING NK_CameraPermission_Pending
#define NK_CAM_RES_4K NK_CameraResolution_4_K
#define NK_CAM_RES_CUSTOM NK_CameraResolution_Custom
#define NK_CAM_RES_FHD NK_CameraResolution_FHD
#define NK_CAM_RES_HD NK_CameraResolution_HD
#define NK_CAM_RES_QVGA NK_CameraResolution_QVGA
#define NK_CAM_RES_VGA NK_CameraResolution_VGA
#define NK_CAM_STATE_CLOSED NK_CameraState_Closed
#define NK_CAM_STATE_ERROR NK_CameraState_Error
#define NK_CAM_STATE_OPENING NK_CameraState_Opening
#define NK_CAM_STATE_PAUSED NK_CameraState_Paused
#define NK_CAM_STATE_RECORDING NK_CameraState_Recording
#define NK_CAM_STATE_STREAMING NK_CameraState_Streaming
#define NK_COLOR_RANGE_FULL NK_ColorRange_Full
#define NK_COLOR_RANGE_UNKNOWN NK_ColorRange_Unknown
#define NK_COLOR_RANGE_VIDEO NK_ColorRange_Video
#define NK_PHOTO_CAMERA_ASKING NK_PhotoCameraState_Asking
#define NK_PHOTO_CAMERA_CLOSED NK_PhotoCameraState_Closed
#define NK_PHOTO_CAMERA_ERROR_BUSY NK_PhotoCameraError_Busy
#define NK_PHOTO_CAMERA_ERROR_DENIED NK_PhotoCameraError_Denied
#define NK_PHOTO_CAMERA_ERROR_DENIED_FOREVER NK_PhotoCameraError_Denied_Forever
#define NK_PHOTO_CAMERA_ERROR_DISABLED NK_PhotoCameraError_Disabled
#define NK_PHOTO_CAMERA_ERROR_INTERNAL NK_PhotoCameraError_Internal
#define NK_PHOTO_CAMERA_ERROR_INTERRUPTED NK_PhotoCameraError_Interrupted
#define NK_PHOTO_CAMERA_ERROR_NONE NK_PhotoCameraError_None
#define NK_PHOTO_CAMERA_ERROR_NO_CAMERA NK_PhotoCameraError_No_Camera
#define NK_PHOTO_CAMERA_ERROR_NO_IMAGE NK_PhotoCameraError_No_Image
#define NK_PHOTO_CAMERA_FAILED NK_PhotoCameraState_Failed
#define NK_PHOTO_CAMERA_LIVE NK_PhotoCameraState_Live
#define NK_PHOTO_CAMERA_OPENING NK_PhotoCameraState_Opening
#define NK_PHOTO_CAMERA_SUSPENDED NK_PhotoCameraState_Suspended
#define NK_PHOTO_DAMAGED_KEEP NK_PhotoDamaged_Keep
#define NK_PHOTO_DAMAGED_REFUSE NK_PhotoDamaged_Refuse
#define NK_PHOTO_ERROR_BUSY NK_PhotoError_Busy
#define NK_PHOTO_ERROR_CORRUPT NK_PhotoError_Corrupt
#define NK_PHOTO_ERROR_NONE NK_PhotoError_None
#define NK_PHOTO_ERROR_NOT_AN_IMAGE NK_PhotoError_Not_An_Image
#define NK_PHOTO_ERROR_NO_PICKER NK_PhotoError_No_Picker
#define NK_PHOTO_ERROR_TOO_LARGE NK_PhotoError_Too_Large
#define NK_PHOTO_ERROR_TRUNCATED NK_PhotoError_Truncated
#define NK_PHOTO_ERROR_UNREADABLE NK_PhotoError_Unreadable
#define NK_PHOTO_ERROR_UNSUPPORTED NK_PhotoError_Unsupported
#define NK_PHOTO_ERROR_WRITE_FAILED NK_PhotoError_Write_Failed
#define NK_PHOTO_FORMAT_BMP NK_PhotoFormat_BMP
#define NK_PHOTO_FORMAT_GIF NK_PhotoFormat_GIF
#define NK_PHOTO_FORMAT_HEIF NK_PhotoFormat_HEIF
#define NK_PHOTO_FORMAT_JPEG NK_PhotoFormat_JPEG
#define NK_PHOTO_FORMAT_PNG NK_PhotoFormat_PNG
#define NK_PHOTO_FORMAT_TIFF NK_PhotoFormat_TIFF
#define NK_PHOTO_FORMAT_UNKNOWN NK_PhotoFormat_Unknown
#define NK_PHOTO_FORMAT_WEBP NK_PhotoFormat_WebP
#define NK_PHOTO_PICK_CANCELLED NK_PhotoPickState_Cancelled
#define NK_PHOTO_PICK_CHOSEN NK_PhotoPickState_Chosen
#define NK_PHOTO_PICK_IDLE NK_PhotoPickState_Idle
#define NK_PHOTO_PICK_REFUSED NK_PhotoPickState_Refused
#define NK_PHOTO_PICK_WAITING NK_PhotoPickState_Waiting
#define NkDemandePhoto NkArkPickRequest
#define NkJetonErreur NkErrorTokenEntry
#define NkMiroirRGBA8 NkMirrorRGBA8

#if defined(__clang__)
#pragma clang deprecated(NK_CAMERA_ERROR_BUSY, "ancien nom, remplacé par NK_CameraErrorCode_Busy")
#pragma clang deprecated(NK_CAMERA_ERROR_DISABLED, "ancien nom, remplacé par NK_CameraErrorCode_Disabled")
#pragma clang deprecated(NK_CAMERA_ERROR_INTERNAL, "ancien nom, remplacé par NK_CameraErrorCode_Internal")
#pragma clang deprecated(NK_CAMERA_ERROR_INTERRUPTED, "ancien nom, remplacé par NK_CameraErrorCode_Interrupted")
#pragma clang deprecated(NK_CAMERA_ERROR_NONE, "ancien nom, remplacé par NK_CameraErrorCode_None")
#pragma clang deprecated(NK_CAMERA_ERROR_NO_DEVICE, "ancien nom, remplacé par NK_CameraErrorCode_No_Device")
#pragma clang deprecated(NK_CAMERA_ERROR_PERMISSION, "ancien nom, remplacé par NK_CameraErrorCode_Permission")
#pragma clang deprecated(NK_CAMERA_FACING_ANY, "ancien nom, remplacé par NK_CameraFacing_Any")
#pragma clang deprecated(NK_CAMERA_FACING_BACK, "ancien nom, remplacé par NK_CameraFacing_Back")
#pragma clang deprecated(NK_CAMERA_FACING_EXTERNAL, "ancien nom, remplacé par NK_CameraFacing_External")
#pragma clang deprecated(NK_CAMERA_FACING_FRONT, "ancien nom, remplacé par NK_CameraFacing_Front")
#pragma clang deprecated(NK_CAMERA_PERMISSION_DENIED, "ancien nom, remplacé par NK_CameraPermission_Denied")
#pragma clang deprecated(NK_CAMERA_PERMISSION_DENIED_FOREVER, "ancien nom, remplacé par NK_CameraPermission_Denied_Forever")
#pragma clang deprecated(NK_CAMERA_PERMISSION_GRANTED, "ancien nom, remplacé par NK_CameraPermission_Granted")
#pragma clang deprecated(NK_CAMERA_PERMISSION_NOT_ASKED, "ancien nom, remplacé par NK_CameraPermission_Not_Asked")
#pragma clang deprecated(NK_CAMERA_PERMISSION_PENDING, "ancien nom, remplacé par NK_CameraPermission_Pending")
#pragma clang deprecated(NK_CAM_RES_4K, "ancien nom, remplacé par NK_CameraResolution_4_K")
#pragma clang deprecated(NK_CAM_RES_CUSTOM, "ancien nom, remplacé par NK_CameraResolution_Custom")
#pragma clang deprecated(NK_CAM_RES_FHD, "ancien nom, remplacé par NK_CameraResolution_FHD")
#pragma clang deprecated(NK_CAM_RES_HD, "ancien nom, remplacé par NK_CameraResolution_HD")
#pragma clang deprecated(NK_CAM_RES_QVGA, "ancien nom, remplacé par NK_CameraResolution_QVGA")
#pragma clang deprecated(NK_CAM_RES_VGA, "ancien nom, remplacé par NK_CameraResolution_VGA")
#pragma clang deprecated(NK_CAM_STATE_CLOSED, "ancien nom, remplacé par NK_CameraState_Closed")
#pragma clang deprecated(NK_CAM_STATE_ERROR, "ancien nom, remplacé par NK_CameraState_Error")
#pragma clang deprecated(NK_CAM_STATE_OPENING, "ancien nom, remplacé par NK_CameraState_Opening")
#pragma clang deprecated(NK_CAM_STATE_PAUSED, "ancien nom, remplacé par NK_CameraState_Paused")
#pragma clang deprecated(NK_CAM_STATE_RECORDING, "ancien nom, remplacé par NK_CameraState_Recording")
#pragma clang deprecated(NK_CAM_STATE_STREAMING, "ancien nom, remplacé par NK_CameraState_Streaming")
#pragma clang deprecated(NK_COLOR_RANGE_FULL, "ancien nom, remplacé par NK_ColorRange_Full")
#pragma clang deprecated(NK_COLOR_RANGE_UNKNOWN, "ancien nom, remplacé par NK_ColorRange_Unknown")
#pragma clang deprecated(NK_COLOR_RANGE_VIDEO, "ancien nom, remplacé par NK_ColorRange_Video")
#pragma clang deprecated(NK_PHOTO_CAMERA_ASKING, "ancien nom, remplacé par NK_PhotoCameraState_Asking")
#pragma clang deprecated(NK_PHOTO_CAMERA_CLOSED, "ancien nom, remplacé par NK_PhotoCameraState_Closed")
#pragma clang deprecated(NK_PHOTO_CAMERA_ERROR_BUSY, "ancien nom, remplacé par NK_PhotoCameraError_Busy")
#pragma clang deprecated(NK_PHOTO_CAMERA_ERROR_DENIED, "ancien nom, remplacé par NK_PhotoCameraError_Denied")
#pragma clang deprecated(NK_PHOTO_CAMERA_ERROR_DENIED_FOREVER, "ancien nom, remplacé par NK_PhotoCameraError_Denied_Forever")
#pragma clang deprecated(NK_PHOTO_CAMERA_ERROR_DISABLED, "ancien nom, remplacé par NK_PhotoCameraError_Disabled")
#pragma clang deprecated(NK_PHOTO_CAMERA_ERROR_INTERNAL, "ancien nom, remplacé par NK_PhotoCameraError_Internal")
#pragma clang deprecated(NK_PHOTO_CAMERA_ERROR_INTERRUPTED, "ancien nom, remplacé par NK_PhotoCameraError_Interrupted")
#pragma clang deprecated(NK_PHOTO_CAMERA_ERROR_NONE, "ancien nom, remplacé par NK_PhotoCameraError_None")
#pragma clang deprecated(NK_PHOTO_CAMERA_ERROR_NO_CAMERA, "ancien nom, remplacé par NK_PhotoCameraError_No_Camera")
#pragma clang deprecated(NK_PHOTO_CAMERA_ERROR_NO_IMAGE, "ancien nom, remplacé par NK_PhotoCameraError_No_Image")
#pragma clang deprecated(NK_PHOTO_CAMERA_FAILED, "ancien nom, remplacé par NK_PhotoCameraState_Failed")
#pragma clang deprecated(NK_PHOTO_CAMERA_LIVE, "ancien nom, remplacé par NK_PhotoCameraState_Live")
#pragma clang deprecated(NK_PHOTO_CAMERA_OPENING, "ancien nom, remplacé par NK_PhotoCameraState_Opening")
#pragma clang deprecated(NK_PHOTO_CAMERA_SUSPENDED, "ancien nom, remplacé par NK_PhotoCameraState_Suspended")
#pragma clang deprecated(NK_PHOTO_DAMAGED_KEEP, "ancien nom, remplacé par NK_PhotoDamaged_Keep")
#pragma clang deprecated(NK_PHOTO_DAMAGED_REFUSE, "ancien nom, remplacé par NK_PhotoDamaged_Refuse")
#pragma clang deprecated(NK_PHOTO_ERROR_BUSY, "ancien nom, remplacé par NK_PhotoError_Busy")
#pragma clang deprecated(NK_PHOTO_ERROR_CORRUPT, "ancien nom, remplacé par NK_PhotoError_Corrupt")
#pragma clang deprecated(NK_PHOTO_ERROR_NONE, "ancien nom, remplacé par NK_PhotoError_None")
#pragma clang deprecated(NK_PHOTO_ERROR_NOT_AN_IMAGE, "ancien nom, remplacé par NK_PhotoError_Not_An_Image")
#pragma clang deprecated(NK_PHOTO_ERROR_NO_PICKER, "ancien nom, remplacé par NK_PhotoError_No_Picker")
#pragma clang deprecated(NK_PHOTO_ERROR_TOO_LARGE, "ancien nom, remplacé par NK_PhotoError_Too_Large")
#pragma clang deprecated(NK_PHOTO_ERROR_TRUNCATED, "ancien nom, remplacé par NK_PhotoError_Truncated")
#pragma clang deprecated(NK_PHOTO_ERROR_UNREADABLE, "ancien nom, remplacé par NK_PhotoError_Unreadable")
#pragma clang deprecated(NK_PHOTO_ERROR_UNSUPPORTED, "ancien nom, remplacé par NK_PhotoError_Unsupported")
#pragma clang deprecated(NK_PHOTO_ERROR_WRITE_FAILED, "ancien nom, remplacé par NK_PhotoError_Write_Failed")
#pragma clang deprecated(NK_PHOTO_FORMAT_BMP, "ancien nom, remplacé par NK_PhotoFormat_BMP")
#pragma clang deprecated(NK_PHOTO_FORMAT_GIF, "ancien nom, remplacé par NK_PhotoFormat_GIF")
#pragma clang deprecated(NK_PHOTO_FORMAT_HEIF, "ancien nom, remplacé par NK_PhotoFormat_HEIF")
#pragma clang deprecated(NK_PHOTO_FORMAT_JPEG, "ancien nom, remplacé par NK_PhotoFormat_JPEG")
#pragma clang deprecated(NK_PHOTO_FORMAT_PNG, "ancien nom, remplacé par NK_PhotoFormat_PNG")
#pragma clang deprecated(NK_PHOTO_FORMAT_TIFF, "ancien nom, remplacé par NK_PhotoFormat_TIFF")
#pragma clang deprecated(NK_PHOTO_FORMAT_UNKNOWN, "ancien nom, remplacé par NK_PhotoFormat_Unknown")
#pragma clang deprecated(NK_PHOTO_FORMAT_WEBP, "ancien nom, remplacé par NK_PhotoFormat_WebP")
#pragma clang deprecated(NK_PHOTO_PICK_CANCELLED, "ancien nom, remplacé par NK_PhotoPickState_Cancelled")
#pragma clang deprecated(NK_PHOTO_PICK_CHOSEN, "ancien nom, remplacé par NK_PhotoPickState_Chosen")
#pragma clang deprecated(NK_PHOTO_PICK_IDLE, "ancien nom, remplacé par NK_PhotoPickState_Idle")
#pragma clang deprecated(NK_PHOTO_PICK_REFUSED, "ancien nom, remplacé par NK_PhotoPickState_Refused")
#pragma clang deprecated(NK_PHOTO_PICK_WAITING, "ancien nom, remplacé par NK_PhotoPickState_Waiting")
#pragma clang deprecated(NkDemandePhoto, "ancien nom, remplacé par NkArkPickRequest")
#pragma clang deprecated(NkJetonErreur, "ancien nom, remplacé par NkErrorTokenEntry")
#pragma clang deprecated(NkMiroirRGBA8, "ancien nom, remplacé par NkMirrorRGBA8")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKCAMERA_H__
