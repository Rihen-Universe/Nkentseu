/**
 * @file NkLegacyNamesNKRHI.h
 * @brief Les anciens noms publics du module NKRHI, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKRHI_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKRHI_H__

#define NK_A2B10G10R10_UNORM NK_GPUFormat_A2B10G10R10_Unorm
#define NK_ACCELERATION_STRUCTURE NK_DescriptorType_Acceleration_Structure
#define NK_ALL_COMMANDS NK_PipelineStage_All_Commands
#define NK_ALWAYS NK_CompareOp_Always
#define NK_ASTC_4X4_SRGB NK_GPUFormat_ASTC_4_X4_SRGB
#define NK_ASTC_4X4_UNORM NK_GPUFormat_ASTC_4_X4_Unorm
#define NK_BANC_LIAISONS_VK NK_BENCH_BINDINGS_VK
#define NK_BC1_RGB_SRGB NK_GPUFormat_BC1_RGB_SRGB
#define NK_BC1_RGB_UNORM NK_GPUFormat_BC1_RGB_Unorm
#define NK_BC3_SRGB NK_GPUFormat_BC3_SRGB
#define NK_BC3_UNORM NK_GPUFormat_BC3_Unorm
#define NK_BC5_SNORM NK_GPUFormat_BC5_Snorm
#define NK_BC5_UNORM NK_GPUFormat_BC5_Unorm
#define NK_BC7_SRGB NK_GPUFormat_BC7_SRGB
#define NK_BC7_UNORM NK_GPUFormat_BC7_Unorm
#define NK_BGRA8_SRGB NK_GPUFormat_BGRA8_SRGB
#define NK_BGRA8_UNORM NK_GPUFormat_BGRA8_Unorm
#define NK_BOTTOM_OF_PIPE NK_PipelineStage_Bottom_Of_Pipe
#define NK_CCW NK_FrontFace_CCW
#define NK_CLAMP_TO_BORDER NK_AddressMode_Clamp_To_Border
#define NK_CLAMP_TO_EDGE NK_AddressMode_Clamp_To_Edge
#define NK_COLOR_ATTACHMENT NK_PipelineStage_Color_Attachment
#define NK_COMBINED_IMAGE_SAMPLER NK_DescriptorType_Combined_Image_Sampler
#define NK_COMMON NK_ResourceState_Common
#define NK_COMPUTE_SHADER NK_PipelineStage_Compute_Shader
#define NK_CONSTANT_COLOR NK_BlendFactor_Constant_Color
#define NK_CUBE NK_TextureType_Cube
#define NK_CUBE_ARRAY NK_TextureType_Cube_Array
#define NK_CW NK_FrontFace_CW
#define NK_D16_UNORM NK_GPUFormat_D16_Unorm
#define NK_D24_UNORM_S8_UINT NK_GPUFormat_D24_Unorm_S8_Uint
#define NK_D32_FLOAT NK_GPUFormat_D32_Float
#define NK_D32_FLOAT_S8_UINT NK_GPUFormat_D32_Float_S8_Uint
#define NK_DECR_CLAMP NK_StencilOp_Decr_Clamp
#define NK_DECR_WRAP NK_StencilOp_Decr_Wrap
#define NK_DEPTH_READ NK_ResourceState_Depth_Read
#define NK_DEPTH_STENCIL NK_BindFlags_Depth_Stencil
#define NK_DEPTH_WRITE NK_ResourceState_Depth_Write
#define NK_DEVICE_LOST NK_RHIResult_Device_Lost
#define NK_DST_ALPHA NK_BlendFactor_Dst_Alpha
#define NK_DST_COLOR NK_BlendFactor_Dst_Color
#define NK_EARLY_FRAGMENT NK_PipelineStage_Early_Fragment
#define NK_EQUAL NK_CompareOp_Equal
#define NK_ETC2_RGBA_UNORM NK_GPUFormat_ETC2_RGBA_Unorm
#define NK_ETC2_RGB_UNORM NK_GPUFormat_ETC2_RGB_Unorm
#define NK_ErreurPeripherique_Aucune NK_DeviceError_None
#define NK_ErreurPeripherique_Memoire_Epuisee NK_DeviceError_Out_Of_Memory
#define NK_ErreurPeripherique_Peripherique_Perdu NK_DeviceError_Device_Lost
#define NK_ErreurPeripherique_Soumission_Refusee NK_DeviceError_Submit_Refused
#define NK_FRAGMENT_SHADER NK_PipelineStage_Fragment_Shader
#define NK_FRONT NK_CullMode_Front
#define NK_GREATER NK_CompareOp_Greater
#define NK_GREATER_EQUAL NK_CompareOp_Greater_Equal
#define NK_IMMUTABLE NK_ResourceUsage_Immutable
#define NK_INCR_CLAMP NK_StencilOp_Incr_Clamp
#define NK_INCR_WRAP NK_StencilOp_Incr_Wrap
#define NK_INDEX NK_BufferType_Index
#define NK_INDIRECT NK_BufferType_Indirect
#define NK_INDIRECT_ARG NK_ResourceState_Indirect_Arg
#define NK_INDIRECT_ARGS NK_BindFlags_Indirect_Args
#define NK_INVALID_PARAM NK_RHIResult_Invalid_Param
#define NK_INVERT NK_StencilOp_Invert
#define NK_KEEP NK_StencilOp_Keep
#define NK_LATE_FRAGMENT NK_PipelineStage_Late_Fragment
#define NK_LESS NK_CompareOp_Less
#define NK_LESS_EQUAL NK_CompareOp_Less_Equal
#define NK_LINE_LIST NK_PrimitiveTopology_Line_List
#define NK_LOAD NK_LoadOp_Load
#define NK_MEMOIRE_EPUISEE NK_DeviceError_Out_Of_Memory
#define NK_MIRRORED_REPEAT NK_AddressMode_Mirrored_Repeat
#define NK_MIRROR_CLAMP_TO_EDGE NK_AddressMode_Mirror_Clamp_To_Edge
#define NK_NEVER NK_CompareOp_Never
#define NK_NOT_EQUAL NK_CompareOp_Not_Equal
#define NK_NOT_SUPPORTED NK_RHIResult_Not_Supported
#define NK_ONE NK_BlendFactor_One
#define NK_ONE_MINUS_CONSTANT_COLOR NK_BlendFactor_One_Minus_Constant_Color
#define NK_ONE_MINUS_DST_ALPHA NK_BlendFactor_One_Minus_Dst_Alpha
#define NK_ONE_MINUS_DST_COLOR NK_BlendFactor_One_Minus_Dst_Color
#define NK_ONE_MINUS_SRC_ALPHA NK_BlendFactor_One_Minus_Src_Alpha
#define NK_ONE_MINUS_SRC_COLOR NK_BlendFactor_One_Minus_Src_Color
#define NK_OPAQUE_BLACK NK_BorderColor_Opaque_Black
#define NK_OPAQUE_WHITE NK_BorderColor_Opaque_White
#define NK_PATCH_LIST NK_PrimitiveTopology_Patch_List
#define NK_PERIPHERIQUE_PERDU NK_DeviceError_Device_Lost
#define NK_POINT_LIST NK_PrimitiveTopology_Point_List
#define NK_R11G11B10_FLOAT NK_GPUFormat_R11G11B10_Float
#define NK_R16_FLOAT NK_GPUFormat_R16_Float
#define NK_R16_SINT NK_GPUFormat_R16_Sint
#define NK_R16_UINT NK_GPUFormat_R16_Uint
#define NK_R32_FLOAT NK_GPUFormat_R32_Float
#define NK_R32_SINT NK_GPUFormat_R32_Sint
#define NK_R32_UINT NK_GPUFormat_R32_Uint
#define NK_R8G8B8A8_UNORM_PACKED NK_GPUFormat_R8G8B8A8_Unorm_Packed
#define NK_R8_SINT NK_GPUFormat_R8_Sint
#define NK_R8_SNORM NK_GPUFormat_R8_Snorm
#define NK_R8_UINT NK_GPUFormat_R8_Uint
#define NK_R8_UNORM NK_GPUFormat_R8_Unorm
#define NK_READBACK NK_ResourceUsage_Readback
#define NK_REPLACE NK_StencilOp_Replace
#define NK_RESOLVE NK_StoreOp_Resolve
#define NK_REV_SUB NK_BlendOp_Rev_Sub
#define NK_RG16_FLOAT NK_GPUFormat_RG16_Float
#define NK_RG16_UINT NK_GPUFormat_RG16_Uint
#define NK_RG32_FLOAT NK_GPUFormat_RG32_Float
#define NK_RG32_SINT NK_GPUFormat_RG32_Sint
#define NK_RG32_UINT NK_GPUFormat_RG32_Uint
#define NK_RG8_SNORM NK_GPUFormat_RG8_Snorm
#define NK_RG8_UNORM NK_GPUFormat_RG8_Unorm
#define NK_RGB32_FLOAT NK_GPUFormat_RGB32_Float
#define NK_RGB32_UINT NK_GPUFormat_RGB32_Uint
#define NK_RGB8_UNORM NK_GPUFormat_RGB8_Unorm
#define NK_RGBA16_FLOAT NK_GPUFormat_RGBA16_Float
#define NK_RGBA16_UINT NK_GPUFormat_RGBA16_Uint
#define NK_RGBA32_FLOAT NK_GPUFormat_RGBA32_Float
#define NK_RGBA32_SINT NK_GPUFormat_RGBA32_Sint
#define NK_RGBA32_UINT NK_GPUFormat_RGBA32_Uint
#define NK_RGBA8_SINT NK_GPUFormat_RGBA8_Sint
#define NK_RGBA8_SNORM NK_GPUFormat_RGBA8_Snorm
#define NK_RGBA8_SRGB NK_GPUFormat_RGBA8_SRGB
#define NK_RGBA8_UINT NK_GPUFormat_RGBA8_Uint
#define NK_RGBA8_UNORM NK_GPUFormat_RGBA8_Unorm
#define NK_S1 NK_SampleCount_S1
#define NK_S16 NK_SampleCount_S16
#define NK_S2 NK_SampleCount_S2
#define NK_S32 NK_SampleCount_S32
#define NK_S4 NK_SampleCount_S4
#define NK_S64 NK_SampleCount_S64
#define NK_S8 NK_SampleCount_S8
#define NK_SHADER_READ NK_ResourceState_Shader_Read
#define NK_SHADER_RESOURCE NK_BindFlags_Shader_Resource
#define NK_SHADER_WRITE NK_ResourceState_Shader_Write
#define NK_SOUMISSION_REFUSEE NK_DeviceError_Submit_Refused
#define NK_SRC_ALPHA NK_BlendFactor_Src_Alpha
#define NK_SRC_ALPHA_SATURATE NK_BlendFactor_Src_Alpha_Saturate
#define NK_SRC_COLOR NK_BlendFactor_Src_Color
#define NK_STAGING NK_BufferType_Staging
#define NK_STORAGE NK_BufferType_Storage
#define NK_STORAGE_BUFFER_DYNAMIC NK_DescriptorType_Storage_Buffer_Dynamic
#define NK_STORAGE_TEXTURE NK_DescriptorType_Storage_Texture
#define NK_STORE NK_StoreOp_Store
#define NK_SWAPCHAIN_BGRA8_SRGB NK_SwapchainFormat_BGRA8_SRGB
#define NK_SWAPCHAIN_BGRA8_UNORM NK_SwapchainFormat_BGRA8_Unorm
#define NK_SWAPCHAIN_RGB10A2_UNORM NK_SwapchainFormat_RGB10_A2_Unorm
#define NK_SWAPCHAIN_RGBA16F NK_SwapchainFormat_RGBA16_F
#define NK_SWAPCHAIN_RGBA8_SRGB NK_SwapchainFormat_RGBA8_SRGB
#define NK_SWAPCHAIN_RGBA8_UNORM NK_SwapchainFormat_RGBA8_Unorm
#define NK_TEX1D NK_TextureType_Tex_1D
#define NK_TEX2D NK_TextureType_Tex_2D
#define NK_TEX2D_ARRAY NK_TextureType_Tex_2D_Array
#define NK_TEX3D NK_TextureType_Tex_3D
#define NK_TIMEOUT NK_RHIResult_Timeout
#define NK_TOP_OF_PIPE NK_PipelineStage_Top_Of_Pipe
#define NK_TRANSPARENT_BLACK NK_BorderColor_Transparent_Black
#define NK_TRIANGLE_LIST NK_PrimitiveTopology_Triangle_List
#define NK_UNIFORM_BUFFER_DYNAMIC NK_DescriptorType_Uniform_Buffer_Dynamic
#define NK_UPLOAD NK_ResourceUsage_Upload
#define NK_VERTEX_INPUT NK_PipelineStage_Vertex_Input
#define NK_VERTEX_SHADER NK_PipelineStage_Vertex_Shader
#define NkApiDepuisEnvironnement NkApiFromEnvironment
#define NkBancLiaisonsObjets NkBindingBenchObjects
#define NkBlobEstDxil NkBlobIsDxil
#define NkCarteDepuisEnvironnement NkAdapterFromEnvironment
#define NkDxcCharger NkDxcLoad
#define NkDxcDisponible NkDxcAvailable
#define NkErreurPeripherique NkDeviceError
#define NkFusionnerCookiesBudget NkMergeBudgetCookies
#define NkGLAppleCreerContexte NkGLAppleCreateContext
#define NkGLAppleDetruire NkGLAppleDestroy
#define NkGLAppleMettreAJour NkGLAppleUpdate
#define NkGLCompat41Installer NkGLCompat41Install
#define NkGLCompat41Refus NkGLCompat41Refused
#define NkGlslBureauVersEs NkGlslDesktopToEs
#define NkGlslEsDepasseLeContexte NkGlslEsExceedsContext
#define NkGlslEsRameneAuContexte NkGlslEsClampToContext
#define NkGlslEstDeBureau NkGlslIsDesktop
#define NkGlslVersionEsPourContexte NkGlslEsVersionForContext
#define NkRhiBancAccel NkRhiAccelBench
#define NkRhiBancEffacement NkRhiClearBench
#define NkRhiBancErreurs NkRhiErrorBench
#define NkRhiBancLiaisons NkRhiBindingBench
#define NkRhiEffacementMutation NkRhiClearMutation
#define NkRhiGlPerteSimulee NkRhiGlSimulatedLoss
#define NkRhiLiaisonsMutation NkRhiBindingMutation
#define NkRhiObjetsVivants NkRhiLiveObjects
#define NkRhiRetoursLus NkRhiReadbackLogging
#define NkRhiSoumissionMutation NkRhiSubmitMutation
#define NkVkEnvoiDiffere NkVkDeferredSubmit
#define NkVkTransitLibre NkVkFreeTransit

#if defined(__clang__)
#pragma clang deprecated(NK_A2B10G10R10_UNORM, "ancien nom, remplacé par NK_GPUFormat_A2B10G10R10_Unorm")
#pragma clang deprecated(NK_ACCELERATION_STRUCTURE, "ancien nom, remplacé par NK_DescriptorType_Acceleration_Structure")
#pragma clang deprecated(NK_ALL_COMMANDS, "ancien nom, remplacé par NK_PipelineStage_All_Commands")
#pragma clang deprecated(NK_ALWAYS, "ancien nom, remplacé par NK_CompareOp_Always")
#pragma clang deprecated(NK_ASTC_4X4_SRGB, "ancien nom, remplacé par NK_GPUFormat_ASTC_4_X4_SRGB")
#pragma clang deprecated(NK_ASTC_4X4_UNORM, "ancien nom, remplacé par NK_GPUFormat_ASTC_4_X4_Unorm")
#pragma clang deprecated(NK_BANC_LIAISONS_VK, "ancien nom, remplacé par NK_BENCH_BINDINGS_VK")
#pragma clang deprecated(NK_BC1_RGB_SRGB, "ancien nom, remplacé par NK_GPUFormat_BC1_RGB_SRGB")
#pragma clang deprecated(NK_BC1_RGB_UNORM, "ancien nom, remplacé par NK_GPUFormat_BC1_RGB_Unorm")
#pragma clang deprecated(NK_BC3_SRGB, "ancien nom, remplacé par NK_GPUFormat_BC3_SRGB")
#pragma clang deprecated(NK_BC3_UNORM, "ancien nom, remplacé par NK_GPUFormat_BC3_Unorm")
#pragma clang deprecated(NK_BC5_SNORM, "ancien nom, remplacé par NK_GPUFormat_BC5_Snorm")
#pragma clang deprecated(NK_BC5_UNORM, "ancien nom, remplacé par NK_GPUFormat_BC5_Unorm")
#pragma clang deprecated(NK_BC7_SRGB, "ancien nom, remplacé par NK_GPUFormat_BC7_SRGB")
#pragma clang deprecated(NK_BC7_UNORM, "ancien nom, remplacé par NK_GPUFormat_BC7_Unorm")
#pragma clang deprecated(NK_BGRA8_SRGB, "ancien nom, remplacé par NK_GPUFormat_BGRA8_SRGB")
#pragma clang deprecated(NK_BGRA8_UNORM, "ancien nom, remplacé par NK_GPUFormat_BGRA8_Unorm")
#pragma clang deprecated(NK_BOTTOM_OF_PIPE, "ancien nom, remplacé par NK_PipelineStage_Bottom_Of_Pipe")
#pragma clang deprecated(NK_CCW, "ancien nom, remplacé par NK_FrontFace_CCW")
#pragma clang deprecated(NK_CLAMP_TO_BORDER, "ancien nom, remplacé par NK_AddressMode_Clamp_To_Border")
#pragma clang deprecated(NK_CLAMP_TO_EDGE, "ancien nom, remplacé par NK_AddressMode_Clamp_To_Edge")
#pragma clang deprecated(NK_COLOR_ATTACHMENT, "ancien nom, remplacé par NK_PipelineStage_Color_Attachment")
#pragma clang deprecated(NK_COMBINED_IMAGE_SAMPLER, "ancien nom, remplacé par NK_DescriptorType_Combined_Image_Sampler")
#pragma clang deprecated(NK_COMMON, "ancien nom, remplacé par NK_ResourceState_Common")
#pragma clang deprecated(NK_COMPUTE_SHADER, "ancien nom, remplacé par NK_PipelineStage_Compute_Shader")
#pragma clang deprecated(NK_CONSTANT_COLOR, "ancien nom, remplacé par NK_BlendFactor_Constant_Color")
#pragma clang deprecated(NK_CUBE, "ancien nom, remplacé par NK_TextureType_Cube")
#pragma clang deprecated(NK_CUBE_ARRAY, "ancien nom, remplacé par NK_TextureType_Cube_Array")
#pragma clang deprecated(NK_CW, "ancien nom, remplacé par NK_FrontFace_CW")
#pragma clang deprecated(NK_D16_UNORM, "ancien nom, remplacé par NK_GPUFormat_D16_Unorm")
#pragma clang deprecated(NK_D24_UNORM_S8_UINT, "ancien nom, remplacé par NK_GPUFormat_D24_Unorm_S8_Uint")
#pragma clang deprecated(NK_D32_FLOAT, "ancien nom, remplacé par NK_GPUFormat_D32_Float")
#pragma clang deprecated(NK_D32_FLOAT_S8_UINT, "ancien nom, remplacé par NK_GPUFormat_D32_Float_S8_Uint")
#pragma clang deprecated(NK_DECR_CLAMP, "ancien nom, remplacé par NK_StencilOp_Decr_Clamp")
#pragma clang deprecated(NK_DECR_WRAP, "ancien nom, remplacé par NK_StencilOp_Decr_Wrap")
#pragma clang deprecated(NK_DEPTH_READ, "ancien nom, remplacé par NK_ResourceState_Depth_Read")
#pragma clang deprecated(NK_DEPTH_STENCIL, "ancien nom, remplacé par NK_BindFlags_Depth_Stencil")
#pragma clang deprecated(NK_DEPTH_WRITE, "ancien nom, remplacé par NK_ResourceState_Depth_Write")
#pragma clang deprecated(NK_DEVICE_LOST, "ancien nom, remplacé par NK_RHIResult_Device_Lost")
#pragma clang deprecated(NK_DST_ALPHA, "ancien nom, remplacé par NK_BlendFactor_Dst_Alpha")
#pragma clang deprecated(NK_DST_COLOR, "ancien nom, remplacé par NK_BlendFactor_Dst_Color")
#pragma clang deprecated(NK_EARLY_FRAGMENT, "ancien nom, remplacé par NK_PipelineStage_Early_Fragment")
#pragma clang deprecated(NK_EQUAL, "ancien nom, remplacé par NK_CompareOp_Equal")
#pragma clang deprecated(NK_ETC2_RGBA_UNORM, "ancien nom, remplacé par NK_GPUFormat_ETC2_RGBA_Unorm")
#pragma clang deprecated(NK_ETC2_RGB_UNORM, "ancien nom, remplacé par NK_GPUFormat_ETC2_RGB_Unorm")
#pragma clang deprecated(NK_ErreurPeripherique_Aucune, "ancien nom, remplacé par NK_DeviceError_None")
#pragma clang deprecated(NK_ErreurPeripherique_Memoire_Epuisee, "ancien nom, remplacé par NK_DeviceError_Out_Of_Memory")
#pragma clang deprecated(NK_ErreurPeripherique_Peripherique_Perdu, "ancien nom, remplacé par NK_DeviceError_Device_Lost")
#pragma clang deprecated(NK_ErreurPeripherique_Soumission_Refusee, "ancien nom, remplacé par NK_DeviceError_Submit_Refused")
#pragma clang deprecated(NK_FRAGMENT_SHADER, "ancien nom, remplacé par NK_PipelineStage_Fragment_Shader")
#pragma clang deprecated(NK_FRONT, "ancien nom, remplacé par NK_CullMode_Front")
#pragma clang deprecated(NK_GREATER, "ancien nom, remplacé par NK_CompareOp_Greater")
#pragma clang deprecated(NK_GREATER_EQUAL, "ancien nom, remplacé par NK_CompareOp_Greater_Equal")
#pragma clang deprecated(NK_IMMUTABLE, "ancien nom, remplacé par NK_ResourceUsage_Immutable")
#pragma clang deprecated(NK_INCR_CLAMP, "ancien nom, remplacé par NK_StencilOp_Incr_Clamp")
#pragma clang deprecated(NK_INCR_WRAP, "ancien nom, remplacé par NK_StencilOp_Incr_Wrap")
#pragma clang deprecated(NK_INDEX, "ancien nom, remplacé par NK_BufferType_Index")
#pragma clang deprecated(NK_INDIRECT, "ancien nom, remplacé par NK_BufferType_Indirect")
#pragma clang deprecated(NK_INDIRECT_ARG, "ancien nom, remplacé par NK_ResourceState_Indirect_Arg")
#pragma clang deprecated(NK_INDIRECT_ARGS, "ancien nom, remplacé par NK_BindFlags_Indirect_Args")
#pragma clang deprecated(NK_INVALID_PARAM, "ancien nom, remplacé par NK_RHIResult_Invalid_Param")
#pragma clang deprecated(NK_INVERT, "ancien nom, remplacé par NK_StencilOp_Invert")
#pragma clang deprecated(NK_KEEP, "ancien nom, remplacé par NK_StencilOp_Keep")
#pragma clang deprecated(NK_LATE_FRAGMENT, "ancien nom, remplacé par NK_PipelineStage_Late_Fragment")
#pragma clang deprecated(NK_LESS, "ancien nom, remplacé par NK_CompareOp_Less")
#pragma clang deprecated(NK_LESS_EQUAL, "ancien nom, remplacé par NK_CompareOp_Less_Equal")
#pragma clang deprecated(NK_LINE_LIST, "ancien nom, remplacé par NK_PrimitiveTopology_Line_List")
#pragma clang deprecated(NK_LOAD, "ancien nom, remplacé par NK_LoadOp_Load")
#pragma clang deprecated(NK_MEMOIRE_EPUISEE, "ancien nom, remplacé par NK_DeviceError_Out_Of_Memory")
#pragma clang deprecated(NK_MIRRORED_REPEAT, "ancien nom, remplacé par NK_AddressMode_Mirrored_Repeat")
#pragma clang deprecated(NK_MIRROR_CLAMP_TO_EDGE, "ancien nom, remplacé par NK_AddressMode_Mirror_Clamp_To_Edge")
#pragma clang deprecated(NK_NEVER, "ancien nom, remplacé par NK_CompareOp_Never")
#pragma clang deprecated(NK_NOT_EQUAL, "ancien nom, remplacé par NK_CompareOp_Not_Equal")
#pragma clang deprecated(NK_NOT_SUPPORTED, "ancien nom, remplacé par NK_RHIResult_Not_Supported")
#pragma clang deprecated(NK_ONE, "ancien nom, remplacé par NK_BlendFactor_One")
#pragma clang deprecated(NK_ONE_MINUS_CONSTANT_COLOR, "ancien nom, remplacé par NK_BlendFactor_One_Minus_Constant_Color")
#pragma clang deprecated(NK_ONE_MINUS_DST_ALPHA, "ancien nom, remplacé par NK_BlendFactor_One_Minus_Dst_Alpha")
#pragma clang deprecated(NK_ONE_MINUS_DST_COLOR, "ancien nom, remplacé par NK_BlendFactor_One_Minus_Dst_Color")
#pragma clang deprecated(NK_ONE_MINUS_SRC_ALPHA, "ancien nom, remplacé par NK_BlendFactor_One_Minus_Src_Alpha")
#pragma clang deprecated(NK_ONE_MINUS_SRC_COLOR, "ancien nom, remplacé par NK_BlendFactor_One_Minus_Src_Color")
#pragma clang deprecated(NK_OPAQUE_BLACK, "ancien nom, remplacé par NK_BorderColor_Opaque_Black")
#pragma clang deprecated(NK_OPAQUE_WHITE, "ancien nom, remplacé par NK_BorderColor_Opaque_White")
#pragma clang deprecated(NK_PATCH_LIST, "ancien nom, remplacé par NK_PrimitiveTopology_Patch_List")
#pragma clang deprecated(NK_PERIPHERIQUE_PERDU, "ancien nom, remplacé par NK_DeviceError_Device_Lost")
#pragma clang deprecated(NK_POINT_LIST, "ancien nom, remplacé par NK_PrimitiveTopology_Point_List")
#pragma clang deprecated(NK_R11G11B10_FLOAT, "ancien nom, remplacé par NK_GPUFormat_R11G11B10_Float")
#pragma clang deprecated(NK_R16_FLOAT, "ancien nom, remplacé par NK_GPUFormat_R16_Float")
#pragma clang deprecated(NK_R16_SINT, "ancien nom, remplacé par NK_GPUFormat_R16_Sint")
#pragma clang deprecated(NK_R16_UINT, "ancien nom, remplacé par NK_GPUFormat_R16_Uint")
#pragma clang deprecated(NK_R32_FLOAT, "ancien nom, remplacé par NK_GPUFormat_R32_Float")
#pragma clang deprecated(NK_R32_SINT, "ancien nom, remplacé par NK_GPUFormat_R32_Sint")
#pragma clang deprecated(NK_R32_UINT, "ancien nom, remplacé par NK_GPUFormat_R32_Uint")
#pragma clang deprecated(NK_R8G8B8A8_UNORM_PACKED, "ancien nom, remplacé par NK_GPUFormat_R8G8B8A8_Unorm_Packed")
#pragma clang deprecated(NK_R8_SINT, "ancien nom, remplacé par NK_GPUFormat_R8_Sint")
#pragma clang deprecated(NK_R8_SNORM, "ancien nom, remplacé par NK_GPUFormat_R8_Snorm")
#pragma clang deprecated(NK_R8_UINT, "ancien nom, remplacé par NK_GPUFormat_R8_Uint")
#pragma clang deprecated(NK_R8_UNORM, "ancien nom, remplacé par NK_GPUFormat_R8_Unorm")
#pragma clang deprecated(NK_READBACK, "ancien nom, remplacé par NK_ResourceUsage_Readback")
#pragma clang deprecated(NK_REPLACE, "ancien nom, remplacé par NK_StencilOp_Replace")
#pragma clang deprecated(NK_RESOLVE, "ancien nom, remplacé par NK_StoreOp_Resolve")
#pragma clang deprecated(NK_REV_SUB, "ancien nom, remplacé par NK_BlendOp_Rev_Sub")
#pragma clang deprecated(NK_RG16_FLOAT, "ancien nom, remplacé par NK_GPUFormat_RG16_Float")
#pragma clang deprecated(NK_RG16_UINT, "ancien nom, remplacé par NK_GPUFormat_RG16_Uint")
#pragma clang deprecated(NK_RG32_FLOAT, "ancien nom, remplacé par NK_GPUFormat_RG32_Float")
#pragma clang deprecated(NK_RG32_SINT, "ancien nom, remplacé par NK_GPUFormat_RG32_Sint")
#pragma clang deprecated(NK_RG32_UINT, "ancien nom, remplacé par NK_GPUFormat_RG32_Uint")
#pragma clang deprecated(NK_RG8_SNORM, "ancien nom, remplacé par NK_GPUFormat_RG8_Snorm")
#pragma clang deprecated(NK_RG8_UNORM, "ancien nom, remplacé par NK_GPUFormat_RG8_Unorm")
#pragma clang deprecated(NK_RGB32_FLOAT, "ancien nom, remplacé par NK_GPUFormat_RGB32_Float")
#pragma clang deprecated(NK_RGB32_UINT, "ancien nom, remplacé par NK_GPUFormat_RGB32_Uint")
#pragma clang deprecated(NK_RGB8_UNORM, "ancien nom, remplacé par NK_GPUFormat_RGB8_Unorm")
#pragma clang deprecated(NK_RGBA16_FLOAT, "ancien nom, remplacé par NK_GPUFormat_RGBA16_Float")
#pragma clang deprecated(NK_RGBA16_UINT, "ancien nom, remplacé par NK_GPUFormat_RGBA16_Uint")
#pragma clang deprecated(NK_RGBA32_FLOAT, "ancien nom, remplacé par NK_GPUFormat_RGBA32_Float")
#pragma clang deprecated(NK_RGBA32_SINT, "ancien nom, remplacé par NK_GPUFormat_RGBA32_Sint")
#pragma clang deprecated(NK_RGBA32_UINT, "ancien nom, remplacé par NK_GPUFormat_RGBA32_Uint")
#pragma clang deprecated(NK_RGBA8_SINT, "ancien nom, remplacé par NK_GPUFormat_RGBA8_Sint")
#pragma clang deprecated(NK_RGBA8_SNORM, "ancien nom, remplacé par NK_GPUFormat_RGBA8_Snorm")
#pragma clang deprecated(NK_RGBA8_SRGB, "ancien nom, remplacé par NK_GPUFormat_RGBA8_SRGB")
#pragma clang deprecated(NK_RGBA8_UINT, "ancien nom, remplacé par NK_GPUFormat_RGBA8_Uint")
#pragma clang deprecated(NK_RGBA8_UNORM, "ancien nom, remplacé par NK_GPUFormat_RGBA8_Unorm")
#pragma clang deprecated(NK_S1, "ancien nom, remplacé par NK_SampleCount_S1")
#pragma clang deprecated(NK_S16, "ancien nom, remplacé par NK_SampleCount_S16")
#pragma clang deprecated(NK_S2, "ancien nom, remplacé par NK_SampleCount_S2")
#pragma clang deprecated(NK_S32, "ancien nom, remplacé par NK_SampleCount_S32")
#pragma clang deprecated(NK_S4, "ancien nom, remplacé par NK_SampleCount_S4")
#pragma clang deprecated(NK_S64, "ancien nom, remplacé par NK_SampleCount_S64")
#pragma clang deprecated(NK_S8, "ancien nom, remplacé par NK_SampleCount_S8")
#pragma clang deprecated(NK_SHADER_READ, "ancien nom, remplacé par NK_ResourceState_Shader_Read")
#pragma clang deprecated(NK_SHADER_RESOURCE, "ancien nom, remplacé par NK_BindFlags_Shader_Resource")
#pragma clang deprecated(NK_SHADER_WRITE, "ancien nom, remplacé par NK_ResourceState_Shader_Write")
#pragma clang deprecated(NK_SOUMISSION_REFUSEE, "ancien nom, remplacé par NK_DeviceError_Submit_Refused")
#pragma clang deprecated(NK_SRC_ALPHA, "ancien nom, remplacé par NK_BlendFactor_Src_Alpha")
#pragma clang deprecated(NK_SRC_ALPHA_SATURATE, "ancien nom, remplacé par NK_BlendFactor_Src_Alpha_Saturate")
#pragma clang deprecated(NK_SRC_COLOR, "ancien nom, remplacé par NK_BlendFactor_Src_Color")
#pragma clang deprecated(NK_STAGING, "ancien nom, remplacé par NK_BufferType_Staging")
#pragma clang deprecated(NK_STORAGE, "ancien nom, remplacé par NK_BufferType_Storage")
#pragma clang deprecated(NK_STORAGE_BUFFER_DYNAMIC, "ancien nom, remplacé par NK_DescriptorType_Storage_Buffer_Dynamic")
#pragma clang deprecated(NK_STORAGE_TEXTURE, "ancien nom, remplacé par NK_DescriptorType_Storage_Texture")
#pragma clang deprecated(NK_STORE, "ancien nom, remplacé par NK_StoreOp_Store")
#pragma clang deprecated(NK_SWAPCHAIN_BGRA8_SRGB, "ancien nom, remplacé par NK_SwapchainFormat_BGRA8_SRGB")
#pragma clang deprecated(NK_SWAPCHAIN_BGRA8_UNORM, "ancien nom, remplacé par NK_SwapchainFormat_BGRA8_Unorm")
#pragma clang deprecated(NK_SWAPCHAIN_RGB10A2_UNORM, "ancien nom, remplacé par NK_SwapchainFormat_RGB10_A2_Unorm")
#pragma clang deprecated(NK_SWAPCHAIN_RGBA16F, "ancien nom, remplacé par NK_SwapchainFormat_RGBA16_F")
#pragma clang deprecated(NK_SWAPCHAIN_RGBA8_SRGB, "ancien nom, remplacé par NK_SwapchainFormat_RGBA8_SRGB")
#pragma clang deprecated(NK_SWAPCHAIN_RGBA8_UNORM, "ancien nom, remplacé par NK_SwapchainFormat_RGBA8_Unorm")
#pragma clang deprecated(NK_TEX1D, "ancien nom, remplacé par NK_TextureType_Tex_1D")
#pragma clang deprecated(NK_TEX2D, "ancien nom, remplacé par NK_TextureType_Tex_2D")
#pragma clang deprecated(NK_TEX2D_ARRAY, "ancien nom, remplacé par NK_TextureType_Tex_2D_Array")
#pragma clang deprecated(NK_TEX3D, "ancien nom, remplacé par NK_TextureType_Tex_3D")
#pragma clang deprecated(NK_TIMEOUT, "ancien nom, remplacé par NK_RHIResult_Timeout")
#pragma clang deprecated(NK_TOP_OF_PIPE, "ancien nom, remplacé par NK_PipelineStage_Top_Of_Pipe")
#pragma clang deprecated(NK_TRANSPARENT_BLACK, "ancien nom, remplacé par NK_BorderColor_Transparent_Black")
#pragma clang deprecated(NK_TRIANGLE_LIST, "ancien nom, remplacé par NK_PrimitiveTopology_Triangle_List")
#pragma clang deprecated(NK_UNIFORM_BUFFER_DYNAMIC, "ancien nom, remplacé par NK_DescriptorType_Uniform_Buffer_Dynamic")
#pragma clang deprecated(NK_UPLOAD, "ancien nom, remplacé par NK_ResourceUsage_Upload")
#pragma clang deprecated(NK_VERTEX_INPUT, "ancien nom, remplacé par NK_PipelineStage_Vertex_Input")
#pragma clang deprecated(NK_VERTEX_SHADER, "ancien nom, remplacé par NK_PipelineStage_Vertex_Shader")
#pragma clang deprecated(NkApiDepuisEnvironnement, "ancien nom, remplacé par NkApiFromEnvironment")
#pragma clang deprecated(NkBancLiaisonsObjets, "ancien nom, remplacé par NkBindingBenchObjects")
#pragma clang deprecated(NkBlobEstDxil, "ancien nom, remplacé par NkBlobIsDxil")
#pragma clang deprecated(NkCarteDepuisEnvironnement, "ancien nom, remplacé par NkAdapterFromEnvironment")
#pragma clang deprecated(NkDxcCharger, "ancien nom, remplacé par NkDxcLoad")
#pragma clang deprecated(NkDxcDisponible, "ancien nom, remplacé par NkDxcAvailable")
#pragma clang deprecated(NkErreurPeripherique, "ancien nom, remplacé par NkDeviceError")
#pragma clang deprecated(NkFusionnerCookiesBudget, "ancien nom, remplacé par NkMergeBudgetCookies")
#pragma clang deprecated(NkGLAppleCreerContexte, "ancien nom, remplacé par NkGLAppleCreateContext")
#pragma clang deprecated(NkGLAppleDetruire, "ancien nom, remplacé par NkGLAppleDestroy")
#pragma clang deprecated(NkGLAppleMettreAJour, "ancien nom, remplacé par NkGLAppleUpdate")
#pragma clang deprecated(NkGLCompat41Installer, "ancien nom, remplacé par NkGLCompat41Install")
#pragma clang deprecated(NkGLCompat41Refus, "ancien nom, remplacé par NkGLCompat41Refused")
#pragma clang deprecated(NkGlslBureauVersEs, "ancien nom, remplacé par NkGlslDesktopToEs")
#pragma clang deprecated(NkGlslEsDepasseLeContexte, "ancien nom, remplacé par NkGlslEsExceedsContext")
#pragma clang deprecated(NkGlslEsRameneAuContexte, "ancien nom, remplacé par NkGlslEsClampToContext")
#pragma clang deprecated(NkGlslEstDeBureau, "ancien nom, remplacé par NkGlslIsDesktop")
#pragma clang deprecated(NkGlslVersionEsPourContexte, "ancien nom, remplacé par NkGlslEsVersionForContext")
#pragma clang deprecated(NkRhiBancAccel, "ancien nom, remplacé par NkRhiAccelBench")
#pragma clang deprecated(NkRhiBancEffacement, "ancien nom, remplacé par NkRhiClearBench")
#pragma clang deprecated(NkRhiBancErreurs, "ancien nom, remplacé par NkRhiErrorBench")
#pragma clang deprecated(NkRhiBancLiaisons, "ancien nom, remplacé par NkRhiBindingBench")
#pragma clang deprecated(NkRhiEffacementMutation, "ancien nom, remplacé par NkRhiClearMutation")
#pragma clang deprecated(NkRhiGlPerteSimulee, "ancien nom, remplacé par NkRhiGlSimulatedLoss")
#pragma clang deprecated(NkRhiLiaisonsMutation, "ancien nom, remplacé par NkRhiBindingMutation")
#pragma clang deprecated(NkRhiObjetsVivants, "ancien nom, remplacé par NkRhiLiveObjects")
#pragma clang deprecated(NkRhiRetoursLus, "ancien nom, remplacé par NkRhiReadbackLogging")
#pragma clang deprecated(NkRhiSoumissionMutation, "ancien nom, remplacé par NkRhiSubmitMutation")
#pragma clang deprecated(NkVkEnvoiDiffere, "ancien nom, remplacé par NkVkDeferredSubmit")
#pragma clang deprecated(NkVkTransitLibre, "ancien nom, remplacé par NkVkFreeTransit")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKRHI_H__
