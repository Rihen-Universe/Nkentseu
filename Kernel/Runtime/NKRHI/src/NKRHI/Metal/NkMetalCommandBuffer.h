// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKMETALCOMMANDBUFFER_H__
#define __NKENTSEU_NKRHI_NKMETALCOMMANDBUFFER_H__
// =============================================================================
// NkMetalCommandBuffer.h : MTLCommandBuffer + encoders Metal
// =============================================================================
/**
 * @file NkMetalCommandBuffer.h
 * @brief Le tampon de commandes Metal : un MTLCommandBuffer et ses encodeurs, créé à Begin, rendu à la soumission.
 * @note Compilé seulement avec NK_RHI_METAL_ENABLED.
 * @ingroup RHIModule
 */
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKRHI/Metal/NkMetalDevice.h" // NkMetalPassFormats
#ifdef NK_RHI_METAL_ENABLED
#ifdef __OBJC__
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#endif

namespace nkentseu {

	class NkMetalDevice;

	/// @brief Le dorsal Metal de cette interface.
	class NkMetalCommandBuffer final : public NkICommandBuffer {
		public:
			/// @brief Construit un tampon de commandes (dorsal Metal).
			/// @param dev Device propriétaire ; doit vivre plus longtemps que le tampon.
			/// @param type Sorte de file visée.
			NkMetalCommandBuffer(NkMetalDevice *dev, NkCommandBufferType type);
			/// @brief Libère le tampon de commandes (dorsal Metal).
			~NkMetalCommandBuffer() override;

			/// @brief Ouvre l'enregistrement (dorsal Metal).
			/// @copydetails NkICommandBuffer::Begin
			bool Begin() override;
			/// @brief Ferme l'enregistrement ; le tampon peut alors être soumis (dorsal Metal).
			/// @copydetails NkICommandBuffer::End
			void End() override;
			/// @brief Vide le tampon pour un nouvel enregistrement (dorsal Metal).
			/// @copydetails NkICommandBuffer::Reset
			void Reset() override;

			/// @brief Le MTLCommandBuffer est cree a Begin (ou a la premiere commande) et
			/// rendu des qu'il est soumis : voir NkMetalCommandBuffer.mm.
			bool IsValid() const override {
				return mDev != nullptr;
			}

			/// @brief Donne la sorte du tampon (dorsal Metal).
			/// @copydetails NkICommandBuffer::GetType
			NkCommandBufferType GetType() const override {
				return mType;
			}

			/// @brief Envoie les commandes et attend que la carte ait fini.
			void CommitAndWait();
			/// @brief Envoie les commandes et présente l'image.
			/// @param drawable Image de présentation, opaque ici.
			void CommitAndPresent(void *drawable);

			/// @brief Ouvre une passe de rendu sur un framebuffer (dorsal Metal).
			/// @copydetails NkICommandBuffer::BeginRenderPass
			bool BeginRenderPass(NkRenderPassHandle rp, NkFramebufferHandle fb, const NkRect2D &area) override;
			/// @brief Ferme la passe de rendu ouverte (dorsal Metal).
			/// @copydetails NkICommandBuffer::EndRenderPass
			void EndRenderPass() override;
			/// @brief Fixe la fenêtre de projection (dorsal Metal).
			/// @copydetails NkICommandBuffer::SetViewport
			void SetViewport(const NkViewport &vp) override;
			/// @brief Fixe plusieurs fenêtres de projection (dorsal Metal).
			/// @copydetails NkICommandBuffer::SetViewports
			void SetViewports(const NkViewport *vps, uint32 n) override;
			/// @brief Fixe le rectangle de découpe (dorsal Metal).
			/// @copydetails NkICommandBuffer::SetScissor
			void SetScissor(const NkRect2D &r) override;
			/// @brief Fixe plusieurs rectangles de découpe (dorsal Metal).
			/// @copydetails NkICommandBuffer::SetScissors
			void SetScissors(const NkRect2D *r, uint32 n) override;
			/// @brief Lie un pipeline graphique pour les dessins qui suivent (dorsal Metal).
			/// @copydetails NkICommandBuffer::BindGraphicsPipeline
			void BindGraphicsPipeline(NkPipelineHandle p) override;
			/// @brief Lie un pipeline de calcul pour les dispatchs qui suivent (dorsal Metal).
			/// @copydetails NkICommandBuffer::BindComputePipeline
			void BindComputePipeline(NkPipelineHandle p) override;
			/// @brief Lie un jeu de descripteurs (uniformes, textures, tampons de stockage) (dorsal Metal).
			/// @copydetails NkICommandBuffer::BindDescriptorSet
			void BindDescriptorSet(NkDescSetHandle set, uint32 idx, uint32 *off, uint32 cnt) override;
			/// @brief Pousse quelques octets de constantes directement dans le tampon de commandes (dorsal Metal).
			/// @copydetails NkICommandBuffer::PushConstants
			void PushConstants(NkShaderStage stages, uint32 offset, uint32 size, const void *data) override;

			/// @brief Programme l'écriture d'octets dans un tampon, dans l'ordre des commandes enregistrées (dorsal
			///        Metal).
			/// @copydetails NkICommandBuffer::UpdateBuffer
			void UpdateBuffer(NkBufferHandle buf, uint64 off, uint64 size, const void *data) override;

			/// @brief Clear dynamique (comme Vulkan) : la couleur/profondeur de la PROCHAINE
			/// passe dont l'attachement est en NK_CLEAR.
			void SetClearColor(float32 r, float32 g, float32 b, float32 a = 1.f) override {
				mClearColor[0] = r;
				mClearColor[1] = g;
				mClearColor[2] = b;
				mClearColor[3] = a;
			}

			/// @brief Remplace les valeurs d'effacement de profondeur et de gabarit ; à appeler avant BeginRenderPass
			///        (dorsal Metal).
			/// @copydetails NkICommandBuffer::SetClearDepth
			void SetClearDepth(float32 depth = 1.f, uint32 stencil = 0) override {
				mClearDepth = depth;
				mClearStencil = stencil;
			}

			/// @brief Lie un tampon de sommets à un flux (dorsal Metal).
			/// @copydetails NkICommandBuffer::BindVertexBuffer
			void BindVertexBuffer(uint32 b, NkBufferHandle buf, uint64 off) override;
			/// @brief Lie plusieurs tampons de sommets à des flux consécutifs (dorsal Metal).
			/// @copydetails NkICommandBuffer::BindVertexBuffers
			void BindVertexBuffers(uint32 first, const NkBufferHandle *bufs, const uint64 *offs, uint32 n) override;
			/// @brief Lie le tampon d'indices (dorsal Metal).
			/// @copydetails NkICommandBuffer::BindIndexBuffer
			void BindIndexBuffer(NkBufferHandle buf, NkIndexFormat fmt, uint64 off) override;
			/// @brief *Impl : les publiques comptent dans NkICommandBuffer (patron NVI).
			void DrawImpl(uint32 v, uint32 i, uint32 fv, uint32 fi) override;
			/// @brief Dessine des sommets indexés : le travail de DrawIndexed, sans les compteurs (dorsal Metal).
			/// @copydetails NkICommandBuffer::DrawIndexed
			void DrawIndexedImpl(uint32 idx, uint32 inst, uint32 fi, int32 vo, uint32 fInst) override;
			/// @brief Dessine d'après des arguments lus dans un tampon : le travail de DrawIndirect (dorsal Metal).
			/// @copydetails NkICommandBuffer::DrawIndirect
			void DrawIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;
			/// @brief Dessine des sommets indexés d'après des arguments lus dans un tampon : le travail de
			///        DrawIndexedIndirect (dorsal Metal).
			/// @copydetails NkICommandBuffer::DrawIndexedIndirect
			void DrawIndexedIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;
			/// @brief Lance le pipeline de calcul lié sur une grille de groupes (dorsal Metal).
			/// @copydetails NkICommandBuffer::Dispatch
			void Dispatch(uint32 gx, uint32 gy, uint32 gz) override;
			/// @brief Lance le calcul avec un nombre de groupes lu par le GPU (NkDispatchIndirectArgs) (dorsal Metal).
			/// @copydetails NkICommandBuffer::DispatchIndirect
			void DispatchIndirect(NkBufferHandle buf, uint64 off) override;
			/// @brief Copie une plage d'un tampon dans un autre (dorsal Metal).
			/// @copydetails NkICommandBuffer::CopyBuffer
			void CopyBuffer(NkBufferHandle s, NkBufferHandle d, const NkBufferCopyRegion &r) override;
			/// @brief Copie des pixels d'un tampon dans une texture (dorsal Metal).
			/// @copydetails NkICommandBuffer::CopyBufferToTexture
			void CopyBufferToTexture(NkBufferHandle, NkTextureHandle, const NkBufferTextureCopyRegion &) override;
			/// @brief Copie des pixels d'une texture dans un tampon (dorsal Metal).
			/// @copydetails NkICommandBuffer::CopyTextureToBuffer
			void CopyTextureToBuffer(NkTextureHandle, NkBufferHandle, const NkBufferTextureCopyRegion &) override;
			/// @brief Copie une boîte d'une texture dans une autre, sans filtrage (dorsal Metal).
			/// @copydetails NkICommandBuffer::CopyTexture
			void CopyTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r) override;
			/// @brief Copie une boîte d'une texture dans une autre avec filtrage (changement de taille, mips) (dorsal
			///        Metal).
			/// @copydetails NkICommandBuffer::BlitTexture
			void BlitTexture(NkTextureHandle, NkTextureHandle, const NkTextureCopyRegion &, NkFilter) override;

			/// @brief Pose des barrières : fait passer tampons et textures d'un état à l'autre (dorsal Metal).
			/// @copydetails NkICommandBuffer::Barrier
			void Barrier(const NkBufferBarrier *, uint32, const NkTextureBarrier *, uint32) override {
			} // Metal gère implicitement

			/// @brief Enregistre le calcul des mips d'une texture à partir du niveau 0 (dorsal Metal).
			/// @copydetails NkICommandBuffer::GenerateMipmaps
			void GenerateMipmaps(NkTextureHandle tex, NkFilter f) override;
			/// @brief Ouvre un groupe nommé et coloré, visible dans les outils de capture (sans effet par défaut)
			///        (dorsal Metal).
			/// @copydetails NkICommandBuffer::BeginDebugGroup
			void BeginDebugGroup(const char *name, float r, float g, float b) override;
			/// @brief Ferme le groupe ouvert par BeginDebugGroup (sans effet par défaut) (dorsal Metal).
			/// @copydetails NkICommandBuffer::EndDebugGroup
			void EndDebugGroup() override;
			/// @brief Pose une étiquette ponctuelle dans les outils de capture (sans effet par défaut) (dorsal Metal).
			/// @copydetails NkICommandBuffer::InsertDebugLabel
			void InsertDebugLabel(const char *name) override;

		private:
			void EndCurrentEncoder();
			bool EnsureCmdBuf();
			void ReturnCmdBuf();
			void ApplyDescriptors();

			NkMetalDevice *mDev = nullptr;
			NkCommandBufferType mType;
			void *mCmdBuf = nullptr;		 // id<MTLCommandBuffer>
			void *mRenderEncoder = nullptr;	 // id<MTLRenderCommandEncoder>
			void *mComputeEncoder = nullptr; // id<MTLComputeCommandEncoder>
			void *mBlitEncoder = nullptr;	 // id<MTLBlitCommandEncoder>

			// État courant pour les draw calls
			void *mCurrentIndexBuffer = nullptr; // id<MTLBuffer>
			uint64 mIndexOffset = 0;
			bool mIndexUint32 = true;
			MTLPrimitiveType mPrimitive = MTLPrimitiveTypeTriangle;

			float32 mClearColor[4] = {0.f, 0.f, 0.f, 1.f};
			float32 mClearDepth = 1.f;
			uint32 mClearStencil = 0;
			// Taille de la passe en cours : Metal refuse un scissor qui deborde.
			uint32 mPassW = 0, mPassH = 0;
			// Taille de groupe du pipeline compute lie (Dispatch).
			uint32 mTgX = 1, mTgY = 1, mTgZ = 1;
			// Formats de la passe en cours : choisissent la variante du pipeline.
			NkMetalPassFormats mFormats;
			bool mPipelineValid = false;
			// Ensembles de descripteurs lies, par index d'ensemble ; appliques au
			// prochain dessin / dispatch, filtres par ce que le pipeline lit.
			static constexpr uint32 kSets = 8;
			uint64 mSets[kSets] = {};
			uint64 mCurrentPipeline = 0;
			bool mDescripteursSales = false;
	};

} // namespace nkentseu
#endif // NK_RHI_METAL_ENABLED

#endif // __NKENTSEU_NKRHI_NKMETALCOMMANDBUFFER_H__
