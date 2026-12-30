/**
 * @file NkMetalComputeContext.h
 * @brief Le calcul (compute shaders) sur Metal.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKMETALCOMPUTECONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKMETALCOMPUTECONTEXT_H__
#if defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_IOS)
#include "NKCanvas/Compute/NkIComputeContext.h"
#include "NKCanvas/Core/NkIGraphicsContext.h"

namespace nkentseu {

	/**
	 * @brief Le calcul (compute shaders) sur Metal : tampons MTLBuffer, nuanceurs MSL compilés au vol, un encodeur
	 *        MTLComputeCommandEncoder par Dispatch. Init crée son propre MTLDevice ; InitFromGraphicsContext reprend
	 *        le device et la file d'un contexte Metal. Dispatch attend la fin du travail (waitUntilCompleted). Pas de
	 *        réels 64 bits : SupportsFloat64 rend false.
	 * @ingroup CanvasModule
	 */
	class NkMetalComputeContext final : public NkIComputeContext {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkMetalComputeContext() = default;
			/// @brief Libère le contexte de calcul.
			~NkMetalComputeContext() override;

			/// @brief Initialise le contexte de calcul d'après la description donnée ; rend vrai en cas de succès.
			bool Init(const NkContextDesc &desc);
			/// @brief Initialise le contexte de calcul à partir d'un contexte graphique existant.
			void InitFromGraphicsContext(NkIGraphicsContext *gfx);

			/// @brief Dit si le contexte est initialisé et utilisable.
			bool IsValid() const override;
			/// @brief Libère les ressources du contexte de calcul.
			void Shutdown() override;

			/// @brief Crée un tampon de calcul selon sa description.
			NkComputeBuffer CreateBuffer(const NkComputeBufferDesc &d) override;
			/// @brief Détruit un tampon de calcul.
			void DestroyBuffer(NkComputeBuffer &buf) override;
			/// @brief Copie `bytes` octets de `data` dans le tampon, à partir de `offset` ; rend vrai en cas de succès.
			bool WriteBuffer(NkComputeBuffer &buf, const void *data, uint64 bytes, uint64 offset = 0) override;
			/// @brief Copie `bytes` octets du tampon vers `out`, à partir de `offset` ; rend vrai en cas de succès.
			bool ReadBuffer(const NkComputeBuffer &buf, void *out, uint64 bytes, uint64 offset = 0) override;

			/// @brief Compile un nuanceur de calcul à partir de son texte, point d'entrée `entry`.
			NkComputeShader CreateShaderFromSource(const char *src, const char *entry = "computeMain") override;
			/// @brief Compile un nuanceur de calcul lu dans un fichier, point d'entrée `entry`.
			NkComputeShader CreateShaderFromFile(const char *path, const char *entry = "computeMain") override;
			/// @brief Détruit un nuanceur de calcul.
			void DestroyShader(NkComputeShader &s) override;

			/// @brief Crée le pipeline de calcul d'un nuanceur.
			NkComputePipeline CreatePipeline(const NkComputeShader &s) override;
			/// @brief Détruit un pipeline de calcul.
			void DestroyPipeline(NkComputePipeline &p) override;

			/// @brief Attache un tampon à l'emplacement `slot` pour les prochains lancements.
			void BindBuffer(uint32 slot, NkComputeBuffer &buf) override;
			/// @brief Choisit le pipeline des prochains lancements.
			void BindPipeline(const NkComputePipeline &p) override;
			/// @brief Lance le calcul sur gx x gy x gz groupes.
			void Dispatch(uint32 gx, uint32 gy = 1, uint32 gz = 1) override;

			/// @brief Attend la fin des calculs lancés.
			void WaitIdle() override;
			/// @brief Rend les écritures des calculs précédents visibles aux suivants.
			void MemoryBarrier() override;

			/// @brief Rend l'interface graphique de ce contexte.
			NkGraphicsApi GetApi() const override;
			/// @brief Rend la taille maximale d'un groupe de travail en X.
			uint32 GetMaxGroupSizeX() const override;
			/// @brief Rend la taille maximale d'un groupe de travail en Y.
			uint32 GetMaxGroupSizeY() const override;
			/// @brief Rend la taille maximale d'un groupe de travail en Z.
			uint32 GetMaxGroupSizeZ() const override;
			/// @brief Rend la taille de la mémoire partagée d'un groupe, en octets.
			uint64 GetSharedMemoryBytes() const override;
			/// @brief Dit si les opérations atomiques sont disponibles dans les nuanceurs.
			bool SupportsAtomics() const override;
			/// @brief Dit si les nombres à virgule de 64 bits sont disponibles.
			bool SupportsFloat64() const override;

		private:
			void *mDevice = nullptr;		  // id<MTLDevice>
			void *mQueue = nullptr;			  // id<MTLCommandQueue>
			void *mCurrentPipeline = nullptr; // id<MTLComputePipelineState>
			bool mIsValid = false;
			bool mOwnsDevice = false;

			// Buffers bindés pour le prochain dispatch [slot → MTLBuffer*]
			void *mBoundBuffers[16] = {};
			uint32 mBoundBufferCount = 0;
	};

} // namespace nkentseu

// =============================================================================
// NkMetalComputeContext.mm : Objective-C++ implementation
// =============================================================================
/*
CONTENU DE NkMetalComputeContext.mm à créer séparément :

#if defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_IOS)
#include "NkMetalComputeContext.h"
#include "../Metal/NkMetalContext.h"
#import <Metal/Metal.h>
...

void NkMetalComputeContext::InitFromGraphicsContext(NkIGraphicsContext* gfx) {
	auto* md = static_cast<NkMetalContextData*>(gfx->GetNativeContextData());
	mDevice = md->device;
	mQueue  = md->commandQueue;
	mIsValid = true;
}

NkComputeBuffer NkMetalComputeContext::CreateBuffer(const NkComputeBufferDesc& d) {
	id<MTLDevice> dev = (__bridge id<MTLDevice>)mDevice;
	MTLResourceOptions opts = d.cpuReadable
		? MTLResourceStorageModeShared
		: MTLResourceStorageModePrivate;
	id<MTLBuffer> buf = [dev newBufferWithLength:d.sizeBytes options:opts];
	if (d.initialData && d.cpuWritable)
		memcpy(buf.contents, d.initialData, d.sizeBytes);
	NkComputeBuffer out;
	out.handle = (void*)CFBridgingRetain(buf);
	out.sizeBytes = d.sizeBytes;
	out.valid = true;
	return out;
}

void NkMetalComputeContext::Dispatch(uint32 gx, uint32 gy, uint32 gz) {
	id<MTLCommandQueue> q    = (__bridge id<MTLCommandQueue>)mQueue;
	id<MTLCommandBuffer> cmdb = [q commandBuffer];
	id<MTLComputeCommandEncoder> enc = [cmdb computeCommandEncoder];
	id<MTLComputePipelineState> pso  = (__bridge id<MTLComputePipelineState>)mCurrentPipeline;
	[enc setComputePipelineState:pso];
	for (uint32 i = 0; i < mBoundBufferCount; ++i) {
		id<MTLBuffer> buf = (__bridge id<MTLBuffer>)mBoundBuffers[i];
		[enc setBuffer:buf offset:0 atIndex:i];
	}
	MTLSize tgSize = {pso.maxTotalThreadsPerThreadgroup, 1, 1};
	MTLSize grid   = {gx, gy, gz};
	[enc dispatchThreadgroups:grid threadsPerThreadgroup:tgSize];
	[enc endEncoding];
	[cmdb commit];
	[cmdb waitUntilCompleted];
}
#endif
*/

#endif // MACOS || IOS

#endif // __NKENTSEU_NKCANVAS_NKMETALCOMPUTECONTEXT_H__
