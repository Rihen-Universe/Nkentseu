/**
 * @file NkDirectX11Device.h
 * @brief Le dorsal DirectX 11.1 de NkIDevice : objets D3D11 derrière les poignées, constantes poussées émulées.
 * @note Compilé seulement avec NK_RHI_DX11_ENABLED (Windows). On ne crée pas ce périphérique à la main :
 *       NkDeviceFactory::CreateForApi(NK_GraphicsApi_DX11, init). Les méthodes publiques hors de NkIDevice servent
 *       à NkDirectX11CommandBuffer (accès interne) et aux bancs ; elles ne sont pas une API stable.
 * @ingroup RHIModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKDIRECTX11DEVICE_H__
#define __NKENTSEU_NKRHI_NKDIRECTX11DEVICE_H__
// =============================================================================
// NkRHI_Device_DX11.h : Backend DirectX 11.1
// =============================================================================
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKContainers/Associative/NkUnorderedMap.h"
#include "NKThreading/NkMutex.h"
#include "NKCore/NkAtomic.h"
#include "NKContainers/Sequential/NkVector.h"

#ifdef NK_RHI_DX11_ENABLED
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <d3d11_1.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

namespace nkentseu {

	class NkDirectX11CommandBuffer;

	/**
	 * @struct NkDX11Buffer
	 * @brief Un tampon D3D11 tenu par le périphérique, ses vues de stockage, et son miroir CPU.
	 * @note `shadow` existe pour les tampons NK_ResourceUsage_Upload : une écriture partielle est appliquée au miroir,
	 * puis tout le tampon est renvoyé en WRITE_DISCARD, pour garder le reste comme les autres dorsaux.
	 */
	struct NkDX11Buffer {
			ID3D11Buffer *buf = nullptr; ///< tampon natif
			/// @brief Vues pour les storage buffers (skinning/instancing) : SRV ByteAddress
			/// (lecture en graphics) + UAV (compute). Null pour les uniform buffers.
			ID3D11ShaderResourceView *srv = nullptr;
			/// @brief vue d'accès en lecture et en écriture ; nullptr si l'usage ne la demande pas
			ID3D11UnorderedAccessView *uav = nullptr;
			NkBufferDesc desc; ///< description donnée à la création
			/// @brief Miroir CPU des buffers NK_ResourceUsage_Upload (D3D11_USAGE_DYNAMIC).
			/// RAISON : sur DX11 une ecriture partielle passe par Map(WRITE_DISCARD),
			/// qui JETTE la TOTALITE du contenu precedent (renommage de ressource) et
			/// ne reecrit que [off, off+sz) -> tout le reste devient indefini. Les
			/// autres backends (VK/DX12/GL) ecrivent dans un mapping persistant et
			/// PRESERVENT le reste. Le miroir retablit cette semantique : on patche
			/// la tranche cote CPU puis on reuploade le buffer COMPLET en DISCARD
			/// (on garde ainsi la garantie de renommage, seule barriere GPU de DX11).
			NkVector<uint8> shadow;
	};

	/**
	 * @struct NkDX11Texture
	 * @brief Une texture D3D11 (2D ou volumique) tenue par le périphérique, avec ses vues.
	 */
	struct NkDX11Texture {
			ID3D11Texture2D *tex = nullptr; ///< texture native
			ID3D11Texture3D *tex3d = nullptr; ///< textures volumétriques (VoxelAO, LUT 3D…)
			ID3D11ShaderResourceView *srv = nullptr; ///< vue de lecture par un nuanceur
			ID3D11RenderTargetView *rtv = nullptr; ///< vue de cible de couleur
			ID3D11DepthStencilView *dsv = nullptr; ///< vue de profondeur et de pochoir
			/// @brief vue d'accès en lecture et en écriture ; nullptr si l'usage ne la demande pas
			ID3D11UnorderedAccessView *uav = nullptr;
			NkTextureDesc desc; ///< description donnée à la création
			bool isSwapchain = false; ///< vrai : image de la chaîne de présentation, que le device ne détruit pas

			// Ressource de base (2D ou 3D) pour les vues / UpdateSubresource.
			/**
			 * @fn Resource
			 * @brief La ressource de base, pour créer une vue ou appeler UpdateSubresource.
			 * @return La texture 3D si elle existe, sinon la texture 2D (non possédée ; nulle si aucune).
			 */
			ID3D11Resource *Resource() const {
				return tex3d ? static_cast<ID3D11Resource *>(tex3d) : static_cast<ID3D11Resource *>(tex);
			}
	};

	/**
	 * @struct NkDX11Sampler
	 * @brief Un échantillonneur D3D11 tenu par le périphérique.
	 */
	struct NkDX11Sampler {
			ID3D11SamplerState *ss = nullptr; ///< échantillonneur natif
	};

	/**
	 * @struct NkDX11Shader
	 * @brief Un nuanceur D3D11 : un objet par étage, et le code du nuanceur de sommets pour la disposition d'entrée.
	 */
	struct NkDX11Shader {
			ID3D11VertexShader *vs = nullptr; ///< nuanceur de sommets
			ID3D11PixelShader *ps = nullptr; ///< nuanceur de pixels
			ID3D11ComputeShader *cs = nullptr; ///< nuanceur de calcul
			ID3D11GeometryShader *gs = nullptr; ///< nuanceur de géométrie
			ID3DBlob *vsBlob = nullptr; ///< pour créer InputLayout
	};

	/**
	 * @struct NkDX11Pipeline
	 * @brief Un pipeline D3D11 : nuanceurs, disposition d'entrée et états fixes (pixellisation, profondeur, mélange).
	 */
	struct NkDX11Pipeline {
			ID3D11VertexShader *vs = nullptr; ///< nuanceur de sommets
			ID3D11PixelShader *ps = nullptr; ///< nuanceur de pixels
			ID3D11ComputeShader *cs = nullptr; ///< nuanceur de calcul
			ID3D11InputLayout *il = nullptr; ///< disposition des sommets
			ID3D11RasterizerState1 *rs = nullptr; ///< état de la rastérisation
			ID3D11DepthStencilState *dss = nullptr; ///< état de la profondeur et du pochoir
			ID3D11BlendState1 *bs = nullptr; ///< état du mélange
			/// @brief octets d'un sommet à l'autre, par flux
			uint32 vertexStrides[D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT] = {};
			D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST; ///< sorte de primitive
			bool isCompute = false; ///< vrai : pipeline (ou nuanceur) de calcul
	};

	/**
	 * @struct NkDX11RenderPass
	 * @brief Une passe de rendu D3D11 : D3D11 n'a pas d'objet passe, seule la description est gardée.
	 */
	struct NkDX11RenderPass {
			NkRenderPassDesc desc; ///< description donnée à la création
	};

	/**
	 * @struct NkDX11Framebuffer
	 * @brief Un framebuffer D3D11 : ses vues RTV/DSV et les textures dont elles viennent.
	 * @note Une cible détruite voit sa vue retirée à la vérification suivante (NkOrphanBindings.h).
	 */
	struct NkDX11Framebuffer {
			ID3D11RenderTargetView *rtvs[8] = {}; ///< vues des cibles de couleur
			uint32 rtvCount = 0; ///< nombre de cibles de couleur
			ID3D11DepthStencilView *dsv = nullptr; ///< vue de profondeur et de pochoir
			uint32 w = 0, h = 0; ///< taille, en pixels
			/// @brief (02/12/2026) les textures des vues ci-dessus (rtvs[i] <- colorTexIds[i], dsv <- depthTexId) et la
			/// generation de leur derniere verification (NkOrphanBindings.h) : une cible detruite est retiree.
			uint64 colorTexIds[8] = {};
			uint64 depthTexId = 0; ///< identifiant de la texture de profondeur ; 0 : aucune
			uint64 generation = 0; ///< génération du device à la dernière vérification des ressources liées
	};

	/**
	 * @struct NkDX11DescSetLayout
	 * @brief Une disposition de jeu de descripteurs D3D11 : seule la description est gardée.
	 */
	struct NkDX11DescSetLayout {
			NkDescriptorSetLayoutDesc desc; ///< description donnée à la création
	};

	/**
	 * @struct NkDX11DescSet
	 * @brief Un jeu de descripteurs D3D11 : jusqu'à kMaxSlots liaisons, chacune avec ses vues brutes.
	 * @note Au-delà de kMaxSlots, UpdateDescriptorSets ignore les liaisons. Les vues d'une ressource détruite
	 *       sont retirées à la vérification suivante (GetDescSet, ApplyDescSet).
	 */
	struct NkDX11DescSet {
			/**
			 * @struct Slot
			 * @brief Une liaison : ce qu'elle lie, ses vues brutes, son registre, et les objets dont elles viennent.
			 */
			struct Slot {
					/**
					 * @enum Kind
					 * @brief Ce que la liaison porte.
					 */
					enum Kind {
						NK_Slot_None, ///< emplacement vide
						NK_Slot_Buffer, ///< un tampon
						NK_Slot_Texture, ///< une texture
						NK_Slot_Sampler, ///< un échantillonneur
						NK_Slot_Texture_And_Sampler ///< une texture et son échantillonneur
					} kind = NK_Slot_None;

					ID3D11Buffer *buf = nullptr; ///< tampon natif
					ID3D11ShaderResourceView *srv = nullptr; ///< vue de lecture par un nuanceur
					/// @brief vue d'accès en lecture et en écriture ; nullptr si l'usage ne la demande pas
					ID3D11UnorderedAccessView *uav = nullptr;
					ID3D11SamplerState *ss = nullptr; ///< échantillonneur natif
					uint32 slot = 0; ///< numéro de la liaison
					NkDescriptorType type{}; ///< sorte de descripteur
					/// @brief (02/12/2026) les objets dont viennent les pointeurs bruts ci-dessus : a la verification,
					/// un objet detruit voit ses vues RETIREES (jamais relues). 0 = rien.
					uint64 texId = 0;
					uint64 bufId = 0; ///< identifiant du tampon lié ; 0 : aucun
					uint64 sampId = 0; ///< identifiant de l'échantillonneur lié ; 0 : aucun
			};

			uint64 generation = 0; ///< la generation de la derniere verification

			/// @brief (01/12/2026) 32 -> 40 : le jeu global de NkRender3D compte 31 entrees, 35 avec les reflets dans
			/// l'ecran (bindings 32 a 35). Au-dela : ignore (UpdateDescriptorSets). Avant : `Slot slots[32];`
			static constexpr uint32 kMaxSlots = 40;
			Slot slots[kMaxSlots]; ///< les emplacements du jeu
			uint32 count = 0; ///< nombre d'emplacements utilisés
			uint64 layoutId = 0; ///< identifiant de la disposition du jeu
	};

	/**
	 * @struct NkDX11FenceObj
	 * @brief Une barrière émulée côté CPU : Submit la lève dès l'exécution des listes, WaitFence n'attend pas et
	 *        rend seulement cet état.
	 */
	struct NkDX11FenceObj {
			uint64 cpuValue = 0; ///< valeur de la barrière ; aucun code de NKRHI ne la lit aujourd'hui
			bool signaled = false; ///< vrai une fois la barrière signalée
	};

	// =============================================================================
	/**
	 * @class NkDirectX11Device
	 * @brief Le périphérique DirectX 11.1 : l'implantation de NkIDevice sur D3D11 et DXGI.
	 * @note Fil : les créations et destructions prennent le verrou du périphérique. Les constantes poussées sont
	 *       émulées par un tampon de constantes dynamique au registre b13. Créé par NkDeviceFactory.
	 */
	class NkDirectX11Device final : public NkIDevice {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkDirectX11Device() = default;
			/// @brief Détruit le device (dorsal DirectX11).
			~NkDirectX11Device() override;

			/// @brief Initialise le périphérique à partir d'un bloc d'initialisation commun à tous les dorsaux (dorsal
			///        DirectX11).
			/// @copydetails NkIDevice::Initialize
			bool Initialize(const NkDeviceInitInfo &init) override;
			/// @brief Libère toutes les ressources du périphérique ; il n'est plus utilisable ensuite (dorsal
			///        DirectX11).
			/// @copydetails NkIDevice::Shutdown
			void Shutdown() override;

			/// @brief Dit si le périphérique est initialisé et utilisable (dorsal DirectX11).
			/// @copydetails NkIDevice::IsValid
			bool IsValid() const override {
				return mIsValid;
			}

			/// @brief Donne l'API graphique du dorsal (dorsal DirectX11).
			/// @copydetails NkIDevice::GetApi
			NkGraphicsApi GetApi() const override {
				return NkGraphicsApi::NK_GraphicsApi_DX11;
			}

			/// @brief Donne les capacités du périphérique (dorsal DirectX11).
			/// @copydetails NkIDevice::GetCaps
			const NkDeviceCaps &GetCaps() const override {
				return mCaps;
			}

			/// @brief Crée un tampon GPU (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateBuffer
			NkBufferHandle CreateBuffer(const NkBufferDesc &d) override;
			/// @brief Détruit un tampon (dorsal DirectX11).
			/// @copydetails NkIDevice::DestroyBuffer
			void DestroyBuffer(NkBufferHandle &h) override;
			/// @brief Copie des octets du CPU dans un tampon et attend la fin de la copie (dorsal DirectX11).
			/// @copydetails NkIDevice::WriteBuffer
			bool WriteBuffer(NkBufferHandle, const void *, uint64, uint64) override;
			/// @brief Copie des octets du CPU dans un tampon par un tampon de transit, sans attendre (dorsal
			///        DirectX11).
			/// @copydetails NkIDevice::WriteBufferAsync
			bool WriteBufferAsync(NkBufferHandle, const void *, uint64, uint64) override;
			/// @brief Relit le contenu d'un tampon vers le CPU, en attendant le GPU (dorsal DirectX11).
			/// @copydetails NkIDevice::ReadBuffer
			bool ReadBuffer(NkBufferHandle, void *, uint64, uint64) override;
			/// @brief Projette une partie d'un tampon dans la mémoire du CPU (tampons d'envoi ou de relecture) (dorsal
			///        DirectX11).
			/// @copydetails NkIDevice::MapBuffer
			NkMappedMemory MapBuffer(NkBufferHandle, uint64, uint64) override;
			/// @brief Termine la projection ouverte par MapBuffer (dorsal DirectX11).
			/// @copydetails NkIDevice::UnmapBuffer
			void UnmapBuffer(NkBufferHandle) override;

			/// @brief Crée une texture (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateTexture
			NkTextureHandle CreateTexture(const NkTextureDesc &d) override;
			/// @brief Détruit une texture (dorsal DirectX11).
			/// @copydetails NkIDevice::DestroyTexture
			void DestroyTexture(NkTextureHandle &h) override;
			/// @brief Remplit le mip 0, couche 0, d'une texture 2D entière et attend la fin de la copie (dorsal
			///        DirectX11).
			/// @copydetails NkIDevice::WriteTexture
			bool WriteTexture(NkTextureHandle, const void *, uint32) override;
			/// @brief Remplit une boîte d'un mip et d'une couche d'une texture, et attend la fin de la copie (dorsal
			///        DirectX11).
			/// @copydetails NkIDevice::WriteTextureRegion
			bool WriteTextureRegion(NkTextureHandle, const void *, uint32, uint32, uint32, uint32, uint32, uint32,
									uint32, uint32, uint32) override;
			/// @brief Calcule tous les niveaux de mip d'une texture à partir du niveau 0, en attendant la fin (dorsal
			///        DirectX11).
			/// @copydetails NkIDevice::GenerateMipmaps
			bool GenerateMipmaps(NkTextureHandle, NkFilter) override;

			/// @brief Crée un échantillonneur (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateSampler
			NkSamplerHandle CreateSampler(const NkSamplerDesc &d) override;
			/// @brief Détruit un échantillonneur (dorsal DirectX11).
			/// @copydetails NkIDevice::DestroySampler
			void DestroySampler(NkSamplerHandle &h) override;

			/// @brief Crée un nuanceur à partir de ses étapes (le dorsal lit la source ou le binaire qui le concerne)
			///        (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateShader
			NkShaderHandle CreateShader(const NkShaderDesc &d) override;
			/// @brief Détruit un nuanceur (dorsal DirectX11).
			/// @copydetails NkIDevice::DestroyShader
			void DestroyShader(NkShaderHandle &h) override;

			/// @brief Crée un pipeline graphique (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateGraphicsPipeline
			NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) override;
			/// @brief Crée un pipeline de calcul (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateComputePipeline
			NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &d) override;
			/// @brief Détruit un pipeline, graphique ou de calcul (dorsal DirectX11).
			/// @copydetails NkIDevice::DestroyPipeline
			void DestroyPipeline(NkPipelineHandle &h) override;

			/// @brief Crée une passe de rendu (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateRenderPass
			NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &d) override;
			/// @brief Détruit une passe de rendu (dorsal DirectX11).
			/// @copydetails NkIDevice::DestroyRenderPass
			void DestroyRenderPass(NkRenderPassHandle &h) override;
			/// @brief Crée un framebuffer qui relie une passe à des textures réelles (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateFramebuffer
			NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &d) override;
			/// @brief Détruit un framebuffer (dorsal DirectX11).
			/// @copydetails NkIDevice::DestroyFramebuffer
			void DestroyFramebuffer(NkFramebufferHandle &h) override;

			/// @brief Donne le framebuffer de la chaîne d'échange pour l'image courante (fenêtre principale) (dorsal
			///        DirectX11).
			/// @copydetails NkIDevice::GetSwapchainFramebuffer
			NkFramebufferHandle GetSwapchainFramebuffer() const override {
				return mSwapchainFB;
			}

			/// @brief Donne la passe de rendu de la chaîne d'échange (dorsal DirectX11).
			/// @copydetails NkIDevice::GetSwapchainRenderPass
			NkRenderPassHandle GetSwapchainRenderPass() const override {
				return mSwapchainRP;
			}

			/// @brief Le format REEL de la chaine d'echange (CreateSwapchain : B8G8R8A8_UNORM, vue de rendu sans
			///        description),
			/// comme DirectX 12. (16/12/2026) Il disait NK_GPUFormat_BGRA8_SRGB : une cible creee « comme l'ecran » (la
			/// capture de NkEditorRHIRenderer) encodait une seconde fois, et la photo sortait delavee. L'ecran, lui,
			/// n'a jamais lu ce mot.
			NkGPUFormat GetSwapchainFormat() const override;

			/// @brief Donne le format de profondeur de la chaîne d'échange (dorsal DirectX11).
			/// @copydetails NkIDevice::GetSwapchainDepthFormat
			NkGPUFormat GetSwapchainDepthFormat() const override {
				return NkGPUFormat::NK_GPUFormat_D32_Float;
			}

			/// @brief Donne la largeur de la chaîne d'échange (dorsal DirectX11).
			/// @copydetails NkIDevice::GetSwapchainWidth
			uint32 GetSwapchainWidth() const override {
				return mWidth;
			}

			/// @brief Donne la hauteur de la chaîne d'échange (dorsal DirectX11).
			/// @copydetails NkIDevice::GetSwapchainHeight
			uint32 GetSwapchainHeight() const override {
				return mHeight;
			}

			/// @brief Crée une disposition de jeu de descripteurs, partageable entre plusieurs jeux (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateDescriptorSetLayout
			NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) override;
			/// @brief Détruit une disposition de jeu de descripteurs (dorsal DirectX11).
			/// @copydetails NkIDevice::DestroyDescriptorSetLayout
			void DestroyDescriptorSetLayout(NkDescSetHandle &h) override;
			/// @brief Alloue un jeu de descripteurs d'après une disposition (dorsal DirectX11).
			/// @copydetails NkIDevice::AllocateDescriptorSet
			NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle layoutHandle) override;
			/// @brief Libère un jeu de descripteurs (dorsal DirectX11).
			/// @copydetails NkIDevice::FreeDescriptorSet
			void FreeDescriptorSet(NkDescSetHandle &h) override;
			/// @brief Écrit des ressources dans des jeux de descripteurs (dorsal DirectX11).
			/// @copydetails NkIDevice::UpdateDescriptorSets
			void UpdateDescriptorSets(const NkDescriptorWrite *w, uint32 n) override;

			/// @brief Crée un tampon de commandes (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateCommandBuffer
			NkICommandBuffer *CreateCommandBuffer(NkCommandBufferType t) override;
			/// @brief Détruit un tampon de commandes (dorsal DirectX11).
			/// @copydetails NkIDevice::DestroyCommandBuffer
			void DestroyCommandBuffer(NkICommandBuffer *&cb) override;

			/// @brief Soumet des tampons de commandes à la file graphique (dorsal DirectX11).
			/// @copydetails NkIDevice::Submit
			void Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) override;
			/// @brief Soumet un tampon de commandes puis présente l'image de la chaîne d'échange (le cas courant)
			///        (dorsal DirectX11).
			/// @copydetails NkIDevice::SubmitAndPresent
			void SubmitAndPresent(NkICommandBuffer *cb) override;
			/// @brief Crée une barrière que le CPU peut attendre (dorsal DirectX11).
			/// @copydetails NkIDevice::CreateFence
			NkFenceHandle CreateFence(bool signaled) override;
			/// @brief Détruit une barrière (dorsal DirectX11).
			/// @copydetails NkIDevice::DestroyFence
			void DestroyFence(NkFenceHandle &h) override;
			/// @brief Attend qu'une barrière soit signalée (dorsal DirectX11).
			/// @copydetails NkIDevice::WaitFence
			bool WaitFence(NkFenceHandle f, uint64 to) override;
			/// @brief Dit, sans attendre, si une barrière est signalée (dorsal DirectX11).
			/// @copydetails NkIDevice::IsFenceSignaled
			bool IsFenceSignaled(NkFenceHandle f) override;
			/// @brief Remet une barrière à l'état non signalé (dorsal DirectX11).
			/// @copydetails NkIDevice::ResetFence
			void ResetFence(NkFenceHandle f) override;
			/// @brief Attend que le GPU ait fini tout le travail soumis ; coûteux, à réserver aux fermetures et
			///        rechargements (dorsal DirectX11).
			/// @copydetails NkIDevice::WaitIdle
			void WaitIdle() override;

			/// @brief Commence une image : attend que son emplacement dans l'anneau soit libre et acquiert l'image de
			///        la chaîne d'échange (dorsal DirectX11).
			/// @copydetails NkIDevice::BeginFrame
			bool BeginFrame(NkFrameContext &frame) override;
			/// @brief Termine l'image ouverte par BeginFrame et passe à l'emplacement suivant (dorsal DirectX11).
			/// @copydetails NkIDevice::EndFrame
			void EndFrame(NkFrameContext &frame) override;

			/// @brief Donne l'indice de l'image courante dans l'anneau des images en vol (dorsal DirectX11).
			/// @copydetails NkIDevice::GetFrameIndex
			uint32 GetFrameIndex() const override {
				return mFrameIndex;
			}

			/// @brief Donne le nombre d'images que le CPU peut préparer d'avance (dorsal DirectX11).
			/// @copydetails NkIDevice::GetMaxFramesInFlight
			uint32 GetMaxFramesInFlight() const override {
				return MAX_FRAMES;
			}

			/// @brief Donne le numéro global de l'image courante (dorsal DirectX11).
			/// @copydetails NkIDevice::GetFrameNumber
			uint64 GetFrameNumber() const override {
				return mFrameNumber;
			}

			/// @brief (15/12/2026, A3) LE CHRONO GPU DX11, le contrat de NkVulkanDevice : le tampon de commandes
			/// ecrit WriteTimestamp(2k) puis (2k + 1) ; GetTimestampResult(k) rend, en NANOSECONDES, le plus ancien
			/// resultat disponible du chrono k et le consomme. Requetes D3D11_QUERY_TIMESTAMP fermees sur le contexte
			/// DIFFERE (elles partent avec la liste de commandes), encadrees par une D3D11_QUERY_TIMESTAMP_DISJOINT par
			/// image sur le contexte IMMEDIAT (BeginFrame / EndFrame : la frequence, et l'image a jeter si l'horloge a
			/// saute). Rien n'est cree tant que personne ne mesure ; la mesure commence a l'image qui suit la premiere
			/// demande. Avant : aucun horodatage.
			bool GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) override;

			/// @brief Donne la durée d'un tic d'horodatage GPU (dorsal DirectX11).
			/// @copydetails NkIDevice::GetTimestampPeriodNs
			float32 GetTimestampPeriodNs() override {
				return 1.f; // les resultats sont deja convertis en nanosecondes (frequence de la requete disjointe)
			}

			/**
			 * @fn Dx11ChronoWrite
			 * @brief Écrit l'horodatage `idx` (chrono idx >> 1, début si pair, fin si impair) ; appelé par
			 *        NkDirectX11CommandBuffer::WriteTimestamp.
			 * @param ctx Le contexte (différé) qui enregistre ; nul : rien.
			 * @param idx L'indice de requête (2k ou 2k + 1).
			 * @note La première demande crée les requêtes et n'écrit rien : la mesure commence à l'image suivante.
			 */
			void Dx11ChronoWrite(ID3D11DeviceContext *ctx, uint32 idx);

			/// @brief Adapte la chaîne d'échange à une nouvelle taille de fenêtre (dorsal DirectX11).
			/// @copydetails NkIDevice::OnResize
			void OnResize(uint32 w, uint32 h) override;

			/// @brief Donne l'objet natif du périphérique (VkDevice, ID3D12Device*...), pour l'interopérabilité (dorsal
			///        DirectX11).
			/// @copydetails NkIDevice::GetNativeDevice
			void *GetNativeDevice() const override {
				return mDevice;
			}

			/// @brief Donne la file de commandes native (VkQueue, ID3D12CommandQueue*...) (dorsal DirectX11).
			/// @copydetails NkIDevice::GetNativeCommandQueue
			void *GetNativeCommandQueue() const override {
				return mContext;
			}

			// Accès interne
			/**
			 * @fn D3D
			 * @brief Le périphérique D3D11.1 natif (non possédé).
			 * @return ID3D11Device1, nul avant Initialize.
			 */
			ID3D11Device1 *D3D() const {
				return mDevice;
			}

			/**
			 * @fn Ctx
			 * @brief Le contexte IMMÉDIAT (non possédé).
			 * @return ID3D11DeviceContext1, nul avant Initialize.
			 */
			ID3D11DeviceContext1 *Ctx() const {
				return mContext;
			}

			/**
			 * @fn GetDXBuffer
			 * @brief Le tampon D3D11 natif d'un tampon.
			 * @param id L'identifiant du NkBufferHandle.
			 * @return Le tampon (non possédé), nullptr si l'identifiant est inconnu.
			 */
			ID3D11Buffer *GetDXBuffer(uint64 id) const;
			/**
			 * @fn GetDXTexture
			 * @brief La texture 2D native d'une texture (relecture par CopyTextureToBuffer).
			 * @param id L'identifiant du NkTextureHandle.
			 * @return La texture (non possédée) ; nullptr si l'identifiant est inconnu ou si la texture est volumique.
			 */
			ID3D11Texture2D *GetDXTexture(uint64 id) const; // texture native (pour readback CopyTextureToBuffer)
			/**
			 * @fn GetSRV
			 * @brief La vue SRV d'une texture.
			 * @param id L'identifiant du NkTextureHandle.
			 * @return La vue (non possédée), nullptr si la texture ou sa vue n'existe pas.
			 */
			ID3D11ShaderResourceView *GetSRV(uint64 id) const;
			/**
			 * @fn GetUAV
			 * @brief La vue UAV d'une texture.
			 * @param id L'identifiant du NkTextureHandle.
			 * @return La vue (non possédée), nullptr si la texture ou sa vue n'existe pas.
			 */
			ID3D11UnorderedAccessView *GetUAV(uint64 id) const;

			// Pool de samplers partagés (s12..s15 : wrap/clamp/point/comparison) pour
			// les shaders NkSL→HLSL. Retourne le tableau de 4 (peut contenir des null).
			/**
			 * @fn PoolSamplers
			 * @brief Les quatre échantillonneurs partagés des nuanceurs NkSL vers HLSL (s12 à s15 : répété, bord,
			 * point, comparaison).
			 * @return Un tableau de 4 pointeurs, dont certains peuvent être nuls.
			 */
			ID3D11SamplerState *const *PoolSamplers() const {
				return mPoolSamplers;
			}

			// Cbuffer dynamique d'émulation des push constants (registre b13).
			/**
			 * @fn PushConstantCB
			 * @brief Le tampon de constantes dynamique qui émule les constantes poussées.
			 * @return Le tampon (kPushConstantBytes octets, registre b kPushConstantReg), non possédé.
			 */
			ID3D11Buffer *PushConstantCB() const {
				return mPushConstantCB;
			}

			/**
			 * @fn DrainInfoQueue
			 * @brief Diagnostic : vide les messages de la couche de validation D3D11 vers NkLog (rien sans elle).
			 */
			void DrainInfoQueue(); // DIAG : vide les messages de la couche de validation vers NkLog
			static constexpr uint32 kPushConstantReg = 13;	  ///< b13 (doit matcher le générateur HLSL)
			static constexpr uint32 kPushConstantBytes = 256; ///< multiple de 16, couvre maxPushConstantBytes=128
			/**
			 * @fn GetPipeline
			 * @brief L'état interne d'un pipeline.
			 * @param id L'identifiant du NkPipelineHandle.
			 * @return Un pointeur dans la table du périphérique, nullptr si l'identifiant est inconnu.
			 */
			const NkDX11Pipeline *GetPipeline(uint64 id) const;
			// (02/12/2026) NON const : le jeu et le framebuffer sont VERIFIES avant d'etre rendus (une ressource
			// detruite depuis leur derniere verification voit sa vue retiree : NkOrphanBindings.h). Avant : const.
			/**
			 * @fn GetDescSet
			 * @brief L'état interne d'un jeu de descripteurs, vérifié avant d'être rendu.
			 * @param id L'identifiant du NkDescSetHandle.
			 * @return Un pointeur dans la table du périphérique (les vues des ressources détruites depuis la dernière
			 *         vérification y sont retirées), nullptr si l'identifiant est inconnu.
			 */
			const NkDX11DescSet *GetDescSet(uint64 id);
			/**
			 * @fn GetFBO
			 * @brief L'état interne d'un framebuffer, vérifié avant d'être rendu.
			 * @param id L'identifiant du NkFramebufferHandle.
			 * @return Un pointeur dans la table du périphérique (les vues des cibles détruites y sont retirées),
			 *         nullptr si l'identifiant est inconnu.
			 */
			const NkDX11Framebuffer *GetFBO(uint64 id);

			/**
			 * @fn OrphanBindings
			 * @brief Le nombre de liaisons orphelines retirées (une vue d'une ressource détruite encore liée).
			 * @return Le compteur, jamais remis à zéro.
			 */
			uint64 OrphanBindings() const {
				return mOrphanBindings;
			}

			/**
			 * @fn BenchSimulateReadback
			 * @brief Le banc des erreurs du périphérique : passe un HRESULT par le MÊME chemin que Submit et
			 *        Present (CheckRemoval), sans rien soumettre. Réservé au banc NkRhiErrorBench.
			 * @param ou Le nom de l'appel simulé.
			 * @param hr Le retour simulé.
			 */
			void BenchSimulateReadback(const char *ou, HRESULT hr) {
				CheckRemoval(ou, hr);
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
			 * @fn ApplyDescSet
			 * @brief Lie un jeu de descripteurs sur le contexte IMMÉDIAT, après vérification de ses liaisons.
			 * @param id L'identifiant du jeu (inconnu : rien).
			 * @note Appelé par aucun fichier du module : NkDirectX11CommandBuffer lie ses jeux lui-même.
			 */
			void ApplyDescSet(uint64 id);
			/**
			 * @fn ApplyPipeline
			 * @brief Lie les nuanceurs et états d'un pipeline sur le contexte IMMÉDIAT.
			 * @param id L'identifiant du pipeline (inconnu : rien).
			 * @note Appelé par aucun fichier du module : NkDirectX11CommandBuffer lie ses pipelines lui-même.
			 */
			void ApplyPipeline(uint64 id);

		private:
			void CreateSwapchain(uint32 w, uint32 h);
			void ProbeBackground(); ///< NK_DX11_FOND : l'image relue avant sa présentation
			void DestroySwapchain();
			void ResizeSwapchain(uint32 w, uint32 h);
			void QueryCaps();

			static DXGI_FORMAT ToDXGIFormat(NkGPUFormat f, bool uav = false);
			static D3D11_FILTER ToDX11Filter(NkFilter mag, NkFilter min, NkMipFilter mip, bool compare);
			static D3D11_TEXTURE_ADDRESS_MODE ToDX11Address(NkAddressMode a);
			static D3D11_COMPARISON_FUNC ToDX11Compare(NkCompareOp op);
			static D3D11_BLEND ToDX11Blend(NkBlendFactor f);
			static D3D11_BLEND_OP ToDX11BlendOp(NkBlendOp op);
			static D3D11_STENCIL_OP ToDX11StencilOp(NkStencilOp op);
			static D3D11_PRIMITIVE_TOPOLOGY ToDX11Topology(NkPrimitiveTopology t);
			static const char *ToDX11SemanticName(const char *s);

			uint64 NextId() {
				return ++mNextId;
			}

			NkAtomic<uint64> mNextId{0};

			// (02/12/2026) les liaisons orphelines (NkOrphanBindings.h)
			void CheckSet(NkDX11DescSet &ds);
			void CheckFramebuffer(NkDX11Framebuffer &fb);
			void RecordOrphanBinding(const char *what, uint64 id, uint32 binding);
			uint64 mGenerationDestructions = 1; // monte a chaque texture, tampon ou echantillonneur detruit
			uint64 mOrphanBindings = 0;
			// le retour de la presentation et du retrait lu : NkIDevice::NoterErreurPeripherique
			void CheckRemoval(const char *ou, HRESULT hr);

			ID3D11Device1 *mDevice = nullptr;
			ID3D11DeviceContext1 *mContext = nullptr;
			IDXGISwapChain1 *mSwapchain = nullptr;
			IDXGIFactory2 *mFactory = nullptr;
			struct ID3D11InfoQueue *mInfoQueue = nullptr; // debug device only
			ID3D11SamplerState *mPoolSamplers[4] = {};	  // s12..s15 (NkSL pool partagé)
			ID3D11Buffer *mPushConstantCB = nullptr;	  // émulation push constants (b13)

			NkFramebufferHandle mSwapchainFB;
			NkRenderPassHandle mSwapchainRP;
			NkTextureHandle mSwapchainColorTex; // back-buffer (isSwapchain) : à relâcher
			NkTextureHandle mSwapchainDepthTex; // depth du swapchain

			NkUnorderedMap<uint64, NkDX11Buffer> mBuffers;
			NkUnorderedMap<uint64, NkDX11Texture> mTextures;
			NkUnorderedMap<uint64, NkDX11Sampler> mSamplers;
			NkUnorderedMap<uint64, NkDX11Shader> mShaders;
			NkUnorderedMap<uint64, NkDX11Pipeline> mPipelines;
			NkUnorderedMap<uint64, NkDX11RenderPass> mRenderPasses;
			NkUnorderedMap<uint64, NkDX11Framebuffer> mFramebuffers;
			NkUnorderedMap<uint64, NkDX11DescSetLayout> mDescLayouts;
			NkUnorderedMap<uint64, NkDX11DescSet> mDescSets;
			NkUnorderedMap<uint64, NkDX11FenceObj> mFences;

			mutable threading::NkMutex mMutex;
			NkDeviceInitInfo mInit{};
			NkDeviceCaps mCaps{};
			bool mIsValid = false;
			uint32 mWidth = 0, mHeight = 0;
			uint32 mFrameIndex = 0;
			uint64 mFrameNumber = 0;
			static constexpr uint32 MAX_FRAMES = 3;

			// (15/12/2026, A3) le chrono GPU : une tranche de requetes par image en vol
			static constexpr uint32 kNkDx11Chronos = 64;   ///< chronos (2 requetes chacun) par tranche
			static constexpr uint32 kNkDx11ChronoRing = 8; ///< resultats gardes par chrono entre deux lectures
			ID3D11Query *mChronoQueries[MAX_FRAMES][kNkDx11Chronos * 2] = {};
			ID3D11Query *mChronoDisjoint[MAX_FRAMES] = {};
			bool mChronoCreated = false, mChronoRefuse = false;
			uint8 mChronoState[MAX_FRAMES] =
				{}; ///< 0 : rien ; 1 : disjointe ouverte (ecriture permise) ; 2 : fermee, a recolter
			uint64 mChronoBegins[MAX_FRAMES] = {}, mChronoEnds[MAX_FRAMES] = {}; ///< requetes ecrites, par tranche
			uint64 mChronoRes[kNkDx11Chronos][kNkDx11ChronoRing][2] = {};
			uint32 mChronoResN[kNkDx11Chronos] = {}, mChronoResLu[kNkDx11Chronos] = {};
			uint64 mChronoLost = 0; ///< tranches jetees (horloge disjointe, ou resultat absent apres l'attente bornee)
			void ChronoCollect(uint32 slice);
			void ChronoRelease();

			HWND mHwnd = nullptr;
			bool mVsync = true;
			bool mAllowTearing = false;
			uint32 mSwapchainBufferCount = 2;
			uint32 mMsaaSamples = 1;
			uint32 mMsaaQuality = 0;
			D3D_FEATURE_LEVEL mMinFeatureLevel = D3D_FEATURE_LEVEL_11_0;
	};

} // namespace nkentseu
#endif // NK_RHI_DX11_ENABLED

#endif // __NKENTSEU_NKRHI_NKDIRECTX11DEVICE_H__
