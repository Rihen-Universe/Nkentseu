/**
 * @file NkLegacyNamesNKAudio.h
 * @brief Les anciens noms publics du module NKAudio, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKAUDIO_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKAUDIO_H__

#define NK_VORBIS_BAD_PACKET_TYPE NK_VorbisError_Bad_Packet_Type
#define NK_VORBIS_CANT_FIND_LAST_PAGE NK_VorbisError_Cant_Find_Last_Page
#define NK_VORBIS_CONTINUED_PACKET_FLAG_INVALID NK_VorbisError_Continued_Packet_Flag_Invalid
#define NK_VORBIS_FEATURE_NOT_SUPPORTED NK_VorbisError_Feature_Not_Supported
#define NK_VORBIS_FILE_OPEN_FAILURE NK_VorbisError_File_Open_Failure
#define NK_VORBIS_INCORRECT_STREAM_SERIAL_NUMBER NK_VorbisError_Incorrect_Stream_Serial_Number
#define NK_VORBIS_INVALID_API_MIXING NK_VorbisError_Invalid_API_Mixing
#define NK_VORBIS_INVALID_FIRST_PAGE NK_VorbisError_Invalid_First_Page
#define NK_VORBIS_INVALID_SETUP NK_VorbisError_Invalid_Setup
#define NK_VORBIS_INVALID_STREAM NK_VorbisError_Invalid_Stream
#define NK_VORBIS_INVALID_STREAM_STRUCTURE_VERSION NK_VorbisError_Invalid_Stream_Structure_Version
#define NK_VORBIS_MISSING_NKCAPTUREPATTERN NK_VorbisError_Missing_Capture_Pattern
#define NK_VORBIS_NEED_MORE_DATA NK_VorbisError_Need_More_Data
#define NK_VORBIS_OGG_SKELETON_NOT_SUPPORTED NK_VorbisError_OGG_Skeleton_Not_Supported
#define NK_VORBIS_OUTOFMEM NK_VorbisError_Out_Of_Memory
#define NK_VORBIS_SEEK_FAILED NK_VorbisError_Seek_Failed
#define NK_VORBIS_SEEK_INVALID NK_VorbisError_Seek_Invalid
#define NK_VORBIS_SEEK_WITHOUT_LENGTH NK_VorbisError_Seek_Without_Length
#define NK_VORBIS_TOO_MANY_CHANNELS NK_VorbisError_Too_Many_Channels
#define NK_VORBIS_UNEXPECTED_EOF NK_VorbisError_Unexpected_EOF
#define NK_VORBIS__NO_ERROR NK_VorbisError_No_Error
#define NkMesurePan NkPanMeasure

#if defined(__clang__)
#pragma clang deprecated(NK_VORBIS_BAD_PACKET_TYPE, "ancien nom, remplacé par NK_VorbisError_Bad_Packet_Type")
#pragma clang deprecated(NK_VORBIS_CANT_FIND_LAST_PAGE, "ancien nom, remplacé par NK_VorbisError_Cant_Find_Last_Page")
#pragma clang deprecated(NK_VORBIS_CONTINUED_PACKET_FLAG_INVALID, "ancien nom, remplacé par NK_VorbisError_Continued_Packet_Flag_Invalid")
#pragma clang deprecated(NK_VORBIS_FEATURE_NOT_SUPPORTED, "ancien nom, remplacé par NK_VorbisError_Feature_Not_Supported")
#pragma clang deprecated(NK_VORBIS_FILE_OPEN_FAILURE, "ancien nom, remplacé par NK_VorbisError_File_Open_Failure")
#pragma clang deprecated(NK_VORBIS_INCORRECT_STREAM_SERIAL_NUMBER, "ancien nom, remplacé par NK_VorbisError_Incorrect_Stream_Serial_Number")
#pragma clang deprecated(NK_VORBIS_INVALID_API_MIXING, "ancien nom, remplacé par NK_VorbisError_Invalid_API_Mixing")
#pragma clang deprecated(NK_VORBIS_INVALID_FIRST_PAGE, "ancien nom, remplacé par NK_VorbisError_Invalid_First_Page")
#pragma clang deprecated(NK_VORBIS_INVALID_SETUP, "ancien nom, remplacé par NK_VorbisError_Invalid_Setup")
#pragma clang deprecated(NK_VORBIS_INVALID_STREAM, "ancien nom, remplacé par NK_VorbisError_Invalid_Stream")
#pragma clang deprecated(NK_VORBIS_INVALID_STREAM_STRUCTURE_VERSION, "ancien nom, remplacé par NK_VorbisError_Invalid_Stream_Structure_Version")
#pragma clang deprecated(NK_VORBIS_MISSING_NKCAPTUREPATTERN, "ancien nom, remplacé par NK_VorbisError_Missing_Capture_Pattern")
#pragma clang deprecated(NK_VORBIS_NEED_MORE_DATA, "ancien nom, remplacé par NK_VorbisError_Need_More_Data")
#pragma clang deprecated(NK_VORBIS_OGG_SKELETON_NOT_SUPPORTED, "ancien nom, remplacé par NK_VorbisError_OGG_Skeleton_Not_Supported")
#pragma clang deprecated(NK_VORBIS_OUTOFMEM, "ancien nom, remplacé par NK_VorbisError_Out_Of_Memory")
#pragma clang deprecated(NK_VORBIS_SEEK_FAILED, "ancien nom, remplacé par NK_VorbisError_Seek_Failed")
#pragma clang deprecated(NK_VORBIS_SEEK_INVALID, "ancien nom, remplacé par NK_VorbisError_Seek_Invalid")
#pragma clang deprecated(NK_VORBIS_SEEK_WITHOUT_LENGTH, "ancien nom, remplacé par NK_VorbisError_Seek_Without_Length")
#pragma clang deprecated(NK_VORBIS_TOO_MANY_CHANNELS, "ancien nom, remplacé par NK_VorbisError_Too_Many_Channels")
#pragma clang deprecated(NK_VORBIS_UNEXPECTED_EOF, "ancien nom, remplacé par NK_VorbisError_Unexpected_EOF")
#pragma clang deprecated(NK_VORBIS__NO_ERROR, "ancien nom, remplacé par NK_VorbisError_No_Error")
#pragma clang deprecated(NkMesurePan, "ancien nom, remplacé par NkPanMeasure")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKAUDIO_H__
