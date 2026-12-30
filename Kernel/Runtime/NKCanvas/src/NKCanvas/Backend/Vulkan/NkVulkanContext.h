/**
 * @file NkVulkanContext.h
 * @brief Le contexte graphique Vulkan.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKVULKANCONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKVULKANCONTEXT_H__
#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NKCanvas/Core/NkSurfaceDesc.h"
#include "NkVulkanContextData.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	/**
	 * @class NkVulkanContext
	 * @brief Le contexte Vulkan de NKCanvas : instance, surface, périphérique, chaîne d'échange, passe de rendu,
	 *        tampons de commandes par trame, recréation de la chaîne au redimensionnement (avec rappels), et capture de
	 *        la dernière image. Sans les en-têtes Vulkan (NKENTSEU_HAS_VULKAN_HEADERS à 0), les accesseurs Vulkan
	 *        disparaissent et les autres méthodes ne font rien ou échouent.
	 * @ingroup CanvasModule
	 */
	class NkVulkanContext final : public NkIGraphicsContext {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkVulkanContext() = default;
			/// @brief Détruit l'objet et libère ses ressources.
			~NkVulkanContext() override;

			/// @brief Initialise l'objet ; rend vrai en cas de succès.
			bool Initialize(const NkWindow &w, const NkContextDesc &d) override;
			/// @brief Libère les ressources.
			void Shutdown() override;
			/// @brief Dit si l'objet est initialisé et utilisable.
			bool IsValid() const override;
			/// @brief Commence une trame ; rend faux si on ne peut pas dessiner.
			bool BeginFrame() override;
			/// @brief Termine la trame en cours.
			void EndFrame() override;
			/// @brief Présente l'image à l'écran.
			void Present() override;
			/// @brief Choisit la couleur d'effacement (rouge, vert, bleu, alpha).
			void SetClearColor(float r, float g, float b, float a) override;
			/// @brief Redimensionne les tampons de rendu ; rend vrai en cas de succès.
			bool OnResize(uint32 w, uint32 h) override;
			/// @brief Active ou coupe la synchronisation verticale.
			void SetVSync(bool enabled) override;
			/// @brief Dit si la synchronisation verticale est active.
			bool GetVSync() const override;
			/// @brief Rend l'interface graphique de ce contexte.
			NkGraphicsApi GetApi() const override;
			/// @brief Rend les informations sur le contexte.
			NkContextInfo GetInfo() const override;
			/// @brief Rend la description utilisée à l'initialisation.
			NkContextDesc GetDesc() const override;
			/// @brief Rend les données natives du contexte.
			void *GetNativeContextData() override;
			/// @brief Dit si le calcul est pris en charge.
			bool SupportsCompute() const override;

			/// @brief Callbacks de recréation de swapchain
			NkSwapchainCallbackHandle AddCleanUpCallback(NkSwapchainCleanFn fn) override;
			/// @brief Ajoute un rappel de recréation de la chaîne d'affichage et rend sa poignée.
			NkSwapchainCallbackHandle AddRecreateCallback(NkSwapchainRecreateFn fn) override;
			/// @brief Retire le rappel de nettoyage désigné par sa poignée.
			void RemoveCleanUpCallback(NkSwapchainCallbackHandle h) override;
			/// @brief Retire le rappel de recréation désigné par sa poignée.
			void RemoveRecreateCallback(NkSwapchainCallbackHandle h) override;

			/**
			 * @fn KeepLastFrame
			 * @brief (21/12/2026) LA CAPTURE EN VULKAN, comme en DirectX 12 (NkDX12Context) : l'image
			 * d'une chaine n'appartient plus a l'application une fois presentee. `KeepLastFrame(true)` : EndFrame copie
			 * l'image AVANT sa presentation ; `ReadLastImage` la rend en RGBA (w x h x 4, rangee du haut d'abord).
			 * @param keep Vrai pour copier chaque image avant sa présentation ; faux pour arrêter, ce qui oublie
			 *               aussi l'image déjà gardée.
			 */
			void KeepLastFrame(bool keep);
			/**
			 * @fn ReadLastImage
			 * @brief Rend la dernière image gardée, convertie en RGBA (rangée du haut d'abord). Attend la fin du
			 *        travail du GPU (vkDeviceWaitIdle) avant de lire.
			 * @param rgba Reçoit les pixels, 4 octets par pixel.
			 * @param w Reçoit la largeur de l'image, en pixels.
			 * @param h Reçoit la hauteur de l'image, en pixels.
			 * @return Vrai si une image a été lue ; faux si le contexte n'est pas valide, si aucune image n'est gardée,
			 *         si la chaîne n'est pas en 8 bits RGBA ou BGRA (10 bits et flottants : pas encore), ou si la
			 *         mémoire ne se projette pas. Toujours faux sans les en-têtes Vulkan.
			 */
			bool ReadLastImage(NkVector<uint8> &rgba, uint32 &w, uint32 &h);

#if NKENTSEU_HAS_VULKAN_HEADERS
			// Direct typed access to avoid void* casts.
			/**
			 * @fn GetDevice
			 * @brief Le périphérique logique Vulkan.
			 * @return Le VkDevice ; VK_NULL_HANDLE avant l'initialisation.
			 */
			VkDevice GetDevice() const {
				return mData.device;
			}

			/**
			 * @fn GetRenderPass
			 * @brief La passe de rendu de la chaîne d'échange.
			 * @return Le VkRenderPass.
			 */
			VkRenderPass GetRenderPass() const {
				return mData.renderPass;
			}

			/**
			 * @fn GetCurrentCommandBuffer
			 * @brief Le tampon de commandes de la trame en cours.
			 * @return Le VkCommandBuffer de la trame courante (indice currentFrame).
			 */
			VkCommandBuffer GetCurrentCommandBuffer() const {
				return mData.commandBuffers[mData.currentFrame];
			}

			/**
			 * @fn GetCurrentFramebuffer
			 * @brief Le tampon d'image de l'image de la chaîne acquise pour cette trame.
			 * @return Le VkFramebuffer de l'image courante (indice currentImageIndex).
			 */
			VkFramebuffer GetCurrentFramebuffer() const {
				return mData.framebuffers[mData.currentImageIndex];
			}

			/**
			 * @fn WaitIdle
			 * @brief Attend que le périphérique ait fini tout son travail (vkDeviceWaitIdle) ; ne fait rien sans
			 *        périphérique.
			 */
			void WaitIdle() const {
				if (mData.device)
					vkDeviceWaitIdle(mData.device);
			}
#endif

		private:
			// Stockage des callbacks clean/recreate (NkVector, sans STL)
			struct NkCbEntry {
					NkSwapchainCallbackHandle handle;
					NkSwapchainCleanFn fn;
			};

			NkVector<NkCbEntry> mCleanCallbacks;
			NkVector<NkCbEntry> mRecreateCallbacks;
			uint32 mNextCbHandle = 1;

			bool CanAquire();

#if NKENTSEU_HAS_VULKAN_HEADERS
			bool CreateInstance(const NkVulkanDesc &d);
			bool CreateDebugMessenger(const NkVulkanDesc &d);
			bool CreateSurface(const NkSurfaceDesc &surf);
			bool SelectPhysicalDevice(const NkVulkanDesc &d);
			bool CreateLogicalDevice(const NkVulkanDesc &d);
			bool CreateSwapchain(uint32 w, uint32 h, const NkVulkanDesc &d);
			bool CreateRenderPass();
			bool CreateDepthResources(uint32 w, uint32 h);
			bool CreateFramebuffers();
			bool CreateCommandPool();
			bool CreateCommandBuffers();
			bool CreateSyncObjects();

			void DestroySwapchainDependents();
			bool RecreateSwapchain(uint32 w, uint32 h);

			VkFormat FindDepthFormat();
			bool FindMemoryType(uint32 filter, VkMemoryPropertyFlags props, uint32 &out);
			bool IsDeviceSuitable(VkPhysicalDevice dev, const NkVulkanDesc &d);
			void FindQueueFamilies(VkPhysicalDevice dev);
			bool CheckDeviceExtensions(VkPhysicalDevice dev);

			static VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
																VkDebugUtilsMessageTypeFlagsEXT type,
																const VkDebugUtilsMessengerCallbackDataEXT *data,
																void *user);

			NkVulkanContextData mData;

			void CopyForCapture(VkCommandBuffer cmd);
			void ReleaseReadback();
			VkBuffer mReadback = VK_NULL_HANDLE; ///< le tampon lisible ou EndFrame copie l'image
			VkDeviceMemory mReadbackMemory = VK_NULL_HANDLE;
			VkDeviceSize mReadbackSize = 0;
			VkExtent2D mReadbackExtent = {0, 0};
			VkExtent2D mChainExtent = {0, 0}; ///< la taille REELLE des images (swapExtent suit la fenetre avant elles)
			bool mReadableChain = false;	  ///< la surface permet de lire ses images (TRANSFER_SRC)
#endif
			bool mKeepImage = false;
			bool mKeptImage = false;
			NkContextDesc mDesc;
			float mClearColor[4] = {0.1f, 0.1f, 0.1f, 1.0f}; // utilise par BeginFrame (render pass)
			bool mIsValid = false;
			bool mVSync = true;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKVULKANCONTEXT_H__
