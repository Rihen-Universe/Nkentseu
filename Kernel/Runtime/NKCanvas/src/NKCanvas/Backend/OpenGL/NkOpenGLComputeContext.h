// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKOPENGLCOMPUTECONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKOPENGLCOMPUTECONTEXT_H__
/**
 * @file NkOpenGLComputeContext.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le calcul (compute shaders) sur OpenGL.
 * @ingroup CanvasModule
 */
// =============================================================================
// NkOpenGLComputeContext.h — Compute via OpenGL Compute Shaders (GL 4.3+)
// =============================================================================
#include "NKCanvas/Compute/NkIComputeContext.h"
#include "NKCanvas/Core/NkIGraphicsContext.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && defined(MemoryBarrier)
#undef MemoryBarrier
#endif

namespace nkentseu {

	/**
	 * @class NkOpenGLComputeContext
	 * @brief Le calcul (compute shaders) sur OpenGL, dans le contexte GL courant d'un contexte graphique.
	 * @ingroup CanvasModule
	 */
	class NkOpenGLComputeContext final : public NkIComputeContext {
		public:
			/**
			 * @typedef ProcAddressLoader
			 * @brief Une fonction qui rend l'adresse d'un point d'entrée OpenGL d'après son nom.
			 */
			using ProcAddressLoader = void *(*)(const char *);

			NkOpenGLComputeContext() = default;
			~NkOpenGLComputeContext() override;

			// Standalone (crée un contexte GL headless sans fenêtre — optionnel)
			/**
			 * @fn Init
			 * @brief Le contexte autonome (sans fenêtre), NON écrit : rend toujours faux et laisse le contexte
			 *        invalide.
			 * @param desc Ignoré.
			 * @return Toujours faux ; passer par InitFromGraphicsContext.
			 */
			bool Init(const NkContextDesc &desc);

			// Depuis contexte graphique existant (partage le contexte GL courant)
			/**
			 * @fn InitFromGraphicsContext
			 * @brief Se branche sur le contexte GL courant d'un contexte graphique, sans le posséder. Avec NK_NO_GLAD2,
			 *        charge d'abord les points d'entrée par le chargeur du contexte, et reste invalide si cela échoue.
			 *        Ne fait rien si gfx est nul ou invalide.
			 * @param gfx Un contexte graphique OpenGL valide.
			 */
			void InitFromGraphicsContext(NkIGraphicsContext *gfx);
			/**
			 * @fn SetProcAddressLoader
			 * @brief Charge les points d'entrée OpenGL du calcul par ce chargeur. Sans NK_NO_GLAD2 (glad charge déjà
			 *        tout), ne fait rien et rend vrai.
			 * @param loader Le chargeur ; nul, l'appel échoue (avec NK_NO_GLAD2).
			 * @return Vrai si les points d'entrée nécessaires sont chargés, ou sans NK_NO_GLAD2 ; faux sinon.
			 */
			bool SetProcAddressLoader(ProcAddressLoader loader);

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
			struct Functions;
			Functions *mFns = nullptr;
			bool mIsValid = false;
			bool mOwnsContext = false; // true si contexte standalone
			uint32 mCurrentProgram = 0;
			NkGraphicsApi mApi = NkGraphicsApi::NK_GraphicsApi_OpenGL;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKOPENGLCOMPUTECONTEXT_H__
