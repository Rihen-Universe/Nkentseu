---
titre: Migration de NKRHI : anciens et nouveaux noms
resume: Les anciens noms de NKRHI et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkrhi
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `NkVkDescSet::Lien` | `NkVkDescSet::Link` | structure |
| `NkVulkanDevice::NkVkEnvoiDiffere` | `NkVulkanDevice::NkVkDeferredSubmit` | structure |
| `NkVulkanDevice::NkVkTransitLibre` | `NkVulkanDevice::NkVkFreeTransit` | structure |
| `NkIDevice::NkErreurPeripherique` | `NkIDevice::NkDeviceError` | énumération |
| `GizmoAxis::None` | `GizmoAxis::NK_GizmoAxis_None` | valeur d'énumération |
| `GizmoAxis::X` | `GizmoAxis::NK_GizmoAxis_X` | valeur d'énumération |
| `GizmoAxis::XY` | `GizmoAxis::NK_GizmoAxis_XY` | valeur d'énumération |
| `GizmoAxis::XYZ` | `GizmoAxis::NK_GizmoAxis_XYZ` | valeur d'énumération |
| `GizmoAxis::XZ` | `GizmoAxis::NK_GizmoAxis_XZ` | valeur d'énumération |
| `GizmoAxis::Y` | `GizmoAxis::NK_GizmoAxis_Y` | valeur d'énumération |
| `GizmoAxis::YZ` | `GizmoAxis::NK_GizmoAxis_YZ` | valeur d'énumération |
| `GizmoAxis::Z` | `GizmoAxis::NK_GizmoAxis_Z` | valeur d'énumération |
| `GizmoMode::Rotate` | `GizmoMode::NK_GizmoMode_Rotate` | valeur d'énumération |
| `GizmoMode::Scale` | `GizmoMode::NK_GizmoMode_Scale` | valeur d'énumération |
| `GizmoMode::Translate` | `GizmoMode::NK_GizmoMode_Translate` | valeur d'énumération |
| `GizmoSpace::Gimbal` | `GizmoSpace::NK_GizmoSpace_Gimbal` | valeur d'énumération |
| `GizmoSpace::Local` | `GizmoSpace::NK_GizmoSpace_Local` | valeur d'énumération |
| `GizmoSpace::Normal` | `GizmoSpace::NK_GizmoSpace_Normal` | valeur d'énumération |
| `GizmoSpace::World` | `GizmoSpace::NK_GizmoSpace_World` | valeur d'énumération |
| `NkAddressMode::NK_CLAMP_TO_BORDER` | `NkAddressMode::NK_AddressMode_Clamp_To_Border` | valeur d'énumération |
| `NkAddressMode::NK_CLAMP_TO_EDGE` | `NkAddressMode::NK_AddressMode_Clamp_To_Edge` | valeur d'énumération |
| `NkAddressMode::NK_MIRROR_CLAMP_TO_EDGE` | `NkAddressMode::NK_AddressMode_Mirror_Clamp_To_Edge` | valeur d'énumération |
| `NkAddressMode::NK_MIRRORED_REPEAT` | `NkAddressMode::NK_AddressMode_Mirrored_Repeat` | valeur d'énumération |
| `NkAddressMode::NK_REPEAT` | `NkAddressMode::NK_AddressMode_Repeat` | valeur d'énumération |
| `NkBindFlags::NK_DEPTH_STENCIL` | `NkBindFlags::NK_BindFlags_Depth_Stencil` | valeur d'énumération |
| `NkBindFlags::NK_INDEX_BUFFER` | `NkBindFlags::NK_BindFlags_Index_Buffer` | valeur d'énumération |
| `NkBindFlags::NK_INDIRECT_ARGS` | `NkBindFlags::NK_BindFlags_Indirect_Args` | valeur d'énumération |
| `NkBindFlags::NK_NONE` | `NkBindFlags::NK_BindFlags_None` | valeur d'énumération |
| `NkBindFlags::NK_RENDER_TARGET` | `NkBindFlags::NK_BindFlags_Render_Target` | valeur d'énumération |
| `NkBindFlags::NK_SHADER_RESOURCE` | `NkBindFlags::NK_BindFlags_Shader_Resource` | valeur d'énumération |
| `NkBindFlags::NK_STORAGE_BUFFER` | `NkBindFlags::NK_BindFlags_Storage_Buffer` | valeur d'énumération |
| `NkBindFlags::NK_TRANSFER_DST` | `NkBindFlags::NK_BindFlags_Transfer_Dst` | valeur d'énumération |
| `NkBindFlags::NK_TRANSFER_SRC` | `NkBindFlags::NK_BindFlags_Transfer_Src` | valeur d'énumération |
| `NkBindFlags::NK_UNIFORM_BUFFER` | `NkBindFlags::NK_BindFlags_Uniform_Buffer` | valeur d'énumération |
| `NkBindFlags::NK_UNORDERED_ACCESS` | `NkBindFlags::NK_BindFlags_Unordered_Access` | valeur d'énumération |
| `NkBindFlags::NK_VERTEX_BUFFER` | `NkBindFlags::NK_BindFlags_Vertex_Buffer` | valeur d'énumération |
| `NkBlendFactor::NK_CONSTANT_COLOR` | `NkBlendFactor::NK_BlendFactor_Constant_Color` | valeur d'énumération |
| `NkBlendFactor::NK_DST_ALPHA` | `NkBlendFactor::NK_BlendFactor_Dst_Alpha` | valeur d'énumération |
| `NkBlendFactor::NK_DST_COLOR` | `NkBlendFactor::NK_BlendFactor_Dst_Color` | valeur d'énumération |
| `NkBlendFactor::NK_ONE` | `NkBlendFactor::NK_BlendFactor_One` | valeur d'énumération |
| `NkBlendFactor::NK_ONE_MINUS_CONSTANT_COLOR` | `NkBlendFactor::NK_BlendFactor_One_Minus_Constant_Color` | valeur d'énumération |
| `NkBlendFactor::NK_ONE_MINUS_DST_ALPHA` | `NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Alpha` | valeur d'énumération |
| `NkBlendFactor::NK_ONE_MINUS_DST_COLOR` | `NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Color` | valeur d'énumération |
| `NkBlendFactor::NK_ONE_MINUS_SRC_ALPHA` | `NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha` | valeur d'énumération |
| `NkBlendFactor::NK_ONE_MINUS_SRC_COLOR` | `NkBlendFactor::NK_BlendFactor_One_Minus_Src_Color` | valeur d'énumération |
| `NkBlendFactor::NK_SRC_ALPHA` | `NkBlendFactor::NK_BlendFactor_Src_Alpha` | valeur d'énumération |
| `NkBlendFactor::NK_SRC_ALPHA_SATURATE` | `NkBlendFactor::NK_BlendFactor_Src_Alpha_Saturate` | valeur d'énumération |
| `NkBlendFactor::NK_SRC_COLOR` | `NkBlendFactor::NK_BlendFactor_Src_Color` | valeur d'énumération |
| `NkBlendFactor::NK_ZERO` | `NkBlendFactor::NK_BlendFactor_Zero` | valeur d'énumération |
| `NkBlendOp::NK_ADD` | `NkBlendOp::NK_BlendOp_Add` | valeur d'énumération |
| `NkBlendOp::NK_MAX` | `NkBlendOp::NK_BlendOp_Max` | valeur d'énumération |
| `NkBlendOp::NK_MIN` | `NkBlendOp::NK_BlendOp_Min` | valeur d'énumération |
| `NkBlendOp::NK_REV_SUB` | `NkBlendOp::NK_BlendOp_Rev_Sub` | valeur d'énumération |
| `NkBlendOp::NK_SUB` | `NkBlendOp::NK_BlendOp_Sub` | valeur d'énumération |
| `NkBorderColor::NK_OPAQUE_BLACK` | `NkBorderColor::NK_BorderColor_Opaque_Black` | valeur d'énumération |
| `NkBorderColor::NK_OPAQUE_WHITE` | `NkBorderColor::NK_BorderColor_Opaque_White` | valeur d'énumération |
| `NkBorderColor::NK_TRANSPARENT_BLACK` | `NkBorderColor::NK_BorderColor_Transparent_Black` | valeur d'énumération |
| `NkBufferType::NK_INDEX` | `NkBufferType::NK_BufferType_Index` | valeur d'énumération |
| `NkBufferType::NK_INDIRECT` | `NkBufferType::NK_BufferType_Indirect` | valeur d'énumération |
| `NkBufferType::NK_STAGING` | `NkBufferType::NK_BufferType_Staging` | valeur d'énumération |
| `NkBufferType::NK_STORAGE` | `NkBufferType::NK_BufferType_Storage` | valeur d'énumération |
| `NkBufferType::NK_UNIFORM` | `NkBufferType::NK_BufferType_Uniform` | valeur d'énumération |
| `NkBufferType::NK_VERTEX` | `NkBufferType::NK_BufferType_Vertex` | valeur d'énumération |
| `NkCommandBufferType::NK_COMPUTE` | `NkCommandBufferType::NK_CommandBufferType_Compute` | valeur d'énumération |
| `NkCommandBufferType::NK_GRAPHICS` | `NkCommandBufferType::NK_CommandBufferType_Graphics` | valeur d'énumération |
| `NkCommandBufferType::NK_TRANSFER` | `NkCommandBufferType::NK_CommandBufferType_Transfer` | valeur d'énumération |
| `NkCompareOp::NK_ALWAYS` | `NkCompareOp::NK_CompareOp_Always` | valeur d'énumération |
| `NkCompareOp::NK_EQUAL` | `NkCompareOp::NK_CompareOp_Equal` | valeur d'énumération |
| `NkCompareOp::NK_GREATER` | `NkCompareOp::NK_CompareOp_Greater` | valeur d'énumération |
| `NkCompareOp::NK_GREATER_EQUAL` | `NkCompareOp::NK_CompareOp_Greater_Equal` | valeur d'énumération |
| `NkCompareOp::NK_LESS` | `NkCompareOp::NK_CompareOp_Less` | valeur d'énumération |
| `NkCompareOp::NK_LESS_EQUAL` | `NkCompareOp::NK_CompareOp_Less_Equal` | valeur d'énumération |
| `NkCompareOp::NK_NEVER` | `NkCompareOp::NK_CompareOp_Never` | valeur d'énumération |
| `NkCompareOp::NK_NOT_EQUAL` | `NkCompareOp::NK_CompareOp_Not_Equal` | valeur d'énumération |
| `NkCullMode::NK_BACK` | `NkCullMode::NK_CullMode_Back` | valeur d'énumération |
| `NkCullMode::NK_FRONT` | `NkCullMode::NK_CullMode_Front` | valeur d'énumération |
| `NkCullMode::NK_NONE` | `NkCullMode::NK_CullMode_None` | valeur d'énumération |
| `NkDescriptorType::NK_ACCELERATION_STRUCTURE` | `NkDescriptorType::NK_DescriptorType_Acceleration_Structure` | valeur d'énumération |
| `NkDescriptorType::NK_COMBINED_IMAGE_SAMPLER` | `NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler` | valeur d'énumération |
| `NkDescriptorType::NK_INPUT_ATTACHMENT` | `NkDescriptorType::NK_DescriptorType_Input_Attachment` | valeur d'énumération |
| `NkDescriptorType::NK_SAMPLED_TEXTURE` | `NkDescriptorType::NK_DescriptorType_Sampled_Texture` | valeur d'énumération |
| `NkDescriptorType::NK_SAMPLER` | `NkDescriptorType::NK_DescriptorType_Sampler` | valeur d'énumération |
| `NkDescriptorType::NK_STORAGE_BUFFER` | `NkDescriptorType::NK_DescriptorType_Storage_Buffer` | valeur d'énumération |
| `NkDescriptorType::NK_STORAGE_BUFFER_DYNAMIC` | `NkDescriptorType::NK_DescriptorType_Storage_Buffer_Dynamic` | valeur d'énumération |
| `NkDescriptorType::NK_STORAGE_TEXTURE` | `NkDescriptorType::NK_DescriptorType_Storage_Texture` | valeur d'énumération |
| `NkDescriptorType::NK_UNIFORM_BUFFER` | `NkDescriptorType::NK_DescriptorType_Uniform_Buffer` | valeur d'énumération |
| `NkDescriptorType::NK_UNIFORM_BUFFER_DYNAMIC` | `NkDescriptorType::NK_DescriptorType_Uniform_Buffer_Dynamic` | valeur d'énumération |
| `NkDX11DescSet::Slot::Kind::Buffer` | `NkDX11DescSet::Slot::Kind::NK_Slot_Buffer` | valeur d'énumération |
| `NkDX11DescSet::Slot::Kind::None` | `NkDX11DescSet::Slot::Kind::NK_Slot_None` | valeur d'énumération |
| `NkDX11DescSet::Slot::Kind::Sampler` | `NkDX11DescSet::Slot::Kind::NK_Slot_Sampler` | valeur d'énumération |
| `NkDX11DescSet::Slot::Kind::Texture` | `NkDX11DescSet::Slot::Kind::NK_Slot_Texture` | valeur d'énumération |
| `NkDX11DescSet::Slot::Kind::TextureAndSampler` | `NkDX11DescSet::Slot::Kind::NK_Slot_Texture_And_Sampler` | valeur d'énumération |
| `NkFillMode::NK_POINT` | `NkFillMode::NK_FillMode_Point` | valeur d'énumération |
| `NkFillMode::NK_SOLID` | `NkFillMode::NK_FillMode_Solid` | valeur d'énumération |
| `NkFillMode::NK_WIREFRAME` | `NkFillMode::NK_FillMode_Wireframe` | valeur d'énumération |
| `NkFilter::NK_CUBIC` | `NkFilter::NK_Filter_Cubic` | valeur d'énumération |
| `NkFilter::NK_LINEAR` | `NkFilter::NK_Filter_Linear` | valeur d'énumération |
| `NkFilter::NK_NEAREST` | `NkFilter::NK_Filter_Nearest` | valeur d'énumération |
| `NkFrontFace::NK_CCW` | `NkFrontFace::NK_FrontFace_CCW` | valeur d'énumération |
| `NkFrontFace::NK_CW` | `NkFrontFace::NK_FrontFace_CW` | valeur d'énumération |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_DEBUG` | `NkGLContextFlags::NK_GLContextFlags_Debug` | valeur d'énumération |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_FORWARD_COMPAT` | `NkGLContextFlags::NK_GLContextFlags_Forward_Compat` | valeur d'énumération |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_NO_ERROR` | `NkGLContextFlags::NK_GLContextFlags_No_Error` | valeur d'énumération |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_NONE` | `NkGLContextFlags::NK_GLContextFlags_None` | valeur d'énumération |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_ROBUST_ACCESS` | `NkGLContextFlags::NK_GLContextFlags_Robust_Access` | valeur d'énumération |
| `NkGLProfile::NK_GL_PROFILE_COMPATIBILITY` | `NkGLProfile::NK_GLProfile_Compatibility` | valeur d'énumération |
| `NkGLProfile::NK_GL_PROFILE_CORE` | `NkGLProfile::NK_GLProfile_Core` | valeur d'énumération |
| `NkGLProfile::NK_GL_PROFILE_ES` | `NkGLProfile::NK_GLProfile_ES` | valeur d'énumération |
| `NkGLSwapInterval::NK_GL_SWAP_ADAPTIVE_VSYNC` | `NkGLSwapInterval::NK_GLSwapInterval_Adaptive_VSync` | valeur d'énumération |
| `NkGLSwapInterval::NK_GL_SWAP_IMMEDIATE` | `NkGLSwapInterval::NK_GLSwapInterval_Immediate` | valeur d'énumération |
| `NkGLSwapInterval::NK_GL_SWAP_VSYNC` | `NkGLSwapInterval::NK_GLSwapInterval_VSync` | valeur d'énumération |
| `NkGPUFormat::NK_A2B10G10R10_UNORM` | `NkGPUFormat::NK_GPUFormat_A2B10G10R10_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_ASTC_4X4_SRGB` | `NkGPUFormat::NK_GPUFormat_ASTC_4_X4_SRGB` | valeur d'énumération |
| `NkGPUFormat::NK_ASTC_4X4_UNORM` | `NkGPUFormat::NK_GPUFormat_ASTC_4_X4_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_BC1_RGB_SRGB` | `NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB` | valeur d'énumération |
| `NkGPUFormat::NK_BC1_RGB_UNORM` | `NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_BC3_SRGB` | `NkGPUFormat::NK_GPUFormat_BC3_SRGB` | valeur d'énumération |
| `NkGPUFormat::NK_BC3_UNORM` | `NkGPUFormat::NK_GPUFormat_BC3_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_BC5_SNORM` | `NkGPUFormat::NK_GPUFormat_BC5_Snorm` | valeur d'énumération |
| `NkGPUFormat::NK_BC5_UNORM` | `NkGPUFormat::NK_GPUFormat_BC5_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_BC7_SRGB` | `NkGPUFormat::NK_GPUFormat_BC7_SRGB` | valeur d'énumération |
| `NkGPUFormat::NK_BC7_UNORM` | `NkGPUFormat::NK_GPUFormat_BC7_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_BGRA8_SRGB` | `NkGPUFormat::NK_GPUFormat_BGRA8_SRGB` | valeur d'énumération |
| `NkGPUFormat::NK_BGRA8_UNORM` | `NkGPUFormat::NK_GPUFormat_BGRA8_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_COUNT` | `NkGPUFormat::NK_GPUFormat_Count` | valeur d'énumération |
| `NkGPUFormat::NK_D16_UNORM` | `NkGPUFormat::NK_GPUFormat_D16_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_D24_UNORM_S8_UINT` | `NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_D32_FLOAT` | `NkGPUFormat::NK_GPUFormat_D32_Float` | valeur d'énumération |
| `NkGPUFormat::NK_D32_FLOAT_S8_UINT` | `NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_ETC2_RGB_UNORM` | `NkGPUFormat::NK_GPUFormat_ETC2_RGB_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_ETC2_RGBA_UNORM` | `NkGPUFormat::NK_GPUFormat_ETC2_RGBA_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_R11G11B10_FLOAT` | `NkGPUFormat::NK_GPUFormat_R11G11B10_Float` | valeur d'énumération |
| `NkGPUFormat::NK_R16_FLOAT` | `NkGPUFormat::NK_GPUFormat_R16_Float` | valeur d'énumération |
| `NkGPUFormat::NK_R16_SINT` | `NkGPUFormat::NK_GPUFormat_R16_Sint` | valeur d'énumération |
| `NkGPUFormat::NK_R16_UINT` | `NkGPUFormat::NK_GPUFormat_R16_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_R32_FLOAT` | `NkGPUFormat::NK_GPUFormat_R32_Float` | valeur d'énumération |
| `NkGPUFormat::NK_R32_SINT` | `NkGPUFormat::NK_GPUFormat_R32_Sint` | valeur d'énumération |
| `NkGPUFormat::NK_R32_UINT` | `NkGPUFormat::NK_GPUFormat_R32_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_R8_SINT` | `NkGPUFormat::NK_GPUFormat_R8_Sint` | valeur d'énumération |
| `NkGPUFormat::NK_R8_SNORM` | `NkGPUFormat::NK_GPUFormat_R8_Snorm` | valeur d'énumération |
| `NkGPUFormat::NK_R8_UINT` | `NkGPUFormat::NK_GPUFormat_R8_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_R8_UNORM` | `NkGPUFormat::NK_GPUFormat_R8_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_R8G8B8A8_UNORM_PACKED` | `NkGPUFormat::NK_GPUFormat_R8G8B8A8_Unorm_Packed` | valeur d'énumération |
| `NkGPUFormat::NK_RG16_FLOAT` | `NkGPUFormat::NK_GPUFormat_RG16_Float` | valeur d'énumération |
| `NkGPUFormat::NK_RG16_UINT` | `NkGPUFormat::NK_GPUFormat_RG16_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_RG32_FLOAT` | `NkGPUFormat::NK_GPUFormat_RG32_Float` | valeur d'énumération |
| `NkGPUFormat::NK_RG32_SINT` | `NkGPUFormat::NK_GPUFormat_RG32_Sint` | valeur d'énumération |
| `NkGPUFormat::NK_RG32_UINT` | `NkGPUFormat::NK_GPUFormat_RG32_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_RG8_SNORM` | `NkGPUFormat::NK_GPUFormat_RG8_Snorm` | valeur d'énumération |
| `NkGPUFormat::NK_RG8_UNORM` | `NkGPUFormat::NK_GPUFormat_RG8_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_RGB32_FLOAT` | `NkGPUFormat::NK_GPUFormat_RGB32_Float` | valeur d'énumération |
| `NkGPUFormat::NK_RGB32_UINT` | `NkGPUFormat::NK_GPUFormat_RGB32_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_RGB8_UNORM` | `NkGPUFormat::NK_GPUFormat_RGB8_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_RGBA16_FLOAT` | `NkGPUFormat::NK_GPUFormat_RGBA16_Float` | valeur d'énumération |
| `NkGPUFormat::NK_RGBA16_UINT` | `NkGPUFormat::NK_GPUFormat_RGBA16_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_RGBA32_FLOAT` | `NkGPUFormat::NK_GPUFormat_RGBA32_Float` | valeur d'énumération |
| `NkGPUFormat::NK_RGBA32_SINT` | `NkGPUFormat::NK_GPUFormat_RGBA32_Sint` | valeur d'énumération |
| `NkGPUFormat::NK_RGBA32_UINT` | `NkGPUFormat::NK_GPUFormat_RGBA32_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_RGBA8_SINT` | `NkGPUFormat::NK_GPUFormat_RGBA8_Sint` | valeur d'énumération |
| `NkGPUFormat::NK_RGBA8_SNORM` | `NkGPUFormat::NK_GPUFormat_RGBA8_Snorm` | valeur d'énumération |
| `NkGPUFormat::NK_RGBA8_SRGB` | `NkGPUFormat::NK_GPUFormat_RGBA8_SRGB` | valeur d'énumération |
| `NkGPUFormat::NK_RGBA8_UINT` | `NkGPUFormat::NK_GPUFormat_RGBA8_Uint` | valeur d'énumération |
| `NkGPUFormat::NK_RGBA8_UNORM` | `NkGPUFormat::NK_GPUFormat_RGBA8_Unorm` | valeur d'énumération |
| `NkGPUFormat::NK_UNDEFINED` | `NkGPUFormat::NK_GPUFormat_Undefined` | valeur d'énumération |
| `NkGpuPreference::NK_DEFAULT` | `NkGpuPreference::NK_GpuPreference_Default` | valeur d'énumération |
| `NkGpuPreference::NK_HIGH_PERFORMANCE` | `NkGpuPreference::NK_GpuPreference_High_Performance` | valeur d'énumération |
| `NkGpuPreference::NK_LOW_POWER` | `NkGpuPreference::NK_GpuPreference_Low_Power` | valeur d'énumération |
| `NkGpuVendor::NK_AMD` | `NkGpuVendor::NK_GpuVendor_Amd` | valeur d'énumération |
| `NkGpuVendor::NK_ANY` | `NkGpuVendor::NK_GpuVendor_Any` | valeur d'énumération |
| `NkGpuVendor::NK_APPLE` | `NkGpuVendor::NK_GpuVendor_Apple` | valeur d'énumération |
| `NkGpuVendor::NK_ARM` | `NkGpuVendor::NK_GpuVendor_ARM` | valeur d'énumération |
| `NkGpuVendor::NK_INTEL` | `NkGpuVendor::NK_GpuVendor_Intel` | valeur d'énumération |
| `NkGpuVendor::NK_MICROSOFT` | `NkGpuVendor::NK_GpuVendor_Microsoft` | valeur d'énumération |
| `NkGpuVendor::NK_NVIDIA` | `NkGpuVendor::NK_GpuVendor_Nvidia` | valeur d'énumération |
| `NkGpuVendor::NK_QUALCOMM` | `NkGpuVendor::NK_GpuVendor_Qualcomm` | valeur d'énumération |
| `NkIDevice::NkErreurPeripherique::NK_AUCUNE` | `NkIDevice::NkDeviceError::NK_DeviceError_None` | valeur d'énumération |
| `NkIDevice::NkErreurPeripherique::NK_MEMOIRE_EPUISEE` | `NkIDevice::NkDeviceError::NK_DeviceError_Out_Of_Memory` | valeur d'énumération |
| `NkIDevice::NkErreurPeripherique::NK_PERIPHERIQUE_PERDU` | `NkIDevice::NkDeviceError::NK_DeviceError_Device_Lost` | valeur d'énumération |
| `NkIDevice::NkErreurPeripherique::NK_SOUMISSION_REFUSEE` | `NkIDevice::NkDeviceError::NK_DeviceError_Submit_Refused` | valeur d'énumération |
| `NkIndexFormat::NK_UINT16` | `NkIndexFormat::NK_IndexFormat_Uint16` | valeur d'énumération |
| `NkIndexFormat::NK_UINT32` | `NkIndexFormat::NK_IndexFormat_Uint32` | valeur d'énumération |
| `NkLoadOp::NK_CLEAR` | `NkLoadOp::NK_LoadOp_Clear` | valeur d'énumération |
| `NkLoadOp::NK_DONT_CARE` | `NkLoadOp::NK_LoadOp_Dont_Care` | valeur d'énumération |
| `NkLoadOp::NK_LOAD` | `NkLoadOp::NK_LoadOp_Load` | valeur d'énumération |
| `NkMipFilter::NK_LINEAR` | `NkMipFilter::NK_MipFilter_Linear` | valeur d'énumération |
| `NkMipFilter::NK_NEAREST` | `NkMipFilter::NK_MipFilter_Nearest` | valeur d'énumération |
| `NkMipFilter::NK_NONE` | `NkMipFilter::NK_MipFilter_None` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_DEFAULT` | `NkPFDFlags::NK_PFDFlags_Default` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_DEFAULT_SINGLE` | `NkPFDFlags::NK_PFDFlags_Default_Single` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_DOUBLE_BUFFER` | `NkPFDFlags::NK_PFDFlags_Double_Buffer` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_DRAW_TO_BITMAP` | `NkPFDFlags::NK_PFDFlags_Draw_To_Bitmap` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_DRAW_TO_WINDOW` | `NkPFDFlags::NK_PFDFlags_Draw_To_Window` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_STEREO` | `NkPFDFlags::NK_PFDFlags_Stereo` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_SUPPORT_OPENGL` | `NkPFDFlags::NK_PFDFlags_Support_OpenGL` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_SWAP_COPY` | `NkPFDFlags::NK_PFDFlags_Swap_Copy` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_SWAP_EXCHANGE` | `NkPFDFlags::NK_PFDFlags_Swap_Exchange` | valeur d'énumération |
| `NkPFDPixelType::NK_PFD_PIXEL_COLOR_INDEX` | `NkPFDPixelType::NK_PFDPixelType_Color_Index` | valeur d'énumération |
| `NkPFDPixelType::NK_PFD_PIXEL_RGBA` | `NkPFDPixelType::NK_PFDPixelType_RGBA` | valeur d'énumération |
| `NkPipelineStage::NK_ALL_COMMANDS` | `NkPipelineStage::NK_PipelineStage_All_Commands` | valeur d'énumération |
| `NkPipelineStage::NK_ALL_GRAPHICS` | `NkPipelineStage::NK_PipelineStage_All_Graphics` | valeur d'énumération |
| `NkPipelineStage::NK_BOTTOM_OF_PIPE` | `NkPipelineStage::NK_PipelineStage_Bottom_Of_Pipe` | valeur d'énumération |
| `NkPipelineStage::NK_COLOR_ATTACHMENT` | `NkPipelineStage::NK_PipelineStage_Color_Attachment` | valeur d'énumération |
| `NkPipelineStage::NK_COMPUTE_SHADER` | `NkPipelineStage::NK_PipelineStage_Compute_Shader` | valeur d'énumération |
| `NkPipelineStage::NK_EARLY_FRAGMENT` | `NkPipelineStage::NK_PipelineStage_Early_Fragment` | valeur d'énumération |
| `NkPipelineStage::NK_FRAGMENT_SHADER` | `NkPipelineStage::NK_PipelineStage_Fragment_Shader` | valeur d'énumération |
| `NkPipelineStage::NK_LATE_FRAGMENT` | `NkPipelineStage::NK_PipelineStage_Late_Fragment` | valeur d'énumération |
| `NkPipelineStage::NK_NONE` | `NkPipelineStage::NK_PipelineStage_None` | valeur d'énumération |
| `NkPipelineStage::NK_TOP_OF_PIPE` | `NkPipelineStage::NK_PipelineStage_Top_Of_Pipe` | valeur d'énumération |
| `NkPipelineStage::NK_TRANSFER` | `NkPipelineStage::NK_PipelineStage_Transfer` | valeur d'énumération |
| `NkPipelineStage::NK_VERTEX_INPUT` | `NkPipelineStage::NK_PipelineStage_Vertex_Input` | valeur d'énumération |
| `NkPipelineStage::NK_VERTEX_SHADER` | `NkPipelineStage::NK_PipelineStage_Vertex_Shader` | valeur d'énumération |
| `NkPrimitiveTopology::NK_LINE_LIST` | `NkPrimitiveTopology::NK_PrimitiveTopology_Line_List` | valeur d'énumération |
| `NkPrimitiveTopology::NK_LINE_STRIP` | `NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip` | valeur d'énumération |
| `NkPrimitiveTopology::NK_PATCH_LIST` | `NkPrimitiveTopology::NK_PrimitiveTopology_Patch_List` | valeur d'énumération |
| `NkPrimitiveTopology::NK_POINT_LIST` | `NkPrimitiveTopology::NK_PrimitiveTopology_Point_List` | valeur d'énumération |
| `NkPrimitiveTopology::NK_TRIANGLE_FAN` | `NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Fan` | valeur d'énumération |
| `NkPrimitiveTopology::NK_TRIANGLE_LIST` | `NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List` | valeur d'énumération |
| `NkPrimitiveTopology::NK_TRIANGLE_STRIP` | `NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Strip` | valeur d'énumération |
| `NkQueueType::NK_COMPUTE` | `NkQueueType::NK_QueueType_Compute` | valeur d'énumération |
| `NkQueueType::NK_GRAPHICS` | `NkQueueType::NK_QueueType_Graphics` | valeur d'énumération |
| `NkQueueType::NK_PRESENT` | `NkQueueType::NK_QueueType_Present` | valeur d'énumération |
| `NkQueueType::NK_TRANSFER` | `NkQueueType::NK_QueueType_Transfer` | valeur d'énumération |
| `NkResourceState::NK_COMMON` | `NkResourceState::NK_ResourceState_Common` | valeur d'énumération |
| `NkResourceState::NK_DEPTH_READ` | `NkResourceState::NK_ResourceState_Depth_Read` | valeur d'énumération |
| `NkResourceState::NK_DEPTH_WRITE` | `NkResourceState::NK_ResourceState_Depth_Write` | valeur d'énumération |
| `NkResourceState::NK_INDEX_BUFFER` | `NkResourceState::NK_ResourceState_Index_Buffer` | valeur d'énumération |
| `NkResourceState::NK_INDIRECT_ARG` | `NkResourceState::NK_ResourceState_Indirect_Arg` | valeur d'énumération |
| `NkResourceState::NK_PRESENT` | `NkResourceState::NK_ResourceState_Present` | valeur d'énumération |
| `NkResourceState::NK_RENDER_TARGET` | `NkResourceState::NK_ResourceState_Render_Target` | valeur d'énumération |
| `NkResourceState::NK_SHADER_READ` | `NkResourceState::NK_ResourceState_Shader_Read` | valeur d'énumération |
| `NkResourceState::NK_SHADER_WRITE` | `NkResourceState::NK_ResourceState_Shader_Write` | valeur d'énumération |
| `NkResourceState::NK_TRANSFER_DST` | `NkResourceState::NK_ResourceState_Transfer_Dst` | valeur d'énumération |
| `NkResourceState::NK_TRANSFER_SRC` | `NkResourceState::NK_ResourceState_Transfer_Src` | valeur d'énumération |
| `NkResourceState::NK_UNDEFINED` | `NkResourceState::NK_ResourceState_Undefined` | valeur d'énumération |
| `NkResourceState::NK_UNIFORM_BUFFER` | `NkResourceState::NK_ResourceState_Uniform_Buffer` | valeur d'énumération |
| `NkResourceState::NK_UNORDERED_ACCESS` | `NkResourceState::NK_ResourceState_Unordered_Access` | valeur d'énumération |
| `NkResourceState::NK_VERTEX_BUFFER` | `NkResourceState::NK_ResourceState_Vertex_Buffer` | valeur d'énumération |
| `NkResourceUsage::NK_DEFAULT` | `NkResourceUsage::NK_ResourceUsage_Default` | valeur d'énumération |
| `NkResourceUsage::NK_IMMUTABLE` | `NkResourceUsage::NK_ResourceUsage_Immutable` | valeur d'énumération |
| `NkResourceUsage::NK_READBACK` | `NkResourceUsage::NK_ResourceUsage_Readback` | valeur d'énumération |
| `NkResourceUsage::NK_UPLOAD` | `NkResourceUsage::NK_ResourceUsage_Upload` | valeur d'énumération |
| `NkRHIResult::NK_ALREADY_EXISTS` | `NkRHIResult::NK_RHIResult_Already_Exists` | valeur d'énumération |
| `NkRHIResult::NK_DEVICE_LOST` | `NkRHIResult::NK_RHIResult_Device_Lost` | valeur d'énumération |
| `NkRHIResult::NK_INVALID_PARAM` | `NkRHIResult::NK_RHIResult_Invalid_Param` | valeur d'énumération |
| `NkRHIResult::NK_NOT_SUPPORTED` | `NkRHIResult::NK_RHIResult_Not_Supported` | valeur d'énumération |
| `NkRHIResult::NK_OK` | `NkRHIResult::NK_RHIResult_OK` | valeur d'énumération |
| `NkRHIResult::NK_OUT_OF_MEMORY` | `NkRHIResult::NK_RHIResult_Out_Of_Memory` | valeur d'énumération |
| `NkRHIResult::NK_TIMEOUT` | `NkRHIResult::NK_RHIResult_Timeout` | valeur d'énumération |
| `NkRHIResult::NK_UNKNOWN` | `NkRHIResult::NK_RHIResult_Unknown` | valeur d'énumération |
| `NkSampleCount::NK_S1` | `NkSampleCount::NK_SampleCount_S1` | valeur d'énumération |
| `NkSampleCount::NK_S16` | `NkSampleCount::NK_SampleCount_S16` | valeur d'énumération |
| `NkSampleCount::NK_S2` | `NkSampleCount::NK_SampleCount_S2` | valeur d'énumération |
| `NkSampleCount::NK_S32` | `NkSampleCount::NK_SampleCount_S32` | valeur d'énumération |
| `NkSampleCount::NK_S4` | `NkSampleCount::NK_SampleCount_S4` | valeur d'énumération |
| `NkSampleCount::NK_S64` | `NkSampleCount::NK_SampleCount_S64` | valeur d'énumération |
| `NkSampleCount::NK_S8` | `NkSampleCount::NK_SampleCount_S8` | valeur d'énumération |
| `NkStencilOp::NK_DECR_CLAMP` | `NkStencilOp::NK_StencilOp_Decr_Clamp` | valeur d'énumération |
| `NkStencilOp::NK_DECR_WRAP` | `NkStencilOp::NK_StencilOp_Decr_Wrap` | valeur d'énumération |
| `NkStencilOp::NK_INCR_CLAMP` | `NkStencilOp::NK_StencilOp_Incr_Clamp` | valeur d'énumération |
| `NkStencilOp::NK_INCR_WRAP` | `NkStencilOp::NK_StencilOp_Incr_Wrap` | valeur d'énumération |
| `NkStencilOp::NK_INVERT` | `NkStencilOp::NK_StencilOp_Invert` | valeur d'énumération |
| `NkStencilOp::NK_KEEP` | `NkStencilOp::NK_StencilOp_Keep` | valeur d'énumération |
| `NkStencilOp::NK_REPLACE` | `NkStencilOp::NK_StencilOp_Replace` | valeur d'énumération |
| `NkStencilOp::NK_ZERO` | `NkStencilOp::NK_StencilOp_Zero` | valeur d'énumération |
| `NkStoreOp::NK_DONT_CARE` | `NkStoreOp::NK_StoreOp_Dont_Care` | valeur d'énumération |
| `NkStoreOp::NK_RESOLVE` | `NkStoreOp::NK_StoreOp_Resolve` | valeur d'énumération |
| `NkStoreOp::NK_STORE` | `NkStoreOp::NK_StoreOp_Store` | valeur d'énumération |
| `NkSwapchainFormat::NK_SWAPCHAIN_BGRA8_SRGB` | `NkSwapchainFormat::NK_SwapchainFormat_BGRA8_SRGB` | valeur d'énumération |
| `NkSwapchainFormat::NK_SWAPCHAIN_BGRA8_UNORM` | `NkSwapchainFormat::NK_SwapchainFormat_BGRA8_Unorm` | valeur d'énumération |
| `NkSwapchainFormat::NK_SWAPCHAIN_RGB10A2_UNORM` | `NkSwapchainFormat::NK_SwapchainFormat_RGB10_A2_Unorm` | valeur d'énumération |
| `NkSwapchainFormat::NK_SWAPCHAIN_RGBA16F` | `NkSwapchainFormat::NK_SwapchainFormat_RGBA16_F` | valeur d'énumération |
| `NkSwapchainFormat::NK_SWAPCHAIN_RGBA8_SRGB` | `NkSwapchainFormat::NK_SwapchainFormat_RGBA8_SRGB` | valeur d'énumération |
| `NkSwapchainFormat::NK_SWAPCHAIN_RGBA8_UNORM` | `NkSwapchainFormat::NK_SwapchainFormat_RGBA8_Unorm` | valeur d'énumération |
| `NkTextureType::NK_CUBE` | `NkTextureType::NK_TextureType_Cube` | valeur d'énumération |
| `NkTextureType::NK_CUBE_ARRAY` | `NkTextureType::NK_TextureType_Cube_Array` | valeur d'énumération |
| `NkTextureType::NK_TEX1D` | `NkTextureType::NK_TextureType_Tex_1D` | valeur d'énumération |
| `NkTextureType::NK_TEX2D` | `NkTextureType::NK_TextureType_Tex_2D` | valeur d'énumération |
| `NkTextureType::NK_TEX2D_ARRAY` | `NkTextureType::NK_TextureType_Tex_2D_Array` | valeur d'énumération |
| `NkTextureType::NK_TEX3D` | `NkTextureType::NK_TextureType_Tex_3D` | valeur d'énumération |
| `swbridge::AttrSemantic::AUTO` | `swbridge::AttrSemantic::NK_AttrSemantic_Auto` | valeur d'énumération |
| `swbridge::AttrSemantic::COLOR` | `swbridge::AttrSemantic::NK_AttrSemantic_Color` | valeur d'énumération |
| `swbridge::AttrSemantic::GENERIC` | `swbridge::AttrSemantic::NK_AttrSemantic_Generic` | valeur d'énumération |
| `swbridge::AttrSemantic::NORMAL` | `swbridge::AttrSemantic::NK_AttrSemantic_Normal` | valeur d'énumération |
| `swbridge::AttrSemantic::POSITION` | `swbridge::AttrSemantic::NK_AttrSemantic_Position` | valeur d'énumération |
| `swbridge::AttrSemantic::TANGENT` | `swbridge::AttrSemantic::NK_AttrSemantic_Tangent` | valeur d'énumération |
| `swbridge::AttrSemantic::UV` | `swbridge::AttrSemantic::NK_AttrSemantic_UV` | valeur d'énumération |
| `NkGLAppleCreerContexte` | `NkGLAppleCreateContext` | fonction |
| `NkGLAppleDetruire` | `NkGLAppleDestroy` | fonction |
| `NkGLAppleMettreAJour` | `NkGLAppleUpdate` | fonction |
| `NkGLCompat41Refus` | `NkGLCompat41Refused` | fonction |
| `NkGlslBureauVersEs` | `NkGlslDesktopToEs` | fonction |
| `NkGlslEsDepasseLeContexte` | `NkGlslEsExceedsContext` | fonction |
| `NkGlslEsRameneAuContexte` | `NkGlslEsClampToContext` | fonction |
| `NkGlslEstDeBureau` | `NkGlslIsDesktop` | fonction |
| `NkGlslVersionEsPourContexte` | `NkGlslEsVersionForContext` | fonction |
| `NkRhiBancEffacement` | `NkRhiClearBench` | fonction |
| `NkRhiBancErreurs` | `NkRhiErrorBench` | fonction |
| `NkRhiBancLiaisons` | `NkRhiBindingBench` | fonction |
| `NkRhiEffacementMutation` | `NkRhiClearMutation` | fonction |
| `NkRhiGlPerteSimulee` | `NkRhiGlSimulatedLoss` | fonction |
| `NkRhiLiaisonsMutation` | `NkRhiBindingMutation` | fonction |
| `NkRhiObjetsVivants` | `NkRhiLiveObjects` | fonction |
| `NkRhiRetoursLus` | `NkRhiReadbackLogging` | fonction |
| `NkRhiSoumissionMutation` | `NkRhiSubmitMutation` | fonction |
| `NkDirectX11CommandBuffer::LibererVuesEffacement` | `NkDirectX11CommandBuffer::ReleaseClearViews` | méthode |
| `NkDirectX11Device::BancSimulerRetour` | `NkDirectX11Device::BenchSimulateReadback` | méthode |
| `NkDirectX11Device::ChronoLiberer` | `NkDirectX11Device::ChronoRelease` | méthode |
| `NkDirectX11Device::ChronoRecolter` | `NkDirectX11Device::ChronoCollect` | méthode |
| `NkDirectX11Device::Dx11ChronoEcrire` | `NkDirectX11Device::Dx11ChronoWrite` | méthode |
| `NkDirectX11Device::LiaisonsOrphelines` | `NkDirectX11Device::OrphanBindings` | méthode |
| `NkDirectX11Device::NoterLiaisonOrpheline` | `NkDirectX11Device::RecordOrphanBinding` | méthode |
| `NkDirectX11Device::ObjetsVivants` | `NkDirectX11Device::LiveObjects` | méthode |
| `NkDirectX11Device::SonderFond` | `NkDirectX11Device::ProbeBackground` | méthode |
| `NkDirectX11Device::VerifierFramebuffer` | `NkDirectX11Device::CheckFramebuffer` | méthode |
| `NkDirectX11Device::VerifierJeu` | `NkDirectX11Device::CheckSet` | méthode |
| `NkDirectX11Device::VerifierRetrait` | `NkDirectX11Device::CheckRemoval` | méthode |
| `NkDirectX12Device::BancSimulerRetour` | `NkDirectX12Device::BenchSimulateReadback` | méthode |
| `NkDirectX12Device::CbvBufferLie` | `NkDirectX12Device::CbvBoundBuffer` | méthode |
| `NkDirectX12Device::ChronoRecolter` | `NkDirectX12Device::ChronoCollect` | méthode |
| `NkDirectX12Device::Dx12ChronoEcrire` | `NkDirectX12Device::Dx12ChronoWrite` | méthode |
| `NkDirectX12Device::Dx12ChronoResoudre` | `NkDirectX12Device::Dx12ChronoResolve` | méthode |
| `NkDirectX12Device::EmplacementEffacementCPU` | `NkDirectX12Device::ClearSlotCPU` | méthode |
| `NkDirectX12Device::FramebufferUtilisable` | `NkDirectX12Device::FramebufferUsable` | méthode |
| `NkDirectX12Device::LiaisonOrpheline` | `NkDirectX12Device::OrphanBinding` | méthode |
| `NkDirectX12Device::LiaisonsOrphelines` | `NkDirectX12Device::OrphanBindings` | méthode |
| `NkDirectX12Device::ObjetsVivants` | `NkDirectX12Device::LiveObjects` | méthode |
| `NkDirectX12Device::SrvBufferLie` | `NkDirectX12Device::SrvBoundBuffer` | méthode |
| `NkDirectX12Device::SrvTextureLiee` | `NkDirectX12Device::SrvBoundTexture` | méthode |
| `NkDirectX12Device::UavBufferLie` | `NkDirectX12Device::UavBoundBuffer` | méthode |
| `NkDirectX12Device::UavTextureLiee` | `NkDirectX12Device::UavBoundTexture` | méthode |
| `NkDirectX12Device::VerifierRetrait` | `NkDirectX12Device::CheckRemoval` | méthode |
| `NkIDevice::GetErreurPeripherique` | `NkIDevice::GetDeviceError` | méthode |
| `NkIDevice::GetErreurPeripheriqueTexte` | `NkIDevice::GetDeviceErrorText` | méthode |
| `NkIDevice::NomErreurPeripherique` | `NkIDevice::DeviceErrorName` | méthode |
| `NkIDevice::NoterErreurPeripherique` | `NkIDevice::RecordDeviceError` | méthode |
| `NkVulkanDevice::AdresseTamponRT` | `NkVulkanDevice::BufferAddressRT` | méthode |
| `NkVulkanDevice::BancSimulerRetour` | `NkVulkanDevice::BenchSimulateReadback` | méthode |
| `NkVulkanDevice::CarteAExtensionsRT` | `NkVulkanDevice::AdapterHasRTExtensions` | méthode |
| `NkVulkanDevice::ChargerFonctionsRT` | `NkVulkanDevice::LoadRTFunctions` | méthode |
| `NkVulkanDevice::ChronoRecolter` | `NkVulkanDevice::ChronoCollect` | méthode |
| `NkVulkanDevice::ConstruireAS` | `NkVulkanDevice::BuildAS` | méthode |
| `NkVulkanDevice::CreerTamponRT` | `NkVulkanDevice::CreateBufferRT` | méthode |
| `NkVulkanDevice::DetruireAccels` | `NkVulkanDevice::DestroyAccels` | méthode |
| `NkVulkanDevice::DetruireTamponRT` | `NkVulkanDevice::DestroyBufferRT` | méthode |
| `NkVulkanDevice::EnvoisDifferesRecolter` | `NkVulkanDevice::CollectDeferredSubmits` | méthode |
| `NkVulkanDevice::FramebufferUtilisable` | `NkVulkanDevice::FramebufferUsable` | méthode |
| `NkVulkanDevice::JeuUtilisable` | `NkVulkanDevice::SetUsable` | méthode |
| `NkVulkanDevice::LiaisonsOrphelines` | `NkVulkanDevice::OrphanBindings` | méthode |
| `NkVulkanDevice::ObjetsVivants` | `NkVulkanDevice::LiveObjects` | méthode |
| `NkVulkanDevice::OuvrirDescPool` | `NkVulkanDevice::OpenDescPool` | méthode |
| `NkVulkanDevice::RetourLu` | `NkVulkanDevice::ReadbackRead` | méthode |
| `NkVulkanDevice::VariantePipelineEchantillons` | `NkVulkanDevice::PipelineSampleVariant` | méthode |
| `NkVulkanDevice::VerifierResultat` | `NkVulkanDevice::CheckResult` | méthode |
| `NkBlasDesc::strideOctets` | `NkBlasDesc::strideBytes` | champ |
| `NkDirectX11CommandBuffer::mNbVuesEffacement` | `NkDirectX11CommandBuffer::mClearViewCount` | champ |
| `NkDirectX11CommandBuffer::mVuesEffacement` | `NkDirectX11CommandBuffer::mClearViews` | champ |
| `NkDirectX11Device::mChronoCree` | `NkDirectX11Device::mChronoCreated` | champ |
| `NkDirectX11Device::mChronoDebuts` | `NkDirectX11Device::mChronoBegins` | champ |
| `NkDirectX11Device::mChronoEtat` | `NkDirectX11Device::mChronoState` | champ |
| `NkDirectX11Device::mChronoFins` | `NkDirectX11Device::mChronoEnds` | champ |
| `NkDirectX11Device::mChronoPerdues` | `NkDirectX11Device::mChronoLost` | champ |
| `NkDirectX11Device::mChronoRequetes` | `NkDirectX11Device::mChronoQueries` | champ |
| `NkDirectX11Device::mLiaisonsOrphelines` | `NkDirectX11Device::mOrphanBindings` | champ |
| `NkDirectX12CommandBuffer::mChronoMasque` | `NkDirectX12CommandBuffer::mChronoMask` | champ |
| `NkDirectX12CommandBuffer::mChronoTranche` | `NkDirectX12CommandBuffer::mChronoSlice` | champ |
| `NkDirectX12CommandBuffer::mPasseRejetee` | `NkDirectX12CommandBuffer::mPassRejected` | champ |
| `NkDirectX12Device::mChronoArme` | `NkDirectX12Device::mChronoArmed` | champ |
| `NkDirectX12Device::mChronoDebuts` | `NkDirectX12Device::mChronoBegins` | champ |
| `NkDirectX12Device::mChronoFins` | `NkDirectX12Device::mChronoEnds` | champ |
| `NkDirectX12Device::mChronoRelecture` | `NkDirectX12Device::mChronoReadback` | champ |
| `NkDirectX12Device::mChronoResolus` | `NkDirectX12Device::mChronoResolved` | champ |
| `NkDirectX12Device::mChronoTas` | `NkDirectX12Device::mChronoHeap` | champ |
| `NkDirectX12Device::mEffacementIdx` | `NkDirectX12Device::mClearIdx` | champ |
| `NkDirectX12Device::mLiaisonsOrphelines` | `NkDirectX12Device::mOrphanBindings` | champ |
| `NkIDevice::mErreurPeripherique` | `NkIDevice::mDeviceError` | champ |
| `NkIDevice::mErreurPeripheriqueTexte` | `NkIDevice::mDeviceErrorText` | champ |
| `NkOpenGLDevice::mTsAbsentDit` | `NkOpenGLDevice::mTsMissingReported` | champ |
| `NkVkDescSet::Lien::cle` | `NkVkDescSet::Link::key` | champ |
| `NkVkDescSet::liens` | `NkVkDescSet::links` | champ |
| `NkVkDescSet::nLiens` | `NkVkDescSet::nLinks` | champ |
| `NkVkDescSet::orphelin` | `NkVkDescSet::orphan` | champ |
| `NkVkFramebuffer::orphelin` | `NkVkFramebuffer::orphan` | champ |
| `NkVkPipeline::variantes` | `NkVkPipeline::variants` | champ |
| `NkVulkanCommandBuffer::mJeuxRejetes` | `NkVulkanCommandBuffer::mRejectedSets` | champ |
| `NkVulkanCommandBuffer::mPasseEchantillons` | `NkVulkanCommandBuffer::mPassSamples` | champ |
| `NkVulkanCommandBuffer::mPasseRejetee` | `NkVulkanCommandBuffer::mPassRejected` | champ |
| `NkVulkanDevice::mChronoDebuts` | `NkVulkanDevice::mChronoBegins` | champ |
| `NkVulkanDevice::mChronoFins` | `NkVulkanDevice::mChronoEnds` | champ |
| `NkVulkanDevice::mChronoPeriodeNs` | `NkVulkanDevice::mChronoPeriodNs` | champ |
| `NkVulkanDevice::mChronoRemis` | `NkVulkanDevice::mChronoSubmitted` | champ |
| `NkVulkanDevice::mEnvoisDifferes` | `NkVulkanDevice::mDeferredSubmits` | champ |
| `NkVulkanDevice::mEnvoisMutex` | `NkVulkanDevice::mSubmitsMutex` | champ |
| `NkVulkanDevice::mLiaisonsOrphelines` | `NkVulkanDevice::mOrphanBindings` | champ |
| `NkVulkanDevice::mNbRetoursLus` | `NkVulkanDevice::mReadbackCount` | champ |
| `NkVulkanDevice::mRetoursLus` | `NkVulkanDevice::mReadbacks` | champ |
| `NkVulkanDevice::mRtActif` | `NkVulkanDevice::mRtActive` | champ |
| `NkVulkanDevice::mTransitsLibres` | `NkVulkanDevice::mFreeTransits` | champ |
| `NkVulkanDevice::mTransitsLibresOctets` | `NkVulkanDevice::mFreeTransitsBytes` | champ |
| `NkVulkanDevice::mVkAdresseAS` | `NkVulkanDevice::mVkASAddress` | champ |
| `NkVulkanDevice::mVkAdresseTampon` | `NkVulkanDevice::mVkBufferAddress` | champ |
| `NkVulkanDevice::mVkCmdConstruireAS` | `NkVulkanDevice::mVkCmdBuildAS` | champ |
| `NkVulkanDevice::mVkTaillesAS` | `NkVulkanDevice::mVkASSizes` | champ |
| `NkVulkanDevice::NkVkAccel::adresse` | `NkVulkanDevice::NkVkAccel::address` | champ |
| `NkVulkanDevice::NkVkAccel::haut` | `NkVulkanDevice::NkVkAccel::top` | champ |
| `NkVulkanDevice::NkVkAccel::taille` | `NkVulkanDevice::NkVkAccel::size` | champ |
| `NkVulkanDevice::NkVkEnvoiDiffere::taille` | `NkVulkanDevice::NkVkDeferredSubmit::size` | champ |
| `NkVulkanDevice::NkVkTransitLibre::taille` | `NkVulkanDevice::NkVkFreeTransit::size` | champ |
| `swtrace::BVH::tris` | `swtrace::BVH::triangles` | champ |
| `kNkRhiLiaisonsJournalMax` | `kNkRhiBindingLogMax` | variable |
| `NkDirectX11CommandBuffer::kVuesEffacementMax` | `NkDirectX11CommandBuffer::kMaxClearViews` | variable |
| `NkDirectX11Device::kNkDx11ChronoAnneau` | `NkDirectX11Device::kNkDx11ChronoRing` | variable |
| `NkDirectX12Device::kNkDx12ChronoAnneau` | `NkDirectX12Device::kNkDx12ChronoRing` | variable |
| `NkOpenGLDevice::GLDescSet::kMaxLiaisons` | `NkOpenGLDevice::GLDescSet::kMaxBindings` | variable |
| `NkVkDescSet::kMaxLiens` | `NkVkDescSet::kMaxLinks` | variable |
| `NkVulkanDevice::kNkVkChronoAnneau` | `NkVulkanDevice::kNkVkChronoRing` | variable |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKRHI/src/NKRHI/Core/NkLiaisonsOrphelines.h` | `Kernel/Runtime/NKRHI/src/NKRHI/Core/NkOrphanBindings.h` |
| `Kernel/Runtime/NKRHI/src/NKRHI/Opengl/NkOpenglContexteApple.h` | `Kernel/Runtime/NKRHI/src/NKRHI/Opengl/NkOpenglAppleContext.h` |
| `Kernel/Runtime/NKRHI/src/NKRHI/Tools/NkBancAccel.h` | `Kernel/Runtime/NKRHI/src/NKRHI/Tools/NkAccelBench.h` |
| `Kernel/Runtime/NKRHI/src/NKRHI/Tools/NkBancLiaisons.h` | `Kernel/Runtime/NKRHI/src/NKRHI/Tools/NkBindingBench.h` |
