/**
 * @file NkDirectX12CommandBuffer.h
 * @brief Le tampon de commandes DirectX 12 : une ID3D12GraphicsCommandList et ses barrières.
 * @details ID3D12GraphicsCommandList wrapper
 * @note Créé par NkDirectX12Device::CreateCommandBuffer.
 * @ingroup RHIModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKDIRECTX12COMMANDBUFFER_H__
#define __NKENTSEU_NKRHI_NKDIRECTX12COMMANDBUFFER_H__
#include "NKRHI/Commands/NkICommandBuffer.h"
#ifdef NK_RHI_DX12_ENABLED
#include <d3d12.h>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;

namespace nkentseu {

	class NkDirectX12Device;

	/**
	 * @class NkDirectX12CommandBuffer
	 * @brief Un NkICommandBuffer sur une ID3D12GraphicsCommandList : les descripteurs de chaque dessin sont copiés
	 *        dans l'anneau du périphérique, le PSO est choisi selon les formats de la passe.
	 * @note Un fil par tampon pendant l'enregistrement.
	 */
	class NkDirectX12CommandBuffer final : public NkICommandBuffer {
		public:
			/// @brief Construit un tampon de commandes (dorsal DirectX12).
			/// @param dev Device propriétaire ; doit vivre plus longtemps que le tampon.
			/// @param type Sorte de file visée.
			NkDirectX12CommandBuffer(NkDirectX12Device *dev, NkCommandBufferType type);
			/// @brief Libère le tampon de commandes (dorsal DirectX12).
			~NkDirectX12CommandBuffer() override;

			/// @brief Ouvre l'enregistrement (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::Begin
			bool Begin() override;
			/// @brief Ferme l'enregistrement ; le tampon peut alors être soumis (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::End
			void End() override;
			/// @brief Vide le tampon pour un nouvel enregistrement (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::Reset
			void Reset() override;

			/// @brief Dit si le tampon est utilisable (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::IsValid
			bool IsValid() const override {
				return mCmdList != nullptr;
			}

			/// @brief Donne la sorte du tampon (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::GetType
			NkCommandBufferType GetType() const override {
				return mType;
			}

			/**
			 * @fn GetCmdList
			 * @brief La liste de commandes native (non possédée).
			 * @return Nulle si la création a échoué.
			 */
			ID3D12GraphicsCommandList *GetCmdList() const {
				return mCmdList.Get();
			}

			/// @brief Ouvre une passe de rendu sur un framebuffer (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::BeginRenderPass
			bool BeginRenderPass(NkRenderPassHandle rp, NkFramebufferHandle fb, const NkRect2D &area) override;
			/// @brief Ferme la passe de rendu ouverte (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::EndRenderPass
			void EndRenderPass() override;

			/// @brief Fixe la fenêtre de projection (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::SetViewport
			void SetViewport(const NkViewport &vp) override;
			/// @brief Fixe plusieurs fenêtres de projection (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::SetViewports
			void SetViewports(const NkViewport *vps, uint32 n) override;
			/// @brief Fixe le rectangle de découpe (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::SetScissor
			void SetScissor(const NkRect2D &r) override;
			/// @brief Fixe plusieurs rectangles de découpe (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::SetScissors
			void SetScissors(const NkRect2D *r, uint32 n) override;

			/// @brief SetClearColor/SetClearDepth = SIGNAL « cette passe doit clear » (loadOp CLEAR).
			/// Le render graph ne les appelle QUE pour les passes loadOp=NK_CLEAR (cf.
			/// NkRenderGraph.cpp). BeginRenderPass clear UNIQUEMENT si le flag pending est armé,
			/// puis le désarme : exactement comme le backend DX11. Sinon une passe LOAD
			/// (Overlay2D sur le swapchain) efface l'image déjà composée → écran noir 3D.
			void SetClearColor(float r, float g, float b, float a = 1.f) override {
				mClearColor[0] = r;
				mClearColor[1] = g;
				mClearColor[2] = b;
				mClearColor[3] = a;
				mPendingClearColor = true;
			}

			/// @brief Remplace les valeurs d'effacement de profondeur et de gabarit ; à appeler avant BeginRenderPass
			///        (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::SetClearDepth
			void SetClearDepth(float depth = 1.f, uint32 stencil = 0) override {
				mClearDepth = depth;
				mClearStencil = stencil;
				mPendingClearDepth = true;
			}

			/// @brief Lie un pipeline graphique pour les dessins qui suivent (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::BindGraphicsPipeline
			void BindGraphicsPipeline(NkPipelineHandle p) override;
			/// @brief Lie un pipeline de calcul pour les dispatchs qui suivent (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::BindComputePipeline
			void BindComputePipeline(NkPipelineHandle p) override;
			/// @brief Lie un jeu de descripteurs (uniformes, textures, tampons de stockage) (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::BindDescriptorSet
			void BindDescriptorSet(NkDescSetHandle set, uint32 idx, uint32 *off, uint32 cnt) override;
			/// @brief Pousse quelques octets de constantes directement dans le tampon de commandes (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::PushConstants
			void PushConstants(NkShaderStage stages, uint32 offset, uint32 size, const void *data) override;

			/// @brief Programme l'écriture d'octets dans un tampon, dans l'ordre des commandes enregistrées (dorsal
			///        DirectX12).
			/// @copydetails NkICommandBuffer::UpdateBuffer
			void UpdateBuffer(NkBufferHandle, uint64, uint64, const void *) override {
			} // TODO: staging + CopyBufferRegion

			/// @brief Lie un tampon de sommets à un flux (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::BindVertexBuffer
			void BindVertexBuffer(uint32 binding, NkBufferHandle buf, uint64 offset) override;
			/// @brief Lie plusieurs tampons de sommets à des flux consécutifs (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::BindVertexBuffers
			void BindVertexBuffers(uint32 first, const NkBufferHandle *bufs, const uint64 *offs, uint32 n) override;
			/// @brief Lie le tampon d'indices (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::BindIndexBuffer
			void BindIndexBuffer(NkBufferHandle buf, NkIndexFormat fmt, uint64 offset) override;

			/// @brief *Impl : les publiques comptent dans NkICommandBuffer (patron NVI).
			void DrawImpl(uint32 v, uint32 i, uint32 fv, uint32 fi) override;
			/// @brief Dessine des sommets indexés : le travail de DrawIndexed, sans les compteurs (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::DrawIndexed
			void DrawIndexedImpl(uint32 idx, uint32 inst, uint32 fi, int32 vo, uint32 fInst) override;
			/// @brief Dessine d'après des arguments lus dans un tampon : le travail de DrawIndirect (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::DrawIndirect
			void DrawIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;
			/// @brief Dessine des sommets indexés d'après des arguments lus dans un tampon : le travail de
			///        DrawIndexedIndirect (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::DrawIndexedIndirect
			void DrawIndexedIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;

			/// @brief Lance le pipeline de calcul lié sur une grille de groupes (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::Dispatch
			void Dispatch(uint32 gx, uint32 gy, uint32 gz) override;
			/// @brief Lance le calcul avec un nombre de groupes lu par le GPU (NkDispatchIndirectArgs) (dorsal
			///        DirectX12).
			/// @copydetails NkICommandBuffer::DispatchIndirect
			void DispatchIndirect(NkBufferHandle buf, uint64 off) override;

			/// @brief Copie une plage d'un tampon dans un autre (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::CopyBuffer
			void CopyBuffer(NkBufferHandle s, NkBufferHandle d, const NkBufferCopyRegion &r) override;
			/// @brief (02/12/2026) un VRAI remplissage sur DX12 (ClearUnorderedAccessViewUint sur une vue RAW de la
			/// plage, puis une barriere UAV) ; un refus (tampon introuvable, sans UAV, plage non multiple de 4, plus de
			/// place pour les descripteurs) est ecrit dans le journal et rien n'est efface : jamais un succes menteur.
			void ClearBuffer(NkBufferHandle buffer, uint32 value, uint64 offset, uint64 size) override;
			/// @brief Copie des pixels d'un tampon dans une texture (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::CopyBufferToTexture
			void CopyBufferToTexture(NkBufferHandle s, NkTextureHandle d, const NkBufferTextureCopyRegion &r) override;
			/// @brief Copie des pixels d'une texture dans un tampon (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::CopyTextureToBuffer
			void CopyTextureToBuffer(NkTextureHandle s, NkBufferHandle d, const NkBufferTextureCopyRegion &r) override;
			/// @brief Copie une boîte d'une texture dans une autre, sans filtrage (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::CopyTexture
			void CopyTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r) override;
			/// @brief Copie une boîte d'une texture dans une autre avec filtrage (changement de taille, mips) (dorsal
			///        DirectX12).
			/// @copydetails NkICommandBuffer::BlitTexture
			void BlitTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r, NkFilter f) override;

			/// @brief Pose des barrières : fait passer tampons et textures d'un état à l'autre (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::Barrier
			void Barrier(const NkBufferBarrier *bb, uint32 bc, const NkTextureBarrier *tb, uint32 tc) override;

			/// @brief Enregistre le calcul des mips d'une texture à partir du niveau 0 (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::GenerateMipmaps
			void GenerateMipmaps(NkTextureHandle, NkFilter) override {
			}

			/// @brief Ouvre un groupe nommé et coloré, visible dans les outils de capture (sans effet par défaut)
			///        (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::BeginDebugGroup
			void BeginDebugGroup(const char *name, float r, float g, float b) override;
			/// @brief Ferme le groupe ouvert par BeginDebugGroup (sans effet par défaut) (dorsal DirectX12).
			/// @copydetails NkICommandBuffer::EndDebugGroup
			void EndDebugGroup() override;
			/// @brief Pose une étiquette ponctuelle dans les outils de capture (sans effet par défaut) (dorsal
			///        DirectX12).
			/// @copydetails NkICommandBuffer::InsertDebugLabel
			void InsertDebugLabel(const char *name) override;
			void WriteTimestamp(
				uint32 idx) override; ///< (15/12/2026, A3) le chrono GPU (NkDirectX12Device::Dx12ChronoEcrire)

		private:
			// (15/12/2026, A3) les requetes d'horodatage ecrites par CE tampon, resolues a sa fermeture (End)
			uint64 mChronoMask[2] = {0, 0};
			uint32 mChronoSlice = 0;
			NkDirectX12Device *mDev = nullptr;
			ComPtr<ID3D12GraphicsCommandList> mCmdList;
			ComPtr<ID3D12CommandAllocator> mAllocator; // propre (non partagé avec frames)
			NkCommandBufferType mType;
			bool mIsCompute = false;
			bool mRecording = false;
			// Vrai uniquement quand un pipeline VALIDE (avec root signature) est bindé. Si la
			// création du pipeline a échoué, on saute PushConstants/BindDescriptorSet/Draw pour
			// éviter SetRoot*/Draw sur une command list sans root sig (SIGSEGV driver).
			bool mRootSigBound = false;
			// (02/12/2026) la passe refusee (une cible detruite encore liee) : ses traces sont sautes
			bool mPassRejected = false;
			uint64 mActiveColorTexIds[8]{};
			uint32 mActiveColorCount = 0;
			uint64 mActiveDepthTexId = 0;
			// Fix #613 : RP de la passe courante (formats RTV/DSV réels du framebuffer lié).
			// Utilisé par BindGraphicsPipeline pour résoudre le PSO format-compatible.
			NkRenderPassHandle mActiveRP{};
			uint32 mVertexStrides[D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT]{};
			float mClearColor[4] = {0.f, 0.f, 0.f, 1.f};
			float mClearDepth = 1.f;
			uint32 mClearStencil = 0;
			// ── État de binding FUSIONNÉ (fix multi-set DX12) ───────────────────────────
			// Le renderer lie SET 0 (caméra b0, lights, shadow…) UNE FOIS par passe, puis SET 1
			// (transform/matériau par objet) à chaque objet, en s'appuyant sur la persistance
			// multi-set (DX11/GL/VK gardent le set 0 lié pendant que le set 1 change). Le modèle
			// « table large » DX12 alloue un bloc de ring par BindDescriptorSet et n'y copie QUE
			// les descripteurs de CE set → le set 0 (caméra) était perdu pour les draws d'objets
			// → matrice caméra = garbage → géométrie dégénérée → écran noir 3D. FIX : on conserve
			// un état de binding fusionné (slot → index staging) cumulé sur tous les BindDescriptorSet
			// depuis le dernier BeginRenderPass ; à chaque bind on ré-émet l'INTÉGRALITÉ de l'état
			// fusionné dans un bloc de ring frais → le set 0 survit aux re-binds du set 1.
			static constexpr uint32 kMergedCbv = 32;  // NUM_CBV (b0..b31, inclut MPC_UBO @ b25)
			static constexpr uint32 kMergedSrv = 40;  // NUM_SRV (32 -> 40)
			static constexpr uint32 kMergedUav = 8;	  // NUM_UAV
			static constexpr uint32 kMergedSamp = 40; // NUM_SAMP (32 -> 40)
			uint32 mMergedCbv[kMergedCbv]{};
			uint32 mMergedSrv[kMergedSrv]{};
			uint32 mMergedUav[kMergedUav]{};
			uint32 mMergedSamp[kMergedSamp]{};
			// Déduplication du bloc sampler (le heap sampler shader-visible est plafonné à
			// 2048 par D3D12 ; réallouer 32 slots/draw débordait après 64 draws). On réutilise
			// le dernier bloc ring si l'état sampler est inchangé. Réinit par ResetMergedBindings.
			uint32 mLastSampBase = 0xFFFFFFFFu;
			uint32 mLastSampCount = 0;
			uint32 mLastSampCopiedBase = 0xFFFFFFFFu;
			uint32 mLastSampVals[kMergedSamp]{};
			void ResetMergedBindings();
			// Clear conditionnel (parité DX11) : armé par SetClearColor/SetClearDepth, consommé
			// et désarmé par BeginRenderPass. Une passe sans clear (loadOp LOAD) préserve la cible.
			bool mPendingClearColor = false;
			bool mPendingClearDepth = false;
	};

} // namespace nkentseu
#endif // NK_RHI_DX12_ENABLED

#endif // __NKENTSEU_NKRHI_NKDIRECTX12COMMANDBUFFER_H__
