/**
 * @file NkSoftwareCommandBuffer.h
 * @brief Le tampon de commandes logiciel : un journal de fonctions, rejoué sur le CPU au Submit.
 * @details Command buffer enregistrement + replay CPU
 * @note Créé par NkSoftwareDevice::CreateCommandBuffer. Défaut connu : l'en-tête inclut <cstring>.
 * @ingroup RHIModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKSOFTWARECOMMANDBUFFER_H__
#define __NKENTSEU_NKRHI_NKSOFTWARECOMMANDBUFFER_H__
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKCore/NkTraits.h"
#include <cstring>

namespace nkentseu {

	class NkSoftwareDevice;

	// Chaque commande est un NkFunction<void(NkSoftwareDevice*)>
	// enregistrée à l'appel de Begin()/End() et rejouée dans Execute()
	/**
	 * @class NkSoftwareCommandBuffer
	 * @brief Un NkICommandBuffer logiciel : chaque appel range une NkFunction<void(NkSoftwareDevice*)>, rejouée
	 *        par Execute.
	 * @note Toujours valide. Un fil par tampon pendant l'enregistrement.
	 */
	class NkSoftwareCommandBuffer final : public NkICommandBuffer {
		public:
			/// @brief Construit un tampon de commandes (dorsal logiciel).
			/// @param dev Device propriétaire ; doit vivre plus longtemps que le tampon.
			/// @param type Sorte de file visée.
			NkSoftwareCommandBuffer(NkSoftwareDevice *dev, NkCommandBufferType type);
			/// @brief Libère le tampon de commandes (dorsal logiciel).
			~NkSoftwareCommandBuffer() override = default;

			/// @brief Ouvre l'enregistrement (dorsal logiciel).
			/// @copydetails NkICommandBuffer::Begin
			bool Begin() override {
				mCommands.Clear();
				ResetRecordedState();
				mRecording = true;
				return true;
			}

			/// @brief Ferme l'enregistrement ; le tampon peut alors être soumis (dorsal logiciel).
			/// @copydetails NkICommandBuffer::End
			void End() override {
				mRecording = false;
			}

			/// @brief Vide le tampon pour un nouvel enregistrement (dorsal logiciel).
			/// @copydetails NkICommandBuffer::Reset
			void Reset() override {
				mCommands.Clear();
				ResetRecordedState();
				mRecording = false;
			}

			/// @brief Dit si le tampon est utilisable (dorsal logiciel).
			/// @copydetails NkICommandBuffer::IsValid
			bool IsValid() const override {
				return true;
			}

			/// @brief Donne la sorte du tampon (dorsal logiciel).
			/// @copydetails NkICommandBuffer::GetType
			NkCommandBufferType GetType() const override {
				return mType;
			}

			// Replay toutes les commandes enregistrées
			/**
			 * @fn Execute
			 * @brief Rejoue toutes les commandes enregistrées, dans l'ordre ; appelé par NkSoftwareDevice::Submit.
			 * @param dev Le périphérique qui les exécute.
			 */
			void Execute(NkSoftwareDevice *dev);

			/// @brief Ouvre une passe de rendu sur un framebuffer (dorsal logiciel).
			/// @copydetails NkICommandBuffer::BeginRenderPass
			bool BeginRenderPass(NkRenderPassHandle rp, NkFramebufferHandle fb, const NkRect2D &area) override;
			/// @brief Ferme la passe de rendu ouverte (dorsal logiciel).
			/// @copydetails NkICommandBuffer::EndRenderPass
			void EndRenderPass() override;
			/// @brief Fixe la fenêtre de projection (dorsal logiciel).
			/// @copydetails NkICommandBuffer::SetViewport
			void SetViewport(const NkViewport &vp) override;
			/// @brief Fixe plusieurs fenêtres de projection (dorsal logiciel).
			/// @copydetails NkICommandBuffer::SetViewports
			void SetViewports(const NkViewport *vps, uint32 n) override;
			/// @brief Fixe le rectangle de découpe (dorsal logiciel).
			/// @copydetails NkICommandBuffer::SetScissor
			void SetScissor(const NkRect2D &r) override;
			/// @brief Fixe plusieurs rectangles de découpe (dorsal logiciel).
			/// @copydetails NkICommandBuffer::SetScissors
			void SetScissors(const NkRect2D *r, uint32 n) override;

			/// @brief Remplace la couleur d'effacement de la passe suivante ; à appeler avant BeginRenderPass (dorsal
			///        logiciel).
			/// @copydetails NkICommandBuffer::SetClearColor
			void SetClearColor(float r, float g, float b, float a = 1.f) override {
				mClearR = r;
				mClearG = g;
				mClearB = b;
				mClearA = a;
			}

			/// @brief Remplace les valeurs d'effacement de profondeur et de gabarit ; à appeler avant BeginRenderPass
			///        (dorsal logiciel).
			/// @copydetails NkICommandBuffer::SetClearDepth
			void SetClearDepth(float depth = 1.f, uint32 stencil = 0) override {
				mClearDepth = depth;
				(void)stencil;
			}

			/// @brief Lie un pipeline graphique pour les dessins qui suivent (dorsal logiciel).
			/// @copydetails NkICommandBuffer::BindGraphicsPipeline
			void BindGraphicsPipeline(NkPipelineHandle p) override;
			/// @brief Lie un pipeline de calcul pour les dispatchs qui suivent (dorsal logiciel).
			/// @copydetails NkICommandBuffer::BindComputePipeline
			void BindComputePipeline(NkPipelineHandle p) override;
			/// @brief Lie un jeu de descripteurs (uniformes, textures, tampons de stockage) (dorsal logiciel).
			/// @copydetails NkICommandBuffer::BindDescriptorSet
			void BindDescriptorSet(NkDescSetHandle set, uint32 idx, uint32 *off, uint32 cnt) override;
			/// @brief Pousse quelques octets de constantes directement dans le tampon de commandes (dorsal logiciel).
			/// @copydetails NkICommandBuffer::PushConstants
			void PushConstants(NkShaderStage stages, uint32 offset, uint32 size, const void *data) override;

			/// @brief Programme l'écriture d'octets dans un tampon, dans l'ordre des commandes enregistrées (dorsal
			///        logiciel).
			/// @copydetails NkICommandBuffer::UpdateBuffer
			void UpdateBuffer(NkBufferHandle, uint64, uint64, const void *) override {
			} // TODO: software buffer write

			/// @brief Lie un tampon de sommets à un flux (dorsal logiciel).
			/// @copydetails NkICommandBuffer::BindVertexBuffer
			void BindVertexBuffer(uint32 b, NkBufferHandle buf, uint64 off) override;
			/// @brief Lie plusieurs tampons de sommets à des flux consécutifs (dorsal logiciel).
			/// @copydetails NkICommandBuffer::BindVertexBuffers
			void BindVertexBuffers(uint32 first, const NkBufferHandle *bufs, const uint64 *offs, uint32 n) override;
			/// @brief Lie le tampon d'indices (dorsal logiciel).
			/// @copydetails NkICommandBuffer::BindIndexBuffer
			void BindIndexBuffer(NkBufferHandle buf, NkIndexFormat fmt, uint64 off) override;
			/// @brief *Impl : les publiques comptent dans NkICommandBuffer (patron NVI).
			void DrawImpl(uint32 v, uint32 i, uint32 fv, uint32 fi) override;
			/// @brief Dessine des sommets indexés : le travail de DrawIndexed, sans les compteurs (dorsal logiciel).
			/// @copydetails NkICommandBuffer::DrawIndexed
			void DrawIndexedImpl(uint32 idx, uint32 inst, uint32 fi, int32 vo, uint32 fInst) override;
			/// @brief Dessine d'après des arguments lus dans un tampon : le travail de DrawIndirect (dorsal logiciel).
			/// @copydetails NkICommandBuffer::DrawIndirect
			void DrawIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;
			/// @brief Dessine des sommets indexés d'après des arguments lus dans un tampon : le travail de
			///        DrawIndexedIndirect (dorsal logiciel).
			/// @copydetails NkICommandBuffer::DrawIndexedIndirect
			void DrawIndexedIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;
			/// @brief Lance le pipeline de calcul lié sur une grille de groupes (dorsal logiciel).
			/// @copydetails NkICommandBuffer::Dispatch
			void Dispatch(uint32 gx, uint32 gy, uint32 gz) override;
			/// @brief Lance le calcul avec un nombre de groupes lu par le GPU (NkDispatchIndirectArgs) (dorsal
			///        logiciel).
			/// @copydetails NkICommandBuffer::DispatchIndirect
			void DispatchIndirect(NkBufferHandle buf, uint64 off) override;
			/// @brief Copie une plage d'un tampon dans un autre (dorsal logiciel).
			/// @copydetails NkICommandBuffer::CopyBuffer
			void CopyBuffer(NkBufferHandle s, NkBufferHandle d, const NkBufferCopyRegion &r) override;
			/// @brief Copie des pixels d'un tampon dans une texture (dorsal logiciel).
			/// @copydetails NkICommandBuffer::CopyBufferToTexture
			void CopyBufferToTexture(NkBufferHandle, NkTextureHandle, const NkBufferTextureCopyRegion &) override;
			/// @brief Copie des pixels d'une texture dans un tampon (dorsal logiciel).
			/// @copydetails NkICommandBuffer::CopyTextureToBuffer
			void CopyTextureToBuffer(NkTextureHandle, NkBufferHandle, const NkBufferTextureCopyRegion &) override;
			/// @brief Copie une boîte d'une texture dans une autre, sans filtrage (dorsal logiciel).
			/// @copydetails NkICommandBuffer::CopyTexture
			void CopyTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r) override;
			/// @brief Copie une boîte d'une texture dans une autre avec filtrage (changement de taille, mips) (dorsal
			///        logiciel).
			/// @copydetails NkICommandBuffer::BlitTexture
			void BlitTexture(NkTextureHandle, NkTextureHandle, const NkTextureCopyRegion &, NkFilter) override;

			/// @brief Pose des barrières : fait passer tampons et textures d'un état à l'autre (dorsal logiciel).
			/// @copydetails NkICommandBuffer::Barrier
			void Barrier(const NkBufferBarrier *, uint32, const NkTextureBarrier *, uint32) override {
			}

			/// @brief Enregistre le calcul des mips d'une texture à partir du niveau 0 (dorsal logiciel).
			/// @copydetails NkICommandBuffer::GenerateMipmaps
			void GenerateMipmaps(NkTextureHandle tex, NkFilter f) override;
			/// @brief Ouvre un groupe nommé et coloré, visible dans les outils de capture (sans effet par défaut)
			///        (dorsal logiciel).
			/// @copydetails NkICommandBuffer::BeginDebugGroup
			void BeginDebugGroup(const char *name, float, float, float) override;
			/// @brief Ferme le groupe ouvert par BeginDebugGroup (sans effet par défaut) (dorsal logiciel).
			/// @copydetails NkICommandBuffer::EndDebugGroup
			void EndDebugGroup() override;
			/// @brief Pose une étiquette ponctuelle dans les outils de capture (sans effet par défaut) (dorsal
			///        logiciel).
			/// @copydetails NkICommandBuffer::InsertDebugLabel
			void InsertDebugLabel(const char *name) override;

		private:
			using Cmd = NkFunction<void(NkSoftwareDevice *)>;

			void Push(Cmd &&c) {
				if (mRecording) {
					mCommands.PushBack(traits::NkMove(c));
				}
			}

			void ResetRecordedState() {
				mCurrentFramebufferId = 0;
				mBoundPipelineId = 0;
				for (uint32 i = 0; i < kMaxDescSets; ++i)
					mBoundDescSets[i] = 0;
				mBoundIndexBufferId = 0;
				mBoundIndexOffset = 0;
				mBoundIndexUint32 = true;
				mScissorRect = {0, 0, 0, 0};
				mScissorEnabled = false;
				for (uint32 i = 0; i < 8; ++i) {
					mBoundVertexBufferIds[i] = 0;
					mBoundVertexOffsets[i] = 0;
				}
			}

			NkSoftwareDevice *mDev;
			NkCommandBufferType mType;
			bool mRecording = false;
			NkVector<Cmd> mCommands;

			// Etat capture pendant l'enregistrement; snapshotte au moment des Draw/Dispatch.
			static constexpr uint32 kMaxDescSets = 4; // Frame / Object / Material / PostProcess
			uint64 mCurrentFramebufferId = 0;
			uint64 mBoundPipelineId = 0;
			uint64 mBoundDescSets[kMaxDescSets]{}; // par index de set (NKRenderer en bind 3+)
			uint64 mBoundVertexBufferIds[8]{};
			uint64 mBoundVertexOffsets[8]{};
			uint64 mBoundIndexBufferId = 0;
			uint64 mBoundIndexOffset = 0;
			bool mBoundIndexUint32 = true;
			NkRect2D mScissorRect = {0, 0, 0, 0};
			bool mScissorEnabled = false;
			float mClearR = 0.f, mClearG = 0.f, mClearB = 0.f, mClearA = 1.f;
			float mClearDepth = 1.f;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKSOFTWARECOMMANDBUFFER_H__
