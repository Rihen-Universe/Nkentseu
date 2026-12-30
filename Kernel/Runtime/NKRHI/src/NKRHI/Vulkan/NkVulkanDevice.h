// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKVULKANDEVICE_H__
#define __NKENTSEU_NKRHI_NKVULKANDEVICE_H__
// =============================================================================
// NkRHI_Device_VK.h : Backend Vulkan du NkIDevice
// Vulkan 1.2+ avec KHR_dynamic_rendering optionnel
// =============================================================================
/**
 * @file NkVulkanDevice.h
 * @brief Le dorsal Vulkan de NkIDevice : objets Vulkan derrière les poignées, variantes MSAA, liaisons orphelines.
 * @note Compilé seulement avec NK_RHI_VK_ENABLED. On ne crée pas ce périphérique à la main :
 *       NkDeviceFactory::CreateForApi(NK_GraphicsApi_Vulkan, init). Les méthodes publiques hors de NkIDevice servent
 *       à NkVulkanCommandBuffer (accès interne), à l'XR et aux bancs ; elles ne sont pas une API stable.
 *       Cet en-tête inclut encore <string> (NkVkShader::Stage::entryPoint) : défaut connu de la règle sans std.
 * @ingroup RHIModule
 */
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Associative/NkUnorderedMap.h"
#include "NKThreading/NkMutex.h"
#include "NKCore/NkAtomic.h"
#include <string>

#include "NKPlatform/NkPlatformDetect.h"

#ifdef NK_RHI_VK_ENABLED
#include <vulkan/vulkan.h>
#endif

#ifdef VK_USE_PLATFORM_ANDROID_KHR
#ifdef NKENTSEU_PLATFORM_ANDROID
#include <vulkan/vulkan_android.h>
#include <android/native_window.h>
#endif
#endif

#if defined(NKENTSEU_PLATFORM_HARMONYOS)
#if __has_include(<vulkan/vulkan_ohos.h>)
#include <vulkan/vulkan_ohos.h>
#define NK_VK_OHOS_SURFACE_AVAILABLE 1
#else
#define NK_VK_OHOS_SURFACE_AVAILABLE 0
#endif
#if __has_include(<native_window/external_window.h>)
#include <native_window/external_window.h>
#else
struct OHNativeWindow; // forward declaration
#endif
#endif

namespace nkentseu {

#ifdef NK_RHI_VK_ENABLED

	class NkVulkanCommandBuffer;

	/**
	 * @struct NkVkAllocation
	 * @brief Une allocation de mémoire Vulkan : le bloc, le décalage, la taille, et l'adresse projetée s'il y en a une.
	 */
	struct NkVkAllocation {
			VkDeviceMemory memory = VK_NULL_HANDLE; ///< bloc de mémoire de la carte
			VkDeviceSize offset = 0; ///< décalage dans le bloc, en octets
			VkDeviceSize size = 0; ///< taille allouée, en octets
			void *mapped = nullptr; ///< adresse si la mémoire reste projetée ; nullptr sinon
	};

	/**
	 * @struct NkVkBuffer
	 * @brief Un tampon Vulkan tenu par le périphérique (derrière un NkBufferHandle), avec son état suivi.
	 */
	struct NkVkBuffer {
			VkBuffer buffer = VK_NULL_HANDLE; ///< tampon natif
			NkVkAllocation alloc; ///< mémoire de l'objet
			NkBufferDesc desc; ///< description donnée à la création
			NkResourceState state = NkResourceState::NK_ResourceState_Common; ///< état courant de la ressource
	};

	/**
	 * @struct NkVkTexture
	 * @brief Une texture Vulkan tenue par le périphérique : image, vue, mémoire, disposition suivie.
	 * @note `isSwapchain` marque les images de la chaîne de présentation, dont la mémoire appartient à la chaîne.
	 */
	struct NkVkTexture {
			VkImage image = VK_NULL_HANDLE; ///< image native
			VkImageView view = VK_NULL_HANDLE; ///< vue de l'image
			NkVkAllocation alloc; ///< mémoire de l'objet
			NkTextureDesc desc; ///< description donnée à la création
			VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED; ///< disposition courante de l'image
			bool isSwapchain = false; ///< vrai : image de la chaîne de présentation, que le device ne détruit pas
	};

	/**
	 * @struct NkVkSampler
	 * @brief Un échantillonneur Vulkan tenu par le périphérique.
	 */
	struct NkVkSampler {
			VkSampler sampler = VK_NULL_HANDLE; ///< échantillonneur natif
	};

	/**
	 * @struct NkVkShader
	 * @brief Un nuanceur Vulkan : un module SPIR-V par étage.
	 */
	struct NkVkShader {
			/**
			 * @struct Stage
			 * @brief Un étage : son module, son type, et le nom de son point d'entrée (« main » par défaut).
			 */
			struct Stage {
					VkShaderModule module = VK_NULL_HANDLE; ///< module du nuanceur
					VkShaderStageFlagBits stage{}; ///< étage du module
					std::string entryPoint = "main"; ///< nom du point d'entrée
			};

			NkVector<Stage> stages; ///< les étages du nuanceur
	};

	/**
	 * @struct NkVkPipeline
	 * @brief Un pipeline Vulkan : pipeline, disposition, et variantes à d'autres nombres d'échantillons.
	 * @note Les variantes MSAA sont créées à la demande (PipelineSampleVariant) et rangées dans `variantes`.
	 */
	struct NkVkPipeline {
			VkPipeline pipeline = VK_NULL_HANDLE; ///< pipeline natif
			VkPipelineLayout layout = VK_NULL_HANDLE; ///< disposition du pipeline
			VkDescriptorSetLayout descLayout = VK_NULL_HANDLE; ///< disposition des descripteurs du pipeline
			bool isCompute = false; ///< vrai : pipeline (ou nuanceur) de calcul
			// (12/11/2026, MSAA) le nombre d'echantillons du pipeline et sa description : lie dans une passe
			// d'un autre nombre d'echantillons (la passe Geometry en MSAA), le dorsal en cree une VARIANTE a ce
			// nombre et a cette passe (le nombre d'echantillons fait partie de la compatibilite Vulkan) ;
			// variantes[0..2] : 2, 4, 8 echantillons ; [3] : 1 (un pipeline MS lie dans une passe 1x)
			uint32 samples = 1; ///< échantillons par pixel du pipeline de base
			NkGraphicsPipelineDesc desc; ///< description donnée à la création, gardée pour bâtir les variantes
			/// @brief identifiants des variantes : [0..2] pour 2, 4 et 8 échantillons, [3] pour 1
			uint64 variants[4] = {0, 0, 0, 0};
	};

	/**
	 * @struct NkVkRenderPass
	 * @brief Une passe de rendu Vulkan et la description qui l'a créée.
	 */
	struct NkVkRenderPass {
			VkRenderPass renderPass = VK_NULL_HANDLE; ///< passe de rendu native
			NkRenderPassDesc desc; ///< description donnée à la création
	};

	/**
	 * @struct NkVkFramebuffer
	 * @brief Un framebuffer Vulkan, sa passe, et les textures de ses vues.
	 * @note Une cible détruite le rend ORPHELIN : la passe est alors refusée (NkOrphanBindings.h).
	 */
	struct NkVkFramebuffer {
			VkFramebuffer framebuffer = VK_NULL_HANDLE; ///< cible de rendu native
			uint32 w = 0, h = 0; ///< taille, en pixels
			VkRenderPass renderPass = VK_NULL_HANDLE; ///< RP utilise pour creer ce fb (fallback BeginRenderPass)
			NkRenderPassHandle renderPassHandle{};	  ///< Handle public du meme RP (pour GetFramebufferRenderPass)
			uint32 colorCount = 0;					  ///< # color attachments du RP associe
			bool hasDepth = false;					  ///< RP a-t-il un depth attachment
			/// @brief (02/12/2026) les textures des vues du VkFramebuffer, et la verification (NkOrphanBindings.h) :
			/// une cible detruite rend le framebuffer ORPHELIN, et la passe est refusee.
			uint64 texIds[9] = {};
			uint32 nTex = 0; ///< nombre de textures que la cible référence
			uint64 generation = 0; ///< génération du device à la dernière vérification des ressources liées
			bool orphan = false; ///< vrai : une ressource liée a été détruite, l'objet est refusé
	};

	/**
	 * @struct NkVkDescSetLayout
	 * @brief Une disposition de jeu de descripteurs Vulkan et sa description.
	 */
	struct NkVkDescSetLayout {
			VkDescriptorSetLayout layout = VK_NULL_HANDLE; ///< disposition native
			NkDescriptorSetLayoutDesc desc; ///< description donnée à la création
	};

	/**
	 * @struct NkVkDescSet
	 * @brief Un jeu de descripteurs Vulkan, la réserve qui l'a donné, et ce qu'il lie (pour les liaisons orphelines).
	 * @note Au-delà de kMaxLinks éléments liés, les suivants ne sont pas suivis : limite connue.
	 */
	struct NkVkDescSet {
			VkDescriptorSet set = VK_NULL_HANDLE; ///< jeu de descripteurs natif
			uint64 layoutId = 0; ///< identifiant de la disposition du jeu
			VkDescriptorPool pool = VK_NULL_HANDLE; ///< (21/12/2026) le pool qui l'a donne : c'est a lui qu'on le rend

			// (02/12/2026) ce que le jeu lie, par identifiant (cle = liaison | element << 16) : quand une
			// texture, un tampon ou un echantillonneur est detruit, la generation du dispositif monte, et le jeu est
			// reverifie a sa prochaine liaison ; ORPHELIN, il est refuse (NkOrphanBindings.h). Au-dela de kMaxLinks
			// elements (un tableau sans liaison fixe), les suivants ne sont pas suivis : limite connue.
			/**
			 * @struct Lien
			 * @brief Une liaison suivie : la clé (liaison | élément << 16) et l'identifiant de la ressource liée.
			 */
			struct Link {
					uint32 key = 0; ///< clé du lien : liaison | élément << 16
					uint64 texId = 0; ///< identifiant de la texture liée ; 0 : aucune
					uint64 bufId = 0; ///< identifiant du tampon lié ; 0 : aucun
					uint64 sampId = 0; ///< identifiant de l'échantillonneur lié ; 0 : aucun
			};

			/// @brief Nombre maximal de liens suivis par jeu.
			static constexpr uint32 kMaxLinks = 48;
			/// @brief Nombre maximal de liens suivis par jeu.
			Link links[kMaxLinks];
			uint32 nLinks = 0; ///< nombre de liens utilisés
			uint64 generation = 0; ///< génération du device à la dernière vérification des ressources liées
			bool orphan = false; ///< vrai : une ressource liée a été détruite, l'objet est refusé
	};

	/**
	 * @struct NkVkFenceObj
	 * @brief Une barrière Vulkan derrière un NkFenceHandle.
	 */
	struct NkVkFenceObj {
			VkFence fence = VK_NULL_HANDLE; ///< barrière native
	};

	/**
	 * @struct NkVkFrameData
	 * @brief Ce qui appartient à une image en vol : réserve et tampon de commandes, barrière, deux sémaphores.
	 */
	struct NkVkFrameData {
			VkCommandPool cmdPool = VK_NULL_HANDLE; ///< réserve de commandes de l'image
			VkCommandBuffer cmdBuffer = VK_NULL_HANDLE; ///< tampon de commandes de l'image
			VkFence inFlightFence = VK_NULL_HANDLE; ///< barrière signalée quand la carte a fini l'image
			/// @brief sémaphore signalé quand l'image de présentation est acquise
			VkSemaphore imageAvailable = VK_NULL_HANDLE;
			VkSemaphore renderFinished = VK_NULL_HANDLE; ///< sémaphore signalé quand le rendu est fini
			bool inUse = false; ///< vrai pendant que l'image est en cours
	};

	/**
	 * @class NkVulkanDevice
	 * @brief Le périphérique Vulkan : l'implantation de NkIDevice sur Vulkan 1.2 et plus.
	 * @note Fil : les créations et destructions prennent le verrou du périphérique ; l'enregistrement passe par
	 *       NkVulkanCommandBuffer. MAX_FRAMES images en vol. Créé par NkDeviceFactory.
	 */
	class NkVulkanDevice final : public NkIDevice {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkVulkanDevice() = default;
			/// @brief Détruit le device (dorsal Vulkan).
			~NkVulkanDevice() override;

			/// @brief Initialise le périphérique à partir d'un bloc d'initialisation commun à tous les dorsaux (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::Initialize
			bool Initialize(const NkDeviceInitInfo &init) override;
			/// @brief Libère toutes les ressources du périphérique ; il n'est plus utilisable ensuite (dorsal Vulkan).
			/// @copydetails NkIDevice::Shutdown
			void Shutdown() override;

			/// @brief Dit si le périphérique est initialisé et utilisable (dorsal Vulkan).
			/// @copydetails NkIDevice::IsValid
			bool IsValid() const override {
				return mIsValid;
			}

			/// @brief Donne l'API graphique du dorsal (dorsal Vulkan).
			/// @copydetails NkIDevice::GetApi
			NkGraphicsApi GetApi() const override {
				return NkGraphicsApi::NK_GraphicsApi_Vulkan;
			}

			/// @brief Dit si la chaîne d'échange encode elle-même le gamma sRGB à la présentation (dorsal Vulkan).
			/// @copydetails NkIDevice::IsSwapchainSrgb
			bool IsSwapchainSrgb() const override {
				return NkSwapchainFormatIsSrgb(mInit.context.swapchainFormat);
			}

			/// @brief Donne les capacités du périphérique (dorsal Vulkan).
			/// @copydetails NkIDevice::GetCaps
			const NkDeviceCaps &GetCaps() const override {
				return mCaps;
			}

			/// @brief Crée un tampon GPU (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateBuffer
			NkBufferHandle CreateBuffer(const NkBufferDesc &d) override;
			/// @brief Détruit un tampon (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyBuffer
			void DestroyBuffer(NkBufferHandle &h) override;
			/// @brief Copie des octets du CPU dans un tampon et attend la fin de la copie (dorsal Vulkan).
			/// @copydetails NkIDevice::WriteBuffer
			bool WriteBuffer(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) override;
			/// @brief Copie des octets du CPU dans un tampon par un tampon de transit, sans attendre (dorsal Vulkan).
			/// @copydetails NkIDevice::WriteBufferAsync
			bool WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) override;
			/// @brief Relit le contenu d'un tampon vers le CPU, en attendant le GPU (dorsal Vulkan).
			/// @copydetails NkIDevice::ReadBuffer
			bool ReadBuffer(NkBufferHandle buf, void *out, uint64 sz, uint64 off) override;
			/// @brief Projette une partie d'un tampon dans la mémoire du CPU (tampons d'envoi ou de relecture) (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::MapBuffer
			NkMappedMemory MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) override;
			/// @brief Termine la projection ouverte par MapBuffer (dorsal Vulkan).
			/// @copydetails NkIDevice::UnmapBuffer
			void UnmapBuffer(NkBufferHandle buf) override;

			/// @brief Crée une texture (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateTexture
			NkTextureHandle CreateTexture(const NkTextureDesc &d) override;
			/// @brief Détruit une texture (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyTexture
			void DestroyTexture(NkTextureHandle &h) override;
			/// @brief Remplit le mip 0, couche 0, d'une texture 2D entière et attend la fin de la copie (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::WriteTexture
			bool WriteTexture(NkTextureHandle t, const void *p, uint32 rp) override;
			/// @brief Remplit une boîte d'un mip et d'une couche d'une texture, et attend la fin de la copie (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::WriteTextureRegion
			bool WriteTextureRegion(NkTextureHandle t, const void *p, uint32 x, uint32 y, uint32 z, uint32 w, uint32 h,
									uint32 d2, uint32 mip, uint32 layer, uint32 rp) override;
			/// @brief Comme WriteTextureRegion, sans attendre la carte : les pixels sont recopiés avant le retour, et
			///        ce qui est soumis ensuite voit l'écriture (dorsal Vulkan).
			/// @copydetails NkIDevice::WriteTextureRegionAsync
			bool WriteTextureRegionAsync(NkTextureHandle t, const void *p, uint32 x, uint32 y, uint32 z, uint32 w,
										 uint32 h, uint32 d2, uint32 mip, uint32 layer,
										 uint32 rp) override; // (19/11)
			/// @brief Calcule tous les niveaux de mip d'une texture à partir du niveau 0, en attendant la fin (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::GenerateMipmaps
			bool GenerateMipmaps(NkTextureHandle t, NkFilter f) override;

			/// @brief Crée un échantillonneur (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateSampler
			NkSamplerHandle CreateSampler(const NkSamplerDesc &d) override;
			/// @brief Détruit un échantillonneur (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroySampler
			void DestroySampler(NkSamplerHandle &h) override;

			/// @brief Crée un nuanceur à partir de ses étapes (le dorsal lit la source ou le binaire qui le concerne)
			///        (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateShader
			NkShaderHandle CreateShader(const NkShaderDesc &d) override;
			/// @brief Détruit un nuanceur (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyShader
			void DestroyShader(NkShaderHandle &h) override;

			/// @brief Crée un pipeline graphique (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateGraphicsPipeline
			NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) override;
			/// @brief Crée un pipeline de calcul (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateComputePipeline
			NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &d) override;
			/// @brief Détruit un pipeline, graphique ou de calcul (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyPipeline
			void DestroyPipeline(NkPipelineHandle &h) override;

			/// @brief Crée une passe de rendu (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateRenderPass
			NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &d) override;
			/// @brief Détruit une passe de rendu (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyRenderPass
			void DestroyRenderPass(NkRenderPassHandle &h) override;
			/// @brief Crée un framebuffer qui relie une passe à des textures réelles (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateFramebuffer
			NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &d) override;
			/// @brief Détruit un framebuffer (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyFramebuffer
			void DestroyFramebuffer(NkFramebufferHandle &h) override;
			/// @brief Donne la passe de rendu associée à un framebuffer (celle que Vulkan a fournie ou créée pour lui)
			///        (dorsal Vulkan).
			/// @copydetails NkIDevice::GetFramebufferRenderPass
			NkRenderPassHandle GetFramebufferRenderPass(NkFramebufferHandle fb) const override;

			/// @brief Donne le framebuffer de la chaîne d'échange pour l'image courante (fenêtre principale) (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::GetSwapchainFramebuffer
			NkFramebufferHandle GetSwapchainFramebuffer() const override {
				if (mSwapchainFBs.Empty())
					return {};
				if (mCurrentImageIdx >= mSwapchainFBs.Size())
					return {};
				return mSwapchainFBs[mCurrentImageIdx];
			}

			/// @brief Donne la passe de rendu de la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::GetSwapchainRenderPass
			NkRenderPassHandle GetSwapchainRenderPass() const override {
				return mSwapchainRP;
			}

			/// @brief Donne le format couleur de la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::GetSwapchainFormat
			NkGPUFormat GetSwapchainFormat() const override;

			/// @brief Donne le format de profondeur de la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::GetSwapchainDepthFormat
			NkGPUFormat GetSwapchainDepthFormat() const override {
				return NkGPUFormat::NK_GPUFormat_D32_Float;
			}

			/// @brief Donne la largeur de la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::GetSwapchainWidth
			uint32 GetSwapchainWidth() const override {
				return mWidth;
			}

			/// @brief Donne la hauteur de la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::GetSwapchainHeight
			uint32 GetSwapchainHeight() const override {
				return mHeight;
			}

			/// @brief Crée une disposition de jeu de descripteurs, partageable entre plusieurs jeux (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateDescriptorSetLayout
			NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) override;
			/// @brief Détruit une disposition de jeu de descripteurs (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyDescriptorSetLayout
			void DestroyDescriptorSetLayout(NkDescSetHandle &h) override;
			/// @brief Alloue un jeu de descripteurs d'après une disposition (dorsal Vulkan).
			/// @copydetails NkIDevice::AllocateDescriptorSet
			NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle layoutHandle) override;
			/// @brief Libère un jeu de descripteurs (dorsal Vulkan).
			/// @copydetails NkIDevice::FreeDescriptorSet
			void FreeDescriptorSet(NkDescSetHandle &h) override;
			/// @brief Écrit des ressources dans des jeux de descripteurs (dorsal Vulkan).
			/// @copydetails NkIDevice::UpdateDescriptorSets
			void UpdateDescriptorSets(const NkDescriptorWrite *w, uint32 n) override;

			/// @brief Crée un tampon de commandes (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateCommandBuffer
			NkICommandBuffer *CreateCommandBuffer(NkCommandBufferType t) override;
			/// @brief Détruit un tampon de commandes (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyCommandBuffer
			void DestroyCommandBuffer(NkICommandBuffer *&cb) override;

			/// @brief Soumet des tampons de commandes à la file graphique (dorsal Vulkan).
			/// @copydetails NkIDevice::Submit
			void Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) override;
			/// @brief Soumet un tampon de commandes puis présente l'image de la chaîne d'échange (le cas courant)
			///        (dorsal Vulkan).
			/// @copydetails NkIDevice::SubmitAndPresent
			void SubmitAndPresent(NkICommandBuffer *cb) override;
			/// @brief Crée une barrière que le CPU peut attendre (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateFence
			NkFenceHandle CreateFence(bool signaled) override;
			/// @brief Détruit une barrière (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyFence
			void DestroyFence(NkFenceHandle &h) override;
			/// @brief Attend qu'une barrière soit signalée (dorsal Vulkan).
			/// @copydetails NkIDevice::WaitFence
			bool WaitFence(NkFenceHandle f, uint64 timeoutNs) override;
			/// @brief Dit, sans attendre, si une barrière est signalée (dorsal Vulkan).
			/// @copydetails NkIDevice::IsFenceSignaled
			bool IsFenceSignaled(NkFenceHandle f) override;
			/// @brief Remet une barrière à l'état non signalé (dorsal Vulkan).
			/// @copydetails NkIDevice::ResetFence
			void ResetFence(NkFenceHandle f) override;
			/// @brief Attend que le GPU ait fini tout le travail soumis ; coûteux, à réserver aux fermetures et
			///        rechargements (dorsal Vulkan).
			/// @copydetails NkIDevice::WaitIdle
			void WaitIdle() override;

			/// @brief Commence une image : attend que son emplacement dans l'anneau soit libre et acquiert l'image de
			///        la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::BeginFrame
			bool BeginFrame(NkFrameContext &frame) override;
			/// @brief Termine l'image ouverte par BeginFrame et passe à l'emplacement suivant (dorsal Vulkan).
			/// @copydetails NkIDevice::EndFrame
			void EndFrame(NkFrameContext &frame) override;

			/// @brief Donne l'indice de l'image courante dans l'anneau des images en vol (dorsal Vulkan).
			/// @copydetails NkIDevice::GetFrameIndex
			uint32 GetFrameIndex() const override {
				return mFrameIndex;
			}

			/// @brief Donne le nombre d'images que le CPU peut préparer d'avance (dorsal Vulkan).
			/// @copydetails NkIDevice::GetMaxFramesInFlight
			uint32 GetMaxFramesInFlight() const override {
				return MAX_FRAMES;
			}

			/// @brief Donne le numéro global de l'image courante (dorsal Vulkan).
			/// @copydetails NkIDevice::GetFrameNumber
			uint64 GetFrameNumber() const override {
				return mFrameNumber;
			}

			/// @brief Adapte la chaîne d'échange à une nouvelle taille de fenêtre (dorsal Vulkan).
			/// @copydetails NkIDevice::OnResize
			void OnResize(uint32 w, uint32 h) override;

			/// @brief (18/11/2026) LE CHRONO GPU VULKAN, le contrat de NkOpenglTimestamp.cpp : le tampon de
			/// commandes ecrit WriteTimestamp(2k) puis (2k + 1) ; GetTimestampResult(k) rend, en NANOSECONDES, le plus
			/// ancien resultat disponible du chrono k et le consomme, sans jamais bloquer. Avant : aucun horodatage en
			/// Vulkan (plan du 17/11, « instrument manquant »). Rien n'est cree tant que personne ne mesure.
			bool GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) override;

			/// @brief Donne la durée d'un tic d'horodatage GPU (dorsal Vulkan).
			/// @copydetails NkIDevice::GetTimestampPeriodNs
			float32 GetTimestampPeriodNs() override {
				return 1.f; // les resultats sont deja convertis en nanosecondes (limits.timestampPeriod)
			}

			/**
			 * @fn VkTimerWrite
			 * @brief Écrit l'horodatage `idx` (chrono idx >> 1, début si pair, fin si impair) ; appelé par
			 *        NkVulkanCommandBuffer::WriteTimestamp.
			 * @param cb Le tampon de commandes qui enregistre (nul : rien).
			 * @param idx L'indice de requête (2k ou 2k + 1).
			 * @note La première demande crée la réserve de requêtes et n'écrit rien : la mesure commence aux images
			 *       suivantes. Carte sans horodatage : refusé une fois pour toutes, journalisé.
			 */
			void VkTimerWrite(VkCommandBuffer cb, uint32 idx);
			/**
			 * @fn VkTimerBeginCommands
			 * @brief Remet à zéro la tranche de requêtes de l'image courante ; appelé par NkVulkanCommandBuffer::Begin.
			 * @param cb Le tampon de commandes qui commence.
			 * @note Ne fait rien sans réserve de requêtes, ou si la tranche est déjà remise pour cette image.
			 */
			void VkTimerBeginCommands(VkCommandBuffer cb);

			/// @brief Donne l'objet natif du périphérique (VkDevice, ID3D12Device*...), pour l'interopérabilité (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::GetNativeDevice
			void *GetNativeDevice() const override {
				return mDevice;
			}

			/// @brief Donne la file de commandes native (VkQueue, ID3D12CommandQueue*...) (dorsal Vulkan).
			/// @copydetails NkIDevice::GetNativeCommandQueue
			void *GetNativeCommandQueue() const override {
				return mGraphicsQueue;
			}

			/// @brief Donne la carte physique native (VkPhysicalDevice, adaptateur DXGI...) (dorsal Vulkan).
			/// @copydetails NkIDevice::GetNativePhysicalDevice
			void *GetNativePhysicalDevice() const override {
				return mPhysicalDevice;
			}

			/**
			 * @fn GetVkDevice
			 * @brief Le VkDevice natif (non possédé).
			 * @return VK_NULL_HANDLE avant Initialize.
			 */
			VkDevice GetVkDevice() const {
				return mDevice;
			}

			// XR : la liaison de session OpenXR (XrGraphicsBindingVulkanKHR)
			// exige l'instance en plus du device : exposée comme les autres.
			/**
			 * @fn GetVkInstance
			 * @brief La VkInstance native, exigée par la liaison de session OpenXR.
			 * @return VK_NULL_HANDLE avant Initialize.
			 */
			VkInstance GetVkInstance() const {
				return mInstance;
			}

			/**
			 * @fn GetGraphicsQueueFamilyIndex
			 * @brief La famille de files graphiques choisie.
			 * @return Son indice Vulkan.
			 */
			uint32 GetGraphicsQueueFamilyIndex() const {
				return mGraphicsFamily;
			}

			/**
			 * @fn GetVkRP
			 * @brief Raccourci de GetVkRenderPass.
			 * @param id L'identifiant du NkRenderPassHandle.
			 * @return La VkRenderPass, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkRenderPass GetVkRP(uint64 id) const {
				return GetVkRenderPass(id);
			}

			/**
			 * @fn GetVkRenderPass
			 * @brief La VkRenderPass d'une passe.
			 * @param id L'identifiant du NkRenderPassHandle.
			 * @return La passe native, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkRenderPass GetVkRenderPass(uint64 id) const;
			/**
			 * @fn GetVkRenderPassColorCount
			 * @brief Le nombre d'attachements couleur d'une passe.
			 * @param id L'identifiant du NkRenderPassHandle.
			 * @return Le nombre, 0 si l'identifiant est inconnu.
			 */
			uint32 GetVkRenderPassColorCount(uint64 id) const;
			/**
			 * @fn GetVkRenderPassHasDepth
			 * @brief Dit si une passe a un attachement de profondeur.
			 * @param id L'identifiant du NkRenderPassHandle.
			 * @return Vrai si oui ; faux sinon, et si l'identifiant est inconnu.
			 */
			bool GetVkRenderPassHasDepth(uint64 id) const;
			/**
			 * @fn GetVkFB
			 * @brief Le VkFramebuffer d'un framebuffer.
			 * @param id L'identifiant du NkFramebufferHandle.
			 * @return Le framebuffer natif, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkFramebuffer GetVkFB(uint64 id) const;
			// Accessors lis a NkVkFramebuffer (utilises pour le fallback BeginRenderPass
			// sans RP explicite : on retrouve le RP/info au moment du draw via le fb).
			/**
			 * @fn GetVkFramebufferRenderPass
			 * @brief La VkRenderPass qui a servi à créer un framebuffer (repli de BeginRenderPass sans passe
			 * explicite).
			 * @param id L'identifiant du NkFramebufferHandle.
			 * @return La passe native, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkRenderPass GetVkFramebufferRenderPass(uint64 id) const;
			/**
			 * @fn GetVkFramebufferColorCount
			 * @brief Le nombre d'attachements couleur de la passe d'un framebuffer.
			 * @param id L'identifiant du NkFramebufferHandle.
			 * @return Le nombre, 0 si l'identifiant est inconnu.
			 */
			uint32 GetVkFramebufferColorCount(uint64 id) const;
			/**
			 * @fn GetVkFramebufferHasDepth
			 * @brief Dit si la passe d'un framebuffer a une profondeur.
			 * @param id L'identifiant du NkFramebufferHandle.
			 * @return Vrai si oui ; faux sinon, et si l'identifiant est inconnu.
			 */
			bool GetVkFramebufferHasDepth(uint64 id) const;
			/**
			 * @fn GetVkBuffer
			 * @brief Le VkBuffer d'un tampon.
			 * @param id L'identifiant du NkBufferHandle.
			 * @return Le tampon natif, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkBuffer GetVkBuffer(uint64 id) const;
			/**
			 * @fn GetVkImage
			 * @brief La VkImage d'une texture.
			 * @param id L'identifiant du NkTextureHandle.
			 * @return L'image native, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkImage GetVkImage(uint64 id) const;
			/**
			 * @fn GetVkImageView
			 * @brief La VkImageView d'une texture.
			 * @param id L'identifiant du NkTextureHandle.
			 * @return La vue native, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkImageView GetVkImageView(uint64 id) const;
			/**
			 * @fn GetVkSampler
			 * @brief Le VkSampler d'un échantillonneur.
			 * @param id L'identifiant du NkSamplerHandle.
			 * @return L'échantillonneur natif, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkSampler GetVkSampler(uint64 id) const;
			/**
			 * @fn GetVkPipeline
			 * @brief Le VkPipeline d'un pipeline.
			 * @param id L'identifiant du NkPipelineHandle.
			 * @return Le pipeline natif, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkPipeline GetVkPipeline(uint64 id) const;
			/**
			 * @fn GetVkPipelineLayout
			 * @brief La VkPipelineLayout d'un pipeline.
			 * @param id L'identifiant du NkPipelineHandle.
			 * @return La disposition native, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkPipelineLayout GetVkPipelineLayout(uint64 id) const;
			// (12/11/2026, MSAA) les echantillons d'une passe (ses attachements), d'un framebuffer, d'un pipeline ;
			// la variante d'un pipeline a `echantillons` pour la passe `rp` (creee a la premiere demande)
			/**
			 * @fn GetVkRenderPassSamples
			 * @brief Le nombre d'échantillons d'une passe : celui du premier attachement couleur, sinon de la
			 * profondeur.
			 * @param id L'identifiant du NkRenderPassHandle.
			 * @return Le nombre d'échantillons ; 1 si l'identifiant est inconnu ou la passe sans attachement.
			 */
			uint32 GetVkRenderPassSamples(uint64 id) const;
			/**
			 * @fn GetVkFramebufferSamples
			 * @brief Le nombre d'échantillons de la passe d'un framebuffer.
			 * @param id L'identifiant du NkFramebufferHandle.
			 * @return Le nombre d'échantillons ; 1 si l'identifiant est inconnu.
			 */
			uint32 GetVkFramebufferSamples(uint64 id) const;
			/**
			 * @fn GetVkPipelineSamples
			 * @brief Le nombre d'échantillons d'un pipeline.
			 * @param id L'identifiant du NkPipelineHandle.
			 * @return Le nombre d'échantillons ; 1 si l'identifiant est inconnu.
			 */
			uint32 GetVkPipelineSamples(uint64 id) const;
			/**
			 * @fn PipelineSampleVariant
			 * @brief La variante d'un pipeline graphique à `echantillons` échantillons pour la passe `rp`.
			 * @param p Le pipeline d'origine.
			 * @param samples 1, 2, 4 ou 8 ; une autre valeur rend `p`.
			 * @param rp La passe visée ; invalide : celle de la description d'origine.
			 * @return La variante, créée à la première demande puis gardée ; `p` lui-même s'il est inconnu, de calcul,
			 *         déjà au bon nombre, ou si la création échoue.
			 * @note La variante est rangée par nombre d'échantillons seulement : une même variante sert ensuite
			 *       quelle que soit `rp`.
			 */
			NkPipelineHandle PipelineSampleVariant(NkPipelineHandle p, uint32 samples, NkRenderPassHandle rp);
			/**
			 * @fn GetVkDescSet
			 * @brief Le VkDescriptorSet d'un jeu de descripteurs.
			 * @param id L'identifiant du NkDescSetHandle.
			 * @return Le jeu natif, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkDescriptorSet GetVkDescSet(uint64 id) const;
			// (02/12/2026) LES LIAISONS ORPHELINES (NkOrphanBindings.h) : faux = le jeu (le framebuffer) lie
			// une ressource detruite ; la liaison (la passe) est alors refusee, comptee et journalisee.
			/**
			 * @fn SetUsable
			 * @brief Dit si un jeu de descripteurs peut être lié.
			 * @param setId L'identifiant du jeu.
			 * @return Faux si le jeu lie une ressource détruite (liaison refusée, comptée et journalisée) ; vrai pour
			 *         un jeu inconnu, et toujours vrai sous la contre-épreuve NkRhiBindingMutation.
			 * @note Le jeu n'est revérifié que si une destruction a eu lieu depuis sa dernière vérification.
			 */
			bool SetUsable(uint64 setId);
			/**
			 * @fn FramebufferUsable
			 * @brief Dit si un framebuffer peut servir à une passe.
			 * @param fbId L'identifiant du framebuffer.
			 * @return Faux si une de ses cibles est détruite (passe refusée, comptée et journalisée) ; vrai pour un
			 *         framebuffer inconnu, et toujours vrai sous la contre-épreuve NkRhiBindingMutation.
			 */
			bool FramebufferUsable(uint64 fbId);

			/**
			 * @fn OrphanBindings
			 * @brief Le nombre de liaisons orphelines vues depuis la création.
			 * @return Le compteur, jamais remis à zéro.
			 */
			uint64 OrphanBindings() const {
				return mOrphanBindings;
			}

			/**
			 * @fn LiveObjects
			 * @brief Le nombre d'objets vivants, pour les bancs de fuite.
			 * @return Textures + tampons + échantillonneurs + pipelines + jeux + framebuffers.
			 */
			uint64 LiveObjects() const {
				return (uint64)mTextures.Size() + (uint64)mBuffers.Size() + (uint64)mSamplers.Size() +
					   (uint64)mPipelines.Size() + (uint64)mDescSets.Size() + (uint64)mFramebuffers.Size();
			}

			/**
			 * @fn CheckResult
			 * @brief Le retour d'un appel Vulkan LU : un échec devient l'erreur
			 *        nommée de NkIDevice (la première est gardée et journalisée).
			 * @param ou Le nom de l'appel vérifié (texte journalisé, relevé par ReadbackRead).
			 * @param r Le retour ; VK_SUCCESS, VK_TIMEOUT, VK_NOT_READY et VK_SUBOPTIMAL_KHR ne sont pas des erreurs.
			 * @return `r`, inchangé.
			 */
			VkResult CheckResult(const char *ou, VkResult r);

			/**
			 * @fn BenchSimulateReadback
			 * @brief Le banc des erreurs : le MÊME chemin que vkQueueSubmit, sans rien soumettre.
			 * @param ou Le nom de l'appel simulé.
			 * @param r Le retour simulé, passé à CheckResult.
			 */
			void BenchSimulateReadback(const char *ou, VkResult r) {
				CheckResult(ou, r);
			}

			/**
			 * @fn ReadbackRead
			 * @brief Dit si le retour de l'appel nommé `ou` a été lu par
			 *        CheckResult depuis la création du périphérique.
			 * @param ou Le nom de l'appel, comparé au texte (« vkQueueSubmit (EndOneShot) »...).
			 * @return Vrai s'il a été lu. Le relevé n'est tenu qu'avec NK_RHI_RETOURS_LUS=1 (NkRhiReadbackLogging) :
			 * sans elle, toujours faux. 32 noms au plus sont relevés.
			 */
			bool ReadbackRead(const char *ou) const;
			/**
			 * @fn IsComputePipeline
			 * @brief Dit si un pipeline est un pipeline de calcul.
			 * @param id L'identifiant du NkPipelineHandle.
			 * @return Vrai pour un pipeline de calcul ; faux sinon, et si l'identifiant est inconnu.
			 */
			bool IsComputePipeline(uint64 id) const;
			/**
			 * @fn GetTextureDesc
			 * @brief La description d'une texture.
			 * @param id L'identifiant du NkTextureHandle.
			 * @return Une copie de sa description ; une description par défaut si l'identifiant est inconnu.
			 */
			NkTextureDesc GetTextureDesc(uint64 id) const;
			/**
			 * @fn GetBufferDesc
			 * @brief La description d'un tampon.
			 * @param id L'identifiant du NkBufferHandle.
			 * @return Une copie de sa description ; une description par défaut si l'identifiant est inconnu.
			 */
			NkBufferDesc GetBufferDesc(uint64 id) const;

			/**
			 * @fn BeginOneShot
			 * @brief Ouvre un tampon de commandes ponctuel (envois de données, transitions).
			 * @return Un tampon primaire déjà commencé (ONE_TIME_SUBMIT), à rendre à EndOneShot.
			 */
			VkCommandBuffer BeginOneShot();
			/**
			 * @fn EndOneShot
			 * @brief Ferme, soumet et attend un tampon ouvert par BeginOneShot, puis le libère.
			 * @param cmd Le tampon rendu par BeginOneShot.
			 * @note Bloque le fil appelant (vkQueueWaitIdle sur la file graphique) ; les retours passent par
			 *       CheckResult.
			 */
			void EndOneShot(VkCommandBuffer cmd);

			/// @brief (13/11/2026, plan RTX etape 1) LES STRUCTURES D'ACCELERATION (NkVulkanAccel.cpp) : actives
			///        seulement avec
			/// NkVulkanDesc.rayTracing et une carte qui les a ; sinon le comportement « non pris en charge » de
			/// NkIDevice
			NkAccelStructHandle CreateBottomLevelAS(const NkBlasDesc &desc) override;
			/// @brief Construit une TLAS à partir d'instances de BLAS, et attend la fin de la construction (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::CreateTopLevelAS
			NkAccelStructHandle CreateTopLevelAS(const NkTlasDesc &desc) override;
			/// @brief Détruit une structure d'accélération (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyAccelStruct
			void DestroyAccelStruct(NkAccelStructHandle &handle) override;
			/// @brief Donne la taille d'une structure d'accélération dans la mémoire de la carte (dorsal Vulkan).
			/// @copydetails NkIDevice::GetAccelStructSize
			uint64 GetAccelStructSize(NkAccelStructHandle handle) const override;
			/// @brief Donne l'adresse d'une structure sur la carte (ce qu'une instance de TLAS désigne) (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::GetAccelStructDeviceAddress
			uint64 GetAccelStructDeviceAddress(NkAccelStructHandle handle) const override;

		private:
			// (13/11/2026, plan RTX etape 1) les aides des structures d'acceleration (NkVulkanAccel.cpp)
			struct NkVkAccel {
					VkAccelerationStructureKHR as = VK_NULL_HANDLE;
					VkBuffer buffer = VK_NULL_HANDLE;
					VkDeviceMemory memory = VK_NULL_HANDLE;
					uint64 size = 0;
					uint64 address = 0;
					bool top = false; ///< TLAS (sinon BLAS)
			};

			bool AdapterHasRTExtensions() const;
			bool LoadRTFunctions();
			bool CreateBufferRT(uint64 size, VkBufferUsageFlags usage, bool visible, VkBuffer &b, VkDeviceMemory &m,
								void **map);
			void DestroyBufferRT(VkBuffer &b, VkDeviceMemory &m);
			uint64 BufferAddressRT(VkBuffer b) const;
			NkAccelStructHandle BuildAS(bool top, const VkAccelerationStructureGeometryKHR &geo, uint32 primitives,
										const char *name);
			void DestroyAccels();
			NkUnorderedMap<uint64, NkVkAccel> mAccels;
			bool mRtActive = false;
			bool mRtUpdateAfterBind = false;
			uint64 mRtAlignScratch = 256;
			PFN_vkCreateAccelerationStructureKHR mVkCreateAS = nullptr;
			PFN_vkDestroyAccelerationStructureKHR mVkDestroyAS = nullptr;
			PFN_vkGetAccelerationStructureBuildSizesKHR mVkASSizes = nullptr;
			PFN_vkCmdBuildAccelerationStructuresKHR mVkCmdBuildAS = nullptr;
			PFN_vkGetAccelerationStructureDeviceAddressKHR mVkASAddress = nullptr;
			PFN_vkGetBufferDeviceAddress mVkBufferAddress = nullptr;

			// Helpers internes : assument que mMutex est DEJA pris par l'appelant.
			// Permettent a CreateTexture/WriteTextureRegion de creer/detruire des
			// staging buffers sans deadlocker (NkMutex n'est pas reentrant).
			NkBufferHandle CreateBufferUnlocked(const NkBufferDesc &desc, bool *outNeedsAsyncUpload);
			void DestroyBufferUnlocked(NkBufferHandle &h);
			NkRenderPassHandle CreateRenderPassUnlocked(const NkRenderPassDesc &d);

			void QueryCaps();
			bool CreateLogicalDevice();
			void CreateSwapchain(uint32 w, uint32 h);
			void DestroySwapchain();
			void RecreateSwapchain(uint32 w, uint32 h);
			void CreateSwapchainRenderPassAndFramebuffers();
			void DestroySwapchainFramebuffers();

			NkVkAllocation AllocateMemory(VkMemoryRequirements req, VkMemoryPropertyFlags props);
			void FreeMemory(NkVkAllocation &alloc);
			uint32 FindMemoryType(uint32 filter, VkMemoryPropertyFlags props) const;

			void TransitionImage(VkCommandBuffer cmd, VkImage img, VkImageLayout from, VkImageLayout to,
								 VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT, uint32 baseMip = 0,
								 uint32 mips = 1, uint32 baseLayer = 0, uint32 layers = 1);

			static VkFormat ToVkFormat(NkGPUFormat f);
			static VkImageType ToVkImageType(NkTextureType t);
			static VkImageViewType ToVkImageViewType(NkTextureType t, bool cube, uint32 layers);
			static VkSampleCountFlagBits ToVkSamples(NkSampleCount s);
			static VkFilter ToVkFilter(NkFilter f);
			static VkSamplerMipmapMode ToVkMipFilter(NkMipFilter f);
			static VkSamplerAddressMode ToVkAddressMode(NkAddressMode a);
			static VkCompareOp ToVkCompareOp(NkCompareOp op);
			static VkBlendFactor ToVkBlendFactor(NkBlendFactor f);
			static VkBlendOp ToVkBlendOp(NkBlendOp op);
			static VkPrimitiveTopology ToVkTopology(NkPrimitiveTopology t);
			static VkPolygonMode ToVkPolygonMode(NkFillMode f);
			static VkCullModeFlags ToVkCullMode(NkCullMode c);
			static VkFrontFace ToVkFrontFace(NkFrontFace f);
			static VkStencilOp ToVkStencilOp(NkStencilOp op);
			static VkShaderStageFlagBits ToVkShaderStage(NkShaderStage s);
			static VkDescriptorType ToVkDescriptorType(NkDescriptorType t);
			static VkAttachmentLoadOp ToVkLoadOp(NkLoadOp op);
			static VkAttachmentStoreOp ToVkStoreOp(NkStoreOp op);
			static VkImageLayout ToVkImageLayout(NkResourceState s);
			static VkVertexInputRate ToVkInputRate(bool instanced);
			static VkFormat ToVkVertexFormat(NkVertexFormat f);

			uint64 NextId() {
				return ++mNextId;
			}

			NkAtomic<uint64> mNextId{0};
			// (02/12/2026) les liaisons orphelines
			uint64 mGenerationDestructions = 1; // monte a chaque texture, tampon ou echantillonneur detruit
			uint64 mOrphanBindings = 0;
			// (02/12/2026) les appels dont le retour a ete lu (NK_RHI_RETOURS_LUS=1 seulement) : des litteraux,
			// gardes par leur adresse, journalises a l'extinction
			const char *mReadbacks[32] = {};
			uint32 mReadbackCount = 0;

			NkVector<VkExtensionProperties> mExtensions;

			VkInstance mInstance = VK_NULL_HANDLE;
			VkPhysicalDevice mPhysicalDevice = VK_NULL_HANDLE;
			VkDevice mDevice = VK_NULL_HANDLE;
			VkQueue mGraphicsQueue = VK_NULL_HANDLE;
			VkQueue mPresentQueue = VK_NULL_HANDLE;
			VkQueue mComputeQueue = VK_NULL_HANDLE;
			VkQueue mTransferQueue = VK_NULL_HANDLE;
			uint32 mGraphicsFamily = UINT32_MAX;
			uint32 mPresentFamily = UINT32_MAX;
			uint32 mComputeFamily = UINT32_MAX;
			uint32 mTransferFamily = UINT32_MAX;
			VkDebugUtilsMessengerEXT mDebugMessenger = VK_NULL_HANDLE;

			VkSurfaceKHR mSurface = VK_NULL_HANDLE;
			VkSwapchainKHR mSwapchain = VK_NULL_HANDLE;
			VkFormat mSwapFormat = VK_FORMAT_B8G8R8A8_SRGB;
			VkExtent2D mSwapExtent{};
			NkVector<VkImage> mSwapImages;
			NkVector<VkImageView> mSwapViews;
			uint32 mCurrentImageIdx = 0;

			uint64 mDepthTexId = 0;
			NkRenderPassHandle mSwapchainRP;
			NkVector<NkFramebufferHandle> mSwapchainFBs;
			bool mCreatingSwapchainRenderPass = false;

			VkDescriptorPool mDescPool = VK_NULL_HANDLE; // celui qui donne : le dernier ouvert
			// (21/12/2026) TOUS les pools de descripteurs. Un pool plein ne refuse plus : un autre s'ouvre, de la
			// meme taille (un pool par 12 288 jeux ; NK_VK_POOL_UNIQUE=1 : un seul, le refus d'avant, la
			// contre-epreuve).
			NkVector<VkDescriptorPool> mDescPools;
			bool OpenDescPool();
			VkCommandPool mOneShotPool = VK_NULL_HANDLE;

			static constexpr uint32 MAX_FRAMES = 3;
			NkVkFrameData mFrames[MAX_FRAMES];
			uint32 mFrameIndex = 0;
			uint64 mFrameNumber = 0;
			bool mFrameAcquired = false;
			bool mFrameSubmitted = false;

			// (18/11/2026) le chrono GPU : une tranche de requetes par image en vol
			static constexpr uint32 kNkVkChronos = 64;	 ///< chronos (2 requetes chacun) par tranche
			static constexpr uint32 kNkVkChronoRing = 8; ///< resultats gardes par chrono entre deux lectures
			VkQueryPool mChronoPool = VK_NULL_HANDLE;
			bool mChronoRefuse = false;
			float64 mChronoPeriodNs = 1.0;
			uint64 mChronoBegins[MAX_FRAMES] = {}, mChronoEnds[MAX_FRAMES] = {}; ///< requetes ecrites, par tranche
			bool mChronoSubmitted[MAX_FRAMES] = {}; ///< tranche remise a zero dans cette image
			uint64 mChronoRes[kNkVkChronos][kNkVkChronoRing][2] = {};
			uint32 mChronoResN[kNkVkChronos] = {}, mChronoResLu[kNkVkChronos] = {};
			void ChronoCollect(uint32 slice);

			// (19/11/2026) les ecritures de texture SANS ATTENTE en vol : liberees quand leur
			// barriere de fin est passee (ecriture suivante, debut d'image, destruction de leur texture, arret)
			struct NkVkDeferredSubmit {
					VkFence fence = VK_NULL_HANDLE;
					VkCommandBuffer cmd = VK_NULL_HANDLE;
					NkBufferHandle stage;
					uint64 tex = 0u;
					uint64 size = 0u; ///< la taille du tampon de transit (il est garde pour un envoi suivant)
			};

			NkVector<NkVkDeferredSubmit> mDeferredSubmits;
			threading::NkMutex mSubmitsMutex;

			// les tampons de transit liberes, GARDES pour les envois suivants (128 Mo au plus) : ni allocation ni
			// premiere ecriture de pages a chaque envoi (le volume des sondes, 32 Mo, coutait jusqu'a 77 ms : serie
			// z10)
			struct NkVkFreeTransit {
					NkBufferHandle h;
					uint64 size = 0u;
			};

			NkVector<NkVkFreeTransit> mFreeTransits;
			uint64 mFreeTransitsBytes = 0u;
			/// libere les envois finis ; `attendre` : attend ceux de la texture `tex` (0 : tous) avant
			void CollectDeferredSubmits(bool wait, uint64 tex);

			NkUnorderedMap<uint64, NkVkBuffer> mBuffers;
			NkUnorderedMap<uint64, NkVkTexture> mTextures;
			NkUnorderedMap<uint64, NkVkSampler> mSamplers;
			NkUnorderedMap<uint64, NkVkShader> mShaders;
			NkUnorderedMap<uint64, NkVkPipeline> mPipelines;
			NkUnorderedMap<uint64, NkVkRenderPass> mRenderPasses;
			NkUnorderedMap<uint64, NkVkFramebuffer> mFramebuffers;
			NkUnorderedMap<uint64, NkVkDescSetLayout> mDescLayouts;
			NkUnorderedMap<uint64, NkVkDescSet> mDescSets;
			NkUnorderedMap<uint64, NkVkFenceObj> mFences;

			mutable threading::NkMutex mMutex;
			NkDeviceInitInfo mInit{};
			NkDeviceCaps mCaps{};
			bool mIsValid = false;
			uint32 mWidth = 0, mHeight = 0;
	};

#else

	/**
	 * @brief Le remplaçant sans Vulkan (NK_RHI_VK_ENABLED absent) : Initialize rend faux, toute création rend une
	 *        poignée nulle.
	 */
	class NkVulkanDevice final : public NkIDevice {
		public:
			/// @brief Initialise le périphérique à partir d'un bloc d'initialisation commun à tous les dorsaux (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::Initialize
			bool Initialize(const NkDeviceInitInfo &) override {
				return false;
			}

			/// @brief Libère toutes les ressources du périphérique ; il n'est plus utilisable ensuite (dorsal Vulkan).
			/// @copydetails NkIDevice::Shutdown
			void Shutdown() override {
			}

			/// @brief Dit si le périphérique est initialisé et utilisable (dorsal Vulkan).
			/// @copydetails NkIDevice::IsValid
			bool IsValid() const override {
				return false;
			}

			/// @brief Donne l'API graphique du dorsal (dorsal Vulkan).
			/// @copydetails NkIDevice::GetApi
			NkGraphicsApi GetApi() const override {
				return NkGraphicsApi::NK_GraphicsApi_Vulkan;
			}

			/// @brief Donne les capacités du périphérique (dorsal Vulkan).
			/// @copydetails NkIDevice::GetCaps
			const NkDeviceCaps &GetCaps() const override {
				static NkDeviceCaps c;
				return c;
			}

			/// @brief Crée un tampon GPU (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateBuffer
			NkBufferHandle CreateBuffer(const NkBufferDesc &) override {
				return {};
			}

			/// @brief Détruit un tampon (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyBuffer
			void DestroyBuffer(NkBufferHandle &) override {
			}

			/// @brief Copie des octets du CPU dans un tampon et attend la fin de la copie (dorsal Vulkan).
			/// @copydetails NkIDevice::WriteBuffer
			bool WriteBuffer(NkBufferHandle, const void *, uint64, uint64) override {
				return false;
			}

			/// @brief Copie des octets du CPU dans un tampon par un tampon de transit, sans attendre (dorsal Vulkan).
			/// @copydetails NkIDevice::WriteBufferAsync
			bool WriteBufferAsync(NkBufferHandle, const void *, uint64, uint64) override {
				return false;
			}

			/// @brief Relit le contenu d'un tampon vers le CPU, en attendant le GPU (dorsal Vulkan).
			/// @copydetails NkIDevice::ReadBuffer
			bool ReadBuffer(NkBufferHandle, void *, uint64, uint64) override {
				return false;
			}

			/// @brief Projette une partie d'un tampon dans la mémoire du CPU (tampons d'envoi ou de relecture) (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::MapBuffer
			NkMappedMemory MapBuffer(NkBufferHandle, uint64, uint64) override {
				return {};
			}

			/// @brief Termine la projection ouverte par MapBuffer (dorsal Vulkan).
			/// @copydetails NkIDevice::UnmapBuffer
			void UnmapBuffer(NkBufferHandle) override {
			}

			/// @brief Crée une texture (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateTexture
			NkTextureHandle CreateTexture(const NkTextureDesc &) override {
				return {};
			}

			/// @brief Détruit une texture (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyTexture
			void DestroyTexture(NkTextureHandle &) override {
			}

			/// @brief Remplit le mip 0, couche 0, d'une texture 2D entière et attend la fin de la copie (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::WriteTexture
			bool WriteTexture(NkTextureHandle, const void *, uint32) override {
				return false;
			}

			/// @brief Remplit une boîte d'un mip et d'une couche d'une texture, et attend la fin de la copie (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::WriteTextureRegion
			bool WriteTextureRegion(NkTextureHandle, const void *, uint32, uint32, uint32, uint32, uint32, uint32,
									uint32, uint32, uint32) override {
				return false;
			}

			/// @brief Calcule tous les niveaux de mip d'une texture à partir du niveau 0, en attendant la fin (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::GenerateMipmaps
			bool GenerateMipmaps(NkTextureHandle, NkFilter) override {
				return false;
			}

			/// @brief Crée un échantillonneur (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateSampler
			NkSamplerHandle CreateSampler(const NkSamplerDesc &) override {
				return {};
			}

			/// @brief Détruit un échantillonneur (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroySampler
			void DestroySampler(NkSamplerHandle &) override {
			}

			/// @brief Crée un nuanceur à partir de ses étapes (le dorsal lit la source ou le binaire qui le concerne)
			///        (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateShader
			NkShaderHandle CreateShader(const NkShaderDesc &) override {
				return {};
			}

			/// @brief Détruit un nuanceur (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyShader
			void DestroyShader(NkShaderHandle &) override {
			}

			/// @brief Crée un pipeline graphique (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateGraphicsPipeline
			NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &) override {
				return {};
			}

			/// @brief Crée un pipeline de calcul (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateComputePipeline
			NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &) override {
				return {};
			}

			/// @brief Détruit un pipeline, graphique ou de calcul (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyPipeline
			void DestroyPipeline(NkPipelineHandle &) override {
			}

			/// @brief Crée une passe de rendu (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateRenderPass
			NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &) override {
				return {};
			}

			/// @brief Détruit une passe de rendu (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyRenderPass
			void DestroyRenderPass(NkRenderPassHandle &) override {
			}

			/// @brief Crée un framebuffer qui relie une passe à des textures réelles (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateFramebuffer
			NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &) override {
				return {};
			}

			/// @brief Détruit un framebuffer (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyFramebuffer
			void DestroyFramebuffer(NkFramebufferHandle &) override {
			}

			/// @brief Donne la passe de rendu associée à un framebuffer (celle que Vulkan a fournie ou créée pour lui)
			///        (dorsal Vulkan).
			/// @copydetails NkIDevice::GetFramebufferRenderPass
			NkRenderPassHandle GetFramebufferRenderPass(NkFramebufferHandle) const override {
				return {};
			}

			/// @brief Donne le framebuffer de la chaîne d'échange pour l'image courante (fenêtre principale) (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::GetSwapchainFramebuffer
			NkFramebufferHandle GetSwapchainFramebuffer() const override {
				return {};
			}

			/// @brief Donne la passe de rendu de la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::GetSwapchainRenderPass
			NkRenderPassHandle GetSwapchainRenderPass() const override {
				return {};
			}

			/// @brief Donne le format couleur de la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::GetSwapchainFormat
			NkGPUFormat GetSwapchainFormat() const override {
				return NkGPUFormat::NK_GPUFormat_BGRA8_SRGB;
			}

			/// @brief Donne le format de profondeur de la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::GetSwapchainDepthFormat
			NkGPUFormat GetSwapchainDepthFormat() const override {
				return NkGPUFormat::NK_GPUFormat_D32_Float;
			}

			/// @brief Donne la largeur de la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::GetSwapchainWidth
			uint32 GetSwapchainWidth() const override {
				return 0;
			}

			/// @brief Donne la hauteur de la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::GetSwapchainHeight
			uint32 GetSwapchainHeight() const override {
				return 0;
			}

			/// @brief Crée une disposition de jeu de descripteurs, partageable entre plusieurs jeux (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateDescriptorSetLayout
			NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &) override {
				return {};
			}

			/// @brief Détruit une disposition de jeu de descripteurs (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyDescriptorSetLayout
			void DestroyDescriptorSetLayout(NkDescSetHandle &) override {
			}

			/// @brief Alloue un jeu de descripteurs d'après une disposition (dorsal Vulkan).
			/// @copydetails NkIDevice::AllocateDescriptorSet
			NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle) override {
				return {};
			}

			/// @brief Libère un jeu de descripteurs (dorsal Vulkan).
			/// @copydetails NkIDevice::FreeDescriptorSet
			void FreeDescriptorSet(NkDescSetHandle &) override {
			}

			/// @brief Écrit des ressources dans des jeux de descripteurs (dorsal Vulkan).
			/// @copydetails NkIDevice::UpdateDescriptorSets
			void UpdateDescriptorSets(const NkDescriptorWrite *, uint32) override {
			}

			/// @brief Crée un tampon de commandes (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateCommandBuffer
			NkICommandBuffer *CreateCommandBuffer(NkCommandBufferType) override {
				return nullptr;
			}

			/// @brief Détruit un tampon de commandes (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyCommandBuffer
			void DestroyCommandBuffer(NkICommandBuffer *&) override {
			}

			/// @brief Soumet des tampons de commandes à la file graphique (dorsal Vulkan).
			/// @copydetails NkIDevice::Submit
			void Submit(NkICommandBuffer *const *, uint32, NkFenceHandle) override {
			}

			/// @brief Soumet un tampon de commandes puis présente l'image de la chaîne d'échange (le cas courant)
			///        (dorsal Vulkan).
			/// @copydetails NkIDevice::SubmitAndPresent
			void SubmitAndPresent(NkICommandBuffer *) override {
			}

			/// @brief Crée une barrière que le CPU peut attendre (dorsal Vulkan).
			/// @copydetails NkIDevice::CreateFence
			NkFenceHandle CreateFence(bool) override {
				return {};
			}

			/// @brief Détruit une barrière (dorsal Vulkan).
			/// @copydetails NkIDevice::DestroyFence
			void DestroyFence(NkFenceHandle &) override {
			}

			/// @brief Attend qu'une barrière soit signalée (dorsal Vulkan).
			/// @copydetails NkIDevice::WaitFence
			bool WaitFence(NkFenceHandle, uint64) override {
				return false;
			}

			/// @brief Dit, sans attendre, si une barrière est signalée (dorsal Vulkan).
			/// @copydetails NkIDevice::IsFenceSignaled
			bool IsFenceSignaled(NkFenceHandle) override {
				return false;
			}

			/// @brief Remet une barrière à l'état non signalé (dorsal Vulkan).
			/// @copydetails NkIDevice::ResetFence
			void ResetFence(NkFenceHandle) override {
			}

			/// @brief Attend que le GPU ait fini tout le travail soumis ; coûteux, à réserver aux fermetures et
			///        rechargements (dorsal Vulkan).
			/// @copydetails NkIDevice::WaitIdle
			void WaitIdle() override {
			}

			/// @brief Commence une image : attend que son emplacement dans l'anneau soit libre et acquiert l'image de
			///        la chaîne d'échange (dorsal Vulkan).
			/// @copydetails NkIDevice::BeginFrame
			bool BeginFrame(NkFrameContext &) override {
				return false;
			}

			/// @brief Termine l'image ouverte par BeginFrame et passe à l'emplacement suivant (dorsal Vulkan).
			/// @copydetails NkIDevice::EndFrame
			void EndFrame(NkFrameContext &) override {
			}

			/// @brief Donne l'indice de l'image courante dans l'anneau des images en vol (dorsal Vulkan).
			/// @copydetails NkIDevice::GetFrameIndex
			uint32 GetFrameIndex() const override {
				return 0;
			}

			/// @brief Donne le nombre d'images que le CPU peut préparer d'avance (dorsal Vulkan).
			/// @copydetails NkIDevice::GetMaxFramesInFlight
			uint32 GetMaxFramesInFlight() const override {
				return 1;
			}

			/// @brief Donne le numéro global de l'image courante (dorsal Vulkan).
			/// @copydetails NkIDevice::GetFrameNumber
			uint64 GetFrameNumber() const override {
				return 0;
			}

			/// @brief Adapte la chaîne d'échange à une nouvelle taille de fenêtre (dorsal Vulkan).
			/// @copydetails NkIDevice::OnResize
			void OnResize(uint32, uint32) override {
			}

			/// @brief Donne l'objet natif du périphérique (VkDevice, ID3D12Device*...), pour l'interopérabilité (dorsal
			///        Vulkan).
			/// @copydetails NkIDevice::GetNativeDevice
			void *GetNativeDevice() const override {
				return nullptr;
			}

			/// @brief Donne la file de commandes native (VkQueue, ID3D12CommandQueue*...) (dorsal Vulkan).
			/// @copydetails NkIDevice::GetNativeCommandQueue
			void *GetNativeCommandQueue() const override {
				return nullptr;
			}
	};

#endif

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKVULKANDEVICE_H__
