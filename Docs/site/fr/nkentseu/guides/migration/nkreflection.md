---
titre: Migration de NKReflection : anciens et nouveaux noms
resume: Les anciens noms de NKReflection et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkreflection
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `reflection::NkMethodFlags::NK_ABSTRACT` | `reflection::NkMethodFlags::NK_MethodFlags_Abstract` | valeur d'énumération |
| `reflection::NkMethodFlags::NK_MCLASSBOUND` | `reflection::NkMethodFlags::NK_MethodFlags_Class_Bound` | valeur d'énumération |
| `reflection::NkMethodFlags::NK_MCONST` | `reflection::NkMethodFlags::NK_MethodFlags_Const` | valeur d'énumération |
| `reflection::NkMethodFlags::NK_MDEPRECATED` | `reflection::NkMethodFlags::NK_MethodFlags_Deprecated` | valeur d'énumération |
| `reflection::NkMethodFlags::NK_MFINAL` | `reflection::NkMethodFlags::NK_MethodFlags_Final` | valeur d'énumération |
| `reflection::NkMethodFlags::NK_NONE` | `reflection::NkMethodFlags::NK_MethodFlags_None` | valeur d'énumération |
| `reflection::NkMethodFlags::NK_STATIC` | `reflection::NkMethodFlags::NK_MethodFlags_Static` | valeur d'énumération |
| `reflection::NkMethodFlags::NK_VIRTUAL` | `reflection::NkMethodFlags::NK_MethodFlags_Virtual` | valeur d'énumération |
| `reflection::NkPropertyFlags::NK_NONE` | `reflection::NkPropertyFlags::NK_PropertyFlags_None` | valeur d'énumération |
| `reflection::NkPropertyFlags::NK_PCONST` | `reflection::NkPropertyFlags::NK_PropertyFlags_Const` | valeur d'énumération |
| `reflection::NkPropertyFlags::NK_PDEPRECATED` | `reflection::NkPropertyFlags::NK_PropertyFlags_Deprecated` | valeur d'énumération |
| `reflection::NkPropertyFlags::NK_READ_ONLY` | `reflection::NkPropertyFlags::NK_PropertyFlags_Read_Only` | valeur d'énumération |
| `reflection::NkPropertyFlags::NK_STATIC` | `reflection::NkPropertyFlags::NK_PropertyFlags_Static` | valeur d'énumération |
| `reflection::NkPropertyFlags::NK_TRANSIENT` | `reflection::NkPropertyFlags::NK_PropertyFlags_Transient` | valeur d'énumération |
| `reflection::NkPropertyFlags::NK_WRITE_ONLY` | `reflection::NkPropertyFlags::NK_PropertyFlags_Write_Only` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_ADVANCED` | `reflection::NkReflectMeta::NK_ReflectMeta_Advanced` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_BP_CALLABLE` | `reflection::NkReflectMeta::NK_ReflectMeta_Bp_Callable` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_BP_PURE` | `reflection::NkReflectMeta::NK_ReflectMeta_Bp_Pure` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_BP_READONLY` | `reflection::NkReflectMeta::NK_ReflectMeta_Bp_Read_Only` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_BP_READWRITE` | `reflection::NkReflectMeta::NK_ReflectMeta_Bp_Read_Write` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_COLOR_PICKER` | `reflection::NkReflectMeta::NK_ReflectMeta_Color_Picker` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_DUPLICATE` | `reflection::NkReflectMeta::NK_ReflectMeta_Duplicate` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_EDIT_ANYWHERE` | `reflection::NkReflectMeta::NK_ReflectMeta_Edit_Anywhere` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_EDIT_DEFAULTS` | `reflection::NkReflectMeta::NK_ReflectMeta_Edit_Defaults` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_EDIT_FIXEDSIZE` | `reflection::NkReflectMeta::NK_ReflectMeta_Edit_Fixed_Size` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_HIDE_EDITOR` | `reflection::NkReflectMeta::NK_ReflectMeta_Hide_Editor` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_INSTANCED` | `reflection::NkReflectMeta::NK_ReflectMeta_Instanced` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_META_NONE` | `reflection::NkReflectMeta::NK_ReflectMeta_None` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_MULTILINE` | `reflection::NkReflectMeta::NK_ReflectMeta_Multiline` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_NEVER_DUP` | `reflection::NkReflectMeta::NK_ReflectMeta_Never_Dup` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_NO_EDIT` | `reflection::NkReflectMeta::NK_ReflectMeta_No_Edit` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_PASSWORD` | `reflection::NkReflectMeta::NK_ReflectMeta_Password` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_RANGE` | `reflection::NkReflectMeta::NK_ReflectMeta_Range` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_READONLY` | `reflection::NkReflectMeta::NK_ReflectMeta_Read_Only` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_REP_NOTIFY` | `reflection::NkReflectMeta::NK_ReflectMeta_Rep_Notify` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_REP_SKIPOWNER` | `reflection::NkReflectMeta::NK_ReflectMeta_Rep_Skip_Owner` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_REPLICATED` | `reflection::NkReflectMeta::NK_ReflectMeta_Replicated` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_SERIALIZE` | `reflection::NkReflectMeta::NK_ReflectMeta_Serialize` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_SERIALIZE_DEF` | `reflection::NkReflectMeta::NK_ReflectMeta_Serialize_Def` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_TRANSIENT` | `reflection::NkReflectMeta::NK_ReflectMeta_Transient` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_USER0` | `reflection::NkReflectMeta::NK_ReflectMeta_User_0` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_USER1` | `reflection::NkReflectMeta::NK_ReflectMeta_User_1` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_USER2` | `reflection::NkReflectMeta::NK_ReflectMeta_User_2` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_USER3` | `reflection::NkReflectMeta::NK_ReflectMeta_User_3` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_USER4` | `reflection::NkReflectMeta::NK_ReflectMeta_User_4` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_USER5` | `reflection::NkReflectMeta::NK_ReflectMeta_User_5` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_USER6` | `reflection::NkReflectMeta::NK_ReflectMeta_User_6` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_USER7` | `reflection::NkReflectMeta::NK_ReflectMeta_User_7` | valeur d'énumération |
| `reflection::NkReflectMeta::NK_REFLECT_VISIBLE` | `reflection::NkReflectMeta::NK_ReflectMeta_Visible` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_ARRAY` | `reflection::NkTypeCategory::NK_TypeCategory_Array` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_BOOL` | `reflection::NkTypeCategory::NK_TypeCategory_Bool` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_CLASS` | `reflection::NkTypeCategory::NK_TypeCategory_Class` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_ENUM` | `reflection::NkTypeCategory::NK_TypeCategory_Enum` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_FLOAT32` | `reflection::NkTypeCategory::NK_TypeCategory_Float_32` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_FLOAT64` | `reflection::NkTypeCategory::NK_TypeCategory_Float_64` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_FUNCTION` | `reflection::NkTypeCategory::NK_TypeCategory_Function` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_INT16` | `reflection::NkTypeCategory::NK_TypeCategory_Int_16` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_INT32` | `reflection::NkTypeCategory::NK_TypeCategory_Int_32` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_INT64` | `reflection::NkTypeCategory::NK_TypeCategory_Int_64` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_INT8` | `reflection::NkTypeCategory::NK_TypeCategory_Int_8` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_nk_char` | `reflection::NkTypeCategory::NK_TypeCategory_Char` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_POINTER` | `reflection::NkTypeCategory::NK_TypeCategory_Pointer` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_REFERENCE` | `reflection::NkTypeCategory::NK_TypeCategory_Reference` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_STRING` | `reflection::NkTypeCategory::NK_TypeCategory_String` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_STRUCT` | `reflection::NkTypeCategory::NK_TypeCategory_Struct` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_UINT16` | `reflection::NkTypeCategory::NK_TypeCategory_Uint_16` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_UINT32` | `reflection::NkTypeCategory::NK_TypeCategory_Uint_32` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_UINT64` | `reflection::NkTypeCategory::NK_TypeCategory_Uint_64` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_UINT8` | `reflection::NkTypeCategory::NK_TypeCategory_Uint_8` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_UNION` | `reflection::NkTypeCategory::NK_TypeCategory_Union` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_UNKNOWN` | `reflection::NkTypeCategory::NK_TypeCategory_Unknown` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_VECTOR` | `reflection::NkTypeCategory::NK_TypeCategory_Vector` | valeur d'énumération |
| `reflection::NkTypeCategory::NK_VOID` | `reflection::NkTypeCategory::NK_TypeCategory_Void` | valeur d'énumération |
