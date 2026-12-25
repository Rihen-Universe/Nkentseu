// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkRHI_Device_VK.cpp — Backend Vulkan du NkIDevice
// =============================================================================
#ifdef NK_RHI_VK_ENABLED
#include "NkVulkanDevice.h"
#include "NkVulkanCommandBuffer.h"
#include "NKRHI/Core/NkGpuPolicy.h"
#include "NKSL/NKSL.h"
#include "NKLogger/NkLog.h"
#include "NKRHI/Core/NkLiaisonsOrphelines.h" // (02/12/2026, trr23)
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
		appInfo.apiVersion = vkdesc.apiVersion != 0 ? vkdesc.apiVersion : (vkdesc.rayTracing ? VK_API_VERSION_1_2 : VK_API_VERSION_1_1);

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
		// (11/12/2026, kits-correctifs-1) La carte RETENUE se dit. Un apprenant a fenetre noire envoyait son
		// journal ; il n'y avait pas le nom de la carte, et sur un portable a deux cartes on ne savait pas
		// laquelle dessinait. NK_GPU (NkDeviceFactory) permet d'en choisir une autre.
		{
			VkPhysicalDeviceProperties retenue{};
			vkGetPhysicalDeviceProperties(mPhysicalDevice, &retenue);
			const char *genre = (retenue.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)	  ? "dediee"
								: (retenue.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) ? "integree"
								: (retenue.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU)			  ? "logicielle"
																								  : "autre";
			NK_VK_LOG("carte retenue : %s (%s, %u carte(s) vue(s) ; NK_GPU pour en choisir une autre)\n",
					  retenue.deviceName, genre, gpuCount);
		}
		if (!CreateLogicalDevice()) {
			return false;
		}

		// ── Descriptor pool global ────────────────────────────────────────────────
		// NkVSM v0 (2026-05-23) : pool agrandi pour supporter
		// kMaxObjectsPerFrame * mFramesInFlight = 1024 * 3 = 3072 ObjectSets
		// (un par draw call pour ring multi-frame), plus les autres rings
		// (mGlobalSetRing, mGlobalSetMirrorRing, etc).
		// (21/12/2026, rendu-tr-socle-21) les tailles et la creation sont DEPLACEES dans OuvrirDescPool, sans changement : un pool
		// plein en ouvre un autre (AllocateDescriptorSet)
		if (!OuvrirDescPool())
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
		// (NkVulkanDesc.rayTracing) : sans elle, la chaine des features et la liste des extensions restent celles d'avant
		VkPhysicalDeviceAccelerationStructureFeaturesKHR featsAS{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
		VkPhysicalDeviceRayQueryFeaturesKHR featsRQ{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
		const bool rtDemande = vkdesc.rayTracing && CarteAExtensionsRT();
		if (rtDemande) {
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
		VkPhysicalDeviceAccelerationStructureFeaturesKHR enabledAS{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
		VkPhysicalDeviceRayQueryFeaturesKHR enabledRQ{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
		mRtActif = false;
		mRtUpdateAfterBind = false;
		if (rtDemande && feats12.bufferDeviceAddress && featsAS.accelerationStructure && featsRQ.rayQuery) {
			mRtActif = true;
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
			NK_VK_LOG("RTX : structures d'acceleration %s (extensions %s, bufferDeviceAddress %d, accelerationStructure %d, "
					  "rayQuery %d)\n",
					  mRtActif ? "ACTIVES" : "non prises en charge", rtDemande ? "presentes" : "absentes",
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
		if (mRtActif && !ChargerFonctionsRT()) {
			NK_VK_LOG("RTX : fonctions des structures d'acceleration introuvables -> non prises en charge\n");
			mRtActif = false;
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
		EnvoisDifferesRecolter(true, 0u); // (19/11, trr9) les ecritures sans attente : finies, liberees
		// (02/12/2026, trr24) le releve des retours lus (NK_RHI_RETOURS_LUS=1), une ligne par appel
		if (NkRhiRetoursLus()) {
			NK_VK_LOG("RETOURS LUS : %u appel(s)\n", (unsigned)mNbRetoursLus);
			for (uint32 i = 0; i < mNbRetoursLus; ++i)
				NK_VK_LOG("RETOUR LU : %s\n", mRetoursLus[i]);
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
		DetruireAccels(); // (13/11/2026, plan RTX etape 1) TLAS et BLAS restantes

		for (uint32 i = 0; i < MAX_FRAMES; i++) {
			vkDestroyFence(mDevice, mFrames[i].inFlightFence, nullptr);
			vkDestroySemaphore(mDevice, mFrames[i].imageAvailable, nullptr);
			vkDestroySemaphore(mDevice, mFrames[i].renderFinished, nullptr);
			vkDestroyCommandPool(mDevice, mFrames[i].cmdPool, nullptr);
		}
		for (usize i = 0; i < mDescPools.Size(); ++i) // (21/12/2026, rendu-tr-socle-21) tous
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
		// (02/12/2026, trr24, demande de noyaux-vitesse) les retours LUS (l'erreur nommee de NkIDevice) ; avant :
		//   vkQueueSubmit(mGraphicsQueue, 1, &si, VK_NULL_HANDLE);
		//   vkQueueWaitIdle(mGraphicsQueue);
		VerifierResultat("vkQueueSubmit (EndOneShot)", vkQueueSubmit(mGraphicsQueue, 1, &si, VK_NULL_HANDLE));
		VerifierResultat("vkQueueWaitIdle (EndOneShot)", vkQueueWaitIdle(mGraphicsQueue));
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

	// =============================================================================
	// Buffers
	// =============================================================================
	// Helper : assume mMutex deja pris. Cree le VkBuffer + alloc, l'enregistre
	// dans mBuffers, et signale via outNeedsAsyncUpload si l'appelant doit faire
	// un WriteBuffer hors-lock pour finaliser l'upload (cas memoire device-local).
	NkBufferHandle NkVulkanDevice::CreateBufferUnlocked(const NkBufferDesc &desc, bool *outNeedsAsyncUpload) {
		if (outNeedsAsyncUpload)
			*outNeedsAsyncUpload = false;

		VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		bci.size = desc.sizeBytes;
		bci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Vertex_Buffer))
			bci.usage |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Index_Buffer))
			bci.usage |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Uniform_Buffer))
			bci.usage |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Storage_Buffer))
			bci.usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Indirect_Args))
			bci.usage |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
		switch (desc.type) {
			case NkBufferType::NK_BufferType_Vertex:
				bci.usage |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
				break;
			case NkBufferType::NK_BufferType_Index:
				bci.usage |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
				break;
			case NkBufferType::NK_BufferType_Uniform:
				bci.usage |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
				break;
			case NkBufferType::NK_BufferType_Storage:
				bci.usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
				break;
			case NkBufferType::NK_BufferType_Indirect:
				bci.usage |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
				break;
			default:
				break;
		}
		bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		VkBuffer buf = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateBuffer(mDevice, &bci, nullptr, &buf));

		VkMemoryRequirements req;
		vkGetBufferMemoryRequirements(mDevice, buf, &req);
		VkMemoryPropertyFlags memProps;
		switch (desc.usage) {
			case NkResourceUsage::NK_ResourceUsage_Upload:
				memProps = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
				break;
			case NkResourceUsage::NK_ResourceUsage_Readback:
				memProps = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
				break;
			default:
				memProps = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
				break;
		}
		auto alloc = AllocateMemory(req, memProps);
		vkBindBufferMemory(mDevice, buf, alloc.memory, 0);

		if (desc.debugName) {
			VkDebugUtilsObjectNameInfoEXT ni{VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT};
			ni.objectType = VK_OBJECT_TYPE_BUFFER;
			ni.objectHandle = (uint64)buf;
			ni.pObjectName = desc.debugName;
			// vkSetDebugUtilsObjectNameEXT(mDevice,&ni); // Si extension disponible
		}

		// Upload initial : si memoire mappee on copie direct, sinon on signale a
		// l'appelant (qui doit relacher le lock avant WriteBuffer pour eviter le
		// deadlock — WriteBuffer alloue un staging via la version publique avec lock).
		if (desc.initialData) {
			if (alloc.mapped) {
				memcpy(alloc.mapped, desc.initialData, (size_t)desc.sizeBytes);
			} else if (outNeedsAsyncUpload) {
				*outNeedsAsyncUpload = true;
			}
		}

		uint64 hid = NextId();
		mBuffers[hid] = {buf, alloc, desc};
		NkBufferHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyBufferUnlocked(NkBufferHandle &h) {
		auto it = mBuffers.Find(h.id);
		if (!it)
			return;
		vkDestroyBuffer(mDevice, it->buffer, nullptr);
		FreeMemory(it->alloc);
		mBuffers.Erase(h.id);
		++mGenerationDestructions; // (trr23)
		h.id = 0;
	}

	NkBufferHandle NkVulkanDevice::CreateBuffer(const NkBufferDesc &desc) {
		bool needsAsyncUpload = false;
		NkBufferHandle h;
		{
			threading::NkScopedLockMutex lock(mMutex);
			h = CreateBufferUnlocked(desc, &needsAsyncUpload);
		}
		if (needsAsyncUpload) {
			WriteBuffer(h, desc.initialData, desc.sizeBytes, 0);
		}
		return h;
	}

	void NkVulkanDevice::DestroyBuffer(NkBufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		DestroyBufferUnlocked(h);
	}

	bool NkVulkanDevice::WriteBuffer(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		if (it->alloc.mapped) {
			memcpy((uint8 *)it->alloc.mapped + off, data, (size_t)sz);
			return true;
		}
		// Via staging
		NkBufferDesc sd = NkBufferDesc::Staging(sz);
		auto stageH = CreateBuffer(sd);
		auto &stage = mBuffers[stageH.id];
		memcpy(stage.alloc.mapped, data, (size_t)sz);
		auto cmd = BeginOneShot();
		VkBufferCopy cp{0, off, sz};
		vkCmdCopyBuffer(cmd, stage.buffer, it->buffer, 1, &cp);
		EndOneShot(cmd);
		DestroyBuffer(stageH);
		return true;
	}

	bool NkVulkanDevice::WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		if (it->alloc.mapped) {
			memcpy((uint8 *)it->alloc.mapped + off, data, (size_t)sz);
			return true;
		}
		return WriteBuffer(buf, data, sz, off);
	}

	bool NkVulkanDevice::ReadBuffer(NkBufferHandle buf, void *out, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		if (it->alloc.mapped) {
			memcpy(out, (uint8 *)it->alloc.mapped + off, (size_t)sz);
			return true;
		}
		// Readback via staging
		NkBufferDesc sd = NkBufferDesc::Staging(sz);
		sd.usage = NkResourceUsage::NK_ResourceUsage_Readback;
		auto stageH = CreateBuffer(sd);
		auto &stage = mBuffers[stageH.id];
		auto cmd = BeginOneShot();
		// Barrière : rendre VISIBLES au transfer les écritures antérieures (dont les
		// stores d'un compute shader). Sans ça, la copie de readback peut lire des
		// données périmées (ex. 0) — Vulkan exige la barrière explicite (contrairement
		// à DX11 où le contexte immédiat sérialise). cf compute NkTensor -> readback.
		VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
		mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
		mb.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0,
							 nullptr, 0, nullptr);
		VkBufferCopy cp{off, 0, sz};
		vkCmdCopyBuffer(cmd, it->buffer, stage.buffer, 1, &cp);
		EndOneShot(cmd);
		memcpy(out, stage.alloc.mapped, (size_t)sz);
		DestroyBuffer(stageH);
		return true;
	}

	NkMappedMemory NkVulkanDevice::MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return {};
		uint64 mapSz = sz > 0 ? sz : it->desc.sizeBytes - off;
		if (it->alloc.mapped)
			return {(uint8 *)it->alloc.mapped + off, mapSz};
		void *ptr = nullptr;
		// Echec -> memoire NULLE, jamais un pointeur nul accompagne d'une TAILLE
		// non nulle : l'appelant y lirait une plage qu'il croit valide.
		if (vkMapMemory(mDevice, it->alloc.memory, off, mapSz, 0, &ptr) != VK_SUCCESS || !ptr)
			return {};
		return {ptr, mapSz};
	}

	void NkVulkanDevice::UnmapBuffer(NkBufferHandle buf) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return;
		if (!it->alloc.mapped)
			vkUnmapMemory(mDevice, it->alloc.memory);
	}

	// =============================================================================
	// Textures
	// =============================================================================
	NkTextureHandle NkVulkanDevice::CreateTexture(const NkTextureDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		// (25/12/2026) Un nombre d'échantillons que le contrat refuse (3, 7, 32, 64, ou 16 sur une carte qui
		// ne l'a pas) est REFUSÉ ici, avec un journal. Avant, ToVkSamples le ramenait en silence à 1 (ou
		// passait à Vulkan un 16 que la carte n'a pas) et rendait une texture valide : l'appelant croyait
		// avoir du MSAA (banc NkMsaaVulkanCheck : 4 OK / 5 FAIL).
		if (!mCaps.SupportsSamples(desc.samples)) {
			NK_VK_ERR("CreateTexture : %u échantillons refusés (cette carte honore au plus %u)\n",
					  static_cast<uint32>(desc.samples), mCaps.MaxSamples());
			return {};
		}
		VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
		ici.imageType = ToVkImageType(desc.type);
		ici.format = ToVkFormat(desc.format);
		ici.extent = {desc.width, desc.height, desc.depth};
		ici.mipLevels =
			desc.mipLevels == 0 ? (uint32)(floor(log2(std::max(desc.width, desc.height))) + 1) : desc.mipLevels;
		ici.arrayLayers = desc.arrayLayers;
		ici.samples = ToVkSamples(desc.samples);
		ici.tiling = VK_IMAGE_TILING_OPTIMAL;
		ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		ici.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Shader_Resource))
			ici.usage |= VK_IMAGE_USAGE_SAMPLED_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Unordered_Access))
			ici.usage |= VK_IMAGE_USAGE_STORAGE_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target))
			ici.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Depth_Stencil))
			ici.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		if (desc.type == NkTextureType::NK_TextureType_Cube || desc.type == NkTextureType::NK_TextureType_Cube_Array)
			ici.flags |= VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;

		VkImage img = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateImage(mDevice, &ici, nullptr, &img));

		VkMemoryRequirements req;
		vkGetImageMemoryRequirements(mDevice, img, &req);
		auto alloc = AllocateMemory(req, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		vkBindImageMemory(mDevice, img, alloc.memory, 0);

		// Image view
		VkImageAspectFlags aspect =
			NkFormatIsDepth(desc.format)
				? (NkFormatHasStencil(desc.format) ? VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT
												   : VK_IMAGE_ASPECT_DEPTH_BIT)
				: VK_IMAGE_ASPECT_COLOR_BIT;

		VkImageViewCreateInfo ivci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
		ivci.image = img;
		ivci.viewType = ToVkImageViewType(
			desc.type, desc.type == NkTextureType::NK_TextureType_Cube || desc.type == NkTextureType::NK_TextureType_Cube_Array,
			desc.arrayLayers);
		ivci.format = ici.format;
		ivci.subresourceRange = {aspect, 0, ici.mipLevels, 0, desc.arrayLayers};
		VkImageView view = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateImageView(mDevice, &ivci, nullptr, &view));

		// Upload données initiales — utilise les helpers Unlocked car mMutex est
		// deja pris (NkMutex non recursif : appeler CreateBuffer/DestroyBuffer
		// publics ici causerait un deadlock).
		if (desc.initialData) {
			// Arithmetique de BLOCS : `width * octets-par-pixel` rendait 0 sur
			// tout format compresse (2026-09-05). `NkFormatRowPitch` compte des
			// rangees de blocs quand il le faut, et `NkFormatRowCount` dit
			// combien il y en a — une texture 4x4 en BC1 fait UNE rangee, pas
			// quatre.
			uint32 rowPitch = desc.rowPitch > 0 ? desc.rowPitch : NkFormatRowPitch(desc.format, desc.width);
			uint64 imgSz = (uint64)rowPitch * NkFormatRowCount(desc.format, desc.height);
			NkBufferDesc sd = NkBufferDesc::Staging(imgSz);
			bool stagingNeedsAsyncUpload = false;
			auto stageH = CreateBufferUnlocked(sd, &stagingNeedsAsyncUpload);
			auto &stage = mBuffers[stageH.id];
			memcpy(stage.alloc.mapped, desc.initialData, (size_t)imgSz);
			auto cmd = BeginOneShot();
			// Transitionner TOUS les mips/layers en TRANSFER_DST avant l'upload :
			// sinon les mips 1..N restent en UNDEFINED, puis le blit chain les
			// utilise comme dst (= violation VUID-vkCmdBlitImage-dstImageLayout)
			// et la transition finale ligne 949 bug parce que mip N-1 n'a jamais
			// ete en TRANSFER_DST. Resultat : les mips 1..N finissent en UNDEFINED
			// et generent VUID-vkCmdDraw-None-09600 quand le shader sample.
			TransitionImage(cmd, img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, aspect, 0,
							ici.mipLevels, 0, desc.arrayLayers);
			VkBufferImageCopy cp{};
			cp.imageSubresource = {aspect, 0, 0, 1};
			cp.imageExtent = {desc.width, desc.height, 1};
			vkCmdCopyBufferToImage(cmd, stage.buffer, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
			if (ici.mipLevels > 1) {
				// Blit mip chain
				for (uint32 m = 1; m < ici.mipLevels; m++) {
					TransitionImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
									VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, aspect, m - 1, 1);
					VkImageBlit blit{};
					blit.srcSubresource = {aspect, m - 1, 0, 1};
					blit.dstSubresource = {aspect, m, 0, 1};
					blit.srcOffsets[1] = {static_cast<int32>(std::max(1u, desc.width >> (m - 1))),
										  static_cast<int32>(std::max(1u, desc.height >> (m - 1))), 1};
					blit.dstOffsets[1] = {static_cast<int32>(std::max(1u, desc.width >> m)),
										  static_cast<int32>(std::max(1u, desc.height >> m)), 1};
					vkCmdBlitImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, img,
								   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
					TransitionImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
									VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, aspect, m - 1, 1);
				}
				TransitionImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
								VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, aspect, ici.mipLevels - 1, 1);
			} else {
				TransitionImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
								VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, aspect);
			}
			EndOneShot(cmd);
			DestroyBufferUnlocked(stageH);
		} else {
			// Transition vers le layout attendu pour TOUTES les mips et layers
			// (les cubemaps ont arrayLayers=6 ; sinon les faces 1..5 restent
			// en UNDEFINED -> validation error VUID-vkCmdDraw-None-09600 quand
			// le shader sample la cubemap).
			VkImageLayout targetLayout = NkFormatIsDepth(desc.format)
											 ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
											 : (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target)
													? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
													: VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			if (targetLayout != VK_IMAGE_LAYOUT_UNDEFINED) {
				auto cmd = BeginOneShot();
				TransitionImage(cmd, img, VK_IMAGE_LAYOUT_UNDEFINED, targetLayout, aspect, 0, ici.mipLevels, 0,
								desc.arrayLayers);
				EndOneShot(cmd);
			}
		}

		// Cache du layout final apres transitions ci-dessus. Pour les textures
		// sans initialData mais avec un bindFlag exploitable, on a deja transit
		// toutes les sous-ressources vers le layout cible — il faut que
		// it->layout reflete la realite, sinon le 1er WriteTextureRegion sur la
		// face 0 va emettre une transition src=UNDEFINED -> TRANSFER_DST
		// (correct), mais le layout cache reste UNDEFINED meme apres l'init,
		// et Vulkan validation peut diverger quand on track les transitions.
		VkImageLayout cachedLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		if (desc.initialData) {
			cachedLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		} else {
			VkImageLayout target = NkFormatIsDepth(desc.format)
									   ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
									   : (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target)
											  ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
											  : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			if (target != VK_IMAGE_LAYOUT_UNDEFINED)
				cachedLayout = target;
		}
		uint64 hid = NextId();
		NkVkTexture t;
		t.image = img;
		t.view = view;
		t.alloc = alloc;
		t.desc = desc;
		t.layout = cachedLayout;
		mTextures[hid] = t;
		NkTextureHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyTexture(NkTextureHandle &h) {
		EnvoisDifferesRecolter(true, h.id); // (19/11, trr9) une ecriture sans attente de cette texture finit avant
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mTextures.Find(h.id);
		if (!it)
			return;
		if (!it->isSwapchain) {
			vkDestroyImageView(mDevice, it->view, nullptr);
			vkDestroyImage(mDevice, it->image, nullptr);
			FreeMemory(it->alloc);
		}
		mTextures.Erase(h.id);
		++mGenerationDestructions; // (trr23) les jeux et framebuffers qui la liaient seront reverifies
		h.id = 0;
	}

	bool NkVulkanDevice::WriteTexture(NkTextureHandle t, const void *p, uint32 rp) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &desc = it->desc;
		// Phase H.6 : pour les textures 3D, on doit ecrire les `desc.depth`
		// slices, pas juste 1. Sinon les voxels Z > 0 restent uninitialized
		// et le sample retourne 0 (Vulkan layout UNDEFINED).
		uint32 d = (desc.type == NkTextureType::NK_TextureType_Tex_3D) ? desc.depth : 1;
		return WriteTextureRegion(t, p, 0, 0, 0, desc.width, desc.height, d, 0, 0, rp);
	}

	bool NkVulkanDevice::WriteTextureRegion(NkTextureHandle t, const void *pixels, uint32 x, uint32 y, uint32 z,
											uint32 w, uint32 h, uint32 d2, uint32 mip, uint32 layer, uint32 rowPitch) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &desc = it->desc;
		// Blocs compris : sur un format compresse, `rp` est une rangee de blocs
		// et `NkFormatRowCount(h)` en donne le nombre.
		uint32 rp = rowPitch > 0 ? rowPitch : NkFormatRowPitch(desc.format, w);
		uint64 sz = (uint64)rp * NkFormatRowCount(desc.format, h) * d2;
		NkBufferDesc sd = NkBufferDesc::Staging(sz);
		auto stageH = CreateBuffer(sd);
		auto &stage = mBuffers[stageH.id];
		memcpy(stage.alloc.mapped, pixels, (size_t)sz);
		VkImageAspectFlags aspect =
			NkFormatIsDepth(desc.format) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
		auto cmd = BeginOneShot();
		TransitionImage(cmd, it->image, it->layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, aspect, mip, 1, layer, 1);
		VkBufferImageCopy cp{};
		cp.imageSubresource = {aspect, mip, layer, 1};
		cp.imageOffset = {(int32)x, (int32)y, (int32)z};
		cp.imageExtent = {w, h, d2};
		vkCmdCopyBufferToImage(cmd, stage.buffer, it->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
		TransitionImage(cmd, it->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
						aspect, mip, 1, layer, 1);
		EndOneShot(cmd);
		it->layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		DestroyBuffer(stageH);
		return true;
	}

	// (19/11/2026, temps-reel-realiste-9) L'ECRITURE SANS ATTENTE (critere S du rendu temps reel : un soleil anime sans
	// image au-dela de 50 ms). WriteTextureRegion attend la carte (EndOneShot : vkQueueWaitIdle, donc toutes les images en
	// vol) : sur une carte partagee, UNE ecriture du ciel de fond a coute 65 ms au fil de l'image (serie z8). Ici la meme
	// copie part sur la meme file avec une barriere de fin (VkFence), sans attente ; le tampon de transit et la liste de
	// commandes sont liberes quand elle est passee. L'ordre de la file fait voir la nouvelle texture a tout ce qui est
	// soumis apres, comme avant. Les barrieres d'image prennent toutes les etapes : une lecture de l'image d'avant (calcul
	// compris) peut encore tourner. NK_RHI_ECRITURE_SYNCHRONE=1 : l'ecriture d'avant (contre-epreuve).
	bool NkVulkanDevice::WriteTextureRegionAsync(NkTextureHandle t, const void *pixels, uint32 x, uint32 y, uint32 z,
												 uint32 w, uint32 h, uint32 d2, uint32 mip, uint32 layer,
												 uint32 rowPitch) {
		static const bool sSynchrone = getenv("NK_RHI_ECRITURE_SYNCHRONE") != nullptr;
		if (sSynchrone)
			return WriteTextureRegion(t, pixels, x, y, z, w, h, d2, mip, layer, rowPitch);
		EnvoisDifferesRecolter(false, 0u);
		auto it = mTextures.Find(t.id);
		if (!it || !pixels)
			return false;
		auto &desc = it->desc;
		const uint32 rp = rowPitch > 0 ? rowPitch : NkFormatRowPitch(desc.format, w);
		const uint64 sz = (uint64)rp * NkFormatRowCount(desc.format, h) * d2;
		// un tampon de transit garde (de la taille a deux fois la taille), sinon un neuf
		NkBufferHandle stageH;
		uint64 tailleTransit = sz;
		{
			threading::NkScopedLockMutex lock(mEnvoisMutex);
			for (usize i = 0u; i < mTransitsLibres.Size(); ++i)
				if (mTransitsLibres[i].taille >= sz && mTransitsLibres[i].taille <= sz * 2u) {
					stageH = mTransitsLibres[i].h;
					tailleTransit = mTransitsLibres[i].taille;
					mTransitsLibresOctets -= tailleTransit;
					mTransitsLibres[i] = mTransitsLibres[mTransitsLibres.Size() - 1u];
					mTransitsLibres.Resize(mTransitsLibres.Size() - 1u);
					break;
				}
		}
		if (!stageH.IsValid()) {
			NkBufferDesc sd = NkBufferDesc::Staging(sz);
			stageH = CreateBuffer(sd);
		}
		auto &stage = mBuffers[stageH.id];
		if (!stage.alloc.mapped) {
			DestroyBuffer(stageH);
			return false;
		}
		memcpy(stage.alloc.mapped, pixels, (size_t)sz);
		const VkImageAspectFlags aspect =
			NkFormatIsDepth(desc.format) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
		auto cmd = BeginOneShot();
		VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
		b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.image = it->image;
		b.subresourceRange = {aspect, mip, 1, layer, 1};
		b.oldLayout = it->layout;
		b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
		b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0,
							 nullptr, 1, &b);
		VkBufferImageCopy cp{};
		cp.imageSubresource = {aspect, mip, layer, 1};
		cp.imageOffset = {(int32)x, (int32)y, (int32)z};
		cp.imageExtent = {w, h, d2};
		vkCmdCopyBufferToImage(cmd, stage.buffer, it->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
		b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0,
							 nullptr, 1, &b);
		vkEndCommandBuffer(cmd);
		VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
		VkFence fence = VK_NULL_HANDLE;
		VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
		si.commandBufferCount = 1;
		si.pCommandBuffers = &cmd;
		// (trr24) le retour de l'envoi differe LU ; avant : vkQueueSubmit(mGraphicsQueue, 1, &si, fence) != VK_SUCCESS
		if (vkCreateFence(mDevice, &fi, nullptr, &fence) != VK_SUCCESS ||
			VerifierResultat("vkQueueSubmit (envoi differe)", vkQueueSubmit(mGraphicsQueue, 1, &si, fence)) !=
				VK_SUCCESS) {
			vkQueueWaitIdle(mGraphicsQueue);
			if (fence != VK_NULL_HANDLE)
				vkDestroyFence(mDevice, fence, nullptr);
			vkFreeCommandBuffers(mDevice, mOneShotPool, 1, &cmd);
			DestroyBuffer(stageH);
			return false;
		}
		it->layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		threading::NkScopedLockMutex lock(mEnvoisMutex);
		NkVkEnvoiDiffere e;
		e.fence = fence;
		e.cmd = cmd;
		e.stage = stageH;
		e.tex = t.id;
		e.taille = tailleTransit;
		mEnvoisDifferes.PushBack(e);
		return true;
	}

	void NkVulkanDevice::EnvoisDifferesRecolter(bool attendre, uint64 tex) {
		NkVector<NkVkEnvoiDiffere> finis;
		{
			threading::NkScopedLockMutex lock(mEnvoisMutex);
			if (mEnvoisDifferes.Empty())
				return;
			usize k = 0u;
			for (usize i = 0u; i < mEnvoisDifferes.Size(); ++i) {
				NkVkEnvoiDiffere &e = mEnvoisDifferes[i];
				// (trr24) les retours LUS (VK_NOT_READY n'est pas une erreur) ; avant : les deux appels nus
				bool fini = VerifierResultat("vkGetFenceStatus (envoi differe)", vkGetFenceStatus(mDevice, e.fence)) ==
							VK_SUCCESS;
				if (!fini && attendre && (tex == 0u || e.tex == tex))
					fini = VerifierResultat("vkWaitForFences (envoi differe)",
											vkWaitForFences(mDevice, 1, &e.fence, VK_TRUE, UINT64_MAX)) == VK_SUCCESS;
				if (fini)
					finis.PushBack(e);
				else
					mEnvoisDifferes[k++] = e;
			}
			mEnvoisDifferes.Resize(k);
		}
		const uint64 kGardeMax = 128ull * 1024ull * 1024ull;
		for (usize i = 0u; i < finis.Size(); ++i) {
			vkDestroyFence(mDevice, finis[i].fence, nullptr);
			vkFreeCommandBuffers(mDevice, mOneShotPool, 1, &finis[i].cmd);
			bool garde = false;
			if (!attendre || tex != 0u) { // a l'arret (attendre, tex = 0) : tout est libere
				threading::NkScopedLockMutex lock(mEnvoisMutex);
				if (mTransitsLibresOctets + finis[i].taille <= kGardeMax) {
					NkVkTransitLibre l;
					l.h = finis[i].stage;
					l.taille = finis[i].taille;
					mTransitsLibres.PushBack(l);
					mTransitsLibresOctets += finis[i].taille;
					garde = true;
				}
			}
			if (!garde)
				DestroyBuffer(finis[i].stage);
		}
		if (attendre && tex == 0u) { // l'arret : les tampons gardes aussi
			NkVector<NkVkTransitLibre> libres;
			{
				threading::NkScopedLockMutex lock(mEnvoisMutex);
				libres = mTransitsLibres;
				mTransitsLibres.Clear();
				mTransitsLibresOctets = 0u;
			}
			for (usize i = 0u; i < libres.Size(); ++i)
				DestroyBuffer(libres[i].h);
		}
	}

	bool NkVulkanDevice::GenerateMipmaps(NkTextureHandle t, NkFilter filter) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &desc = it->desc;
		auto cmd = BeginOneShot();
		VkImageAspectFlags aspect =
			NkFormatIsDepth(desc.format) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
		uint32 mips = desc.mipLevels;
		TransitionImage(cmd, it->image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
						aspect, 0, 1);
		for (uint32 m = 1; m < mips; m++) {
			TransitionImage(cmd, it->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, aspect, m,
							1);
			VkImageBlit blit{};
			blit.srcSubresource = {aspect, m - 1, 0, desc.arrayLayers};
			blit.dstSubresource = {aspect, m, 0, desc.arrayLayers};
			blit.srcOffsets[1] = {static_cast<int32>(std::max(1u, desc.width >> (m - 1))),
								  static_cast<int32>(std::max(1u, desc.height >> (m - 1))), 1};
			blit.dstOffsets[1] = {static_cast<int32>(std::max(1u, desc.width >> m)),
								  static_cast<int32>(std::max(1u, desc.height >> m)), 1};
			vkCmdBlitImage(cmd, it->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, it->image,
						   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit,
						   filter == NkFilter::NK_Filter_Nearest ? VK_FILTER_NEAREST : VK_FILTER_LINEAR);
			TransitionImage(cmd, it->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
							aspect, m, 1);
		}
		TransitionImage(cmd, it->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
						aspect, 0, mips);
		EndOneShot(cmd);
		return true;
	}

	// =============================================================================
	// Samplers
	// =============================================================================
	NkSamplerHandle NkVulkanDevice::CreateSampler(const NkSamplerDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		VkSamplerCreateInfo sci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
		sci.magFilter = ToVkFilter(d.magFilter);
		sci.minFilter = ToVkFilter(d.minFilter);
		sci.mipmapMode = ToVkMipFilter(d.mipFilter);
		sci.addressModeU = ToVkAddressMode(d.addressU);
		sci.addressModeV = ToVkAddressMode(d.addressV);
		sci.addressModeW = ToVkAddressMode(d.addressW);
		sci.mipLodBias = d.mipLodBias;
		sci.minLod = d.minLod;
		sci.maxLod = d.maxLod;
		sci.anisotropyEnable = d.maxAnisotropy > 1.f ? VK_TRUE : VK_FALSE;
		sci.maxAnisotropy = d.maxAnisotropy;
		sci.compareEnable = d.compareEnable ? VK_TRUE : VK_FALSE;
		sci.compareOp = ToVkCompareOp(d.compareOp);
		VkSampler s = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateSampler(mDevice, &sci, nullptr, &s));
		uint64 hid = NextId();
		mSamplers[hid] = {s};
		NkSamplerHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroySampler(NkSamplerHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mSamplers.Find(h.id);
		if (!it)
			return;
		vkDestroySampler(mDevice, it->sampler, nullptr);
		mSamplers.Erase(h.id);
		++mGenerationDestructions; // (trr23)
		h.id = 0;
	}

	// =============================================================================
	// Shaders (SPIR-V uniquement en Vulkan)
	// =============================================================================
	NkShaderHandle NkVulkanDevice::CreateShader(const NkShaderDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		NkVkShader sh;
		bool shaderBuildFailed = false;
		for (uint32 i = 0; i < desc.stages.Size(); i++) {
			auto &s = desc.stages[i];

			// Données SPIR-V définitives (soit fournies, soit compilées depuis GLSL)
			const void *spirvPtr = s.spirvBinary.Data();
			uint64 spirvSz = s.spirvBinary.Size();
			NkGLSLCompileResult compiled; // maintenu en vie jusqu'à vkCreateShaderModule

			if ((!spirvPtr || spirvSz == 0) && s.glslSource) {
				// Fallback : compile GLSL → SPIR-V à la volée
				compiled = NkGLSLToSPIRV(s.stage, s.glslSource, s.entryPoint);
				if (!compiled.success) {
					NK_VK_ERR("GLSL→SPIR-V échoué (stage %d): %s\n", i, compiled.errorLog ? compiled.errorLog : "?");
					shaderBuildFailed = true;
					break;
				}
				spirvPtr = compiled.spirv.Data();
				spirvSz = (uint64)(compiled.spirv.Size() * sizeof(uint32));
				NK_VK_LOG("GLSL→SPIR-V OK (stage %d, %u mots)\n", i, (uint32)compiled.spirv.Size());
			}

			if (!spirvPtr || spirvSz == 0) {
				NK_VK_ERR("Vulkan nécessite SPIR-V ou GLSL (stage %d)\n", i);
				shaderBuildFailed = true;
				break;
			}

			VkShaderModuleCreateInfo smci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
			smci.codeSize = (size_t)spirvSz;
			smci.pCode = (const uint32 *)spirvPtr;
			VkShaderModule mod = VK_NULL_HANDLE;
			const VkResult modRes = vkCreateShaderModule(mDevice, &smci, nullptr, &mod);
			if (modRes != VK_SUCCESS || mod == VK_NULL_HANDLE) {
				NK_VK_ERR("vkCreateShaderModule échoué (stage %d, err=%d)\n", i, (int)modRes);
				shaderBuildFailed = true;
				break;
			}
			sh.stages.PushBack({mod, ToVkShaderStage(s.stage), s.entryPoint ? s.entryPoint : "main"});
		}
		if (shaderBuildFailed || sh.stages.Empty()) {
			for (auto &st : sh.stages) {
				vkDestroyShaderModule(mDevice, st.module, nullptr);
			}
			return {};
		}
		uint64 hid = NextId();
		mShaders[hid] = sh;
		NkShaderHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyShader(NkShaderHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mShaders.Find(h.id);
		if (!it)
			return;
		for (auto &s : it->stages)
			vkDestroyShaderModule(mDevice, s.module, nullptr);
		mShaders.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Pipelines
	// =============================================================================
	NkPipelineHandle NkVulkanDevice::CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto sit = mShaders.Find(d.shader.id);
		if (!sit) {
			NK_VK_ERR("CreateGraphicsPipeline '%s': shader handle id=%llu introuvable\n",
					  d.debugName ? d.debugName : "?", (unsigned long long)d.shader.id);
			return {};
		}
		auto rpit = mRenderPasses.Find(d.renderPass.id);
		// Fallback : si l'appelant n'a pas specifie de renderPass (cas typique des
		// sous-systemes ecrits "OpenGL-style"), on utilise le renderPass swapchain.
		// VK garantit la compatibilite tant que les attachments ont memes formats
		// / samples, et le swapchain RP (1 color + 1 depth) couvre la majorite des
		// cas. Pour des passes specifiques (depth-only, MRT, etc), l'appelant doit
		// explicitement passer pd.renderPass = <son RP>.
		if (!rpit && mSwapchainRP.IsValid() && d.renderPass.id == 0) {
			NK_VK_LOG("CreateGraphicsPipeline '%s': pas de renderPass specifie, "
					  "fallback sur swapchain RP (compatible color+depth standard)\n",
					  d.debugName ? d.debugName : "?");
			rpit = mRenderPasses.Find(mSwapchainRP.id);
		}
		if (!rpit) {
			NK_VK_ERR("CreateGraphicsPipeline '%s': renderPass handle id=%llu introuvable "
					  "(VK exige un renderPass par pipeline)\n",
					  d.debugName ? d.debugName : "?", (unsigned long long)d.renderPass.id);
			return {};
		}
		auto toVkStageFlags = [](NkShaderStage stages) -> VkShaderStageFlags {
			const uint32 bits = (uint32)stages;
			VkShaderStageFlags out = 0;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Vertex)
				out |= VK_SHADER_STAGE_VERTEX_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Fragment)
				out |= VK_SHADER_STAGE_FRAGMENT_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Geometry)
				out |= VK_SHADER_STAGE_GEOMETRY_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Tess_Ctrl)
				out |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Tess_Eval)
				out |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Compute)
				out |= VK_SHADER_STAGE_COMPUTE_BIT;
#ifdef VK_SHADER_STAGE_MESH_BIT_EXT
			if (bits & (uint32)NkShaderStage::NK_SLStage_Mesh)
				out |= VK_SHADER_STAGE_MESH_BIT_EXT;
#endif
#ifdef VK_SHADER_STAGE_TASK_BIT_EXT
			if (bits & (uint32)NkShaderStage::NK_SLStage_Task)
				out |= VK_SHADER_STAGE_TASK_BIT_EXT;
#endif
			return out != 0 ? out : VK_SHADER_STAGE_ALL;
		};

		// Shader stages
		NkVector<VkPipelineShaderStageCreateInfo> stages;
		for (auto &s : sit->stages) {
			VkPipelineShaderStageCreateInfo ssci{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
			ssci.stage = s.stage;
			ssci.module = s.module;
			ssci.pName = s.entryPoint.c_str();
			stages.PushBack(ssci);
		}

		// Vertex input
		NkVector<VkVertexInputBindingDescription> bindings;
		NkVector<VkVertexInputAttributeDescription> attribs;
		for (uint32 i = 0; i < d.vertexLayout.bindings.Size(); i++) {
			auto &b = d.vertexLayout.bindings[i];
			bindings.PushBack({b.binding, b.stride, ToVkInputRate(b.perInstance)});
		}
		for (uint32 i = 0; i < d.vertexLayout.attributes.Size(); i++) {
			auto &a = d.vertexLayout.attributes[i];
			attribs.PushBack({a.location, a.binding, ToVkVertexFormat(a.format), a.offset});
		}
		VkPipelineVertexInputStateCreateInfo visci{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
		visci.vertexBindingDescriptionCount = (uint32)bindings.Size();
		visci.pVertexBindingDescriptions = bindings.Data();
		visci.vertexAttributeDescriptionCount = (uint32)attribs.Size();
		visci.pVertexAttributeDescriptions = attribs.Data();

		VkPipelineInputAssemblyStateCreateInfo iasci{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
		iasci.topology = ToVkTopology(d.topology);
		iasci.primitiveRestartEnable = VK_FALSE;

		// Viewport dynamique
		VkPipelineViewportStateCreateInfo vpsci{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
		vpsci.viewportCount = 1;
		vpsci.scissorCount = 1;

		VkPipelineRasterizationStateCreateInfo rsci{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
		rsci.polygonMode = ToVkPolygonMode(d.rasterizer.fillMode);
		rsci.cullMode = ToVkCullMode(d.rasterizer.cullMode);
		// COMPENSATION Y VULKAN — coherence viewport / winding.
		// Le moteur inverse Y sur Vulkan via un viewport a HAUTEUR NEGATIVE
		// (NkViewport::flipY, cf. NkVulkanCommandBuffer::SetViewport). Vulkan
		// determine le sens d'enroulement (winding) en coordonnees de FRAMEBUFFER,
		// APRES la transformation viewport : une hauteur negative inverse le signe
		// de l'aire signee, donc un triangle CCW en NDC devient CW a l'ecran.
		// Sans compensation, `frontFace` transmis tel quel fait culler les faces
		// AVANT au lieu des faces ARRIERE : on voit l'interieur des objets, donc
		// des normales opposees -> le dessus du sol s'eclaire comme son dessous
		// (bug d'eclairage Vulkan). GL/DX11/DX12 n'ont pas ce viewport inverse.
		// On inverse donc frontFace ICI, dans l'etat de RASTERISATION uniquement :
		// ni la projection, ni la vue, ni les normales ne sont touchees.
		// NK_VK_NOFACEFIX=1 retablit l'ancien comportement (A/B sans recompiler).
		static int32 sNoFaceFix = -1;
		if (sNoFaceFix == -1) {
			const char *vff = getenv("NK_VK_NOFACEFIX");
			sNoFaceFix = (vff && vff[0] && vff[0] != '0') ? 1 : 0;
		}
		const NkFrontFace wantedFace = d.rasterizer.frontFace;
		const NkFrontFace effectiveFace =
			sNoFaceFix ? wantedFace
					   : (wantedFace == NkFrontFace::NK_FrontFace_CCW ? NkFrontFace::NK_FrontFace_CW : NkFrontFace::NK_FrontFace_CCW);
		rsci.frontFace = ToVkFrontFace(effectiveFace);
		rsci.depthClampEnable = d.rasterizer.depthClip ? VK_FALSE : VK_TRUE;
		rsci.depthBiasEnable = d.rasterizer.depthBiasConst != 0.f || d.rasterizer.depthBiasSlope != 0.f;
		rsci.depthBiasConstantFactor = d.rasterizer.depthBiasConst;
		rsci.depthBiasSlopeFactor = d.rasterizer.depthBiasSlope;
		rsci.depthBiasClamp = d.rasterizer.depthBiasClamp;
		rsci.lineWidth = 1.f;

		VkPipelineMultisampleStateCreateInfo msci{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
		// (12/11/2026, MSAA) les echantillons sont ceux de la PASSE quand elle est connue (Vulkan les exige
		// egaux a ceux des attachements) : un pipeline cree pendant la passe Geometry multi-echantillonnee
		// sans le dire devient multi-echantillonne ; ailleurs, sa variante (VariantePipelineEchantillons)
		NkSampleCount echantPipe = d.samples;
		if (d.renderPass.IsValid() && mRenderPasses.Find(d.renderPass.id))
			echantPipe = (NkSampleCount)GetVkRenderPassSamples(d.renderPass.id);
		msci.rasterizationSamples = ToVkSamples(echantPipe);
		msci.alphaToCoverageEnable = d.blend.alphaToCoverage;

		// Depth/stencil
		VkPipelineDepthStencilStateCreateInfo dssci{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
		dssci.depthTestEnable = d.depthStencil.depthTestEnable;
		dssci.depthWriteEnable = d.depthStencil.depthWriteEnable;
		dssci.depthCompareOp = ToVkCompareOp(d.depthStencil.depthCompareOp);
		dssci.stencilTestEnable = d.depthStencil.stencilEnable;

		// Blend attachments
		NkVector<VkPipelineColorBlendAttachmentState> blendAttachs(d.blend.attachments.Size());
		for (uint32 i = 0; i < d.blend.attachments.Size(); i++) {
			auto &a = d.blend.attachments[i];
			blendAttachs[i].blendEnable = a.blendEnable;
			blendAttachs[i].srcColorBlendFactor = ToVkBlendFactor(a.srcColor);
			blendAttachs[i].dstColorBlendFactor = ToVkBlendFactor(a.dstColor);
			blendAttachs[i].colorBlendOp = ToVkBlendOp(a.colorOp);
			blendAttachs[i].srcAlphaBlendFactor = ToVkBlendFactor(a.srcAlpha);
			blendAttachs[i].dstAlphaBlendFactor = ToVkBlendFactor(a.dstAlpha);
			blendAttachs[i].alphaBlendOp = ToVkBlendOp(a.alphaOp);
			blendAttachs[i].colorWriteMask = a.colorWriteMask & 0xF;
		}
		// (20/11/2026, temps-reel-realiste-16) AUTANT D'ETATS DE FUSION QUE LA PASSE A DE CIBLES (Vulkan l'exige). Une passe
		// a plusieurs cibles (Geometry avec la cible des reflets dans l'ecran, NK_SSR=1) recoit aussi les pipelines qui
		// n'en declarent qu'une (ciel, feuillage, lignes...) : les cibles en plus sont completees SANS ECRITURE (masque 0 :
		// la cible garde son effacement) ; a l'inverse, les etats en trop d'un pipeline sont retires (la sortie du nuanceur
		// sans cible est ignoree). Passe a une seule cible et pipeline a un seul etat : rien ne change (au bit).
		if (d.renderPass.IsValid()) {
			if (const auto *rpe = mRenderPasses.Find(d.renderPass.id)) {
				const uint32 nCibles = (uint32)rpe->desc.colorAttachments.Size();
				while ((uint32)blendAttachs.Size() < nCibles) {
					VkPipelineColorBlendAttachmentState sans{};
					sans.blendEnable = VK_FALSE;
					sans.colorWriteMask = 0;
					blendAttachs.PushBack(sans);
				}
				if ((uint32)blendAttachs.Size() > nCibles && nCibles > 0u)
					blendAttachs.Resize(nCibles);
			}
		}
		VkPipelineColorBlendStateCreateInfo cbsci{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
		cbsci.attachmentCount = (uint32)blendAttachs.Size();
		cbsci.pAttachments = blendAttachs.Data();

		VkDynamicState dynStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
		VkPipelineDynamicStateCreateInfo dsci{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
		dsci.dynamicStateCount = 2;
		dsci.pDynamicStates = dynStates;

		// Pipeline layout (descriptor set layouts + push constants)
		NkVector<VkDescriptorSetLayout> setLayouts;
		for (uint32 i = 0; i < d.descriptorSetLayouts.Size(); ++i) {
			auto *lit = mDescLayouts.Find(d.descriptorSetLayouts[i].id);
			if (!lit) {
				NK_VK_ERR("CreateGraphicsPipeline: missing descriptor set layout id=%llu\n",
						  (unsigned long long)d.descriptorSetLayouts[i].id);
				return {};
			}
			setLayouts.PushBack(lit->layout);
		}

		NkVector<VkPushConstantRange> pushRanges;
		if (!d.pushConstants.IsEmpty()) {
			for (uint32 i = 0; i < d.pushConstants.Size(); ++i) {
				VkPushConstantRange pcr{};
				pcr.stageFlags = toVkStageFlags(d.pushConstants[i].stages);
				pcr.offset = d.pushConstants[i].offset;
				pcr.size = d.pushConstants[i].size;
				pushRanges.PushBack(pcr);
			}
		} else {
			pushRanges.PushBack({VK_SHADER_STAGE_ALL, 0, 128});
		}

		VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
		plci.setLayoutCount = (uint32)setLayouts.Size();
		plci.pSetLayouts = setLayouts.IsEmpty() ? nullptr : setLayouts.Data();
		plci.pushConstantRangeCount = (uint32)pushRanges.Size();
		plci.pPushConstantRanges = pushRanges.Data();
		VkPipelineLayout layout = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreatePipelineLayout(mDevice, &plci, nullptr, &layout));

		VkGraphicsPipelineCreateInfo gpci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
		gpci.stageCount = (uint32)stages.Size();
		gpci.pStages = stages.Data();
		gpci.pVertexInputState = &visci;
		gpci.pInputAssemblyState = &iasci;
		gpci.pViewportState = &vpsci;
		gpci.pRasterizationState = &rsci;
		gpci.pMultisampleState = &msci;
		gpci.pDepthStencilState = &dssci;
		gpci.pColorBlendState = &cbsci;
		gpci.pDynamicState = &dsci;
		gpci.layout = layout;
		gpci.renderPass = rpit->renderPass;
		gpci.subpass = d.subpass;

		VkPipeline pipe = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateGraphicsPipelines(mDevice, VK_NULL_HANDLE, 1, &gpci, nullptr, &pipe));

		const VkDescriptorSetLayout firstSetLayout = setLayouts.IsEmpty() ? VK_NULL_HANDLE : setLayouts[0];
		uint64 hid = NextId();
		NkVkPipeline vp;
		vp.pipeline = pipe;
		vp.layout = layout;
		vp.descLayout = firstSetLayout;
		vp.isCompute = false;
		// (12/11/2026, MSAA) de quoi en faire une variante a un autre nombre d'echantillons
		vp.samples = (uint32)echantPipe;
		vp.desc = d;
		vp.desc.debugName = nullptr; // la chaine de l'appelant ne vit pas forcement aussi longtemps
		mPipelines[hid] = vp;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	uint32 NkVulkanDevice::GetVkPipelineSamples(uint64 id) const {
		const auto *it = mPipelines.Find(id);
		return it ? it->samples : 1u;
	}

	NkPipelineHandle NkVulkanDevice::VariantePipelineEchantillons(NkPipelineHandle p, uint32 echantillons, NkRenderPassHandle rp) {
		const int32 k = echantillons == 2 ? 0 : (echantillons == 4 ? 1 : (echantillons == 8 ? 2 : (echantillons == 1 ? 3 : -1)));
		if (k < 0)
			return p;
		NkGraphicsPipelineDesc d;
		{
			threading::NkScopedLockMutex lock(mMutex);
			auto *it = mPipelines.Find(p.id);
			if (!it || it->isCompute || it->samples == echantillons)
				return p;
			if (it->variantes[k] != 0 && mPipelines.Find(it->variantes[k]))
				return NkPipelineHandle{it->variantes[k]};
			d = it->desc;
		}
		d.samples = (NkSampleCount)echantillons;
		if (rp.IsValid())
			d.renderPass = rp;
		d.debugName = "variante MSAA";
		// hors du verrou : CreateGraphicsPipeline le prend lui-meme
		const NkPipelineHandle v = CreateGraphicsPipeline(d);
		if (!v.IsValid())
			return p;
		threading::NkScopedLockMutex lock(mMutex);
		auto *it = mPipelines.Find(p.id);
		if (it)
			it->variantes[k] = v.id;
		NK_VK_LOG("Pipeline id=%llu : variante a %u echantillon(s) creee (id=%llu)\n", (unsigned long long)p.id,
				  (unsigned)echantillons, (unsigned long long)v.id);
		return v;
	}

	uint32 NkVulkanDevice::GetVkRenderPassSamples(uint64 id) const {
		const auto *it = mRenderPasses.Find(id);
		if (!it)
			return 1u;
		if (!it->desc.colorAttachments.IsEmpty())
			return (uint32)it->desc.colorAttachments[0].samples;
		return it->desc.hasDepth ? (uint32)it->desc.depthAttachment.samples : 1u;
	}

	uint32 NkVulkanDevice::GetVkFramebufferSamples(uint64 id) const {
		const auto *it = mFramebuffers.Find(id);
		return it ? GetVkRenderPassSamples(it->renderPassHandle.id) : 1u;
	}

	NkPipelineHandle NkVulkanDevice::CreateComputePipeline(const NkComputePipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto sit = mShaders.Find(d.shader.id);
		if (!sit)
			return {};
		if (sit->stages.Empty())
			return {};

		// Descriptor set layouts du pipeline (SANS ça, les SSBO/UBO du kernel ne sont
		// bindés à RIEN -> le compute lit/écrit du vide -> résultat 0). Le graphique
		// le faisait déjà ; le compute l'ignorait. cf NKTensor GPU (bindings 0..N).
		NkVector<VkDescriptorSetLayout> setLayouts;
		for (uint32 i = 0; i < d.descriptorSetLayouts.Size(); ++i) {
			auto *lit = mDescLayouts.Find(d.descriptorSetLayouts[i].id);
			if (!lit) {
				NK_VK_ERR("CreateComputePipeline: descriptor set layout id=%llu absent\n",
						  (unsigned long long)d.descriptorSetLayouts[i].id);
				return {};
			}
			setLayouts.PushBack(lit->layout);
		}
		VkPushConstantRange pcr{VK_SHADER_STAGE_COMPUTE_BIT, 0, 128};
		VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
		plci.setLayoutCount = (uint32)setLayouts.Size();
		plci.pSetLayouts = setLayouts.IsEmpty() ? nullptr : setLayouts.Data();
		plci.pushConstantRangeCount = 1;
		plci.pPushConstantRanges = &pcr;
		VkPipelineLayout layout = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreatePipelineLayout(mDevice, &plci, nullptr, &layout));

		VkComputePipelineCreateInfo cpci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
		cpci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		cpci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
		cpci.stage.module = sit->stages[0].module;
		cpci.stage.pName = sit->stages[0].entryPoint.c_str();
		cpci.layout = layout;

		VkPipeline pipe = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateComputePipelines(mDevice, VK_NULL_HANDLE, 1, &cpci, nullptr, &pipe));

		uint64 hid = NextId();
		mPipelines[hid] = {pipe, layout, VK_NULL_HANDLE, true};
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyPipeline(NkPipelineHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mPipelines.Find(h.id);
		if (!it)
			return;
		// (12/11) ses variantes a d'autres nombres d'echantillons partent avec lui
		for (int32 k = 0; k < 4; ++k)
			if (it->variantes[k] != 0) {
				if (auto *v = mPipelines.Find(it->variantes[k])) {
					vkDestroyPipeline(mDevice, v->pipeline, nullptr);
					vkDestroyPipelineLayout(mDevice, v->layout, nullptr);
					mPipelines.Erase(it->variantes[k]);
				}
			}
		it = mPipelines.Find(h.id);
		if (!it)
			return;
		vkDestroyPipeline(mDevice, it->pipeline, nullptr);
		vkDestroyPipelineLayout(mDevice, it->layout, nullptr);
		mPipelines.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Render Passes
	// =============================================================================
	// Helper : assume mMutex deja pris. Permet a CreateFramebuffer d'auto-creer
	// un RP "implicite" (compatible attachments du fb) sans deadlocker.
	NkRenderPassHandle NkVulkanDevice::CreateRenderPassUnlocked(const NkRenderPassDesc &d) {
		NkVector<VkAttachmentDescription> attachments;
		NkVector<VkAttachmentReference> colorRefs;
		VkAttachmentReference depthRef{};

		for (uint32 i = 0; i < d.colorAttachments.Size(); i++) {
			auto &a = d.colorAttachments[i];
			VkAttachmentDescription ad{};
			ad.format = ToVkFormat(a.format);
			ad.samples = ToVkSamples(a.samples);
			ad.loadOp = ToVkLoadOp(a.loadOp);
			ad.storeOp = ToVkStoreOp(a.storeOp);
			ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
			ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
			ad.initialLayout =
				a.loadOp == NkLoadOp::NK_LoadOp_Load ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
			ad.finalLayout = (mCreatingSwapchainRenderPass || d.finalForPresent)
								 ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
								 : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			colorRefs.PushBack({(uint32)attachments.Size(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL});
			attachments.PushBack(ad);
		}
		if (d.hasDepth) {
			auto &a = d.depthAttachment;
			VkAttachmentDescription ad{};
			ad.format = ToVkFormat(a.format);
			ad.samples = ToVkSamples(a.samples);
			ad.loadOp = ToVkLoadOp(a.loadOp);
			ad.storeOp = ToVkStoreOp(a.storeOp);
			ad.stencilLoadOp = ToVkLoadOp(a.stencilLoad);
			ad.stencilStoreOp = ToVkStoreOp(a.stencilStore);
			ad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			// finalLayout = DEPTH_STENCIL_ATTACHMENT toujours. Le NkRenderGraph
			// fait sa propre track des layouts et insere des TextureBarrier
			// explicites avant les pass consommatrices (cf NkRenderGraph::
			// InsertBarriers). Si on finalisait en SHADER_READ ici, le graph
			// aurait un old=DEPTH_WRITE qui ne matche pas le actual=SHADER_READ
			// -> VUID-VkImageMemoryBarrier-oldLayout-01197. Source de verite
			// pour les transitions = NkRenderGraph, pas les RPs.
			ad.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
			depthRef = {(uint32)attachments.Size(), VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
			attachments.PushBack(ad);
		}

		VkSubpassDescription spd{};
		spd.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		spd.colorAttachmentCount = (uint32)colorRefs.Size();
		spd.pColorAttachments = colorRefs.Data();
		if (d.hasDepth)
			spd.pDepthStencilAttachment = &depthRef;

		// Dependance d'entree EXTERNAL -> subpass 0 (version d'origine).
		VkSubpassDependency dep{};
		dep.srcSubpass = VK_SUBPASS_EXTERNAL;
		dep.dstSubpass = 0;
		dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
		dep.dstStageMask = dep.srcStageMask;
		dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

		VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
		rpci.attachmentCount = (uint32)attachments.Size();
		rpci.pAttachments = attachments.Data();
		rpci.subpassCount = 1;
		rpci.pSubpasses = &spd;
		rpci.dependencyCount = 1;
		rpci.pDependencies = &dep;

		VkRenderPass rp = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateRenderPass(mDevice, &rpci, nullptr, &rp));
		uint64 hid = NextId();
		mRenderPasses[hid] = {rp, d};
		NkRenderPassHandle h;
		h.id = hid;
		return h;
	}

	NkRenderPassHandle NkVulkanDevice::CreateRenderPass(const NkRenderPassDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		return CreateRenderPassUnlocked(d);
	}

	void NkVulkanDevice::DestroyRenderPass(NkRenderPassHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mRenderPasses.Find(h.id);
		if (!it)
			return;
		vkDestroyRenderPass(mDevice, it->renderPass, nullptr);
		mRenderPasses.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Framebuffers
	// =============================================================================
	NkFramebufferHandle NkVulkanDevice::CreateFramebuffer(const NkFramebufferDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto rpit = mRenderPasses.Find(d.renderPass.id);

		// Fallback : si l'appelant n'a pas fourni de renderPass (convention
		// OpenGL "le fb porte tout"), on en cree un automatiquement a partir
		// des formats des attachments. Garantit un fb VK toujours utilisable
		// par BeginRenderPass(rp=null, fb).
		NkRenderPassHandle implicitRP{};
		if (!rpit && d.renderPass.id == 0) {
			NkRenderPassDesc rpd;
			rpd.colorAttachments.Reserve((uint32)d.colorAttachments.Size());
			for (uint32 i = 0; i < d.colorAttachments.Size(); ++i) {
				auto *tx = mTextures.Find(d.colorAttachments[i].id);
				if (!tx)
					return {};
				NkAttachmentDesc ad;
				ad.format = tx->desc.format;
				ad.samples = tx->desc.samples;
				ad.loadOp = NkLoadOp::NK_LoadOp_Clear;
				ad.storeOp = NkStoreOp::NK_StoreOp_Store;
				rpd.colorAttachments.PushBack(ad);
			}
			if (d.depthAttachment.IsValid()) {
				auto *tx = mTextures.Find(d.depthAttachment.id);
				if (!tx)
					return {};
				rpd.depthAttachment.format = tx->desc.format;
				rpd.depthAttachment.samples = tx->desc.samples;
				rpd.depthAttachment.loadOp = NkLoadOp::NK_LoadOp_Clear;
				rpd.depthAttachment.storeOp = NkStoreOp::NK_StoreOp_Store;
				rpd.hasDepth = true;
			}
			implicitRP = CreateRenderPassUnlocked(rpd);
			rpit = mRenderPasses.Find(implicitRP.id);
		}

		if (!rpit)
			return {};

		// Track le NkRenderPassHandle public (soit fourni, soit l'auto-cree).
		const NkRenderPassHandle rpHandle = (d.renderPass.id != 0) ? d.renderPass : implicitRP;

		NkVector<VkImageView> views;
		uint64 idsVues[9] = {}; // (trr23) les textures des vues, pour reconnaitre une cible detruite
		uint32 nIdsVues = 0;
		for (uint32 i = 0; i < d.colorAttachments.Size(); i++) {
			auto it = mTextures.Find(d.colorAttachments[i].id);
			if (it) {
				views.PushBack(it->view);
				if (nIdsVues < 9)
					idsVues[nIdsVues++] = d.colorAttachments[i].id;
			}
		}
		if (d.depthAttachment.IsValid()) {
			auto it = mTextures.Find(d.depthAttachment.id);
			if (it) {
				views.PushBack(it->view);
				if (nIdsVues < 9)
					idsVues[nIdsVues++] = d.depthAttachment.id;
			}
		}
		VkFramebufferCreateInfo fci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
		fci.renderPass = (VkRenderPass)rpit->renderPass;
		fci.attachmentCount = (uint32)views.Size();
		fci.pAttachments = views.Data();
		fci.width = d.width;
		fci.height = d.height;
		fci.layers = d.layers;
		VkFramebuffer fb = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateFramebuffer(mDevice, &fci, nullptr, &fb));
		uint64 hid = NextId();
		NkVkFramebuffer fbRec{};
		fbRec.framebuffer = fb;
		fbRec.w = d.width;
		fbRec.h = d.height;
		fbRec.renderPass = rpit->renderPass;
		fbRec.renderPassHandle = rpHandle;
		fbRec.colorCount = (uint32)rpit->desc.colorAttachments.Size();
		fbRec.hasDepth = rpit->desc.hasDepth;
		for (uint32 k = 0; k < nIdsVues; ++k) // (trr23)
			fbRec.texIds[k] = idsVues[k];
		fbRec.nTex = nIdsVues;
		fbRec.generation = mGenerationDestructions;
		mFramebuffers[hid] = fbRec;
		NkFramebufferHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyFramebuffer(NkFramebufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mFramebuffers.Find(h.id);
		if (!it)
			return;
		vkDestroyFramebuffer(mDevice, it->framebuffer, nullptr);
		mFramebuffers.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Descriptor Sets
	// =============================================================================
	NkDescSetHandle NkVulkanDevice::CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto toVkStageFlags = [](NkShaderStage stages) -> VkShaderStageFlags {
			const uint32 bits = (uint32)stages;
			VkShaderStageFlags out = 0;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Vertex)
				out |= VK_SHADER_STAGE_VERTEX_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Fragment)
				out |= VK_SHADER_STAGE_FRAGMENT_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Geometry)
				out |= VK_SHADER_STAGE_GEOMETRY_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Tess_Ctrl)
				out |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Tess_Eval)
				out |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Compute)
				out |= VK_SHADER_STAGE_COMPUTE_BIT;
#ifdef VK_SHADER_STAGE_MESH_BIT_EXT
			if (bits & (uint32)NkShaderStage::NK_SLStage_Mesh)
				out |= VK_SHADER_STAGE_MESH_BIT_EXT;
#endif
#ifdef VK_SHADER_STAGE_TASK_BIT_EXT
			if (bits & (uint32)NkShaderStage::NK_SLStage_Task)
				out |= VK_SHADER_STAGE_TASK_BIT_EXT;
#endif
			return out != 0 ? out : VK_SHADER_STAGE_ALL;
		};
		NkVector<VkDescriptorSetLayoutBinding> bindings(d.bindings.Size());
		for (uint32 i = 0; i < d.bindings.Size(); i++) {
			bindings[i].binding = d.bindings[i].binding;
			bindings[i].descriptorType = ToVkDescriptorType(d.bindings[i].type);
			bindings[i].descriptorCount = d.bindings[i].count;
			bindings[i].stageFlags = toVkStageFlags(d.bindings[i].stages);
		}
		// Pour chaque binding : flag UPDATE_AFTER_BIND_BIT pour permettre les
		// BindTextureSampler (= vkUpdateDescriptorSets) tant que le set est
		// bindé à un cmd buffer en cours d'execution (cf. pool flag plus haut).
		// Pattern courant pour les renderers : re-bind tex entre draws sans
		// invalider le cmd buffer.
		NkVector<VkDescriptorBindingFlags> bindingFlags(d.bindings.Size());
		for (uint32 i = 0; i < d.bindings.Size(); ++i) {
			bindingFlags[i] = VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
			// (13/11/2026, plan RTX etape 1) une TLAS ne se met a jour apres liaison que si la carte le permet
			if (d.bindings[i].type == NkDescriptorType::NK_DescriptorType_Acceleration_Structure && !mRtUpdateAfterBind)
				bindingFlags[i] = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
		}
		VkDescriptorSetLayoutBindingFlagsCreateInfo bfci{
			VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
		bfci.bindingCount = (uint32)bindingFlags.Size();
		bfci.pBindingFlags = bindingFlags.Data();

		VkDescriptorSetLayoutCreateInfo dlci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
		dlci.pNext = &bfci;
		dlci.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
		dlci.bindingCount = (uint32)bindings.Size();
		dlci.pBindings = bindings.Data();
		VkDescriptorSetLayout layout = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateDescriptorSetLayout(mDevice, &dlci, nullptr, &layout));
		uint64 hid = NextId();
		mDescLayouts[hid] = {layout, d};
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyDescriptorSetLayout(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mDescLayouts.Find(h.id);
		if (!it)
			return;
		vkDestroyDescriptorSetLayout(mDevice, it->layout, nullptr);
		mDescLayouts.Erase(h.id);
		h.id = 0;
	}

	// (21/12/2026, rendu-tr-socle-21) UN POOL DE DESCRIPTEURS DE PLUS ; il devient celui qui donne. Faux : la carte refuse.
	bool NkVulkanDevice::OuvrirDescPool() {
		VkDescriptorPool neuf = VK_NULL_HANDLE;
		VkDescriptorPoolSize poolSizes[] = {
			// 20480 : supporte la croissance dynamique du pool object-UBO de NkRender3D
			// (cap max 4096 × 2 frames × 2 UBO/set = 16384) + globals/lights/mirror.
			{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 20480},		   {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 256},
			{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000},		   {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 256},
			{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4096}, {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000},
			{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 256},		   {VK_DESCRIPTOR_TYPE_SAMPLER, 256},
			{VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 64},
			// (13/11/2026, plan RTX etape 1) les TLAS lues par rayQuery : cette derniere entree n'est COMPTEE que si
			// les structures d'acceleration sont actives (le type n'existe pas sans l'extension)
			{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 64},
		};
		VkDescriptorPoolCreateInfo dpci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
		// UPDATE_AFTER_BIND_BIT : permet de updater un descriptor set tant qu'il
		// est bindé à un cmd buffer (sans ce flag, vkUpdateDescriptorSets sur
		// un set bindé invalide le cmd buffer entier — VUID-...commandBuffer-
		// recording). Pattern Vulkan 1.2+ standard pour les renderers qui
		// re-bindent textures/samplers entre draws (cas Render2D atlas, etc).
		dpci.flags =
			VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT | VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
		dpci.maxSets = 12288; // cap 4096 × 2 frames = 8192 sets objet + globals/mirror/matériaux
		dpci.poolSizeCount = (uint32)(sizeof(poolSizes) / sizeof(poolSizes[0])) - (mRtActif ? 0u : 1u);
		dpci.pPoolSizes = poolSizes;
		NK_VK_CHECKRET(vkCreateDescriptorPool(mDevice, &dpci, nullptr, &neuf), "vkCreateDescriptorPool");
		mDescPool = neuf;
		mDescPools.PushBack(neuf);
		return true;
	}

	NkDescSetHandle NkVulkanDevice::AllocateDescriptorSet(NkDescSetHandle layoutHandle) {
		threading::NkScopedLockMutex lock(mMutex);
		auto lit = mDescLayouts.Find(layoutHandle.id);
		if (!lit)
			return {};
		VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
		ai.descriptorPool = mDescPool;
		ai.descriptorSetCount = 1;
		ai.pSetLayouts = &lit->layout;
		VkDescriptorSet set = VK_NULL_HANDLE;
		// (20/11/2026, temps-reel-realiste-16) UN REFUS REND UNE POIGNEE INVALIDE. Avant : le refus (le pool plein :
		// VK_ERROR_OUT_OF_POOL_MEMORY, -1000069000) etait journalise puis un jeu NUL etait enregistre sous une poignee
		// VALIDE ; l'appelant, qui teste IsValid(), l'ecrivait et le liait : le pilote plantait plus loin (NKCraft des
		// 4 lampes allumees : la croissance du pool d'objets de NkRender3D jusqu'a 4096 x 3 images en vol).
		VkResult r = vkAllocateDescriptorSets(mDevice, &ai, &set);
		// (21/12/2026, rendu-tr-socle-21) LE POOL PLEIN EN OUVRE UN AUTRE. Avant, le pool d'objets de NkRender3D plafonnait a 3 775
		// dessins par image (12 288 jeux pour trois images en vol) : une grande scene perdait les dessins suivants. La place rendue
		// dans les autres pools sert d'abord ; un jeu que meme un pool neuf refuse ne le garde pas ouvert.
		if (r == VK_ERROR_OUT_OF_POOL_MEMORY || r == VK_ERROR_FRAGMENTED_POOL) {
			static const char *sUnique = getenv("NK_VK_POOL_UNIQUE"); // 1 : le refus d'avant (la contre-epreuve)
			if (!(sUnique && sUnique[0] == '1')) {
				const VkDescriptorPool plein = mDescPool;
				for (usize i = 0; i < mDescPools.Size() && r != VK_SUCCESS; ++i) {
					if (mDescPools[i] == plein)
						continue;
					ai.descriptorPool = mDescPools[i];
					set = VK_NULL_HANDLE;
					r = vkAllocateDescriptorSets(mDevice, &ai, &set);
					if (r == VK_SUCCESS)
						mDescPool = mDescPools[i];
				}
				if (r != VK_SUCCESS && OuvrirDescPool()) {
					ai.descriptorPool = mDescPool;
					set = VK_NULL_HANDLE;
					r = vkAllocateDescriptorSets(mDevice, &ai, &set);
					if (r == VK_SUCCESS) {
						NK_VK_LOG("pool de descripteurs plein : le numero %u s'ouvre\n", (unsigned)mDescPools.Size());
					} else {
						vkDestroyDescriptorPool(mDevice, mDescPool, nullptr);
						mDescPools.PopBack();
						mDescPool = plein;
					}
				}
			}
		}
		if (r != VK_SUCCESS || set == VK_NULL_HANDLE) {
			NK_VK_ERR("vkAllocateDescriptorSets refuse : VkResult=%d (poignee invalide rendue)\n", (int)r);
			return {};
		}
		uint64 hid = NextId();
		mDescSets[hid] = {set, layoutHandle.id};
		mDescSets[hid].pool = mDescPool;
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::FreeDescriptorSet(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mDescSets.Find(h.id);
		if (!it)
			return;
		vkFreeDescriptorSets(mDevice, it->pool, 1, &it->set);
		mDescSets.Erase(h.id);
		h.id = 0;
	}

	void NkVulkanDevice::UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 n) {
		NkVector<VkWriteDescriptorSet> vkWrites;
		NkVector<VkDescriptorBufferInfo> bufInfos;
		bufInfos.Reserve(n);
		NkVector<VkDescriptorImageInfo> imgInfos;
		imgInfos.Reserve(n);
		// (13/11/2026, plan RTX etape 1) les TLAS : la structure et son enregistrement chaine (adresses stables : reserve)
		NkVector<VkAccelerationStructureKHR> asHandles;
		asHandles.Reserve(n);
		NkVector<VkWriteDescriptorSetAccelerationStructureKHR> asInfos;
		asInfos.Reserve(n);

		for (uint32 i = 0; i < n; i++) {
			auto &w = writes[i];
			auto sit = mDescSets.Find(w.set.id);
			if (!sit)
				continue;
			{ // (02/12/2026, trr23) ce que la liaison lie, par identifiant ; le jeu sera reverifie a sa liaison
				const uint32 cle = w.binding | (w.arrayElem << 16);
				uint32 k = 0;
				while (k < sit->nLiens && sit->liens[k].cle != cle)
					++k;
				if (k == sit->nLiens && sit->nLiens < NkVkDescSet::kMaxLiens) {
					sit->liens[k].cle = cle;
					++sit->nLiens;
				}
				if (k < sit->nLiens) {
					sit->liens[k].texId = w.texture.id;
					sit->liens[k].bufId = w.buffer.id;
					sit->liens[k].sampId = w.sampler.id;
				}
				sit->generation = 0;
			}
			VkWriteDescriptorSet ws{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
			ws.dstSet = sit->set;
			ws.dstBinding = w.binding;
			ws.dstArrayElement = w.arrayElem;
			ws.descriptorType = ToVkDescriptorType(w.type);
			ws.descriptorCount = 1;

			if (w.type == NkDescriptorType::NK_DescriptorType_Acceleration_Structure) {
				auto ait = mAccels.Find(w.accelStruct.id);
				if (!mRtActif || !ait || ait->as == VK_NULL_HANDLE)
					continue;
				asHandles.PushBack(ait->as);
				VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
				wa.accelerationStructureCount = 1;
				wa.pAccelerationStructures = &asHandles[asHandles.Size() - 1];
				asInfos.PushBack(wa);
				ws.pNext = &asInfos[asInfos.Size() - 1];
			} else if (w.buffer.IsValid()) {
				auto bit = mBuffers.Find(w.buffer.id);
				if (!bit)
					continue;
				bufInfos.PushBack({bit->buffer, w.bufferOffset, w.bufferRange > 0 ? w.bufferRange : VK_WHOLE_SIZE});
				ws.pBufferInfo = &bufInfos[bufInfos.Size() - 1];
			} else if (w.texture.IsValid()) {
				auto tit = mTextures.Find(w.texture.id);
				VkSampler samp = VK_NULL_HANDLE;
				if (w.sampler.IsValid()) {
					auto sit2 = mSamplers.Find(w.sampler.id);
					if (sit2)
						samp = sit2->sampler;
				}
				if (!tit)
					continue;
				// Convention : la layout dans le descriptor doit etre celle attendue par
				// le shader au moment du sample/load. Pour les sampled images on force
				// SHADER_READ_ONLY_OPTIMAL (toutes les mips/layers seront mises dans cet
				// etat par CreateTexture/Blit chain), pour les storage images GENERAL.
				// Cela evite les erreurs VUID-vkCmdDraw-None-09600 quand un caller laisse
				// textureLayout = NK_UNDEFINED ou NK_TRANSFER_DST par accident.
				VkImageLayout descLayout;
				switch (w.type) {
					case NkDescriptorType::NK_DescriptorType_Sampled_Texture:
					case NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler:
					case NkDescriptorType::NK_DescriptorType_Input_Attachment:
						descLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
						break;
					case NkDescriptorType::NK_DescriptorType_Storage_Texture:
						descLayout = VK_IMAGE_LAYOUT_GENERAL;
						break;
					default:
						descLayout = ToVkImageLayout(w.textureLayout);
						break;
				}
				imgInfos.PushBack({samp, tit->view, descLayout});
				ws.pImageInfo = &imgInfos[imgInfos.Size() - 1];
			}
			vkWrites.PushBack(ws);
		}
		if (!vkWrites.Empty())
			vkUpdateDescriptorSets(mDevice, (uint32)vkWrites.Size(), vkWrites.Data(), 0, nullptr);
	}

	// =============================================================================
	// Command Buffers
	// =============================================================================
	NkICommandBuffer *NkVulkanDevice::CreateCommandBuffer(NkCommandBufferType t) {
		return nkentseu::memory::NkGetDefaultAllocator().New<NkVulkanCommandBuffer>(this, t);
	}

	void NkVulkanDevice::DestroyCommandBuffer(NkICommandBuffer *&cb) {
		nkentseu::memory::NkGetDefaultAllocator().Delete(cb);
		cb = nullptr;
	}

	// =============================================================================
	// Submit
	// =============================================================================
	void NkVulkanDevice::Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) {
		NkVector<VkCommandBuffer> vkcbs;
		for (uint32 i = 0; i < n; i++) {
			auto *vk = dynamic_cast<NkVulkanCommandBuffer *>(cbs[i]);
			if (vk)
				vkcbs.PushBack(vk->GetVkCommandBuffer());
		}
		VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
		si.commandBufferCount = (uint32)vkcbs.Size();
		si.pCommandBuffers = vkcbs.Data();
		VkFence vkFence = VK_NULL_HANDLE;
		if (fence.IsValid()) {
			auto it = mFences.Find(fence.id);
			if (it)
				vkFence = it->fence;
		}
		// (02/12/2026, trr23, demande de noyaux-vitesse) le retour LU (avant : ignore) : VerifierResultat
		VerifierResultat("vkQueueSubmit (Submit)", vkQueueSubmit(mGraphicsQueue, 1, &si, vkFence));
	}

	void NkVulkanDevice::SubmitAndPresent(NkICommandBuffer *cb) {
		if (!mFrameAcquired || mSwapchain == VK_NULL_HANDLE || cb == nullptr)
			return;

		auto &frame = mFrames[mFrameIndex];
		auto *vkcb = dynamic_cast<NkVulkanCommandBuffer *>(cb);
		VkCommandBuffer cmdBuf = vkcb ? vkcb->GetVkCommandBuffer() : VK_NULL_HANDLE;
		if (cmdBuf == VK_NULL_HANDLE)
			return;

		// Fence must be unsignaled before vkQueueSubmit.
		vkResetFences(mDevice, 1, &frame.inFlightFence);

		VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
		si.waitSemaphoreCount = 1;
		si.pWaitSemaphores = &frame.imageAvailable;
		si.pWaitDstStageMask = &waitStage;
		si.commandBufferCount = 1;
		si.pCommandBuffers = &cmdBuf;
		si.signalSemaphoreCount = 1;
		si.pSignalSemaphores = &frame.renderFinished;
		if (VerifierResultat("vkQueueSubmit (SubmitAndPresent)", vkQueueSubmit(mGraphicsQueue, 1, &si,
																			   frame.inFlightFence)) != VK_SUCCESS) {
			return; // (trr23) l'echec est nomme (GetErreurPeripherique), plus un retour muet
		}

		VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
		pi.waitSemaphoreCount = 1;
		pi.pWaitSemaphores = &frame.renderFinished;
		pi.swapchainCount = 1;
		pi.pSwapchains = &mSwapchain;
		pi.pImageIndices = &mCurrentImageIdx;
		VkResult r = vkQueuePresentKHR(mPresentQueue, &pi);
		if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) {
			RecreateSwapchain(mWidth, mHeight);
		} else {
			VerifierResultat("vkQueuePresentKHR", r); // (trr23)
		}

		// External command buffer is reused every frame. Keep submission serialized.
		VerifierResultat("vkWaitForFences (SubmitAndPresent)",
						 vkWaitForFences(mDevice, 1, &frame.inFlightFence, VK_TRUE, UINT64_MAX)); // (trr23)
		mFrameSubmitted = true;
	}

	// =============================================================================
	// Fence
	// =============================================================================
	NkFenceHandle NkVulkanDevice::CreateFence(bool signaled) {
		VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
		if (signaled)
			fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
		VkFence f = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateFence(mDevice, &fi, nullptr, &f));
		uint64 hid = NextId();
		mFences[hid] = {f};
		NkFenceHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyFence(NkFenceHandle &h) {
		auto it = mFences.Find(h.id);
		if (!it)
			return;
		vkDestroyFence(mDevice, it->fence, nullptr);
		mFences.Erase(h.id);
		h.id = 0;
	}

	bool NkVulkanDevice::WaitFence(NkFenceHandle f, uint64 to) {
		auto it = mFences.Find(f.id);
		if (!it)
			return false;
		// (trr24) le retour LU ; avant : return vkWaitForFences(...) == VK_SUCCESS;
		return VerifierResultat("vkWaitForFences (WaitFence)", vkWaitForFences(mDevice, 1, &it->fence, VK_TRUE, to)) ==
			   VK_SUCCESS;
	}

	bool NkVulkanDevice::IsFenceSignaled(NkFenceHandle f) {
		auto it = mFences.Find(f.id);
		if (!it)
			return false;
		// (trr24) le retour LU ; avant : return vkGetFenceStatus(mDevice, it->fence) == VK_SUCCESS;
		return VerifierResultat("vkGetFenceStatus (IsFenceSignaled)", vkGetFenceStatus(mDevice, it->fence)) ==
			   VK_SUCCESS;
	}

	void NkVulkanDevice::ResetFence(NkFenceHandle f) {
		auto it = mFences.Find(f.id);
		if (!it)
			return;
		vkResetFences(mDevice, 1, &it->fence);
	}

	void NkVulkanDevice::WaitIdle() {
		VerifierResultat("vkDeviceWaitIdle (WaitIdle)", vkDeviceWaitIdle(mDevice)); // (trr24) avant : l'appel nu
	}

	// =============================================================================
	// Frame
	// =============================================================================
	// (18/11/2026, temps-reel-realiste-3) LE CHRONO GPU VULKAN (voir NkVulkanDevice.h). Une tranche de requetes par
	// image en vol ; la tranche est remise a zero par le premier tampon de commandes commence dans l'image (hors
	// passe de rendu : vkCmdResetQueryPool l'exige), lue apres l'attente de sa barriere (BeginFrame). Une requete ne
	// s'ecrit qu'une fois par remise a zero : un second debut du meme chrono dans la meme image est ignore.
	void NkVulkanDevice::VkChronoDebutCommandes(VkCommandBuffer cb) {
		if (mChronoPool == VK_NULL_HANDLE || cb == VK_NULL_HANDLE || mChronoRemis[mFrameIndex])
			return;
		vkCmdResetQueryPool(cb, mChronoPool, mFrameIndex * kNkVkChronos * 2u, kNkVkChronos * 2u);
		mChronoRemis[mFrameIndex] = true;
		mChronoDebuts[mFrameIndex] = 0;
		mChronoFins[mFrameIndex] = 0;
	}

	void NkVulkanDevice::VkChronoEcrire(VkCommandBuffer cb, uint32 idx) {
		const uint32 k = idx >> 1;
		if (cb == VK_NULL_HANDLE || k >= kNkVkChronos || mChronoRefuse)
			return;
		if (mChronoPool == VK_NULL_HANDLE) {
			// la premiere demande cree la reserve ; la mesure commence a l'image suivante (tranche remise a zero)
			VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
			qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
			qi.queryCount = MAX_FRAMES * kNkVkChronos * 2u;
			if (!mCaps.timestampQueries || vkCreateQueryPool(mDevice, &qi, nullptr, &mChronoPool) != VK_SUCCESS) {
				mChronoRefuse = true;
				mChronoPool = VK_NULL_HANDLE;
				NK_VK_LOG("chrono GPU absent : horodatages refuses par la carte (timestampComputeAndGraphics = %d)\n",
						  mCaps.timestampQueries ? 1 : 0);
				return;
			}
			VkPhysicalDeviceProperties pr{};
			vkGetPhysicalDeviceProperties(mPhysicalDevice, &pr);
			mChronoPeriodeNs = (float64)pr.limits.timestampPeriod;
			for (uint32 f = 0; f < MAX_FRAMES; ++f)
				mChronoRemis[f] = false;
			return;
		}
		if (!mChronoRemis[mFrameIndex])
			return;
		const uint64 bit = 1ull << k;
		const bool fin = (idx & 1u) != 0u;
		if (fin ? ((mChronoFins[mFrameIndex] & bit) || !(mChronoDebuts[mFrameIndex] & bit)) : (mChronoDebuts[mFrameIndex] & bit))
			return;
		vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, mChronoPool, mFrameIndex * kNkVkChronos * 2u + idx);
		if (fin)
			mChronoFins[mFrameIndex] |= bit;
		else
			mChronoDebuts[mFrameIndex] |= bit;
	}

	void NkVulkanDevice::ChronoRecolter(uint32 tranche) {
		if (mChronoPool == VK_NULL_HANDLE || tranche >= MAX_FRAMES || !mChronoRemis[tranche])
			return;
		const uint64 complets = mChronoDebuts[tranche] & mChronoFins[tranche];
		for (uint32 k = 0; k < kNkVkChronos; ++k) {
			if (!(complets & (1ull << k)))
				continue;
			uint64 v[2] = {0, 0};
			if (vkGetQueryPoolResults(mDevice, mChronoPool, tranche * kNkVkChronos * 2u + 2u * k, 2u, sizeof(v), v,
									  sizeof(uint64), VK_QUERY_RESULT_64_BIT) != VK_SUCCESS)
				continue;
			if (mChronoResN[k] == kNkVkChronoAnneau) { // plein : le plus ancien est perdu
				mChronoResLu[k] = (mChronoResLu[k] + 1u) % kNkVkChronoAnneau;
				--mChronoResN[k];
			}
			const uint32 s = (mChronoResLu[k] + mChronoResN[k]) % kNkVkChronoAnneau;
			mChronoRes[k][s][0] = (uint64)((float64)v[0] * mChronoPeriodeNs);
			mChronoRes[k][s][1] = (uint64)((float64)v[1] * mChronoPeriodeNs);
			++mChronoResN[k];
		}
		mChronoRemis[tranche] = false; // a remettre a zero avant toute nouvelle ecriture
		mChronoDebuts[tranche] = 0;
		mChronoFins[tranche] = 0;
	}

	bool NkVulkanDevice::GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) {
		if (index >= kNkVkChronos || mChronoResN[index] == 0)
			return false;
		const uint32 s = mChronoResLu[index];
		t0 = mChronoRes[index][s][0];
		t1 = mChronoRes[index][s][1];
		mChronoResLu[index] = (s + 1u) % kNkVkChronoAnneau;
		--mChronoResN[index];
		return true;
	}

	bool NkVulkanDevice::BeginFrame(NkFrameContext &frame) {
		if (mSwapchain == VK_NULL_HANDLE || mWidth == 0 || mHeight == 0)
			return false;

		auto &fd = mFrames[mFrameIndex];
		// Wait previous usage of this frame slot.
		// (trr24) le retour LU ; avant : vkWaitForFences(mDevice, 1, &fd.inFlightFence, VK_TRUE, UINT64_MAX);
		VerifierResultat("vkWaitForFences (BeginFrame)",
						 vkWaitForFences(mDevice, 1, &fd.inFlightFence, VK_TRUE, UINT64_MAX));
		ChronoRecolter(mFrameIndex); // (18/11/2026) les horodatages de cette tranche sont termines
		EnvoisDifferesRecolter(false, 0u); // (19/11, trr9) les ecritures sans attente finies

		constexpr uint64 kAcquireTimeoutNs = 1000000000ull; // 1s
		for (int attempt = 0; attempt < 2; ++attempt) {
			VkResult r = vkAcquireNextImageKHR(mDevice, mSwapchain, kAcquireTimeoutNs, fd.imageAvailable,
											   VK_NULL_HANDLE, &mCurrentImageIdx);

			if (r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR) {
				frame.frameIndex = mFrameIndex;
				frame.frameNumber = mFrameNumber;
				frame.frameFence = NkFenceHandle::Null();
				mFrameAcquired = true;
				mFrameSubmitted = false;
				return true;
			}
			if (r == VK_ERROR_OUT_OF_DATE_KHR) {
				RecreateSwapchain(mWidth, mHeight);
				continue;
			}
			// (trr24) un autre echec (appareil perdu...) devient l'erreur nommee ; avant : le retour muet seul
			VerifierResultat("vkAcquireNextImageKHR (BeginFrame)", r);
			return false;
		}
		return false;
	}

	void NkVulkanDevice::EndFrame(NkFrameContext &) {
		auto &frame = mFrames[mFrameIndex];

		// If BeginFrame succeeded but rendering path aborted, consume the acquire semaphore
		// and rebuild swapchain to avoid acquire starvation and signaled-semaphore reuse.
		if (mFrameAcquired && !mFrameSubmitted && mSwapchain != VK_NULL_HANDLE) {
			VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
			VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
			si.waitSemaphoreCount = 1;
			si.pWaitSemaphores = &frame.imageAvailable;
			si.pWaitDstStageMask = &waitStage;
			si.commandBufferCount = 0;
			si.pCommandBuffers = nullptr;
			si.signalSemaphoreCount = 0;
			si.pSignalSemaphores = nullptr;
			// (trr24) les retours LUS ; avant : if (vkQueueSubmit(...) == VK_SUCCESS) { vkQueueWaitIdle(mGraphicsQueue); }
			if (VerifierResultat("vkQueueSubmit (EndFrame)", vkQueueSubmit(mGraphicsQueue, 1, &si, VK_NULL_HANDLE)) ==
				VK_SUCCESS) {
				VerifierResultat("vkQueueWaitIdle (EndFrame)", vkQueueWaitIdle(mGraphicsQueue));
			}
			if (mWidth > 0 && mHeight > 0) {
				RecreateSwapchain(mWidth, mHeight);
			}
		}

		mFrameAcquired = false;
		mFrameSubmitted = false;
		mFrameIndex = (mFrameIndex + 1) % MAX_FRAMES;
		++mFrameNumber;
	}

	void NkVulkanDevice::OnResize(uint32 w, uint32 h) {
		if (w == 0 || h == 0)
			return;
		mWidth = w;
		mHeight = h;
		RecreateSwapchain(w, h);
	}

	// =============================================================================
	// Caps
	// =============================================================================
	void NkVulkanDevice::QueryCaps() {
		VkPhysicalDeviceProperties props;
		vkGetPhysicalDeviceProperties(mPhysicalDevice, &props);
		VkPhysicalDeviceFeatures feats;
		vkGetPhysicalDeviceFeatures(mPhysicalDevice, &feats);
		VkPhysicalDeviceMemoryProperties mp;
		vkGetPhysicalDeviceMemoryProperties(mPhysicalDevice, &mp);

		mCaps.maxTextureDim2D = props.limits.maxImageDimension2D;
		mCaps.maxTextureDim3D = props.limits.maxImageDimension3D;
		mCaps.maxTextureCubeSize = props.limits.maxImageDimensionCube;
		mCaps.maxTextureArrayLayers = props.limits.maxImageArrayLayers;
		mCaps.maxColorAttachments = props.limits.maxColorAttachments;
		mCaps.maxUniformBufferRange = props.limits.maxUniformBufferRange;
		mCaps.maxStorageBufferRange = (uint32)props.limits.maxStorageBufferRange;
		mCaps.maxPushConstantBytes = props.limits.maxPushConstantsSize;
		mCaps.maxVertexAttributes = props.limits.maxVertexInputAttributes;
		mCaps.maxVertexBindings = props.limits.maxVertexInputBindings;
		mCaps.maxComputeGroupSizeX = props.limits.maxComputeWorkGroupSize[0];
		mCaps.maxComputeGroupSizeY = props.limits.maxComputeWorkGroupSize[1];
		mCaps.maxComputeGroupSizeZ = props.limits.maxComputeWorkGroupSize[2];
		// (02/12/2026, trr23, demande de noyaux-vitesse) le nombre maximal de groupes d'un Dispatch, par axe
		mCaps.maxComputeWorkGroupCountX = props.limits.maxComputeWorkGroupCount[0];
		mCaps.maxComputeWorkGroupCountY = props.limits.maxComputeWorkGroupCount[1];
		mCaps.maxComputeWorkGroupCountZ = props.limits.maxComputeWorkGroupCount[2];
		mCaps.maxComputeSharedMemory = props.limits.maxComputeSharedMemorySize;
		mCaps.maxSamplerAnisotropy = (uint32)props.limits.maxSamplerAnisotropy;
		// (19/12/2026, rendu-tr-socle-13) sans la fonction samplerAnisotropy (activee plus haut seulement si la carte l'a),
		// un echantillonneur anisotrope est INVALIDE (VUID-VkSamplerCreateInfo-anisotropyEnable-01070) : la capacite dit 1.
		if (!feats.samplerAnisotropy)
			mCaps.maxSamplerAnisotropy = 1;
		mCaps.minUniformBufferAlign = (uint32)props.limits.minUniformBufferOffsetAlignment;
		mCaps.minStorageBufferAlign = (uint32)props.limits.minStorageBufferOffsetAlignment;

		mCaps.tessellationShaders = feats.tessellationShader;
		mCaps.geometryShaders = feats.geometryShader;
		mCaps.computeShaders = true;
		// (13/11/2026, plan RTX etape 1) vrai seulement si demande ET pris en charge (CreateLogicalDevice)
		mCaps.rayQuery = mRtActif;
		mCaps.rayTracing = mRtActif;
		mCaps.drawIndirect = true;
		mCaps.multiViewport = feats.multiViewport;
		mCaps.independentBlend = feats.independentBlend;
		mCaps.logicOp = feats.logicOp;
		mCaps.textureCompressionBC = feats.textureCompressionBC;
		mCaps.textureCompressionETC2 = feats.textureCompressionETC2;
		mCaps.textureCompressionASTC = feats.textureCompressionASTC_LDR;
		mCaps.timestampQueries = props.limits.timestampComputeAndGraphics;
		mCaps.shaderFloat16 = true; // approximation
		// (25/12/2026) Les drapeaux MSAA sont LUS sur la carte, plus fabriqués. Avant :
		//   mCaps.msaa2x = mCaps.msaa4x = mCaps.msaa8x = true;
		// soit 2x, 4x et 8x promis sur toute carte, et 16x refusé même là où il existe. Un nombre
		// d'échantillons n'est honorable que s'il l'est à la fois pour une cible de couleur et pour une
		// cible de profondeur (une passe MSAA a les deux).
		const VkSampleCountFlags echantillons =
			props.limits.framebufferColorSampleCounts & props.limits.framebufferDepthSampleCounts;
		mCaps.msaa2x = (echantillons & VK_SAMPLE_COUNT_2_BIT) != 0;
		mCaps.msaa4x = (echantillons & VK_SAMPLE_COUNT_4_BIT) != 0;
		mCaps.msaa8x = (echantillons & VK_SAMPLE_COUNT_8_BIT) != 0;
		mCaps.msaa16x = (echantillons & VK_SAMPLE_COUNT_16_BIT) != 0;

		// VRAM
		for (uint32 i = 0; i < mp.memoryHeapCount; i++)
			if (mp.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
				mCaps.vramBytes += mp.memoryHeaps[i].size;
	}

	// =============================================================================
	// Accesseurs internes
	// =============================================================================
	VkRenderPass NkVulkanDevice::GetVkRenderPass(uint64 id) const {
		const auto *it = mRenderPasses.Find(id);
		return it ? it->renderPass : VK_NULL_HANDLE;
	}

	uint32 NkVulkanDevice::GetVkRenderPassColorCount(uint64 id) const {
		const auto *it = mRenderPasses.Find(id);
		return it ? (uint32)it->desc.colorAttachments.Size() : 0u;
	}

	bool NkVulkanDevice::GetVkRenderPassHasDepth(uint64 id) const {
		const auto *it = mRenderPasses.Find(id);
		return it ? it->desc.hasDepth : false;
	}

	VkFramebuffer NkVulkanDevice::GetVkFB(uint64 id) const {
		const auto *it = mFramebuffers.Find(id);
		return it ? it->framebuffer : VK_NULL_HANDLE;
	}

	VkRenderPass NkVulkanDevice::GetVkFramebufferRenderPass(uint64 id) const {
		const auto *it = mFramebuffers.Find(id);
		return it ? it->renderPass : VK_NULL_HANDLE;
	}

	uint32 NkVulkanDevice::GetVkFramebufferColorCount(uint64 id) const {
		const auto *it = mFramebuffers.Find(id);
		return it ? it->colorCount : 0u;
	}

	bool NkVulkanDevice::GetVkFramebufferHasDepth(uint64 id) const {
		const auto *it = mFramebuffers.Find(id);
		return it ? it->hasDepth : false;
	}

	NkRenderPassHandle NkVulkanDevice::GetFramebufferRenderPass(NkFramebufferHandle fb) const {
		const auto *it = mFramebuffers.Find(fb.id);
		return it ? it->renderPassHandle : NkRenderPassHandle{};
	}

	VkBuffer NkVulkanDevice::GetVkBuffer(uint64 id) const {
		const auto *it = mBuffers.Find(id);
		return it ? it->buffer : VK_NULL_HANDLE;
	}

	VkImage NkVulkanDevice::GetVkImage(uint64 id) const {
		const auto *it = mTextures.Find(id);
		return it ? it->image : VK_NULL_HANDLE;
	}

	VkImageView NkVulkanDevice::GetVkImageView(uint64 id) const {
		const auto *it = mTextures.Find(id);
		return it ? it->view : VK_NULL_HANDLE;
	}

	VkSampler NkVulkanDevice::GetVkSampler(uint64 id) const {
		const auto *it = mSamplers.Find(id);
		return it ? it->sampler : VK_NULL_HANDLE;
	}

	VkPipeline NkVulkanDevice::GetVkPipeline(uint64 id) const {
		const auto *it = mPipelines.Find(id);
		return it ? it->pipeline : VK_NULL_HANDLE;
	}

	VkPipelineLayout NkVulkanDevice::GetVkPipelineLayout(uint64 id) const {
		const auto *it = mPipelines.Find(id);
		return it ? it->layout : VK_NULL_HANDLE;
	}

	VkDescriptorSet NkVulkanDevice::GetVkDescSet(uint64 id) const {
		const auto *it = mDescSets.Find(id);
		return it ? it->set : VK_NULL_HANDLE;
	}

	// (02/12/2026, trr23) LES LIAISONS ORPHELINES (NkLiaisonsOrphelines.h). Vulkan detruit la vue tout de suite et le
	// VkDescriptorSet (le VkFramebuffer) la garde : le lier ensuite ferait lire une vue liberee. Une destruction fait
	// monter la generation ; le jeu est reverifie a sa prochaine liaison (une comparaison d'entiers sinon) et, orphelin,
	// il est REFUSE (le tampon de commandes saute alors les traces qui en dependent).
	bool NkVulkanDevice::JeuUtilisable(uint64 setId) {
		auto *ds = mDescSets.Find(setId);
		if (!ds || NkRhiLiaisonsMutation())
			return true; // inconnu : comme avant ; mutation : la contre-epreuve du banc (verification coupee)
		if (ds->generation != mGenerationDestructions) {
			threading::NkScopedLockMutex lock(mMutex);
			ds->orphelin = false;
			for (uint32 k = 0; k < ds->nLiens && !ds->orphelin; ++k) {
				const auto &l = ds->liens[k];
				if ((l.texId != 0 && !mTextures.Find(l.texId)) || (l.bufId != 0 && !mBuffers.Find(l.bufId)) ||
					(l.sampId != 0 && !mSamplers.Find(l.sampId)))
					ds->orphelin = true;
			}
			ds->generation = mGenerationDestructions;
		}
		if (!ds->orphelin)
			return true;
		++mLiaisonsOrphelines;
		if (mLiaisonsOrphelines <= kNkRhiLiaisonsJournalMax)
			NK_VK_ERR("LIAISON ORPHELINE : le jeu #%llu lie une ressource detruite : liaison REFUSEE, traces sautes (%llu "
					  "en tout)\n",
					  (unsigned long long)setId, (unsigned long long)mLiaisonsOrphelines);
		return false;
	}

	bool NkVulkanDevice::FramebufferUtilisable(uint64 fbId) {
		auto *fb = mFramebuffers.Find(fbId);
		if (!fb || NkRhiLiaisonsMutation())
			return true;
		if (fb->generation != mGenerationDestructions) {
			threading::NkScopedLockMutex lock(mMutex);
			fb->orphelin = false;
			for (uint32 k = 0; k < fb->nTex; ++k)
				if (fb->texIds[k] != 0 && !mTextures.Find(fb->texIds[k]))
					fb->orphelin = true;
			fb->generation = mGenerationDestructions;
		}
		if (!fb->orphelin)
			return true;
		++mLiaisonsOrphelines;
		if (mLiaisonsOrphelines <= kNkRhiLiaisonsJournalMax)
			NK_VK_ERR("LIAISON ORPHELINE : le framebuffer #%llu a une cible detruite : passe REFUSEE (%llu en tout)\n",
					  (unsigned long long)fbId, (unsigned long long)mLiaisonsOrphelines);
		return false;
	}

	// (02/12/2026, trr23, demande de noyaux-vitesse) LE RETOUR LU, jamais ignore : un appareil perdu devient l'erreur
	// nommee de NkIDevice (la premiere ; journalisee avec le nom Vulkan, que le garde-fou des courses reconnait).
	VkResult NkVulkanDevice::VerifierResultat(const char *ou, VkResult r) {
		// (trr24) avant : la mutation etait testee avec les succes, dans le meme if ; elle passe en tete pour que la
		// contre-epreuve coupe aussi le releve des retours lus
		if (NkRhiSoumissionMutation())
			return r;
		if (NkRhiRetoursLus()) { // (trr24) le releve : le nom de l'appel, une fois (par adresse : des litteraux)
			bool connu = false;
			for (uint32 i = 0; i < mNbRetoursLus && !connu; ++i)
				connu = mRetoursLus[i] == ou;
			if (!connu && mNbRetoursLus < 32u)
				mRetoursLus[mNbRetoursLus++] = ou;
		}
		if (r == VK_SUCCESS || r == VK_TIMEOUT || r == VK_NOT_READY || r == VK_SUBOPTIMAL_KHR)
			return r;
		NkErreurPeripherique e = NkErreurPeripherique::NK_ErreurPeripherique_Soumission_Refusee;
		const char *nom = "VK_ERROR (autre)";
		if (r == VK_ERROR_DEVICE_LOST) {
			e = NkErreurPeripherique::NK_ErreurPeripherique_Peripherique_Perdu;
			nom = "VK_ERROR_DEVICE_LOST";
		} else if (r == VK_ERROR_OUT_OF_HOST_MEMORY || r == VK_ERROR_OUT_OF_DEVICE_MEMORY) {
			e = NkErreurPeripherique::NK_ErreurPeripherique_Memoire_Epuisee;
			nom = r == VK_ERROR_OUT_OF_HOST_MEMORY ? "VK_ERROR_OUT_OF_HOST_MEMORY" : "VK_ERROR_OUT_OF_DEVICE_MEMORY";
		}
		if (NoterErreurPeripherique(e, ou, (int64)r))
			NK_VK_ERR("ERREUR DU PERIPHERIQUE : %s : %s\n", nom, mErreurPeripheriqueTexte);
		return r;
	}

	// (02/12/2026, trr24) voir la declaration : le texte compare, sans la bibliotheque du C
	bool NkVulkanDevice::RetourLu(const char *ou) const {
		if (!ou)
			return false;
		for (uint32 i = 0; i < mNbRetoursLus; ++i) {
			const char *a = mRetoursLus[i];
			const char *b = ou;
			while (*a && *a == *b) {
				++a;
				++b;
			}
			if (*a == 0 && *b == 0)
				return true;
		}
		return false;
	}

	bool NkVulkanDevice::IsComputePipeline(uint64 id) const {
		const auto *it = mPipelines.Find(id);
		return it && it->isCompute;
	}

	NkTextureDesc NkVulkanDevice::GetTextureDesc(uint64 id) const {
		const auto *it = mTextures.Find(id);
		return it ? it->desc : NkTextureDesc{};
	}

	NkBufferDesc NkVulkanDevice::GetBufferDesc(uint64 id) const {
		const auto *it = mBuffers.Find(id);
		return it ? it->desc : NkBufferDesc{};
	}

	NkGPUFormat NkVulkanDevice::GetSwapchainFormat() const {
		if (mSwapFormat == VK_FORMAT_B8G8R8A8_SRGB)
			return NkGPUFormat::NK_GPUFormat_BGRA8_SRGB;
		if (mSwapFormat == VK_FORMAT_B8G8R8A8_UNORM)
			return NkGPUFormat::NK_GPUFormat_BGRA8_Unorm;
		if (mSwapFormat == VK_FORMAT_R8G8B8A8_SRGB)
			return NkGPUFormat::NK_GPUFormat_RGBA8_SRGB;
		return NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
	}

	// =============================================================================
	// Conversions Vk
	// =============================================================================
	VkFormat NkVulkanDevice::ToVkFormat(NkGPUFormat f) {
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R8_Unorm:
				return VK_FORMAT_R8_UNORM;
			case NkGPUFormat::NK_GPUFormat_RG8_Unorm:
				return VK_FORMAT_R8G8_UNORM;
			case NkGPUFormat::NK_GPUFormat_RGBA8_Unorm:
				return VK_FORMAT_R8G8B8A8_UNORM;
			case NkGPUFormat::NK_GPUFormat_RGBA8_SRGB:
				return VK_FORMAT_R8G8B8A8_SRGB;
			case NkGPUFormat::NK_GPUFormat_BGRA8_Unorm:
				return VK_FORMAT_B8G8R8A8_UNORM;
			case NkGPUFormat::NK_GPUFormat_BGRA8_SRGB:
				return VK_FORMAT_B8G8R8A8_SRGB;
			case NkGPUFormat::NK_GPUFormat_R16_Float:
				return VK_FORMAT_R16_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
				return VK_FORMAT_R16G16_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_RGBA16_Float:
				return VK_FORMAT_R16G16B16A16_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_R32_Float:
				return VK_FORMAT_R32_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
				return VK_FORMAT_R32G32_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_RGB32_Float:
				return VK_FORMAT_R32G32B32_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_RGBA32_Float:
				return VK_FORMAT_R32G32B32A32_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_R32_Uint:
				return VK_FORMAT_R32_UINT;
			case NkGPUFormat::NK_GPUFormat_RG32_Uint:
				return VK_FORMAT_R32G32_UINT;
			case NkGPUFormat::NK_GPUFormat_D16_Unorm:
				return VK_FORMAT_D16_UNORM;
			case NkGPUFormat::NK_GPUFormat_D32_Float:
				return VK_FORMAT_D32_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint:
				return VK_FORMAT_D24_UNORM_S8_UINT;
			case NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint:
				return VK_FORMAT_D32_SFLOAT_S8_UINT;
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm:
				return VK_FORMAT_BC1_RGB_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB:
				return VK_FORMAT_BC1_RGB_SRGB_BLOCK;
			// ⚠️ Completes le 2026-09-07 : `NK_GPUFormat_BC3_SRGB` et `NK_GPUFormat_BC5_Snorm` tombaient
			// au `default:`, donc sur un format NON COMPRESSE. Le meme trou a fait
			// planter le pilote DX11 (33 Mo lus dans un tampon de 8) et produit 25
			// erreurs sur OpenGL. Trouve en cherchant le defaut dans TOUS les
			// dorsaux le jour ou il a ete corrige dans un seul.
			case NkGPUFormat::NK_GPUFormat_BC3_Unorm:
				return VK_FORMAT_BC3_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC3_SRGB:
				return VK_FORMAT_BC3_SRGB_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC5_Unorm:
				return VK_FORMAT_BC5_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC5_Snorm:
				return VK_FORMAT_BC5_SNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC7_Unorm:
				return VK_FORMAT_BC7_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC7_SRGB:
				return VK_FORMAT_BC7_SRGB_BLOCK;
			case NkGPUFormat::NK_GPUFormat_ETC2_RGB_Unorm:
				return VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_ASTC_4_X4_Unorm:
				return VK_FORMAT_ASTC_4x4_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_ASTC_4_X4_SRGB:
				return VK_FORMAT_ASTC_4x4_SRGB_BLOCK;
			case NkGPUFormat::NK_GPUFormat_R11G11B10_Float:
				return VK_FORMAT_B10G11R11_UFLOAT_PACK32;
			case NkGPUFormat::NK_GPUFormat_A2B10G10R10_Unorm:
				return VK_FORMAT_A2B10G10R10_UNORM_PACK32;
			default:
				return VK_FORMAT_R8G8B8A8_UNORM;
		}
	}

	VkFilter NkVulkanDevice::ToVkFilter(NkFilter f) {
		return f == NkFilter::NK_Filter_Nearest ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
	}

	VkSamplerMipmapMode NkVulkanDevice::ToVkMipFilter(NkMipFilter f) {
		return f == NkMipFilter::NK_MipFilter_Nearest ? VK_SAMPLER_MIPMAP_MODE_NEAREST : VK_SAMPLER_MIPMAP_MODE_LINEAR;
	}

	VkSamplerAddressMode NkVulkanDevice::ToVkAddressMode(NkAddressMode a) {
		switch (a) {
			case NkAddressMode::NK_AddressMode_Repeat:
				return VK_SAMPLER_ADDRESS_MODE_REPEAT;
			case NkAddressMode::NK_AddressMode_Mirrored_Repeat:
				return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
			case NkAddressMode::NK_AddressMode_Clamp_To_Edge:
				return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
			case NkAddressMode::NK_AddressMode_Clamp_To_Border:
				return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
			default:
				return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		}
	}

	VkCompareOp NkVulkanDevice::ToVkCompareOp(NkCompareOp op) {
		switch (op) {
			case NkCompareOp::NK_CompareOp_Never:
				return VK_COMPARE_OP_NEVER;
			case NkCompareOp::NK_CompareOp_Less:
				return VK_COMPARE_OP_LESS;
			case NkCompareOp::NK_CompareOp_Equal:
				return VK_COMPARE_OP_EQUAL;
			case NkCompareOp::NK_CompareOp_Less_Equal:
				return VK_COMPARE_OP_LESS_OR_EQUAL;
			case NkCompareOp::NK_CompareOp_Greater:
				return VK_COMPARE_OP_GREATER;
			case NkCompareOp::NK_CompareOp_Not_Equal:
				return VK_COMPARE_OP_NOT_EQUAL;
			case NkCompareOp::NK_CompareOp_Greater_Equal:
				return VK_COMPARE_OP_GREATER_OR_EQUAL;
			default:
				return VK_COMPARE_OP_ALWAYS;
		}
	}

	VkBlendFactor NkVulkanDevice::ToVkBlendFactor(NkBlendFactor f) {
		switch (f) {
			case NkBlendFactor::NK_BlendFactor_Zero:
				return VK_BLEND_FACTOR_ZERO;
			case NkBlendFactor::NK_BlendFactor_One:
				return VK_BLEND_FACTOR_ONE;
			case NkBlendFactor::NK_BlendFactor_Src_Color:
				return VK_BLEND_FACTOR_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Color:
				return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha:
				return VK_BLEND_FACTOR_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha:
				return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Dst_Alpha:
				return VK_BLEND_FACTOR_DST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Alpha:
				return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha_Saturate:
				return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
			default:
				return VK_BLEND_FACTOR_ONE;
		}
	}

	VkBlendOp NkVulkanDevice::ToVkBlendOp(NkBlendOp op) {
		switch (op) {
			case NkBlendOp::NK_BlendOp_Add:
				return VK_BLEND_OP_ADD;
			case NkBlendOp::NK_BlendOp_Sub:
				return VK_BLEND_OP_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Rev_Sub:
				return VK_BLEND_OP_REVERSE_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Min:
				return VK_BLEND_OP_MIN;
			case NkBlendOp::NK_BlendOp_Max:
				return VK_BLEND_OP_MAX;
			default:
				return VK_BLEND_OP_ADD;
		}
	}

	VkPrimitiveTopology NkVulkanDevice::ToVkTopology(NkPrimitiveTopology t) {
		switch (t) {
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List:
				return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Strip:
				return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_List:
				return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip:
				return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Point_List:
				return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Patch_List:
				return VK_PRIMITIVE_TOPOLOGY_PATCH_LIST;
			default:
				return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		}
	}

	VkPolygonMode NkVulkanDevice::ToVkPolygonMode(NkFillMode f) {
		switch (f) {
			case NkFillMode::NK_FillMode_Wireframe:
				return VK_POLYGON_MODE_LINE;
			case NkFillMode::NK_FillMode_Point:
				return VK_POLYGON_MODE_POINT;
			default:
				return VK_POLYGON_MODE_FILL;
		}
	}

	VkCullModeFlags NkVulkanDevice::ToVkCullMode(NkCullMode c) {
		switch (c) {
			case NkCullMode::NK_CullMode_None:
				return VK_CULL_MODE_NONE;
			case NkCullMode::NK_CullMode_Front:
				return VK_CULL_MODE_FRONT_BIT;
			default:
				return VK_CULL_MODE_BACK_BIT;
		}
	}

	VkFrontFace NkVulkanDevice::ToVkFrontFace(NkFrontFace f) {
		return f == NkFrontFace::NK_FrontFace_CW ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
	}

	VkSampleCountFlagBits NkVulkanDevice::ToVkSamples(NkSampleCount s) {
		switch (s) {
			case NkSampleCount::NK_SampleCount_S2:
				return VK_SAMPLE_COUNT_2_BIT;
			case NkSampleCount::NK_SampleCount_S4:
				return VK_SAMPLE_COUNT_4_BIT;
			case NkSampleCount::NK_SampleCount_S8:
				return VK_SAMPLE_COUNT_8_BIT;
			case NkSampleCount::NK_SampleCount_S16:
				return VK_SAMPLE_COUNT_16_BIT;
			default:
				return VK_SAMPLE_COUNT_1_BIT;
		}
	}

	VkImageType NkVulkanDevice::ToVkImageType(NkTextureType t) {
		switch (t) {
			case NkTextureType::NK_TextureType_Tex_1D:
				return VK_IMAGE_TYPE_1D;
			case NkTextureType::NK_TextureType_Tex_3D:
				return VK_IMAGE_TYPE_3D;
			default:
				return VK_IMAGE_TYPE_2D;
		}
	}

	VkImageViewType NkVulkanDevice::ToVkImageViewType(NkTextureType t, bool cube, uint32 layers) {
		if (cube && layers > 6)
			return VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
		if (cube)
			return VK_IMAGE_VIEW_TYPE_CUBE;
		switch (t) {
			case NkTextureType::NK_TextureType_Tex_1D:
				return VK_IMAGE_VIEW_TYPE_1D;
			case NkTextureType::NK_TextureType_Tex_3D:
				return VK_IMAGE_VIEW_TYPE_3D;
			case NkTextureType::NK_TextureType_Tex_2D_Array:
				return VK_IMAGE_VIEW_TYPE_2D_ARRAY;
			default:
				return VK_IMAGE_VIEW_TYPE_2D;
		}
	}

	VkShaderStageFlagBits NkVulkanDevice::ToVkShaderStage(NkShaderStage s) {
		switch (s) {
			case NkShaderStage::NK_SLStage_Vertex:
				return VK_SHADER_STAGE_VERTEX_BIT;
			case NkShaderStage::NK_SLStage_Fragment:
				return VK_SHADER_STAGE_FRAGMENT_BIT;
			case NkShaderStage::NK_SLStage_Geometry:
				return VK_SHADER_STAGE_GEOMETRY_BIT;
			case NkShaderStage::NK_SLStage_Tess_Ctrl:
				return VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
			case NkShaderStage::NK_SLStage_Tess_Eval:
				return VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
			case NkShaderStage::NK_SLStage_Compute:
				return VK_SHADER_STAGE_COMPUTE_BIT;
			default:
				return VK_SHADER_STAGE_ALL;
		}
	}

	VkDescriptorType NkVulkanDevice::ToVkDescriptorType(NkDescriptorType t) {
		switch (t) {
			case NkDescriptorType::NK_DescriptorType_Uniform_Buffer:
				return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			case NkDescriptorType::NK_DescriptorType_Uniform_Buffer_Dynamic:
				return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
			case NkDescriptorType::NK_DescriptorType_Storage_Buffer:
				return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			case NkDescriptorType::NK_DescriptorType_Storage_Buffer_Dynamic:
				return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
			case NkDescriptorType::NK_DescriptorType_Sampled_Texture:
				return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
			case NkDescriptorType::NK_DescriptorType_Storage_Texture:
				return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
			case NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler:
				return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			case NkDescriptorType::NK_DescriptorType_Sampler:
				return VK_DESCRIPTOR_TYPE_SAMPLER;
			case NkDescriptorType::NK_DescriptorType_Input_Attachment:
				return VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
			case NkDescriptorType::NK_DescriptorType_Acceleration_Structure:
				return VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
			default:
				return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		}
	}

	VkAttachmentLoadOp NkVulkanDevice::ToVkLoadOp(NkLoadOp op) {
		switch (op) {
			case NkLoadOp::NK_LoadOp_Clear:
				return VK_ATTACHMENT_LOAD_OP_CLEAR;
			case NkLoadOp::NK_LoadOp_Load:
				return VK_ATTACHMENT_LOAD_OP_LOAD;
			default:
				return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		}
	}

	VkAttachmentStoreOp NkVulkanDevice::ToVkStoreOp(NkStoreOp op) {
		switch (op) {
			case NkStoreOp::NK_StoreOp_Store:
				return VK_ATTACHMENT_STORE_OP_STORE;
			default:
				return VK_ATTACHMENT_STORE_OP_DONT_CARE;
		}
	}

	VkImageLayout NkVulkanDevice::ToVkImageLayout(NkResourceState s) {
		switch (s) {
			case NkResourceState::NK_ResourceState_Undefined:
				return VK_IMAGE_LAYOUT_UNDEFINED;
			case NkResourceState::NK_ResourceState_Render_Target:
				return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			case NkResourceState::NK_ResourceState_Depth_Read:
				return VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
			case NkResourceState::NK_ResourceState_Depth_Write:
				return VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
			case NkResourceState::NK_ResourceState_Shader_Read:
				return VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			case NkResourceState::NK_ResourceState_Unordered_Access:
				return VK_IMAGE_LAYOUT_GENERAL;
			case NkResourceState::NK_ResourceState_Transfer_Src:
				return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
			case NkResourceState::NK_ResourceState_Transfer_Dst:
				return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			case NkResourceState::NK_ResourceState_Present:
				return VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
			default:
				return VK_IMAGE_LAYOUT_GENERAL;
		}
	}

	VkVertexInputRate NkVulkanDevice::ToVkInputRate(bool inst) {
		return inst ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX;
	}

	VkFormat NkVulkanDevice::ToVkVertexFormat(NkVertexFormat f) {
		switch (f) {
			case NkVertexFormat::NK_GPUFormat_R8_Unorm:
				return VK_FORMAT_R8_UNORM;
			case NkVertexFormat::NK_GPUFormat_RG8_Unorm:
				return VK_FORMAT_R8G8_UNORM;
			case NkVertexFormat::NK_GPUFormat_RGBA8_Unorm:
			case NkVertexFormat::NK_GPUFormat_R8G8B8A8_Unorm_Packed:
				return VK_FORMAT_R8G8B8A8_UNORM;
			case NkVertexFormat::NK_GPUFormat_RGBA8_Snorm:
				return VK_FORMAT_R8G8B8A8_SNORM;
			case NkVertexFormat::NK_GPUFormat_R16_Float:
				return VK_FORMAT_R16_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_RG16_Float:
				return VK_FORMAT_R16G16_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_RGBA16_Float:
				return VK_FORMAT_R16G16B16A16_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_R16_Uint:
				return VK_FORMAT_R16_UINT;
			case NkVertexFormat::NK_GPUFormat_RG16_Uint:
				return VK_FORMAT_R16G16_UINT;
			case NkVertexFormat::NK_GPUFormat_RGBA16_Uint:
				return VK_FORMAT_R16G16B16A16_UINT;
			case NkVertexFormat::NK_GPUFormat_R32_Float:
				return VK_FORMAT_R32_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_RG32_Float:
				return VK_FORMAT_R32G32_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_RGB32_Float:
				return VK_FORMAT_R32G32B32_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Float:
				return VK_FORMAT_R32G32B32A32_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_R32_Uint:
				return VK_FORMAT_R32_UINT;
			case NkVertexFormat::NK_GPUFormat_RG32_Uint:
				return VK_FORMAT_R32G32_UINT;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Uint:
				return VK_FORMAT_R32G32B32A32_UINT;
			case NkVertexFormat::NK_GPUFormat_R32_Sint:
				return VK_FORMAT_R32_SINT;
			case NkVertexFormat::NK_GPUFormat_RG32_Sint:
				return VK_FORMAT_R32G32_SINT;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Sint:
				return VK_FORMAT_R32G32B32A32_SINT;
			case NkVertexFormat::NK_GPUFormat_A2B10G10R10_Unorm:
				return VK_FORMAT_A2B10G10R10_UNORM_PACK32;
			default:
				return VK_FORMAT_R32G32B32_SFLOAT;
		}
	}

} // namespace nkentseu

#endif // NK_RHI_VK_ENABLED
