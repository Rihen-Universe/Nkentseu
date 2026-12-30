// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKVULKANCOMMANDBUFFER_H__
#define __NKENTSEU_NKRHI_NKVULKANCOMMANDBUFFER_H__
// =============================================================================
// NkVulkanCommandBuffer.h : Command Buffer Vulkan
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
			/// @brief Construit un tampon de commandes (dorsal Vulkan).
			/// @param dev Device propriétaire ; doit vivre plus longtemps que le tampon.
			/// @param type Sorte de file visée.
			NkVulkanCommandBuffer(NkVulkanDevice *dev, NkCommandBufferType type);
			/// @brief Libère le tampon de commandes (dorsal Vulkan).
			~NkVulkanCommandBuffer() override;

			/// @brief Ouvre l'enregistrement (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::Begin
			bool Begin() override;
			/// @brief Ferme l'enregistrement ; le tampon peut alors être soumis (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::End
			void End() override;
			/// @brief Vide le tampon pour un nouvel enregistrement (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::Reset
			void Reset() override;

			/// @brief Dit si le tampon est utilisable (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::IsValid
			bool IsValid() const override {
				return mCmdBuf != VK_NULL_HANDLE;
			}

			/// @brief Donne la sorte du tampon (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::GetType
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

			/// @brief Ouvre une passe de rendu sur un framebuffer (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::BeginRenderPass
			bool BeginRenderPass(NkRenderPassHandle rp, NkFramebufferHandle fb, const NkRect2D &area) override;
			/// @brief Ferme la passe de rendu ouverte (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::EndRenderPass
			void EndRenderPass() override;

			/// @brief Fixe la fenêtre de projection (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::SetViewport
			void SetViewport(const NkViewport &vp) override;
			/// @brief Fixe plusieurs fenêtres de projection (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::SetViewports
			void SetViewports(const NkViewport *vps, uint32 n) override;
			/// @brief Fixe le rectangle de découpe (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::SetScissor
			void SetScissor(const NkRect2D &r) override;
			/// @brief Fixe plusieurs rectangles de découpe (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::SetScissors
			void SetScissors(const NkRect2D *rects, uint32 n) override;

			/// @brief Remplace la couleur d'effacement de la passe suivante ; à appeler avant BeginRenderPass (dorsal
			///        Vulkan).
			/// @copydetails NkICommandBuffer::SetClearColor
			void SetClearColor(float r, float g, float b, float a = 1.f) override {
				mClearColor[0] = r;
				mClearColor[1] = g;
				mClearColor[2] = b;
				mClearColor[3] = a;
			}

			/// @brief Remplace les valeurs d'effacement de profondeur et de gabarit ; à appeler avant BeginRenderPass
			///        (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::SetClearDepth
			void SetClearDepth(float depth = 1.f, uint32 stencil = 0) override {
				mClearDepth = depth;
				mClearStencil = stencil;
			}

			/// @brief Lie un pipeline graphique pour les dessins qui suivent (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::BindGraphicsPipeline
			void BindGraphicsPipeline(NkPipelineHandle p) override;
			/// @brief Lie un pipeline de calcul pour les dispatchs qui suivent (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::BindComputePipeline
			void BindComputePipeline(NkPipelineHandle p) override;
			/// @brief Lie un jeu de descripteurs (uniformes, textures, tampons de stockage) (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::BindDescriptorSet
			void BindDescriptorSet(NkDescSetHandle set, uint32 idx, uint32 *off, uint32 cnt) override;
			/// @brief Pousse quelques octets de constantes directement dans le tampon de commandes (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::PushConstants
			void PushConstants(NkShaderStage stages, uint32 offset, uint32 size, const void *data) override;
			/// @brief Programme l'écriture d'octets dans un tampon, dans l'ordre des commandes enregistrées (dorsal
			///        Vulkan).
			/// @copydetails NkICommandBuffer::UpdateBuffer
			void UpdateBuffer(NkBufferHandle buf, uint64 dstOffset, uint64 size, const void *data) override;

			/// @brief Lie un tampon de sommets à un flux (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::BindVertexBuffer
			void BindVertexBuffer(uint32 binding, NkBufferHandle buf, uint64 offset) override;
			/// @brief Lie plusieurs tampons de sommets à des flux consécutifs (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::BindVertexBuffers
			void BindVertexBuffers(uint32 first, const NkBufferHandle *bufs, const uint64 *offs, uint32 n) override;
			/// @brief Lie le tampon d'indices (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::BindIndexBuffer
			void BindIndexBuffer(NkBufferHandle buf, NkIndexFormat fmt, uint64 offset) override;

			/// @brief *Impl : les publiques comptent dans NkICommandBuffer (patron NVI).
			void DrawImpl(uint32 vtx, uint32 inst, uint32 fv, uint32 fi) override;
			/// @brief Dessine des sommets indexés : le travail de DrawIndexed, sans les compteurs (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::DrawIndexed
			void DrawIndexedImpl(uint32 idx, uint32 inst, uint32 fi, int32 vo, uint32 fInst) override;
			/// @brief Dessine d'après des arguments lus dans un tampon : le travail de DrawIndirect (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::DrawIndirect
			void DrawIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;
			/// @brief Dessine des sommets indexés d'après des arguments lus dans un tampon : le travail de
			///        DrawIndexedIndirect (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::DrawIndexedIndirect
			void DrawIndexedIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;

			/// @brief Lance le pipeline de calcul lié sur une grille de groupes (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::Dispatch
			void Dispatch(uint32 gx, uint32 gy, uint32 gz) override;
			/// @brief Lance le calcul avec un nombre de groupes lu par le GPU (NkDispatchIndirectArgs) (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::DispatchIndirect
			void DispatchIndirect(NkBufferHandle buf, uint64 off) override;

			/// @brief Copie une plage d'un tampon dans un autre (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::CopyBuffer
			void CopyBuffer(NkBufferHandle s, NkBufferHandle d, const NkBufferCopyRegion &r) override;
			/// @brief Copie des pixels d'un tampon dans une texture (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::CopyBufferToTexture
			void CopyBufferToTexture(NkBufferHandle s, NkTextureHandle d, const NkBufferTextureCopyRegion &r) override;
			/// @brief Copie des pixels d'une texture dans un tampon (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::CopyTextureToBuffer
			void CopyTextureToBuffer(NkTextureHandle s, NkBufferHandle d, const NkBufferTextureCopyRegion &r) override;
			/// @brief Copie une boîte d'une texture dans une autre, sans filtrage (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::CopyTexture
			void CopyTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r) override;
			/// @brief Copie une boîte d'une texture dans une autre avec filtrage (changement de taille, mips) (dorsal
			///        Vulkan).
			/// @copydetails NkICommandBuffer::BlitTexture
			void BlitTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r, NkFilter f) override;

			/// @brief Remplissage d'un tampon par une valeur 32 bits (vkCmdFillBuffer).
			/// SEULE surcharge de `ClearBuffer` a ce jour : le corps de base de
			/// NkICommandBuffer journalise « non implemente » pour les cinq autres.
			void ClearBuffer(NkBufferHandle buffer, uint32 value, uint64 offset, uint64 size) override;

			/// @brief Pose des barrières : fait passer tampons et textures d'un état à l'autre (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::Barrier
			void Barrier(const NkBufferBarrier *bb, uint32 bc, const NkTextureBarrier *tb, uint32 tc) override;
			/// @brief Enregistre le calcul des mips d'une texture à partir du niveau 0 (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::GenerateMipmaps
			void GenerateMipmaps(NkTextureHandle tex, NkFilter f) override;

			/// @brief Ouvre un groupe nommé et coloré, visible dans les outils de capture (sans effet par défaut)
			///        (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::BeginDebugGroup
			void BeginDebugGroup(const char *name, float r, float g, float b) override;
			/// @brief Ferme le groupe ouvert par BeginDebugGroup (sans effet par défaut) (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::EndDebugGroup
			void EndDebugGroup() override;
			/// @brief Pose une étiquette ponctuelle dans les outils de capture (sans effet par défaut) (dorsal Vulkan).
			/// @copydetails NkICommandBuffer::InsertDebugLabel
			void InsertDebugLabel(const char *name) override;
			void WriteTimestamp(uint32 idx) override; ///< (18/11/2026) le chrono GPU (NkVulkanDevice::VkTimerWrite)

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
