/**
 * @file NkLegacyNamesNKECS.h
 * @brief Les anciens noms publics du module NKECS, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKECS_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKECS_H__

#define NK_FieldType_Mat_4 NK_FieldType_Mat4
#define NK_FieldType_Vec_2 NK_FieldType_Vec2
#define NK_FieldType_Vec_3 NK_FieldType_Vec3
#define NK_FieldType_Vec_4 NK_FieldType_Vec4
#define NkBancPoids NkBenchWeight
#define NkMemesNoms NkSameNames
#define NkMeta_Advanced NK_MetaFlag_Advanced
#define NkMeta_BlueprintCallable NK_MetaFlag_Blueprint_Callable
#define NkMeta_BlueprintPure NK_MetaFlag_Blueprint_Pure
#define NkMeta_BlueprintReadOnly NK_MetaFlag_Blueprint_Read_Only
#define NkMeta_BlueprintReadWrite NK_MetaFlag_Blueprint_Read_Write
#define NkMeta_ColorPicker NK_MetaFlag_Color_Picker
#define NkMeta_Duplicate NK_MetaFlag_Duplicate
#define NkMeta_EditAnywhere NK_MetaFlag_Edit_Anywhere
#define NkMeta_EditDefaultsOnly NK_MetaFlag_Edit_Defaults_Only
#define NkMeta_EditFixedSize NK_MetaFlag_Edit_Fixed_Size
#define NkMeta_HideInEditor NK_MetaFlag_Hide_In_Editor
#define NkMeta_Instanced NK_MetaFlag_Instanced
#define NkMeta_Multiline NK_MetaFlag_Multiline
#define NkMeta_NeverDuplicate NK_MetaFlag_Never_Duplicate
#define NkMeta_NoEdit NK_MetaFlag_No_Edit
#define NkMeta_NoSerialize NK_MetaFlag_No_Serialize
#define NkMeta_Password NK_MetaFlag_Password
#define NkMeta_Range NK_MetaFlag_Range
#define NkMeta_ReadOnly NK_MetaFlag_Read_Only
#define NkMeta_RepNotify NK_MetaFlag_Rep_Notify
#define NkMeta_RepSkipOwner NK_MetaFlag_Rep_Skip_Owner
#define NkMeta_Replicated NK_MetaFlag_Replicated
#define NkMeta_Serialize NK_MetaFlag_Serialize
#define NkMeta_SerializeDefault NK_MetaFlag_Serialize_Default
#define NkMeta_Transient NK_MetaFlag_Transient
#define NkMeta_User0 NK_MetaFlag_User_0
#define NkMeta_User1 NK_MetaFlag_User_1
#define NkMeta_User2 NK_MetaFlag_User_2
#define NkMeta_User3 NK_MetaFlag_User_3
#define NkMeta_User4 NK_MetaFlag_User_4
#define NkMeta_User5 NK_MetaFlag_User_5
#define NkMeta_User6 NK_MetaFlag_User_6
#define NkMeta_User7 NK_MetaFlag_User_7
#define NkMeta_Visible NK_MetaFlag_Visible
#define NkSupprimerSysteme NkSystemDeleter
#define NkSystemTypeKeyBrut NkSystemTypeKeyRaw

#if defined(__clang__)
#pragma clang deprecated(NK_FieldType_Mat_4, "ancien nom, remplacé par NK_FieldType_Mat4")
#pragma clang deprecated(NK_FieldType_Vec_2, "ancien nom, remplacé par NK_FieldType_Vec2")
#pragma clang deprecated(NK_FieldType_Vec_3, "ancien nom, remplacé par NK_FieldType_Vec3")
#pragma clang deprecated(NK_FieldType_Vec_4, "ancien nom, remplacé par NK_FieldType_Vec4")
#pragma clang deprecated(NkBancPoids, "ancien nom, remplacé par NkBenchWeight")
#pragma clang deprecated(NkMemesNoms, "ancien nom, remplacé par NkSameNames")
#pragma clang deprecated(NkMeta_Advanced, "ancien nom, remplacé par NK_MetaFlag_Advanced")
#pragma clang deprecated(NkMeta_BlueprintCallable, "ancien nom, remplacé par NK_MetaFlag_Blueprint_Callable")
#pragma clang deprecated(NkMeta_BlueprintPure, "ancien nom, remplacé par NK_MetaFlag_Blueprint_Pure")
#pragma clang deprecated(NkMeta_BlueprintReadOnly, "ancien nom, remplacé par NK_MetaFlag_Blueprint_Read_Only")
#pragma clang deprecated(NkMeta_BlueprintReadWrite, "ancien nom, remplacé par NK_MetaFlag_Blueprint_Read_Write")
#pragma clang deprecated(NkMeta_ColorPicker, "ancien nom, remplacé par NK_MetaFlag_Color_Picker")
#pragma clang deprecated(NkMeta_Duplicate, "ancien nom, remplacé par NK_MetaFlag_Duplicate")
#pragma clang deprecated(NkMeta_EditAnywhere, "ancien nom, remplacé par NK_MetaFlag_Edit_Anywhere")
#pragma clang deprecated(NkMeta_EditDefaultsOnly, "ancien nom, remplacé par NK_MetaFlag_Edit_Defaults_Only")
#pragma clang deprecated(NkMeta_EditFixedSize, "ancien nom, remplacé par NK_MetaFlag_Edit_Fixed_Size")
#pragma clang deprecated(NkMeta_HideInEditor, "ancien nom, remplacé par NK_MetaFlag_Hide_In_Editor")
#pragma clang deprecated(NkMeta_Instanced, "ancien nom, remplacé par NK_MetaFlag_Instanced")
#pragma clang deprecated(NkMeta_Multiline, "ancien nom, remplacé par NK_MetaFlag_Multiline")
#pragma clang deprecated(NkMeta_NeverDuplicate, "ancien nom, remplacé par NK_MetaFlag_Never_Duplicate")
#pragma clang deprecated(NkMeta_NoEdit, "ancien nom, remplacé par NK_MetaFlag_No_Edit")
#pragma clang deprecated(NkMeta_NoSerialize, "ancien nom, remplacé par NK_MetaFlag_No_Serialize")
#pragma clang deprecated(NkMeta_Password, "ancien nom, remplacé par NK_MetaFlag_Password")
#pragma clang deprecated(NkMeta_Range, "ancien nom, remplacé par NK_MetaFlag_Range")
#pragma clang deprecated(NkMeta_ReadOnly, "ancien nom, remplacé par NK_MetaFlag_Read_Only")
#pragma clang deprecated(NkMeta_RepNotify, "ancien nom, remplacé par NK_MetaFlag_Rep_Notify")
#pragma clang deprecated(NkMeta_RepSkipOwner, "ancien nom, remplacé par NK_MetaFlag_Rep_Skip_Owner")
#pragma clang deprecated(NkMeta_Replicated, "ancien nom, remplacé par NK_MetaFlag_Replicated")
#pragma clang deprecated(NkMeta_Serialize, "ancien nom, remplacé par NK_MetaFlag_Serialize")
#pragma clang deprecated(NkMeta_SerializeDefault, "ancien nom, remplacé par NK_MetaFlag_Serialize_Default")
#pragma clang deprecated(NkMeta_Transient, "ancien nom, remplacé par NK_MetaFlag_Transient")
#pragma clang deprecated(NkMeta_User0, "ancien nom, remplacé par NK_MetaFlag_User_0")
#pragma clang deprecated(NkMeta_User1, "ancien nom, remplacé par NK_MetaFlag_User_1")
#pragma clang deprecated(NkMeta_User2, "ancien nom, remplacé par NK_MetaFlag_User_2")
#pragma clang deprecated(NkMeta_User3, "ancien nom, remplacé par NK_MetaFlag_User_3")
#pragma clang deprecated(NkMeta_User4, "ancien nom, remplacé par NK_MetaFlag_User_4")
#pragma clang deprecated(NkMeta_User5, "ancien nom, remplacé par NK_MetaFlag_User_5")
#pragma clang deprecated(NkMeta_User6, "ancien nom, remplacé par NK_MetaFlag_User_6")
#pragma clang deprecated(NkMeta_User7, "ancien nom, remplacé par NK_MetaFlag_User_7")
#pragma clang deprecated(NkMeta_Visible, "ancien nom, remplacé par NK_MetaFlag_Visible")
#pragma clang deprecated(NkSupprimerSysteme, "ancien nom, remplacé par NkSystemDeleter")
#pragma clang deprecated(NkSystemTypeKeyBrut, "ancien nom, remplacé par NkSystemTypeKeyRaw")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKECS_H__
