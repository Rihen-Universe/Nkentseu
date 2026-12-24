#pragma once
// NkContextDesc.h — Descripteur unifié création de contexte
#include "NkGraphicsApi.h"
#include "NkOpenGLDesc.h"
#include "NKPlatform/NkCGXDetect.h"

namespace nkentseu {

	/**
	 * @brief À ÉCRIRE
	 */
	enum class NkGpuPreference : uint8 {
		NK_DEFAULT = 0,
		NK_LOW_POWER = 1,
		NK_HIGH_PERFORMANCE = 2,
	};

	/**
	 * @brief À ÉCRIRE
	 */
	enum class NkGpuVendor : uint8 {
		NK_ANY = 0,
		NK_NVIDIA = 1,
		NK_AMD = 2,
		NK_INTEL = 3,
		NK_ARM = 4,
		NK_QUALCOMM = 5,
		NK_APPLE = 6,
		NK_MICROSOFT = 7,
	};

	/**
	 * @brief À ÉCRIRE
	 */
	struct NkGpuSelectionDesc {
			NkGpuPreference preference = NkGpuPreference::NK_DEFAULT;
			int32 adapterIndex = -1; // -1  =  auto
			NkGpuVendor vendorPreference = NkGpuVendor::NK_ANY;
			bool allowSoftwareAdapter = true;
			bool enableOpenGLPlatformHints = true;
	};

	/**
	 * @brief À ÉCRIRE
	 */
	struct NkVulkanDesc {
			const char *appName = "NkApp";
			const char *engineName = "NkEngine";
			uint32 appVersion = 1;
			uint32 apiVersion = 0; // 0 = auto VK_API_VERSION_1_3
			bool validationLayers = false;
			bool debugMessenger = false;
			bool vsync = true;
			uint32 swapchainImages = 3;
			int32 msaaSamples = 1;
			uint32 preferredAdapterIndex = UINT32_MAX;
			bool enableComputeQueue = true;
			const char **extraInstanceExt = nullptr;
			uint32 extraInstanceExtCount = 0;
			const char **extraDeviceExt = nullptr;
			uint32 extraDeviceExtCount = 0;
	};

	/**
	 * @brief À ÉCRIRE
	 */
	struct NkDirectX11Desc {
			bool debugDevice = false;
			bool vsync = true;
			bool allowTearing = false;
			uint32 msaaSamples = 4; // MSAA 4x par défaut (AA des formes vectorielles UI) — resolve en flip-model
			uint32 msaaQuality = 0;
			uint32 swapchainBuffers = 2;
			uint32 preferredAdapter = UINT32_MAX;
			uint32 minFeatureLevel = 0; // 0 = D3D_FEATURE_LEVEL_11_0
	};

	/**
	 * @brief À ÉCRIRE
	 */
	struct NkDirectX12Desc {
			bool debugDevice = false;
			bool gpuValidation = false;
			bool vsync = true;
			bool allowTearing = true;
			uint32 swapchainBuffers = 3;
			uint32 rtvHeapSize = 256;
			uint32 dsvHeapSize = 64;
			uint32 srvHeapSize = 1024;
			uint32 samplerHeapSize = 64;
			uint32 preferredAdapter = UINT32_MAX;
			bool enableComputeQueue = true;
	};

	/**
	 * @brief À ÉCRIRE
	 */
	struct NkMetalDesc {
			bool validation = false;
			bool vsync = true;
			uint32 sampleCount = 1;
			// UNORM par defaut (2026-09-30), comme la chaine de DX11 et le tampon
			// par defaut d'OpenGL : les couleurs 2D de NKCanvas sont ecrites pour
			// une surface non sRGB. En sRGB, tout sortait delave sur Metal seul
			// (meme constat que NKGui sur NKRHI, commit 136e944eb).
			bool srgb = false;
	};

	/**
	 * @brief À ÉCRIRE
	 */
	struct NkSoftwareDesc {
			bool threading = true;
			uint32 threadCount = 0; // 0 = hardware_concurrency
			bool useSSE = true;
			uint32 pixelFormat = 0; // 0 = RGBA8
	};

	/**
	 * @brief À ÉCRIRE
	 */
	struct NkComputeActivationDesc {
			bool enable = false;
			bool opengl = true;
			bool vulkan = true;
			bool directx11 = true;
			bool directx12 = true;
			bool metal = true;
			bool software = true;
	};

	/**
	 * @brief À ÉCRIRE
	 */
	struct NkContextDesc {
			NkGraphicsApi api = NkGraphicsApi::NK_GFX_API_NONE;
			NkOpenGLDesc opengl;
			NkVulkanDesc vulkan;
			NkDirectX11Desc dx11;
			NkDirectX12Desc dx12;
			NkMetalDesc metal;
			NkSoftwareDesc software;
			NkComputeActivationDesc compute;
			NkGpuSelectionDesc gpu;

			/**
			 * @brief À ÉCRIRE
			 * @param backendApi À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			bool IsComputeEnabledForApi(NkGraphicsApi backendApi) const {
				if (!compute.enable)
					return false;
				switch (backendApi) {
					case NkGraphicsApi::NK_GFX_API_OPENGL:
					case NkGraphicsApi::NK_GFX_API_OPENGLES:
						return compute.opengl;
					case NkGraphicsApi::NK_GFX_API_VULKAN:
						return compute.vulkan;
					case NkGraphicsApi::NK_GFX_API_DX11:
						return compute.directx11;
					case NkGraphicsApi::NK_GFX_API_DX12:
						return compute.directx12;
					case NkGraphicsApi::NK_GFX_API_METAL:
						return compute.metal;
					case NkGraphicsApi::NK_GFX_API_SOFTWARE:
						return compute.software;
					default:
						return false;
				}
			}

			/**
			 * @brief À ÉCRIRE
			 * @param maj À ÉCRIRE
			 * @param min À ÉCRIRE
			 * @param dbg À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkContextDesc MakeOpenGL(int maj = 4, int min = 6, bool dbg = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GFX_API_OPENGL;
				d.opengl = NkOpenGLDesc::Desktop46(dbg);
				d.opengl.majorVersion = maj;
				d.opengl.minorVersion = min;
				return d;
			}

			/**
			 * @brief À ÉCRIRE
			 * @param maj À ÉCRIRE
			 * @param min À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkContextDesc MakeOpenGLES(int maj = 3, int min = 2) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GFX_API_OPENGLES;
				d.opengl = NkOpenGLDesc::ES32();
				d.opengl.majorVersion = maj;
				d.opengl.minorVersion = min;
				return d;
			}

			/**
			 * @brief À ÉCRIRE
			 * @param val À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkContextDesc MakeVulkan(bool val = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GFX_API_VULKAN;
				d.vulkan.validationLayers = val;
				d.vulkan.debugMessenger = val;
				return d;
			}

			/**
			 * @brief À ÉCRIRE
			 * @param dbg À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkContextDesc MakeDirectX11(bool dbg = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GFX_API_DX11;
				d.dx11.debugDevice = dbg;
				return d;
			}

			/**
			 * @brief À ÉCRIRE
			 * @param dbg À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkContextDesc MakeDirectX12(bool dbg = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GFX_API_DX12;
				d.dx12.debugDevice = dbg;
				return d;
			}

			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkContextDesc MakeMetal() {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GFX_API_METAL;
				return d;
			}

			/**
			 * @brief À ÉCRIRE
			 * @param threaded À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkContextDesc MakeSoftware(bool threaded = true) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GFX_API_SOFTWARE;
				d.software.threading = threaded;
				return d;
			}
	};

} // namespace nkentseu
