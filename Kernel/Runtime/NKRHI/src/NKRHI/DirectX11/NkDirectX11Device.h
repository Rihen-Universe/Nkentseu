// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKDIRECTX11DEVICE_H__
#define __NKENTSEU_NKRHI_NKDIRECTX11DEVICE_H__
// =============================================================================
// NkRHI_Device_DX11.h — Backend DirectX 11.1
// =============================================================================
/**
 * @file NkDirectX11Device.h
 * @brief Le dorsal DirectX 11.1 de NkIDevice : objets D3D11 derrière les poignées, constantes poussées émulées.
 * @note Compilé seulement avec NK_RHI_DX11_ENABLED (Windows). On ne crée pas ce périphérique à la main :
 *       NkDeviceFactory::CreateForApi(NK_GraphicsApi_DX11, init). Les méthodes publiques hors de NkIDevice servent
 *       à NkDirectX11CommandBuffer (accès interne) et aux bancs ; elles ne sont pas une API stable.
 * @ingroup RHIModule
 */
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
			ID3D11Buffer *buf = nullptr;
			// Vues pour les storage buffers (skinning/instancing) : SRV ByteAddress
			// (lecture en graphics) + UAV (compute). Null pour les uniform buffers.
			ID3D11ShaderResourceView *srv = nullptr;
			ID3D11UnorderedAccessView *uav = nullptr;
			NkBufferDesc desc;
			// Miroir CPU des buffers NK_ResourceUsage_Upload (D3D11_USAGE_DYNAMIC).
			// RAISON : sur DX11 une ecriture partielle passe par Map(WRITE_DISCARD),
			// qui JETTE la TOTALITE du contenu precedent (renommage de ressource) et
			// ne reecrit que [off, off+sz) -> tout le reste devient indefini. Les
			// autres backends (VK/DX12/GL) ecrivent dans un mapping persistant et
			// PRESERVENT le reste. Le miroir retablit cette semantique : on patche
			// la tranche cote CPU puis on reuploade le buffer COMPLET en DISCARD
			// (on garde ainsi la garantie de renommage, seule barriere GPU de DX11).
			NkVector<uint8> shadow;
	};

	/**
	 * @struct NkDX11Texture
	 * @brief Une texture D3D11 (2D ou volumique) tenue par le périphérique, avec ses vues.
	 */
	struct NkDX11Texture {
			ID3D11Texture2D *tex = nullptr;
			ID3D11Texture3D *tex3d = nullptr; // textures volumétriques (VoxelAO, LUT 3D…)
			ID3D11ShaderResourceView *srv = nullptr;
			ID3D11RenderTargetView *rtv = nullptr;
			ID3D11DepthStencilView *dsv = nullptr;
			ID3D11UnorderedAccessView *uav = nullptr;
			NkTextureDesc desc;
			bool isSwapchain = false;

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
			ID3D11SamplerState *ss = nullptr;
	};

	/**
	 * @struct NkDX11Shader
	 * @brief Un nuanceur D3D11 : un objet par étage, et le code du nuanceur de sommets pour la disposition d'entrée.
	 */
	struct NkDX11Shader {
			ID3D11VertexShader *vs = nullptr;
			ID3D11PixelShader *ps = nullptr;
			ID3D11ComputeShader *cs = nullptr;
			ID3D11GeometryShader *gs = nullptr;
			ID3DBlob *vsBlob = nullptr; // pour créer InputLayout
	};

	/**
	 * @struct NkDX11Pipeline
	 * @brief Un pipeline D3D11 : nuanceurs, disposition d'entrée et états fixes (pixellisation, profondeur, mélange).
	 */
	struct NkDX11Pipeline {
			ID3D11VertexShader *vs = nullptr;
			ID3D11PixelShader *ps = nullptr;
			ID3D11ComputeShader *cs = nullptr;
			ID3D11InputLayout *il = nullptr;
			ID3D11RasterizerState1 *rs = nullptr;
			ID3D11DepthStencilState *dss = nullptr;
			ID3D11BlendState1 *bs = nullptr;
			uint32 vertexStrides[D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT] = {};
			D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
			bool isCompute = false;
	};

	/**
	 * @struct NkDX11RenderPass
	 * @brief Une passe de rendu D3D11 : D3D11 n'a pas d'objet passe, seule la description est gardée.
	 */
	struct NkDX11RenderPass {
			NkRenderPassDesc desc;
	};

	/**
	 * @struct NkDX11Framebuffer
	 * @brief Un framebuffer D3D11 : ses vues RTV/DSV et les textures dont elles viennent.
	 * @note Une cible détruite voit sa vue retirée à la vérification suivante (NkOrphanBindings.h).
	 */
	struct NkDX11Framebuffer {
			ID3D11RenderTargetView *rtvs[8] = {};
			uint32 rtvCount = 0;
			ID3D11DepthStencilView *dsv = nullptr;
			uint32 w = 0, h = 0;
			// (02/12/2026) les textures des vues ci-dessus (rtvs[i] <- colorTexIds[i], dsv <- depthTexId) et la
			// generation de leur derniere verification (NkOrphanBindings.h) : une cible detruite est retiree.
			uint64 colorTexIds[8] = {};
			uint64 depthTexId = 0;
			uint64 generation = 0;
	};

	/**
	 * @struct NkDX11DescSetLayout
	 * @brief Une disposition de jeu de descripteurs D3D11 : seule la description est gardée.
	 */
	struct NkDX11DescSetLayout {
			NkDescriptorSetLayoutDesc desc;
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
						NK_Slot_None,
						NK_Slot_Buffer,
						NK_Slot_Texture,
						NK_Slot_Sampler,
						NK_Slot_Texture_And_Sampler
					} kind = NK_Slot_None;

					ID3D11Buffer *buf = nullptr;
					ID3D11ShaderResourceView *srv = nullptr;
					ID3D11UnorderedAccessView *uav = nullptr;
					ID3D11SamplerState *ss = nullptr;
					uint32 slot = 0;
					NkDescriptorType type{};
					// (02/12/2026) les objets dont viennent les pointeurs bruts ci-dessus : a la verification,
					// un objet detruit voit ses vues RETIREES (jamais relues). 0 = rien.
					uint64 texId = 0;
					uint64 bufId = 0;
					uint64 sampId = 0;
			};

			uint64 generation = 0; // la generation de la derniere verification

			// (01/12/2026) 32 -> 40 : le jeu global de NkRender3D compte 31 entrees, 35 avec les reflets dans
			// l'ecran (bindings 32 a 35). Au-dela : ignore (UpdateDescriptorSets). Avant : `Slot slots[32];`
			static constexpr uint32 kMaxSlots = 40;
			Slot slots[kMaxSlots];
			uint32 count = 0;
			uint64 layoutId = 0;
	};

	/**
	 * @struct NkDX11FenceObj
	 * @brief Une barrière émulée côté CPU : Submit la lève dès l'exécution des listes, WaitFence n'attend pas et
	 *        rend seulement cet état.
	 */
	struct NkDX11FenceObj {
			uint64 cpuValue = 0;
			bool signaled = false;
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
			NkDirectX11Device() = default;
			~NkDirectX11Device() override;

			bool Initialize(const NkDeviceInitInfo &init) override;
			void Shutdown() override;

			bool IsValid() const override {
				return mIsValid;
			}

			NkGraphicsApi GetApi() const override {
				return NkGraphicsApi::NK_GraphicsApi_DX11;
			}

			const NkDeviceCaps &GetCaps() const override {
				return mCaps;
			}

			NkBufferHandle CreateBuffer(const NkBufferDesc &d) override;
			void DestroyBuffer(NkBufferHandle &h) override;
			bool WriteBuffer(NkBufferHandle, const void *, uint64, uint64) override;
			bool WriteBufferAsync(NkBufferHandle, const void *, uint64, uint64) override;
			bool ReadBuffer(NkBufferHandle, void *, uint64, uint64) override;
			NkMappedMemory MapBuffer(NkBufferHandle, uint64, uint64) override;
			void UnmapBuffer(NkBufferHandle) override;

			NkTextureHandle CreateTexture(const NkTextureDesc &d) override;
			void DestroyTexture(NkTextureHandle &h) override;
			bool WriteTexture(NkTextureHandle, const void *, uint32) override;
			bool WriteTextureRegion(NkTextureHandle, const void *, uint32, uint32, uint32, uint32, uint32, uint32,
									uint32, uint32, uint32) override;
			bool GenerateMipmaps(NkTextureHandle, NkFilter) override;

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

			NkFramebufferHandle GetSwapchainFramebuffer() const override {
				return mSwapchainFB;
			}

			NkRenderPassHandle GetSwapchainRenderPass() const override {
				return mSwapchainRP;
			}

			/// Le format REEL de la chaine d'echange (CreateSwapchain : B8G8R8A8_UNORM, vue de rendu sans description),
			/// comme DirectX 12. (16/12/2026) Il disait NK_GPUFormat_BGRA8_SRGB : une cible creee « comme l'ecran » (la
			/// capture de NkEditorRHIRenderer) encodait une seconde fois, et la photo sortait delavee. L'ecran, lui,
			/// n'a jamais lu ce mot.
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
			bool WaitFence(NkFenceHandle f, uint64 to) override;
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

			// (15/12/2026, A3) LE CHRONO GPU DX11, le contrat de NkVulkanDevice : le tampon de commandes
			// ecrit WriteTimestamp(2k) puis (2k + 1) ; GetTimestampResult(k) rend, en NANOSECONDES, le plus ancien
			// resultat disponible du chrono k et le consomme. Requetes D3D11_QUERY_TIMESTAMP fermees sur le contexte
			// DIFFERE (elles partent avec la liste de commandes), encadrees par une D3D11_QUERY_TIMESTAMP_DISJOINT par
			// image sur le contexte IMMEDIAT (BeginFrame / EndFrame : la frequence, et l'image a jeter si l'horloge a
			// saute). Rien n'est cree tant que personne ne mesure ; la mesure commence a l'image qui suit la premiere
			// demande. Avant : aucun horodatage.
			bool GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) override;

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

			void OnResize(uint32 w, uint32 h) override;

			void *GetNativeDevice() const override {
				return mDevice;
			}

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
			static constexpr uint32 kPushConstantReg = 13;	  // b13 (doit matcher le générateur HLSL)
			static constexpr uint32 kPushConstantBytes = 256; // multiple de 16, couvre maxPushConstantBytes=128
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
