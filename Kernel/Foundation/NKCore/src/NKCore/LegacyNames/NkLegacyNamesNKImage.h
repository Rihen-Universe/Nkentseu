/**
 * @file NkLegacyNamesNKImage.h
 * @brief Les anciens noms publics du module NKImage, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKIMAGE_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKIMAGE_H__

#define NK_BICUBIC NK_ResizeFilter_Bicubic
#define NK_BILINEAR NK_ResizeFilter_Bilinear
#define NK_BMP NK_ImageFormat_BMP
#define NK_CDATA NK_XMLNodeType_CDATA
#define NK_COLUMNS NK_ImageAxis_Columns
#define NK_COMMENT NK_XMLNodeType_Comment
#define NK_DOCUMENT NK_XMLNodeType_Document
#define NK_ELEMENT NK_XMLNodeType_Element
#define NK_EXR NK_ImageFormat_EXR
#define NK_GIF NK_ImageFormat_GIF
#define NK_GRAY8 NK_ImagePixelFormat_Gray8
#define NK_GRAY_A16 NK_ImagePixelFormat_Gray_A16
#define NK_HDR NK_ImageFormat_HDR
#define NK_ICO NK_ImageFormat_ICO
#define NK_ImagePixelFormat_Gray_8 NK_ImagePixelFormat_Gray8
#define NK_ImagePixelFormat_RGB96F NK_ImagePixelFormat_RGB96_F
#define NK_ImagePixelFormat_RGBA128F NK_ImagePixelFormat_RGBA128_F
#define NK_JPEG NK_ImageFormat_JPEG
#define NK_LANCZOS3 NK_ResizeFilter_Lanczos3
#define NK_PBM NK_ImageFormat_PBM
#define NK_PGM NK_ImageFormat_PGM
#define NK_PNG NK_ImageFormat_PNG
#define NK_PPM NK_ImageFormat_PPM
#define NK_PrimType_ColorMatrix NK_PrimType_Color_Matrix
#define NK_PrimType_DropShadow NK_PrimType_Drop_Shadow
#define NK_QOI NK_ImageFormat_QOI
#define NK_RGB24 NK_ImagePixelFormat_RGB24
#define NK_RGB96F NK_ImagePixelFormat_RGB96_F
#define NK_RGBA128F NK_ImagePixelFormat_RGBA128_F
#define NK_RGBA32 NK_ImagePixelFormat_RGBA32
#define NK_ROWS NK_ImageAxis_Rows
#define NK_ResizeFilter_Lanczos_3 NK_ResizeFilter_Lanczos3
#define NK_SVG NK_ImageFormat_SVG
#define NK_TEXT NK_XMLNodeType_Text
#define NK_TGA NK_ImageFormat_TGA
#define NK_WEBP NK_ImageFormat_WebP
#define NkTexCacheNommage NkTexCacheNaming
#define NkTexOvenReglages NkTexOvenSettings
#define NkWebPLire NkWebPRead
#define nkCalloc NkImageAllocZero
#define nkEq NkImageEqualsNoCase
#define nkExt NkImageFileExtension
#define nkFree NkImageFree
#define nkMalloc NkImageAlloc
#define nkMemcpy NkImageCopyBytes
#define nkMemset NkImageSetBytes
#define nkRealloc NkImageRealloc
#define nkWF NkImageWriteFile
#define nkY NkImageLuma

#if defined(__clang__)
#pragma clang deprecated(NK_BICUBIC, "ancien nom, remplacé par NK_ResizeFilter_Bicubic")
#pragma clang deprecated(NK_BILINEAR, "ancien nom, remplacé par NK_ResizeFilter_Bilinear")
#pragma clang deprecated(NK_BMP, "ancien nom, remplacé par NK_ImageFormat_BMP")
#pragma clang deprecated(NK_CDATA, "ancien nom, remplacé par NK_XMLNodeType_CDATA")
#pragma clang deprecated(NK_COLUMNS, "ancien nom, remplacé par NK_ImageAxis_Columns")
#pragma clang deprecated(NK_COMMENT, "ancien nom, remplacé par NK_XMLNodeType_Comment")
#pragma clang deprecated(NK_DOCUMENT, "ancien nom, remplacé par NK_XMLNodeType_Document")
#pragma clang deprecated(NK_ELEMENT, "ancien nom, remplacé par NK_XMLNodeType_Element")
#pragma clang deprecated(NK_EXR, "ancien nom, remplacé par NK_ImageFormat_EXR")
#pragma clang deprecated(NK_GIF, "ancien nom, remplacé par NK_ImageFormat_GIF")
#pragma clang deprecated(NK_GRAY8, "ancien nom, remplacé par NK_ImagePixelFormat_Gray8")
#pragma clang deprecated(NK_GRAY_A16, "ancien nom, remplacé par NK_ImagePixelFormat_Gray_A16")
#pragma clang deprecated(NK_HDR, "ancien nom, remplacé par NK_ImageFormat_HDR")
#pragma clang deprecated(NK_ICO, "ancien nom, remplacé par NK_ImageFormat_ICO")
#pragma clang deprecated(NK_ImagePixelFormat_Gray_8, "ancien nom, remplacé par NK_ImagePixelFormat_Gray8")
#pragma clang deprecated(NK_ImagePixelFormat_RGB96F, "ancien nom, remplacé par NK_ImagePixelFormat_RGB96_F")
#pragma clang deprecated(NK_ImagePixelFormat_RGBA128F, "ancien nom, remplacé par NK_ImagePixelFormat_RGBA128_F")
#pragma clang deprecated(NK_JPEG, "ancien nom, remplacé par NK_ImageFormat_JPEG")
#pragma clang deprecated(NK_LANCZOS3, "ancien nom, remplacé par NK_ResizeFilter_Lanczos3")
#pragma clang deprecated(NK_PBM, "ancien nom, remplacé par NK_ImageFormat_PBM")
#pragma clang deprecated(NK_PGM, "ancien nom, remplacé par NK_ImageFormat_PGM")
#pragma clang deprecated(NK_PNG, "ancien nom, remplacé par NK_ImageFormat_PNG")
#pragma clang deprecated(NK_PPM, "ancien nom, remplacé par NK_ImageFormat_PPM")
#pragma clang deprecated(NK_PrimType_ColorMatrix, "ancien nom, remplacé par NK_PrimType_Color_Matrix")
#pragma clang deprecated(NK_PrimType_DropShadow, "ancien nom, remplacé par NK_PrimType_Drop_Shadow")
#pragma clang deprecated(NK_QOI, "ancien nom, remplacé par NK_ImageFormat_QOI")
#pragma clang deprecated(NK_RGB24, "ancien nom, remplacé par NK_ImagePixelFormat_RGB24")
#pragma clang deprecated(NK_RGB96F, "ancien nom, remplacé par NK_ImagePixelFormat_RGB96_F")
#pragma clang deprecated(NK_RGBA128F, "ancien nom, remplacé par NK_ImagePixelFormat_RGBA128_F")
#pragma clang deprecated(NK_RGBA32, "ancien nom, remplacé par NK_ImagePixelFormat_RGBA32")
#pragma clang deprecated(NK_ROWS, "ancien nom, remplacé par NK_ImageAxis_Rows")
#pragma clang deprecated(NK_ResizeFilter_Lanczos_3, "ancien nom, remplacé par NK_ResizeFilter_Lanczos3")
#pragma clang deprecated(NK_SVG, "ancien nom, remplacé par NK_ImageFormat_SVG")
#pragma clang deprecated(NK_TEXT, "ancien nom, remplacé par NK_XMLNodeType_Text")
#pragma clang deprecated(NK_TGA, "ancien nom, remplacé par NK_ImageFormat_TGA")
#pragma clang deprecated(NK_WEBP, "ancien nom, remplacé par NK_ImageFormat_WebP")
#pragma clang deprecated(NkTexCacheNommage, "ancien nom, remplacé par NkTexCacheNaming")
#pragma clang deprecated(NkTexOvenReglages, "ancien nom, remplacé par NkTexOvenSettings")
#pragma clang deprecated(NkWebPLire, "ancien nom, remplacé par NkWebPRead")
#pragma clang deprecated(nkCalloc, "ancien nom, remplacé par NkImageAllocZero")
#pragma clang deprecated(nkEq, "ancien nom, remplacé par NkImageEqualsNoCase")
#pragma clang deprecated(nkExt, "ancien nom, remplacé par NkImageFileExtension")
#pragma clang deprecated(nkFree, "ancien nom, remplacé par NkImageFree")
#pragma clang deprecated(nkMalloc, "ancien nom, remplacé par NkImageAlloc")
#pragma clang deprecated(nkMemcpy, "ancien nom, remplacé par NkImageCopyBytes")
#pragma clang deprecated(nkMemset, "ancien nom, remplacé par NkImageSetBytes")
#pragma clang deprecated(nkRealloc, "ancien nom, remplacé par NkImageRealloc")
#pragma clang deprecated(nkWF, "ancien nom, remplacé par NkImageWriteFile")
#pragma clang deprecated(nkY, "ancien nom, remplacé par NkImageLuma")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKIMAGE_H__
