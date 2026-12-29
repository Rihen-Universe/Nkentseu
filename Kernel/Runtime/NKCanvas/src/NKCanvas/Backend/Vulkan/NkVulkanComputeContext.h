// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKVULKANCOMPUTECONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKVULKANCOMPUTECONTEXT_H__
/**
 * @file NkVulkanComputeContext.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le calcul (compute shaders) sur Vulkan.
 * @ingroup CanvasModule
 */
// =============================================================================
// NkVulkanComputeContext.h - Vulkan compute queue wrapper
// =============================================================================
#include "NKCanvas/Compute/NkIComputeContext.h"
#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NkVulkanContextData.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && defined(MemoryBarrier)
#undef MemoryBarrier
#endif

namespace nkentseu {

#if NKENTSEU_HAS_VULKAN_HEADERS
	/**
	 * @struct NkVulkanComputeData
	 * @brief Les objets Vulkan d'un contexte de calcul : appareil (emprunté au contexte graphique), file, pool et
	 *        tampon de commandes, fence. ownsDevice est faux : l'appareil n'est jamais détruit ici.
	 * @ingroup CanvasModule
	 */
	struct NkVulkanComputeData {
			VkDevice device = VK_NULL_HANDLE;
			VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
			VkQueue computeQueue = VK_NULL_HANDLE;
			VkCommandPool commandPool = VK_NULL_HANDLE;
			VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
			VkFence fence = VK_NULL_HANDLE;
			uint32 computeFamily = UINT32_MAX;
			bool ownsDevice = false; // true for standalone context
	};
#endif

	/**
	 * @class NkVulkanComputeContext
	 * @brief Le calcul (compute shaders) sur Vulkan, branché sur l'appareil d'un contexte graphique Vulkan.
	 * @ingroup CanvasModule
	 */
	class NkVulkanComputeContext final : public NkIComputeContext {
		public:
			NkVulkanComputeContext() = default;
			~NkVulkanComputeContext() override;

			/**
			 * @fn Init
			 * @brief Le contexte autonome, NON écrit : rend toujours faux (journal « Standalone Vulkan compute not yet
			 *        implemented »).
			 * @param desc Ignoré.
			 * @return Toujours faux ; passer par InitFromGraphicsContext.
			 */
			bool Init(const NkContextDesc &desc);
			/**
			 * @fn InitFromGraphicsContext
			 * @brief Emprunte l'appareil du contexte graphique, sa file de calcul (ou, à défaut, sa file graphique), et
			 *        crée un pool de commandes dédié. Ne fait rien si gfx est nul ou invalide.
			 * @param gfx Un contexte graphique Vulkan valide.
			 */
			void InitFromGraphicsContext(NkIGraphicsContext *gfx);

			bool IsValid() const override;
			void Shutdown() override;

			NkComputeBuffer CreateBuffer(const NkComputeBufferDesc &d) override;
			void DestroyBuffer(NkComputeBuffer &buf) override;
			bool WriteBuffer(NkComputeBuffer &buf, const void *data, uint64 bytes, uint64 offset = 0) override;
			bool ReadBuffer(const NkComputeBuffer &buf, void *out, uint64 bytes, uint64 offset = 0) override;

			NkComputeShader CreateShaderFromSource(const char *src, const char *entry = "main") override;
			NkComputeShader CreateShaderFromFile(const char *path, const char *entry = "main") override;
			void DestroyShader(NkComputeShader &s) override;

			NkComputePipeline CreatePipeline(const NkComputeShader &s) override;
			void DestroyPipeline(NkComputePipeline &p) override;

			void BindBuffer(uint32 slot, NkComputeBuffer &buf) override;
			void BindPipeline(const NkComputePipeline &p) override;
			void Dispatch(uint32 gx, uint32 gy = 1, uint32 gz = 1) override;

			void WaitIdle() override;
			void MemoryBarrier() override;

			NkGraphicsApi GetApi() const override;
			uint32 GetMaxGroupSizeX() const override;
			uint32 GetMaxGroupSizeY() const override;
			uint32 GetMaxGroupSizeZ() const override;
			uint64 GetSharedMemoryBytes() const override;
			bool SupportsAtomics() const override;
			bool SupportsFloat64() const override;

		private:
#if NKENTSEU_HAS_VULKAN_HEADERS
			bool FindMemoryType(uint32 filter, VkMemoryPropertyFlags props, uint32 &out);
			bool CreateBuffer_Internal(uint64 size, VkBufferUsageFlags usage, VkMemoryPropertyFlags memProps,
									   VkBuffer &buf, VkDeviceMemory &mem);

			NkVulkanComputeData mData;
			VkPipeline mCurrentPipeline = VK_NULL_HANDLE;

			// Simplified descriptor resources (single set, storage buffer bindings).
			VkDescriptorPool mDescPool = VK_NULL_HANDLE;
			VkDescriptorSetLayout mSetLayout = VK_NULL_HANDLE;
			VkDescriptorSet mDescSet = VK_NULL_HANDLE;
			VkPipelineLayout mPipeLayout = VK_NULL_HANDLE;
#endif

			bool mIsValid = false;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKVULKANCOMPUTECONTEXT_H__
