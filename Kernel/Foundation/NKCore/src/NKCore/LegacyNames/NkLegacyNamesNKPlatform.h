/**
 * @file NkLegacyNamesNKPlatform.h
 * @brief Les anciens noms publics du module NKPlatform, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKPLATFORM_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKPLATFORM_H__

#define NK_BIG NK_Endianness_Big
#define NK_BROADCOM NK_GPUVendor_Broadcom
#define NK_DISCRETE NK_GPUType_Discrete
#define NK_GFX_API_AUTO NK_GraphicsApi_Auto
#define NK_GFX_API_DX11 NK_GraphicsApi_DX11
#define NK_GFX_API_DX12 NK_GraphicsApi_DX12
#define NK_GFX_API_GNM NK_GraphicsApi_Gnm
#define NK_GFX_API_MAX NK_GraphicsApi_Max
#define NK_GFX_API_METAL NK_GraphicsApi_Metal
#define NK_GFX_API_NONE NK_GraphicsApi_None
#define NK_GFX_API_NVN NK_GraphicsApi_Nvn
#define NK_GFX_API_OPENGL NK_GraphicsApi_OpenGL
#define NK_GFX_API_OPENGLES NK_GraphicsApi_OpenGLES
#define NK_GFX_API_SOFTWARE NK_GraphicsApi_Software
#define NK_GFX_API_VULKAN NK_GraphicsApi_Vulkan
#define NK_GFX_API_WEBGL NK_GraphicsApi_WebGL
#define NK_GFX_API_WEBGL2 NK_GraphicsApi_WebGL2
#define NK_GFX_API_WEBGPU NK_GraphicsApi_WebGPU
#define NK_IMGTEC NK_GPUVendor_Imgtec
#define NK_INTEGRATED NK_GPUType_Integrated
#define NK_LITTLE NK_Endianness_Little
#define nkentseu_temoin_noms_additifs nkentseu_additive_names_witness

#if defined(__clang__)
#pragma clang deprecated(NK_BIG, "ancien nom, remplacé par NK_Endianness_Big")
#pragma clang deprecated(NK_BROADCOM, "ancien nom, remplacé par NK_GPUVendor_Broadcom")
#pragma clang deprecated(NK_DISCRETE, "ancien nom, remplacé par NK_GPUType_Discrete")
#pragma clang deprecated(NK_GFX_API_AUTO, "ancien nom, remplacé par NK_GraphicsApi_Auto")
#pragma clang deprecated(NK_GFX_API_DX11, "ancien nom, remplacé par NK_GraphicsApi_DX11")
#pragma clang deprecated(NK_GFX_API_DX12, "ancien nom, remplacé par NK_GraphicsApi_DX12")
#pragma clang deprecated(NK_GFX_API_GNM, "ancien nom, remplacé par NK_GraphicsApi_Gnm")
#pragma clang deprecated(NK_GFX_API_MAX, "ancien nom, remplacé par NK_GraphicsApi_Max")
#pragma clang deprecated(NK_GFX_API_METAL, "ancien nom, remplacé par NK_GraphicsApi_Metal")
#pragma clang deprecated(NK_GFX_API_NONE, "ancien nom, remplacé par NK_GraphicsApi_None")
#pragma clang deprecated(NK_GFX_API_NVN, "ancien nom, remplacé par NK_GraphicsApi_Nvn")
#pragma clang deprecated(NK_GFX_API_OPENGL, "ancien nom, remplacé par NK_GraphicsApi_OpenGL")
#pragma clang deprecated(NK_GFX_API_OPENGLES, "ancien nom, remplacé par NK_GraphicsApi_OpenGLES")
#pragma clang deprecated(NK_GFX_API_SOFTWARE, "ancien nom, remplacé par NK_GraphicsApi_Software")
#pragma clang deprecated(NK_GFX_API_VULKAN, "ancien nom, remplacé par NK_GraphicsApi_Vulkan")
#pragma clang deprecated(NK_GFX_API_WEBGL, "ancien nom, remplacé par NK_GraphicsApi_WebGL")
#pragma clang deprecated(NK_GFX_API_WEBGL2, "ancien nom, remplacé par NK_GraphicsApi_WebGL2")
#pragma clang deprecated(NK_GFX_API_WEBGPU, "ancien nom, remplacé par NK_GraphicsApi_WebGPU")
#pragma clang deprecated(NK_IMGTEC, "ancien nom, remplacé par NK_GPUVendor_Imgtec")
#pragma clang deprecated(NK_INTEGRATED, "ancien nom, remplacé par NK_GPUType_Integrated")
#pragma clang deprecated(NK_LITTLE, "ancien nom, remplacé par NK_Endianness_Little")
#pragma clang deprecated(nkentseu_temoin_noms_additifs, "ancien nom, remplacé par nkentseu_additive_names_witness")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKPLATFORM_H__
