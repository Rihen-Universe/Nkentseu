/**
 * @file NkLegacyNamesNKSerialization.h
 * @brief Les anciens noms publics du module NKSerialization, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKSERIALIZATION_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKSERIALIZATION_H__

#define NK_AUTO_DETECT NK_SerializationFormat_Auto_Detect
#define NK_JSON NK_SerializationFormat_JSON
#define NK_NATIVE NK_SerializationFormat_Native
#define NK_NATIVE_TYPE_ARRAY NK_NativeType_Array
#define NK_NATIVE_TYPE_BOOL NK_NativeType_Bool
#define NK_NATIVE_TYPE_FLOAT64 NK_NativeType_Float64
#define NK_NATIVE_TYPE_INT64 NK_NativeType_Int64
#define NK_NATIVE_TYPE_NULL NK_NativeType_Null
#define NK_NATIVE_TYPE_OBJECT NK_NativeType_Object
#define NK_NATIVE_TYPE_STRING NK_NativeType_String
#define NK_NATIVE_TYPE_UINT64 NK_NativeType_Uint64
#define NK_NODE_ARRAY NK_NodeKind_Array
#define NK_NODE_OBJECT NK_NodeKind_Object
#define NK_NODE_SCALAR NK_NodeKind_Scalar
#define NK_VALUE_BOOL NK_ArchiveValueType_Bool
#define NK_VALUE_FLOAT64 NK_ArchiveValueType_Float64
#define NK_VALUE_INT64 NK_ArchiveValueType_Int64
#define NK_VALUE_NULL NK_ArchiveValueType_Null
#define NK_VALUE_STRING NK_ArchiveValueType_String
#define NK_VALUE_UINT64 NK_ArchiveValueType_Uint64
#define NK_XML NK_SerializationFormat_XML
#define NK_YAML NK_SerializationFormat_YAML
#define NkEcrireActifTexture NkWriteTextureAsset
#define NkGMigrate_0_2_vers_0_3 NkGMigrate_0_2_To_0_3
#define NkTexCuisson NkTexBakeSettings
#define NkTexFormatEstCompresse NkTexFormatIsCompressed
#define NkTexFormatEstSrgb NkTexFormatIsSrgb
#define NkTexFormatNom NkTexFormatName
#define NkTexFormatOctetsParPixel NkTexFormatBytesPerPixel
#define NkTexNiveauSource NkTexSourceLevel
#define NkTexNiveauVue NkTexLevelView
#define NkTexVue NkTexView

#if defined(__clang__)
#pragma clang deprecated(NK_AUTO_DETECT, "ancien nom, remplacé par NK_SerializationFormat_Auto_Detect")
#pragma clang deprecated(NK_JSON, "ancien nom, remplacé par NK_SerializationFormat_JSON")
#pragma clang deprecated(NK_NATIVE, "ancien nom, remplacé par NK_SerializationFormat_Native")
#pragma clang deprecated(NK_NATIVE_TYPE_ARRAY, "ancien nom, remplacé par NK_NativeType_Array")
#pragma clang deprecated(NK_NATIVE_TYPE_BOOL, "ancien nom, remplacé par NK_NativeType_Bool")
#pragma clang deprecated(NK_NATIVE_TYPE_FLOAT64, "ancien nom, remplacé par NK_NativeType_Float64")
#pragma clang deprecated(NK_NATIVE_TYPE_INT64, "ancien nom, remplacé par NK_NativeType_Int64")
#pragma clang deprecated(NK_NATIVE_TYPE_NULL, "ancien nom, remplacé par NK_NativeType_Null")
#pragma clang deprecated(NK_NATIVE_TYPE_OBJECT, "ancien nom, remplacé par NK_NativeType_Object")
#pragma clang deprecated(NK_NATIVE_TYPE_STRING, "ancien nom, remplacé par NK_NativeType_String")
#pragma clang deprecated(NK_NATIVE_TYPE_UINT64, "ancien nom, remplacé par NK_NativeType_Uint64")
#pragma clang deprecated(NK_NODE_ARRAY, "ancien nom, remplacé par NK_NodeKind_Array")
#pragma clang deprecated(NK_NODE_OBJECT, "ancien nom, remplacé par NK_NodeKind_Object")
#pragma clang deprecated(NK_NODE_SCALAR, "ancien nom, remplacé par NK_NodeKind_Scalar")
#pragma clang deprecated(NK_VALUE_BOOL, "ancien nom, remplacé par NK_ArchiveValueType_Bool")
#pragma clang deprecated(NK_VALUE_FLOAT64, "ancien nom, remplacé par NK_ArchiveValueType_Float64")
#pragma clang deprecated(NK_VALUE_INT64, "ancien nom, remplacé par NK_ArchiveValueType_Int64")
#pragma clang deprecated(NK_VALUE_NULL, "ancien nom, remplacé par NK_ArchiveValueType_Null")
#pragma clang deprecated(NK_VALUE_STRING, "ancien nom, remplacé par NK_ArchiveValueType_String")
#pragma clang deprecated(NK_VALUE_UINT64, "ancien nom, remplacé par NK_ArchiveValueType_Uint64")
#pragma clang deprecated(NK_XML, "ancien nom, remplacé par NK_SerializationFormat_XML")
#pragma clang deprecated(NK_YAML, "ancien nom, remplacé par NK_SerializationFormat_YAML")
#pragma clang deprecated(NkEcrireActifTexture, "ancien nom, remplacé par NkWriteTextureAsset")
#pragma clang deprecated(NkGMigrate_0_2_vers_0_3, "ancien nom, remplacé par NkGMigrate_0_2_To_0_3")
#pragma clang deprecated(NkTexCuisson, "ancien nom, remplacé par NkTexBakeSettings")
#pragma clang deprecated(NkTexFormatEstCompresse, "ancien nom, remplacé par NkTexFormatIsCompressed")
#pragma clang deprecated(NkTexFormatEstSrgb, "ancien nom, remplacé par NkTexFormatIsSrgb")
#pragma clang deprecated(NkTexFormatNom, "ancien nom, remplacé par NkTexFormatName")
#pragma clang deprecated(NkTexFormatOctetsParPixel, "ancien nom, remplacé par NkTexFormatBytesPerPixel")
#pragma clang deprecated(NkTexNiveauSource, "ancien nom, remplacé par NkTexSourceLevel")
#pragma clang deprecated(NkTexNiveauVue, "ancien nom, remplacé par NkTexLevelView")
#pragma clang deprecated(NkTexVue, "ancien nom, remplacé par NkTexView")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKSERIALIZATION_H__
