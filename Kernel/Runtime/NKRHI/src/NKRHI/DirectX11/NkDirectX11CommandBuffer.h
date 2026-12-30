// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKDIRECTX11COMMANDBUFFER_H__
#define __NKENTSEU_NKRHI_NKDIRECTX11COMMANDBUFFER_H__
// =============================================================================
// NkDirectX11CommandBuffer.h — Deferred Context DX11
// Utilise un ID3D11DeviceContext différé pour l'enregistrement,
// puis ExecuteCommandList sur le contexte immédiat lors du Submit.
// =============================================================================
/**
 * @file NkDirectX11CommandBuffer.h
 * @brief Le tampon de commandes DirectX 11 : enregistre dans un contexte différé, rejoue au Submit.
 * @note Créé par NkDirectX11Device::CreateCommandBuffer. Défaut connu : l'en-tête inclut <vector> et
 *       <functional>.
 * @ingroup RHIModule
 */
#include "NKRHI/Commands/NkICommandBuffer.h"
#ifdef NK_RHI_DX11_ENABLED
#include <d3d11_1.h>
#include <vector>
#include <functional>

namespace nkentseu {

	class NkDirectX11Device;

	/**
	 * @class NkDirectX11CommandBuffer
	 * @brief Un NkICommandBuffer sur un ID3D11DeviceContext différé ; End en tire une liste de commandes.
	 * @note Un fil par tampon pendant l'enregistrement. Les relectures texture vers tampon sont faites
	 *       à Execute, après la liste de commandes.
	 */
	class NkDirectX11CommandBuffer final : public NkICommandBuffer {
		public:
			NkDirectX11CommandBuffer(NkDirectX11Device *dev, NkCommandBufferType type);
			~NkDirectX11CommandBuffer() override;

			bool Begin() override;
			void End() override;
			void Reset() override;

			bool IsValid() const override {
				return mDeferred != nullptr;
			}

			NkCommandBufferType GetType() const override {
				return mType;
			}

			/**
			 * @fn Execute
			 * @brief Rejoue la liste enregistrée sur le contexte immédiat, puis copie les relectures en attente
			 *        dans leurs tampons ; appelé par NkDirectX11Device::Submit.
			 * @param dev Le périphérique propriétaire.
			 * @note Ne fait rien sans liste (End pas appelé). La taille d'un pixel relu vient du format.
			 */
			void Execute(NkDirectX11Device *dev);

			bool BeginRenderPass(NkRenderPassHandle rp, NkFramebufferHandle fb, const NkRect2D &area) override;

			void EndRenderPass() override {
			}

			void SetViewport(const NkViewport &vp) override;
			void SetViewports(const NkViewport *vps, uint32 n) override;
			void SetScissor(const NkRect2D &r) override;
			void SetScissors(const NkRect2D *r, uint32 n) override;

			// SetClearColor/Depth = un clear est DEMANDÉ pour la prochaine passe (loadOp
			// CLEAR). BeginRenderPass ne clear QUE si demandé, puis remet le flag à false.
			// Avant : BeginRenderPass clearait INCONDITIONNELLEMENT → une passe LOAD
			// (ex. Overlay2D sur le swapchain) effaçait l'image déjà composée → écran noir.
			void SetClearColor(float r, float g, float b, float a = 1.f) override {
				mClearColor[0] = r;
				mClearColor[1] = g;
				mClearColor[2] = b;
				mClearColor[3] = a;
				mPendingClearColor = true;
			}

			void SetClearDepth(float depth = 1.f, uint32 stencil = 0) override {
				mClearDepth = depth;
				mClearStencil = stencil;
				mPendingClearDepth = true;
			}

			void BindGraphicsPipeline(NkPipelineHandle p) override;
			void BindComputePipeline(NkPipelineHandle p) override;
			void BindDescriptorSet(NkDescSetHandle set, uint32 idx, uint32 *off, uint32 cnt) override;
			void PushConstants(NkShaderStage stages, uint32 offset, uint32 size, const void *data) override;

			void UpdateBuffer(NkBufferHandle, uint64, uint64, const void *) override {
			} // TODO: ID3D11DeviceContext::UpdateSubresource

			/// @brief (02/12/2026) Remplit les mots de 32 bits de [offset, offset + size) avec `value` (le
			/// contrat de Vulkan, vkCmdFillBuffer : multiples de 4 ; size = UINT64_MAX : jusqu'a la fin). Un tampon de
			/// stockage seulement (vue RAW). Un refus est ecrit dans le journal et ne touche a rien.
			/// @param buffer Le tampon a remplir.
			/// @param value La valeur de chaque mot.
			/// @param offset Le premier octet (multiple de 4).
			/// @param size Le nombre d'octets (multiple de 4), ou UINT64_MAX.
			void ClearBuffer(NkBufferHandle buffer, uint32 value, uint64 offset, uint64 size) override;

			void BindVertexBuffer(uint32 b, NkBufferHandle buf, uint64 off) override;
			void BindVertexBuffers(uint32 first, const NkBufferHandle *bufs, const uint64 *offs, uint32 n) override;
			void BindIndexBuffer(NkBufferHandle buf, NkIndexFormat fmt, uint64 off) override;
			// *Impl : les publiques comptent dans NkICommandBuffer (patron NVI).
			void DrawImpl(uint32 v, uint32 i, uint32 fv, uint32 fi) override;
			void DrawIndexedImpl(uint32 idx, uint32 inst, uint32 fi, int32 vo, uint32 fInst) override;
			void DrawIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;
			void DrawIndexedIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) override;
			void Dispatch(uint32 gx, uint32 gy, uint32 gz) override;
			void DispatchIndirect(NkBufferHandle buf, uint64 off) override;
			void CopyBuffer(NkBufferHandle s, NkBufferHandle d, const NkBufferCopyRegion &r) override;

			void CopyBufferToTexture(NkBufferHandle, NkTextureHandle, const NkBufferTextureCopyRegion &) override {
			}

			// DX11 n'a pas de copie GPU texture→buffer : on copie la texture vers une staging texture
			// (deferred), puis on transfère les pixels dans le buffer readback au moment du Execute.
			void CopyTextureToBuffer(NkTextureHandle src, NkBufferHandle dst,
									 const NkBufferTextureCopyRegion &r) override;

			void CopyTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r) override;

			void BlitTexture(NkTextureHandle, NkTextureHandle, const NkTextureCopyRegion &, NkFilter) override {
			}

			void Barrier(const NkBufferBarrier *, uint32, const NkTextureBarrier *, uint32) override {
			} // DX11 implicite

			void GenerateMipmaps(NkTextureHandle, NkFilter) override;
			void BeginDebugGroup(const char *name, float, float, float) override;
			void EndDebugGroup() override;
			void InsertDebugLabel(const char *name) override;
			void WriteTimestamp(
				uint32 idx) override; ///< (15/12/2026, A3) le chrono GPU (NkDirectX11Device::Dx11ChronoEcrire)

		private:
			NkDirectX11Device *mDev = nullptr;
			ID3D11DeviceContext1 *mDeferred = nullptr;
			ID3D11CommandList *mCmdList = nullptr;
			NkCommandBufferType mType;

			// Readbacks texture→buffer en attente (traités à Execute, après ExecuteCommandList).
			struct NkPendingReadback {
					ID3D11Texture2D *staging = nullptr;
					uint64 bufId = 0;
					uint32 width = 0, height = 0;
			};

			std::vector<NkPendingReadback> mPendingReadbacks;
			// Un pipeline COMPUTE est-il lié ? -> un storage buffer se binde en UAV
			// (compute) et NON en SRV (graphics). Éviter le double-bind SRV+UAV d'une
			// même ressource (interdit en D3D11 -> débind intermittent = résultats flaky).
			bool mComputeBound = false;
			UINT mVertexStrides[D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT] = {};
			float mClearColor[4] = {0.f, 0.f, 0.f, 1.f};
			float mClearDepth = 1.f;
			uint32 mClearStencil = 0;
			bool mPendingClearColor = false; // un clear couleur a été demandé (loadOp CLEAR)
			bool mPendingClearDepth = false;
			uint8 mPushCpu[256] = {}; // shadow CPU des push constants (uploadé en b13)
			// Les vues RAW des effacements (ClearBuffer) de l'enregistrement : la liste differee les lit a son
			// execution ; rendues au prochain Begin ou Reset, ou a la destruction. Pleine : ClearBuffer refuse
			// (journal).
			static constexpr uint32 kMaxClearViews = 32;
			ID3D11UnorderedAccessView *mClearViews[kMaxClearViews] = {};
			uint32 mClearViewCount = 0;
			void ReleaseClearViews();
	};

} // namespace nkentseu
#endif

#endif // __NKENTSEU_NKRHI_NKDIRECTX11COMMANDBUFFER_H__
