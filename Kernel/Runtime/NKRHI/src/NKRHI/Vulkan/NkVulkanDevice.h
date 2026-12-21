#pragma once
// =============================================================================
// NkRHI_Device_VK.h — Backend Vulkan du NkIDevice
// Vulkan 1.2+ avec KHR_dynamic_rendering optionnel
// =============================================================================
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

	struct NkVkAllocation {
			VkDeviceMemory memory = VK_NULL_HANDLE;
			VkDeviceSize offset = 0;
			VkDeviceSize size = 0;
			void *mapped = nullptr;
	};

	struct NkVkBuffer {
			VkBuffer buffer = VK_NULL_HANDLE;
			NkVkAllocation alloc;
			NkBufferDesc desc;
			NkResourceState state = NkResourceState::NK_COMMON;
	};

	struct NkVkTexture {
			VkImage image = VK_NULL_HANDLE;
			VkImageView view = VK_NULL_HANDLE;
			NkVkAllocation alloc;
			NkTextureDesc desc;
			VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
			bool isSwapchain = false;
	};

	struct NkVkSampler {
			VkSampler sampler = VK_NULL_HANDLE;
	};

	struct NkVkShader {
			struct Stage {
					VkShaderModule module = VK_NULL_HANDLE;
					VkShaderStageFlagBits stage{};
					std::string entryPoint = "main";
			};

			NkVector<Stage> stages;
	};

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

	struct NkVkRenderPass {
			VkRenderPass renderPass = VK_NULL_HANDLE;
			NkRenderPassDesc desc;
	};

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

	struct NkVkDescSetLayout {
			VkDescriptorSetLayout layout = VK_NULL_HANDLE;
			NkDescriptorSetLayoutDesc desc;
	};

	struct NkVkDescSet {
			VkDescriptorSet set = VK_NULL_HANDLE;
			uint64 layoutId = 0;
			VkDescriptorPool pool = VK_NULL_HANDLE; // (21/12/2026, rendu-tr-socle-21) le pool qui l'a donne : c'est a lui qu'on le rend
			// (02/12/2026, trr23) ce que le jeu lie, par identifiant (cle = liaison | element << 16) : quand une texture,
			// un tampon ou un echantillonneur est detruit, la generation du dispositif monte, et le jeu est reverifie a sa
			// prochaine liaison ; ORPHELIN, il est refuse (NkLiaisonsOrphelines.h). Au-dela de kMaxLiens elements (un
			// tableau sans liaison fixe), les suivants ne sont pas suivis : limite connue.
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

	struct NkVkFenceObj {
			VkFence fence = VK_NULL_HANDLE;
	};

	struct NkVkFrameData {
			VkCommandPool cmdPool = VK_NULL_HANDLE;
			VkCommandBuffer cmdBuffer = VK_NULL_HANDLE;
			VkFence inFlightFence = VK_NULL_HANDLE;
			VkSemaphore imageAvailable = VK_NULL_HANDLE;
			VkSemaphore renderFinished = VK_NULL_HANDLE;
			bool inUse = false;
	};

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
				return NkGPUFormat::NK_D32_FLOAT;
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
			void VkChronoEcrire(VkCommandBuffer cb, uint32 idx); ///< NkVulkanCommandBuffer::WriteTimestamp
			void VkChronoDebutCommandes(VkCommandBuffer cb);	 ///< NkVulkanCommandBuffer::Begin : la remise a zero

			void *GetNativeDevice() const override {
				return mDevice;
			}

			void *GetNativeCommandQueue() const override {
				return mGraphicsQueue;
			}

			void *GetNativePhysicalDevice() const override {
				return mPhysicalDevice;
			}

			VkDevice GetVkDevice() const {
				return mDevice;
			}

			// XR : la liaison de session OpenXR (XrGraphicsBindingVulkanKHR)
			// exige l'instance en plus du device — exposée comme les autres.
			VkInstance GetVkInstance() const {
				return mInstance;
			}

			uint32 GetGraphicsQueueFamilyIndex() const {
				return mGraphicsFamily;
			}

			VkRenderPass GetVkRP(uint64 id) const {
				return GetVkRenderPass(id);
			}

			VkRenderPass GetVkRenderPass(uint64 id) const;
			uint32 GetVkRenderPassColorCount(uint64 id) const;
			bool GetVkRenderPassHasDepth(uint64 id) const;
			VkFramebuffer GetVkFB(uint64 id) const;
			// Accessors lis a NkVkFramebuffer (utilises pour le fallback BeginRenderPass
			// sans RP explicite : on retrouve le RP/info au moment du draw via le fb).
			VkRenderPass GetVkFramebufferRenderPass(uint64 id) const;
			uint32 GetVkFramebufferColorCount(uint64 id) const;
			bool GetVkFramebufferHasDepth(uint64 id) const;
			VkBuffer GetVkBuffer(uint64 id) const;
			VkImage GetVkImage(uint64 id) const;
			VkImageView GetVkImageView(uint64 id) const;
			VkSampler GetVkSampler(uint64 id) const;
			VkPipeline GetVkPipeline(uint64 id) const;
			VkPipelineLayout GetVkPipelineLayout(uint64 id) const;
			// (12/11/2026, MSAA) les echantillons d'une passe (ses attachements), d'un framebuffer, d'un pipeline ;
			// la variante d'un pipeline a `echantillons` pour la passe `rp` (creee a la premiere demande)
			uint32 GetVkRenderPassSamples(uint64 id) const;
			uint32 GetVkFramebufferSamples(uint64 id) const;
			uint32 GetVkPipelineSamples(uint64 id) const;
			NkPipelineHandle VariantePipelineEchantillons(NkPipelineHandle p, uint32 echantillons, NkRenderPassHandle rp);
			VkDescriptorSet GetVkDescSet(uint64 id) const;
			// (02/12/2026, trr23) LES LIAISONS ORPHELINES (NkLiaisonsOrphelines.h) : faux = le jeu (le framebuffer) lie
			// une ressource detruite ; la liaison (la passe) est alors refusee, comptee et journalisee.
			bool JeuUtilisable(uint64 setId);
			bool FramebufferUtilisable(uint64 fbId);
			uint64 LiaisonsOrphelines() const {
				return mLiaisonsOrphelines;
			}
			/// @brief (trr23) Les objets vivants (textures, tampons, echantillonneurs, pipelines, jeux, framebuffers).
			uint64 ObjetsVivants() const {
				return (uint64)mTextures.Size() + (uint64)mBuffers.Size() + (uint64)mSamplers.Size() +
					   (uint64)mPipelines.Size() + (uint64)mDescSets.Size() + (uint64)mFramebuffers.Size();
			}
			/// @brief (trr23, demande de noyaux-vitesse) Le retour d'un appel Vulkan LU : un echec devient l'erreur nommee
			/// de NkIDevice (la premiere, journalisee). Rend r.
			VkResult VerifierResultat(const char *ou, VkResult r);
			/// @brief (trr23) Le banc des erreurs : le MEME chemin que vkQueueSubmit, sans rien soumettre.
			void BancSimulerRetour(const char *ou, VkResult r) {
				VerifierResultat(ou, r);
			}
			/// @brief (trr24, demande de noyaux-vitesse) Vrai si le retour de l'appel nomme `ou` a ete lu par
			/// VerifierResultat depuis la creation du dispositif. Le releve n'est tenu qu'avec NK_RHI_RETOURS_LUS=1
			/// (NkRhiRetoursLus) : sans elle, rend toujours faux.
			/// @param ou le nom de l'appel, compare au texte (« vkQueueSubmit (EndOneShot) »...).
			bool RetourLu(const char *ou) const;
			bool IsComputePipeline(uint64 id) const;
			NkTextureDesc GetTextureDesc(uint64 id) const;
			NkBufferDesc GetBufferDesc(uint64 id) const;

			VkCommandBuffer BeginOneShot();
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
				return NkGPUFormat::NK_BGRA8_SRGB;
			}

			NkGPUFormat GetSwapchainDepthFormat() const override {
				return NkGPUFormat::NK_D32_FLOAT;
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
