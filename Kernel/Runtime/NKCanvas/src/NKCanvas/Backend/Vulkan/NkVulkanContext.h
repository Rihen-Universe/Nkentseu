#pragma once
// =============================================================================
// NkVulkanContext.h
// =============================================================================
#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NKCanvas/Core/NkSurfaceDesc.h"
#include "NkVulkanContextData.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	/**
	 * @brief À ÉCRIRE
	 */
	class NkVulkanContext final : public NkIGraphicsContext {
		public:
			NkVulkanContext() = default;
			~NkVulkanContext() override;

			bool Initialize(const NkWindow &w, const NkContextDesc &d) override;
			void Shutdown() override;
			bool IsValid() const override;
			bool BeginFrame() override;
			void EndFrame() override;
			void Present() override;
			void SetClearColor(float r, float g, float b, float a) override;
			bool OnResize(uint32 w, uint32 h) override;
			void SetVSync(bool enabled) override;
			bool GetVSync() const override;
			NkGraphicsApi GetApi() const override;
			NkContextInfo GetInfo() const override;
			NkContextDesc GetDesc() const override;
			void *GetNativeContextData() override;
			bool SupportsCompute() const override;

			// Callbacks de recréation de swapchain
			NkSwapchainCallbackHandle AddCleanUpCallback(NkSwapchainCleanFn fn) override;
			NkSwapchainCallbackHandle AddRecreateCallback(NkSwapchainRecreateFn fn) override;
			void RemoveCleanUpCallback(NkSwapchainCallbackHandle h) override;
			void RemoveRecreateCallback(NkSwapchainCallbackHandle h) override;

			/**
			 * @brief (21/12/2026, nkagency-22) LA CAPTURE EN VULKAN, comme en DirectX 12 (NkDX12Context) : l'image d'une chaine
			 * n'appartient plus a l'application une fois presentee. `KeepLastFrame(true)` : EndFrame copie l'image
			 * AVANT sa presentation ; `LireDerniereImage` la rend en RGBA (w x h x 4, rangee du haut d'abord).
			 * @param garder À ÉCRIRE
			 */
			void KeepLastFrame(bool garder);
			/**
			 * @brief À ÉCRIRE
			 * @param rgba À ÉCRIRE
			 * @param w À ÉCRIRE
			 * @param h À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			bool LireDerniereImage(NkVector<uint8> &rgba, uint32 &w, uint32 &h);

#if NKENTSEU_HAS_VULKAN_HEADERS
			// Direct typed access to avoid void* casts.
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			VkDevice GetDevice() const {
				return mData.device;
			}

			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			VkRenderPass GetRenderPass() const {
				return mData.renderPass;
			}

			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			VkCommandBuffer GetCurrentCommandBuffer() const {
				return mData.commandBuffers[mData.currentFrame];
			}

			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			VkFramebuffer GetCurrentFramebuffer() const {
				return mData.framebuffers[mData.currentImageIndex];
			}

			/**
			 * @brief À ÉCRIRE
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

			void CopierPourCapture(VkCommandBuffer cmd);
			void LibererRelecture();
			VkBuffer mRelecture = VK_NULL_HANDLE; ///< le tampon lisible ou EndFrame copie l'image
			VkDeviceMemory mRelectureMemoire = VK_NULL_HANDLE;
			VkDeviceSize mRelectureTaille = 0;
			VkExtent2D mRelectureEtendue = {0, 0};
			VkExtent2D mChaineEtendue = {0, 0}; ///< la taille REELLE des images (swapExtent suit la fenetre avant elles)
			bool mChaineLisible = false; ///< la surface permet de lire ses images (TRANSFER_SRC)
#endif
			bool mGarderImage = false;
			bool mImageGardee = false;
			NkContextDesc mDesc;
			float mClearColor[4] = {0.1f, 0.1f, 0.1f, 1.0f}; // utilise par BeginFrame (render pass)
			bool mIsValid = false;
			bool mVSync = true;
	};

} // namespace nkentseu