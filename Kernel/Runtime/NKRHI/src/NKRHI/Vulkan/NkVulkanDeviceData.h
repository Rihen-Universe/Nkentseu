// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKVULKANDEVICEDATA_H__
#define __NKENTSEU_NKRHI_NKVULKANDEVICEDATA_H__
// =============================================================================
// NkVulkanDeviceData.h — Données internes du device Vulkan
// =============================================================================
/**
 * @file NkVulkanDeviceData.h
 * @brief Une ANCIENNE copie des données internes du dorsal Vulkan, incluse par aucun fichier du dépôt.
 * @note Défaut connu : elle redéfinit NkVkAllocation, NkVkBuffer... déjà définis (plus complets) dans
 *       NkVulkanDevice.h ; inclure les deux en-têtes ne compile pas. La référence est NkVulkanDevice.h ; ce fichier
 *       est gardé, pas supprimé, en attendant la décision de le retirer.
 * @ingroup RHIModule
 */
#include "NKCore/NkTypes.h"
#include "NKRHI/Core/NkTypes.h"
#include "NKRHI/Core/NkDescs.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#if !defined(NKENTSEU_HAS_VULKAN_HEADERS)
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN) || defined(__EMSCRIPTEN__)
#define NKENTSEU_HAS_VULKAN_HEADERS 0
#elif defined(__has_include)
#if __has_include(<vulkan/vulkan.h>)
#define NKENTSEU_HAS_VULKAN_HEADERS 1
#else
#define NKENTSEU_HAS_VULKAN_HEADERS 0
#endif
#else
#define NKENTSEU_HAS_VULKAN_HEADERS 0
#endif
#endif

#if NKENTSEU_HAS_VULKAN_HEADERS
#include <vulkan/vulkan.h>
#endif

#ifdef VK_USE_PLATFORM_ANDROID_KHR
#ifdef NKENTSEU_PLATFORM_ANDROID
#include <vulkan/vulkan_android.h>
#include <android/native_window.h>
#endif
#endif

namespace nkentseu {

#if NKENTSEU_HAS_VULKAN_HEADERS

	static constexpr uint32 kNkVkMaxFrames = 3;
	static constexpr uint32 kNkVkMaxImages = 8;

	// =============================================================================
	// Allocateur mémoire Vulkan simplifié (sans VMA)
	// =============================================================================
	/**
	 * @struct NkVkAllocation
	 * @brief Ancienne copie de NkVkAllocation (voir NkVulkanDevice.h) : un bloc de mémoire Vulkan et sa projection.
	 */
	struct NkVkAllocation {
			VkDeviceMemory memory = VK_NULL_HANDLE;
			VkDeviceSize offset = 0;
			VkDeviceSize size = 0;
			void *mapped = nullptr; // != nullptr si persistently mapped
	};

	// =============================================================================
	// Objets internes
	// =============================================================================
	/**
	 * @struct NkVkBuffer
	 * @brief Ancienne copie de NkVkBuffer (voir NkVulkanDevice.h).
	 */
	struct NkVkBuffer {
			VkBuffer buffer = VK_NULL_HANDLE;
			NkVkAllocation alloc;
			NkBufferDesc desc;
			NkResourceState state = NkResourceState::NK_ResourceState_Common;
	};

	/**
	 * @struct NkVkTexture
	 * @brief Ancienne copie de NkVkTexture (voir NkVulkanDevice.h).
	 */
	struct NkVkTexture {
			VkImage image = VK_NULL_HANDLE;
			VkImageView view = VK_NULL_HANDLE;
			NkVkAllocation alloc;
			NkTextureDesc desc;
			VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
			bool isSwapchain = false;
	};

	/**
	 * @struct NkVkSampler
	 * @brief Ancienne copie de NkVkSampler (voir NkVulkanDevice.h).
	 */
	struct NkVkSampler {
			VkSampler sampler = VK_NULL_HANDLE;
	};

	/**
	 * @struct NkVkShader
	 * @brief Ancienne copie de NkVkShader (voir NkVulkanDevice.h), avec un NkString pour le point d'entrée.
	 */
	struct NkVkShader {
			/**
			 * @struct Stage
			 * @brief Un étage : son module, son type, et le nom de son point d'entrée.
			 */
			struct Stage {
					VkShaderModule module = VK_NULL_HANDLE;
					VkShaderStageFlagBits stage{};
					NkString entryPoint = "main";
			};

			NkVector<Stage> stages;
	};

	/**
	 * @struct NkVkPipeline
	 * @brief Ancienne copie de NkVkPipeline, sans les variantes MSAA (voir NkVulkanDevice.h).
	 */
	struct NkVkPipeline {
			VkPipeline pipeline = VK_NULL_HANDLE;
			VkPipelineLayout layout = VK_NULL_HANDLE;
			VkDescriptorSetLayout descLayout = VK_NULL_HANDLE;
			bool isCompute = false;
	};

	/**
	 * @struct NkVkRenderPass
	 * @brief Ancienne copie de NkVkRenderPass (voir NkVulkanDevice.h).
	 */
	struct NkVkRenderPass {
			VkRenderPass renderPass = VK_NULL_HANDLE;
			NkRenderPassDesc desc;
	};

	/**
	 * @struct NkVkFramebuffer
	 * @brief Ancienne copie de NkVkFramebuffer, sans le suivi des cibles (voir NkVulkanDevice.h).
	 */
	struct NkVkFramebuffer {
			VkFramebuffer framebuffer = VK_NULL_HANDLE;
			uint32 w = 0, h = 0;
	};

	/**
	 * @struct NkVkDescSetLayout
	 * @brief Ancienne copie de NkVkDescSetLayout (voir NkVulkanDevice.h).
	 */
	struct NkVkDescSetLayout {
			VkDescriptorSetLayout layout = VK_NULL_HANDLE;
			NkDescriptorSetLayoutDesc desc;
	};

	/**
	 * @struct NkVkDescSet
	 * @brief Ancienne copie de NkVkDescSet, sans le suivi des liaisons (voir NkVulkanDevice.h).
	 */
	struct NkVkDescSet {
			VkDescriptorSet set = VK_NULL_HANDLE;
			uint64 layoutId = 0;
	};

	/**
	 * @struct NkVkFenceObj
	 * @brief Ancienne copie de NkVkFenceObj (voir NkVulkanDevice.h).
	 */
	struct NkVkFenceObj {
			VkFence fence = VK_NULL_HANDLE;
	};

	// =============================================================================
	// Frame data (triple buffering)
	// =============================================================================
	/**
	 * @struct NkVkFrameData
	 * @brief Ancienne copie de NkVkFrameData (voir NkVulkanDevice.h) : ce qui appartient à une image en vol.
	 */
	struct NkVkFrameData {
			VkCommandPool cmdPool = VK_NULL_HANDLE;
			VkCommandBuffer cmdBuffer = VK_NULL_HANDLE;
			VkFence inFlightFence = VK_NULL_HANDLE;
			VkSemaphore imageAvailable = VK_NULL_HANDLE;
			VkSemaphore renderFinished = VK_NULL_HANDLE;
			bool inUse = false;
	};

	// =============================================================================
	// Données principales du device
	// =============================================================================
	/**
	 * @struct NkVulkanDeviceData
	 * @brief L'ancien regroupement de l'état d'un périphérique Vulkan (instance, files, chaîne, synchronisation).
	 * @note Utilisé par aucun fichier : NkVulkanDevice garde cet état dans ses propres membres.
	 */
	struct NkVulkanDeviceData {
			// --- Instance & surface ---
			VkInstance instance = VK_NULL_HANDLE;
			VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
			VkSurfaceKHR surface = VK_NULL_HANDLE;

			// --- Device ---
			VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
			VkDevice device = VK_NULL_HANDLE;
			VkPhysicalDeviceProperties deviceProps = {};
			uint32 graphicsFamily = UINT32_MAX;
			uint32 presentFamily = UINT32_MAX;
			uint32 computeFamily = UINT32_MAX;
			uint32 transferFamily = UINT32_MAX;
			VkQueue graphicsQueue = VK_NULL_HANDLE;
			VkQueue presentQueue = VK_NULL_HANDLE;
			VkQueue computeQueue = VK_NULL_HANDLE;
			VkQueue transferQueue = VK_NULL_HANDLE;

			// --- Swapchain ---
			VkSwapchainKHR swapchain = VK_NULL_HANDLE;
			VkFormat swapFormat = VK_FORMAT_UNDEFINED;
			VkColorSpaceKHR swapColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
			VkExtent2D swapExtent = {0, 0};
			uint32 swapImageCount = 0;
			NkVector<VkImage> swapImages;
			NkVector<VkImageView> swapViews;

			// --- Depth ---
			VkImage depthImage = VK_NULL_HANDLE;
			VkDeviceMemory depthMemory = VK_NULL_HANDLE;
			VkImageView depthView = VK_NULL_HANDLE;

			// --- Command pools & buffers ---
			VkCommandPool commandPool = VK_NULL_HANDLE;
			VkCommandPool computePool = VK_NULL_HANDLE;
			VkCommandPool oneShotPool = VK_NULL_HANDLE;
			VkCommandBuffer commandBuffers[kNkVkMaxFrames] = {};

			// --- Frame data ---
			NkVkFrameData frames[kNkVkMaxFrames];

			// --- Synchronisation ---
			VkSemaphore imageAvailSem[kNkVkMaxFrames] = {};
			VkSemaphore renderDoneSem[kNkVkMaxFrames] = {};
			VkFence inFlightFences[kNkVkMaxFrames] = {};
			VkFence imageInFlight[kNkVkMaxImages] = {};

			// --- Descriptor pool ---
			VkDescriptorPool descPool = VK_NULL_HANDLE;

			// --- État courant ---
			uint32 currentFrame = 0;
			uint32 currentImageIndex = 0;
			bool minimized = false;
			bool isPresent = true;
			bool isAcquire = false;

			// --- Infos ---
			const char *rendererName = "";
			uint32 vramMB = 0;
	};

#else

	// Stubs quand Vulkan n'est pas disponible
	static constexpr uint32 kNkVkMaxFrames = 3;
	static constexpr uint32 kNkVkMaxImages = 8;

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkAllocation {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkBuffer {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkTexture {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkSampler {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkShader {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkPipeline {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkRenderPass {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkFramebuffer {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkDescSetLayout {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkDescSet {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkFenceObj {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVkFrameData {};

	/** @brief Remplaçant vide, sans en-têtes Vulkan. */
	struct NkVulkanDeviceData {};

#endif // NKENTSEU_HAS_VULKAN_HEADERS

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKVULKANDEVICEDATA_H__
