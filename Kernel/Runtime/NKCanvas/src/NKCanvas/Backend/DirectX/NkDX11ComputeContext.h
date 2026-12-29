// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKDX11COMPUTECONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKDX11COMPUTECONTEXT_H__
/**
 * @file NkDX11ComputeContext.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le calcul (compute shaders) sur Direct3D 11.
 * @ingroup CanvasModule
 */
// =============================================================================
// NkDX11ComputeContext.h — Compute DX11 via ID3D11ComputeShader (CS_5_0)
// =============================================================================
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include "NKCanvas/Compute/NkIComputeContext.h"
#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NkDirectXContextData.h"

#if defined(MemoryBarrier)
#undef MemoryBarrier
#endif

namespace nkentseu {

	/**
	 * @class NkDX11ComputeContext
	 * @brief Le calcul (compute shaders) sur Direct3D 11, par l'appareil et le contexte immédiat d'un contexte
	 *        graphique Direct3D 11.
	 * @ingroup CanvasModule
	 */
	class NkDX11ComputeContext final : public NkIComputeContext {
		public:
			NkDX11ComputeContext() = default;
			~NkDX11ComputeContext() override;

			/**
			 * @fn Init
			 * @brief Le contexte autonome, NON écrit : rend toujours faux (journal « Standalone DX11 compute: use
			 *        InitFromGraphicsContext »).
			 * @param desc Ignoré.
			 * @return Toujours faux ; passer par InitFromGraphicsContext.
			 */
			bool Init(const NkContextDesc &desc);
			/**
			 * @fn InitFromGraphicsContext
			 * @brief Reprend l'appareil et le contexte immédiat du contexte graphique. Ne fait rien si gfx est nul ou
			 *        invalide.
			 * @param gfx Un contexte graphique Direct3D 11 valide.
			 */
			void InitFromGraphicsContext(NkIGraphicsContext *gfx);

			bool IsValid() const override;
			void Shutdown() override;

			NkComputeBuffer CreateBuffer(const NkComputeBufferDesc &d) override;
			void DestroyBuffer(NkComputeBuffer &buf) override;
			bool WriteBuffer(NkComputeBuffer &buf, const void *data, uint64 bytes, uint64 offset = 0) override;
			bool ReadBuffer(const NkComputeBuffer &buf, void *out, uint64 bytes, uint64 offset = 0) override;

			NkComputeShader CreateShaderFromSource(const char *src, const char *entry = "CSMain") override;
			NkComputeShader CreateShaderFromFile(const char *path, const char *entry = "CSMain") override;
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
			ComPtr<ID3D11Device1> mDevice;
			ComPtr<ID3D11DeviceContext1> mContext;
			bool mIsValid = false;
			bool mOwnsDevice = false;
	};

} // namespace nkentseu
#endif // WINDOWS

#endif // __NKENTSEU_NKCANVAS_NKDX11COMPUTECONTEXT_H__
