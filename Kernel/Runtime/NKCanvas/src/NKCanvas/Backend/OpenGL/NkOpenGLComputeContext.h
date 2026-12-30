/**
 * @file NkOpenGLComputeContext.h
 * @brief Le calcul (compute shaders) sur OpenGL.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKOPENGLCOMPUTECONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKOPENGLCOMPUTECONTEXT_H__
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

			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkOpenGLComputeContext() = default;
			/// @brief Libère le contexte de calcul.
			~NkOpenGLComputeContext() override;

			// Standalone (crée un contexte GL headless sans fenêtre : optionnel)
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
			NkComputeShader CreateShaderFromSource(const char *src, const char *entry = "main") override;
			/// @brief Compile un nuanceur de calcul lu dans un fichier, point d'entrée `entry`.
			NkComputeShader CreateShaderFromFile(const char *path, const char *entry = "main") override;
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
			struct Functions;
			Functions *mFns = nullptr;
			bool mIsValid = false;
			bool mOwnsContext = false; // true si contexte standalone
			uint32 mCurrentProgram = 0;
			NkGraphicsApi mApi = NkGraphicsApi::NK_GraphicsApi_OpenGL;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKOPENGLCOMPUTECONTEXT_H__
