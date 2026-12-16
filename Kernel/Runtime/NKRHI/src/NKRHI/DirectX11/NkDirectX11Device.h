#pragma once
// =============================================================================
// NkRHI_Device_DX11.h — Backend DirectX 11.1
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

	struct NkDX11Buffer {
			ID3D11Buffer *buf = nullptr;
			// Vues pour les storage buffers (skinning/instancing) : SRV ByteAddress
			// (lecture en graphics) + UAV (compute). Null pour les uniform buffers.
			ID3D11ShaderResourceView *srv = nullptr;
			ID3D11UnorderedAccessView *uav = nullptr;
			NkBufferDesc desc;
			// Miroir CPU des buffers NK_UPLOAD (D3D11_USAGE_DYNAMIC).
			// RAISON : sur DX11 une ecriture partielle passe par Map(WRITE_DISCARD),
			// qui JETTE la TOTALITE du contenu precedent (renommage de ressource) et
			// ne reecrit que [off, off+sz) -> tout le reste devient indefini. Les
			// autres backends (VK/DX12/GL) ecrivent dans un mapping persistant et
			// PRESERVENT le reste. Le miroir retablit cette semantique : on patche
			// la tranche cote CPU puis on reuploade le buffer COMPLET en DISCARD
			// (on garde ainsi la garantie de renommage, seule barriere GPU de DX11).
			NkVector<uint8> shadow;
	};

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
			ID3D11Resource *Resource() const {
				return tex3d ? static_cast<ID3D11Resource *>(tex3d) : static_cast<ID3D11Resource *>(tex);
			}
	};

	struct NkDX11Sampler {
			ID3D11SamplerState *ss = nullptr;
	};

	struct NkDX11Shader {
			ID3D11VertexShader *vs = nullptr;
			ID3D11PixelShader *ps = nullptr;
			ID3D11ComputeShader *cs = nullptr;
			ID3D11GeometryShader *gs = nullptr;
			ID3DBlob *vsBlob = nullptr; // pour créer InputLayout
	};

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

	struct NkDX11RenderPass {
			NkRenderPassDesc desc;
	};

	struct NkDX11Framebuffer {
			ID3D11RenderTargetView *rtvs[8] = {};
			uint32 rtvCount = 0;
			ID3D11DepthStencilView *dsv = nullptr;
			uint32 w = 0, h = 0;
			// (02/12/2026, trr23) les textures des vues ci-dessus (rtvs[i] <- colorTexIds[i], dsv <- depthTexId) et la
			// generation de leur derniere verification (NkLiaisonsOrphelines.h) : une cible detruite est retiree.
			uint64 colorTexIds[8] = {};
			uint64 depthTexId = 0;
			uint64 generation = 0;
	};

	struct NkDX11DescSetLayout {
			NkDescriptorSetLayoutDesc desc;
	};

	struct NkDX11DescSet {
			struct Slot {
					enum Kind { None, Buffer, Texture, Sampler, TextureAndSampler } kind = None;

					ID3D11Buffer *buf = nullptr;
					ID3D11ShaderResourceView *srv = nullptr;
					ID3D11UnorderedAccessView *uav = nullptr;
					ID3D11SamplerState *ss = nullptr;
					uint32 slot = 0;
					NkDescriptorType type{};
					// (02/12/2026, trr23) les objets dont viennent les pointeurs bruts ci-dessus : a la verification,
					// un objet detruit voit ses vues RETIREES (jamais relues). 0 = rien.
					uint64 texId = 0;
					uint64 bufId = 0;
					uint64 sampId = 0;
			};

			uint64 generation = 0; // (trr23) la generation de la derniere verification

			// (01/12/2026, trr19) 32 -> 40 : le jeu global de NkRender3D compte 31 entrees, 35 avec les reflets dans
			// l'ecran (bindings 32 a 35). Au-dela : ignore (UpdateDescriptorSets). Avant : `Slot slots[32];`
			static constexpr uint32 kMaxSlots = 40;
			Slot slots[kMaxSlots];
			uint32 count = 0;
			uint64 layoutId = 0;
	};

	struct NkDX11FenceObj {
			uint64 cpuValue = 0;
			bool signaled = false;
	};

	// =============================================================================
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
				return NkGraphicsApi::NK_GFX_API_DX11;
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

			/// Le format REEL de la chaine d'echange (CreateSwapchain : B8G8R8A8_UNORM, vue de rendu sans description), comme
			/// DirectX 12. (16/12/2026, nkcraft-textures-5) Il disait NK_BGRA8_SRGB : une cible creee « comme l'ecran » (la capture
			/// de NkEditorRHIRenderer) encodait une seconde fois, et la photo sortait delavee. L'ecran, lui, n'a jamais lu ce mot.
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

			// (15/12/2026, rendu-tr-socle-3, A3) LE CHRONO GPU DX11, le contrat de NkVulkanDevice : le tampon de commandes
			// ecrit WriteTimestamp(2k) puis (2k + 1) ; GetTimestampResult(k) rend, en NANOSECONDES, le plus ancien resultat
			// disponible du chrono k et le consomme. Requetes D3D11_QUERY_TIMESTAMP fermees sur le contexte DIFFERE (elles
			// partent avec la liste de commandes), encadrees par une D3D11_QUERY_TIMESTAMP_DISJOINT par image sur le contexte
			// IMMEDIAT (BeginFrame / EndFrame : la frequence, et l'image a jeter si l'horloge a saute). Rien n'est cree tant
			// que personne ne mesure ; la mesure commence a l'image qui suit la premiere demande. Avant : aucun horodatage.
			bool GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) override;
			float32 GetTimestampPeriodNs() override {
				return 1.f; // les resultats sont deja convertis en nanosecondes (frequence de la requete disjointe)
			}
			void Dx11ChronoEcrire(ID3D11DeviceContext *ctx, uint32 idx); ///< NkDirectX11CommandBuffer::WriteTimestamp

			void OnResize(uint32 w, uint32 h) override;

			void *GetNativeDevice() const override {
				return mDevice;
			}

			void *GetNativeCommandQueue() const override {
				return mContext;
			}

			// Accès interne
			ID3D11Device1 *D3D() const {
				return mDevice;
			}

			ID3D11DeviceContext1 *Ctx() const {
				return mContext;
			}

			ID3D11Buffer *GetDXBuffer(uint64 id) const;
			ID3D11Texture2D *GetDXTexture(uint64 id) const; // texture native (pour readback CopyTextureToBuffer)
			ID3D11ShaderResourceView *GetSRV(uint64 id) const;
			ID3D11UnorderedAccessView *GetUAV(uint64 id) const;

			// Pool de samplers partagés (s12..s15 : wrap/clamp/point/comparison) pour
			// les shaders NkSL→HLSL. Retourne le tableau de 4 (peut contenir des null).
			ID3D11SamplerState *const *PoolSamplers() const {
				return mPoolSamplers;
			}

			// Cbuffer dynamique d'émulation des push constants (registre b13).
			ID3D11Buffer *PushConstantCB() const {
				return mPushConstantCB;
			}

			void DrainInfoQueue(); // DIAG : vide les messages de la couche de validation vers NkLog
			static constexpr uint32 kPushConstantReg = 13;	  // b13 (doit matcher le générateur HLSL)
			static constexpr uint32 kPushConstantBytes = 256; // multiple de 16, couvre maxPushConstantBytes=128
			const NkDX11Pipeline *GetPipeline(uint64 id) const;
			// (02/12/2026, trr23) NON const : le jeu et le framebuffer sont VERIFIES avant d'etre rendus (une ressource
			// detruite depuis leur derniere verification voit sa vue retiree : NkLiaisonsOrphelines.h). Avant : const.
			const NkDX11DescSet *GetDescSet(uint64 id);
			const NkDX11Framebuffer *GetFBO(uint64 id);

			/// @brief (trr23) Le nombre de liaisons orphelines retirees (une vue d'une ressource detruite encore liee).
			uint64 LiaisonsOrphelines() const {
				return mLiaisonsOrphelines;
			}

			/// @brief (trr23) Le banc des erreurs du peripherique : passe un HRESULT par le MEME chemin que Submit et
			/// Present (VerifierRetrait), sans rien soumettre. Reserve au banc NkRhiBancErreurs.
			void BancSimulerRetour(const char *ou, HRESULT hr) {
				VerifierRetrait(ou, hr);
			}

			/// @brief (trr23) Les objets vivants (textures, tampons, echantillonneurs, pipelines, jeux, framebuffers).
			uint64 ObjetsVivants() const {
				return (uint64)mTextures.Size() + (uint64)mBuffers.Size() + (uint64)mSamplers.Size() +
					   (uint64)mPipelines.Size() + (uint64)mDescSets.Size() + (uint64)mFramebuffers.Size();
			}
			void ApplyDescSet(uint64 id);
			void ApplyPipeline(uint64 id);

		private:
			void CreateSwapchain(uint32 w, uint32 h);
			void SonderFond(); ///< NK_DX11_FOND : l'image relue avant sa présentation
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

			// (02/12/2026, trr23) les liaisons orphelines (NkLiaisonsOrphelines.h)
			void VerifierJeu(NkDX11DescSet &ds);
			void VerifierFramebuffer(NkDX11Framebuffer &fb);
			void NoterLiaisonOrpheline(const char *quoi, uint64 id, uint32 liaison);
			uint64 mGenerationDestructions = 1; // monte a chaque texture, tampon ou echantillonneur detruit
			uint64 mLiaisonsOrphelines = 0;
			// (trr23) le retour de la presentation et du retrait lu : NkIDevice::NoterErreurPeripherique
			void VerifierRetrait(const char *ou, HRESULT hr);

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

			// (15/12/2026, rendu-tr-socle-3, A3) le chrono GPU : une tranche de requetes par image en vol
			static constexpr uint32 kNkDx11Chronos = 64;	 ///< chronos (2 requetes chacun) par tranche
			static constexpr uint32 kNkDx11ChronoAnneau = 8; ///< resultats gardes par chrono entre deux lectures
			ID3D11Query *mChronoRequetes[MAX_FRAMES][kNkDx11Chronos * 2] = {};
			ID3D11Query *mChronoDisjoint[MAX_FRAMES] = {};
			bool mChronoCree = false, mChronoRefuse = false;
			uint8 mChronoEtat[MAX_FRAMES] = {}; ///< 0 : rien ; 1 : disjointe ouverte (ecriture permise) ; 2 : fermee, a recolter
			uint64 mChronoDebuts[MAX_FRAMES] = {}, mChronoFins[MAX_FRAMES] = {}; ///< requetes ecrites, par tranche
			uint64 mChronoRes[kNkDx11Chronos][kNkDx11ChronoAnneau][2] = {};
			uint32 mChronoResN[kNkDx11Chronos] = {}, mChronoResLu[kNkDx11Chronos] = {};
			uint64 mChronoPerdues = 0; ///< tranches jetees (horloge disjointe, ou resultat absent apres l'attente bornee)
			void ChronoRecolter(uint32 tranche);
			void ChronoLiberer();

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
