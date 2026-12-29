// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKSOFTWARECOMPUTECONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKSOFTWARECOMPUTECONTEXT_H__
/**
 * @file NkSoftwareComputeContext.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le calcul exécuté sur le processeur, de repli quand aucune carte n'est disponible.
 * @ingroup CanvasModule
 */
// =============================================================================
// NkSoftwareComputeContext.h — Compute fallback CPU (software backend)
// =============================================================================
#include "NKCanvas/Compute/NkIComputeContext.h"
#include "NKCanvas/Core/NkIGraphicsContext.h"

// windows.h definit une macro MemoryBarrier qui casse la methode virtuelle homonyme
// (meme garde que NkSoftwareComputeContext.cpp / NkVulkanComputeContext.h / NkIComputeContext.h).
#if defined(NKENTSEU_PLATFORM_WINDOWS) && defined(MemoryBarrier)
#undef MemoryBarrier
#endif

namespace nkentseu {

	/**
	 * @class NkSoftwareComputeContext
	 * @brief Le calcul exécuté sur le processeur, de repli quand aucune carte n'est disponible.
	 * @ingroup CanvasModule
	 */
	class NkSoftwareComputeContext final : public NkIComputeContext {
		public:
			NkSoftwareComputeContext() = default;
			~NkSoftwareComputeContext() override;

			/**
			 * @fn Init
			 * @brief Le contexte autonome : toujours valide (repli CPU), sans fenêtre ni contexte graphique.
			 * @param desc Ignoré.
			 * @return Toujours vrai.
			 */
			bool Init(const NkContextDesc &desc);
			/**
			 * @fn InitFromGraphicsContext
			 * @brief Se branche sur un contexte graphique logiciel ; devient invalide (journal d'erreur) si gfx est
			 *        nul, invalide ou d'une autre API.
			 * @param gfx Un contexte graphique NK_GraphicsApi_Software valide.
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
			struct BufferHandle;
			struct ShaderHandle;
			struct PipelineHandle;

			bool mIsValid = false;
			void *mCurrentPipeline = nullptr;
			void *mBoundBuffers[16] = {};
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKSOFTWARECOMPUTECONTEXT_H__
