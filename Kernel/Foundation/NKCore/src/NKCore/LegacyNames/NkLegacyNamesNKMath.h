// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKMath.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKMath, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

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

#if defined(__clang__)
#pragma clang deprecated(NK_CHAR, "ancien nom : NK_PrimitiveType_Char")
#pragma clang deprecated(NK_GRAVITE_NORMALE, "ancien nom : NK_NORMAL_GRAVITY")
#pragma clang deprecated(NK_LIBM_MOT9, "ancien nom : NK_LIBM_WORD9")
#pragma clang deprecated(NK_LONG, "ancien nom : NK_PrimitiveType_Long")
#pragma clang deprecated(NK_LONG_DOUBLE, "ancien nom : NK_PrimitiveType_Long_Double")
#pragma clang deprecated(NK_LONG_LONG, "ancien nom : NK_PrimitiveType_Long_Long")
#pragma clang deprecated(NK_SHORT, "ancien nom : NK_PrimitiveType_Short")
#pragma clang deprecated(NK_SIGNED_CHAR, "ancien nom : NK_PrimitiveType_Signed_Char")
#pragma clang deprecated(NK_UNSIGNED_CHAR, "ancien nom : NK_PrimitiveType_Unsigned_Char")
#pragma clang deprecated(NK_UNSIGNED_INT, "ancien nom : NK_PrimitiveType_Unsigned_Int")
#pragma clang deprecated(NK_UNSIGNED_LONG, "ancien nom : NK_PrimitiveType_Unsigned_Long")
#pragma clang deprecated(NK_UNSIGNED_LONG_LONG, "ancien nom : NK_PrimitiveType_Unsigned_Long_Long")
#pragma clang deprecated(NK_UNSIGNED_SHORT, "ancien nom : NK_PrimitiveType_Unsigned_Short")
#pragma clang deprecated(NkCentrerDans, "ancien nom : NkCenterWithin")
#pragma clang deprecated(NkEarcutVers, "ancien nom : NkEarcutInto")
#pragma clang deprecated(NkEauVueAuSol, "ancien nom : NkIsWaterVisibleOnGround")
#pragma clang deprecated(NkEnglobe, "ancien nom : NkBoundingRect")
#pragma clang deprecated(NkMargeEauVue, "ancien nom : NkWaterViewMargin")
#pragma clang deprecated(NkMatSinguliere, "ancien nom : NkMatIsSingular")
#pragma clang deprecated(NkPuissanceApprox, "ancien nom : NkPowerApprox")
#pragma clang deprecated(NkSegmentPlanY, "ancien nom : NkSegmentPlaneY")
#pragma clang deprecated(NkSommetDansPortee, "ancien nom : NkVertexInRange")
#pragma clang deprecated(NkVecRacine, "ancien nom : NkVecSqrt")
#pragma clang deprecated(NkVecTropCourt, "ancien nom : NkVecIsTooShort")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKMATH_H__
