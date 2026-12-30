/**
 * @file NkDX12ComputeContext.h
 * @brief Le calcul (compute shaders) sur Direct3D 12.
 * @details Compute DX12 via compute command queue
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKDX12COMPUTECONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKDX12COMPUTECONTEXT_H__
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include "NKCanvas/Compute/NkIComputeContext.h"
#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NkDirectXContextData.h"

#if defined(MemoryBarrier)
#undef MemoryBarrier
#endif

namespace nkentseu {

	/**
	 * @class NkDX12ComputeContext
	 * @brief Le calcul (compute shaders) sur Direct3D 12, branché sur l'appareil d'un contexte graphique Direct3D 12.
	 * @ingroup CanvasModule
	 */
	class NkDX12ComputeContext final : public NkIComputeContext {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkDX12ComputeContext() = default;
			/// @brief Libère le contexte de calcul.
			~NkDX12ComputeContext() override;

			/**
			 * @fn Init
			 * @brief Le contexte autonome, NON écrit : rend toujours faux (journal « Standalone: use
			 *        InitFromGraphicsContext »).
			 * @param desc Ignoré.
			 * @return Toujours faux ; passer par InitFromGraphicsContext.
			 */
			bool Init(const NkContextDesc &desc);
			/**
			 * @fn InitFromGraphicsContext
			 * @brief Emprunte l'appareil du contexte graphique et sa file de calcul (ou, à défaut, sa file directe),
			 *        puis crée un allocateur, une liste de commandes de calcul et une fence. Ne fait rien si gfx est
			 *        nul ou invalide.
			 * @param gfx Un contexte graphique Direct3D 12 valide.
			 */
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
			NkComputeShader CreateShaderFromSource(const char *src, const char *entry = "CSMain") override;
			/// @brief Compile un nuanceur de calcul lu dans un fichier, point d'entrée `entry`.
			NkComputeShader CreateShaderFromFile(const char *path, const char *entry = "CSMain") override;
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
			ComPtr<ID3D12Device5> mDevice;
			ComPtr<ID3D12CommandQueue> mComputeQueue;
			ComPtr<ID3D12CommandAllocator> mAllocator;
			ComPtr<ID3D12GraphicsCommandList4> mCmdList;
			ComPtr<ID3D12Fence> mFence;
			ComPtr<ID3D12RootSignature> mRootSignature;
			HANDLE mFenceEvent = nullptr;
			uint64 mFenceValue = 0;
			bool mIsValid = false;
			bool mOwnsDevice = false;
	};

} // namespace nkentseu
#endif

#endif // __NKENTSEU_NKCANVAS_NKDX12COMPUTECONTEXT_H__
