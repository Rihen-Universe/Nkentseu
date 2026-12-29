---
titre: Migrating NKPlatform: former and new names
resume: The former names of NKPlatform and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkplatform
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `platform::CacheInfo` | `platform::NkCacheInfo` | struct |
| `platform::CPUFeatures` | `platform::NkCPUFeatures` | struct |
| `platform::CPUTopology` | `platform::NkCPUTopology` | struct |
| `platform::ExtendedFeatures` | `platform::NkExtendedFeatures` | struct |
| `platform::PlatformCapabilities` | `platform::NkPlatformCapabilities` | struct |
| `platform::PlatformConfig` | `platform::NkPlatformConfig` | struct |
| `platform::SIMDFeatures` | `platform::NkSIMDFeatures` | struct |
| `graphics::NkGPUType::NK_DISCRETE` | `graphics::NkGPUType::NK_GPUType_Discrete` | enum value |
| `graphics::NkGPUType::NK_INTEGRATED` | `graphics::NkGPUType::NK_GPUType_Integrated` | enum value |
| `graphics::NkGPUType::NK_SOFTWARE` | `graphics::NkGPUType::NK_GPUType_Software` | enum value |
| `graphics::NkGPUType::NK_UNKNOWN` | `graphics::NkGPUType::NK_GPUType_Unknown` | enum value |
| `graphics::NkGPUType::NK_VIRTUAL` | `graphics::NkGPUType::NK_GPUType_Virtual` | enum value |
| `graphics::NkGPUVendor::NK_AMD` | `graphics::NkGPUVendor::NK_GPUVendor_Amd` | enum value |
| `graphics::NkGPUVendor::NK_APPLE` | `graphics::NkGPUVendor::NK_GPUVendor_Apple` | enum value |
| `graphics::NkGPUVendor::NK_ARM` | `graphics::NkGPUVendor::NK_GPUVendor_ARM` | enum value |
| `graphics::NkGPUVendor::NK_BROADCOM` | `graphics::NkGPUVendor::NK_GPUVendor_Broadcom` | enum value |
| `graphics::NkGPUVendor::NK_IMGTEC` | `graphics::NkGPUVendor::NK_GPUVendor_Imgtec` | enum value |
| `graphics::NkGPUVendor::NK_INTEL` | `graphics::NkGPUVendor::NK_GPUVendor_Intel` | enum value |
| `graphics::NkGPUVendor::NK_MICROSOFT` | `graphics::NkGPUVendor::NK_GPUVendor_Microsoft` | enum value |
| `graphics::NkGPUVendor::NK_NVIDIA` | `graphics::NkGPUVendor::NK_GPUVendor_Nvidia` | enum value |
| `graphics::NkGPUVendor::NK_QUALCOMM` | `graphics::NkGPUVendor::NK_GPUVendor_Qualcomm` | enum value |
| `graphics::NkGPUVendor::NK_UNKNOWN` | `graphics::NkGPUVendor::NK_GPUVendor_Unknown` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_AUTO` | `graphics::NkGraphicsApi::NK_GraphicsApi_Auto` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_DX11` | `graphics::NkGraphicsApi::NK_GraphicsApi_DX11` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_DX12` | `graphics::NkGraphicsApi::NK_GraphicsApi_DX12` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_GNM` | `graphics::NkGraphicsApi::NK_GraphicsApi_Gnm` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_MAX` | `graphics::NkGraphicsApi::NK_GraphicsApi_Max` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_METAL` | `graphics::NkGraphicsApi::NK_GraphicsApi_Metal` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_NONE` | `graphics::NkGraphicsApi::NK_GraphicsApi_None` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_NVN` | `graphics::NkGraphicsApi::NK_GraphicsApi_Nvn` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_OPENGL` | `graphics::NkGraphicsApi::NK_GraphicsApi_OpenGL` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_OPENGLES` | `graphics::NkGraphicsApi::NK_GraphicsApi_OpenGLES` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_SOFTWARE` | `graphics::NkGraphicsApi::NK_GraphicsApi_Software` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_VULKAN` | `graphics::NkGraphicsApi::NK_GraphicsApi_Vulkan` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_WEBGL` | `graphics::NkGraphicsApi::NK_GraphicsApi_WebGL` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_WEBGL2` | `graphics::NkGraphicsApi::NK_GraphicsApi_WebGL2` | enum value |
| `graphics::NkGraphicsApi::NK_GFX_API_WEBGPU` | `graphics::NkGraphicsApi::NK_GraphicsApi_WebGPU` | enum value |
| `platform::NkEndianness::NK_BIG` | `platform::NkEndianness::NK_Endianness_Big` | enum value |
| `platform::NkEndianness::NK_LITTLE` | `platform::NkEndianness::NK_Endianness_Little` | enum value |
| `platform::NkEndianness::NK_UNKNOWN` | `platform::NkEndianness::NK_Endianness_Unknown` | enum value |
| `env::env_detail::EcritureAnsi` | `env::env_detail::IsAnsiWriteMutation` | function |
| `env::env_detail::LectureAnsi` | `env::env_detail::IsAnsiReadMutation` | function |
