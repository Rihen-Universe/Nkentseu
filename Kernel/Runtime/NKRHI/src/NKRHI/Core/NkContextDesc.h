// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKCONTEXTDESC_H__
#define __NKENTSEU_NKRHI_NKCONTEXTDESC_H__
/**
 * @file NkContextDesc.h
 * @brief Description unifiée de la création d'un contexte ou périphérique RHI : API, options par dorsal, carte.
 * @ingroup RHIModule
 */
// NkContextDesc.h - Descripteur unifie de creation/configuration de device RHI
#include "NKRHI/Core/NkGraphicsApi.h"

namespace nkentseu {

	/**
	 * @enum NkGpuPreference
	 * @brief Préférence de carte graphique : celle du système, la plus économe, ou la plus puissante.
	 */
	enum class NkGpuPreference : uint8 {
		NK_GpuPreference_Default = 0,
		NK_GpuPreference_Low_Power = 1,
		NK_GpuPreference_High_Performance = 2,
	};

	// Format/espace colorimétrique du swapchain (présentation). Réglage GLOBAL
	// cross-API dans NkContextDesc::swapchainFormat. Seuls les formats communs à TOUS
	// les backends sont exposés. Marqueur [U] = universel (Software inclus),
	// [G] = GPU uniquement (pas le rasterizer Software).
	/**
	 * @enum NkSwapchainFormat
	 * @brief Format et espace de couleur de la chaîne d'échange, réglage global pour toutes les API.
	 * @note BGRA8 UNORM et sRGB sont câblés sous Vulkan et OpenGL (DirectX : UNORM seul) ; les autres retombent en
	 *       BGRA8 UNORM pour l'instant, et les formats HDR ne valent pas pour le dorsal logiciel.
	 */
	enum class NkSwapchainFormat : uint8 {
		// ── 8-bit, universels [U] ────────────────────────────────────────────────
		NK_SwapchainFormat_BGRA8_Unorm = 0, // [U] défaut : couleur affichée telle quelle (pas de
											//     ré-encodage gamma). Comportement GL/DX historique.
		NK_SwapchainFormat_BGRA8_SRGB,		// [U] encode gamma auto à la présentation (shader linéaire).
		NK_SwapchainFormat_RGBA8_Unorm,		// [U] idem UNORM, ordre canaux RGBA.
		NK_SwapchainFormat_RGBA8_SRGB,		// [U] idem sRGB, ordre canaux RGBA.
		// ── HDR / wide-gamut, GPU uniquement [G] (pas Software) ───────────────────
		NK_SwapchainFormat_RGB10_A2_Unorm, // [G] HDR10 / wide-gamut 10-bit.
		NK_SwapchainFormat_RGBA16_F,	   // [G] scRGB HDR float16.
		// État de câblage actuel : BGRA8_UNORM/SRGB pleinement câblés (VK+GL ; DX=UNORM).
		// Les autres tombent en fallback BGRA8_UNORM tant que les RTV/format hardcodés
		// (ex. DX12 RTVFormats=B8G8R8A8) + le setup HDR du swapchain ne sont pas alignés.
	};

	// sRGB ? (encode gamma à la présentation) — centralise le test pour les devices.
	/**
	 * @fn NkSwapchainFormatIsSrgb
	 * @brief Dit si un format de chaîne d'échange encode le gamma sRGB à la présentation.
	 * @param f Format.
	 * @return Vrai pour BGRA8 sRGB et RGBA8 sRGB.
	 */
	inline bool NkSwapchainFormatIsSrgb(NkSwapchainFormat f) {
		return f == NkSwapchainFormat::NK_SwapchainFormat_BGRA8_SRGB ||
			   f == NkSwapchainFormat::NK_SwapchainFormat_RGBA8_SRGB;
	}

	/**
	 * @enum NkGpuVendor
	 * @brief Fabricant de carte graphique voulu (NK_GpuVendor_Any : peu importe).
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
	 * @brief Choix de la carte : préférence, indice d'adaptateur (-1 : automatique), fabricant, adaptateur logiciel.
	 */
	struct NkGpuSelectionDesc {
			NkGpuPreference preference = NkGpuPreference::NK_GpuPreference_Default;
			int32 adapterIndex = -1; // -1 = auto
			NkGpuVendor vendorPreference = NkGpuVendor::NK_GpuVendor_Any;
			bool allowSoftwareAdapter = true;
			bool enableOpenGLPlatformHints = true;
	};

	/**
	 * @struct NkVulkanDesc
	 * @brief Options du dorsal Vulkan : application, validation, vsync, images, MSAA, files, lancer de rayons, XR.
	 * @note La validation est désactivée par défaut : la couche de validation peut faire planter vkCreateInstance
	 *       selon l'environnement. rayTracing ne fait que DEMANDER les extensions ; caps.rayQuery dit si la carte
	 *       les a.
	 */
	struct NkVulkanDesc {
			const char *appName = "NkApp";
			const char *engineName = "Noge";
			uint32 appVersion = 1;
			uint32 apiVersion = 0; // 0 = auto
			// Validation OFF par défaut (opt-in debug). La couche VK_LAYER_KHRONOS_validation
			// est un outil de dev : l'activer par défaut peut crasher selon l'environnement
			// (ex. un msvcp140.dll incompatible chargé depuis le PATH — Huawei DevEco Studio —
			// provoque un SIGSEGV dans vkCreateInstance). Les apps qui veulent la validation
			// mettent explicitement validationLayers/debugMessenger = true.
			bool validationLayers = false;
			bool debugMessenger = false;
			bool vsync = true;
			// true  : swapchain sRGB (le shader écrit du linéaire, encode auto → gestion gamma correcte,
			//         usage normal pour un renderer faisant son tonemapping comme NKRenderer).
			// false : swapchain UNORM (le shader écrit directement la couleur affichée, comme OpenGL/DX
			//         qui n'utilisent pas de framebuffer sRGB par défaut). À mettre false pour les démos
			//         sans gestion gamma qui veulent un rendu identique cross-backend.
			bool srgbSwapchain = true;
			uint32 swapchainImages = 3;
			int32 msaaSamples = 1;
			uint32 preferredAdapterIndex = UINT32_MAX;
			bool enableComputeQueue = true;
			// (13/11/2026, plan RTX etape 1) DEMANDE les structures d'acceleration et rayQuery
			// (VK_KHR_acceleration_structure, VK_KHR_ray_query, VK_KHR_deferred_host_operations, bufferDeviceAddress ;
			// Vulkan 1.2 si apiVersion vaut 0). Faux par defaut : sans la demande, le dispositif est cree exactement
			// comme avant. Si la carte ne les a pas, caps.rayQuery reste faux et CreateBottomLevelAS rend une poignee
			// nulle.
			bool rayTracing = false;
			const char **extraInstanceExt = nullptr;
			uint32 extraInstanceExtCount = 0;
			const char **extraDeviceExt = nullptr;
			uint32 extraDeviceExtCount = 0;
			// ── XR (note de coordination NKXR, ROADMAP) ──────────────────────
			// Un runtime OpenXR IMPOSE le VkPhysicalDevice à utiliser pour une
			// VkInstance donnée (xrGetVulkanGraphicsDeviceKHR) : ce crochet est
			// appelé après la création de l'instance, avant la sélection — s'il
			// rend un handle non nul, la sélection est restreinte à CE GPU
			// (les vérifications de queues/extensions s'appliquent toujours).
			// void* et non VkPhysicalDevice : ce header est public et agnostique.
			void *(*pickPhysicalDevice)(void *vkInstance, void *user) = nullptr;
			void *pickPhysicalDeviceUser = nullptr;
	};

	/**
	 * @struct NkDirectX11Desc
	 * @brief Options du dorsal DirectX 11 : débogage, vsync, déchirement, MSAA, tampons, adaptateur, niveau minimal.
	 */
	struct NkDirectX11Desc {
			bool debugDevice = false;
			bool vsync = true;
			bool allowTearing = false;
			uint32 msaaSamples = 1;
			uint32 msaaQuality = 0;
			uint32 swapchainBuffers = 2;
			uint32 preferredAdapter = UINT32_MAX;
			uint32 minFeatureLevel = 0; // 0 = D3D_FEATURE_LEVEL_11_0
	};

	/**
	 * @struct NkDirectX12Desc
	 * @brief Options du dorsal DirectX 12 : débogage, validation GPU, vsync, tampons, tailles des tas, file de calcul.
	 * @note Le tas CBV/SRV/UAV est grand (65 536) parce que son allocateur ne libère pas les cases.
	 */
	struct NkDirectX12Desc {
			bool debugDevice = false;
			bool gpuValidation = false;
			bool vsync = true;
			bool allowTearing = true;
			uint32 swapchainBuffers = 3;
			uint32 rtvHeapSize = 1024;
			uint32 dsvHeapSize = 256;
			// CBV/SRV/UAV : NKRenderer alloue beaucoup de descripteurs (UBO par draw,
			// textures bindless, IBL, shadow…) et l'allocateur de heap actuel ne libère
			// pas les slots (allocated ne fait que croître). Heap large pour éviter le
			// débordement (handle hors-limites = "Removing Device"). À terme : free-list.
			uint32 srvHeapSize = 65536;
			uint32 samplerHeapSize = 256;
			uint32 preferredAdapter = UINT32_MAX;
			bool enableComputeQueue = true;
	};

	/**
	 * @struct NkMetalDesc
	 * @brief Options du dorsal Metal : validation, vsync, échantillons, sRGB, et la couche CAMetalLayer reçue.
	 */
	struct NkMetalDesc {
			bool validation = false;
			bool vsync = true;
			uint32 sampleCount = 1;
			bool srgb = true;
			// Handles natifs fournis par l'appelant (fenetre/canvas). Le device RHI ne
			// cree PAS la surface : il la recoit. Opaques (void*) pour rester hors ObjC
			// et garder NKRHI ignorant de la couche fenetrage / de NKCanvas.
			void *metalLayer = nullptr;		 // CAMetalLayer*
			void *preferredDevice = nullptr; // id<MTLDevice> (optionnel; sinon defaut systeme)
	};

	/**
	 * @struct NkSoftwareDesc
	 * @brief Options du dorsal logiciel : fils de rendu (0 : autant que de cœurs), SSE, format de pixel.
	 */
	struct NkSoftwareDesc {
			bool threading = true;
			uint32 threadCount = 0; // 0 = hardware_concurrency
			bool useSSE = true;
			uint32 pixelFormat = 0; // 0 = RGBA8
	};

	/**
	 * @struct NkComputeActivationDesc
	 * @brief Activation du calcul (compute) par API.
	 * @note enable vaut faux par défaut, ce qui veut dire « non réglé » : les dorsaux laissent alors le calcul actif
	 *       (voir NkDeviceInitComputeEnabledForApi). Mettre enable à vrai pour que les interrupteurs par API comptent.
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

#if defined(NKENTSEU_PLATFORM_WINDOWS)

	/**
	 * @enum NkPFDFlags
	 * @brief Drapeaux PIXELFORMATDESCRIPTOR de Windows, pour le format de secours de WGL.
	 */
	enum class NkPFDFlags : uint32 {
		NK_PFDFlags_Draw_To_Window = 0x00000004,
		NK_PFDFlags_Draw_To_Bitmap = 0x00000008,
		NK_PFDFlags_Support_OpenGL = 0x00000020,
		NK_PFDFlags_Double_Buffer = 0x00000001,
		NK_PFDFlags_Stereo = 0x00000002,
		NK_PFDFlags_Swap_Exchange = 0x00000200,
		NK_PFDFlags_Swap_Copy = 0x00000400,
		NK_PFDFlags_Default = 0x00000004 | 0x00000020 | 0x00000001,
		NK_PFDFlags_Default_Single = 0x00000004 | 0x00000020
	};

	/**
	 * @fn operator|
	 * @brief Réunit deux jeux de drapeaux PFD.
	 * @param a Premier jeu.
	 * @param b Second jeu.
	 * @return Le OU bit à bit des deux.
	 */
	inline NkPFDFlags operator|(NkPFDFlags a, NkPFDFlags b) {
		return static_cast<NkPFDFlags>(uint32(a) | uint32(b));
	}

	/**
	 * @enum NkPFDPixelType
	 * @brief Type de pixel PFD : RGBA ou couleur indexée.
	 */
	enum class NkPFDPixelType : uint8 { NK_PFDPixelType_RGBA = 0, NK_PFDPixelType_Color_Index = 1 };

	/**
	 * @struct NkWGLFallbackPixelFormat
	 * @brief Format de pixel de secours de WGL (Windows) : le dorsal OpenGL le pose par ChoosePixelFormat quand la
	 *        fenêtre n'a encore aucun format de pixel.
	 */
	struct NkWGLFallbackPixelFormat {
			uint8 colorBits = 32;
			uint8 alphaBits = 8;
			uint8 depthBits = 24;
			uint8 stencilBits = 8;
			uint8 accumBits = 0;
			uint8 auxBuffers = 0;
			uint16 version = 1;
			NkPFDPixelType pixelType = NkPFDPixelType::NK_PFDPixelType_RGBA;
			NkPFDFlags flags = NkPFDFlags::NK_PFDFlags_Default;

			/**
			 * @fn Minimal
			 * @brief Format minimal : couleur 24 bits sans alpha, profondeur 16 bits, sans gabarit.
			 * @return Le format.
			 */
			static NkWGLFallbackPixelFormat Minimal() {
				NkWGLFallbackPixelFormat f;
				f.colorBits = 24;
				f.alphaBits = 0;
				f.depthBits = 16;
				f.stencilBits = 0;
				return f;
			}

			/**
			 * @fn Standard
			 * @brief Format standard : couleur 32 bits, profondeur 24, gabarit 8, double tampon.
			 * @return Le format.
			 */
			static NkWGLFallbackPixelFormat Standard() {
				return {};
			}

			/**
			 * @fn HighPrecision
			 * @brief Format de haute précision : profondeur 32 bits.
			 * @return Le format.
			 */
			static NkWGLFallbackPixelFormat HighPrecision() {
				NkWGLFallbackPixelFormat f;
				f.colorBits = 32;
				f.depthBits = 32;
				return f;
			}

			/**
			 * @fn SingleBuffer
			 * @brief Format standard à simple tampon.
			 * @return Le format.
			 */
			static NkWGLFallbackPixelFormat SingleBuffer() {
				NkWGLFallbackPixelFormat f;
				f.flags = NkPFDFlags::NK_PFDFlags_Default_Single;
				return f;
			}
	};

#else

	/** @brief Format de secours de WGL, vide hors de Windows : ses fabriques rendent une structure vide. */
	struct NkWGLFallbackPixelFormat {
			/**
			 * @brief Sans effet hors de Windows.
			 * @return Une structure vide.
			 */
			static NkWGLFallbackPixelFormat Minimal() {
				return {};
			}

			/**
			 * @brief Sans effet hors de Windows.
			 * @return Une structure vide.
			 */
			static NkWGLFallbackPixelFormat Standard() {
				return {};
			}

			/**
			 * @brief Sans effet hors de Windows.
			 * @return Une structure vide.
			 */
			static NkWGLFallbackPixelFormat HighPrecision() {
				return {};
			}

			/**
			 * @brief Sans effet hors de Windows.
			 * @return Une structure vide.
			 */
			static NkWGLFallbackPixelFormat SingleBuffer() {
				return {};
			}
	};

#endif

	/**
	 * @enum NkGLProfile
	 * @brief Profil du contexte OpenGL : cœur, compatibilité ou ES.
	 */
	enum class NkGLProfile : uint32 { NK_GLProfile_Core = 0, NK_GLProfile_Compatibility = 1, NK_GLProfile_ES = 2 };

	/**
	 * @enum NkGLContextFlags
	 * @brief Drapeaux combinables du contexte OpenGL : débogage, compatibilité avant, accès robuste, sans erreur.
	 */
	enum class NkGLContextFlags : uint32 {
		NK_GLContextFlags_None = 0,
		NK_GLContextFlags_Debug = 1 << 0,
		NK_GLContextFlags_Forward_Compat = 1 << 1,
		NK_GLContextFlags_Robust_Access = 1 << 2,
		NK_GLContextFlags_No_Error = 1 << 3
	};

	/**
	 * @fn operator|
	 * @brief Réunit deux jeux de drapeaux de contexte OpenGL.
	 * @param a Premier jeu.
	 * @param b Second jeu.
	 * @return Le OU bit à bit des deux.
	 */
	inline NkGLContextFlags operator|(NkGLContextFlags a, NkGLContextFlags b) {
		return static_cast<NkGLContextFlags>(uint32(a) | uint32(b));
	}

	/**
	 * @fn HasFlag
	 * @brief Dit si un jeu de drapeaux de contexte OpenGL contient un drapeau.
	 * @param s Jeu à examiner.
	 * @param f Drapeau cherché.
	 * @return Vrai si s & f n'est pas nul.
	 */
	inline bool HasFlag(NkGLContextFlags s, NkGLContextFlags f) {
		return (uint32(s) & uint32(f)) != 0;
	}

	/**
	 * @enum NkGLSwapInterval
	 * @brief Intervalle de présentation OpenGL : immédiat, synchronisé, ou synchronisé adaptatif (-1).
	 */
	enum class NkGLSwapInterval : int32 {
		NK_GLSwapInterval_Immediate = 0,
		NK_GLSwapInterval_VSync = 1,
		NK_GLSwapInterval_Adaptive_VSync = -1
	};

	/**
	 * @struct NkGLXHints
	 * @brief Indications pour GLX (Linux X11) : stéréo, tampon flottant, fenêtre transparente, bits par canal.
	 */
	struct NkGLXHints {
			bool stereoRendering = false;
			bool floatingPointFB = false;
			bool transparentWindow = false;
			bool allowPixmap = false;
			bool allowPbuffer = false;
			int32 redBits = 8;
			int32 greenBits = 8;
			int32 blueBits = 8;
			int32 alphaBits = 8;
	};

	/**
	 * @struct NkEGLHints
	 * @brief Indications pour EGL (Android, Wayland) : bits par canal, pbuffer, conformité OpenGL.
	 */
	struct NkEGLHints {
			int32 redBits = 8;
			int32 greenBits = 8;
			int32 blueBits = 8;
			int32 alphaBits = 8;
			bool bindToTextureRGBA = false;
			bool pbufferSurface = false;
			bool openGLConformant = false;
	};

	/**
	 * @struct NkOpenGLRuntimeOptions
	 * @brief Options d'exécution d'OpenGL : chargement des fonctions, vérification de version, rappel de débogage.
	 */
	struct NkOpenGLRuntimeOptions {
			bool autoLoadEntryPoints = false;
			bool validateVersion = true;
			bool installDebugCallback = true;
			uint32 debugSeverityLevel = 2;
	};

	/**
	 * @struct NkOpenGLDesc
	 * @brief Options du dorsal OpenGL : version, profil, drapeaux, format du framebuffer, intervalle, indications.
	 */
	struct NkOpenGLDesc {
			int32 majorVersion = 4;
			int32 minorVersion = 6;
			NkGLProfile profile = NkGLProfile::NK_GLProfile_Core;
			NkGLContextFlags contextFlags = NkGLContextFlags::NK_GLContextFlags_Forward_Compat;

			int32 colorBits = 32;
			int32 redBits = 8;
			int32 greenBits = 8;
			int32 blueBits = 8;
			int32 alphaBits = 8;
			int32 depthBits = 24;
			int32 stencilBits = 8;
			int32 msaaSamples = 0;
			bool srgbFramebuffer = true;
			bool doubleBuffer = true;
			bool accumBuffer = false;

			NkGLSwapInterval swapInterval = NkGLSwapInterval::NK_GLSwapInterval_VSync;
			NkOpenGLRuntimeOptions runtime;

			NkWGLFallbackPixelFormat wglFallback = NkWGLFallbackPixelFormat::Standard();
			NkGLXHints glxHints;
			NkEGLHints eglHints;

			/**
			 * @fn Desktop46
			 * @brief OpenGL 4.6 profil cœur, compatibilité avant.
			 * @param dbg Vrai pour un contexte de débogage avec rappel de messages.
			 * @return La description.
			 */
			static NkOpenGLDesc Desktop46(bool dbg = false) {
				NkOpenGLDesc d;
				d.majorVersion = 4;
				d.minorVersion = 6;
				d.profile = NkGLProfile::NK_GLProfile_Core;
				d.contextFlags =
					NkGLContextFlags::NK_GLContextFlags_Forward_Compat |
					(dbg ? NkGLContextFlags::NK_GLContextFlags_Debug : NkGLContextFlags::NK_GLContextFlags_None);
				d.runtime.installDebugCallback = dbg;
				return d;
			}

			/**
			 * @fn Desktop33
			 * @brief OpenGL 3.3 profil cœur, compatibilité avant.
			 * @param dbg Vrai pour un contexte de débogage.
			 * @return La description.
			 * @note Contrairement à Desktop46, ne touche pas à runtime.installDebugCallback (vrai par défaut).
			 */
			static NkOpenGLDesc Desktop33(bool dbg = false) {
				NkOpenGLDesc d;
				d.majorVersion = 3;
				d.minorVersion = 3;
				d.profile = NkGLProfile::NK_GLProfile_Core;
				d.contextFlags =
					NkGLContextFlags::NK_GLContextFlags_Forward_Compat |
					(dbg ? NkGLContextFlags::NK_GLContextFlags_Debug : NkGLContextFlags::NK_GLContextFlags_None);
				return d;
			}

			/**
			 * @fn ES32
			 * @brief OpenGL ES 3.2, sans drapeau ni rappel de débogage.
			 * @return La description.
			 */
			static NkOpenGLDesc ES32() {
				NkOpenGLDesc d;
				d.majorVersion = 3;
				d.minorVersion = 2;
				d.profile = NkGLProfile::NK_GLProfile_ES;
				d.contextFlags = NkGLContextFlags::NK_GLContextFlags_None;
				d.runtime.installDebugCallback = false;
				return d;
			}
	};

	/**
	 * @struct NkContextDesc
	 * @brief Description complète d'un contexte : l'API, les options de chaque dorsal, le calcul, la carte, et le
	 *        format global de la chaîne d'échange.
	 * @note swapchainFormat remplace les anciens réglages par API (vulkan.srgbSwapchain, opengl.srgbFramebuffer,
	 *       metal.srgb), que les périphériques ne lisent plus.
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

			// ── Format/espace colorimétrique GLOBAL du swapchain (cross-API) ─────────
			// Une seule source de vérité, honorée par TOUS les backends (GL/VK/DX11/DX12)
			// pour un rendu identique cross-backend. Enum (extensible HDR/10-bit) plutôt
			// que bool. Remplace les anciens champs par-API (vulkan.srgbSwapchain /
			// opengl.srgbFramebuffer / metal.srgb) qui ne sont plus lus par les devices.
			NkSwapchainFormat swapchainFormat = NkSwapchainFormat::NK_SwapchainFormat_BGRA8_Unorm;

			/**
			 * @fn IsComputeEnabledForApi
			 * @brief Dit si le calcul est activé pour une API.
			 * @param backendApi API du dorsal.
			 * @return Faux si compute.enable est faux ; sinon l'interrupteur de cette API (OpenGL ES suit OpenGL).
			 * @note Les dorsaux passent par NkDeviceInitComputeEnabledForApi, qui lit enable faux comme « actif » :
			 *       les deux fonctions ne disent pas la même chose quand enable est faux.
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
			 * @brief Contexte OpenGL de bureau.
			 * @param update Version majeure.
			 * @param min Version mineure.
			 * @param dbg Vrai pour un contexte de débogage.
			 * @return La description.
			 */
			static NkContextDesc MakeOpenGL(int update = 4, int min = 6, bool dbg = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_OpenGL;
				d.opengl = NkOpenGLDesc::Desktop46(dbg);
				d.opengl.majorVersion = update;
				d.opengl.minorVersion = min;
				return d;
			}

			/**
			 * @fn MakeOpenGLES
			 * @brief Contexte OpenGL ES.
			 * @param update Version majeure.
			 * @param min Version mineure.
			 * @return La description.
			 */
			static NkContextDesc MakeOpenGLES(int update = 3, int min = 2) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_OpenGLES;
				d.opengl = NkOpenGLDesc::ES32();
				d.opengl.majorVersion = update;
				d.opengl.minorVersion = min;
				return d;
			}

			/**
			 * @fn MakeVulkan
			 * @brief Contexte Vulkan.
			 * @param val Vrai pour activer la couche de validation et le messager de débogage.
			 * @return La description.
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
			 * @brief Contexte DirectX 11.
			 * @param dbg Vrai pour un périphérique de débogage.
			 * @return La description.
			 */
			static NkContextDesc MakeDirectX11(bool dbg = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_DX11;
				d.dx11.debugDevice = dbg;
				return d;
			}

			/**
			 * @fn MakeDirectX12
			 * @brief Contexte DirectX 12.
			 * @param dbg Vrai pour un périphérique de débogage.
			 * @return La description.
			 */
			static NkContextDesc MakeDirectX12(bool dbg = false) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_DX12;
				d.dx12.debugDevice = dbg;
				return d;
			}

			/**
			 * @fn MakeMetal
			 * @brief Contexte Metal, options par défaut.
			 * @return La description.
			 */
			static NkContextDesc MakeMetal() {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_Metal;
				return d;
			}

			/**
			 * @fn MakeSoftware
			 * @brief Contexte du dorsal logiciel (rendu par le CPU).
			 * @param threaded Vrai pour rendre sur plusieurs fils.
			 * @return La description.
			 */
			static NkContextDesc MakeSoftware(bool threaded = true) {
				NkContextDesc d;
				d.api = NkGraphicsApi::NK_GraphicsApi_Software;
				d.software.threading = threaded;
				return d;
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKCONTEXTDESC_H__
