---
titre: Migrating NKContainers: former and new names
resume: The former names of NKContainers and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkcontainers
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `encoding::NkConversionResult::NK_SOURCE_EXHAUSTED` | `encoding::NkConversionResult::NK_ConversionResult_Source_Exhausted` | enum value |
| `encoding::NkConversionResult::NK_SOURCE_ILLEGAL` | `encoding::NkConversionResult::NK_ConversionResult_Source_Illegal` | enum value |
| `encoding::NkConversionResult::NK_SUCCESS` | `encoding::NkConversionResult::NK_ConversionResult_Success` | enum value |
| `encoding::NkConversionResult::NK_TARGET_EXHAUSTED` | `encoding::NkConversionResult::NK_ConversionResult_Target_Exhausted` | enum value |
| `encoding::NkEncodingType::NK_ASCII` | `encoding::NkEncodingType::NK_EncodingType_ASCII` | enum value |
| `encoding::NkEncodingType::NK_LATIN1` | `encoding::NkEncodingType::NK_EncodingType_Latin_1` | enum value |
| `encoding::NkEncodingType::NK_UNKNOWN` | `encoding::NkEncodingType::NK_EncodingType_Unknown` | enum value |
| `encoding::NkEncodingType::NK_UTF16BE` | `encoding::NkEncodingType::NK_EncodingType_UTF16_BE` | enum value |
| `encoding::NkEncodingType::NK_UTF16LE` | `encoding::NkEncodingType::NK_EncodingType_UTF16_LE` | enum value |
| `encoding::NkEncodingType::NK_UTF32BE` | `encoding::NkEncodingType::NK_EncodingType_UTF32_BE` | enum value |
| `encoding::NkEncodingType::NK_UTF32LE` | `encoding::NkEncodingType::NK_EncodingType_UTF32_LE` | enum value |
| `encoding::NkEncodingType::NK_UTF8` | `encoding::NkEncodingType::NK_EncodingType_UTF8` | enum value |
| `errors::NkVectorError::NK_BAD_ALLOC` | `errors::NkVectorError::NK_VectorError_Bad_Alloc` | enum value |
| `errors::NkVectorError::NK_INVALID_ARGUMENT` | `errors::NkVectorError::NK_VectorError_Invalid_Argument` | enum value |
| `errors::NkVectorError::NK_LENGTH_ERROR` | `errors::NkVectorError::NK_VectorError_Length_Error` | enum value |
| `errors::NkVectorError::NK_OUT_OF_MEMORY` | `errors::NkVectorError::NK_VectorError_Out_Of_Memory` | enum value |
| `errors::NkVectorError::NK_OUT_OF_RANGE` | `errors::NkVectorError::NK_VectorError_Out_Of_Range` | enum value |
| `errors::NkVectorError::NK_OVERFLOW` | `errors::NkVectorError::NK_VectorError_Overflow` | enum value |
| `errors::NkVectorError::NK_SUCCESS` | `errors::NkVectorError::NK_VectorError_Success` | enum value |
| `errors::NkVectorError::NK_UNDERFLOW` | `errors::NkVectorError::NK_VectorError_Underflow` | enum value |
| `NkMap::Color::BLACK` | `NkMap::Color::NK_Color_Black` | enum value |
| `NkMap::Color::RED` | `NkMap::Color::NK_Color_Red` | enum value |
| `NkSet::Color::BLACK` | `NkSet::Color::NK_Color_Black` | enum value |
| `NkSet::Color::RED` | `NkSet::Color::NK_Color_Red` | enum value |
| `detail::NkFusionStable` | `detail::NkStableMerge` | function |
| `detail::NkSwapValeurs` | `detail::NkSwapValues` | function |
| `detail::NkTriFusionRec` | `detail::NkMergeSortRec` | function |
| `detail::NkTriInsertion` | `detail::NkInsertionSort` | function |
