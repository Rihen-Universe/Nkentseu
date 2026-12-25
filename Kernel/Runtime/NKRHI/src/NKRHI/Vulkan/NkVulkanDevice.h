// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkRHI_Device_VK.h — Backend Vulkan du NkIDevice
// Vulkan 1.2+ avec KHR_dynamic_rendering optionnel
// =============================================================================
/**
 * @file NkVulkanDevice.h
 * @brief Le dorsal Vulkan de NkIDevice : objets Vulkan derrière les poignées, variantes MSAA, liaisons orphelines.
 * @note Compilé seulement avec NK_RHI_VK_ENABLED. On ne crée pas ce périphérique à la main :
 *       NkDeviceFactory::CreateForApi(NK_GFX_API_VULKAN, init). Les méthodes publiques hors de NkIDevice servent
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
			VkDeviceMemory memory = VK_NULL_HANDLE;
			VkDeviceSize offset = 0;
			VkDeviceSize size = 0;
			void *mapped = nullptr;
	};

	/**
	 * @struct NkVkBuffer
	 * @brief Un tampon Vulkan tenu par le périphérique (derrière un NkBufferHandle), avec son état suivi.
	 */
	struct NkVkBuffer {
			VkBuffer buffer = VK_NULL_HANDLE;
			NkVkAllocation alloc;
			NkBufferDesc desc;
			NkResourceState state = NkResourceState::NK_ResourceState_Common;
	};

	/**
	 * @struct NkVkTexture
	 * @brief Une texture Vulkan tenue par le périphérique : image, vue, mémoire, disposition suivie.
	 * @note `isSwapchain` marque les images de la chaîne de présentation, dont la mémoire appartient à la chaîne.
	 */
	struct NkVkTexture {
			VkImage image = VK_NULL_HANDLE;
			VkImageView view = VK_NULL_HANDLE;
			NkVkAllocation alloc;
			NkTextureDesc desc;
			VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
			bool isSwapchain = false;
	};

	/**
	 * @struct NkVkSampler
	 * @brief Un échantillonneur Vulkan tenu par le périphérique.
	 */
	struct NkVkSampler {
			VkSampler sampler = VK_NULL_HANDLE;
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
					VkShaderModule module = VK_NULL_HANDLE;
					VkShaderStageFlagBits stage{};
					std::string entryPoint = "main";
			};

			NkVector<Stage> stages;
	};

	/**
	 * @struct NkVkPipeline
	 * @brief Un pipeline Vulkan : pipeline, disposition, et variantes à d'autres nombres d'échantillons.
	 * @note Les variantes MSAA sont créées à la demande (VariantePipelineEchantillons) et rangées dans `variantes`.
	 */
	struct NkVkPipeline {
			VkPipeline pipeline = VK_NULL_HANDLE;
			VkPipelineLayout layout = VK_NULL_HANDLE;
			VkDescriptorSetLayout descLayout = VK_NULL_HANDLE;
			bool isCompute = false;
			// (12/11/2026, MSAA) le nombre d'echantillons du pipeline et sa description : lie dans une passe
			// d'un autre nombre d'echantillons (la passe Geometry en MSAA), le dorsal en cree une VARIANTE a ce
			// nombre et a cette passe (le nombre d'echantillons fait partie de la compatibilite Vulkan) ;
			// variantes[0..2] : 2, 4, 8 echantillons ; [3] : 1 (un pipeline MS lie dans une passe 1x)
			uint32 samples = 1;
			NkGraphicsPipelineDesc desc;
			uint64 variantes[4] = {0, 0, 0, 0};
	};

	/**
	 * @struct NkVkRenderPass
	 * @brief Une passe de rendu Vulkan et la description qui l'a créée.
	 */
	struct NkVkRenderPass {
			VkRenderPass renderPass = VK_NULL_HANDLE;
			NkRenderPassDesc desc;
	};

	/**
	 * @struct NkVkFramebuffer
	 * @brief Un framebuffer Vulkan, sa passe, et les textures de ses vues.
	 * @note Une cible détruite le rend ORPHELIN : la passe est alors refusée (NkLiaisonsOrphelines.h).
	 */
	struct NkVkFramebuffer {
			VkFramebuffer framebuffer = VK_NULL_HANDLE;
			uint32 w = 0, h = 0;
			VkRenderPass renderPass = VK_NULL_HANDLE; // RP utilise pour creer ce fb (fallback BeginRenderPass)
			NkRenderPassHandle renderPassHandle{};	  // Handle public du meme RP (pour GetFramebufferRenderPass)
			uint32 colorCount = 0;					  // # color attachments du RP associe
			bool hasDepth = false;					  // RP a-t-il un depth attachment
			// (02/12/2026, trr23) les textures des vues du VkFramebuffer, et la verification (NkLiaisonsOrphelines.h) :
			// une cible detruite rend le framebuffer ORPHELIN, et la passe est refusee.
			uint64 texIds[9] = {};
			uint32 nTex = 0;
			uint64 generation = 0;
			bool orphelin = false;
	};

	/**
	 * @struct NkVkDescSetLayout
	 * @brief Une disposition de jeu de descripteurs Vulkan et sa description.
	 */
	struct NkVkDescSetLayout {
			VkDescriptorSetLayout layout = VK_NULL_HANDLE;
			NkDescriptorSetLayoutDesc desc;
	};

	/**
	 * @struct NkVkDescSet
	 * @brief Un jeu de descripteurs Vulkan, la réserve qui l'a donné, et ce qu'il lie (pour les liaisons orphelines).
	 * @note Au-delà de kMaxLiens éléments liés, les suivants ne sont pas suivis : limite connue.
	 */
	struct NkVkDescSet {
			VkDescriptorSet set = VK_NULL_HANDLE;
			uint64 layoutId = 0;
			VkDescriptorPool pool = VK_NULL_HANDLE; // (21/12/2026, rendu-tr-socle-21) le pool qui l'a donne : c'est a lui qu'on le rend
			// (02/12/2026, trr23) ce que le jeu lie, par identifiant (cle = liaison | element << 16) : quand une texture,
			// un tampon ou un echantillonneur est detruit, la generation du dispositif monte, et le jeu est reverifie a sa
			// prochaine liaison ; ORPHELIN, il est refuse (NkLiaisonsOrphelines.h). Au-dela de kMaxLiens elements (un
			// tableau sans liaison fixe), les suivants ne sont pas suivis : limite connue.
			/**
			 * @struct Lien
			 * @brief Une liaison suivie : la clé (liaison | élément << 16) et l'identifiant de la ressource liée.
			 */
			struct Lien {
					uint32 cle = 0;
					uint64 texId = 0;
					uint64 bufId = 0;
					uint64 sampId = 0;
			};
			static constexpr uint32 kMaxLiens = 48;
			Lien liens[kMaxLiens];
			uint32 nLiens = 0;
			uint64 generation = 0;
			bool orphelin = false;
	};

	/**
	 * @struct NkVkFenceObj
	 * @brief Une barrière Vulkan derrière un NkFenceHandle.
	 */
	struct NkVkFenceObj {
			VkFence fence = VK_NULL_HANDLE;
	};

	/**
	 * @struct NkVkFrameData
	 * @brief Ce qui appartient à une image en vol : réserve et tampon de commandes, barrière, deux sémaphores.
	 */
	struct NkVkFrameData {
			VkCommandPool cmdPool = VK_NULL_HANDLE;
			VkCommandBuffer cmdBuffer = VK_NULL_HANDLE;
			VkFence inFlightFence = VK_NULL_HANDLE;
			VkSemaphore imageAvailable = VK_NULL_HANDLE;
			VkSemaphore renderFinished = VK_NULL_HANDLE;
			bool inUse = false;
	};

	/**
	 * @class NkVulkanDevice
	 * @brief Le périphérique Vulkan : l'implantation de NkIDevice sur Vulkan 1.2 et plus.
	 * @note Fil : les créations et destructions prennent le verrou du périphérique ; l'enregistrement passe par
	 *       NkVulkanCommandBuffer. MAX_FRAMES images en vol. Créé par NkDeviceFactory.
	 */
	class NkVulkanDevice final : public NkIDevice {
		public:
			NkVulkanDevice() = default;
			~NkVulkanDevice() override;

			bool Initialize(const NkDeviceInitInfo &init) override;
			void Shutdown() override;

			bool IsValid() const override {
				return mIsValid;
			}

			NkGraphicsApi GetApi() const override {
				return NkGraphicsApi::NK_GFX_API_VULKAN;
			}

			bool IsSwapchainSrgb() const override {
				return NkSwapchainFormatIsSrgb(mInit.context.swapchainFormat);
			}

			const NkDeviceCaps &GetCaps() const override {
				return mCaps;
			}

			NkBufferHandle CreateBuffer(const NkBufferDesc &d) override;
			void DestroyBuffer(NkBufferHandle &h) override;
			bool WriteBuffer(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) override;
			bool WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) override;
			bool ReadBuffer(NkBufferHandle buf, void *out, uint64 sz, uint64 off) override;
			NkMappedMemory MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) override;
			void UnmapBuffer(NkBufferHandle buf) override;

			NkTextureHandle CreateTexture(const NkTextureDesc &d) override;
			void DestroyTexture(NkTextureHandle &h) override;
			bool WriteTexture(NkTextureHandle t, const void *p, uint32 rp) override;
			bool WriteTextureRegion(NkTextureHandle t, const void *p, uint32 x, uint32 y, uint32 z, uint32 w, uint32 h,
									uint32 d2, uint32 mip, uint32 layer, uint32 rp) override;
			bool WriteTextureRegionAsync(NkTextureHandle t, const void *p, uint32 x, uint32 y, uint32 z, uint32 w, uint32 h,
										 uint32 d2, uint32 mip, uint32 layer, uint32 rp) override; // (19/11, trr9)
			bool GenerateMipmaps(NkTextureHandle t, NkFilter f) override;

			NkSamplerHandle CreateSampler(const NkSamplerDesc &d) override;
			void DestroySampler(NkSamplerHandle &h) override;

			NkShaderHandle CreateShader(const NkShaderDesc &d) override;
			void DestroyShader(NkShaderHandle &h) override;

			NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) override;
			NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &d) override;
			void DestroyPipeline(NkPipelineHandle &h) override;

			NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &d) override;
			void DestroyRenderPass(NkRenderPassHandle &h) override;
			NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &d) override;
			void DestroyFramebuffer(NkFramebufferHandle &h) override;
			NkRenderPassHandle GetFramebufferRenderPass(NkFramebufferHandle fb) const override;

			NkFramebufferHandle GetSwapchainFramebuffer() const override {
				if (mSwapchainFBs.Empty())
					return {};
				if (mCurrentImageIdx >= mSwapchainFBs.Size())
					return {};
				return mSwapchainFBs[mCurrentImageIdx];
			}

			NkRenderPassHandle GetSwapchainRenderPass() const override {
				return mSwapchainRP;
			}

			NkGPUFormat GetSwapchainFormat() const override;

			NkGPUFormat GetSwapchainDepthFormat() const override {
				return NkGPUFormat::NK_GPUFormat_D32_Float;
			}

			uint32 GetSwapchainWidth() const override {
				return mWidth;
			}

			uint32 GetSwapchainHeight() const override {
				return mHeight;
			}

			NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) override;
			void DestroyDescriptorSetLayout(NkDescSetHandle &h) override;
			NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle layoutHandle) override;
			void FreeDescriptorSet(NkDescSetHandle &h) override;
			void UpdateDescriptorSets(const NkDescriptorWrite *w, uint32 n) override;

			NkICommandBuffer *CreateCommandBuffer(NkCommandBufferType t) override;
			void DestroyCommandBuffer(NkICommandBuffer *&cb) override;

			void Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) override;
			void SubmitAndPresent(NkICommandBuffer *cb) override;
			NkFenceHandle CreateFence(bool signaled) override;
			void DestroyFence(NkFenceHandle &h) override;
			bool WaitFence(NkFenceHandle f, uint64 timeoutNs) override;
			bool IsFenceSignaled(NkFenceHandle f) override;
			void ResetFence(NkFenceHandle f) override;
			void WaitIdle() override;

			bool BeginFrame(NkFrameContext &frame) override;
			void EndFrame(NkFrameContext &frame) override;

			uint32 GetFrameIndex() const override {
				return mFrameIndex;
			}

			uint32 GetMaxFramesInFlight() const override {
				return MAX_FRAMES;
			}

			uint64 GetFrameNumber() const override {
				return mFrameNumber;
			}

			void OnResize(uint32 w, uint32 h) override;

			// (18/11/2026, temps-reel-realiste-3) LE CHRONO GPU VULKAN, le contrat de NkOpenglTimestamp.cpp : le tampon de
			// commandes ecrit WriteTimestamp(2k) puis (2k + 1) ; GetTimestampResult(k) rend, en NANOSECONDES, le plus
			// ancien resultat disponible du chrono k et le consomme, sans jamais bloquer. Avant : aucun horodatage en
			// Vulkan (plan du 17/11, « instrument manquant »). Rien n'est cree tant que personne ne mesure.
			bool GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) override;
			float32 GetTimestampPeriodNs() override {
				return 1.f; // les resultats sont deja convertis en nanosecondes (limits.timestampPeriod)
			}
			/**
			 * @fn VkChronoEcrire
			 * @brief Écrit l'horodatage `idx` (chrono idx >> 1, début si pair, fin si impair) ; appelé par
			 *        NkVulkanCommandBuffer::WriteTimestamp.
			 * @param cb Le tampon de commandes qui enregistre (nul : rien).
			 * @param idx L'indice de requête (2k ou 2k + 1).
			 * @note La première demande crée la réserve de requêtes et n'écrit rien : la mesure commence aux images
			 *       suivantes. Carte sans horodatage : refusé une fois pour toutes, journalisé.
			 */
			void VkChronoEcrire(VkCommandBuffer cb, uint32 idx);
			/**
			 * @fn VkChronoDebutCommandes
			 * @brief Remet à zéro la tranche de requêtes de l'image courante ; appelé par NkVulkanCommandBuffer::Begin.
			 * @param cb Le tampon de commandes qui commence.
			 * @note Ne fait rien sans réserve de requêtes, ou si la tranche est déjà remise pour cette image.
			 */
			void VkChronoDebutCommandes(VkCommandBuffer cb);

			void *GetNativeDevice() const override {
				return mDevice;
			}

			void *GetNativeCommandQueue() const override {
				return mGraphicsQueue;
			}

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
			// exige l'instance en plus du device — exposée comme les autres.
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
			 * @brief La VkRenderPass qui a servi à créer un framebuffer (repli de BeginRenderPass sans passe explicite).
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
			 * @brief Le nombre d'échantillons d'une passe : celui du premier attachement couleur, sinon de la profondeur.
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
			 * @fn VariantePipelineEchantillons
			 * @brief La variante d'un pipeline graphique à `echantillons` échantillons pour la passe `rp`.
			 * @param p Le pipeline d'origine.
			 * @param echantillons 1, 2, 4 ou 8 ; une autre valeur rend `p`.
			 * @param rp La passe visée ; invalide : celle de la description d'origine.
			 * @return La variante, créée à la première demande puis gardée ; `p` lui-même s'il est inconnu, de calcul,
			 *         déjà au bon nombre, ou si la création échoue.
			 * @note La variante est rangée par nombre d'échantillons seulement : une même variante sert ensuite
			 *       quelle que soit `rp`.
			 */
			NkPipelineHandle VariantePipelineEchantillons(NkPipelineHandle p, uint32 echantillons, NkRenderPassHandle rp);
			/**
			 * @fn GetVkDescSet
			 * @brief Le VkDescriptorSet d'un jeu de descripteurs.
			 * @param id L'identifiant du NkDescSetHandle.
			 * @return Le jeu natif, VK_NULL_HANDLE si l'identifiant est inconnu.
			 */
			VkDescriptorSet GetVkDescSet(uint64 id) const;
			// (02/12/2026, trr23) LES LIAISONS ORPHELINES (NkLiaisonsOrphelines.h) : faux = le jeu (le framebuffer) lie
			// une ressource detruite ; la liaison (la passe) est alors refusee, comptee et journalisee.
			/**
			 * @fn JeuUtilisable
			 * @brief (trr23) Dit si un jeu de descripteurs peut être lié.
			 * @param setId L'identifiant du jeu.
			 * @return Faux si le jeu lie une ressource détruite (liaison refusée, comptée et journalisée) ; vrai pour
			 *         un jeu inconnu, et toujours vrai sous la contre-épreuve NkRhiLiaisonsMutation.
			 * @note Le jeu n'est revérifié que si une destruction a eu lieu depuis sa dernière vérification.
			 */
			bool JeuUtilisable(uint64 setId);
			/**
			 * @fn FramebufferUtilisable
			 * @brief (trr23) Dit si un framebuffer peut servir à une passe.
			 * @param fbId L'identifiant du framebuffer.
			 * @return Faux si une de ses cibles est détruite (passe refusée, comptée et journalisée) ; vrai pour un
			 *         framebuffer inconnu, et toujours vrai sous la contre-épreuve NkRhiLiaisonsMutation.
			 */
			bool FramebufferUtilisable(uint64 fbId);
			/**
			 * @fn LiaisonsOrphelines
			 * @brief Le nombre de liaisons orphelines vues depuis la création.
			 * @return Le compteur, jamais remis à zéro.
			 */
			uint64 LiaisonsOrphelines() const {
				return mLiaisonsOrphelines;
			}
			/**
			 * @fn ObjetsVivants
			 * @brief (trr23) Le nombre d'objets vivants, pour les bancs de fuite.
			 * @return Textures + tampons + échantillonneurs + pipelines + jeux + framebuffers.
			 */
			uint64 ObjetsVivants() const {
				return (uint64)mTextures.Size() + (uint64)mBuffers.Size() + (uint64)mSamplers.Size() +
					   (uint64)mPipelines.Size() + (uint64)mDescSets.Size() + (uint64)mFramebuffers.Size();
			}
			/**
			 * @fn VerifierResultat
			 * @brief (trr23, demande de noyaux-vitesse) Le retour d'un appel Vulkan LU : un échec devient l'erreur
			 *        nommée de NkIDevice (la première est gardée et journalisée).
			 * @param ou Le nom de l'appel vérifié (texte journalisé, relevé par RetourLu).
			 * @param r Le retour ; VK_SUCCESS, VK_TIMEOUT, VK_NOT_READY et VK_SUBOPTIMAL_KHR ne sont pas des erreurs.
			 * @return `r`, inchangé.
			 */
			VkResult VerifierResultat(const char *ou, VkResult r);
			/**
			 * @fn BancSimulerRetour
			 * @brief (trr23) Le banc des erreurs : le MÊME chemin que vkQueueSubmit, sans rien soumettre.
			 * @param ou Le nom de l'appel simulé.
			 * @param r Le retour simulé, passé à VerifierResultat.
			 */
			void BancSimulerRetour(const char *ou, VkResult r) {
				VerifierResultat(ou, r);
			}
			/**
			 * @fn RetourLu
			 * @brief (trr24, demande de noyaux-vitesse) Dit si le retour de l'appel nommé `ou` a été lu par
			 *        VerifierResultat depuis la création du périphérique.
			 * @param ou Le nom de l'appel, comparé au texte (« vkQueueSubmit (EndOneShot) »...).
			 * @return Vrai s'il a été lu. Le relevé n'est tenu qu'avec NK_RHI_RETOURS_LUS=1 (NkRhiRetoursLus) : sans
			 *         elle, toujours faux. 32 noms au plus sont relevés.
			 */
			bool RetourLu(const char *ou) const;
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
			 *       VerifierResultat.
			 */
			void EndOneShot(VkCommandBuffer cmd);

			// (13/11/2026, plan RTX etape 1) LES STRUCTURES D'ACCELERATION (NkVulkanAccel.cpp) : actives seulement avec
			// NkVulkanDesc.rayTracing et une carte qui les a ; sinon le comportement « non pris en charge » de NkIDevice
			NkAccelStructHandle CreateBottomLevelAS(const NkBlasDesc &desc) override;
			NkAccelStructHandle CreateTopLevelAS(const NkTlasDesc &desc) override;
			void DestroyAccelStruct(NkAccelStructHandle &handle) override;
			uint64 GetAccelStructSize(NkAccelStructHandle handle) const override;
			uint64 GetAccelStructDeviceAddress(NkAccelStructHandle handle) const override;

		private:
			// (13/11/2026, plan RTX etape 1) les aides des structures d'acceleration (NkVulkanAccel.cpp)
			struct NkVkAccel {
					VkAccelerationStructureKHR as = VK_NULL_HANDLE;
					VkBuffer buffer = VK_NULL_HANDLE;
					VkDeviceMemory memory = VK_NULL_HANDLE;
					uint64 taille = 0;
					uint64 adresse = 0;
					bool haut = false; ///< TLAS (sinon BLAS)
			};
			bool CarteAExtensionsRT() const;
			bool ChargerFonctionsRT();
			bool CreerTamponRT(uint64 taille, VkBufferUsageFlags usage, bool visible, VkBuffer &b, VkDeviceMemory &m, void **map);
			void DetruireTamponRT(VkBuffer &b, VkDeviceMemory &m);
			uint64 AdresseTamponRT(VkBuffer b) const;
			NkAccelStructHandle ConstruireAS(bool haut, const VkAccelerationStructureGeometryKHR &geo, uint32 primitives,
											const char *nom);
			void DetruireAccels();
			NkUnorderedMap<uint64, NkVkAccel> mAccels;
			bool mRtActif = false;
			bool mRtUpdateAfterBind = false;
			uint64 mRtAlignScratch = 256;
			PFN_vkCreateAccelerationStructureKHR mVkCreateAS = nullptr;
			PFN_vkDestroyAccelerationStructureKHR mVkDestroyAS = nullptr;
			PFN_vkGetAccelerationStructureBuildSizesKHR mVkTaillesAS = nullptr;
			PFN_vkCmdBuildAccelerationStructuresKHR mVkCmdConstruireAS = nullptr;
			PFN_vkGetAccelerationStructureDeviceAddressKHR mVkAdresseAS = nullptr;
			PFN_vkGetBufferDeviceAddress mVkAdresseTampon = nullptr;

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
			// (02/12/2026, trr23) les liaisons orphelines
			uint64 mGenerationDestructions = 1; // monte a chaque texture, tampon ou echantillonneur detruit
			uint64 mLiaisonsOrphelines = 0;
			// (02/12/2026, trr24) les appels dont le retour a ete lu (NK_RHI_RETOURS_LUS=1 seulement) : des litteraux,
			// gardes par leur adresse, journalises a l'extinction
			const char *mRetoursLus[32] = {};
			uint32 mNbRetoursLus = 0;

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
			// (21/12/2026, rendu-tr-socle-21) TOUS les pools de descripteurs. Un pool plein ne refuse plus : un autre s'ouvre, de la
			// meme taille (un pool par 12 288 jeux ; NK_VK_POOL_UNIQUE=1 : un seul, le refus d'avant, la contre-epreuve).
			NkVector<VkDescriptorPool> mDescPools;
			bool OuvrirDescPool();
			VkCommandPool mOneShotPool = VK_NULL_HANDLE;

			static constexpr uint32 MAX_FRAMES = 3;
			NkVkFrameData mFrames[MAX_FRAMES];
			uint32 mFrameIndex = 0;
			uint64 mFrameNumber = 0;
			bool mFrameAcquired = false;
			bool mFrameSubmitted = false;

			// (18/11/2026, temps-reel-realiste-3) le chrono GPU : une tranche de requetes par image en vol
			static constexpr uint32 kNkVkChronos = 64;	   ///< chronos (2 requetes chacun) par tranche
			static constexpr uint32 kNkVkChronoAnneau = 8; ///< resultats gardes par chrono entre deux lectures
			VkQueryPool mChronoPool = VK_NULL_HANDLE;
			bool mChronoRefuse = false;
			float64 mChronoPeriodeNs = 1.0;
			uint64 mChronoDebuts[MAX_FRAMES] = {}, mChronoFins[MAX_FRAMES] = {}; ///< requetes ecrites, par tranche
			bool mChronoRemis[MAX_FRAMES] = {};									  ///< tranche remise a zero dans cette image
			uint64 mChronoRes[kNkVkChronos][kNkVkChronoAnneau][2] = {};
			uint32 mChronoResN[kNkVkChronos] = {}, mChronoResLu[kNkVkChronos] = {};
			void ChronoRecolter(uint32 tranche);

			// (19/11/2026, temps-reel-realiste-9) les ecritures de texture SANS ATTENTE en vol : liberees quand leur
			// barriere de fin est passee (ecriture suivante, debut d'image, destruction de leur texture, arret)
			struct NkVkEnvoiDiffere {
					VkFence fence = VK_NULL_HANDLE;
					VkCommandBuffer cmd = VK_NULL_HANDLE;
					NkBufferHandle stage;
					uint64 tex = 0u;
					uint64 taille = 0u; ///< la taille du tampon de transit (il est garde pour un envoi suivant)
			};
			NkVector<NkVkEnvoiDiffere> mEnvoisDifferes;
			threading::NkMutex mEnvoisMutex;
			// les tampons de transit liberes, GARDES pour les envois suivants (128 Mo au plus) : ni allocation ni premiere
			// ecriture de pages a chaque envoi (le volume des sondes, 32 Mo, coutait jusqu'a 77 ms : serie z10)
			struct NkVkTransitLibre {
					NkBufferHandle h;
					uint64 taille = 0u;
			};
			NkVector<NkVkTransitLibre> mTransitsLibres;
			uint64 mTransitsLibresOctets = 0u;
			/// libere les envois finis ; `attendre` : attend ceux de la texture `tex` (0 : tous) avant
			void EnvoisDifferesRecolter(bool attendre, uint64 tex);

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
			bool Initialize(const NkDeviceInitInfo &) override {
				return false;
			}

			void Shutdown() override {
			}

			bool IsValid() const override {
				return false;
			}

			NkGraphicsApi GetApi() const override {
				return NkGraphicsApi::NK_GFX_API_VULKAN;
			}

			const NkDeviceCaps &GetCaps() const override {
				static NkDeviceCaps c;
				return c;
			}

			NkBufferHandle CreateBuffer(const NkBufferDesc &) override {
				return {};
			}

			void DestroyBuffer(NkBufferHandle &) override {
			}

			bool WriteBuffer(NkBufferHandle, const void *, uint64, uint64) override {
				return false;
			}

			bool WriteBufferAsync(NkBufferHandle, const void *, uint64, uint64) override {
				return false;
			}

			bool ReadBuffer(NkBufferHandle, void *, uint64, uint64) override {
				return false;
			}

			NkMappedMemory MapBuffer(NkBufferHandle, uint64, uint64) override {
				return {};
			}

			void UnmapBuffer(NkBufferHandle) override {
			}

			NkTextureHandle CreateTexture(const NkTextureDesc &) override {
				return {};
			}

			void DestroyTexture(NkTextureHandle &) override {
			}

			bool WriteTexture(NkTextureHandle, const void *, uint32) override {
				return false;
			}

			bool WriteTextureRegion(NkTextureHandle, const void *, uint32, uint32, uint32, uint32, uint32, uint32,
									uint32, uint32, uint32) override {
				return false;
			}

			bool GenerateMipmaps(NkTextureHandle, NkFilter) override {
				return false;
			}

			NkSamplerHandle CreateSampler(const NkSamplerDesc &) override {
				return {};
			}

			void DestroySampler(NkSamplerHandle &) override {
			}

			NkShaderHandle CreateShader(const NkShaderDesc &) override {
				return {};
			}

			void DestroyShader(NkShaderHandle &) override {
			}

			NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &) override {
				return {};
			}

			NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &) override {
				return {};
			}

			void DestroyPipeline(NkPipelineHandle &) override {
			}

			NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &) override {
				return {};
			}

			void DestroyRenderPass(NkRenderPassHandle &) override {
			}

			NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &) override {
				return {};
			}

			void DestroyFramebuffer(NkFramebufferHandle &) override {
			}

			NkRenderPassHandle GetFramebufferRenderPass(NkFramebufferHandle) const override {
				return {};
			}

			NkFramebufferHandle GetSwapchainFramebuffer() const override {
				return {};
			}

			NkRenderPassHandle GetSwapchainRenderPass() const override {
				return {};
			}

			NkGPUFormat GetSwapchainFormat() const override {
				return NkGPUFormat::NK_GPUFormat_BGRA8_SRGB;
			}

			NkGPUFormat GetSwapchainDepthFormat() const override {
				return NkGPUFormat::NK_GPUFormat_D32_Float;
			}

			uint32 GetSwapchainWidth() const override {
				return 0;
			}

			uint32 GetSwapchainHeight() const override {
				return 0;
			}

			NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &) override {
				return {};
			}

			void DestroyDescriptorSetLayout(NkDescSetHandle &) override {
			}

			NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle) override {
				return {};
			}

			void FreeDescriptorSet(NkDescSetHandle &) override {
			}

			void UpdateDescriptorSets(const NkDescriptorWrite *, uint32) override {
			}

			NkICommandBuffer *CreateCommandBuffer(NkCommandBufferType) override {
				return nullptr;
			}

			void DestroyCommandBuffer(NkICommandBuffer *&) override {
			}

			void Submit(NkICommandBuffer *const *, uint32, NkFenceHandle) override {
			}

			void SubmitAndPresent(NkICommandBuffer *) override {
			}

			NkFenceHandle CreateFence(bool) override {
				return {};
			}

			void DestroyFence(NkFenceHandle &) override {
			}

			bool WaitFence(NkFenceHandle, uint64) override {
				return false;
			}

			bool IsFenceSignaled(NkFenceHandle) override {
				return false;
			}

			void ResetFence(NkFenceHandle) override {
			}

			void WaitIdle() override {
			}

			bool BeginFrame(NkFrameContext &) override {
				return false;
			}

			void EndFrame(NkFrameContext &) override {
			}

			uint32 GetFrameIndex() const override {
				return 0;
			}

			uint32 GetMaxFramesInFlight() const override {
				return 1;
			}

			uint64 GetFrameNumber() const override {
				return 0;
			}

			void OnResize(uint32, uint32) override {
			}

			void *GetNativeDevice() const override {
				return nullptr;
			}

			void *GetNativeCommandQueue() const override {
				return nullptr;
			}
	};

#endif

} // namespace nkentseu
