/**
 * @file NkContextDesc.h
 * @brief Description unifiée de la création d'un contexte ou périphérique RHI : API, options par dorsal, carte.
 * @details Descripteur unifie de creation/configuration de device RHI
 * @ingroup RHIModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKCONTEXTDESC_H__
#define __NKENTSEU_NKRHI_NKCONTEXTDESC_H__
#include "NKRHI/Core/NkGraphicsApi.h"

namespace nkentseu {

	/**
	 * @enum NkGpuPreference
	 * @brief Préférence de carte graphique : celle du système, la plus économe, ou la plus puissante.
	 */
	enum class NkGpuPreference : uint8 {
		NK_GpuPreference_Default = 0, ///< le choix du système
		NK_GpuPreference_Low_Power = 1, ///< la carte économe (intégrée)
		NK_GpuPreference_High_Performance = 2, ///< la carte la plus rapide (dédiée)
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
		NK_SwapchainFormat_BGRA8_Unorm = 0, ///< [U] défaut : couleur affichée telle quelle (pas de
											//     ré-encodage gamma). Comportement GL/DX historique.
		NK_SwapchainFormat_BGRA8_SRGB,		///< [U] encode gamma auto à la présentation (shader linéaire).
		NK_SwapchainFormat_RGBA8_Unorm,		///< [U] idem UNORM, ordre canaux RGBA.
		NK_SwapchainFormat_RGBA8_SRGB,		///< [U] idem sRGB, ordre canaux RGBA.
		// ── HDR / wide-gamut, GPU uniquement [G] (pas Software) ───────────────────
		NK_SwapchainFormat_RGB10_A2_Unorm, ///< [G] HDR10 / wide-gamut 10-bit.
		NK_SwapchainFormat_RGBA16_F,	   ///< [G] scRGB HDR float16.
		// État de câblage actuel : BGRA8_UNORM/SRGB pleinement câblés (VK+GL ; DX=UNORM).
		// Les autres tombent en fallback BGRA8_UNORM tant que les RTV/format hardcodés
		// (ex. DX12 RTVFormats=B8G8R8A8) + le setup HDR du swapchain ne sont pas alignés.
	};

	// sRGB ? (encode gamma à la présentation) : centralise le test pour les devices.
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
		NK_GpuVendor_Any = 0, ///< n'importe quel fabricant
		NK_GpuVendor_Nvidia = 1, ///< le fabricant que la valeur nomme
		NK_GpuVendor_Amd = 2, ///< le fabricant que la valeur nomme
		NK_GpuVendor_Intel = 3, ///< le fabricant que la valeur nomme
		NK_GpuVendor_ARM = 4, ///< le fabricant que la valeur nomme
		NK_GpuVendor_Qualcomm = 5, ///< le fabricant que la valeur nomme
		NK_GpuVendor_Apple = 6, ///< le fabricant que la valeur nomme
		NK_GpuVendor_Microsoft = 7, ///< le fabricant que la valeur nomme (son adaptateur logiciel compris)
	};

	/**
	 * @struct NkGpuSelectionDesc
	 * @brief Choix de la carte : préférence, indice d'adaptateur (-1 : automatique), fabricant, adaptateur logiciel.
	 */
	struct NkGpuSelectionDesc {
			/// @brief préférence entre carte économe et carte rapide
			NkGpuPreference preference = NkGpuPreference::NK_GpuPreference_Default;
			int32 adapterIndex = -1; ///< -1 = auto
			NkGpuVendor vendorPreference = NkGpuVendor::NK_GpuVendor_Any; ///< fabricant préféré
			bool allowSoftwareAdapter = true; ///< vrai : un adaptateur logiciel est accepté si rien d'autre ne convient
			/// @brief vrai : pose les indices de plateforme qui orientent OpenGL vers la carte dédiée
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
			const char *appName = "NkApp"; ///< nom de l'application, donné au pilote
			const char *engineName = "Noge"; ///< nom du moteur, donné au pilote
			uint32 appVersion = 1; ///< version de l'application, donnée au pilote
			uint32 apiVersion = 0; ///< 0 = auto
			/// @brief Validation OFF par défaut (opt-in debug). La couche VK_LAYER_KHRONOS_validation
			/// est un outil de dev : l'activer par défaut peut crasher selon l'environnement
			/// (ex. un msvcp140.dll incompatible chargé depuis le PATH : Huawei DevEco Studio
			/// provoque un SIGSEGV dans vkCreateInstance). Les apps qui veulent la validation
			/// mettent explicitement validationLayers/debugMessenger = true.
			bool validationLayers = false;
			bool debugMessenger = false; ///< vrai : installe le messager de débogage
			bool vsync = true; ///< vrai : présentation synchronisée avec l'écran
			/// @brief true  : swapchain sRGB (le shader écrit du linéaire, encode auto → gestion gamma correcte,
			///         usage normal pour un renderer faisant son tonemapping comme NKRenderer).
			/// false : swapchain UNORM (le shader écrit directement la couleur affichée, comme OpenGL/DX
			///         qui n'utilisent pas de framebuffer sRGB par défaut). À mettre false pour les démos
			///         sans gestion gamma qui veulent un rendu identique cross-backend.
			bool srgbSwapchain = true;
			uint32 swapchainImages = 3; ///< nombre d'images de la chaîne de présentation
			int32 msaaSamples = 1; ///< échantillons d'anticrénelage
			uint32 preferredAdapterIndex = UINT32_MAX; ///< indice de la carte voulue ; UINT32_MAX : choix automatique
			bool enableComputeQueue = true; ///< vrai : demande une file de calcul
			// (13/11/2026, plan RTX etape 1) DEMANDE les structures d'acceleration et rayQuery
			// (VK_KHR_acceleration_structure, VK_KHR_ray_query, VK_KHR_deferred_host_operations, bufferDeviceAddress ;
			// Vulkan 1.2 si apiVersion vaut 0). Faux par defaut : sans la demande, le dispositif est cree exactement
			// comme avant. Si la carte ne les a pas, caps.rayQuery reste faux et CreateBottomLevelAS rend une poignee
			// nulle.
			bool rayTracing = false; ///< vrai : demande les extensions de lancer de rayons
			const char **extraInstanceExt = nullptr; ///< extensions d'instance en plus
			uint32 extraInstanceExtCount = 0; ///< nombre d'extensions d'instance en plus
			const char **extraDeviceExt = nullptr; ///< extensions de device en plus
			uint32 extraDeviceExtCount = 0; ///< nombre d'extensions de device en plus
			// ── XR (note de coordination NKXR, ROADMAP) ──────────────────────
			/// @brief Un runtime OpenXR IMPOSE le VkPhysicalDevice à utiliser pour une
			/// VkInstance donnée (xrGetVulkanGraphicsDeviceKHR) : ce crochet est
			/// appelé après la création de l'instance, avant la sélection : s'il
			/// rend un handle non nul, la sélection est restreinte à CE GPU
			/// (les vérifications de queues/extensions s'appliquent toujours).
			/// void* et non VkPhysicalDevice : ce header est public et agnostique.
			void *(*pickPhysicalDevice)(void *vkInstance, void *user) = nullptr;
			void *pickPhysicalDeviceUser = nullptr; ///< donnée passée telle quelle au rappel de choix de la carte
	};

	/**
	 * @struct NkDirectX11Desc
	 * @brief Options du dorsal DirectX 11 : débogage, vsync, déchirement, MSAA, tampons, adaptateur, niveau minimal.
	 */
	struct NkDirectX11Desc {
			bool debugDevice = false; ///< vrai : device de débogage
			bool vsync = true; ///< vrai : présentation synchronisée avec l'écran
			bool allowTearing = false; ///< vrai : autorise le déchirement (présentation immédiate)
			uint32 msaaSamples = 1; ///< échantillons d'anticrénelage
			uint32 msaaQuality = 0; ///< qualité de l'anticrénelage
			uint32 swapchainBuffers = 2; ///< nombre de tampons de la chaîne de présentation
			uint32 preferredAdapter = UINT32_MAX; ///< indice de la carte voulue ; UINT32_MAX : choix automatique
			uint32 minFeatureLevel = 0; ///< 0 = D3D_FEATURE_LEVEL_11_0
	};

	/**
	 * @struct NkDirectX12Desc
	 * @brief Options du dorsal DirectX 12 : débogage, validation GPU, vsync, tampons, tailles des tas, file de calcul.
	 * @note Le tas CBV/SRV/UAV est grand (65 536) parce que son allocateur ne libère pas les cases.
	 */
	struct NkDirectX12Desc {
			bool debugDevice = false; ///< vrai : device de débogage
			bool gpuValidation = false; ///< vrai : validation côté carte (lente)
			bool vsync = true; ///< vrai : présentation synchronisée avec l'écran
			bool allowTearing = true; ///< vrai : autorise le déchirement (présentation immédiate)
			uint32 swapchainBuffers = 3; ///< nombre de tampons de la chaîne de présentation
			uint32 rtvHeapSize = 1024; ///< taille du tas des vues de cible de couleur
			uint32 dsvHeapSize = 256; ///< taille du tas des vues de profondeur
			/// @brief CBV/SRV/UAV : NKRenderer alloue beaucoup de descripteurs (UBO par draw,
			/// textures bindless, IBL, shadow…) et l'allocateur de heap actuel ne libère
			/// pas les slots (allocated ne fait que croître). Heap large pour éviter le
			/// débordement (handle hors-limites = "Removing Device"). À terme : free-list.
			uint32 srvHeapSize = 65536;
			uint32 samplerHeapSize = 256; ///< taille du tas des échantillonneurs
			uint32 preferredAdapter = UINT32_MAX; ///< indice de la carte voulue ; UINT32_MAX : choix automatique
			bool enableComputeQueue = true; ///< vrai : crée une file de calcul
	};

	/**
	 * @struct NkMetalDesc
	 * @brief Options du dorsal Metal : validation, vsync, échantillons, sRGB, et la couche CAMetalLayer reçue.
	 */
	struct NkMetalDesc {
			bool validation = false; ///< vrai : couche de validation active
			bool vsync = true; ///< vrai : présentation synchronisée avec l'écran
			uint32 sampleCount = 1; ///< échantillons d'anticrénelage
			bool srgb = true; ///< vrai : la surface est codée en sRGB
			// Handles natifs fournis par l'appelant (fenetre/canvas). Le device RHI ne
			// cree PAS la surface : il la recoit. Opaques (void*) pour rester hors ObjC
			// et garder NKRHI ignorant de la couche fenetrage / de NKCanvas.
			void *metalLayer = nullptr;		 ///< CAMetalLayer*
			void *preferredDevice = nullptr; ///< id<MTLDevice> (optionnel; sinon defaut systeme)
	};

	/**
	 * @struct NkSoftwareDesc
	 * @brief Options du dorsal logiciel : fils de rendu (0 : autant que de cœurs), SSE, format de pixel.
	 */
	struct NkSoftwareDesc {
			bool threading = true; ///< vrai : le rendu logiciel se répartit sur plusieurs fils
			uint32 threadCount = 0; ///< 0 = hardware_concurrency
			bool useSSE = true; ///< vrai : utilise les instructions vectorielles du processeur
			uint32 pixelFormat = 0; ///< 0 = RGBA8
	};

	/**
	 * @struct NkComputeActivationDesc
	 * @brief Activation du calcul (compute) par API.
	 * @note enable vaut faux par défaut, ce qui veut dire « non réglé » : les dorsaux laissent alors le calcul actif
	 *       (voir NkDeviceInitComputeEnabledForApi). Mettre enable à vrai pour que les interrupteurs par API comptent.
	 */
	struct NkComputeActivationDesc {
			/// @brief vrai : les interrupteurs par API comptent ; faux : non réglé, le calcul reste actif
			bool enable = false;
			bool opengl = true; ///< calcul permis avec OpenGL
			bool vulkan = true; ///< calcul permis avec Vulkan
			bool directx11 = true; ///< calcul permis avec DirectX 11
			bool directx12 = true; ///< calcul permis avec DirectX 12
			bool metal = true; ///< calcul permis avec Metal
			bool software = true; ///< calcul permis avec le rendu logiciel
	};

#if defined(NKENTSEU_PLATFORM_WINDOWS)

	/**
	 * @enum NkPFDFlags
	 * @brief Drapeaux PIXELFORMATDESCRIPTOR de Windows, pour le format de secours de WGL.
	 */
	enum class NkPFDFlags : uint32 {
		NK_PFDFlags_Draw_To_Window = 0x00000004, ///< le format peut dessiner dans une fenêtre
		NK_PFDFlags_Draw_To_Bitmap = 0x00000008, ///< le format peut dessiner dans une image en mémoire
		NK_PFDFlags_Support_OpenGL = 0x00000020, ///< le format accepte OpenGL
		NK_PFDFlags_Double_Buffer = 0x00000001, ///< double tampon
		NK_PFDFlags_Stereo = 0x00000002, ///< rendu stéréoscopique
		NK_PFDFlags_Swap_Exchange = 0x00000200, ///< l'échange de tampons les permute
		NK_PFDFlags_Swap_Copy = 0x00000400, ///< l'échange de tampons copie
		NK_PFDFlags_Default = 0x00000004 | 0x00000020 | 0x00000001, ///< fenêtre, OpenGL et double tampon
		NK_PFDFlags_Default_Single = 0x00000004 | 0x00000020 ///< fenêtre et OpenGL, simple tampon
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
			uint8 colorBits = 32; ///< bits de couleur
			uint8 alphaBits = 8; ///< bits d'alpha
			uint8 depthBits = 24; ///< bits de profondeur
			uint8 stencilBits = 8; ///< bits de pochoir
			uint8 accumBits = 0; ///< bits d'accumulation
			uint8 auxBuffers = 0; ///< nombre de tampons auxiliaires
			uint16 version = 1; ///< version de la structure du système
			NkPFDPixelType pixelType = NkPFDPixelType::NK_PFDPixelType_RGBA; ///< sorte de pixel
			NkPFDFlags flags = NkPFDFlags::NK_PFDFlags_Default; ///< drapeaux du format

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
		NK_GLContextFlags_None = 0, ///< aucun drapeau
		NK_GLContextFlags_Debug = 1 << 0, ///< contexte de débogage
		NK_GLContextFlags_Forward_Compat = 1 << 1, ///< contexte compatible vers l'avant (sans fonctions dépréciées)
		NK_GLContextFlags_Robust_Access = 1 << 2, ///< accès robuste aux tampons
		NK_GLContextFlags_No_Error = 1 << 3 ///< contexte sans rapport d'erreur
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
		NK_GLSwapInterval_Immediate = 0, ///< présentation immédiate
		NK_GLSwapInterval_VSync = 1, ///< synchronisée avec l'écran
		NK_GLSwapInterval_Adaptive_VSync = -1 ///< synchronisée, sauf si l'image est en retard
	};

	/**
	 * @struct NkGLXHints
	 * @brief Indications pour GLX (Linux X11) : stéréo, tampon flottant, fenêtre transparente, bits par canal.
	 */
	struct NkGLXHints {
			bool stereoRendering = false; ///< rendu stéréoscopique
			bool floatingPointFB = false; ///< tampon d'image en flottants
			bool transparentWindow = false; ///< fenêtre à fond transparent
			bool allowPixmap = false; ///< autorise le rendu dans une image du serveur
			bool allowPbuffer = false; ///< autorise le rendu dans un tampon hors écran
			int32 redBits = 8; ///< bits de rouge
			int32 greenBits = 8; ///< bits de vert
			int32 blueBits = 8; ///< bits de bleu
			int32 alphaBits = 8; ///< bits d'alpha
	};

	/**
	 * @struct NkEGLHints
	 * @brief Indications pour EGL (Android, Wayland) : bits par canal, pbuffer, conformité OpenGL.
	 */
	struct NkEGLHints {
			int32 redBits = 8; ///< bits de rouge
			int32 greenBits = 8; ///< bits de vert
			int32 blueBits = 8; ///< bits de bleu
			int32 alphaBits = 8; ///< bits d'alpha
			bool bindToTextureRGBA = false; ///< la surface peut se lier comme texture à quatre canaux
			bool pbufferSurface = false; ///< surface hors écran
			bool openGLConformant = false; ///< exige une configuration conforme à OpenGL
	};

	/**
	 * @struct NkOpenGLRuntimeOptions
	 * @brief Options d'exécution d'OpenGL : chargement des fonctions, vérification de version, rappel de débogage.
	 */
	struct NkOpenGLRuntimeOptions {
			bool autoLoadEntryPoints = false; ///< vrai : charge les points d'entrée d'OpenGL à la création
			bool validateVersion = true; ///< vrai : vérifie que la version obtenue est celle demandée
			bool installDebugCallback = true; ///< vrai : installe le rappel de débogage
			uint32 debugSeverityLevel = 2; ///< niveau de gravité des messages de débogage rapportés
	};

	/**
	 * @struct NkOpenGLDesc
	 * @brief Options du dorsal OpenGL : version, profil, drapeaux, format du framebuffer, intervalle, indications.
	 */
	struct NkOpenGLDesc {
			int32 majorVersion = 4; ///< version majeure demandée
			int32 minorVersion = 6; ///< version mineure demandée
			NkGLProfile profile = NkGLProfile::NK_GLProfile_Core; ///< profil du contexte
			/// @brief drapeaux du contexte
			NkGLContextFlags contextFlags = NkGLContextFlags::NK_GLContextFlags_Forward_Compat;

			int32 colorBits = 32; ///< bits de couleur au total
			int32 redBits = 8; ///< bits de rouge
			int32 greenBits = 8; ///< bits de vert
			int32 blueBits = 8; ///< bits de bleu
			int32 alphaBits = 8; ///< bits d'alpha
			int32 depthBits = 24; ///< bits de profondeur
			int32 stencilBits = 8; ///< bits de pochoir
			int32 msaaSamples = 0; ///< échantillons d'anticrénelage ; 0 : aucun
			bool srgbFramebuffer = true; ///< vrai : tampon d'image codé en sRGB
			bool doubleBuffer = true; ///< vrai : double tampon
			bool accumBuffer = false; ///< vrai : tampon d'accumulation

			/// @brief intervalle d'échange des tampons
			NkGLSwapInterval swapInterval = NkGLSwapInterval::NK_GLSwapInterval_VSync;
			NkOpenGLRuntimeOptions runtime; ///< options d'exécution

			/// @brief format de pixel de repli sous Windows
			NkWGLFallbackPixelFormat wglFallback = NkWGLFallbackPixelFormat::Standard();
			NkGLXHints glxHints; ///< indices propres à GLX
			NkEGLHints eglHints; ///< indices propres à EGL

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
			NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_None; ///< API graphique demandée
			NkOpenGLDesc opengl; ///< réglages d'OpenGL
			NkVulkanDesc vulkan; ///< réglages de Vulkan
			NkDirectX11Desc dx11; ///< réglages de DirectX 11
			NkDirectX12Desc dx12; ///< réglages de DirectX 12
			NkMetalDesc metal; ///< réglages de Metal
			NkSoftwareDesc software; ///< réglages du rendu logiciel
			NkComputeActivationDesc compute; ///< activation du calcul par dorsal
			NkGpuSelectionDesc gpu; ///< choix de la carte

			// ── Format/espace colorimétrique GLOBAL du swapchain (cross-API) ─────────
			/// @brief Une seule source de vérité, honorée par TOUS les backends (GL/VK/DX11/DX12)
			/// pour un rendu identique cross-backend. Enum (extensible HDR/10-bit) plutôt
			/// que bool. Remplace les anciens champs par-API (vulkan.srgbSwapchain /
			/// opengl.srgbFramebuffer / metal.srgb) qui ne sont plus lus par les devices.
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
