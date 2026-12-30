/**
 * @file NkVulkanComputeContext.h
 * @brief Le calcul (compute shaders) sur Vulkan.
 * @details Vulkan compute queue wrapper
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKVULKANCOMPUTECONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKVULKANCOMPUTECONTEXT_H__
#include "NKCanvas/Compute/NkIComputeContext.h"
#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NkVulkanContextData.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && defined(MemoryBarrier)
#undef MemoryBarrier
#endif

namespace nkentseu {

#if NKENTSEU_HAS_VULKAN_HEADERS
	/**
	 * @struct NkVulkanComputeData
	 * @brief Les objets Vulkan d'un contexte de calcul : appareil (emprunté au contexte graphique), file, pool et
	 *        tampon de commandes, fence. ownsDevice est faux : l'appareil n'est jamais détruit ici.
	 * @ingroup CanvasModule
	 */
	struct NkVulkanComputeData {
			VkDevice device = VK_NULL_HANDLE; ///< périphérique logique
			VkPhysicalDevice physicalDevice = VK_NULL_HANDLE; ///< périphérique physique
			VkQueue computeQueue = VK_NULL_HANDLE; ///< file de calcul
			VkCommandPool commandPool = VK_NULL_HANDLE; ///< réserve des tampons de commandes
			VkCommandBuffer commandBuffer = VK_NULL_HANDLE; ///< tampon de commandes des lancements
			VkFence fence = VK_NULL_HANDLE; ///< barrière qui signale la fin des calculs
			uint32 computeFamily = UINT32_MAX; ///< indice de la famille de la file de calcul
			bool ownsDevice = false; ///< true for standalone context
	};
#endif

	/**
	 * @class NkVulkanComputeContext
	 * @brief Le calcul (compute shaders) sur Vulkan, branché sur l'appareil d'un contexte graphique Vulkan.
	 * @ingroup CanvasModule
	 */
	class NkVulkanComputeContext final : public NkIComputeContext {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkVulkanComputeContext() = default;
			/// @brief Libère le contexte de calcul.
			~NkVulkanComputeContext() override;

			/**
			 * @fn Init
			 * @brief Le contexte autonome, NON écrit : rend toujours faux (journal « Standalone Vulkan compute not yet
			 *        implemented »).
			 * @param desc Ignoré.
			 * @return Toujours faux ; passer par InitFromGraphicsContext.
			 */
			bool Init(const NkContextDesc &desc);
			/**
			 * @fn InitFromGraphicsContext
			 * @brief Emprunte l'appareil du contexte graphique, sa file de calcul (ou, à défaut, sa file graphique), et
			 *        crée un pool de commandes dédié. Ne fait rien si gfx est nul ou invalide.
			 * @param gfx Un contexte graphique Vulkan valide.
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
#if NKENTSEU_HAS_VULKAN_HEADERS
			bool FindMemoryType(uint32 filter, VkMemoryPropertyFlags props, uint32 &out);
			bool CreateBufferInternal(uint64 size, VkBufferUsageFlags usage, VkMemoryPropertyFlags memProps,
									   VkBuffer &buf, VkDeviceMemory &mem);

			NkVulkanComputeData mData;
			VkPipeline mCurrentPipeline = VK_NULL_HANDLE;

			// Simplified descriptor resources (single set, storage buffer bindings).
			VkDescriptorPool mDescPool = VK_NULL_HANDLE;
			VkDescriptorSetLayout mSetLayout = VK_NULL_HANDLE;
			VkDescriptorSet mDescSet = VK_NULL_HANDLE;
			VkPipelineLayout mPipeLayout = VK_NULL_HANDLE;
#endif

			bool mIsValid = false;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKVULKANCOMPUTECONTEXT_H__
