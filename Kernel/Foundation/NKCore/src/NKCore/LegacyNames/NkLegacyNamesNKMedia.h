/**
 * @file NkLegacyNamesNKMedia.h
 * @brief Les anciens noms publics du module NKMedia, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKMEDIA_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKMEDIA_H__

#define NK_AMR_MR102 NK_AmrMode_MR102
#define NK_AMR_MR122 NK_AmrMode_MR122
#define NK_AMR_MR475 NK_AmrMode_MR475
#define NK_AMR_MR515 NK_AmrMode_MR515
#define NK_AMR_MR59 NK_AmrMode_MR59
#define NK_AMR_MR67 NK_AmrMode_MR67
#define NK_AMR_MR74 NK_AmrMode_MR74
#define NK_AMR_MR795 NK_AmrMode_MR795
#define NK_AMR_NO_DATA NK_AmrMode_No_Data
#define NK_AMR_SID NK_AmrMode_SID
#define NK_AUDIO NK_MediaTrackType_Audio
#define NK_CELT_ONLY NK_OpusMode_Celt_Only
#define NK_ENC_MACROMAN NK_BaseEnc_Mac_Roman
#define NK_ENC_NONE NK_BaseEnc_None
#define NK_ENC_STANDARD NK_BaseEnc_Standard
#define NK_ENC_WINANSI NK_BaseEnc_Win_Ansi
#define NK_FB NK_OpusBandwidth_Fb
#define NK_FLAC NK_MediaContainer_FLAC
#define NK_HYBRID NK_OpusMode_Hybrid
#define NK_MB NK_OpusBandwidth_Mb
#define NK_MEDIA_ASPIRATEUR_H NK_MEDIA_CRAWLER_H
#define NK_MP3 NK_MediaContainer_MP3
#define NK_MP4 NK_MediaContainer_MP4
#define NK_NB NK_OpusBandwidth_Nb
#define NK_OGG NK_MediaContainer_OGG
#define NK_PDF_ARRAY NK_PdfKind_Array
#define NK_PDF_BOOL NK_PdfKind_Bool
#define NK_PDF_DICT NK_PdfKind_Dict
#define NK_PDF_ERR_ENCRYPTED NK_PdfStatus_Err_Encrypted
#define NK_PDF_ERR_OPEN NK_PdfStatus_Err_Open
#define NK_PDF_ERR_SIGNATURE NK_PdfStatus_Err_Signature
#define NK_PDF_ERR_STRUCTURE NK_PdfStatus_Err_Structure
#define NK_PDF_ERR_XREF NK_PdfStatus_Err_Xref
#define NK_PDF_INT NK_PdfKind_Int
#define NK_PDF_NAME NK_PdfKind_Name
#define NK_PDF_NULL NK_PdfKind_Null
#define NK_PDF_OK NK_PdfStatus_OK
#define NK_PDF_REAL NK_PdfKind_Real
#define NK_PDF_REF NK_PdfKind_Ref
#define NK_PDF_STREAM NK_PdfKind_Stream
#define NK_PDF_STRING NK_PdfKind_String
#define NK_SILK_ONLY NK_OpusMode_Silk_Only
#define NK_SWB NK_OpusBandwidth_Swb
#define NK_VIDEO NK_MediaTrackType_Video
#define NK_WAV NK_MediaContainer_WAV
#define NK_WB NK_OpusBandwidth_Wb
#define NK_WEBM NK_MediaContainer_WebM
#define NkAv1Round2_64 NkAv1Round2Int64
#define NkPdfAnalyserColonnesPage NkPdfAnalyzePageColumns
#define NkPdfAnalyserDate NkPdfParseDate
#define NkPdfAssemblerParStructure NkPdfAssembleByStructure
#define NkPdfBloc NkPdfBlock
#define NkPdfChaineVersUtf8 NkPdfStringToUtf8
#define NkPdfDetecterColonnes NkPdfDetectColumns
#define NkPdfDocColonnes NkPdfDocColumns
#define NkPdfLireInfo NkPdfReadInfo
#define NkPdfPageColonnes NkPdfPageColumns
#define NkPdfPartHorsStructure NkPdfPartOutsideStructure

#if defined(__clang__)
#pragma clang deprecated(NK_AMR_MR102, "ancien nom, remplacé par NK_AmrMode_MR102")
#pragma clang deprecated(NK_AMR_MR122, "ancien nom, remplacé par NK_AmrMode_MR122")
#pragma clang deprecated(NK_AMR_MR475, "ancien nom, remplacé par NK_AmrMode_MR475")
#pragma clang deprecated(NK_AMR_MR515, "ancien nom, remplacé par NK_AmrMode_MR515")
#pragma clang deprecated(NK_AMR_MR59, "ancien nom, remplacé par NK_AmrMode_MR59")
#pragma clang deprecated(NK_AMR_MR67, "ancien nom, remplacé par NK_AmrMode_MR67")
#pragma clang deprecated(NK_AMR_MR74, "ancien nom, remplacé par NK_AmrMode_MR74")
#pragma clang deprecated(NK_AMR_MR795, "ancien nom, remplacé par NK_AmrMode_MR795")
#pragma clang deprecated(NK_AMR_NO_DATA, "ancien nom, remplacé par NK_AmrMode_No_Data")
#pragma clang deprecated(NK_AMR_SID, "ancien nom, remplacé par NK_AmrMode_SID")
#pragma clang deprecated(NK_AUDIO, "ancien nom, remplacé par NK_MediaTrackType_Audio")
#pragma clang deprecated(NK_CELT_ONLY, "ancien nom, remplacé par NK_OpusMode_Celt_Only")
#pragma clang deprecated(NK_ENC_MACROMAN, "ancien nom, remplacé par NK_BaseEnc_Mac_Roman")
#pragma clang deprecated(NK_ENC_NONE, "ancien nom, remplacé par NK_BaseEnc_None")
#pragma clang deprecated(NK_ENC_STANDARD, "ancien nom, remplacé par NK_BaseEnc_Standard")
#pragma clang deprecated(NK_ENC_WINANSI, "ancien nom, remplacé par NK_BaseEnc_Win_Ansi")
#pragma clang deprecated(NK_FB, "ancien nom, remplacé par NK_OpusBandwidth_Fb")
#pragma clang deprecated(NK_FLAC, "ancien nom, remplacé par NK_MediaContainer_FLAC")
#pragma clang deprecated(NK_HYBRID, "ancien nom, remplacé par NK_OpusMode_Hybrid")
#pragma clang deprecated(NK_MB, "ancien nom, remplacé par NK_OpusBandwidth_Mb")
#pragma clang deprecated(NK_MEDIA_ASPIRATEUR_H, "ancien nom, remplacé par NK_MEDIA_CRAWLER_H")
#pragma clang deprecated(NK_MP3, "ancien nom, remplacé par NK_MediaContainer_MP3")
#pragma clang deprecated(NK_MP4, "ancien nom, remplacé par NK_MediaContainer_MP4")
#pragma clang deprecated(NK_NB, "ancien nom, remplacé par NK_OpusBandwidth_Nb")
#pragma clang deprecated(NK_OGG, "ancien nom, remplacé par NK_MediaContainer_OGG")
#pragma clang deprecated(NK_PDF_ARRAY, "ancien nom, remplacé par NK_PdfKind_Array")
#pragma clang deprecated(NK_PDF_BOOL, "ancien nom, remplacé par NK_PdfKind_Bool")
#pragma clang deprecated(NK_PDF_DICT, "ancien nom, remplacé par NK_PdfKind_Dict")
#pragma clang deprecated(NK_PDF_ERR_ENCRYPTED, "ancien nom, remplacé par NK_PdfStatus_Err_Encrypted")
#pragma clang deprecated(NK_PDF_ERR_OPEN, "ancien nom, remplacé par NK_PdfStatus_Err_Open")
#pragma clang deprecated(NK_PDF_ERR_SIGNATURE, "ancien nom, remplacé par NK_PdfStatus_Err_Signature")
#pragma clang deprecated(NK_PDF_ERR_STRUCTURE, "ancien nom, remplacé par NK_PdfStatus_Err_Structure")
#pragma clang deprecated(NK_PDF_ERR_XREF, "ancien nom, remplacé par NK_PdfStatus_Err_Xref")
#pragma clang deprecated(NK_PDF_INT, "ancien nom, remplacé par NK_PdfKind_Int")
#pragma clang deprecated(NK_PDF_NAME, "ancien nom, remplacé par NK_PdfKind_Name")
#pragma clang deprecated(NK_PDF_NULL, "ancien nom, remplacé par NK_PdfKind_Null")
#pragma clang deprecated(NK_PDF_OK, "ancien nom, remplacé par NK_PdfStatus_OK")
#pragma clang deprecated(NK_PDF_REAL, "ancien nom, remplacé par NK_PdfKind_Real")
#pragma clang deprecated(NK_PDF_REF, "ancien nom, remplacé par NK_PdfKind_Ref")
#pragma clang deprecated(NK_PDF_STREAM, "ancien nom, remplacé par NK_PdfKind_Stream")
#pragma clang deprecated(NK_PDF_STRING, "ancien nom, remplacé par NK_PdfKind_String")
#pragma clang deprecated(NK_SILK_ONLY, "ancien nom, remplacé par NK_OpusMode_Silk_Only")
#pragma clang deprecated(NK_SWB, "ancien nom, remplacé par NK_OpusBandwidth_Swb")
#pragma clang deprecated(NK_VIDEO, "ancien nom, remplacé par NK_MediaTrackType_Video")
#pragma clang deprecated(NK_WAV, "ancien nom, remplacé par NK_MediaContainer_WAV")
#pragma clang deprecated(NK_WB, "ancien nom, remplacé par NK_OpusBandwidth_Wb")
#pragma clang deprecated(NK_WEBM, "ancien nom, remplacé par NK_MediaContainer_WebM")
#pragma clang deprecated(NkAv1Round2_64, "ancien nom, remplacé par NkAv1Round2Int64")
#pragma clang deprecated(NkPdfAnalyserColonnesPage, "ancien nom, remplacé par NkPdfAnalyzePageColumns")
#pragma clang deprecated(NkPdfAnalyserDate, "ancien nom, remplacé par NkPdfParseDate")
#pragma clang deprecated(NkPdfAssemblerParStructure, "ancien nom, remplacé par NkPdfAssembleByStructure")
#pragma clang deprecated(NkPdfBloc, "ancien nom, remplacé par NkPdfBlock")
#pragma clang deprecated(NkPdfChaineVersUtf8, "ancien nom, remplacé par NkPdfStringToUtf8")
#pragma clang deprecated(NkPdfDetecterColonnes, "ancien nom, remplacé par NkPdfDetectColumns")
#pragma clang deprecated(NkPdfDocColonnes, "ancien nom, remplacé par NkPdfDocColumns")
#pragma clang deprecated(NkPdfLireInfo, "ancien nom, remplacé par NkPdfReadInfo")
#pragma clang deprecated(NkPdfPageColonnes, "ancien nom, remplacé par NkPdfPageColumns")
#pragma clang deprecated(NkPdfPartHorsStructure, "ancien nom, remplacé par NkPdfPartOutsideStructure")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKMEDIA_H__
