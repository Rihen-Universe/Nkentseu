/**
 * @file NkLegacyNamesNKMath.h
 * @brief Les anciens noms publics du module NKMath, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKMATH_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKMATH_H__

#define NK_CHAR NK_PrimitiveType_Char
#define NK_GRAVITE_NORMALE NK_NORMAL_GRAVITY
#define NK_LIBM_MOT9 NK_LIBM_WORD9
#define NK_LONG NK_PrimitiveType_Long
#define NK_LONG_DOUBLE NK_PrimitiveType_Long_Double
#define NK_LONG_LONG NK_PrimitiveType_Long_Long
#define NK_SHORT NK_PrimitiveType_Short
#define NK_SIGNED_CHAR NK_PrimitiveType_Signed_Char
#define NK_UNSIGNED_CHAR NK_PrimitiveType_Unsigned_Char
#define NK_UNSIGNED_INT NK_PrimitiveType_Unsigned_Int
#define NK_UNSIGNED_LONG NK_PrimitiveType_Unsigned_Long
#define NK_UNSIGNED_LONG_LONG NK_PrimitiveType_Unsigned_Long_Long
#define NK_UNSIGNED_SHORT NK_PrimitiveType_Unsigned_Short
#define NkCentrerDans NkCenterWithin
#define NkEarcutVers NkEarcutInto
#define NkEauVueAuSol NkIsWaterVisibleOnGround
#define NkEnglobe NkBoundingRect
#define NkMargeEauVue NkWaterViewMargin
#define NkMatSinguliere NkMatIsSingular
#define NkPuissanceApprox NkPowerApprox
#define NkSegmentPlanY NkSegmentPlaneY
#define NkSommetDansPortee NkVertexInRange
#define NkVecRacine NkVecSqrt
#define NkVecTropCourt NkVecIsTooShort
#define nk_simd_vec4f NkSimdVec4f
#define nk_simd_vec8f NkSimdVec8f

#if defined(__clang__)
#pragma clang deprecated(NK_CHAR, "ancien nom, remplacé par NK_PrimitiveType_Char")
#pragma clang deprecated(NK_GRAVITE_NORMALE, "ancien nom, remplacé par NK_NORMAL_GRAVITY")
#pragma clang deprecated(NK_LIBM_MOT9, "ancien nom, remplacé par NK_LIBM_WORD9")
#pragma clang deprecated(NK_LONG, "ancien nom, remplacé par NK_PrimitiveType_Long")
#pragma clang deprecated(NK_LONG_DOUBLE, "ancien nom, remplacé par NK_PrimitiveType_Long_Double")
#pragma clang deprecated(NK_LONG_LONG, "ancien nom, remplacé par NK_PrimitiveType_Long_Long")
#pragma clang deprecated(NK_SHORT, "ancien nom, remplacé par NK_PrimitiveType_Short")
#pragma clang deprecated(NK_SIGNED_CHAR, "ancien nom, remplacé par NK_PrimitiveType_Signed_Char")
#pragma clang deprecated(NK_UNSIGNED_CHAR, "ancien nom, remplacé par NK_PrimitiveType_Unsigned_Char")
#pragma clang deprecated(NK_UNSIGNED_INT, "ancien nom, remplacé par NK_PrimitiveType_Unsigned_Int")
#pragma clang deprecated(NK_UNSIGNED_LONG, "ancien nom, remplacé par NK_PrimitiveType_Unsigned_Long")
#pragma clang deprecated(NK_UNSIGNED_LONG_LONG, "ancien nom, remplacé par NK_PrimitiveType_Unsigned_Long_Long")
#pragma clang deprecated(NK_UNSIGNED_SHORT, "ancien nom, remplacé par NK_PrimitiveType_Unsigned_Short")
#pragma clang deprecated(NkCentrerDans, "ancien nom, remplacé par NkCenterWithin")
#pragma clang deprecated(NkEarcutVers, "ancien nom, remplacé par NkEarcutInto")
#pragma clang deprecated(NkEauVueAuSol, "ancien nom, remplacé par NkIsWaterVisibleOnGround")
#pragma clang deprecated(NkEnglobe, "ancien nom, remplacé par NkBoundingRect")
#pragma clang deprecated(NkMargeEauVue, "ancien nom, remplacé par NkWaterViewMargin")
#pragma clang deprecated(NkMatSinguliere, "ancien nom, remplacé par NkMatIsSingular")
#pragma clang deprecated(NkPuissanceApprox, "ancien nom, remplacé par NkPowerApprox")
#pragma clang deprecated(NkSegmentPlanY, "ancien nom, remplacé par NkSegmentPlaneY")
#pragma clang deprecated(NkSommetDansPortee, "ancien nom, remplacé par NkVertexInRange")
#pragma clang deprecated(NkVecRacine, "ancien nom, remplacé par NkVecSqrt")
#pragma clang deprecated(NkVecTropCourt, "ancien nom, remplacé par NkVecIsTooShort")
#pragma clang deprecated(nk_simd_vec4f, "ancien nom, remplacé par NkSimdVec4f")
#pragma clang deprecated(nk_simd_vec8f, "ancien nom, remplacé par NkSimdVec8f")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKMATH_H__
