---
titre: Migrating NKReflection: former and new names
resume: The former names of NKReflection and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkreflection
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `reflection::NkMethodFlags::NK_ABSTRACT` | `reflection::NkMethodFlags::NK_MethodFlags_Abstract` | enum value |
| `reflection::NkMethodFlags::NK_MCLASSBOUND` | `reflection::NkMethodFlags::NK_MethodFlags_Class_Bound` | enum value |
| `reflection::NkMethodFlags::NK_MCONST` | `reflection::NkMethodFlags::NK_MethodFlags_Const` | enum value |
| `reflection::NkMethodFlags::NK_MDEPRECATED` | `reflection::NkMethodFlags::NK_MethodFlags_Deprecated` | enum value |
| `reflection::NkMethodFlags::NK_MFINAL` | `reflection::NkMethodFlags::NK_MethodFlags_Final` | enum value |
| `reflection::NkMethodFlags::NK_NONE` | `reflection::NkMethodFlags::NK_MethodFlags_None` | enum value |
| `reflection::NkMethodFlags::NK_STATIC` | `reflection::NkMethodFlags::NK_MethodFlags_Static` | enum value |
| `reflection::NkMethodFlags::NK_VIRTUAL` | `reflection::NkMethodFlags::NK_MethodFlags_Virtual` | enum value |
| `reflection::NkPropertyFlags::NK_NONE` | `reflection::NkPropertyFlags::NK_PropertyFlags_None` | enum value |
| `reflection::NkPropertyFlags::NK_PCONST` | `reflection::NkPropertyFlags::NK_PropertyFlags_Const` | enum value |
| `reflection::NkPropertyFlags::NK_PDEPRECATED` | `reflection::NkPropertyFlags::NK_PropertyFlags_Deprecated` | enum value |
| `reflection::NkPropertyFlags::NK_READ_ONLY` | `reflection::NkPropertyFlags::NK_PropertyFlags_Read_Only` | enum value |
| `reflection::NkPropertyFlags::NK_STATIC` | `reflection::NkPropertyFlags::NK_PropertyFlags_Static` | enum value |
| `reflection::NkPropertyFlags::NK_TRANSIENT` | `reflection::NkPropertyFlags::NK_PropertyFlags_Transient` | enum value |
| `reflection::NkPropertyFlags::NK_WRITE_ONLY` | `reflection::NkPropertyFlags::NK_PropertyFlags_Write_Only` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_ADVANCED` | `reflection::NkReflectMeta::NK_ReflectMeta_Advanced` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_BP_CALLABLE` | `reflection::NkReflectMeta::NK_ReflectMeta_Bp_Callable` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_BP_PURE` | `reflection::NkReflectMeta::NK_ReflectMeta_Bp_Pure` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_BP_READONLY` | `reflection::NkReflectMeta::NK_ReflectMeta_Bp_Read_Only` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_BP_READWRITE` | `reflection::NkReflectMeta::NK_ReflectMeta_Bp_Read_Write` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_COLOR_PICKER` | `reflection::NkReflectMeta::NK_ReflectMeta_Color_Picker` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_DUPLICATE` | `reflection::NkReflectMeta::NK_ReflectMeta_Duplicate` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_EDIT_ANYWHERE` | `reflection::NkReflectMeta::NK_ReflectMeta_Edit_Anywhere` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_EDIT_DEFAULTS` | `reflection::NkReflectMeta::NK_ReflectMeta_Edit_Defaults` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_EDIT_FIXEDSIZE` | `reflection::NkReflectMeta::NK_ReflectMeta_Edit_Fixed_Size` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_HIDE_EDITOR` | `reflection::NkReflectMeta::NK_ReflectMeta_Hide_Editor` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_INSTANCED` | `reflection::NkReflectMeta::NK_ReflectMeta_Instanced` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_META_NONE` | `reflection::NkReflectMeta::NK_ReflectMeta_None` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_MULTILINE` | `reflection::NkReflectMeta::NK_ReflectMeta_Multiline` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_NEVER_DUP` | `reflection::NkReflectMeta::NK_ReflectMeta_Never_Dup` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_NO_EDIT` | `reflection::NkReflectMeta::NK_ReflectMeta_No_Edit` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_PASSWORD` | `reflection::NkReflectMeta::NK_ReflectMeta_Password` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_RANGE` | `reflection::NkReflectMeta::NK_ReflectMeta_Range` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_READONLY` | `reflection::NkReflectMeta::NK_ReflectMeta_Read_Only` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_REP_NOTIFY` | `reflection::NkReflectMeta::NK_ReflectMeta_Rep_Notify` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_REP_SKIPOWNER` | `reflection::NkReflectMeta::NK_ReflectMeta_Rep_Skip_Owner` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_REPLICATED` | `reflection::NkReflectMeta::NK_ReflectMeta_Replicated` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_SERIALIZE` | `reflection::NkReflectMeta::NK_ReflectMeta_Serialize` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_SERIALIZE_DEF` | `reflection::NkReflectMeta::NK_ReflectMeta_Serialize_Def` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_TRANSIENT` | `reflection::NkReflectMeta::NK_ReflectMeta_Transient` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_USER0` | `reflection::NkReflectMeta::NK_ReflectMeta_User_0` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_USER1` | `reflection::NkReflectMeta::NK_ReflectMeta_User_1` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_USER2` | `reflection::NkReflectMeta::NK_ReflectMeta_User_2` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_USER3` | `reflection::NkReflectMeta::NK_ReflectMeta_User_3` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_USER4` | `reflection::NkReflectMeta::NK_ReflectMeta_User_4` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_USER5` | `reflection::NkReflectMeta::NK_ReflectMeta_User_5` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_USER6` | `reflection::NkReflectMeta::NK_ReflectMeta_User_6` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_USER7` | `reflection::NkReflectMeta::NK_ReflectMeta_User_7` | enum value |
| `reflection::NkReflectMeta::NK_REFLECT_VISIBLE` | `reflection::NkReflectMeta::NK_ReflectMeta_Visible` | enum value |
| `reflection::NkTypeCategory::NK_ARRAY` | `reflection::NkTypeCategory::NK_TypeCategory_Array` | enum value |
| `reflection::NkTypeCategory::NK_BOOL` | `reflection::NkTypeCategory::NK_TypeCategory_Bool` | enum value |
| `reflection::NkTypeCategory::NK_CLASS` | `reflection::NkTypeCategory::NK_TypeCategory_Class` | enum value |
| `reflection::NkTypeCategory::NK_ENUM` | `reflection::NkTypeCategory::NK_TypeCategory_Enum` | enum value |
| `reflection::NkTypeCategory::NK_FLOAT32` | `reflection::NkTypeCategory::NK_TypeCategory_Float_32` | enum value |
| `reflection::NkTypeCategory::NK_FLOAT64` | `reflection::NkTypeCategory::NK_TypeCategory_Float_64` | enum value |
| `reflection::NkTypeCategory::NK_FUNCTION` | `reflection::NkTypeCategory::NK_TypeCategory_Function` | enum value |
| `reflection::NkTypeCategory::NK_INT16` | `reflection::NkTypeCategory::NK_TypeCategory_Int_16` | enum value |
| `reflection::NkTypeCategory::NK_INT32` | `reflection::NkTypeCategory::NK_TypeCategory_Int_32` | enum value |
| `reflection::NkTypeCategory::NK_INT64` | `reflection::NkTypeCategory::NK_TypeCategory_Int_64` | enum value |
| `reflection::NkTypeCategory::NK_INT8` | `reflection::NkTypeCategory::NK_TypeCategory_Int_8` | enum value |
| `reflection::NkTypeCategory::NK_nk_char` | `reflection::NkTypeCategory::NK_TypeCategory_Char` | enum value |
| `reflection::NkTypeCategory::NK_POINTER` | `reflection::NkTypeCategory::NK_TypeCategory_Pointer` | enum value |
| `reflection::NkTypeCategory::NK_REFERENCE` | `reflection::NkTypeCategory::NK_TypeCategory_Reference` | enum value |
| `reflection::NkTypeCategory::NK_STRING` | `reflection::NkTypeCategory::NK_TypeCategory_String` | enum value |
| `reflection::NkTypeCategory::NK_STRUCT` | `reflection::NkTypeCategory::NK_TypeCategory_Struct` | enum value |
| `reflection::NkTypeCategory::NK_UINT16` | `reflection::NkTypeCategory::NK_TypeCategory_Uint_16` | enum value |
| `reflection::NkTypeCategory::NK_UINT32` | `reflection::NkTypeCategory::NK_TypeCategory_Uint_32` | enum value |
| `reflection::NkTypeCategory::NK_UINT64` | `reflection::NkTypeCategory::NK_TypeCategory_Uint_64` | enum value |
| `reflection::NkTypeCategory::NK_UINT8` | `reflection::NkTypeCategory::NK_TypeCategory_Uint_8` | enum value |
| `reflection::NkTypeCategory::NK_UNION` | `reflection::NkTypeCategory::NK_TypeCategory_Union` | enum value |
| `reflection::NkTypeCategory::NK_UNKNOWN` | `reflection::NkTypeCategory::NK_TypeCategory_Unknown` | enum value |
| `reflection::NkTypeCategory::NK_VECTOR` | `reflection::NkTypeCategory::NK_TypeCategory_Vector` | enum value |
| `reflection::NkTypeCategory::NK_VOID` | `reflection::NkTypeCategory::NK_TypeCategory_Void` | enum value |
