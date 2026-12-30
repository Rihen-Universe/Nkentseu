/**
 * @file NkIComputeContext.h
 * @brief L'interface des contextes de calcul (compute shaders), commune aux backends.
 * @details Interface abstraite Compute (GPGPU)
 *
 *          Deux modes d'utilisation :
 *            A) Via le contexte graphique existant (partagé device/queue) :
 *                  auto compute = NkComputeFromGraphics(graphicsCtx);
 *               → Vulkan  : compute queue dédiée si dispo, sinon graphics queue
 *               → DX11    : même device, ID3D11ComputeShader
 *               → DX12    : même device, D3D12_COMMAND_LIST_TYPE_COMPUTE
 *               → OpenGL  : même contexte, glDispatchCompute (GL 4.3+)
 *               → Metal   : même device, MTLComputeCommandEncoder
 *
 *            B) Standalone (sans rendu) :
 *                  auto compute = NkContextFactory::CreateCompute(desc);
 *               → Utile pour GPGPU pur : ML inference, simulation, physique, etc.
 *               → Pas de swapchain/surface nécessaire
 *
 *          Backends :
 *            Vulkan  ✓ queue COMPUTE_BIT dédiée
 *            DX11    ✓ CS_5_0 compute shaders
 *            DX12    ✓ CommandQueue COMPUTE
 *            OpenGL  ✓ glDispatchCompute (GL 4.3+)
 *            Metal   ✓ MTLComputeCommandEncoder
 *            Software ✓ fallback CPU (pipeline sans GPU, activable par backend software)
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKICOMPUTECONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKICOMPUTECONTEXT_H__
#include "NKCanvas/Core/NkGraphicsApi.h"
#include "NKMemory/NkUniquePtr.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && defined(MemoryBarrier)
#undef MemoryBarrier
#endif

namespace nkentseu {

	// -----------------------------------------------------------------------
	// Descripteurs
	// -----------------------------------------------------------------------
	/**
	 * @struct NkComputeBufferDesc
	 * @brief La description d'un tampon de calcul : taille en octets, lecture par le processeur (relecture), écriture
	 *        par le processeur (envoi), accès atomiques, et données initiales facultatives.
	 * @ingroup CanvasModule
	 */
	struct NkComputeBufferDesc {
			uint64 sizeBytes = 0; ///< Taille du tampon, en octets.
			bool cpuReadable = false; ///< Readback GPU→CPU
			bool cpuWritable = true;  ///< Upload CPU→GPU
			bool atomics = false;	  ///< Accès atomique (UAV / SSBO)
			const void *initialData = nullptr; ///< Données de départ, ou nul.
	};

	// Handles opaques (pas de templates pour rester compatible C linkage)
	/**
	 * @struct NkComputeBuffer
	 * @brief Un tampon de calcul : un handle opaque propre au backend, sa taille en octets, et valid (faux si la
	 *        création a échoué).
	 * @ingroup CanvasModule
	 */
	struct NkComputeBuffer {
			void *handle = nullptr; ///< Poignée du tampon dans l'interface graphique.
			uint64 sizeBytes = 0; ///< Taille du tampon, en octets.
			bool valid = false; ///< Vrai si le tampon a bien été créé.
	};

	/**
	 * @struct NkComputeShader
	 * @brief Un nuanceur de calcul : un handle opaque propre au backend, et valid.
	 * @ingroup CanvasModule
	 */
	struct NkComputeShader {
			void *handle = nullptr; ///< Poignée du nuanceur.
			bool valid = false; ///< Vrai si le nuanceur a bien été compilé.
	};

	/**
	 * @struct NkComputePipeline
	 * @brief Un pipeline de calcul (le nuanceur prêt à lancer) : un handle opaque propre au backend, et valid.
	 * @ingroup CanvasModule
	 */
	struct NkComputePipeline {
			void *handle = nullptr; ///< Poignée du pipeline.
			bool valid = false; ///< Vrai si le pipeline a bien été créé.
	};

	// -----------------------------------------------------------------------
	// NkIComputeContext
	// -----------------------------------------------------------------------
	/**
	 * @class NkIComputeContext
	 * @brief L'interface d'un contexte de calcul (GPGPU) : tampons, nuanceurs de calcul, pipelines, liaison, lancement
	 *        par groupes, synchronisation et capacités. Un contexte s'obtient autonome
	 *        (NkContextFactory::CreateCompute) ou à partir d'un contexte graphique dont il partage le périphérique
	 *        (NkContextFactory::ComputeFromGraphics). Implémentations : OpenGL, Vulkan, DirectX 11 et 12, Metal,
	 *        logiciel.
	 * @ingroup CanvasModule
	 */
	class NkIComputeContext {
		public:
			/// @brief Détruit le contexte de calcul.
			virtual ~NkIComputeContext() = default;

			// Cycle de vie
			/**
			 * @fn IsValid
			 * @brief Dit si le contexte est prêt.
			 * @return Vrai après une initialisation réussie et avant Shutdown.
			 */
			virtual bool IsValid() const = 0;
			/**
			 * @fn Shutdown
			 * @brief Libère le contexte et ce qu'il possède ; IsValid devient faux.
			 */
			virtual void Shutdown() = 0;

			// --- Buffers ---
			/**
			 * @fn CreateBuffer
			 * @brief Crée un tampon de calcul.
			 * @param desc La description du tampon.
			 * @return Le tampon ; valid est faux si la création a échoué.
			 */
			virtual NkComputeBuffer CreateBuffer(const NkComputeBufferDesc &desc) = 0;
			/**
			 * @fn DestroyBuffer
			 * @brief Libère un tampon et le remet à l'état vide.
			 * @param buf Le tampon à libérer.
			 */
			virtual void DestroyBuffer(NkComputeBuffer &buf) = 0;
			/**
			 * @fn WriteBuffer
			 * @brief Copie des données du processeur vers un tampon.
			 * @param buf Le tampon de destination.
			 * @param data Les octets à copier.
			 * @param bytes Le nombre d'octets.
			 * @param offset Le décalage dans le tampon, en octets (0 par défaut).
			 * @return Vrai si la copie est faite ; faux si le tampon n'est pas valide ou si les données sont nulles (le
			 *         contexte logiciel refuse aussi une zone qui dépasse le tampon ; OpenGL ne la vérifie pas).
			 */
			virtual bool WriteBuffer(NkComputeBuffer &buf, const void *data, uint64 bytes, uint64 offset = 0) = 0;
			/**
			 * @fn ReadBuffer
			 * @brief Copie des données d'un tampon vers le processeur (relecture).
			 * @param buf Le tampon à lire ; il doit avoir été créé lisible (cpuReadable) quand le backend l'exige.
			 * @param outData La mémoire qui reçoit les octets.
			 * @param bytes Le nombre d'octets.
			 * @param offset Le décalage dans le tampon, en octets (0 par défaut).
			 * @return Vrai si la lecture est faite.
			 */
			virtual bool ReadBuffer(const NkComputeBuffer &buf, void *outData, uint64 bytes, uint64 offset = 0) = 0;

			// --- Shaders ---
			// source : GLSL (OpenGL), HLSL (DX), MSL (Metal), chemin vers .spv (Vulkan)
			// entry  : nom du kernel (ex: "CSMain" pour HLSL, "main" pour GLSL)
			/**
			 * @fn CreateShaderFromSource
			 * @brief Compile un nuanceur de calcul à partir de sa source.
			 * @param source La source dans le langage du backend : GLSL (OpenGL), HLSL (DirectX), MSL (Metal) ; pour
			 *               Vulkan, le chemin d'un fichier .spv.
			 * @param entry Le nom de la fonction d'entrée (« main » par défaut ; « CSMain » est courant en HLSL).
			 * @return Le nuanceur ; valid est faux si la compilation a échoué.
			 */
			virtual NkComputeShader CreateShaderFromSource(const char *source, const char *entry = "main") = 0;
			/**
			 * @fn CreateShaderFromFile
			 * @brief Lit un fichier de nuanceur de calcul et le compile.
			 * @param path Le chemin du fichier.
			 * @param entry Le nom de la fonction d'entrée (« main » par défaut).
			 * @return Le nuanceur ; valid est faux si la lecture ou la compilation a échoué.
			 */
			virtual NkComputeShader CreateShaderFromFile(const char *path, const char *entry = "main") = 0;
			/**
			 * @fn DestroyShader
			 * @brief Libère un nuanceur de calcul.
			 * @param shader Le nuanceur à libérer.
			 */
			virtual void DestroyShader(NkComputeShader &shader) = 0;

			// --- Pipelines ---
			/**
			 * @fn CreatePipeline
			 * @brief Crée le pipeline d'un nuanceur.
			 * @param shader Le nuanceur compilé.
			 * @return Le pipeline ; valid est faux si la création a échoué.
			 */
			virtual NkComputePipeline CreatePipeline(const NkComputeShader &shader) = 0;
			/**
			 * @fn DestroyPipeline
			 * @brief Libère un pipeline.
			 * @param pipeline Le pipeline à libérer.
			 */
			virtual void DestroyPipeline(NkComputePipeline &pipeline) = 0;

			// --- Dispatch ---
			/**
			 * @fn BindBuffer
			 * @brief Lie un tampon à un emplacement du nuanceur, pour le prochain lancement.
			 * @param slot L'emplacement (binding) dans le nuanceur.
			 * @param buf Le tampon à lier.
			 */
			virtual void BindBuffer(uint32 slot, NkComputeBuffer &buf) = 0;
			/**
			 * @fn BindPipeline
			 * @brief Choisit le pipeline du prochain lancement.
			 * @param pipeline Le pipeline à utiliser.
			 */
			virtual void BindPipeline(const NkComputePipeline &pipeline) = 0;
			/**
			 * @fn Dispatch
			 * @brief Lance le pipeline lié sur groupX x groupY x groupZ groupes.
			 * @param groupX Le nombre de groupes en x.
			 * @param groupY Le nombre de groupes en y (1 par défaut).
			 * @param groupZ Le nombre de groupes en z (1 par défaut).
			 */
			virtual void Dispatch(uint32 groupX, uint32 groupY = 1, uint32 groupZ = 1) = 0;

			// --- Synchronisation ---
			/**
			 * @fn WaitIdle
			 * @brief Attend que le GPU ait fini tout le travail envoyé (bloquant).
			 */
			virtual void WaitIdle() = 0; // GPU idle : bloquant
			/**
			 * @fn MemoryBarrier
			 * @brief Pose une barrière mémoire entre deux lancements, pour que le second voie les écritures du premier.
			 */
			virtual void MemoryBarrier() = 0; // Barrière entre dispatches GPU→GPU

			// --- Capacités ---
			/**
			 * @fn GetApi
			 * @brief L'API du contexte.
			 * @return L'API, par exemple NK_GraphicsApi_Vulkan.
			 */
			virtual NkGraphicsApi GetApi() const = 0;
			/**
			 * @fn GetMaxGroupSizeX
			 * @brief La taille maximale d'un groupe en x.
			 * @return Le nombre maximal de fils par groupe en x.
			 */
			virtual uint32 GetMaxGroupSizeX() const = 0;
			/**
			 * @fn GetMaxGroupSizeY
			 * @brief La taille maximale d'un groupe en y.
			 * @return Le nombre maximal de fils par groupe en y.
			 */
			virtual uint32 GetMaxGroupSizeY() const = 0;
			/**
			 * @fn GetMaxGroupSizeZ
			 * @brief La taille maximale d'un groupe en z.
			 * @return Le nombre maximal de fils par groupe en z.
			 */
			virtual uint32 GetMaxGroupSizeZ() const = 0;
			/**
			 * @fn GetSharedMemoryBytes
			 * @brief La mémoire partagée d'un groupe.
			 * @return La taille de la mémoire partagée par groupe, en octets.
			 */
			virtual uint64 GetSharedMemoryBytes() const = 0;
			/**
			 * @fn SupportsAtomics
			 * @brief Dit si les opérations atomiques sont prises en charge.
			 * @return Vrai si elles le sont.
			 */
			virtual bool SupportsAtomics() const = 0;
			/**
			 * @fn SupportsFloat64
			 * @brief Dit si les flottants 64 bits sont pris en charge.
			 * @return Vrai si ils le sont.
			 */
			virtual bool SupportsFloat64() const = 0;
	};

	/**
	 * @typedef NkComputeContextPtr
	 * @brief Le pointeur unique d'un contexte de calcul, libéré par l'allocateur par défaut (celui de
	 *        NkContextFactory).
	 */
	using NkComputeContextPtr = memory::NkUniquePtr<NkIComputeContext>;

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKICOMPUTECONTEXT_H__
