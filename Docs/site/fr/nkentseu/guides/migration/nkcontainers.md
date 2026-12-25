---
titre: Migration de NKContainers : anciens et nouveaux noms
resume: Les anciens noms de NKContainers et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkcontainers
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `encoding::NkConversionResult::NK_SOURCE_EXHAUSTED` | `encoding::NkConversionResult::NK_ConversionResult_Source_Exhausted` | valeur d'énumération |
| `encoding::NkConversionResult::NK_SOURCE_ILLEGAL` | `encoding::NkConversionResult::NK_ConversionResult_Source_Illegal` | valeur d'énumération |
| `encoding::NkConversionResult::NK_SUCCESS` | `encoding::NkConversionResult::NK_ConversionResult_Success` | valeur d'énumération |
| `encoding::NkConversionResult::NK_TARGET_EXHAUSTED` | `encoding::NkConversionResult::NK_ConversionResult_Target_Exhausted` | valeur d'énumération |
| `encoding::NkEncodingType::NK_ASCII` | `encoding::NkEncodingType::NK_EncodingType_ASCII` | valeur d'énumération |
| `encoding::NkEncodingType::NK_LATIN1` | `encoding::NkEncodingType::NK_EncodingType_Latin_1` | valeur d'énumération |
| `encoding::NkEncodingType::NK_UNKNOWN` | `encoding::NkEncodingType::NK_EncodingType_Unknown` | valeur d'énumération |
| `encoding::NkEncodingType::NK_UTF16BE` | `encoding::NkEncodingType::NK_EncodingType_UTF16_BE` | valeur d'énumération |
| `encoding::NkEncodingType::NK_UTF16LE` | `encoding::NkEncodingType::NK_EncodingType_UTF16_LE` | valeur d'énumération |
| `encoding::NkEncodingType::NK_UTF32BE` | `encoding::NkEncodingType::NK_EncodingType_UTF32_BE` | valeur d'énumération |
| `encoding::NkEncodingType::NK_UTF32LE` | `encoding::NkEncodingType::NK_EncodingType_UTF32_LE` | valeur d'énumération |
| `encoding::NkEncodingType::NK_UTF8` | `encoding::NkEncodingType::NK_EncodingType_UTF8` | valeur d'énumération |
| `errors::NkVectorError::NK_BAD_ALLOC` | `errors::NkVectorError::NK_VectorError_Bad_Alloc` | valeur d'énumération |
| `errors::NkVectorError::NK_INVALID_ARGUMENT` | `errors::NkVectorError::NK_VectorError_Invalid_Argument` | valeur d'énumération |
| `errors::NkVectorError::NK_LENGTH_ERROR` | `errors::NkVectorError::NK_VectorError_Length_Error` | valeur d'énumération |
| `errors::NkVectorError::NK_OUT_OF_MEMORY` | `errors::NkVectorError::NK_VectorError_Out_Of_Memory` | valeur d'énumération |
| `errors::NkVectorError::NK_OUT_OF_RANGE` | `errors::NkVectorError::NK_VectorError_Out_Of_Range` | valeur d'énumération |
| `errors::NkVectorError::NK_OVERFLOW` | `errors::NkVectorError::NK_VectorError_Overflow` | valeur d'énumération |
| `errors::NkVectorError::NK_SUCCESS` | `errors::NkVectorError::NK_VectorError_Success` | valeur d'énumération |
| `errors::NkVectorError::NK_UNDERFLOW` | `errors::NkVectorError::NK_VectorError_Underflow` | valeur d'énumération |
| `NkMap::Color::BLACK` | `NkMap::Color::NK_Color_Black` | valeur d'énumération |
| `NkMap::Color::RED` | `NkMap::Color::NK_Color_Red` | valeur d'énumération |
| `NkSet::Color::BLACK` | `NkSet::Color::NK_Color_Black` | valeur d'énumération |
| `NkSet::Color::RED` | `NkSet::Color::NK_Color_Red` | valeur d'énumération |
| `detail::NkFusionStable` | `detail::NkStableMerge` | fonction |
| `detail::NkSwapValeurs` | `detail::NkSwapValues` | fonction |
| `detail::NkTriFusionRec` | `detail::NkMergeSortRec` | fonction |
| `detail::NkTriInsertion` | `detail::NkInsertionSort` | fonction |
