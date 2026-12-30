// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkRHI_Device_VK.cpp — Backend Vulkan du NkIDevice
// =============================================================================
#ifdef NK_RHI_VK_ENABLED
#include "NkVulkanDevice.h"
#include "NkVulkanCommandBuffer.h"
#include "NKRHI/Core/NkGpuPolicy.h"
#include "NKSL/NKSL.h"
#include "NKLogger/NkLog.h"
#include "NKRHI/Core/NkOrphanBindings.h" // (02/12/2026)
#include "NKMemory/NkAllocator.h"
#include "NKContainers/Associative/NkSet.h"
#include <cstring>
#include <cstdlib> // getenv (NK_VK_MAILBOX : présent mode opt-in)
#include <algorithm>
#include <cmath>

#include "NKPlatform/NkPlatformDetect.h"

#ifdef VK_USE_PLATFORM_ANDROID_KHR
#ifdef NKENTSEU_PLATFORM_ANDROID
#include <vulkan/vulkan_android.h>
#include <android/native_window.h>
#endif
#endif

#if defined(NKENTSEU_PLATFORM_HARMONYOS)
#include <vulkan/vulkan_ohos.h>
#endif

#define NK_VK_LOG(...) logger_src.Infof("[NkRHI_VK] " __VA_ARGS__)
// 🔴 UNE ERREUR SE JOURNALISE AU NIVEAU ERREUR. Jusqu'au 2026-09-07 cette
// macro appelait `Infof` : le `[ERR]` n'etait que du TEXTE dans le message,
// invisible a tout filtre de niveau. Mesure ce jour-la : les CINQ dorsaux du
// RHI faisaient pareil, pour 126 sites d'erreur au total, aucun au bon
// niveau. C'est ainsi qu'un shader refuse par le pilote a pu vivre invisible
// assez longtemps pour que Rodolf regle un parametre mort.
#define NK_VK_ERR(...) logger_src.Errorf("[NkRHI_VK][ERR] " __VA_ARGS__)
#define NK_VK_CHECK(r)                                                                                                 \
	do {                                                                                                               \
		VkResult _r = (r);                                                                                             \
		if (_r != VK_SUCCESS) {                                                                                        \
			NK_VK_ERR("VkResult=%d at %s:%d\n", (int)_r, __FILE__, __LINE__);                                          \
		}                                                                                                              \
	} while (0)
#define NK_VK_CHECKRET(r, msg)                                                                                         \
	do {                                                                                                               \
		VkResult _r = (r);                                                                                             \
		if (_r != VK_SUCCESS) {                                                                                        \
			NK_VK_ERR(msg " (err=%d)\n", (int)_r);                                                                     \
			return false;                                                                                              \
		}                                                                                                              \
	} while (0)

namespace nkentseu {
	namespace {

		int ScoreVkDevice(const VkPhysicalDeviceProperties &props, NkGpuPreference pref) {
			int score = 0;
			switch (pref) {
				case NkGpuPreference::NK_GpuPreference_High_Performance:
					if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
						score += 2000;
					if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
						score += 500;
					break;
				case NkGpuPreference::NK_GpuPreference_Low_Power:
					if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
						score += 2000;
					if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
						score += 200;
					break;
				case NkGpuPreference::NK_GpuPreference_Default:
				default:
					if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
						score += 1000;
					if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
						score += 900;
					break;
			}
			if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) {
				score -= 10000;
			}
			score += static_cast<int>(props.limits.maxImageDimension2D);
			return score;
		}

		bool HasCStr(const NkVector<const char *> &arr, const char *value) {
			for (uint32 i = 0; i < arr.Size(); ++i) {
				if (std::strcmp(arr[i], value) == 0)
					return true;
			}
			return false;
		}

		// ── Debug messenger ──────────────────────────────────────────────────
		// Callback invoque par les validation layers Vulkan. On route vers
		// NkLog avec un mapping severite -> NkLogLevel. Le source (file/line)
		// pointe sur ce callback : pas grave, le message contient deja l'ID
		// VUID + le contexte (object, handle).
		VKAPI_ATTR VkBool32 VKAPI_CALL VkDebugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
													   VkDebugUtilsMessageTypeFlagsEXT /*types*/,
													   const VkDebugUtilsMessengerCallbackDataEXT *data,
													   void * /*userData*/) {
			if (!data || !data->pMessage)
				return VK_FALSE;
			const char *msg = data->pMessage;
			const char *tag = "[NkRHI_VK][validation]";
			if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
				logger.Error("{0} {1}", tag, msg);
			} else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
				logger.Warn("{0} {1}", tag, msg);
			} else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) {
				logger.Debug("{0} {1}", tag, msg);
			} else {
				logger.Trace("{0} {1}", tag, msg);
			}
			return VK_FALSE; // ne pas abort le call Vulkan qui a declenche le message
		}

		bool CreateVkDebugMessenger(VkInstance instance, VkDebugUtilsMessengerEXT *outMessenger) {
			auto pfn =
				(PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
			if (!pfn)
				return false;
			VkDebugUtilsMessengerCreateInfoEXT ci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
			ci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT |
								 VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
								 VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;
			ci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
							 VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
							 VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
			ci.pfnUserCallback = VkDebugCallback;
			return pfn(instance, &ci, nullptr, outMessenger) == VK_SUCCESS;
		}

		void DestroyVkDebugMessenger(VkInstance instance, VkDebugUtilsMessengerEXT messenger) {
			if (messenger == VK_NULL_HANDLE)
				return;
			auto pfn =
				(PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
			if (pfn)
				pfn(instance, messenger, nullptr);
		}

	} // namespace

	// =============================================================================
	NkVulkanDevice::~NkVulkanDevice() {
		if (mIsValid)
			Shutdown();
	}

	// =============================================================================
	bool NkVulkanDevice::Initialize(const NkDeviceInitInfo &init) {
		NkGLSLCompilerInit();
		mInit = init;
		NkGpuPolicy::ApplyPreContext(mInit.context);
		const NkVulkanDesc &vkdesc = mInit.context.vulkan;

		mWidth = NkDeviceInitWidth(init);
		mHeight = NkDeviceInitHeight(init);
		if (mWidth == 0)
			mWidth = 1280;
		if (mHeight == 0)
			mHeight = 720;

		VkApplicationInfo appInfo{VK_STRUCTURE_TYPE_APPLICATION_INFO};
		appInfo.pApplicationName = vkdesc.appName ? vkdesc.appName : "Nkentseu";
		appInfo.applicationVersion = vkdesc.appVersion;
		appInfo.pEngineName = vkdesc.engineName ? vkdesc.engineName : "NkEngine";
		appInfo.engineVersion = 1;
		// (13/11/2026, plan RTX etape 1) les structures d'acceleration demandent Vulkan 1.2 (bufferDeviceAddress,
		// SPIR-V 1.4) : 1.2 quand NkVulkanDesc.rayTracing est demande, 1.1 sinon (comme avant)
		appInfo.apiVersion =
			vkdesc.apiVersion != 0 ? vkdesc.apiVersion : (vkdesc.rayTracing ? VK_API_VERSION_1_2 : VK_API_VERSION_1_1);

		uint32_t extensionCount = 0;
		vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);
		mExtensions.Resize(extensionCount);
		vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, mExtensions.Data());

		for (const auto &extension : mExtensions) {
			logger.Info("{0}", extension.extensionName);
		}

		NkVector<const char *> instanceExts;
		instanceExts.PushBack(VK_KHR_SURFACE_EXTENSION_NAME);
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		instanceExts.PushBack(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);
#elif defined(NKENTSEU_WINDOWING_XLIB)
		instanceExts.PushBack(VK_KHR_XLIB_SURFACE_EXTENSION_NAME);
#elif defined(NKENTSEU_WINDOWING_XCB)
		instanceExts.PushBack(VK_KHR_XCB_SURFACE_EXTENSION_NAME);
#elif defined(NKENTSEU_WINDOWING_WAYLAND)
		instanceExts.PushBack(VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME);
#elif defined(NKENTSEU_PLATFORM_ANDROID)
		instanceExts.PushBack(VK_KHR_ANDROID_SURFACE_EXTENSION_NAME);
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		instanceExts.PushBack("VK_OHOS_surface");
#elif defined(NKENTSEU_PLATFORM_MACOS)
		instanceExts.PushBack(VK_EXT_METAL_SURFACE_EXTENSION_NAME);
		instanceExts.PushBack(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
		instanceExts.PushBack(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
#else
		NK_VK_ERR("Unsupported platform for Vulkan surface creation in this build\n");
		return false;
#endif
		if (vkdesc.debugMessenger && !HasCStr(instanceExts, VK_EXT_DEBUG_UTILS_EXTENSION_NAME)) {
			instanceExts.PushBack(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
		}
		for (uint32 i = 0; i < vkdesc.extraInstanceExtCount; ++i) {
			const char *ext = vkdesc.extraInstanceExt[i];
			if (ext && !HasCStr(instanceExts, ext)) {
				instanceExts.PushBack(ext);
			}
		}

		uint32_t layerCount;
		vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

		// (25/12/2026) Le conteneur maison, comme les autres listes du fichier : std::vector n'avait pas son
		// en-tête <vector> (il n'arrivait que par une inclusion transitive) et la bibliothèque standard n'a pas
		// sa place dans le code Nkentseu. Avant :
		//   std::vector<VkLayerProperties> availableLayers(layerCount);
		//   vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());
		NkVector<VkLayerProperties> availableLayers(layerCount);
		vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.Data());

		for (const auto &layer : availableLayers) {
			logger.Info("{0}", layer.layerName);
		}

		NkVector<const char *> layers;
		if (vkdesc.validationLayers) {
			// Ne demander la couche que si elle est réellement disponible : sinon
			// vkCreateInstance échoue avec VK_ERROR_LAYER_NOT_PRESENT.
			bool hasValidation = false;
			for (const auto &layer : availableLayers) {
				if (strcmp(layer.layerName, "VK_LAYER_KHRONOS_validation") == 0) {
					hasValidation = true;
					break;
				}
			}
			if (hasValidation) {
				layers.PushBack("VK_LAYER_KHRONOS_validation");
			} else {
				NK_VK_LOG("Validation layer demandée mais absente -> ignorée\n");
			}
		}

		VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
		ici.pApplicationInfo = &appInfo;
		ici.enabledExtensionCount = (uint32)instanceExts.Size();
		ici.ppEnabledExtensionNames = instanceExts.Data();
		ici.enabledLayerCount = (uint32)layers.Size();
		ici.ppEnabledLayerNames = layers.Empty() ? nullptr : layers.Data();

		// ── Synchronization validation (DIAG) ────────────────────────────────
		// Quand la validation est demandée, on active aussi la SYNCHRONIZATION
		// VALIDATION : c'est elle qui détecte les hazards read-after-write /
		// write-after-read sur buffers/images (ex. un UBO écrit par WriteBuffer
		// pendant que le GPU le lit, ou un descriptor set mis à jour in-flight).
		// Chaîné via VkValidationFeaturesEXT dans pNext de l'instance. Inoffensif
		// si la couche n'est pas chargée (layers vide -> pNext ignoré côté loader).
		VkValidationFeatureEnableEXT syncEnables[] = {
			VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT,
		};
		VkValidationFeaturesEXT valFeatures{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
		if (vkdesc.validationLayers && !layers.Empty()) {
			valFeatures.enabledValidationFeatureCount = 1;
			valFeatures.pEnabledValidationFeatures = syncEnables;
			ici.pNext = &valFeatures;
		}
		NK_VK_CHECKRET(vkCreateInstance(&ici, nullptr, &mInstance), "vkCreateInstance");

		// Debug messenger : route les validation layers vers NkLog (severity -> level).
		// Necessite VK_EXT_debug_utils dans instanceExts (ajoute plus haut si debugMessenger=true).
		if (vkdesc.debugMessenger && HasCStr(instanceExts, VK_EXT_DEBUG_UTILS_EXTENSION_NAME)) {
			if (!CreateVkDebugMessenger(mInstance, &mDebugMessenger)) {
				NK_VK_LOG("Debug messenger non cree (procAddr manquant)\n");
			} else {
				NK_VK_LOG("Debug messenger actif (validation -> NkLog)\n");
			}
		}

#if defined(NKENTSEU_PLATFORM_WINDOWS)
		// Headless / compute-only : pas de HWND -> pas de surface (mSurface reste
		// VK_NULL_HANDLE). La sélection GPU + le swapchain sont gatés sur mSurface
		// plus bas, donc le chemin FENÊTRÉ (hwnd != null) reste identique.
		if (init.surface.hwnd) {
			VkWin32SurfaceCreateInfoKHR sci{};
			sci.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
			sci.hinstance = init.surface.hinstance ? init.surface.hinstance : GetModuleHandleW(nullptr);
			sci.hwnd = init.surface.hwnd;
			NK_VK_CHECK(vkCreateWin32SurfaceKHR(mInstance, &sci, nullptr, &mSurface));
		} else {
			NK_VK_LOG("Mode headless (pas de HWND) : Vulkan compute sans surface/swapchain\n");
		}
#elif defined(NKENTSEU_WINDOWING_XLIB)
		// Headless / compute-only : meme garde que la branche Windows ci-dessus.
		// Sans elle, vkCreateXlibSurfaceKHR recevait dpy=nullptr et le pilote
		// dereferencait le Display -> SEGFAULT avant toute lecture de checkpoint.
		// C'est exactement le chemin qu'emprunte NKIlyana (entrainement sans fenetre).
		if (init.surface.display && init.surface.window) {
			VkXlibSurfaceCreateInfoKHR sci{};
			sci.sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
			sci.dpy = static_cast<Display *>(init.surface.display);
			sci.window = (::Window)init.surface.window;
			NK_VK_CHECK(vkCreateXlibSurfaceKHR(mInstance, &sci, nullptr, &mSurface));
		} else {
			NK_VK_LOG("Mode headless (pas de Display X11) : Vulkan compute sans surface/swapchain\n");
		}
#elif defined(NKENTSEU_WINDOWING_XCB)
		// Headless / compute-only : voir la note de la branche XLIB.
		if (init.surface.connection && init.surface.window) {
			VkXcbSurfaceCreateInfoKHR sci{};
			sci.sType = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR;
			sci.connection = static_cast<xcb_connection_t *>(init.surface.connection);
			sci.window = (xcb_window_t)init.surface.window;
			NK_VK_CHECK(vkCreateXcbSurfaceKHR(mInstance, &sci, nullptr, &mSurface));
		} else {
			NK_VK_LOG("Mode headless (pas de connexion XCB) : Vulkan compute sans surface/swapchain\n");
		}
#elif defined(NKENTSEU_WINDOWING_WAYLAND)
		// Headless / compute-only : voir la note de la branche XLIB.
		if (init.surface.display && init.surface.surface) {
			VkWaylandSurfaceCreateInfoKHR sci{};
			sci.sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR;
			sci.display = static_cast<wl_display *>(init.surface.display);
			sci.surface = static_cast<wl_surface *>(init.surface.surface);
			NK_VK_CHECK(vkCreateWaylandSurfaceKHR(mInstance, &sci, nullptr, &mSurface));
		} else {
			NK_VK_LOG("Mode headless (pas de wl_display) : Vulkan compute sans surface/swapchain\n");
		}
#elif defined(NKENTSEU_PLATFORM_ANDROID)
		VkAndroidSurfaceCreateInfoKHR sci{};
		sci.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
		sci.window = static_cast<ANativeWindow *>(init.surface.nativeWindow);
		NK_VK_CHECK(vkCreateAndroidSurfaceKHR(mInstance, &sci, nullptr, &mSurface));
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		{
			OHNativeWindow *ohWin = static_cast<OHNativeWindow *>(init.surface.ohNativeWindow);
			if (!ohWin) {
				NK_VK_ERR("OHNativeWindow manquant (fourni par NkHarmonyOnSurfaceCreated)\n");
				return false;
			}

#if defined(VK_OHOS_surface)
			// Chemin standard NDK OHOS
			VkSurfaceCreateInfoOHOS sci{};
			sci.sType = VK_STRUCTURE_TYPE_SURFACE_CREATE_INFO_OHOS;
			sci.window = ohWin;
			NK_VK_CHECK(vkCreateSurfaceOHOS(mInstance, &sci, nullptr, &mSurface));
#else
			// VK_OHOS_surface non disponible → erreur explicite
			NK_VK_ERR("VK_OHOS_surface non disponible. Mettre à jour le NDK OHOS ou utiliser OpenGL ES.\n");
			return false;
#endif
		}
#elif defined(NKENTSEU_PLATFORM_MACOS)
		VkMetalSurfaceCreateInfoEXT sci{};
		sci.sType = VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT;
		sci.pLayer = static_cast<const CAMetalLayer *>(init.surface.metalLayer);
		NK_VK_CHECK(vkCreateMetalSurfaceEXT(mInstance, &sci, nullptr, &mSurface));
#else
		NK_VK_ERR("No Vulkan surface impl for this platform\n");
		return false;
#endif

		uint32 gpuCount = 0;
		NK_VK_CHECKRET(vkEnumeratePhysicalDevices(mInstance, &gpuCount, nullptr), "vkEnumeratePhysicalDevices(count)");
		if (gpuCount == 0) {
			NK_VK_ERR("No Vulkan GPU detected\n");
			return false;
		}

		NkVector<VkPhysicalDevice> gpus(gpuCount);
		NK_VK_CHECKRET(vkEnumeratePhysicalDevices(mInstance, &gpuCount, gpus.Data()),
					   "vkEnumeratePhysicalDevices(list)");

		// XR : le runtime OpenXR impose SON GPU pour cette instance (voir
		// NkVulkanDesc.pickPhysicalDevice). La sélection est restreinte à ce
		// candidat, mais les vérifications queues/extensions restent : mieux
		// vaut échouer en le disant qu'accepter un GPU inutilisable.
		VkPhysicalDevice forcedGpu = VK_NULL_HANDLE;
		if (vkdesc.pickPhysicalDevice != nullptr) {
			forcedGpu = static_cast<VkPhysicalDevice>(
				vkdesc.pickPhysicalDevice(static_cast<void *>(mInstance), vkdesc.pickPhysicalDeviceUser));
			if (forcedGpu != VK_NULL_HANDLE) {
				NK_VK_LOG("Physical device impose par le crochet XR (pickPhysicalDevice)\n");
			}
		}

		int bestScore = -1000000;
		const uint32 preferredAdapterIndex =
			(vkdesc.preferredAdapterIndex != UINT32_MAX)
				? vkdesc.preferredAdapterIndex
				: ((mInit.context.gpu.adapterIndex >= 0) ? static_cast<uint32>(mInit.context.gpu.adapterIndex)
														 : UINT32_MAX);
		const NkGpuVendor vendorPreference = mInit.context.gpu.vendorPreference;
		const bool strictVendor = vendorPreference != NkGpuVendor::NK_GpuVendor_Any;

		for (uint32 g = 0; g < gpuCount; ++g) {
			if (forcedGpu != VK_NULL_HANDLE && gpus[g] != forcedGpu) {
				continue;
			}
			if (preferredAdapterIndex != UINT32_MAX && g != preferredAdapterIndex) {
				continue;
			}
			VkPhysicalDevice gpu = gpus[g];

			VkPhysicalDeviceProperties props{};
			vkGetPhysicalDeviceProperties(gpu, &props);
			if (!mInit.context.gpu.allowSoftwareAdapter && props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) {
				continue;
			}
			if (strictVendor && !NkGpuPolicy::MatchesVendorPciId(props.vendorID, vendorPreference)) {
				continue;
			}

			uint32 extCount = 0;
			vkEnumerateDeviceExtensionProperties(gpu, nullptr, &extCount, nullptr);
			NkVector<VkExtensionProperties> exts(extCount);
			vkEnumerateDeviceExtensionProperties(gpu, nullptr, &extCount, exts.Data());

			// En headless (mSurface == NULL), l'extension swapchain n'est pas requise.
			bool hasSwapchain = false;
			for (uint32 e = 0; e < exts.Size(); ++e) {
				if (std::strcmp(exts[e].extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0) {
					hasSwapchain = true;
					break;
				}
			}
			if (mSurface != VK_NULL_HANDLE && !hasSwapchain)
				continue;

			uint32 qCount = 0;
			vkGetPhysicalDeviceQueueFamilyProperties(gpu, &qCount, nullptr);
			NkVector<VkQueueFamilyProperties> qprops(qCount);
			vkGetPhysicalDeviceQueueFamilyProperties(gpu, &qCount, qprops.Data());

			uint32 graphics = UINT32_MAX;
			uint32 present = UINT32_MAX;
			uint32 compute = UINT32_MAX;
			for (uint32 i = 0; i < qCount; ++i) {
				if ((qprops[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && graphics == UINT32_MAX)
					graphics = i;
				if ((qprops[i].queueFlags & VK_QUEUE_COMPUTE_BIT) && compute == UINT32_MAX)
					compute = i;
				if (mSurface != VK_NULL_HANDLE) {
					VkBool32 canPresent = VK_FALSE;
					vkGetPhysicalDeviceSurfaceSupportKHR(gpu, i, mSurface, &canPresent);
					if (canPresent && present == UINT32_MAX)
						present = i;
				}
			}

			// Headless : une queue graphics (ou compute) suffit ; sinon il faut present.
			const bool presentOk = (mSurface == VK_NULL_HANDLE) || (present != UINT32_MAX);
			const uint32 gfxOrCompute = (graphics != UINT32_MAX) ? graphics : compute;
			if (gfxOrCompute != UINT32_MAX && presentOk) {
				const int score = ScoreVkDevice(props, mInit.context.gpu.preference);
				if (score > bestScore) {
					bestScore = score;
					mPhysicalDevice = gpu;
					mGraphicsFamily = gfxOrCompute;
					mPresentFamily = present;
					mComputeFamily = (compute != UINT32_MAX) ? compute : gfxOrCompute;
				}
			}
		}

		if (!mPhysicalDevice || mGraphicsFamily == UINT32_MAX ||
			(mSurface != VK_NULL_HANDLE && mPresentFamily == UINT32_MAX)) {
			NK_VK_ERR("No Vulkan GPU supports required queues/swapchain\n");
			return false;
		}
		// (11/12/2026) La carte RETENUE se dit. Un apprenant a fenetre noire envoyait son
		// journal ; il n'y avait pas le nom de la carte, et sur un portable a deux cartes on ne savait pas
		// laquelle dessinait. NK_GPU (NkDeviceFactory) permet d'en choisir une autre.
		{
			VkPhysicalDeviceProperties isKept{};
			vkGetPhysicalDeviceProperties(mPhysicalDevice, &isKept);
			const char *genre = (isKept.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)		? "dediee"
								: (isKept.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) ? "integree"
								: (isKept.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU)			? "logicielle"
																								: "autre";
			NK_VK_LOG("carte retenue : %s (%s, %u carte(s) vue(s) ; NK_GPU pour en choisir une autre)\n",
					  isKept.deviceName, genre, gpuCount);
		}
		if (!CreateLogicalDevice()) {
			return false;
		}

		// ── Descriptor pool global ────────────────────────────────────────────────
		// NkVSM v0 (2026-05-23) : pool agrandi pour supporter
		// kMaxObjectsPerFrame * mFramesInFlight = 1024 * 3 = 3072 ObjectSets
		// (un par draw call pour ring multi-frame), plus les autres rings
		// (mGlobalSetRing, mGlobalSetMirrorRing, etc).
		// (21/12/2026) les tailles et la creation sont DEPLACEES dans OpenDescPool, sans changement : un pool
		// plein en ouvre un autre (AllocateDescriptorSet)
		if (!OpenDescPool())
			return false;

		// ── Command pool one-shot ────────────────────────────────────────────────
		VkCommandPoolCreateInfo cpci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
		cpci.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
		cpci.queueFamilyIndex = mGraphicsFamily;
		NK_VK_CHECKRET(vkCreateCommandPool(mDevice, &cpci, nullptr, &mOneShotPool), "vkCreateCommandPool (one-shot)");

		// ── Frame data ────────────────────────────────────────────────────────────
		for (uint32 i = 0; i < MAX_FRAMES; i++) {
			VkCommandPoolCreateInfo fcp{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
			fcp.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
			fcp.queueFamilyIndex = mGraphicsFamily;
			NK_VK_CHECK(vkCreateCommandPool(mDevice, &fcp, nullptr, &mFrames[i].cmdPool));

			VkCommandBufferAllocateInfo cbai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
			cbai.commandPool = mFrames[i].cmdPool;
			cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
			cbai.commandBufferCount = 1;
			NK_VK_CHECK(vkAllocateCommandBuffers(mDevice, &cbai, &mFrames[i].cmdBuffer));

			VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
			fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
			NK_VK_CHECK(vkCreateFence(mDevice, &fi, nullptr, &mFrames[i].inFlightFence));

			VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
			NK_VK_CHECK(vkCreateSemaphore(mDevice, &si, nullptr, &mFrames[i].imageAvailable));
			NK_VK_CHECK(vkCreateSemaphore(mDevice, &si, nullptr, &mFrames[i].renderFinished));
		}

		// ── Swapchain (uniquement si on a une surface — pas en headless) ───────────
		if (mSurface != VK_NULL_HANDLE)
			CreateSwapchain(mWidth, mHeight);
		QueryCaps();

		mIsValid = true;
		NK_VK_LOG("Initialisé (%u×%u, %u frames in flight)\n", mWidth, mHeight, MAX_FRAMES);
		return true;
	}

	bool NkVulkanDevice::CreateLogicalDevice() {
		const float queuePriority = 1.0f;
		const NkVulkanDesc &vkdesc = mInit.context.vulkan;
		NkSet<uint32> queueFamilies;
		queueFamilies.Insert(mGraphicsFamily);
		// Present-family uniquement si on a une surface (pas en headless/compute).
		if (mSurface != VK_NULL_HANDLE && mPresentFamily != UINT32_MAX) {
			queueFamilies.Insert(mPresentFamily);
		}
		if (vkdesc.enableComputeQueue) {
			queueFamilies.Insert(mComputeFamily);
		}
		NkVector<VkDeviceQueueCreateInfo> queueInfos;
		queueInfos.Reserve(queueFamilies.Size());
		for (uint32 family : queueFamilies) {
			VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
			qci.queueFamilyIndex = family;
			qci.queueCount = 1;
			qci.pQueuePriorities = &queuePriority;
			queueInfos.PushBack(qci);
		}

		NkVector<const char *> deviceExts;
		// Extension swapchain requise seulement si on présente (pas en headless).
		if (mSurface != VK_NULL_HANDLE)
			deviceExts.PushBack(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
		// descriptor_indexing : requis pour UPDATE_AFTER_BIND_BIT sur les
		// descriptor pools/layouts. Promu core en Vulkan 1.2 mais le validator
		// exige toujours l'extension explicitement listee (VUID-VkDescriptor*-flags-parameter).
		deviceExts.PushBack(VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME);
		for (uint32 i = 0; i < vkdesc.extraDeviceExtCount; ++i) {
			const char *ext = vkdesc.extraDeviceExt[i];
			if (ext && !HasCStr(deviceExts, ext)) {
				deviceExts.PushBack(ext);
			}
		}
		// Activer les features couramment utilisees par le renderer si dispo sur
		// la carte. samplerAnisotropy : utilise par NkSamplerDesc::Anisotropic()
		// dans NkResources (sinon validation error VUID-...anisotropyEnable-01070).
		VkPhysicalDeviceFeatures supported{};
		vkGetPhysicalDeviceFeatures(mPhysicalDevice, &supported);
		VkPhysicalDeviceFeatures features{};
		if (supported.samplerAnisotropy)
			features.samplerAnisotropy = VK_TRUE;
		if (supported.fillModeNonSolid)
			features.fillModeNonSolid = VK_TRUE;
		if (supported.depthClamp)
			features.depthClamp = VK_TRUE;
		if (supported.depthBiasClamp)
			features.depthBiasClamp = VK_TRUE;
		if (supported.shaderClipDistance)
			features.shaderClipDistance = VK_TRUE;
		if (supported.shaderCullDistance)
			features.shaderCullDistance = VK_TRUE;
		if (supported.geometryShader)
			features.geometryShader = VK_TRUE;
		if (supported.tessellationShader)
			features.tessellationShader = VK_TRUE;
		if (supported.multiDrawIndirect)
			features.multiDrawIndirect = VK_TRUE;
		if (supported.wideLines)
			features.wideLines = VK_TRUE;

		// Vulkan 1.2 features : descriptor indexing UPDATE_AFTER_BIND. Permet
		// a vkUpdateDescriptorSets d'etre appele sur un set deja bindé a un
		// cmd buffer (sans cette feature, l'update invalide tout le cmd buffer
		// et fait planter les frames suivantes — VUID-...commandBuffer-recording).
		// On query d'abord pour ne pas activer si non supporté.
		VkPhysicalDeviceVulkan12Features feats12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
		VkPhysicalDeviceFeatures2 feats2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
		feats2.pNext = &feats12;
		// (13/11/2026, plan RTX etape 1) les structures d'acceleration et rayQuery, SEULEMENT sur demande
		// (NkVulkanDesc.rayTracing) : sans elle, la chaine des features et la liste des extensions restent celles
		// d'avant
		VkPhysicalDeviceAccelerationStructureFeaturesKHR featsAS{
			VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
		VkPhysicalDeviceRayQueryFeaturesKHR featsRQ{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
		const bool rtRequested = vkdesc.rayTracing && AdapterHasRTExtensions();
		if (rtRequested) {
			feats12.pNext = &featsAS;
			featsAS.pNext = &featsRQ;
		}
		// Résolution DYNAMIQUE : vkGetPhysicalDeviceFeatures2 (core 1.1) n'est pas
		// exporté par le loader Android avant l'API 26 -> un appel direct casse le
		// LINK des .so minSdk 24. On passe par vkGetInstanceProcAddr (core + suffixe
		// KHR de l'extension VK_KHR_get_physical_device_properties2 en repli).
		auto pGetFeatures2 =
			(PFN_vkGetPhysicalDeviceFeatures2)vkGetInstanceProcAddr(mInstance, "vkGetPhysicalDeviceFeatures2");
		if (!pGetFeatures2)
			pGetFeatures2 =
				(PFN_vkGetPhysicalDeviceFeatures2)vkGetInstanceProcAddr(mInstance, "vkGetPhysicalDeviceFeatures2KHR");
		if (pGetFeatures2)
			pGetFeatures2(mPhysicalDevice, &feats2);
		// Sans features2 (loader trop vieux) : feats12 reste à zéro -> aucune feature
		// 1.2 activée, chemin identique à un GPU qui ne les supporte pas.

		VkPhysicalDeviceVulkan12Features enabled12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
		// descriptorIndexing parent flag : requis par VUID-VkDeviceCreateInfo-ppEnabledExtensionNames-02833
		// quand VK_EXT_descriptor_indexing est dans la liste d'extensions.
		if (feats12.descriptorIndexing)
			enabled12.descriptorIndexing = VK_TRUE;
		if (feats12.descriptorBindingPartiallyBound)
			enabled12.descriptorBindingPartiallyBound = VK_TRUE;
		if (feats12.descriptorBindingSampledImageUpdateAfterBind)
			enabled12.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
		if (feats12.descriptorBindingStorageImageUpdateAfterBind)
			enabled12.descriptorBindingStorageImageUpdateAfterBind = VK_TRUE;
		if (feats12.descriptorBindingUniformBufferUpdateAfterBind)
			enabled12.descriptorBindingUniformBufferUpdateAfterBind = VK_TRUE;
		if (feats12.descriptorBindingStorageBufferUpdateAfterBind)
			enabled12.descriptorBindingStorageBufferUpdateAfterBind = VK_TRUE;

		// (13/11/2026, plan RTX etape 1) activees ensemble ou pas du tout
		VkPhysicalDeviceAccelerationStructureFeaturesKHR enabledAS{
			VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
		VkPhysicalDeviceRayQueryFeaturesKHR enabledRQ{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
		mRtActive = false;
		mRtUpdateAfterBind = false;
		if (rtRequested && feats12.bufferDeviceAddress && featsAS.accelerationStructure && featsRQ.rayQuery) {
			mRtActive = true;
			enabled12.bufferDeviceAddress = VK_TRUE;
			enabledAS.accelerationStructure = VK_TRUE;
			mRtUpdateAfterBind = featsAS.descriptorBindingAccelerationStructureUpdateAfterBind == VK_TRUE;
			if (mRtUpdateAfterBind)
				enabledAS.descriptorBindingAccelerationStructureUpdateAfterBind = VK_TRUE;
			enabledRQ.rayQuery = VK_TRUE;
			enabled12.pNext = &enabledAS;
			enabledAS.pNext = &enabledRQ;
			const char *rt[3] = {VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME,
								 VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME};
			for (uint32 k = 0; k < 3; ++k)
				if (!HasCStr(deviceExts, rt[k]))
					deviceExts.PushBack(rt[k]);
		}
		if (vkdesc.rayTracing)
			NK_VK_LOG(
				"RTX : structures d'acceleration %s (extensions %s, bufferDeviceAddress %d, accelerationStructure %d, "
				"rayQuery %d)\n",
				mRtActive ? "ACTIVES" : "non prises en charge", rtRequested ? "presentes" : "absentes",
				(int)feats12.bufferDeviceAddress, (int)featsAS.accelerationStructure, (int)featsRQ.rayQuery);

		VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
		dci.pNext = &enabled12; // chain Vulkan 1.2 features
		dci.queueCreateInfoCount = (uint32)queueInfos.Size();
		dci.pQueueCreateInfos = queueInfos.Data();
		dci.enabledExtensionCount = (uint32)deviceExts.Size();
		dci.ppEnabledExtensionNames = deviceExts.Data();
		dci.pEnabledFeatures = &features;

		NK_VK_CHECKRET(vkCreateDevice(mPhysicalDevice, &dci, nullptr, &mDevice), "vkCreateDevice");
		// (13/11/2026, plan RTX etape 1) les fonctions des extensions (le chargeur ne les exporte pas)
		if (mRtActive && !LoadRTFunctions()) {
			NK_VK_LOG("RTX : fonctions des structures d'acceleration introuvables -> non prises en charge\n");
			mRtActive = false;
		}

		vkGetDeviceQueue(mDevice, mGraphicsFamily, 0, &mGraphicsQueue);
		if (mSurface != VK_NULL_HANDLE && mPresentFamily != UINT32_MAX)
			vkGetDeviceQueue(mDevice, mPresentFamily, 0, &mPresentQueue);
		else
			mPresentQueue = mGraphicsQueue; // headless : pas de present queue
		if (vkdesc.enableComputeQueue) {
			vkGetDeviceQueue(mDevice, mComputeFamily, 0, &mComputeQueue);
		} else {
			mComputeQueue = mGraphicsQueue;
		}

		if (!mGraphicsQueue || !mPresentQueue || (vkdesc.enableComputeQueue && !mComputeQueue)) {
			NK_VK_ERR("Queues Vulkan invalides apres vkGetDeviceQueue\n");
			vkDestroyDevice(mDevice, nullptr);
			mDevice = VK_NULL_HANDLE;
			return false;
		}
		return true;
	}

	// =============================================================================
	void NkVulkanDevice::Shutdown() {
		NkGLSLCompilerShutdown();
		WaitIdle();
		CollectDeferredSubmits(true, 0u); // (19/11) les ecritures sans attente : finies, liberees
		// (02/12/2026) le releve des retours lus (NK_RHI_RETOURS_LUS=1), une ligne par appel
		if (NkRhiReadbackLogging()) {
			NK_VK_LOG("RETOURS LUS : %u appel(s)\n", (unsigned)mReadbackCount);
			for (uint32 i = 0; i < mReadbackCount; ++i)
				NK_VK_LOG("RETOUR LU : %s\n", mReadbacks[i]);
		}
		DestroySwapchain();

		for (auto &[id, b] : mBuffers) {
			vkDestroyBuffer(mDevice, b.buffer, nullptr);
			FreeMemory(b.alloc);
		}
		for (auto &[id, t] : mTextures)
			if (!t.isSwapchain) {
				vkDestroyImageView(mDevice, t.view, nullptr);
				vkDestroyImage(mDevice, t.image, nullptr);
				FreeMemory(t.alloc);
			}
		for (auto &[id, s] : mSamplers)
			vkDestroySampler(mDevice, s.sampler, nullptr);
		for (auto &[id, sh] : mShaders)
			for (auto &st : sh.stages)
				vkDestroyShaderModule(mDevice, st.module, nullptr);
		for (auto &[id, p] : mPipelines) {
			vkDestroyPipeline(mDevice, p.pipeline, nullptr);
			vkDestroyPipelineLayout(mDevice, p.layout, nullptr);
		}
		for (auto &[id, rp] : mRenderPasses)
			vkDestroyRenderPass(mDevice, rp.renderPass, nullptr);
		for (auto &[id, fb] : mFramebuffers)
			vkDestroyFramebuffer(mDevice, fb.framebuffer, nullptr);
		for (auto &[id, dl] : mDescLayouts)
			vkDestroyDescriptorSetLayout(mDevice, dl.layout, nullptr);
		for (auto &[id, f] : mFences)
			vkDestroyFence(mDevice, f.fence, nullptr);
		DestroyAccels(); // (13/11/2026, plan RTX etape 1) TLAS et BLAS restantes

		for (uint32 i = 0; i < MAX_FRAMES; i++) {
			vkDestroyFence(mDevice, mFrames[i].inFlightFence, nullptr);
			vkDestroySemaphore(mDevice, mFrames[i].imageAvailable, nullptr);
			vkDestroySemaphore(mDevice, mFrames[i].renderFinished, nullptr);
			vkDestroyCommandPool(mDevice, mFrames[i].cmdPool, nullptr);
		}
		for (usize i = 0; i < mDescPools.Size(); ++i) // (21/12/2026) tous
			vkDestroyDescriptorPool(mDevice, mDescPools[i], nullptr);
		mDescPools.Clear();
		mDescPool = VK_NULL_HANDLE;
		vkDestroyCommandPool(mDevice, mOneShotPool, nullptr);
		if (mChronoPool != VK_NULL_HANDLE) // (18/11/2026) le chrono GPU
			vkDestroyQueryPool(mDevice, mChronoPool, nullptr);
		mChronoPool = VK_NULL_HANDLE;
		vkDestroyDevice(mDevice, nullptr);
		if (mDebugMessenger != VK_NULL_HANDLE) {
			DestroyVkDebugMessenger(mInstance, mDebugMessenger);
			mDebugMessenger = VK_NULL_HANDLE;
		}
		// mSurface n'était JAMAIS détruit ici : sur Android, la connexion du
		// producer natif (native_window_api_connect, API_EGL — le WSI Vulkan
		// Android réutilise cet identifiant pour compat historique) restait
		// active à vie sur l'ANativeWindow. Résultat : si l'auto-détection
		// (Vulkan → OpenGL → Software) essayait Vulkan EN PREMIER et qu'il
		// échouait plus loin (device logique, extensions...), la fenêtre native
		// restait "already connected" -> eglCreateWindowSurface du backend
		// OpenGL suivant échouait indéfiniment (EGL_BAD_ALLOC), même en
		// réessayant : écran noir permanent, pas seulement un crash.
		if (mSurface != VK_NULL_HANDLE) {
			vkDestroySurfaceKHR(mInstance, mSurface, nullptr);
			mSurface = VK_NULL_HANDLE;
		}
		if (mInstance != VK_NULL_HANDLE) {
			vkDestroyInstance(mInstance, nullptr);
			mInstance = VK_NULL_HANDLE;
		}
		mDevice = VK_NULL_HANDLE;
		mGraphicsQueue = VK_NULL_HANDLE;
		mPresentQueue = VK_NULL_HANDLE;
		mComputeQueue = VK_NULL_HANDLE;

		mIsValid = false;
		NK_VK_LOG("Shutdown\n");
	}

	// =============================================================================
	void NkVulkanDevice::CreateSwapchain(uint32 w, uint32 h) {
		// Capacités swapchain
		VkSurfaceCapabilitiesKHR caps;
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(mPhysicalDevice, mSurface, &caps);

		uint32 imgCount = std::max(caps.minImageCount + 1, MAX_FRAMES);
		if (caps.maxImageCount > 0)
			imgCount = std::min(imgCount, caps.maxImageCount);

		mSwapExtent = {w, h};
		mSwapExtent.width = std::clamp(w, caps.minImageExtent.width, caps.maxImageExtent.width);
		mSwapExtent.height = std::clamp(h, caps.minImageExtent.height, caps.maxImageExtent.height);

		// Choisir le format
		uint32 fmtCnt = 0;
		vkGetPhysicalDeviceSurfaceFormatsKHR(mPhysicalDevice, mSurface, &fmtCnt, nullptr);
		NkVector<VkSurfaceFormatKHR> fmts(fmtCnt);
		vkGetPhysicalDeviceSurfaceFormatsKHR(mPhysicalDevice, mSurface, &fmtCnt, fmts.Data());
		mSwapFormat = fmts[0].format;
		VkColorSpaceKHR colorSpace = fmts[0].colorSpace;
		// Réglage GLOBAL cross-API : on mappe NkSwapchainFormat → VkFormat. Si le format
		// préféré n'est pas supporté par la surface, on garde fmts[0] (fallback driver).
		VkFormat preferredFmt = VK_FORMAT_B8G8R8A8_UNORM;
		switch (mInit.context.swapchainFormat) {
			case NkSwapchainFormat::NK_SwapchainFormat_BGRA8_Unorm:
				preferredFmt = VK_FORMAT_B8G8R8A8_UNORM;
				break;
			case NkSwapchainFormat::NK_SwapchainFormat_BGRA8_SRGB:
				preferredFmt = VK_FORMAT_B8G8R8A8_SRGB;
				break;
			case NkSwapchainFormat::NK_SwapchainFormat_RGBA8_Unorm:
				preferredFmt = VK_FORMAT_R8G8B8A8_UNORM;
				break;
			case NkSwapchainFormat::NK_SwapchainFormat_RGBA8_SRGB:
				preferredFmt = VK_FORMAT_R8G8B8A8_SRGB;
				break;
			case NkSwapchainFormat::NK_SwapchainFormat_RGB10_A2_Unorm:
				preferredFmt = VK_FORMAT_A2B10G10R10_UNORM_PACK32;
				break;
			case NkSwapchainFormat::NK_SwapchainFormat_RGBA16_F:
				preferredFmt = VK_FORMAT_R16G16B16A16_SFLOAT;
				break;
			default:
				preferredFmt = VK_FORMAT_B8G8R8A8_UNORM;
				break;
		}
		for (auto &f : fmts) {
			if (f.format == preferredFmt) {
				mSwapFormat = f.format;
				colorSpace = f.colorSpace;
				break;
			}
		}

		// Present mode
		uint32 pmCnt = 0;
		vkGetPhysicalDeviceSurfacePresentModesKHR(mPhysicalDevice, mSurface, &pmCnt, nullptr);
		NkVector<VkPresentModeKHR> pms(pmCnt);
		vkGetPhysicalDeviceSurfacePresentModesKHR(mPhysicalDevice, mSurface, &pmCnt, pms.Data());
		// FIFO par défaut = VSync garanti : présentation calée sur le vblank -> pas de
		// tearing, GPU non saturé (protection thermique). MAILBOX (basse latence, mais le
		// GPU tourne à fond entre les vblanks -> 100% / chauffe) reste OPT-IN sur PC costaud
		// via NK_VK_MAILBOX (même logique "désactivable sur machine capable" que le HDR).
		VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; // VSync garanti
		{
			const char *mb = getenv("NK_VK_MAILBOX");
			if (mb && mb[0] && mb[0] != '0')
				for (auto p : pms)
					if (p == VK_PRESENT_MODE_MAILBOX_KHR) {
						pm = p;
						break;
					}
		}

		VkSwapchainCreateInfoKHR sci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
		sci.surface = mSurface;
		sci.minImageCount = imgCount;
		sci.imageFormat = mSwapFormat;
		sci.imageColorSpace = colorSpace;
		sci.imageExtent = mSwapExtent;
		sci.imageArrayLayers = 1;
		sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		uint32 familyIndices[] = {mGraphicsFamily, mPresentFamily};
		if (mGraphicsFamily != mPresentFamily) {
			sci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
			sci.queueFamilyIndexCount = 2;
			sci.pQueueFamilyIndices = familyIndices;
		} else {
			sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		}
		sci.preTransform = caps.currentTransform;
		sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		sci.presentMode = pm;
		sci.clipped = VK_TRUE;
		NK_VK_CHECK(vkCreateSwapchainKHR(mDevice, &sci, nullptr, &mSwapchain));

		// Images swapchain
		uint32 cnt = 0;
		vkGetSwapchainImagesKHR(mDevice, mSwapchain, &cnt, nullptr);
		mSwapImages.Resize(cnt);
		vkGetSwapchainImagesKHR(mDevice, mSwapchain, &cnt, mSwapImages.Data());
		mSwapViews.Resize(cnt);

		for (uint32 i = 0; i < cnt; i++) {
			VkImageViewCreateInfo ivci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
			ivci.image = mSwapImages[i];
			ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
			ivci.format = mSwapFormat;
			ivci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
			NK_VK_CHECK(vkCreateImageView(mDevice, &ivci, nullptr, &mSwapViews[i]));
		}

		// Depth buffer
		NkTextureDesc dd = NkTextureDesc::DepthStencil(mSwapExtent.width, mSwapExtent.height);
		auto depthHandle = CreateTexture(dd);
		mDepthTexId = depthHandle.id;

		CreateSwapchainRenderPassAndFramebuffers();
	}

	void NkVulkanDevice::CreateSwapchainRenderPassAndFramebuffers() {
		// Render pass swapchain
		NkRenderPassDesc rpd;
		NkAttachmentDesc col;
		col.format = GetSwapchainFormat();
		col.loadOp = NkLoadOp::NK_LoadOp_Clear;
		col.loadOp = NkLoadOp::NK_LoadOp_Clear;
		col.storeOp = NkStoreOp::NK_StoreOp_Store;

		NkAttachmentDesc depth;
		depth.format = NkGPUFormat::NK_GPUFormat_D32_Float; // Profondeur 32 bits
		depth.loadOp = NkLoadOp::NK_LoadOp_Clear;
		depth.storeOp = NkStoreOp::NK_StoreOp_Dont_Care;

		rpd.AddColor(col).SetDepth(depth);
		mCreatingSwapchainRenderPass = true;

		mSwapchainRP = CreateRenderPass(rpd);
		mCreatingSwapchainRenderPass = false;

		// Framebuffers (un par image swapchain)
		uint32 n = (uint32)mSwapImages.Size();
		mSwapchainFBs.Resize(n);
		for (uint32 i = 0; i < n; i++) {
			// Enregistrer les image views du swapchain dans mTextures
			uint64 colorId = NextId();
			NkVkTexture swTex{};
			swTex.image = mSwapImages[i];
			swTex.view = mSwapViews[i];
			swTex.desc = NkTextureDesc::RenderTarget(mSwapExtent.width, mSwapExtent.height, GetSwapchainFormat());
			swTex.isSwapchain = true;
			swTex.layout = VK_IMAGE_LAYOUT_UNDEFINED;
			mTextures[colorId] = swTex;
			NkTextureHandle colorH;
			colorH.id = colorId;

			NkTextureHandle depthH;
			depthH.id = mDepthTexId;

			NkFramebufferDesc fbd;
			fbd.renderPass = mSwapchainRP;
			fbd.colorAttachments.PushBack(colorH);
			fbd.depthAttachment = depthH;
			fbd.width = mSwapExtent.width;
			fbd.height = mSwapExtent.height;
			mSwapchainFBs[i] = CreateFramebuffer(fbd);
		}
	}

	void NkVulkanDevice::DestroySwapchain() {
		for (auto &fb : mSwapchainFBs)
			DestroyFramebuffer(fb);
		mSwapchainFBs.Clear();
		if (mSwapchainRP.IsValid())
			DestroyRenderPass(mSwapchainRP);

		// Depth
		NkTextureHandle dh;
		dh.id = mDepthTexId;
		if (dh.IsValid())
			DestroyTexture(dh);
		mDepthTexId = 0;

		// Swapchain image views (isSwapchain=true → pas de vkDestroyImage)
		for (auto &v : mSwapViews)
			if (v)
				vkDestroyImageView(mDevice, v, nullptr);
		mSwapViews.Clear();

		if (mSwapchain) {
			vkDestroySwapchainKHR(mDevice, mSwapchain, nullptr);
			mSwapchain = VK_NULL_HANDLE;
		}
		mSwapImages.Clear();
	}

	void NkVulkanDevice::RecreateSwapchain(uint32 w, uint32 h) {
		vkDeviceWaitIdle(mDevice);
		DestroySwapchain();
		CreateSwapchain(w, h);
	}

	// =============================================================================
	// Memory allocation
	// =============================================================================
	uint32 NkVulkanDevice::FindMemoryType(uint32 filter, VkMemoryPropertyFlags props) const {
		VkPhysicalDeviceMemoryProperties mp;
		vkGetPhysicalDeviceMemoryProperties(mPhysicalDevice, &mp);
		for (uint32 i = 0; i < mp.memoryTypeCount; i++)
			if ((filter & (1 << i)) && (mp.memoryTypes[i].propertyFlags & props) == props)
				return i;
		return UINT32_MAX;
	}

	NkVkAllocation NkVulkanDevice::AllocateMemory(VkMemoryRequirements req, VkMemoryPropertyFlags props) {
		VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
		mai.allocationSize = req.size;
		mai.memoryTypeIndex = FindMemoryType(req.memoryTypeBits, props);
		NkVkAllocation a;
		a.size = req.size;
		NK_VK_CHECK(vkAllocateMemory(mDevice, &mai, nullptr, &a.memory));
		if (props & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
			vkMapMemory(mDevice, a.memory, 0, req.size, 0, &a.mapped);
		return a;
	}

	void NkVulkanDevice::FreeMemory(NkVkAllocation &a) {
		if (a.mapped)
			vkUnmapMemory(mDevice, a.memory);
		if (a.memory)
			vkFreeMemory(mDevice, a.memory, nullptr);
		a = {};
	}

	// =============================================================================
	// One-shot command buffer
	// =============================================================================
	VkCommandBuffer NkVulkanDevice::BeginOneShot() {
		VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
		ai.commandPool = mOneShotPool;
		ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		ai.commandBufferCount = 1;
		VkCommandBuffer cmd = VK_NULL_HANDLE;
		vkAllocateCommandBuffers(mDevice, &ai, &cmd);
		VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
		bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
		vkBeginCommandBuffer(cmd, &bi);
		return cmd;
	}

	void NkVulkanDevice::EndOneShot(VkCommandBuffer cmd) {
		vkEndCommandBuffer(cmd);
		VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
		si.commandBufferCount = 1;
		si.pCommandBuffers = &cmd;
		// (02/12/2026, demande de noyaux-vitesse) les retours LUS (l'erreur nommee de NkIDevice) ; avant :
		//   vkQueueSubmit(mGraphicsQueue, 1, &si, VK_NULL_HANDLE);
		//   vkQueueWaitIdle(mGraphicsQueue);
		CheckResult("vkQueueSubmit (EndOneShot)", vkQueueSubmit(mGraphicsQueue, 1, &si, VK_NULL_HANDLE));
		CheckResult("vkQueueWaitIdle (EndOneShot)", vkQueueWaitIdle(mGraphicsQueue));
		vkFreeCommandBuffers(mDevice, mOneShotPool, 1, &cmd);
	}

	// =============================================================================
	// Image transition
	// =============================================================================
	void NkVulkanDevice::TransitionImage(VkCommandBuffer cmd, VkImage img, VkImageLayout from, VkImageLayout to,
										 VkImageAspectFlags aspect, uint32 baseMip, uint32 mips, uint32 baseLayer,
										 uint32 layers) {
		VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
		b.oldLayout = from;
		b.newLayout = to;
		b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.image = img;
		b.subresourceRange = {aspect, baseMip, mips == UINT32_MAX ? VK_REMAINING_MIP_LEVELS : mips, baseLayer,
							  layers == UINT32_MAX ? VK_REMAINING_ARRAY_LAYERS : layers};

		VkPipelineStageFlags src = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		VkPipelineStageFlags dst = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;

		// Access masks selon les layouts
		switch (from) {
			case VK_IMAGE_LAYOUT_UNDEFINED:
				b.srcAccessMask = 0;
				break;
			case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
				b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
				src = VK_PIPELINE_STAGE_TRANSFER_BIT;
				break;
			case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
				b.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
				src = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
				break;
			case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
				b.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
				src = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
				break;
			case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
				b.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
				src = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
				break;
			case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
				b.srcAccessMask = VK_ACCESS_MEMORY_READ_BIT;
				break;
			default:
				break;
		}
		switch (to) {
			case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
				b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
				dst = VK_PIPELINE_STAGE_TRANSFER_BIT;
				break;
			case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
				b.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
				dst = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
				break;
			case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
				b.dstAccessMask =
					VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
				dst = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
				break;
			case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
				b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
				dst = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
				break;
			case VK_IMAGE_LAYOUT_GENERAL:
				b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
				dst = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
				break;
			case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
				b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT;
				break;
			default:
				break;
		}
		vkCmdPipelineBarrier(cmd, src, dst, 0, 0, nullptr, 0, nullptr, 1, &b);
	}

#include "NKRHI/Vulkan/NkVulkanDeviceResources.inl"   // tampons, textures, échantillonneurs
#include "NKRHI/Vulkan/NkVulkanDevicePipelines.inl"   // shaders SPIR-V, pipelines, passes, framebuffers, descripteurs
#include "NKRHI/Vulkan/NkVulkanDeviceSubmit.inl"      // tampons de commandes, soumission, barrières, image, chrono GPU
#include "NKRHI/Vulkan/NkVulkanDeviceCaps.inl"        // capacités, accesseurs internes
#include "NKRHI/Vulkan/NkVulkanDeviceConversions.inl" // conversions vers les énumérations Vulkan

} // namespace nkentseu

#endif // NK_RHI_VK_ENABLED
