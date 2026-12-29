// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKReflection.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKReflection, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKREFLECTION_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKREFLECTION_H__

#define NK_ABSTRACT NK_MethodFlags_Abstract
#define NK_CLASS NK_TypeCategory_Class
#define NK_FLOAT32 NK_TypeCategory_Float_32
#define NK_FLOAT64 NK_TypeCategory_Float_64
#define NK_INT16 NK_TypeCategory_Int_16
#define NK_INT32 NK_TypeCategory_Int_32
#define NK_INT64 NK_TypeCategory_Int_64
#define NK_INT8 NK_TypeCategory_Int_8
#define NK_MCLASSBOUND NK_MethodFlags_Class_Bound
#define NK_MCONST NK_MethodFlags_Const
#define NK_MDEPRECATED NK_MethodFlags_Deprecated
#define NK_MFINAL NK_MethodFlags_Final
#define NK_PCONST NK_PropertyFlags_Const
#define NK_PDEPRECATED NK_PropertyFlags_Deprecated
#define NK_POINTER NK_TypeCategory_Pointer
#define NK_READ_ONLY NK_PropertyFlags_Read_Only
#define NK_REFERENCE NK_TypeCategory_Reference
#define NK_REFLECT_ADVANCED NK_ReflectMeta_Advanced
#define NK_REFLECT_BP_CALLABLE NK_ReflectMeta_Bp_Callable
#define NK_REFLECT_BP_PURE NK_ReflectMeta_Bp_Pure
#define NK_REFLECT_BP_READONLY NK_ReflectMeta_Bp_Read_Only
#define NK_REFLECT_BP_READWRITE NK_ReflectMeta_Bp_Read_Write
#define NK_REFLECT_COLOR_PICKER NK_ReflectMeta_Color_Picker
#define NK_REFLECT_DUPLICATE NK_ReflectMeta_Duplicate
#define NK_REFLECT_EDIT_ANYWHERE NK_ReflectMeta_Edit_Anywhere
#define NK_REFLECT_EDIT_DEFAULTS NK_ReflectMeta_Edit_Defaults
#define NK_REFLECT_EDIT_FIXEDSIZE NK_ReflectMeta_Edit_Fixed_Size
#define NK_REFLECT_HIDE_EDITOR NK_ReflectMeta_Hide_Editor
#define NK_REFLECT_INSTANCED NK_ReflectMeta_Instanced
#define NK_REFLECT_META_NONE NK_ReflectMeta_None
#define NK_REFLECT_MULTILINE NK_ReflectMeta_Multiline
#define NK_REFLECT_NEVER_DUP NK_ReflectMeta_Never_Dup
#define NK_REFLECT_NO_EDIT NK_ReflectMeta_No_Edit
#define NK_REFLECT_PASSWORD NK_ReflectMeta_Password
#define NK_REFLECT_RANGE NK_ReflectMeta_Range
#define NK_REFLECT_READONLY NK_ReflectMeta_Read_Only
#define NK_REFLECT_REPLICATED NK_ReflectMeta_Replicated
#define NK_REFLECT_REP_NOTIFY NK_ReflectMeta_Rep_Notify
#define NK_REFLECT_REP_SKIPOWNER NK_ReflectMeta_Rep_Skip_Owner
#define NK_REFLECT_SERIALIZE NK_ReflectMeta_Serialize
#define NK_REFLECT_SERIALIZE_DEF NK_ReflectMeta_Serialize_Def
#define NK_REFLECT_TRANSIENT NK_ReflectMeta_Transient
#define NK_REFLECT_USER0 NK_ReflectMeta_User_0
#define NK_REFLECT_USER1 NK_ReflectMeta_User_1
#define NK_REFLECT_USER2 NK_ReflectMeta_User_2
#define NK_REFLECT_USER3 NK_ReflectMeta_User_3
#define NK_REFLECT_USER4 NK_ReflectMeta_User_4
#define NK_REFLECT_USER5 NK_ReflectMeta_User_5
#define NK_REFLECT_USER6 NK_ReflectMeta_User_6
#define NK_REFLECT_USER7 NK_ReflectMeta_User_7
#define NK_REFLECT_VISIBLE NK_ReflectMeta_Visible
#define NK_TRANSIENT NK_PropertyFlags_Transient
#define NK_UINT64 NK_TypeCategory_Uint_64
#define NK_UINT8 NK_TypeCategory_Uint_8
#define NK_UNION NK_TypeCategory_Union
#define NK_VECTOR NK_TypeCategory_Vector
#define NK_WRITE_ONLY NK_PropertyFlags_Write_Only
#define NK_nk_char NK_TypeCategory_Char
#define NkEssaiEntiers NkIntegerProbe

#if defined(__clang__)
#pragma clang deprecated(NK_ABSTRACT, "ancien nom : NK_MethodFlags_Abstract")
#pragma clang deprecated(NK_CLASS, "ancien nom : NK_TypeCategory_Class")
#pragma clang deprecated(NK_FLOAT32, "ancien nom : NK_TypeCategory_Float_32")
#pragma clang deprecated(NK_FLOAT64, "ancien nom : NK_TypeCategory_Float_64")
#pragma clang deprecated(NK_INT16, "ancien nom : NK_TypeCategory_Int_16")
#pragma clang deprecated(NK_INT32, "ancien nom : NK_TypeCategory_Int_32")
#pragma clang deprecated(NK_INT64, "ancien nom : NK_TypeCategory_Int_64")
#pragma clang deprecated(NK_INT8, "ancien nom : NK_TypeCategory_Int_8")
#pragma clang deprecated(NK_MCLASSBOUND, "ancien nom : NK_MethodFlags_Class_Bound")
#pragma clang deprecated(NK_MCONST, "ancien nom : NK_MethodFlags_Const")
#pragma clang deprecated(NK_MDEPRECATED, "ancien nom : NK_MethodFlags_Deprecated")
#pragma clang deprecated(NK_MFINAL, "ancien nom : NK_MethodFlags_Final")
#pragma clang deprecated(NK_PCONST, "ancien nom : NK_PropertyFlags_Const")
#pragma clang deprecated(NK_PDEPRECATED, "ancien nom : NK_PropertyFlags_Deprecated")
#pragma clang deprecated(NK_POINTER, "ancien nom : NK_TypeCategory_Pointer")
#pragma clang deprecated(NK_READ_ONLY, "ancien nom : NK_PropertyFlags_Read_Only")
#pragma clang deprecated(NK_REFERENCE, "ancien nom : NK_TypeCategory_Reference")
#pragma clang deprecated(NK_REFLECT_ADVANCED, "ancien nom : NK_ReflectMeta_Advanced")
#pragma clang deprecated(NK_REFLECT_BP_CALLABLE, "ancien nom : NK_ReflectMeta_Bp_Callable")
#pragma clang deprecated(NK_REFLECT_BP_PURE, "ancien nom : NK_ReflectMeta_Bp_Pure")
#pragma clang deprecated(NK_REFLECT_BP_READONLY, "ancien nom : NK_ReflectMeta_Bp_Read_Only")
#pragma clang deprecated(NK_REFLECT_BP_READWRITE, "ancien nom : NK_ReflectMeta_Bp_Read_Write")
#pragma clang deprecated(NK_REFLECT_COLOR_PICKER, "ancien nom : NK_ReflectMeta_Color_Picker")
#pragma clang deprecated(NK_REFLECT_DUPLICATE, "ancien nom : NK_ReflectMeta_Duplicate")
#pragma clang deprecated(NK_REFLECT_EDIT_ANYWHERE, "ancien nom : NK_ReflectMeta_Edit_Anywhere")
#pragma clang deprecated(NK_REFLECT_EDIT_DEFAULTS, "ancien nom : NK_ReflectMeta_Edit_Defaults")
#pragma clang deprecated(NK_REFLECT_EDIT_FIXEDSIZE, "ancien nom : NK_ReflectMeta_Edit_Fixed_Size")
#pragma clang deprecated(NK_REFLECT_HIDE_EDITOR, "ancien nom : NK_ReflectMeta_Hide_Editor")
#pragma clang deprecated(NK_REFLECT_INSTANCED, "ancien nom : NK_ReflectMeta_Instanced")
#pragma clang deprecated(NK_REFLECT_META_NONE, "ancien nom : NK_ReflectMeta_None")
#pragma clang deprecated(NK_REFLECT_MULTILINE, "ancien nom : NK_ReflectMeta_Multiline")
#pragma clang deprecated(NK_REFLECT_NEVER_DUP, "ancien nom : NK_ReflectMeta_Never_Dup")
#pragma clang deprecated(NK_REFLECT_NO_EDIT, "ancien nom : NK_ReflectMeta_No_Edit")
#pragma clang deprecated(NK_REFLECT_PASSWORD, "ancien nom : NK_ReflectMeta_Password")
#pragma clang deprecated(NK_REFLECT_RANGE, "ancien nom : NK_ReflectMeta_Range")
#pragma clang deprecated(NK_REFLECT_READONLY, "ancien nom : NK_ReflectMeta_Read_Only")
#pragma clang deprecated(NK_REFLECT_REPLICATED, "ancien nom : NK_ReflectMeta_Replicated")
#pragma clang deprecated(NK_REFLECT_REP_NOTIFY, "ancien nom : NK_ReflectMeta_Rep_Notify")
#pragma clang deprecated(NK_REFLECT_REP_SKIPOWNER, "ancien nom : NK_ReflectMeta_Rep_Skip_Owner")
#pragma clang deprecated(NK_REFLECT_SERIALIZE, "ancien nom : NK_ReflectMeta_Serialize")
#pragma clang deprecated(NK_REFLECT_SERIALIZE_DEF, "ancien nom : NK_ReflectMeta_Serialize_Def")
#pragma clang deprecated(NK_REFLECT_TRANSIENT, "ancien nom : NK_ReflectMeta_Transient")
#pragma clang deprecated(NK_REFLECT_USER0, "ancien nom : NK_ReflectMeta_User_0")
#pragma clang deprecated(NK_REFLECT_USER1, "ancien nom : NK_ReflectMeta_User_1")
#pragma clang deprecated(NK_REFLECT_USER2, "ancien nom : NK_ReflectMeta_User_2")
#pragma clang deprecated(NK_REFLECT_USER3, "ancien nom : NK_ReflectMeta_User_3")
#pragma clang deprecated(NK_REFLECT_USER4, "ancien nom : NK_ReflectMeta_User_4")
#pragma clang deprecated(NK_REFLECT_USER5, "ancien nom : NK_ReflectMeta_User_5")
#pragma clang deprecated(NK_REFLECT_USER6, "ancien nom : NK_ReflectMeta_User_6")
#pragma clang deprecated(NK_REFLECT_USER7, "ancien nom : NK_ReflectMeta_User_7")
#pragma clang deprecated(NK_REFLECT_VISIBLE, "ancien nom : NK_ReflectMeta_Visible")
#pragma clang deprecated(NK_TRANSIENT, "ancien nom : NK_PropertyFlags_Transient")
#pragma clang deprecated(NK_UINT64, "ancien nom : NK_TypeCategory_Uint_64")
#pragma clang deprecated(NK_UINT8, "ancien nom : NK_TypeCategory_Uint_8")
#pragma clang deprecated(NK_UNION, "ancien nom : NK_TypeCategory_Union")
#pragma clang deprecated(NK_VECTOR, "ancien nom : NK_TypeCategory_Vector")
#pragma clang deprecated(NK_WRITE_ONLY, "ancien nom : NK_PropertyFlags_Write_Only")
#pragma clang deprecated(NK_nk_char, "ancien nom : NK_TypeCategory_Char")
#pragma clang deprecated(NkEssaiEntiers, "ancien nom : NkIntegerProbe")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKREFLECTION_H__
