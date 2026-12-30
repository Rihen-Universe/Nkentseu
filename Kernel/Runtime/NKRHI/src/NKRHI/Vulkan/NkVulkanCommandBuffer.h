// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKVULKANCOMMANDBUFFER_H__
#define __NKENTSEU_NKRHI_NKVULKANCOMMANDBUFFER_H__
// =============================================================================
// NkVulkanCommandBuffer.h — Command Buffer Vulkan
// Enregistre directement dans un VkCommandBuffer natif.
// =============================================================================
/**
 * @file NkVulkanCommandBuffer.h
 * @brief Le tampon de commandes Vulkan : enregistre directement dans un VkCommandBuffer.
 * @note Créé par NkVulkanDevice::CreateCommandBuffer.
 * @ingroup RHIModule
 */
#include "NKRHI/Commands/NkICommandBuffer.h"

#include "NKPlatform/NkPlatformDetect.h"

#ifdef NK_RHI_VK_ENABLED
#include <vulkan/vulkan.h>

#ifdef VK_USE_PLATFORM_ANDROID_KHR
#ifdef NKENTSEU_PLATFORM_ANDROID
#include <vulkan/vulkan_android.h>
#include <android/native_window.h>
#endif
#endif

namespace nkentseu {

	class NkVulkanDevice;

	/**
	 * @class NkVulkanCommandBuffer
	 * @brief Un NkICommandBuffer sur un VkCommandBuffer : variantes MSAA et liaisons orphelines vérifiées à la
	 *        liaison (NkVulkanDevice).
	 * @note Un fil par tampon pendant l'enregistrement.
	 */
	class NkVulkanCommandBuffer final : public NkICommandBuffer {
		public:
			NkVulkanCommandBuffer(NkVulkanDevice *dev, NkCommandBufferType type);
			~NkVulkanCommandBuffer() override;

			bool Begin() override;
			void End() override;
			void Reset() override;

			bool IsValid() const override {
				return mCmdBuf != VK_NULL_HANDLE;
			}

			NkCommandBufferType GetType() const override {
				return mType;
			}

			/**
			 * @fn GetVkCommandBuffer
			 * @brief Le VkCommandBuffer natif (non possédé).
			 * @return VK_NULL_HANDLE si l'allocation a échoué.
			 */
			VkCommandBuffer GetVkCommandBuffer() const {
				return mCmdBuf;
			}

			bool BeginRenderPass(NkRenderPassHandle rp, NkFramebufferHandle fb, const NkRect2D &area) override;
			void EndRenderPass() override;

			void SetViewport(const NkViewport &vp) override;
			void SetViewports(const NkViewport *vps, uint32 n) override;
			void SetScissor(const NkRect2D &r) override;
			void SetScissors(const NkRect2D *rects, uint32 n) override;

			void SetClearColor(float r, float g, float b, float a = 1.f) override {
				mClearColor[0] = r;
				mClearColor[1] = g;
				mClearColor[2] = b;
				mClearColor[3] = a;
			}

			void SetClearDepth(float depth = 1.f, uint32 stencil = 0) override {
				mClearDepth = depth;
				mClearStencil = stencil;
			}

			void BindGraphicsPipeline(NkPipelineHandle p) override;
			void BindComputePipeline(NkPipelineHandle p) override;
			void BindDescriptorSet(NkDescSetHandle set, uint32 idx, uint32 *off, uint32 cnt) override;
			void PushConstants(NkShaderStage stages, uint32 offset, uint32 size, const void *data) override;
			void UpdateBuffer(NkBufferHandle buf, uint64 dstOffset, uint64 size, const void *data) override;

			void BindVertexBuffer(uint32 binding, NkBufferHandle buf, uint64 offset) override;
			void BindVertexBuffers(uint32 first, const NkBufferHandle *bufs, const uint64 *offs, uint32 n) override;
			void BindIndexBuffer(NkBufferHandle buf, NkIndexFormat fmt, uint64 offset) override;

			// *Impl : les publiques comptent dans NkICommandBuffer (patron NVI).
			void DrawImpl(uint32 vtx, uint32 inst, uint32 fv, uint32 fi) override;
			void DrawIndexedImpl(uint32 idx, uint32 inst, uint32 fi, int32 vo, uint32 fInst) override;
			void DrawIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;
			void DrawIndexedIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;

			void Dispatch(uint32 gx, uint32 gy, uint32 gz) override;
			void DispatchIndirect(NkBufferHandle buf, uint64 off) override;

			void CopyBuffer(NkBufferHandle s, NkBufferHandle d, const NkBufferCopyRegion &r) override;
			void CopyBufferToTexture(NkBufferHandle s, NkTextureHandle d, const NkBufferTextureCopyRegion &r) override;
			void CopyTextureToBuffer(NkTextureHandle s, NkBufferHandle d, const NkBufferTextureCopyRegion &r) override;
			void CopyTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r) override;
			void BlitTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r, NkFilter f) override;

			// Remplissage d'un tampon par une valeur 32 bits (vkCmdFillBuffer).
			// SEULE surcharge de `ClearBuffer` a ce jour : le corps de base de
			// NkICommandBuffer journalise « non implemente » pour les cinq autres.
			void ClearBuffer(NkBufferHandle buffer, uint32 value, uint64 offset, uint64 size) override;

			void Barrier(const NkBufferBarrier *bb, uint32 bc, const NkTextureBarrier *tb, uint32 tc) override;
			void GenerateMipmaps(NkTextureHandle tex, NkFilter f) override;

			void BeginDebugGroup(const char *name, float r, float g, float b) override;
			void EndDebugGroup() override;
			void InsertDebugLabel(const char *name) override;
			void WriteTimestamp(uint32 idx) override; ///< (18/11/2026) le chrono GPU (NkVulkanDevice::VkChronoEcrire)

		private:
			static VkImageAspectFlags AspectFor(NkGPUFormat fmt);
			VkImageLayout GetCurrentLayout(NkTextureHandle tex) const;

			NkVulkanDevice *mDev = nullptr;
			NkCommandBufferType mType;
			VkCommandBuffer mCmdBuf = VK_NULL_HANDLE;
			VkCommandPool mPool = VK_NULL_HANDLE;
			bool mRecording = false;
			VkPipelineLayout mBoundLayout = VK_NULL_HANDLE;
			bool mIsCompute = false;
			uint32 mPassSamples = 1; // (12/11) MSAA : les echantillons de la passe courante
			// (02/12/2026) les liaisons orphelines refusees (NkOrphanBindings.h) : un bit par indice de jeu
			// refuse, et la passe refusee ; tant qu'ils tiennent, les traces et les envois de calcul sont sautes.
			uint32 mRejectedSets = 0;
			bool mPassRejected = false;
			NkRenderPassHandle mPasseHandle{}; // et sa passe (pour creer la variante d'un pipeline)
			float mClearColor[4] = {0.f, 0.f, 0.f, 1.f};
			float mClearDepth = 1.f;
			uint32 mClearStencil = 0;
	};

} // namespace nkentseu
#endif // NK_RHI_VK_ENABLED

#endif // __NKENTSEU_NKRHI_NKVULKANCOMMANDBUFFER_H__
