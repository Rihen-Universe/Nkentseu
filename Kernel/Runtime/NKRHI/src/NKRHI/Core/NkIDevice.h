#pragma once
// =============================================================================
// NkIDevice.h
// Interface abstraite du device RHI — le coeur de la couche 1.
//
// Le NkIDevice est LA porte d'entrée de toutes les opérations GPU :
//   - Création/destruction de toutes les ressources
//   - Création des command buffers
//   - Soumission et synchronisation
//   - Upload/Download de données
//   - Informations sur les capacités GPU
//
// Architecture :
//   NkIGraphicsContext (couche 0)  →  NkIDevice (couche 1)
//
// Un NkIDevice est créé depuis un NkIGraphicsContext existant.
// Il partage le même device natif (VkDevice, ID3D12Device, etc.)
// sans en créer un nouveau — zéro overhead de création.
//
// Thread safety :
//   - CreateXxx / DestroyXxx : thread-safe (mutex interne par défaut)
//   - CreateCommandBuffer     : thread-safe
//   - Submit                  : sérialisé par queue interne
//   - Map/Unmap               : thread-safe
// =============================================================================
#include "NkDescs.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NkDeviceInitInfo.h"
#include "NkContextInfo.h"

namespace nkentseu {
	class NkISwapchain;
}

namespace nkentseu {

	// =============================================================================
	// Capacités du device
	// =============================================================================
	struct NkDeviceCaps {
			// Limites
			uint32 maxTextureDim2D = 0;
			uint32 maxTextureDim3D = 0;
			uint32 maxTextureCubeSize = 0;
			uint32 maxTextureArrayLayers = 0;
			uint32 maxColorAttachments = 8;
			uint32 maxUniformBufferRange = 65536;
			uint32 maxStorageBufferRange = 0;
			uint32 maxPushConstantBytes = 128;
			uint32 maxVertexAttributes = 16;
			uint32 maxVertexBindings = 16;
			uint32 maxComputeGroupSizeX = 1024;
			uint32 maxComputeGroupSizeY = 1024;
			uint32 maxComputeGroupSizeZ = 64;
			uint32 maxComputeSharedMemory = 32768;
			/// (02/12/2026, trr23, demande de noyaux-vitesse) le nombre MAXIMAL de groupes d'un Dispatch, par axe
			/// (Vulkan : maxComputeWorkGroupCount ; DX11 et DX12 : 65535 par axe, D3D11_CS_DISPATCH_MAX_THREAD_GROUPS_
			/// PER_DIMENSION ; OpenGL : GL_MAX_COMPUTE_WORK_GROUP_COUNT ; Metal et logiciel : la valeur par defaut).
			uint32 maxComputeWorkGroupCountX = 65535;
			uint32 maxComputeWorkGroupCountY = 65535;
			uint32 maxComputeWorkGroupCountZ = 65535;
			uint32 maxDescriptorSets = 4;
			uint32 maxSamplerAnisotropy = 16;
			// Combien d'echantillonneurs l'etage FRAGMENT peut adresser.
			// AJOUTE LE 2026-09-02, et c'est le champ qui manquait : cette
			// structure portait 16 limites, aucune n'etait celle-ci -- donc le
			// moteur ne POUVAIT PAS s'adapter a la seule limite qui ait casse une
			// cible (PBR : 17 demandes, WebGL2 en accorde 16, ecran vide).
			// Une capacite qu'on n'interroge pas ne peut porter aucune doublure.
			// Defaut = 16 : ce n'est pas un zero par defaut, c'est une valeur
			// DECIDEE -- le minimum garanti par WebGL2/GLES 3.0. Un backend qui
			// echoue a repondre laisse donc la valeur la plus CONTRAIGNANTE, pas
			// la plus optimiste.
			uint32 maxFragmentTextureUnits = 16;
			uint32 minUniformBufferAlign = 256;
			uint32 minStorageBufferAlign = 16;
			uint64 vramBytes = 0;

			// Fonctionnalités
			bool tessellationShaders = false;
			bool geometryShaders = false;
			bool meshShaders = false; // DX12/VK 1.2+/Metal 3
			bool computeShaders = false;
			bool drawIndirect = false;
			bool drawIndirectCount = false; // DX12/VK 1.2+
			bool multiDrawIndirect = false;
			bool indirectDispatch = false; // compute DispatchIndirect
			bool bindlessTextures = false; // DX12/VK descriptor indexing
			bool rayTracing = false;	   // DX12 DXR / VK KHR_ray_tracing
			// (13/11/2026, plan RTX etape 1) les structures d'acceleration (BLAS, TLAS) se construisent et un nuanceur
			// de calcul les traverse par rayQuery. Rempli par Vulkan quand NkVulkanDesc.rayTracing est demande et que la
			// carte a VK_KHR_acceleration_structure + VK_KHR_ray_query ; faux partout ailleurs. rayTracing le suit.
			bool rayQuery = false;
			bool variableRateShading = false;
			bool conservativeRasterization = false;
			bool depthClipControl = false;
			bool shaderFloat16 = false;
			bool shaderInt16 = false;
			bool shaderAtomicInt64 = false;
			bool shaderAtomicFloat = false;
			bool timestampQueries = false;
			bool pipelineStats = false;
			bool multiViewport = false;
			bool independentBlend = false;
			bool logicOp = false;
			bool textureCompressionBC = false;
			bool textureCompressionETC2 = false;
			bool textureCompressionASTC = false;
			bool nonPowerOfTwoTextures = true;
			bool mipGenInShader = true;

			// MSAA supportés
			bool msaa2x = false;
			bool msaa4x = false;
			bool msaa8x = false;
			bool msaa16x = false;

			// =====================================================================
			// LE CONTRAT D'ECHANTILLONNAGE — deux questions, et elles sont DISTINCTES
			// =====================================================================
			// EXPRIMABLE : la valeur existe dans l'enum NkSampleCount.
			// HONORABLE  : ce peripherique sait reellement la rendre.
			//
			// Les confondre est un mensonge a echeance, et il est DEJA la :
			//   - NkSampleCount declare NK_S32 et NK_S64. Ils sont EXPRIMABLES.
			//     AUCUN backend ne les honore.
			//   - NkVulkanDevice::ToVkSamples() est un switch dont le default: rend
			//     VK_SAMPLE_COUNT_1_BIT. Demander 32, 64 — ou 3 par un cast depuis un
			//     entier de configuration, ce que permet NkRendererConfig::msaaSamples —
			//     donne donc UN echantillon : sans erreur, sans journal, sans retour.
			//     L'appelant croit avoir du MSAA et n'en a pas. C'est exactement
			//     « un repli qui preserve success n'est pas un repli, c'est un mensonge ».
			//     (25/12/2026) Fermé pour les textures : NkVulkanDevice::CreateTexture refuse (journal,
			//     handle nul) tout nombre que SupportsSamples refuse, et QueryCaps lit les drapeaux sur la
			//     carte au lieu de les fabriquer (banc NkMsaaVulkanCheck : 9 OK / 0 FAIL).
			//
			// Cette fonction rend la question DICIBLE avant quelle atteigne un backend.
			// Elle ne corrige pas ToVkSamples — elle permet de ne jamais l'appeler avec
			// une valeur quil va trahir en silence.
			//
			// ⚠️ C'est une REGLE, pas une liste : « puissance de deux » et « le drapeau
			// correspondant » se verifient par calcul. Le banc NkMsaaContractCheck
			// enumere les 16 combinaisons de drapeaux, donc un drapeau ajoute sans
			// case correspondant est DIT, il ne passe pas.
			bool SupportsSamples(NkSampleCount s) const {
				// UNE SEULE REGLE, EXPRIMEE UNE SEULE FOIS.
				// ⚠️ La premiere version portait EN PLUS une garde explicite
				// « n est-il une puissance de deux ? ». Elle etait REDONDANTE : le
				// default: ci-dessous refuse deja 0, 3, 5, 6, 7, 32, 64, 100...
				// MESURE : retirer cette garde ne faisait tomber AUCUN cas du banc
				// NkMsaaContractCheck — ni en build incremental, ni en table rase.
				// Deux protections pour le meme cas rendent le banc incapable de dire
				// LAQUELLE tient, et laissent une des deux etre du code que rien ne
				// peut prouver juste.
				switch (static_cast<uint32>(s)) {
					case 1: return true; // pas de MSAA : toujours honorable
					case 2: return msaa2x;
					case 4: return msaa4x;
					case 8: return msaa8x;
					case 16: return msaa16x;
					// 0, 3, 5, 7... : inexprimables. 32, 64 : exprimables, jamais honorables.
					default: return false;
				}
			}

			// Le plus grand nombre d'echantillons que ce peripherique honore.
			// ⚠️ Etait recopie a la main dans GetContextInfo() : une seule source
			// desormais, sinon les deux divergent le jour ou un drapeau s'ajoute.
			uint32 MaxSamples() const {
				if (msaa16x) return 16u;
				if (msaa8x) return 8u;
				if (msaa4x) return 4u;
				if (msaa2x) return 2u;
				return 1u;
			}
	};

	// =============================================================================
	// Infos d'upload (pour NkIDevice::WriteBuffer/WriteTexture)
	// =============================================================================
	struct NkMappedMemory {
			void *ptr = nullptr;
			uint64 size = 0;
			uint32 rowPitch = 0;
			uint32 depthPitch = 0;

			bool IsValid() const {
				return ptr != nullptr;
			}
	};

	// =============================================================================
	// Frame context (synchronisation par frame en vol)
	// =============================================================================
	struct NkFrameContext {
			uint32 frameIndex = 0;	  // 0..maxFramesInFlight-1
			uint64 frameNumber = 0;	  // compteur global croissant
			NkFenceHandle frameFence; // signalé quand le GPU a fini ce frame
	};

	// NkISwapchain — esquissée dans NkISwapchain.h (interface multi-fenêtre optionnelle), rangé le 25/12/2026 dans
	// NKRHI/hors_service/ : il ne compilait pas et personne ne l'incluait (voir son LISEZMOI.md).
	// Pour le cas standard mono-fenêtre, le device gère son swapchain en interne
	// via BeginFrame / SubmitAndPresent / EndFrame / OnResize.

	// =============================================================================
	// NkIDevice — interface abstraite complète
	// =============================================================================
	class NkIDevice {
		public:
			virtual ~NkIDevice() = default;

			// ── Cycle de vie ─────────────────────────────────────────────────────────
			// Créer depuis un bloc d'init backend-agnostic.
			virtual bool Initialize(const NkDeviceInitInfo &init) = 0;
			virtual void Shutdown() = 0;
			virtual bool IsValid() const = 0;
			virtual NkGraphicsApi GetApi() const = 0;

			// Le swapchain applique-t-il l'encodage gamma sRGB à la présentation ?
			// (dépend de NkContextDesc::swapchainFormat, cf. NkSwapchainFormat). Sert au
			// tonemap : si true → gamma=1.0 (le swapchain encode), sinon gamma manuel.
			// Défaut false (UNORM, comportement par défaut Nkentseu).
			virtual bool IsSwapchainSrgb() const {
				return false;
			}

			virtual const NkDeviceCaps &GetCaps() const = 0;

			virtual NkContextInfo GetContextInfo() const {
				NkContextInfo info{};
				info.api = GetApi();
				const NkDeviceCaps &caps = GetCaps();
				info.vramMB = static_cast<uint32>(caps.vramBytes / (1024ull * 1024ull));
				info.computeSupported = caps.computeShaders;
				info.maxTextureSize = caps.maxTextureDim2D;
				info.maxMSAASamples = caps.MaxSamples();
				info.windowWidth = GetSwapchainWidth();
				info.windowHeight = GetSwapchainHeight();
				return info;
			}

			// =========================================================================
			// Buffers
			// =========================================================================
			virtual NkBufferHandle CreateBuffer(const NkBufferDesc &desc) = 0;
			virtual void DestroyBuffer(NkBufferHandle &handle) = 0;

			// Upload synchrone depuis CPU (bloque jusqu'à completion)
			virtual bool WriteBuffer(NkBufferHandle buf, const void *data, uint64 size, uint64 offset = 0) = 0;

			// Upload via staging buffer (async, non-bloquant)
			virtual bool WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 size, uint64 offset = 0) = 0;

			// Readback synchrone (bloque)
			virtual bool ReadBuffer(NkBufferHandle buf, void *out, uint64 size, uint64 offset = 0) = 0;

			// Map/Unmap (pour Upload/Readback buffers)
			virtual NkMappedMemory MapBuffer(NkBufferHandle buf, uint64 offset = 0, uint64 size = 0) = 0;
			virtual void UnmapBuffer(NkBufferHandle buf) = 0;

			// =========================================================================
			// Textures
			// =========================================================================
			virtual NkTextureHandle CreateTexture(const NkTextureDesc &desc) = 0;
			virtual void DestroyTexture(NkTextureHandle &handle) = 0;

			// Upload d'une texture 2D entière (mip 0, layer 0)
			virtual bool WriteTexture(NkTextureHandle tex, const void *pixels, uint32 rowPitch = 0) = 0;

			// Upload d'un mip/layer spécifique
			virtual bool WriteTextureRegion(NkTextureHandle tex, const void *pixels, uint32 x, uint32 y, uint32 z,
											uint32 width, uint32 height, uint32 depth, uint32 mipLevel = 0,
											uint32 arrayLayer = 0, uint32 rowPitch = 0) = 0;

			// (19/11/2026, temps-reel-realiste-9) La meme ecriture, SANS ATTENDRE que la carte l'ait faite : les pixels
			// sont recopies avant le retour, la copie part sur la file de l'image, et ce qui est soumis apres la voit.
			// Vulkan l'implemente (tampon de transit libere quand sa barriere de fin est passee) ; par defaut, les autres
			// dorsaux font l'ecriture ordinaire.
			virtual bool WriteTextureRegionAsync(NkTextureHandle tex, const void *pixels, uint32 x, uint32 y, uint32 z,
												 uint32 width, uint32 height, uint32 depth, uint32 mipLevel = 0,
												 uint32 arrayLayer = 0, uint32 rowPitch = 0) {
				return WriteTextureRegion(tex, pixels, x, y, z, width, height, depth, mipLevel, arrayLayer, rowPitch);
			}

			// Génération automatique des mip-maps (synchrone)
			virtual bool GenerateMipmaps(NkTextureHandle tex, NkFilter filter = NkFilter::NK_LINEAR) = 0;

			// Combien de televersements de texture COMPRESSEE le pilote a refuses
			// depuis le debut. Zero par defaut : un dorsal qui ne compte pas rend
			// zero, et c'est honnete tant qu'il ne pretend pas le contraire.
			//
			// 🔴 Existe parce que le 2026-09-05, vingt-cinq refus consecutifs sont
			// passes inaperçus : le chiffre de chargement s'ameliorait, l'image
			// etait noire, et rien ne comptait. Un appel qui echoue sans compteur
			// est un appel qui reussit, du point de vue de celui qui mesure.
			[[nodiscard]] virtual uint32 GetCompressedUploadErrors() const {
				return 0u;
			}

			// =========================================================================
			// Samplers
			// =========================================================================
			virtual NkSamplerHandle CreateSampler(const NkSamplerDesc &desc) = 0;
			virtual void DestroySampler(NkSamplerHandle &handle) = 0;

			// =========================================================================
			// Shaders
			// =========================================================================
			virtual NkShaderHandle CreateShader(const NkShaderDesc &desc) = 0;
			virtual void DestroyShader(NkShaderHandle &handle) = 0;

			// =========================================================================
			// Pipelines (compilés et cachés)
			// =========================================================================
			virtual NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &desc) = 0;
			virtual NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &desc) = 0;
			virtual void DestroyPipeline(NkPipelineHandle &handle) = 0;

			// Pipeline cache — sérialise/désérialise le cache compilé sur disque
			// Permet de sauter la recompilation au prochain lancement
			virtual bool SavePipelineCache(const char *path) {
				(void)path;
				return false;
			}

			virtual bool LoadPipelineCache(const char *path) {
				(void)path;
				return false;
			}

			// =========================================================================
			// Render Passes & Framebuffers
			// =========================================================================
			virtual NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &desc) = 0;
			virtual void DestroyRenderPass(NkRenderPassHandle &handle) = 0;

			virtual NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &desc) = 0;
			virtual void DestroyFramebuffer(NkFramebufferHandle &handle) = 0;

			// Recupere le RP associe a un fb. En Vulkan : retourne le RP utilise
			// pour creer ce fb (soit fourni par fbd.renderPass, soit auto-cree par
			// CreateFramebuffer si rp.id==0). Permet aux sous-systemes ecrits
			// GL-style (NkShadowSystem) de recuperer le RP implicite et de le
			// passer aux pipelines qui rendent dans ce fb. En GL/Software :
			// retourne {} (concept inutile, GL n'a pas de renderPass concret).
			// Defaut non-pur pour ne pas obliger tous les backends a override.
			virtual NkRenderPassHandle GetFramebufferRenderPass(NkFramebufferHandle /*fb*/) const {
				return {};
			}

			// DEPRECATED — utiliser NkISwapchain::GetCurrentFramebuffer() / Resize() etc.
			// Conservé pour compatibilité arrière des backends existants.

			// Framebuffer du swapchain (fenêtre principale) pour le frame courant
			virtual NkFramebufferHandle GetSwapchainFramebuffer() const = 0;
			virtual NkRenderPassHandle GetSwapchainRenderPass() const = 0;
			virtual NkGPUFormat GetSwapchainFormat() const = 0;
			virtual NkGPUFormat GetSwapchainDepthFormat() const = 0;
			virtual uint32 GetSwapchainWidth() const = 0;
			virtual uint32 GetSwapchainHeight() const = 0;

			// =========================================================================
			// Descriptor Sets
			// =========================================================================
			// Layout (schéma de binding — partagé entre plusieurs sets)
			virtual NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &desc) = 0;
			virtual void DestroyDescriptorSetLayout(NkDescSetHandle &handle) = 0;

			// Set (instance concrète d'un layout, mise à jour avec les vraies ressources)
			virtual NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle layoutHandle) = 0;
			virtual void FreeDescriptorSet(NkDescSetHandle &handle) = 0;

			// Écrire les ressources dans le set
			virtual void UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 count) = 0;

			// Shortcut pour un seul buffer uniform
			void BindUniformBuffer(NkDescSetHandle set, uint32 binding, NkBufferHandle buf, uint64 range = 0) {
				NkDescriptorWrite w{};
				w.set = set;
				w.binding = binding;
				w.type = NkDescriptorType::NK_UNIFORM_BUFFER;
				w.buffer = buf;
				w.bufferRange = range;
				UpdateDescriptorSets(&w, 1);
			}

			// Shortcut texture + sampler
			void BindTextureSampler(NkDescSetHandle set, uint32 binding, NkTextureHandle tex, NkSamplerHandle samp) {
				NkDescriptorWrite w{};
				w.set = set;
				w.binding = binding;
				w.type = NkDescriptorType::NK_COMBINED_IMAGE_SAMPLER;
				w.texture = tex;
				w.sampler = samp;
				UpdateDescriptorSets(&w, 1);
			}

			// =========================================================================
			// Command Buffers
			// =========================================================================
			virtual NkICommandBuffer *
			CreateCommandBuffer(NkCommandBufferType type = NkCommandBufferType::NK_GRAPHICS) = 0;
			virtual void DestroyCommandBuffer(NkICommandBuffer *&cb) = 0;

			// =========================================================================
			// Soumission & Synchronisation
			// =========================================================================
			// Soumettre un ou plusieurs command buffers
			virtual void Submit(NkICommandBuffer *const *cbs, uint32 count,
								NkFenceHandle signalFence = NkFenceHandle::Null()) = 0;

			// Soumettre et présenter en une seule opération (cas le plus courant)
			virtual void SubmitAndPresent(NkICommandBuffer *cb) = 0;

			// Synchronisation CPU/GPU
			virtual NkFenceHandle CreateFence(bool signaled = false) = 0;
			virtual void DestroyFence(NkFenceHandle &handle) = 0;
			virtual bool WaitFence(NkFenceHandle fence, uint64 timeoutNs = UINT64_MAX) = 0;
			virtual bool IsFenceSignaled(NkFenceHandle fence) = 0;
			virtual void ResetFence(NkFenceHandle fence) = 0;

			// Attendre que TOUT le GPU soit idle (flush complet — utiliser avec parcimonie)
			virtual void WaitIdle() = 0;

			// =========================================================================
			// Frame management (triple buffering, frame index, etc.)
			// =========================================================================
			virtual bool BeginFrame(NkFrameContext &frame) = 0;
			virtual void EndFrame(NkFrameContext &frame) = 0;
			virtual uint32 GetFrameIndex() const = 0;
			virtual uint32 GetMaxFramesInFlight() const = 0;
			virtual uint64 GetFrameNumber() const = 0;

			// =========================================================================
			// Resize (fenêtre redimensionnée)
			// =========================================================================
			virtual void OnResize(uint32 width, uint32 height) = 0;

			// Mobile (Android/HarmonyOS) : l'OS peut DETRUIRE et RECREER la fenetre
			// native (mise en arriere-plan, relayout plein ecran/immersif, splash).
			// La surface de presentation du device (surface EGL, swapchain) pointe
			// alors sur une fenetre morte : le rendu continue "avec succes" mais
			// plus rien n'atteint l'ecran. L'application doit rappeler cette
			// methode avec le NkSurfaceDesc COURANT (window.GetSurfaceDesc()) a
			// chaque NkWindowShownEvent ; le device re-attache sa surface si la
			// fenetre native a change (no-op sinon, et no-op sur desktop ou la
			// surface ne change jamais).
			virtual bool RecreateSurface(const NkSurfaceDesc &surf) {
				(void)surf;
				return true;
			}

			// =========================================================================
			// Queries GPU (timing, stats pipeline)
			// =========================================================================
			virtual void BeginTimestampQuery(uint32 index) {
			}

			virtual void EndTimestampQuery(uint32 index) {
			}

			virtual bool GetTimestampResults(uint64 *outNs, uint32 count) {
				return false;
			}

			virtual float32 GetTimestampPeriodNs() {
				return 1.f;
			}

			// =========================================================================
			// (13/11/2026, plan RTX etape 1) LES STRUCTURES D'ACCELERATION (lancer de rayons materiel)
			// =========================================================================
			// Par defaut : NON PRIS EN CHARGE -- poignee nulle, taille et adresse 0 (DX11, DX12 avant DXR, OpenGL, Metal,
			// logiciel, et Vulkan sans NkVulkanDesc.rayTracing). La construction est SYNCHRONE (le dispositif attend la
			// fin) ; une TLAS reference ses BLAS par adresse : detruire une BLAS avant la TLAS qui l'emploie est une faute.
			virtual NkAccelStructHandle CreateBottomLevelAS(const NkBlasDesc & /*desc*/) {
				return NkAccelStructHandle::Null();
			}
			virtual NkAccelStructHandle CreateTopLevelAS(const NkTlasDesc & /*desc*/) {
				return NkAccelStructHandle::Null();
			}
			virtual void DestroyAccelStruct(NkAccelStructHandle &handle) {
				handle = NkAccelStructHandle::Null();
			}
			/// la taille de la structure en memoire de la carte (octets)
			virtual uint64 GetAccelStructSize(NkAccelStructHandle /*handle*/) const {
				return 0;
			}
			/// l'adresse de la structure sur la carte (ce qu'une instance de TLAS reference)
			virtual uint64 GetAccelStructDeviceAddress(NkAccelStructHandle /*handle*/) const {
				return 0;
			}

			// =========================================================================
			// Accès natif (pour interop, extensions, débogage)
			// =========================================================================
			virtual void *GetNativeDevice() const = 0; // VkDevice, ID3D12Device*, etc.
			virtual void *GetNativeCommandQueue() const = 0;

			virtual void *GetNativePhysicalDevice() const {
				return nullptr;
			}

			virtual void DestroyGpuSemaphore(NkSemaphoreHandle &h) {
				h.id = 0;
			}

			// =========================================================================
			// Statistiques et débogage
			// =========================================================================
			struct FrameStats {
					uint32 drawCalls = 0, dispatchCalls = 0;
					uint32 triangles = 0, vertices = 0;
					uint32 pipelineChanges = 0, descriptorSetChanges = 0;
					uint64 gpuMemoryUsedBytes = 0;
					float32 gpuTimeMs = 0.f;
					float32 cpuSubmitTimeMs = 0.f;
			};

			virtual const FrameStats &GetLastFrameStats() const {
				static FrameStats s;
				return s;
			}

			virtual void ResetFrameStats() {
			}

			// =========================================================================
			// (02/12/2026, trr23, demande de noyaux-vitesse) LES ERREURS DU PERIPHERIQUE, jamais un silence : le retour
			// d'une soumission (vkQueueSubmit, la presentation, l'attente d'une barriere, le retrait DX11/DX12) est lu ;
			// la PREMIERE erreur est gardee, nommee, et journalisee au niveau erreur (une fois). Un appareil perdu le
			// reste : l'application le lit ici au lieu de deviner.
			// =========================================================================
			enum class NkErreurPeripherique : uint32 {
				NK_AUCUNE = 0,			   ///< tout va bien
				NK_PERIPHERIQUE_PERDU = 1, ///< VK_ERROR_DEVICE_LOST, DXGI_ERROR_DEVICE_REMOVED / HUNG / RESET
				NK_MEMOIRE_EPUISEE = 2,	   ///< VK_ERROR_OUT_OF_*_MEMORY, E_OUTOFMEMORY
				NK_SOUMISSION_REFUSEE = 3  ///< tout autre echec d'une soumission
			};

			/// @brief La premiere erreur du peripherique (NK_AUCUNE tant que tout va bien).
			NkErreurPeripherique GetErreurPeripherique() const {
				return mErreurPeripherique;
			}

			/// @brief Le texte de la premiere erreur : son nom, l'appel qui l'a rendue et le code du dorsal (vide sinon).
			const char *GetErreurPeripheriqueTexte() const {
				return mErreurPeripheriqueTexte;
			}

			/// @brief Le nom court d'une erreur du peripherique (« aucune », « peripherique perdu »...).
			static const char *NomErreurPeripherique(NkErreurPeripherique e) {
				switch (e) {
					case NkErreurPeripherique::NK_AUCUNE:
						return "aucune";
					case NkErreurPeripherique::NK_PERIPHERIQUE_PERDU:
						return "peripherique perdu";
					case NkErreurPeripherique::NK_MEMOIRE_EPUISEE:
						return "memoire epuisee";
					default:
						return "soumission refusee";
				}
			}

		protected:
			/// @brief Garde la PREMIERE erreur (les suivantes ne l'ecrasent pas) et rend vrai si c'est elle.
			/// @param e l'erreur ; @param ou l'appel du dorsal (« vkQueueSubmit »...) ; @param code son code brut.
			bool NoterErreurPeripherique(NkErreurPeripherique e, const char *ou, int64 code) {
				if (e == NkErreurPeripherique::NK_AUCUNE || mErreurPeripherique != NkErreurPeripherique::NK_AUCUNE)
					return false;
				mErreurPeripherique = e;
				// le texte, sans la bibliotheque du C : « <nom> (<ou>, code 0x<hex>) »
				uint32 n = 0;
				auto ajouter = [&](const char *s) {
					while (s && *s && n + 1 < sizeof(mErreurPeripheriqueTexte))
						mErreurPeripheriqueTexte[n++] = *s++;
				};
				ajouter(NomErreurPeripherique(e));
				ajouter(" (");
				ajouter(ou);
				ajouter(", code 0x");
				const uint64 v = (uint64)code;
				for (int32 k = 15; k >= 0; --k) {
					const uint32 h = (uint32)((v >> (k * 4)) & 0xF);
					if (n + 1 < sizeof(mErreurPeripheriqueTexte) && (h != 0 || k < 8))
						mErreurPeripheriqueTexte[n++] = (char)(h < 10 ? '0' + h : 'A' + (h - 10));
				}
				ajouter(")");
				mErreurPeripheriqueTexte[n] = 0;
				return true;
			}

			NkErreurPeripherique mErreurPeripherique = NkErreurPeripherique::NK_AUCUNE;
			char mErreurPeripheriqueTexte[128] = {};

		public:

			// Nommage des ressources pour les outils de débogage
			virtual void SetDebugName(NkBufferHandle buf, const char *name) {
			}

			virtual void SetDebugName(NkTextureHandle tex, const char *name) {
			}

			virtual void SetDebugName(NkPipelineHandle pipe, const char *name) {
			}

			// =========================================================================
			// Swapchain — surface de présentation (cycle de vie séparé du device)
			// =========================================================================
			// Créer un swapchain lié à ce device et à la surface fournie.
			// Le device ne possède pas de swapchain interne — l'application en crée
			// autant qu'elle veut (ex: multi-fenêtre).
			virtual NkISwapchain *CreateSwapchain(const NkDeviceInitInfo &init, const NkSwapchainDesc &desc) {
				(void)init;
				(void)desc;
				return nullptr;
			}

			virtual void DestroySwapchain(NkISwapchain *&sc) {
				sc = nullptr;
			}

			// =========================================================================
			// Semaphores — synchronisation GPU-GPU (sans retour CPU)
			// =========================================================================
#ifdef CreateGpuSemaphore
#undef CreateGpuSemaphore
#endif
			virtual NkSemaphoreHandle CreateGpuSemaphore() {
				return {};
			}

			virtual void DestroySemaphore(NkSemaphoreHandle &handle) {
				handle.id = 0;
			}

			// =========================================================================
			// Submit avec queues et semaphores
			// =========================================================================
			// Indique si le device expose une queue compute dédiée (séparée de la queue graphics).
			// Sur Vulkan/DX12 modernes, oui. Sur OpenGL/DX11, non (tout passe par la queue unique).
			virtual bool HasDedicatedComputeQueue() const {
				return false;
			}

			// Submit complet avec contrôle du type de queue et des semaphores.
			// Par défaut, délègue à Submit() pour la compatibilité des backends simples.
			virtual void SubmitOnQueue(NkQueueType queue, const NkSubmitInfo &info) {
				// Implémentation par défaut : ignore les semaphores, soumet sur la queue principale
				Submit(info.commandBuffers, info.commandBufferCount, info.fence);
			}

			// Submit en attendant un semaphore et en en signalant un autre
			// (helper courant pour le rendu : attendre imageAvailable, signaler renderFinished)
			void SubmitGraphics(NkICommandBuffer *cmd, NkSemaphoreHandle waitSem, NkPipelineStage waitStage,
								NkSemaphoreHandle signalSem, NkFenceHandle fence) {
				NkSubmitInfo info{};
				info.commandBuffers = &cmd;
				info.commandBufferCount = 1;
				info.waitSemaphores = &waitSem;
				info.waitStages = &waitStage;
				info.waitSemaphoreCount = waitSem.IsValid() ? 1 : 0;
				info.signalSemaphores = &signalSem;
				info.signalSemaphoreCount = signalSem.IsValid() ? 1 : 0;
				info.fence = fence;
				SubmitOnQueue(NkQueueType::NK_GRAPHICS, info);
			}

			// =========================================================================
			// Bindless descriptor heap
			// =========================================================================
			// Crée un heap de descripteurs massif pour le bindless rendering.
			// Le bindless permet d'indexer les textures/buffers directement dans le
			// shader sans binding explicite — élimine les state changes.
			virtual NkBindlessHeapHandle CreateBindlessHeap(const NkBindlessHeapDesc &desc) {
				(void)desc;
				return {}; // non supporté par défaut
			}

			virtual void DestroyBindlessHeap(NkBindlessHeapHandle &handle) {
				(void)handle;
			}

			// Écrire une texture dans le heap bindless à l'index donné
			virtual void WriteBindlessTexture(NkBindlessHeapHandle heap, uint32 index, NkTextureHandle tex) {
				(void)heap;
				(void)index;
				(void)tex;
			}

			// Écrire un buffer dans le heap bindless
			virtual void WriteBindlessBuffer(NkBindlessHeapHandle heap, uint32 index, NkBufferHandle buf) {
				(void)heap;
				(void)index;
				(void)buf;
			}

			// Lier le heap bindless (une seule fois par frame, remplace tous les DescriptorSets)
			virtual void BindBindlessHeap(NkICommandBuffer *cmd, NkBindlessHeapHandle heap) {
				(void)cmd;
				(void)heap;
			}

			// ── AJOUTS EN FIN DE CLASSE (2026-09-05) : une virtuelle inseree au milieu decale toutes les
			// entrees de vtable suivantes, et un objet compile contre l'ancien en-tete (build concurrent
			// d'un autre agent dans le meme Build/) appelle alors un pointeur nul -- mesure : SIGSEGV en #0 0x0.
			// Un chrono PAR INDEX (profil du SPH par passe) : rend le plus ancien resultat disponible de ce
			// chrono et le consomme ; faux s'il n'y en a pas (ne bloque jamais).
			virtual bool GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) {
				(void)index;
				(void)t0;
				(void)t1;
				return false;
			}
	};

} // namespace nkentseu
