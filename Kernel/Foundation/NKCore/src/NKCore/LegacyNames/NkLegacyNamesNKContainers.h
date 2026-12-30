/**
 * @file NkLegacyNamesNKContainers.h
 * @brief Les anciens noms publics du module NKContainers, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKCONTAINERS_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKCONTAINERS_H__

#define NK_ASCII NK_EncodingType_ASCII
#define NK_BAD_ALLOC NK_VectorError_Bad_Alloc
#define NK_EncodingType_UTF16_Be NK_EncodingType_UTF16_BE
#define NK_EncodingType_UTF16_Le NK_EncodingType_UTF16_LE
#define NK_EncodingType_UTF32_Be NK_EncodingType_UTF32_BE
#define NK_EncodingType_UTF32_Le NK_EncodingType_UTF32_LE
#define NK_INVALID_ARGUMENT NK_VectorError_Invalid_Argument
#define NK_LATIN1 NK_EncodingType_Latin_1
#define NK_LENGTH_ERROR NK_VectorError_Length_Error
#define NK_OUT_OF_RANGE NK_VectorError_Out_Of_Range
#define NK_OVERFLOW NK_VectorError_Overflow
#define NK_SOURCE_EXHAUSTED NK_ConversionResult_Source_Exhausted
#define NK_SOURCE_ILLEGAL NK_ConversionResult_Source_Illegal
#define NK_TARGET_EXHAUSTED NK_ConversionResult_Target_Exhausted
#define NK_UNDERFLOW NK_VectorError_Underflow
#define NK_UTF16BE NK_EncodingType_UTF16_BE
#define NK_UTF16LE NK_EncodingType_UTF16_LE
#define NK_UTF32BE NK_EncodingType_UTF32_BE
#define NK_UTF32LE NK_EncodingType_UTF32_LE
#define NkFusionStable NkStableMerge
#define NkSwapValeurs NkSwapValues
#define NkTraceur NkTracer
#define NkTriFusionRec NkMergeSortRec
#define NkTriInsertion NkInsertionSort

#if defined(__clang__)
#pragma clang deprecated(NK_ASCII, "ancien nom, remplacé par NK_EncodingType_ASCII")
#pragma clang deprecated(NK_BAD_ALLOC, "ancien nom, remplacé par NK_VectorError_Bad_Alloc")
#pragma clang deprecated(NK_EncodingType_UTF16_Be, "ancien nom, remplacé par NK_EncodingType_UTF16_BE")
#pragma clang deprecated(NK_EncodingType_UTF16_Le, "ancien nom, remplacé par NK_EncodingType_UTF16_LE")
#pragma clang deprecated(NK_EncodingType_UTF32_Be, "ancien nom, remplacé par NK_EncodingType_UTF32_BE")
#pragma clang deprecated(NK_EncodingType_UTF32_Le, "ancien nom, remplacé par NK_EncodingType_UTF32_LE")
#pragma clang deprecated(NK_INVALID_ARGUMENT, "ancien nom, remplacé par NK_VectorError_Invalid_Argument")
#pragma clang deprecated(NK_LATIN1, "ancien nom, remplacé par NK_EncodingType_Latin_1")
#pragma clang deprecated(NK_LENGTH_ERROR, "ancien nom, remplacé par NK_VectorError_Length_Error")
#pragma clang deprecated(NK_OUT_OF_RANGE, "ancien nom, remplacé par NK_VectorError_Out_Of_Range")
#pragma clang deprecated(NK_OVERFLOW, "ancien nom, remplacé par NK_VectorError_Overflow")
#pragma clang deprecated(NK_SOURCE_EXHAUSTED, "ancien nom, remplacé par NK_ConversionResult_Source_Exhausted")
#pragma clang deprecated(NK_SOURCE_ILLEGAL, "ancien nom, remplacé par NK_ConversionResult_Source_Illegal")
#pragma clang deprecated(NK_TARGET_EXHAUSTED, "ancien nom, remplacé par NK_ConversionResult_Target_Exhausted")
#pragma clang deprecated(NK_UNDERFLOW, "ancien nom, remplacé par NK_VectorError_Underflow")
#pragma clang deprecated(NK_UTF16BE, "ancien nom, remplacé par NK_EncodingType_UTF16_BE")
#pragma clang deprecated(NK_UTF16LE, "ancien nom, remplacé par NK_EncodingType_UTF16_LE")
#pragma clang deprecated(NK_UTF32BE, "ancien nom, remplacé par NK_EncodingType_UTF32_BE")
#pragma clang deprecated(NK_UTF32LE, "ancien nom, remplacé par NK_EncodingType_UTF32_LE")
#pragma clang deprecated(NkFusionStable, "ancien nom, remplacé par NkStableMerge")
#pragma clang deprecated(NkSwapValeurs, "ancien nom, remplacé par NkSwapValues")
#pragma clang deprecated(NkTraceur, "ancien nom, remplacé par NkTracer")
#pragma clang deprecated(NkTriFusionRec, "ancien nom, remplacé par NkMergeSortRec")
#pragma clang deprecated(NkTriInsertion, "ancien nom, remplacé par NkInsertionSort")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKCONTAINERS_H__
