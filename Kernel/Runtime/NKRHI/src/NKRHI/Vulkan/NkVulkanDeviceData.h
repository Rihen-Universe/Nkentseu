/**
 * @file NkVulkanDeviceData.h
 * @brief Une ANCIENNE copie des données internes du dorsal Vulkan, incluse par aucun fichier du dépôt.
 * @note Défaut connu : elle redéfinit NkVkAllocation, NkVkBuffer... déjà définis (plus complets) dans
 *       NkVulkanDevice.h ; inclure les deux en-têtes ne compile pas. La référence est NkVulkanDevice.h ; ce fichier
 *       est gardé, pas supprimé, en attendant la décision de le retirer.
 * @ingroup RHIModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKVULKANDEVICEDATA_H__
#define __NKENTSEU_NKRHI_NKVULKANDEVICEDATA_H__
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

	/// @brief Nombre d'images préparées en parallèle.
	static constexpr uint32 kNkVkMaxFrames = 3;
	/// @brief Nombre maximal d'images de la chaîne de présentation.
	static constexpr uint32 kNkVkMaxImages = 8;

	// =============================================================================
	// Allocateur mémoire Vulkan simplifié (sans VMA)
	// =============================================================================
	/**
	 * @struct NkVkAllocation
	 * @brief Ancienne copie de NkVkAllocation (voir NkVulkanDevice.h) : un bloc de mémoire Vulkan et sa projection.
	 */
	struct NkVkAllocation {
			VkDeviceMemory memory = VK_NULL_HANDLE; ///< bloc de mémoire de la carte
			VkDeviceSize offset = 0; ///< décalage dans le bloc, en octets
			VkDeviceSize size = 0; ///< taille allouée, en octets
			/// @brief adresse si la mémoire reste projetée ; nullptr sinon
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
			VkBuffer buffer = VK_NULL_HANDLE; ///< tampon natif
			NkVkAllocation alloc; ///< mémoire de l'objet
			NkBufferDesc desc; ///< description donnée à la création
			NkResourceState state = NkResourceState::NK_ResourceState_Common; ///< état courant de la ressource
	};

	/**
	 * @struct NkVkTexture
	 * @brief Ancienne copie de NkVkTexture (voir NkVulkanDevice.h).
	 */
	struct NkVkTexture {
			VkImage image = VK_NULL_HANDLE; ///< image native
			VkImageView view = VK_NULL_HANDLE; ///< vue de l'image
			NkVkAllocation alloc; ///< mémoire de l'objet
			NkTextureDesc desc; ///< description donnée à la création
			VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED; ///< disposition courante de l'image
			bool isSwapchain = false; ///< vrai : image de la chaîne de présentation, que le device ne détruit pas
	};

	/**
	 * @struct NkVkSampler
	 * @brief Ancienne copie de NkVkSampler (voir NkVulkanDevice.h).
	 */
	struct NkVkSampler {
			VkSampler sampler = VK_NULL_HANDLE; ///< échantillonneur natif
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
					VkShaderModule module = VK_NULL_HANDLE; ///< module du nuanceur
					VkShaderStageFlagBits stage{}; ///< étage du module
					NkString entryPoint = "main"; ///< nom du point d'entrée
			};

			NkVector<Stage> stages; ///< les étages du nuanceur
	};

	/**
	 * @struct NkVkPipeline
	 * @brief Ancienne copie de NkVkPipeline, sans les variantes MSAA (voir NkVulkanDevice.h).
	 */
	struct NkVkPipeline {
			VkPipeline pipeline = VK_NULL_HANDLE; ///< pipeline natif
			VkPipelineLayout layout = VK_NULL_HANDLE; ///< disposition du pipeline
			VkDescriptorSetLayout descLayout = VK_NULL_HANDLE; ///< disposition des descripteurs du pipeline
			bool isCompute = false; ///< vrai : pipeline (ou nuanceur) de calcul
	};

	/**
	 * @struct NkVkRenderPass
	 * @brief Ancienne copie de NkVkRenderPass (voir NkVulkanDevice.h).
	 */
	struct NkVkRenderPass {
			VkRenderPass renderPass = VK_NULL_HANDLE; ///< passe de rendu native
			NkRenderPassDesc desc; ///< description donnée à la création
	};

	/**
	 * @struct NkVkFramebuffer
	 * @brief Ancienne copie de NkVkFramebuffer, sans le suivi des cibles (voir NkVulkanDevice.h).
	 */
	struct NkVkFramebuffer {
			VkFramebuffer framebuffer = VK_NULL_HANDLE; ///< cible de rendu native
			uint32 w = 0, h = 0; ///< taille, en pixels
	};

	/**
	 * @struct NkVkDescSetLayout
	 * @brief Ancienne copie de NkVkDescSetLayout (voir NkVulkanDevice.h).
	 */
	struct NkVkDescSetLayout {
			VkDescriptorSetLayout layout = VK_NULL_HANDLE; ///< disposition native
			NkDescriptorSetLayoutDesc desc; ///< description donnée à la création
	};

	/**
	 * @struct NkVkDescSet
	 * @brief Ancienne copie de NkVkDescSet, sans le suivi des liaisons (voir NkVulkanDevice.h).
	 */
	struct NkVkDescSet {
			VkDescriptorSet set = VK_NULL_HANDLE; ///< jeu de descripteurs natif
			uint64 layoutId = 0; ///< identifiant de la disposition du jeu
	};

	/**
	 * @struct NkVkFenceObj
	 * @brief Ancienne copie de NkVkFenceObj (voir NkVulkanDevice.h).
	 */
	struct NkVkFenceObj {
			VkFence fence = VK_NULL_HANDLE; ///< barrière native
	};

	// =============================================================================
	// Frame data (triple buffering)
	// =============================================================================
	/**
	 * @struct NkVkFrameData
	 * @brief Ancienne copie de NkVkFrameData (voir NkVulkanDevice.h) : ce qui appartient à une image en vol.
	 */
	struct NkVkFrameData {
			VkCommandPool cmdPool = VK_NULL_HANDLE; ///< réserve de commandes de l'image
			VkCommandBuffer cmdBuffer = VK_NULL_HANDLE; ///< tampon de commandes de l'image
			VkFence inFlightFence = VK_NULL_HANDLE; ///< barrière signalée quand la carte a fini l'image
			/// @brief sémaphore signalé quand l'image de présentation est acquise
			VkSemaphore imageAvailable = VK_NULL_HANDLE;
			VkSemaphore renderFinished = VK_NULL_HANDLE; ///< sémaphore signalé quand le rendu est fini
			bool inUse = false; ///< vrai pendant que l'image est en cours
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
			/// @brief --- Instance & surface ---
			VkInstance instance = VK_NULL_HANDLE;
			/// @brief messager de débogage ; nul si la validation est éteinte
			VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
			VkSurfaceKHR surface = VK_NULL_HANDLE; ///< surface de la fenêtre

			/// @brief --- Device ---
			VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
			VkDevice device = VK_NULL_HANDLE; ///< device logique
			VkPhysicalDeviceProperties deviceProps = {}; ///< propriétés de la carte choisie
			uint32 graphicsFamily = UINT32_MAX; ///< indice de la famille de files ; UINT32_MAX : absente
			uint32 presentFamily = UINT32_MAX; ///< indice de la famille de files ; UINT32_MAX : absente
			uint32 computeFamily = UINT32_MAX; ///< indice de la famille de files ; UINT32_MAX : absente
			uint32 transferFamily = UINT32_MAX; ///< indice de la famille de files ; UINT32_MAX : absente
			VkQueue graphicsQueue = VK_NULL_HANDLE; ///< file graphique
			VkQueue presentQueue = VK_NULL_HANDLE; ///< file de présentation
			VkQueue computeQueue = VK_NULL_HANDLE; ///< file de calcul
			VkQueue transferQueue = VK_NULL_HANDLE; ///< file de copie

			/// @brief --- Swapchain ---
			VkSwapchainKHR swapchain = VK_NULL_HANDLE;
			VkFormat swapFormat = VK_FORMAT_UNDEFINED; ///< format des images de présentation
			/// @brief espace de couleur de la présentation
			VkColorSpaceKHR swapColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
			VkExtent2D swapExtent = {0, 0}; ///< taille des images de présentation
			uint32 swapImageCount = 0; ///< nombre d'images de présentation
			NkVector<VkImage> swapImages; ///< images de présentation
			NkVector<VkImageView> swapViews; ///< vues des images de présentation

			/// @brief --- Depth ---
			VkImage depthImage = VK_NULL_HANDLE;
			VkDeviceMemory depthMemory = VK_NULL_HANDLE; ///< mémoire de l'image de profondeur
			VkImageView depthView = VK_NULL_HANDLE; ///< vue de l'image de profondeur

			/// @brief --- Command pools & buffers ---
			VkCommandPool commandPool = VK_NULL_HANDLE;
			VkCommandPool computePool = VK_NULL_HANDLE; ///< réserve de commandes de calcul
			VkCommandPool oneShotPool = VK_NULL_HANDLE; ///< réserve des commandes à usage unique
			/// @brief Nombre d'images préparées en parallèle.
			VkCommandBuffer commandBuffers[kNkVkMaxFrames] = {};

			/// @brief --- Frame data ---
			NkVkFrameData frames[kNkVkMaxFrames];

			/// @brief --- Synchronisation ---
			VkSemaphore imageAvailSem[kNkVkMaxFrames] = {};
			/// @brief Nombre d'images préparées en parallèle.
			VkSemaphore renderDoneSem[kNkVkMaxFrames] = {};
			/// @brief Nombre d'images préparées en parallèle.
			VkFence inFlightFences[kNkVkMaxFrames] = {};
			/// @brief Nombre maximal d'images de la chaîne de présentation.
			VkFence imageInFlight[kNkVkMaxImages] = {};

			/// @brief --- Descriptor pool ---
			VkDescriptorPool descPool = VK_NULL_HANDLE;

			/// @brief --- État courant ---
			uint32 currentFrame = 0;
			uint32 currentImageIndex = 0; ///< indice de l'image de présentation acquise
			bool minimized = false; ///< vrai si la fenêtre est réduite
			bool isPresent = true; ///< état de présentation ; aucun code de NKRHI ne le lit aujourd'hui
			bool isAcquire = false; ///< état d'acquisition ; aucun code de NKRHI ne le lit aujourd'hui

			/// @brief --- Infos ---
			const char *rendererName = "";
			uint32 vramMB = 0; ///< mémoire vidéo, en mégaoctets
	};

#else

	/// @brief Stubs quand Vulkan n'est pas disponible
	static constexpr uint32 kNkVkMaxFrames = 3;
	/// @brief Nombre maximal d'images de la chaîne de présentation.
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
