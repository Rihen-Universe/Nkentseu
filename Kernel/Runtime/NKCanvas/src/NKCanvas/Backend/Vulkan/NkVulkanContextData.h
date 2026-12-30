/**
 * @file NkVulkanContextData.h
 * @brief Les objets natifs d'un contexte Vulkan.
 * @details Données internes contexte Vulkan
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKVULKANCONTEXTDATA_H__
#define __NKENTSEU_NKCANVAS_NKVULKANCONTEXTDATA_H__
#include "NKCore/NkTypes.h"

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

namespace nkentseu {

#if NKENTSEU_HAS_VULKAN_HEADERS

	/// @brief Nombre d'images en vol en Vulkan.
	static constexpr uint32 kNkVkMaxFrames = 3;
	/// @brief Nombre maximal d'images de la chaîne d'échange.
	static constexpr uint32 kNkVkMaxImages = 8;

	/**
	 * @struct NkVulkanContextData
	 * @brief Les objets Vulkan d'un contexte NkVulkanContext : instance, surface, appareil et files, chaîne d'échange,
	 *        profondeur, passe de rendu, tampons de commandes, synchronisation des images en vol, état de la fenêtre.
	 *        Sans les en-têtes Vulkan (NKENTSEU_HAS_VULKAN_HEADERS absent), la structure est vide.
	 * @ingroup CanvasModule
	 */
	struct NkVulkanContextData {
			/// @brief --- Instance & surface ---
			VkInstance instance = VK_NULL_HANDLE;
			VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE; ///< Messager de débogage.
			VkSurfaceKHR surface = VK_NULL_HANDLE; ///< Surface de la fenêtre.

			/// @brief --- Device ---
			VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
			VkDevice device = VK_NULL_HANDLE; ///< Appareil logique.
			VkPhysicalDeviceProperties deviceProps = {}; ///< Propriétés de l'appareil physique.
			uint32 graphicsFamily = UINT32_MAX; ///< Famille de files graphiques.
			uint32 presentFamily = UINT32_MAX; ///< Famille de files de présentation.
			uint32 computeFamily = UINT32_MAX; ///< Famille de files de calcul.
			VkQueue graphicsQueue = VK_NULL_HANDLE; ///< File graphique.
			VkQueue presentQueue = VK_NULL_HANDLE; ///< File de présentation.
			VkQueue computeQueue = VK_NULL_HANDLE; ///< File de calcul.

			/// @brief --- Swapchain ---
			VkSwapchainKHR swapchain = VK_NULL_HANDLE;
			VkFormat swapFormat = VK_FORMAT_UNDEFINED; ///< Format des images de la chaîne d'échange.
			VkExtent2D swapExtent = {0, 0}; ///< Taille des images de la chaîne d'échange.
			uint32 swapImageCount = 0; ///< Nombre d'images de la chaîne d'échange.
			VkImage swapImages[kNkVkMaxImages] = {}; ///< Images de la chaîne d'échange.
			VkImageView swapViews[kNkVkMaxImages] = {}; ///< Vues des images.

			/// @brief --- Depth ---
			VkImage depthImage = VK_NULL_HANDLE;
			VkDeviceMemory depthMemory = VK_NULL_HANDLE; ///< Mémoire du tampon de profondeur.
			VkImageView depthView = VK_NULL_HANDLE; ///< Vue du tampon de profondeur.

			/// @brief --- RenderPass & framebuffers ---
			VkRenderPass renderPass = VK_NULL_HANDLE;
			VkFramebuffer framebuffers[kNkVkMaxImages] = {}; ///< Tampons d'image.

			/// @brief --- Command pools & buffers ---
			VkCommandPool commandPool = VK_NULL_HANDLE;
			VkCommandBuffer commandBuffers[kNkVkMaxFrames] = {}; ///< Tampons de commandes, un par image en vol.

			/// @brief --- Synchronisation ---
			VkSemaphore imageAvailSem[kNkVkMaxFrames] = {};
			VkSemaphore renderDoneSem[kNkVkMaxFrames] = {}; ///< Sémaphores de fin de rendu.
			VkFence inFlightFences[kNkVkMaxFrames] = {}; ///< Barrières des images en vol.
			VkFence imageInFlight[kNkVkMaxImages] = {}; ///< Barrière de l'image de la chaîne en cours d'usage.

			/// @brief --- Compute ---
			VkCommandPool computePool = VK_NULL_HANDLE;

			/// @brief --- État courant ---
			uint32 currentFrame = 0;
			uint32 currentImageIndex = 0; ///< Indice de l'image acquise.

			/// @brief --- NOUVEAU : État de la fenêtre ---
			bool minimized = false;
			bool isPresent = true; ///< Vrai quand l'image peut être présentée.
			bool isAcquire = false; ///< Vrai quand une image est acquise.

			/// @brief --- Infos ---
			const char *rendererName = "";
			uint32 vramMB = 0; ///< Mémoire vidéo, en mégaoctets.
	};

#else

	/// @brief Structure vide quand les en-têtes Vulkan sont absents.
	struct NkVulkanContextData {};

#endif // NKENTSEU_HAS_VULKAN_HEADERS

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKVULKANCONTEXTDATA_H__
