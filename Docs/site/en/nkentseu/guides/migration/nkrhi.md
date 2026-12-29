---
titre: Migrating NKRHI: former and new names
resume: The former names of NKRHI and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkrhi
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `NkVkDescSet::Lien` | `NkVkDescSet::Link` | struct |
| `NkVulkanDevice::NkVkEnvoiDiffere` | `NkVulkanDevice::NkVkDeferredSubmit` | struct |
| `NkVulkanDevice::NkVkTransitLibre` | `NkVulkanDevice::NkVkFreeTransit` | struct |
| `NkIDevice::NkErreurPeripherique` | `NkIDevice::NkDeviceError` | enum |
| `GizmoAxis::None` | `GizmoAxis::NK_GizmoAxis_None` | enum value |
| `GizmoAxis::X` | `GizmoAxis::NK_GizmoAxis_X` | enum value |
| `GizmoAxis::XY` | `GizmoAxis::NK_GizmoAxis_XY` | enum value |
| `GizmoAxis::XYZ` | `GizmoAxis::NK_GizmoAxis_XYZ` | enum value |
| `GizmoAxis::XZ` | `GizmoAxis::NK_GizmoAxis_XZ` | enum value |
| `GizmoAxis::Y` | `GizmoAxis::NK_GizmoAxis_Y` | enum value |
| `GizmoAxis::YZ` | `GizmoAxis::NK_GizmoAxis_YZ` | enum value |
| `GizmoAxis::Z` | `GizmoAxis::NK_GizmoAxis_Z` | enum value |
| `GizmoMode::Rotate` | `GizmoMode::NK_GizmoMode_Rotate` | enum value |
| `GizmoMode::Scale` | `GizmoMode::NK_GizmoMode_Scale` | enum value |
| `GizmoMode::Translate` | `GizmoMode::NK_GizmoMode_Translate` | enum value |
| `GizmoSpace::Gimbal` | `GizmoSpace::NK_GizmoSpace_Gimbal` | enum value |
| `GizmoSpace::Local` | `GizmoSpace::NK_GizmoSpace_Local` | enum value |
| `GizmoSpace::Normal` | `GizmoSpace::NK_GizmoSpace_Normal` | enum value |
| `GizmoSpace::World` | `GizmoSpace::NK_GizmoSpace_World` | enum value |
| `NkAddressMode::NK_CLAMP_TO_BORDER` | `NkAddressMode::NK_AddressMode_Clamp_To_Border` | enum value |
| `NkAddressMode::NK_CLAMP_TO_EDGE` | `NkAddressMode::NK_AddressMode_Clamp_To_Edge` | enum value |
| `NkAddressMode::NK_MIRROR_CLAMP_TO_EDGE` | `NkAddressMode::NK_AddressMode_Mirror_Clamp_To_Edge` | enum value |
| `NkAddressMode::NK_MIRRORED_REPEAT` | `NkAddressMode::NK_AddressMode_Mirrored_Repeat` | enum value |
| `NkAddressMode::NK_REPEAT` | `NkAddressMode::NK_AddressMode_Repeat` | enum value |
| `NkBindFlags::NK_DEPTH_STENCIL` | `NkBindFlags::NK_BindFlags_Depth_Stencil` | enum value |
| `NkBindFlags::NK_INDEX_BUFFER` | `NkBindFlags::NK_BindFlags_Index_Buffer` | enum value |
| `NkBindFlags::NK_INDIRECT_ARGS` | `NkBindFlags::NK_BindFlags_Indirect_Args` | enum value |
| `NkBindFlags::NK_NONE` | `NkBindFlags::NK_BindFlags_None` | enum value |
| `NkBindFlags::NK_RENDER_TARGET` | `NkBindFlags::NK_BindFlags_Render_Target` | enum value |
| `NkBindFlags::NK_SHADER_RESOURCE` | `NkBindFlags::NK_BindFlags_Shader_Resource` | enum value |
| `NkBindFlags::NK_STORAGE_BUFFER` | `NkBindFlags::NK_BindFlags_Storage_Buffer` | enum value |
| `NkBindFlags::NK_TRANSFER_DST` | `NkBindFlags::NK_BindFlags_Transfer_Dst` | enum value |
| `NkBindFlags::NK_TRANSFER_SRC` | `NkBindFlags::NK_BindFlags_Transfer_Src` | enum value |
| `NkBindFlags::NK_UNIFORM_BUFFER` | `NkBindFlags::NK_BindFlags_Uniform_Buffer` | enum value |
| `NkBindFlags::NK_UNORDERED_ACCESS` | `NkBindFlags::NK_BindFlags_Unordered_Access` | enum value |
| `NkBindFlags::NK_VERTEX_BUFFER` | `NkBindFlags::NK_BindFlags_Vertex_Buffer` | enum value |
| `NkBlendFactor::NK_CONSTANT_COLOR` | `NkBlendFactor::NK_BlendFactor_Constant_Color` | enum value |
| `NkBlendFactor::NK_DST_ALPHA` | `NkBlendFactor::NK_BlendFactor_Dst_Alpha` | enum value |
| `NkBlendFactor::NK_DST_COLOR` | `NkBlendFactor::NK_BlendFactor_Dst_Color` | enum value |
| `NkBlendFactor::NK_ONE` | `NkBlendFactor::NK_BlendFactor_One` | enum value |
| `NkBlendFactor::NK_ONE_MINUS_CONSTANT_COLOR` | `NkBlendFactor::NK_BlendFactor_One_Minus_Constant_Color` | enum value |
| `NkBlendFactor::NK_ONE_MINUS_DST_ALPHA` | `NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Alpha` | enum value |
| `NkBlendFactor::NK_ONE_MINUS_DST_COLOR` | `NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Color` | enum value |
| `NkBlendFactor::NK_ONE_MINUS_SRC_ALPHA` | `NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha` | enum value |
| `NkBlendFactor::NK_ONE_MINUS_SRC_COLOR` | `NkBlendFactor::NK_BlendFactor_One_Minus_Src_Color` | enum value |
| `NkBlendFactor::NK_SRC_ALPHA` | `NkBlendFactor::NK_BlendFactor_Src_Alpha` | enum value |
| `NkBlendFactor::NK_SRC_ALPHA_SATURATE` | `NkBlendFactor::NK_BlendFactor_Src_Alpha_Saturate` | enum value |
| `NkBlendFactor::NK_SRC_COLOR` | `NkBlendFactor::NK_BlendFactor_Src_Color` | enum value |
| `NkBlendFactor::NK_ZERO` | `NkBlendFactor::NK_BlendFactor_Zero` | enum value |
| `NkBlendOp::NK_ADD` | `NkBlendOp::NK_BlendOp_Add` | enum value |
| `NkBlendOp::NK_MAX` | `NkBlendOp::NK_BlendOp_Max` | enum value |
| `NkBlendOp::NK_MIN` | `NkBlendOp::NK_BlendOp_Min` | enum value |
| `NkBlendOp::NK_REV_SUB` | `NkBlendOp::NK_BlendOp_Rev_Sub` | enum value |
| `NkBlendOp::NK_SUB` | `NkBlendOp::NK_BlendOp_Sub` | enum value |
| `NkBorderColor::NK_OPAQUE_BLACK` | `NkBorderColor::NK_BorderColor_Opaque_Black` | enum value |
| `NkBorderColor::NK_OPAQUE_WHITE` | `NkBorderColor::NK_BorderColor_Opaque_White` | enum value |
| `NkBorderColor::NK_TRANSPARENT_BLACK` | `NkBorderColor::NK_BorderColor_Transparent_Black` | enum value |
| `NkBufferType::NK_INDEX` | `NkBufferType::NK_BufferType_Index` | enum value |
| `NkBufferType::NK_INDIRECT` | `NkBufferType::NK_BufferType_Indirect` | enum value |
| `NkBufferType::NK_STAGING` | `NkBufferType::NK_BufferType_Staging` | enum value |
| `NkBufferType::NK_STORAGE` | `NkBufferType::NK_BufferType_Storage` | enum value |
| `NkBufferType::NK_UNIFORM` | `NkBufferType::NK_BufferType_Uniform` | enum value |
| `NkBufferType::NK_VERTEX` | `NkBufferType::NK_BufferType_Vertex` | enum value |
| `NkCommandBufferType::NK_COMPUTE` | `NkCommandBufferType::NK_CommandBufferType_Compute` | enum value |
| `NkCommandBufferType::NK_GRAPHICS` | `NkCommandBufferType::NK_CommandBufferType_Graphics` | enum value |
| `NkCommandBufferType::NK_TRANSFER` | `NkCommandBufferType::NK_CommandBufferType_Transfer` | enum value |
| `NkCompareOp::NK_ALWAYS` | `NkCompareOp::NK_CompareOp_Always` | enum value |
| `NkCompareOp::NK_EQUAL` | `NkCompareOp::NK_CompareOp_Equal` | enum value |
| `NkCompareOp::NK_GREATER` | `NkCompareOp::NK_CompareOp_Greater` | enum value |
| `NkCompareOp::NK_GREATER_EQUAL` | `NkCompareOp::NK_CompareOp_Greater_Equal` | enum value |
| `NkCompareOp::NK_LESS` | `NkCompareOp::NK_CompareOp_Less` | enum value |
| `NkCompareOp::NK_LESS_EQUAL` | `NkCompareOp::NK_CompareOp_Less_Equal` | enum value |
| `NkCompareOp::NK_NEVER` | `NkCompareOp::NK_CompareOp_Never` | enum value |
| `NkCompareOp::NK_NOT_EQUAL` | `NkCompareOp::NK_CompareOp_Not_Equal` | enum value |
| `NkCullMode::NK_BACK` | `NkCullMode::NK_CullMode_Back` | enum value |
| `NkCullMode::NK_FRONT` | `NkCullMode::NK_CullMode_Front` | enum value |
| `NkCullMode::NK_NONE` | `NkCullMode::NK_CullMode_None` | enum value |
| `NkDescriptorType::NK_ACCELERATION_STRUCTURE` | `NkDescriptorType::NK_DescriptorType_Acceleration_Structure` | enum value |
| `NkDescriptorType::NK_COMBINED_IMAGE_SAMPLER` | `NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler` | enum value |
| `NkDescriptorType::NK_INPUT_ATTACHMENT` | `NkDescriptorType::NK_DescriptorType_Input_Attachment` | enum value |
| `NkDescriptorType::NK_SAMPLED_TEXTURE` | `NkDescriptorType::NK_DescriptorType_Sampled_Texture` | enum value |
| `NkDescriptorType::NK_SAMPLER` | `NkDescriptorType::NK_DescriptorType_Sampler` | enum value |
| `NkDescriptorType::NK_STORAGE_BUFFER` | `NkDescriptorType::NK_DescriptorType_Storage_Buffer` | enum value |
| `NkDescriptorType::NK_STORAGE_BUFFER_DYNAMIC` | `NkDescriptorType::NK_DescriptorType_Storage_Buffer_Dynamic` | enum value |
| `NkDescriptorType::NK_STORAGE_TEXTURE` | `NkDescriptorType::NK_DescriptorType_Storage_Texture` | enum value |
| `NkDescriptorType::NK_UNIFORM_BUFFER` | `NkDescriptorType::NK_DescriptorType_Uniform_Buffer` | enum value |
| `NkDescriptorType::NK_UNIFORM_BUFFER_DYNAMIC` | `NkDescriptorType::NK_DescriptorType_Uniform_Buffer_Dynamic` | enum value |
| `NkDX11DescSet::Slot::Kind::Buffer` | `NkDX11DescSet::Slot::Kind::NK_Slot_Buffer` | enum value |
| `NkDX11DescSet::Slot::Kind::None` | `NkDX11DescSet::Slot::Kind::NK_Slot_None` | enum value |
| `NkDX11DescSet::Slot::Kind::Sampler` | `NkDX11DescSet::Slot::Kind::NK_Slot_Sampler` | enum value |
| `NkDX11DescSet::Slot::Kind::Texture` | `NkDX11DescSet::Slot::Kind::NK_Slot_Texture` | enum value |
| `NkDX11DescSet::Slot::Kind::TextureAndSampler` | `NkDX11DescSet::Slot::Kind::NK_Slot_Texture_And_Sampler` | enum value |
| `NkFillMode::NK_POINT` | `NkFillMode::NK_FillMode_Point` | enum value |
| `NkFillMode::NK_SOLID` | `NkFillMode::NK_FillMode_Solid` | enum value |
| `NkFillMode::NK_WIREFRAME` | `NkFillMode::NK_FillMode_Wireframe` | enum value |
| `NkFilter::NK_CUBIC` | `NkFilter::NK_Filter_Cubic` | enum value |
| `NkFilter::NK_LINEAR` | `NkFilter::NK_Filter_Linear` | enum value |
| `NkFilter::NK_NEAREST` | `NkFilter::NK_Filter_Nearest` | enum value |
| `NkFrontFace::NK_CCW` | `NkFrontFace::NK_FrontFace_CCW` | enum value |
| `NkFrontFace::NK_CW` | `NkFrontFace::NK_FrontFace_CW` | enum value |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_DEBUG` | `NkGLContextFlags::NK_GLContextFlags_Debug` | enum value |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_FORWARD_COMPAT` | `NkGLContextFlags::NK_GLContextFlags_Forward_Compat` | enum value |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_NO_ERROR` | `NkGLContextFlags::NK_GLContextFlags_No_Error` | enum value |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_NONE` | `NkGLContextFlags::NK_GLContextFlags_None` | enum value |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_ROBUST_ACCESS` | `NkGLContextFlags::NK_GLContextFlags_Robust_Access` | enum value |
| `NkGLProfile::NK_GL_PROFILE_COMPATIBILITY` | `NkGLProfile::NK_GLProfile_Compatibility` | enum value |
| `NkGLProfile::NK_GL_PROFILE_CORE` | `NkGLProfile::NK_GLProfile_Core` | enum value |
| `NkGLProfile::NK_GL_PROFILE_ES` | `NkGLProfile::NK_GLProfile_ES` | enum value |
| `NkGLSwapInterval::NK_GL_SWAP_ADAPTIVE_VSYNC` | `NkGLSwapInterval::NK_GLSwapInterval_Adaptive_VSync` | enum value |
| `NkGLSwapInterval::NK_GL_SWAP_IMMEDIATE` | `NkGLSwapInterval::NK_GLSwapInterval_Immediate` | enum value |
| `NkGLSwapInterval::NK_GL_SWAP_VSYNC` | `NkGLSwapInterval::NK_GLSwapInterval_VSync` | enum value |
| `NkGPUFormat::NK_A2B10G10R10_UNORM` | `NkGPUFormat::NK_GPUFormat_A2B10G10R10_Unorm` | enum value |
| `NkGPUFormat::NK_ASTC_4X4_SRGB` | `NkGPUFormat::NK_GPUFormat_ASTC_4_X4_SRGB` | enum value |
| `NkGPUFormat::NK_ASTC_4X4_UNORM` | `NkGPUFormat::NK_GPUFormat_ASTC_4_X4_Unorm` | enum value |
| `NkGPUFormat::NK_BC1_RGB_SRGB` | `NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB` | enum value |
| `NkGPUFormat::NK_BC1_RGB_UNORM` | `NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm` | enum value |
| `NkGPUFormat::NK_BC3_SRGB` | `NkGPUFormat::NK_GPUFormat_BC3_SRGB` | enum value |
| `NkGPUFormat::NK_BC3_UNORM` | `NkGPUFormat::NK_GPUFormat_BC3_Unorm` | enum value |
| `NkGPUFormat::NK_BC5_SNORM` | `NkGPUFormat::NK_GPUFormat_BC5_Snorm` | enum value |
| `NkGPUFormat::NK_BC5_UNORM` | `NkGPUFormat::NK_GPUFormat_BC5_Unorm` | enum value |
| `NkGPUFormat::NK_BC7_SRGB` | `NkGPUFormat::NK_GPUFormat_BC7_SRGB` | enum value |
| `NkGPUFormat::NK_BC7_UNORM` | `NkGPUFormat::NK_GPUFormat_BC7_Unorm` | enum value |
| `NkGPUFormat::NK_BGRA8_SRGB` | `NkGPUFormat::NK_GPUFormat_BGRA8_SRGB` | enum value |
| `NkGPUFormat::NK_BGRA8_UNORM` | `NkGPUFormat::NK_GPUFormat_BGRA8_Unorm` | enum value |
| `NkGPUFormat::NK_COUNT` | `NkGPUFormat::NK_GPUFormat_Count` | enum value |
| `NkGPUFormat::NK_D16_UNORM` | `NkGPUFormat::NK_GPUFormat_D16_Unorm` | enum value |
| `NkGPUFormat::NK_D24_UNORM_S8_UINT` | `NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint` | enum value |
| `NkGPUFormat::NK_D32_FLOAT` | `NkGPUFormat::NK_GPUFormat_D32_Float` | enum value |
| `NkGPUFormat::NK_D32_FLOAT_S8_UINT` | `NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint` | enum value |
| `NkGPUFormat::NK_ETC2_RGB_UNORM` | `NkGPUFormat::NK_GPUFormat_ETC2_RGB_Unorm` | enum value |
| `NkGPUFormat::NK_ETC2_RGBA_UNORM` | `NkGPUFormat::NK_GPUFormat_ETC2_RGBA_Unorm` | enum value |
| `NkGPUFormat::NK_R11G11B10_FLOAT` | `NkGPUFormat::NK_GPUFormat_R11G11B10_Float` | enum value |
| `NkGPUFormat::NK_R16_FLOAT` | `NkGPUFormat::NK_GPUFormat_R16_Float` | enum value |
| `NkGPUFormat::NK_R16_SINT` | `NkGPUFormat::NK_GPUFormat_R16_Sint` | enum value |
| `NkGPUFormat::NK_R16_UINT` | `NkGPUFormat::NK_GPUFormat_R16_Uint` | enum value |
| `NkGPUFormat::NK_R32_FLOAT` | `NkGPUFormat::NK_GPUFormat_R32_Float` | enum value |
| `NkGPUFormat::NK_R32_SINT` | `NkGPUFormat::NK_GPUFormat_R32_Sint` | enum value |
| `NkGPUFormat::NK_R32_UINT` | `NkGPUFormat::NK_GPUFormat_R32_Uint` | enum value |
| `NkGPUFormat::NK_R8_SINT` | `NkGPUFormat::NK_GPUFormat_R8_Sint` | enum value |
| `NkGPUFormat::NK_R8_SNORM` | `NkGPUFormat::NK_GPUFormat_R8_Snorm` | enum value |
| `NkGPUFormat::NK_R8_UINT` | `NkGPUFormat::NK_GPUFormat_R8_Uint` | enum value |
| `NkGPUFormat::NK_R8_UNORM` | `NkGPUFormat::NK_GPUFormat_R8_Unorm` | enum value |
| `NkGPUFormat::NK_R8G8B8A8_UNORM_PACKED` | `NkGPUFormat::NK_GPUFormat_R8G8B8A8_Unorm_Packed` | enum value |
| `NkGPUFormat::NK_RG16_FLOAT` | `NkGPUFormat::NK_GPUFormat_RG16_Float` | enum value |
| `NkGPUFormat::NK_RG16_UINT` | `NkGPUFormat::NK_GPUFormat_RG16_Uint` | enum value |
| `NkGPUFormat::NK_RG32_FLOAT` | `NkGPUFormat::NK_GPUFormat_RG32_Float` | enum value |
| `NkGPUFormat::NK_RG32_SINT` | `NkGPUFormat::NK_GPUFormat_RG32_Sint` | enum value |
| `NkGPUFormat::NK_RG32_UINT` | `NkGPUFormat::NK_GPUFormat_RG32_Uint` | enum value |
| `NkGPUFormat::NK_RG8_SNORM` | `NkGPUFormat::NK_GPUFormat_RG8_Snorm` | enum value |
| `NkGPUFormat::NK_RG8_UNORM` | `NkGPUFormat::NK_GPUFormat_RG8_Unorm` | enum value |
| `NkGPUFormat::NK_RGB32_FLOAT` | `NkGPUFormat::NK_GPUFormat_RGB32_Float` | enum value |
| `NkGPUFormat::NK_RGB32_UINT` | `NkGPUFormat::NK_GPUFormat_RGB32_Uint` | enum value |
| `NkGPUFormat::NK_RGB8_UNORM` | `NkGPUFormat::NK_GPUFormat_RGB8_Unorm` | enum value |
| `NkGPUFormat::NK_RGBA16_FLOAT` | `NkGPUFormat::NK_GPUFormat_RGBA16_Float` | enum value |
| `NkGPUFormat::NK_RGBA16_UINT` | `NkGPUFormat::NK_GPUFormat_RGBA16_Uint` | enum value |
| `NkGPUFormat::NK_RGBA32_FLOAT` | `NkGPUFormat::NK_GPUFormat_RGBA32_Float` | enum value |
| `NkGPUFormat::NK_RGBA32_SINT` | `NkGPUFormat::NK_GPUFormat_RGBA32_Sint` | enum value |
| `NkGPUFormat::NK_RGBA32_UINT` | `NkGPUFormat::NK_GPUFormat_RGBA32_Uint` | enum value |
| `NkGPUFormat::NK_RGBA8_SINT` | `NkGPUFormat::NK_GPUFormat_RGBA8_Sint` | enum value |
| `NkGPUFormat::NK_RGBA8_SNORM` | `NkGPUFormat::NK_GPUFormat_RGBA8_Snorm` | enum value |
| `NkGPUFormat::NK_RGBA8_SRGB` | `NkGPUFormat::NK_GPUFormat_RGBA8_SRGB` | enum value |
| `NkGPUFormat::NK_RGBA8_UINT` | `NkGPUFormat::NK_GPUFormat_RGBA8_Uint` | enum value |
| `NkGPUFormat::NK_RGBA8_UNORM` | `NkGPUFormat::NK_GPUFormat_RGBA8_Unorm` | enum value |
| `NkGPUFormat::NK_UNDEFINED` | `NkGPUFormat::NK_GPUFormat_Undefined` | enum value |
| `NkGpuPreference::NK_DEFAULT` | `NkGpuPreference::NK_GpuPreference_Default` | enum value |
| `NkGpuPreference::NK_HIGH_PERFORMANCE` | `NkGpuPreference::NK_GpuPreference_High_Performance` | enum value |
| `NkGpuPreference::NK_LOW_POWER` | `NkGpuPreference::NK_GpuPreference_Low_Power` | enum value |
| `NkGpuVendor::NK_AMD` | `NkGpuVendor::NK_GpuVendor_Amd` | enum value |
| `NkGpuVendor::NK_ANY` | `NkGpuVendor::NK_GpuVendor_Any` | enum value |
| `NkGpuVendor::NK_APPLE` | `NkGpuVendor::NK_GpuVendor_Apple` | enum value |
| `NkGpuVendor::NK_ARM` | `NkGpuVendor::NK_GpuVendor_ARM` | enum value |
| `NkGpuVendor::NK_INTEL` | `NkGpuVendor::NK_GpuVendor_Intel` | enum value |
| `NkGpuVendor::NK_MICROSOFT` | `NkGpuVendor::NK_GpuVendor_Microsoft` | enum value |
| `NkGpuVendor::NK_NVIDIA` | `NkGpuVendor::NK_GpuVendor_Nvidia` | enum value |
| `NkGpuVendor::NK_QUALCOMM` | `NkGpuVendor::NK_GpuVendor_Qualcomm` | enum value |
| `NkIDevice::NkErreurPeripherique::NK_AUCUNE` | `NkIDevice::NkDeviceError::NK_DeviceError_None` | enum value |
| `NkIDevice::NkErreurPeripherique::NK_MEMOIRE_EPUISEE` | `NkIDevice::NkDeviceError::NK_DeviceError_Out_Of_Memory` | enum value |
| `NkIDevice::NkErreurPeripherique::NK_PERIPHERIQUE_PERDU` | `NkIDevice::NkDeviceError::NK_DeviceError_Device_Lost` | enum value |
| `NkIDevice::NkErreurPeripherique::NK_SOUMISSION_REFUSEE` | `NkIDevice::NkDeviceError::NK_DeviceError_Submit_Refused` | enum value |
| `NkIndexFormat::NK_UINT16` | `NkIndexFormat::NK_IndexFormat_Uint16` | enum value |
| `NkIndexFormat::NK_UINT32` | `NkIndexFormat::NK_IndexFormat_Uint32` | enum value |
| `NkLoadOp::NK_CLEAR` | `NkLoadOp::NK_LoadOp_Clear` | enum value |
| `NkLoadOp::NK_DONT_CARE` | `NkLoadOp::NK_LoadOp_Dont_Care` | enum value |
| `NkLoadOp::NK_LOAD` | `NkLoadOp::NK_LoadOp_Load` | enum value |
| `NkMipFilter::NK_LINEAR` | `NkMipFilter::NK_MipFilter_Linear` | enum value |
| `NkMipFilter::NK_NEAREST` | `NkMipFilter::NK_MipFilter_Nearest` | enum value |
| `NkMipFilter::NK_NONE` | `NkMipFilter::NK_MipFilter_None` | enum value |
| `NkPFDFlags::NK_PFD_DEFAULT` | `NkPFDFlags::NK_PFDFlags_Default` | enum value |
| `NkPFDFlags::NK_PFD_DEFAULT_SINGLE` | `NkPFDFlags::NK_PFDFlags_Default_Single` | enum value |
| `NkPFDFlags::NK_PFD_DOUBLE_BUFFER` | `NkPFDFlags::NK_PFDFlags_Double_Buffer` | enum value |
| `NkPFDFlags::NK_PFD_DRAW_TO_BITMAP` | `NkPFDFlags::NK_PFDFlags_Draw_To_Bitmap` | enum value |
| `NkPFDFlags::NK_PFD_DRAW_TO_WINDOW` | `NkPFDFlags::NK_PFDFlags_Draw_To_Window` | enum value |
| `NkPFDFlags::NK_PFD_STEREO` | `NkPFDFlags::NK_PFDFlags_Stereo` | enum value |
| `NkPFDFlags::NK_PFD_SUPPORT_OPENGL` | `NkPFDFlags::NK_PFDFlags_Support_OpenGL` | enum value |
| `NkPFDFlags::NK_PFD_SWAP_COPY` | `NkPFDFlags::NK_PFDFlags_Swap_Copy` | enum value |
| `NkPFDFlags::NK_PFD_SWAP_EXCHANGE` | `NkPFDFlags::NK_PFDFlags_Swap_Exchange` | enum value |
| `NkPFDPixelType::NK_PFD_PIXEL_COLOR_INDEX` | `NkPFDPixelType::NK_PFDPixelType_Color_Index` | enum value |
| `NkPFDPixelType::NK_PFD_PIXEL_RGBA` | `NkPFDPixelType::NK_PFDPixelType_RGBA` | enum value |
| `NkPipelineStage::NK_ALL_COMMANDS` | `NkPipelineStage::NK_PipelineStage_All_Commands` | enum value |
| `NkPipelineStage::NK_ALL_GRAPHICS` | `NkPipelineStage::NK_PipelineStage_All_Graphics` | enum value |
| `NkPipelineStage::NK_BOTTOM_OF_PIPE` | `NkPipelineStage::NK_PipelineStage_Bottom_Of_Pipe` | enum value |
| `NkPipelineStage::NK_COLOR_ATTACHMENT` | `NkPipelineStage::NK_PipelineStage_Color_Attachment` | enum value |
| `NkPipelineStage::NK_COMPUTE_SHADER` | `NkPipelineStage::NK_PipelineStage_Compute_Shader` | enum value |
| `NkPipelineStage::NK_EARLY_FRAGMENT` | `NkPipelineStage::NK_PipelineStage_Early_Fragment` | enum value |
| `NkPipelineStage::NK_FRAGMENT_SHADER` | `NkPipelineStage::NK_PipelineStage_Fragment_Shader` | enum value |
| `NkPipelineStage::NK_LATE_FRAGMENT` | `NkPipelineStage::NK_PipelineStage_Late_Fragment` | enum value |
| `NkPipelineStage::NK_NONE` | `NkPipelineStage::NK_PipelineStage_None` | enum value |
| `NkPipelineStage::NK_TOP_OF_PIPE` | `NkPipelineStage::NK_PipelineStage_Top_Of_Pipe` | enum value |
| `NkPipelineStage::NK_TRANSFER` | `NkPipelineStage::NK_PipelineStage_Transfer` | enum value |
| `NkPipelineStage::NK_VERTEX_INPUT` | `NkPipelineStage::NK_PipelineStage_Vertex_Input` | enum value |
| `NkPipelineStage::NK_VERTEX_SHADER` | `NkPipelineStage::NK_PipelineStage_Vertex_Shader` | enum value |
| `NkPrimitiveTopology::NK_LINE_LIST` | `NkPrimitiveTopology::NK_PrimitiveTopology_Line_List` | enum value |
| `NkPrimitiveTopology::NK_LINE_STRIP` | `NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip` | enum value |
| `NkPrimitiveTopology::NK_PATCH_LIST` | `NkPrimitiveTopology::NK_PrimitiveTopology_Patch_List` | enum value |
| `NkPrimitiveTopology::NK_POINT_LIST` | `NkPrimitiveTopology::NK_PrimitiveTopology_Point_List` | enum value |
| `NkPrimitiveTopology::NK_TRIANGLE_FAN` | `NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Fan` | enum value |
| `NkPrimitiveTopology::NK_TRIANGLE_LIST` | `NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List` | enum value |
| `NkPrimitiveTopology::NK_TRIANGLE_STRIP` | `NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Strip` | enum value |
| `NkQueueType::NK_COMPUTE` | `NkQueueType::NK_QueueType_Compute` | enum value |
| `NkQueueType::NK_GRAPHICS` | `NkQueueType::NK_QueueType_Graphics` | enum value |
| `NkQueueType::NK_PRESENT` | `NkQueueType::NK_QueueType_Present` | enum value |
| `NkQueueType::NK_TRANSFER` | `NkQueueType::NK_QueueType_Transfer` | enum value |
| `NkResourceState::NK_COMMON` | `NkResourceState::NK_ResourceState_Common` | enum value |
| `NkResourceState::NK_DEPTH_READ` | `NkResourceState::NK_ResourceState_Depth_Read` | enum value |
| `NkResourceState::NK_DEPTH_WRITE` | `NkResourceState::NK_ResourceState_Depth_Write` | enum value |
| `NkResourceState::NK_INDEX_BUFFER` | `NkResourceState::NK_ResourceState_Index_Buffer` | enum value |
| `NkResourceState::NK_INDIRECT_ARG` | `NkResourceState::NK_ResourceState_Indirect_Arg` | enum value |
| `NkResourceState::NK_PRESENT` | `NkResourceState::NK_ResourceState_Present` | enum value |
| `NkResourceState::NK_RENDER_TARGET` | `NkResourceState::NK_ResourceState_Render_Target` | enum value |
| `NkResourceState::NK_SHADER_READ` | `NkResourceState::NK_ResourceState_Shader_Read` | enum value |
| `NkResourceState::NK_SHADER_WRITE` | `NkResourceState::NK_ResourceState_Shader_Write` | enum value |
| `NkResourceState::NK_TRANSFER_DST` | `NkResourceState::NK_ResourceState_Transfer_Dst` | enum value |
| `NkResourceState::NK_TRANSFER_SRC` | `NkResourceState::NK_ResourceState_Transfer_Src` | enum value |
| `NkResourceState::NK_UNDEFINED` | `NkResourceState::NK_ResourceState_Undefined` | enum value |
| `NkResourceState::NK_UNIFORM_BUFFER` | `NkResourceState::NK_ResourceState_Uniform_Buffer` | enum value |
| `NkResourceState::NK_UNORDERED_ACCESS` | `NkResourceState::NK_ResourceState_Unordered_Access` | enum value |
| `NkResourceState::NK_VERTEX_BUFFER` | `NkResourceState::NK_ResourceState_Vertex_Buffer` | enum value |
| `NkResourceUsage::NK_DEFAULT` | `NkResourceUsage::NK_ResourceUsage_Default` | enum value |
| `NkResourceUsage::NK_IMMUTABLE` | `NkResourceUsage::NK_ResourceUsage_Immutable` | enum value |
| `NkResourceUsage::NK_READBACK` | `NkResourceUsage::NK_ResourceUsage_Readback` | enum value |
| `NkResourceUsage::NK_UPLOAD` | `NkResourceUsage::NK_ResourceUsage_Upload` | enum value |
| `NkRHIResult::NK_ALREADY_EXISTS` | `NkRHIResult::NK_RHIResult_Already_Exists` | enum value |
| `NkRHIResult::NK_DEVICE_LOST` | `NkRHIResult::NK_RHIResult_Device_Lost` | enum value |
| `NkRHIResult::NK_INVALID_PARAM` | `NkRHIResult::NK_RHIResult_Invalid_Param` | enum value |
| `NkRHIResult::NK_NOT_SUPPORTED` | `NkRHIResult::NK_RHIResult_Not_Supported` | enum value |
| `NkRHIResult::NK_OK` | `NkRHIResult::NK_RHIResult_OK` | enum value |
| `NkRHIResult::NK_OUT_OF_MEMORY` | `NkRHIResult::NK_RHIResult_Out_Of_Memory` | enum value |
| `NkRHIResult::NK_TIMEOUT` | `NkRHIResult::NK_RHIResult_Timeout` | enum value |
| `NkRHIResult::NK_UNKNOWN` | `NkRHIResult::NK_RHIResult_Unknown` | enum value |
| `NkSampleCount::NK_S1` | `NkSampleCount::NK_SampleCount_S1` | enum value |
| `NkSampleCount::NK_S16` | `NkSampleCount::NK_SampleCount_S16` | enum value |
| `NkSampleCount::NK_S2` | `NkSampleCount::NK_SampleCount_S2` | enum value |
| `NkSampleCount::NK_S32` | `NkSampleCount::NK_SampleCount_S32` | enum value |
| `NkSampleCount::NK_S4` | `NkSampleCount::NK_SampleCount_S4` | enum value |
| `NkSampleCount::NK_S64` | `NkSampleCount::NK_SampleCount_S64` | enum value |
| `NkSampleCount::NK_S8` | `NkSampleCount::NK_SampleCount_S8` | enum value |
| `NkStencilOp::NK_DECR_CLAMP` | `NkStencilOp::NK_StencilOp_Decr_Clamp` | enum value |
| `NkStencilOp::NK_DECR_WRAP` | `NkStencilOp::NK_StencilOp_Decr_Wrap` | enum value |
| `NkStencilOp::NK_INCR_CLAMP` | `NkStencilOp::NK_StencilOp_Incr_Clamp` | enum value |
| `NkStencilOp::NK_INCR_WRAP` | `NkStencilOp::NK_StencilOp_Incr_Wrap` | enum value |
| `NkStencilOp::NK_INVERT` | `NkStencilOp::NK_StencilOp_Invert` | enum value |
| `NkStencilOp::NK_KEEP` | `NkStencilOp::NK_StencilOp_Keep` | enum value |
| `NkStencilOp::NK_REPLACE` | `NkStencilOp::NK_StencilOp_Replace` | enum value |
| `NkStencilOp::NK_ZERO` | `NkStencilOp::NK_StencilOp_Zero` | enum value |
| `NkStoreOp::NK_DONT_CARE` | `NkStoreOp::NK_StoreOp_Dont_Care` | enum value |
| `NkStoreOp::NK_RESOLVE` | `NkStoreOp::NK_StoreOp_Resolve` | enum value |
| `NkStoreOp::NK_STORE` | `NkStoreOp::NK_StoreOp_Store` | enum value |
| `NkSwapchainFormat::NK_SWAPCHAIN_BGRA8_SRGB` | `NkSwapchainFormat::NK_SwapchainFormat_BGRA8_SRGB` | enum value |
| `NkSwapchainFormat::NK_SWAPCHAIN_BGRA8_UNORM` | `NkSwapchainFormat::NK_SwapchainFormat_BGRA8_Unorm` | enum value |
| `NkSwapchainFormat::NK_SWAPCHAIN_RGB10A2_UNORM` | `NkSwapchainFormat::NK_SwapchainFormat_RGB10_A2_Unorm` | enum value |
| `NkSwapchainFormat::NK_SWAPCHAIN_RGBA16F` | `NkSwapchainFormat::NK_SwapchainFormat_RGBA16_F` | enum value |
| `NkSwapchainFormat::NK_SWAPCHAIN_RGBA8_SRGB` | `NkSwapchainFormat::NK_SwapchainFormat_RGBA8_SRGB` | enum value |
| `NkSwapchainFormat::NK_SWAPCHAIN_RGBA8_UNORM` | `NkSwapchainFormat::NK_SwapchainFormat_RGBA8_Unorm` | enum value |
| `NkTextureType::NK_CUBE` | `NkTextureType::NK_TextureType_Cube` | enum value |
| `NkTextureType::NK_CUBE_ARRAY` | `NkTextureType::NK_TextureType_Cube_Array` | enum value |
| `NkTextureType::NK_TEX1D` | `NkTextureType::NK_TextureType_Tex_1D` | enum value |
| `NkTextureType::NK_TEX2D` | `NkTextureType::NK_TextureType_Tex_2D` | enum value |
| `NkTextureType::NK_TEX2D_ARRAY` | `NkTextureType::NK_TextureType_Tex_2D_Array` | enum value |
| `NkTextureType::NK_TEX3D` | `NkTextureType::NK_TextureType_Tex_3D` | enum value |
| `swbridge::AttrSemantic::AUTO` | `swbridge::AttrSemantic::NK_AttrSemantic_Auto` | enum value |
| `swbridge::AttrSemantic::COLOR` | `swbridge::AttrSemantic::NK_AttrSemantic_Color` | enum value |
| `swbridge::AttrSemantic::GENERIC` | `swbridge::AttrSemantic::NK_AttrSemantic_Generic` | enum value |
| `swbridge::AttrSemantic::NORMAL` | `swbridge::AttrSemantic::NK_AttrSemantic_Normal` | enum value |
| `swbridge::AttrSemantic::POSITION` | `swbridge::AttrSemantic::NK_AttrSemantic_Position` | enum value |
| `swbridge::AttrSemantic::TANGENT` | `swbridge::AttrSemantic::NK_AttrSemantic_Tangent` | enum value |
| `swbridge::AttrSemantic::UV` | `swbridge::AttrSemantic::NK_AttrSemantic_UV` | enum value |
| `NkGLAppleCreerContexte` | `NkGLAppleCreateContext` | function |
| `NkGLAppleDetruire` | `NkGLAppleDestroy` | function |
| `NkGLAppleMettreAJour` | `NkGLAppleUpdate` | function |
| `NkGLCompat41Refus` | `NkGLCompat41Refused` | function |
| `NkGlslBureauVersEs` | `NkGlslDesktopToEs` | function |
| `NkGlslEsDepasseLeContexte` | `NkGlslEsExceedsContext` | function |
| `NkGlslEsRameneAuContexte` | `NkGlslEsClampToContext` | function |
| `NkGlslEstDeBureau` | `NkGlslIsDesktop` | function |
| `NkGlslVersionEsPourContexte` | `NkGlslEsVersionForContext` | function |
| `NkRhiBancEffacement` | `NkRhiClearBench` | function |
| `NkRhiBancErreurs` | `NkRhiErrorBench` | function |
| `NkRhiBancLiaisons` | `NkRhiBindingBench` | function |
| `NkRhiEffacementMutation` | `NkRhiClearMutation` | function |
| `NkRhiGlPerteSimulee` | `NkRhiGlSimulatedLoss` | function |
| `NkRhiLiaisonsMutation` | `NkRhiBindingMutation` | function |
| `NkRhiObjetsVivants` | `NkRhiLiveObjects` | function |
| `NkRhiRetoursLus` | `NkRhiReadbackLogging` | function |
| `NkRhiSoumissionMutation` | `NkRhiSubmitMutation` | function |
| `NkDirectX11CommandBuffer::LibererVuesEffacement` | `NkDirectX11CommandBuffer::ReleaseClearViews` | method |
| `NkDirectX11Device::BancSimulerRetour` | `NkDirectX11Device::BenchSimulateReadback` | method |
| `NkDirectX11Device::ChronoLiberer` | `NkDirectX11Device::ChronoRelease` | method |
| `NkDirectX11Device::ChronoRecolter` | `NkDirectX11Device::ChronoCollect` | method |
| `NkDirectX11Device::Dx11ChronoEcrire` | `NkDirectX11Device::Dx11ChronoWrite` | method |
| `NkDirectX11Device::LiaisonsOrphelines` | `NkDirectX11Device::OrphanBindings` | method |
| `NkDirectX11Device::NoterLiaisonOrpheline` | `NkDirectX11Device::RecordOrphanBinding` | method |
| `NkDirectX11Device::ObjetsVivants` | `NkDirectX11Device::LiveObjects` | method |
| `NkDirectX11Device::SonderFond` | `NkDirectX11Device::ProbeBackground` | method |
| `NkDirectX11Device::VerifierFramebuffer` | `NkDirectX11Device::CheckFramebuffer` | method |
| `NkDirectX11Device::VerifierJeu` | `NkDirectX11Device::CheckSet` | method |
| `NkDirectX11Device::VerifierRetrait` | `NkDirectX11Device::CheckRemoval` | method |
| `NkDirectX12Device::BancSimulerRetour` | `NkDirectX12Device::BenchSimulateReadback` | method |
| `NkDirectX12Device::CbvBufferLie` | `NkDirectX12Device::CbvBoundBuffer` | method |
| `NkDirectX12Device::ChronoRecolter` | `NkDirectX12Device::ChronoCollect` | method |
| `NkDirectX12Device::Dx12ChronoEcrire` | `NkDirectX12Device::Dx12ChronoWrite` | method |
| `NkDirectX12Device::Dx12ChronoResoudre` | `NkDirectX12Device::Dx12ChronoResolve` | method |
| `NkDirectX12Device::EmplacementEffacementCPU` | `NkDirectX12Device::ClearSlotCPU` | method |
| `NkDirectX12Device::FramebufferUtilisable` | `NkDirectX12Device::FramebufferUsable` | method |
| `NkDirectX12Device::LiaisonOrpheline` | `NkDirectX12Device::OrphanBinding` | method |
| `NkDirectX12Device::LiaisonsOrphelines` | `NkDirectX12Device::OrphanBindings` | method |
| `NkDirectX12Device::ObjetsVivants` | `NkDirectX12Device::LiveObjects` | method |
| `NkDirectX12Device::SrvBufferLie` | `NkDirectX12Device::SrvBoundBuffer` | method |
| `NkDirectX12Device::SrvTextureLiee` | `NkDirectX12Device::SrvBoundTexture` | method |
| `NkDirectX12Device::UavBufferLie` | `NkDirectX12Device::UavBoundBuffer` | method |
| `NkDirectX12Device::UavTextureLiee` | `NkDirectX12Device::UavBoundTexture` | method |
| `NkDirectX12Device::VerifierRetrait` | `NkDirectX12Device::CheckRemoval` | method |
| `NkIDevice::GetErreurPeripherique` | `NkIDevice::GetDeviceError` | method |
| `NkIDevice::GetErreurPeripheriqueTexte` | `NkIDevice::GetDeviceErrorText` | method |
| `NkIDevice::NomErreurPeripherique` | `NkIDevice::DeviceErrorName` | method |
| `NkIDevice::NoterErreurPeripherique` | `NkIDevice::RecordDeviceError` | method |
| `NkVulkanDevice::AdresseTamponRT` | `NkVulkanDevice::BufferAddressRT` | method |
| `NkVulkanDevice::BancSimulerRetour` | `NkVulkanDevice::BenchSimulateReadback` | method |
| `NkVulkanDevice::CarteAExtensionsRT` | `NkVulkanDevice::AdapterHasRTExtensions` | method |
| `NkVulkanDevice::ChargerFonctionsRT` | `NkVulkanDevice::LoadRTFunctions` | method |
| `NkVulkanDevice::ChronoRecolter` | `NkVulkanDevice::ChronoCollect` | method |
| `NkVulkanDevice::ConstruireAS` | `NkVulkanDevice::BuildAS` | method |
| `NkVulkanDevice::CreerTamponRT` | `NkVulkanDevice::CreateBufferRT` | method |
| `NkVulkanDevice::DetruireAccels` | `NkVulkanDevice::DestroyAccels` | method |
| `NkVulkanDevice::DetruireTamponRT` | `NkVulkanDevice::DestroyBufferRT` | method |
| `NkVulkanDevice::EnvoisDifferesRecolter` | `NkVulkanDevice::CollectDeferredSubmits` | method |
| `NkVulkanDevice::FramebufferUtilisable` | `NkVulkanDevice::FramebufferUsable` | method |
| `NkVulkanDevice::JeuUtilisable` | `NkVulkanDevice::SetUsable` | method |
| `NkVulkanDevice::LiaisonsOrphelines` | `NkVulkanDevice::OrphanBindings` | method |
| `NkVulkanDevice::ObjetsVivants` | `NkVulkanDevice::LiveObjects` | method |
| `NkVulkanDevice::OuvrirDescPool` | `NkVulkanDevice::OpenDescPool` | method |
| `NkVulkanDevice::RetourLu` | `NkVulkanDevice::ReadbackRead` | method |
| `NkVulkanDevice::VariantePipelineEchantillons` | `NkVulkanDevice::PipelineSampleVariant` | method |
| `NkVulkanDevice::VerifierResultat` | `NkVulkanDevice::CheckResult` | method |
| `NkBlasDesc::strideOctets` | `NkBlasDesc::strideBytes` | field |
| `NkDirectX11CommandBuffer::mNbVuesEffacement` | `NkDirectX11CommandBuffer::mClearViewCount` | field |
| `NkDirectX11CommandBuffer::mVuesEffacement` | `NkDirectX11CommandBuffer::mClearViews` | field |
| `NkDirectX11Device::mChronoCree` | `NkDirectX11Device::mChronoCreated` | field |
| `NkDirectX11Device::mChronoDebuts` | `NkDirectX11Device::mChronoBegins` | field |
| `NkDirectX11Device::mChronoEtat` | `NkDirectX11Device::mChronoState` | field |
| `NkDirectX11Device::mChronoFins` | `NkDirectX11Device::mChronoEnds` | field |
| `NkDirectX11Device::mChronoPerdues` | `NkDirectX11Device::mChronoLost` | field |
| `NkDirectX11Device::mChronoRequetes` | `NkDirectX11Device::mChronoQueries` | field |
| `NkDirectX11Device::mLiaisonsOrphelines` | `NkDirectX11Device::mOrphanBindings` | field |
| `NkDirectX12CommandBuffer::mChronoMasque` | `NkDirectX12CommandBuffer::mChronoMask` | field |
| `NkDirectX12CommandBuffer::mChronoTranche` | `NkDirectX12CommandBuffer::mChronoSlice` | field |
| `NkDirectX12CommandBuffer::mPasseRejetee` | `NkDirectX12CommandBuffer::mPassRejected` | field |
| `NkDirectX12Device::mChronoArme` | `NkDirectX12Device::mChronoArmed` | field |
| `NkDirectX12Device::mChronoDebuts` | `NkDirectX12Device::mChronoBegins` | field |
| `NkDirectX12Device::mChronoFins` | `NkDirectX12Device::mChronoEnds` | field |
| `NkDirectX12Device::mChronoRelecture` | `NkDirectX12Device::mChronoReadback` | field |
| `NkDirectX12Device::mChronoResolus` | `NkDirectX12Device::mChronoResolved` | field |
| `NkDirectX12Device::mChronoTas` | `NkDirectX12Device::mChronoHeap` | field |
| `NkDirectX12Device::mEffacementIdx` | `NkDirectX12Device::mClearIdx` | field |
| `NkDirectX12Device::mLiaisonsOrphelines` | `NkDirectX12Device::mOrphanBindings` | field |
| `NkIDevice::mErreurPeripherique` | `NkIDevice::mDeviceError` | field |
| `NkIDevice::mErreurPeripheriqueTexte` | `NkIDevice::mDeviceErrorText` | field |
| `NkOpenGLDevice::mTsAbsentDit` | `NkOpenGLDevice::mTsMissingReported` | field |
| `NkVkDescSet::Lien::cle` | `NkVkDescSet::Link::key` | field |
| `NkVkDescSet::liens` | `NkVkDescSet::links` | field |
| `NkVkDescSet::nLiens` | `NkVkDescSet::nLinks` | field |
| `NkVkDescSet::orphelin` | `NkVkDescSet::orphan` | field |
| `NkVkFramebuffer::orphelin` | `NkVkFramebuffer::orphan` | field |
| `NkVkPipeline::variantes` | `NkVkPipeline::variants` | field |
| `NkVulkanCommandBuffer::mJeuxRejetes` | `NkVulkanCommandBuffer::mRejectedSets` | field |
| `NkVulkanCommandBuffer::mPasseEchantillons` | `NkVulkanCommandBuffer::mPassSamples` | field |
| `NkVulkanCommandBuffer::mPasseRejetee` | `NkVulkanCommandBuffer::mPassRejected` | field |
| `NkVulkanDevice::mChronoDebuts` | `NkVulkanDevice::mChronoBegins` | field |
| `NkVulkanDevice::mChronoFins` | `NkVulkanDevice::mChronoEnds` | field |
| `NkVulkanDevice::mChronoPeriodeNs` | `NkVulkanDevice::mChronoPeriodNs` | field |
| `NkVulkanDevice::mChronoRemis` | `NkVulkanDevice::mChronoSubmitted` | field |
| `NkVulkanDevice::mEnvoisDifferes` | `NkVulkanDevice::mDeferredSubmits` | field |
| `NkVulkanDevice::mEnvoisMutex` | `NkVulkanDevice::mSubmitsMutex` | field |
| `NkVulkanDevice::mLiaisonsOrphelines` | `NkVulkanDevice::mOrphanBindings` | field |
| `NkVulkanDevice::mNbRetoursLus` | `NkVulkanDevice::mReadbackCount` | field |
| `NkVulkanDevice::mRetoursLus` | `NkVulkanDevice::mReadbacks` | field |
| `NkVulkanDevice::mRtActif` | `NkVulkanDevice::mRtActive` | field |
| `NkVulkanDevice::mTransitsLibres` | `NkVulkanDevice::mFreeTransits` | field |
| `NkVulkanDevice::mTransitsLibresOctets` | `NkVulkanDevice::mFreeTransitsBytes` | field |
| `NkVulkanDevice::mVkAdresseAS` | `NkVulkanDevice::mVkASAddress` | field |
| `NkVulkanDevice::mVkAdresseTampon` | `NkVulkanDevice::mVkBufferAddress` | field |
| `NkVulkanDevice::mVkCmdConstruireAS` | `NkVulkanDevice::mVkCmdBuildAS` | field |
| `NkVulkanDevice::mVkTaillesAS` | `NkVulkanDevice::mVkASSizes` | field |
| `NkVulkanDevice::NkVkAccel::adresse` | `NkVulkanDevice::NkVkAccel::address` | field |
| `NkVulkanDevice::NkVkAccel::haut` | `NkVulkanDevice::NkVkAccel::top` | field |
| `NkVulkanDevice::NkVkAccel::taille` | `NkVulkanDevice::NkVkAccel::size` | field |
| `NkVulkanDevice::NkVkEnvoiDiffere::taille` | `NkVulkanDevice::NkVkDeferredSubmit::size` | field |
| `NkVulkanDevice::NkVkTransitLibre::taille` | `NkVulkanDevice::NkVkFreeTransit::size` | field |
| `swtrace::BVH::tris` | `swtrace::BVH::triangles` | field |
| `kNkRhiLiaisonsJournalMax` | `kNkRhiBindingLogMax` | variable |
| `NkDirectX11CommandBuffer::kVuesEffacementMax` | `NkDirectX11CommandBuffer::kMaxClearViews` | variable |
| `NkDirectX11Device::kNkDx11ChronoAnneau` | `NkDirectX11Device::kNkDx11ChronoRing` | variable |
| `NkDirectX12Device::kNkDx12ChronoAnneau` | `NkDirectX12Device::kNkDx12ChronoRing` | variable |
| `NkOpenGLDevice::GLDescSet::kMaxLiaisons` | `NkOpenGLDevice::GLDescSet::kMaxBindings` | variable |
| `NkVkDescSet::kMaxLiens` | `NkVkDescSet::kMaxLinks` | variable |
| `NkVulkanDevice::kNkVkChronoAnneau` | `NkVulkanDevice::kNkVkChronoRing` | variable |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKRHI/src/NKRHI/Core/NkLiaisonsOrphelines.h` | `Kernel/Runtime/NKRHI/src/NKRHI/Core/NkOrphanBindings.h` |
| `Kernel/Runtime/NKRHI/src/NKRHI/Opengl/NkOpenglContexteApple.h` | `Kernel/Runtime/NKRHI/src/NKRHI/Opengl/NkOpenglAppleContext.h` |
| `Kernel/Runtime/NKRHI/src/NKRHI/Tools/NkBancAccel.h` | `Kernel/Runtime/NKRHI/src/NKRHI/Tools/NkAccelBench.h` |
| `Kernel/Runtime/NKRHI/src/NKRHI/Tools/NkBancLiaisons.h` | `Kernel/Runtime/NKRHI/src/NKRHI/Tools/NkBindingBench.h` |
