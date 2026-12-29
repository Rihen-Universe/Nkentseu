// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKCONTEXTDESC_H__
#define __NKENTSEU_NKCANVAS_NKCONTEXTDESC_H__
/**
 * @file NkContextDesc.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La description d'un contexte graphique à créer : API, réglages par API, carte préférée.
 * @ingroup CanvasModule
 */
// NkContextDesc.h — Descripteur unifié création de contexte
#include "NkGraphicsApi.h"
#include "NkOpenGLDesc.h"
#include "NKPlatform/NkCGXDetect.h"

namespace nkentseu {

	/**
	 * @enum NkGpuPreference
	 * @brief La préférence de carte graphique : défaut du système, économie d'énergie, ou performance.
	 * @ingroup CanvasModule
	 */
	enum class NkGpuPreference : uint8 {
		NK_GpuPreference_Default = 0,
		NK_GpuPreference_Low_Power = 1,
		NK_GpuPreference_High_Performance = 2,
	};

	/**
	 * @enum NkGpuVendor
	 * @brief Le fabricant de carte préféré ; NK_GpuVendor_Any accepte tout. Il est comparé aux identifiants PCI par
	 *        NkGpuPolicy::MatchesVendorPciId.
	 * @ingroup CanvasModule
	 */
	enum class NkGpuVendor : uint8 {
		NK_GpuVendor_Any = 0,
		NK_GpuVendor_Nvidia = 1,
		NK_GpuVendor_Amd = 2,
		NK_GpuVendor_Intel = 3,
		NK_GpuVendor_ARM = 4,
		NK_GpuVendor_Qualcomm = 5,
		NK_GpuVendor_Apple = 6,
		NK_GpuVendor_Microsoft = 7,
	};

	/**
	 * @struct NkGpuSelectionDesc
	 * @brief Le choix de la carte : préférence, indice d'adaptateur (-1 : automatique), fabricant préféré, adaptateur
	 *        logiciel permis, et indications posées pour OpenGL (NkGpuPolicy::ApplyPreContext).
	 * @ingroup CanvasModule
	 */
	struct NkGpuSelectionDesc {
			NkGpuPreference preference = NkGpuPreference::NK_GpuPreference_Default;
			int32 adapterIndex = -1; // -1  =  auto
			NkGpuVendor vendorPreference = NkGpuVendor::NK_GpuVendor_Any;
			bool allowSoftwareAdapter = true;
			bool enableOpenGLPlatformHints = true;
	};

	/**
	 * @struct NkVulkanDesc
	 * @brief Les réglages du contexte Vulkan : noms et versions de l'application, version de l'API (0 : 1.3), couches
	 *        de validation et messager de débogage, synchronisation verticale, nombre d'images de la chaîne, adaptateur
	 *        préféré, file de calcul, extensions d'instance et de périphérique en plus. msaaSamples n'est pas lu par le
	 *        backend Vulkan de NKCanvas (pas de MSAA en Vulkan).
	 * @ingroup CanvasModule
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
	 * @struct NkDirectX11Desc
	 * @brief Les réglages du contexte DirectX 11 : périphérique de débogage, synchronisation verticale, déchirement
	 *        permis, échantillons MSAA (4 par défaut), nombre de tampons de la chaîne, adaptateur préféré. msaaQuality
	 *        et minFeatureLevel ne sont lus nulle part.
	 * @ingroup CanvasModule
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
	 * @struct NkDirectX12Desc
	 * @brief Les réglages du contexte DirectX 12 : périphérique de débogage, validation sur le GPU, synchronisation
	 *        verticale, déchirement permis, nombre de tampons de la chaîne, tailles des tas de descripteurs (RTV, DSV,
	 *        SRV, échantillonneurs), adaptateur préféré, file de calcul.
	 * @ingroup CanvasModule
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
	 * @struct NkMetalDesc
	 * @brief Les réglages du contexte Metal : validation, synchronisation verticale, nombre d'échantillons, et surface
	 *        sRGB (fausse par défaut : les couleurs 2D de NKCanvas sont écrites pour une surface non sRGB).
	 * @ingroup CanvasModule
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
	 * @struct NkSoftwareDesc
	 * @brief Les réglages du contexte logiciel. Aucun de ses champs n'est lu aujourd'hui (fils, SSE, format de pixel).
	 * @ingroup CanvasModule
	 */
	struct NkSoftwareDesc {
			bool threading = true;
			uint32 threadCount = 0; // 0 = hardware_concurrency
			bool useSSE = true;
			uint32 pixelFormat = 0; // 0 = RGBA8
	};

	/**
	 * @struct NkComputeActivationDesc
	 * @brief L'activation du calcul (compute) : l'interrupteur général enable (faux par défaut), puis un interrupteur
	 *        par API (vrais par défaut).
	 * @ingroup CanvasModule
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
	 * @struct NkContextDesc
	 * @brief La description unifiée d'un contexte graphique : l'API choisie, les réglages de chaque API, l'activation
	 *        du calcul et le choix de la carte. Seuls les réglages de l'API choisie servent. Les fabriques MakeOpenGL,
	 *        MakeVulkan... en donnent une prête à l'emploi.
	 * @ingroup CanvasModule
	 */
	struct NkContextDesc {
			NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_None;
			NkOpenGLDesc opengl;
			NkVulkanDesc vulkan;
			NkDirectX11Desc dx11;
			NkDirectX12Desc dx12;
			NkMetalDesc metal;
			NkSoftwareDesc software;
			NkComputeActivationDesc compute;
			NkGpuSelectionDesc gpu;

			/**
			 * @fn IsComputeEnabledForApi
			 * @brief Dit si le calcul est activé pour une API.
			 * @param backendApi L'API à tester.
			 * @return Vrai si compute.enable est vrai et si l'interrupteur de cette API l'est aussi (OpenGL et OpenGL
			 *         ES partagent le même) ; faux pour les autres API.
			 */
			bool IsComputeEnabledForApi(NkGraphicsApi backendApi) const {
				if (!compute.enable)
					return false;
				switch (backendApi) {
					case NkGraphicsApi::NK_GraphicsApi_OpenGL:
					case NkGraphicsApi::NK_GraphicsApi_OpenGLES:
						return compute.opengl;
					case NkGraphicsApi::NK_GraphicsApi_Vulkan:
						return compute.vulkan;
					case NkGraphicsApi::NK_GraphicsApi_DX11:
						return compute.directx11;
					case NkGraphicsApi::NK_GraphicsApi_DX12:
						return compute.directx12;
					case NkGraphicsApi::NK_GraphicsApi_Metal:
						return compute.metal;
					case NkGraphicsApi::NK_GraphicsApi_Software:
						return compute.software;
					default:
						return false;
				}
			}

			/**
			 * @fn MakeOpenGL
			 * @brief Une description OpenGL de bureau, cœur et compatibilité ascendante (NkOpenGLDesc::Desktop46), à la
			 *        version donnée.
			 * @param major La version majeure.
			 * @param min La version mineure.
			 * @param dbg Vrai pour le drapeau et le rappel de débogage.
			 * @return La description OpenGL.
			 */
			static NkContextDesc MakeOpenGL(int major = 4, int min = 6, bool dbg = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_OpenGL;
				d.opengl = NkOpenGLDesc::Desktop46(dbg);
				d.opengl.majorVersion = major;
				d.opengl.minorVersion = min;
				return d;
			}

			/**
			 * @fn MakeOpenGLES
			 * @brief Une description OpenGL ES (NkOpenGLDesc::ES32), à la version donnée.
			 * @param major La version majeure.
			 * @param min La version mineure.
			 * @return La description OpenGL ES.
			 */
			static NkContextDesc MakeOpenGLES(int major = 3, int min = 2) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_OpenGLES;
				d.opengl = NkOpenGLDesc::ES32();
				d.opengl.majorVersion = major;
				d.opengl.minorVersion = min;
				return d;
			}

			/**
			 * @fn MakeVulkan
			 * @brief Une description Vulkan, le reste par défaut.
			 * @param val Vrai pour les couches de validation et le messager de débogage.
			 * @return La description Vulkan.
			 */
			static NkContextDesc MakeVulkan(bool val = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_Vulkan;
				d.vulkan.validationLayers = val;
				d.vulkan.debugMessenger = val;
				return d;
			}

			/**
			 * @fn MakeDirectX11
			 * @brief Une description DirectX 11, le reste par défaut.
			 * @param dbg Vrai pour le périphérique de débogage.
			 * @return La description DirectX 11.
			 */
			static NkContextDesc MakeDirectX11(bool dbg = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_DX11;
				d.dx11.debugDevice = dbg;
				return d;
			}

			/**
			 * @fn MakeDirectX12
			 * @brief Une description DirectX 12, le reste par défaut.
			 * @param dbg Vrai pour le périphérique de débogage.
			 * @return La description DirectX 12.
			 */
			static NkContextDesc MakeDirectX12(bool dbg = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_DX12;
				d.dx12.debugDevice = dbg;
				return d;
			}

			/**
			 * @fn MakeMetal
			 * @brief Une description Metal, par défaut.
			 * @return La description Metal.
			 */
			static NkContextDesc MakeMetal() {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_Metal;
				return d;
			}

			/**
			 * @fn MakeSoftware
			 * @brief Une description du contexte logiciel.
			 * @param threaded Le réglage des fils ; il n'est lu nulle part aujourd'hui.
			 * @return La description logicielle.
			 */
			static NkContextDesc MakeSoftware(bool threaded = true) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_Software;
				d.software.threading = threaded;
				return d;
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKCONTEXTDESC_H__
