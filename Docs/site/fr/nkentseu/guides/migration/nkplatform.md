---
titre: Migration de NKPlatform : anciens et nouveaux noms
resume: Les anciens noms de NKPlatform et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkplatform
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `platform::CacheInfo` | `platform::NkCacheInfo` | structure |
| `platform::CPUFeatures` | `platform::NkCPUFeatures` | structure |
| `platform::CPUTopology` | `platform::NkCPUTopology` | structure |
| `platform::ExtendedFeatures` | `platform::NkExtendedFeatures` | structure |
| `platform::PlatformCapabilities` | `platform::NkPlatformCapabilities` | structure |
| `platform::PlatformConfig` | `platform::NkPlatformConfig` | structure |
| `platform::SIMDFeatures` | `platform::NkSIMDFeatures` | structure |
| `graphics::NkGPUType::NK_DISCRETE` | `graphics::NkGPUType::NK_GPUType_Discrete` | valeur d'énumération |
| `graphics::NkGPUType::NK_INTEGRATED` | `graphics::NkGPUType::NK_GPUType_Integrated` | valeur d'énumération |
| `graphics::NkGPUType::NK_SOFTWARE` | `graphics::NkGPUType::NK_GPUType_Software` | valeur d'énumération |
| `graphics::NkGPUType::NK_UNKNOWN` | `graphics::NkGPUType::NK_GPUType_Unknown` | valeur d'énumération |
| `graphics::NkGPUType::NK_VIRTUAL` | `graphics::NkGPUType::NK_GPUType_Virtual` | valeur d'énumération |
| `graphics::NkGPUVendor::NK_AMD` | `graphics::NkGPUVendor::NK_GPUVendor_Amd` | valeur d'énumération |
| `graphics::NkGPUVendor::NK_APPLE` | `graphics::NkGPUVendor::NK_GPUVendor_Apple` | valeur d'énumération |
| `graphics::NkGPUVendor::NK_ARM` | `graphics::NkGPUVendor::NK_GPUVendor_ARM` | valeur d'énumération |
| `graphics::NkGPUVendor::NK_BROADCOM` | `graphics::NkGPUVendor::NK_GPUVendor_Broadcom` | valeur d'énumération |
| `graphics::NkGPUVendor::NK_IMGTEC` | `graphics::NkGPUVendor::NK_GPUVendor_Imgtec` | valeur d'énumération |
| `graphics::NkGPUVendor::NK_INTEL` | `graphics::NkGPUVendor::NK_GPUVendor_Intel` | valeur d'énumération |
| `graphics::NkGPUVendor::NK_MICROSOFT` | `graphics::NkGPUVendor::NK_GPUVendor_Microsoft` | valeur d'énumération |
| `graphics::NkGPUVendor::NK_NVIDIA` | `graphics::NkGPUVendor::NK_GPUVendor_Nvidia` | valeur d'énumération |
| `graphics::NkGPUVendor::NK_QUALCOMM` | `graphics::NkGPUVendor::NK_GPUVendor_Qualcomm` | valeur d'énumération |
| `graphics::NkGPUVendor::NK_UNKNOWN` | `graphics::NkGPUVendor::NK_GPUVendor_Unknown` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_AUTO` | `graphics::NkGraphicsApi::NK_GraphicsApi_Auto` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_DX11` | `graphics::NkGraphicsApi::NK_GraphicsApi_DX11` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_DX12` | `graphics::NkGraphicsApi::NK_GraphicsApi_DX12` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_GNM` | `graphics::NkGraphicsApi::NK_GraphicsApi_Gnm` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_MAX` | `graphics::NkGraphicsApi::NK_GraphicsApi_Max` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_METAL` | `graphics::NkGraphicsApi::NK_GraphicsApi_Metal` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_NONE` | `graphics::NkGraphicsApi::NK_GraphicsApi_None` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_NVN` | `graphics::NkGraphicsApi::NK_GraphicsApi_Nvn` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_OPENGL` | `graphics::NkGraphicsApi::NK_GraphicsApi_OpenGL` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_OPENGLES` | `graphics::NkGraphicsApi::NK_GraphicsApi_OpenGLES` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_SOFTWARE` | `graphics::NkGraphicsApi::NK_GraphicsApi_Software` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_VULKAN` | `graphics::NkGraphicsApi::NK_GraphicsApi_Vulkan` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_WEBGL` | `graphics::NkGraphicsApi::NK_GraphicsApi_WebGL` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_WEBGL2` | `graphics::NkGraphicsApi::NK_GraphicsApi_WebGL2` | valeur d'énumération |
| `graphics::NkGraphicsApi::NK_GFX_API_WEBGPU` | `graphics::NkGraphicsApi::NK_GraphicsApi_WebGPU` | valeur d'énumération |
| `platform::NkEndianness::NK_BIG` | `platform::NkEndianness::NK_Endianness_Big` | valeur d'énumération |
| `platform::NkEndianness::NK_LITTLE` | `platform::NkEndianness::NK_Endianness_Little` | valeur d'énumération |
| `platform::NkEndianness::NK_UNKNOWN` | `platform::NkEndianness::NK_Endianness_Unknown` | valeur d'énumération |
| `env::env_detail::EcritureAnsi` | `env::env_detail::IsAnsiWriteMutation` | fonction |
| `env::env_detail::LectureAnsi` | `env::env_detail::IsAnsiReadMutation` | fonction |
