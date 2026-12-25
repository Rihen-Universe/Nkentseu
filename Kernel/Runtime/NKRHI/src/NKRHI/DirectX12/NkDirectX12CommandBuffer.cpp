// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkDirectX12CommandBuffer.cpp
// =============================================================================
#ifdef NK_RHI_DX12_ENABLED
#include "NkDirectX12CommandBuffer.h"
#include "NkDirectX12Device.h"
#include "NKLogger/NkLog.h"
#include "NKRHI/Core/NkLiaisonsOrphelines.h" // (trr25) NkRhiEffacementMutation : la contre-epreuve de ClearBuffer
#include <algorithm>
#include <cstring>
#include <cstdlib>

#define NK_DX12_CB_LOG(...) logger_src.Infof("[NkRHI_DX12] " __VA_ARGS__)

namespace nkentseu {

	NkDirectX12CommandBuffer::NkDirectX12CommandBuffer(NkDirectX12Device *dev, NkCommandBufferType type)
		: mDev(dev), mType(type) {
		if (!dev || !dev->Dev())
			return;

		// On utilise TOUJOURS une liste DIRECT (même pour le compute) : une DIRECT queue
		// exécute les dispatches compute, et NkDirectX12Device::Submit soumet sur la
		// DIRECT queue. Une liste COMPUTE soumise à une DIRECT queue -> « command list
		// type must match queue » -> device removal. (cf compute NkTensor headless.)
		const D3D12_COMMAND_LIST_TYPE listType = D3D12_COMMAND_LIST_TYPE_DIRECT;
		(void)type;

		HRESULT hr = dev->Dev()->CreateCommandAllocator(listType, IID_PPV_ARGS(&mAllocator));
		if (FAILED(hr) || !mAllocator)
			return;

		hr = dev->Dev()->CreateCommandList(0, listType, mAllocator.Get(), nullptr, IID_PPV_ARGS(&mCmdList));
		if (FAILED(hr) || !mCmdList) {
			mAllocator.Reset();
			return;
		}

		mCmdList->Close(); // démarre fermé, Begin() rouvre
	}

	NkDirectX12CommandBuffer::~NkDirectX12CommandBuffer() {
	}

	bool NkDirectX12CommandBuffer::Begin() {
		if (!mAllocator || !mCmdList)
			return false;
		if (mRecording) {
			mCmdList->Close();
			mRecording = false;
		}
		if (FAILED(mAllocator->Reset()))
			return false;
		if (FAILED(mCmdList->Reset(mAllocator.Get(), nullptr)))
			return false;

		// Binder les RINGS shader-visible (destinations des copies par draw). CbvSrvUavHeap()/
		// SamplerHeap() sont désormais du STAGING CPU (sources, non bindables).
		ID3D12DescriptorHeap *heaps[] = {mDev->CbvSrvUavRing().heap.Get(), mDev->SamplerRing().heap.Get()};
		if (heaps[0] && heaps[1])
			mCmdList->SetDescriptorHeaps(2, heaps);
		ResetMergedBindings(); // état de binding propre en début d'enregistrement
		mRecording = true;
		mPasseRejetee = false; // (trr23)
		mChronoMasque[0] = mChronoMasque[1] = 0; // (15/12/2026, A3)
		return true;
	}

	void NkDirectX12CommandBuffer::End() {
		if (!mCmdList || !mRecording)
			return;
		if ((mChronoMasque[0] | mChronoMasque[1]) != 0 && mDev) { // (15/12/2026, A3) les horodatages de ce tampon
			mDev->Dx12ChronoResoudre(mCmdList.Get(), mChronoTranche, mChronoMasque);
			mChronoMasque[0] = mChronoMasque[1] = 0;
		}
		mCmdList->Close();
		mRecording = false;
	}

	void NkDirectX12CommandBuffer::Reset() {
		// Reset semantics across backends: discard recorded commands.
		// Begin() performs the actual allocator/list reset for DX12.
		if (mRecording && mCmdList) {
			mCmdList->Close();
		}
		mRecording = false;
	}

	// =============================================================================
	// Render Pass (en DX12 = OMSetRenderTargets + Clear + transitions)
	// =============================================================================
	bool NkDirectX12CommandBuffer::BeginRenderPass(NkRenderPassHandle rp, NkFramebufferHandle fb,
												   const NkRect2D &area) {
		if (!mCmdList || !fb.IsValid() || area.width <= 0 || area.height <= 0)
			return false;
		auto *fbo = mDev->GetFBO(fb.id);
		if (!fbo)
			return false;
		// (02/12/2026, trr23) une cible detruite encore liee : la passe est REFUSEE (ses indices RTV designent une
		// ressource liberee) ; ses traces sont sautes jusqu'a EndRenderPass. NkLiaisonsOrphelines.h.
		if (!mDev->FramebufferUtilisable(fb.id)) {
			mPasseRejetee = true;
			return false;
		}
		mPasseRejetee = false;

		// Nouvelle passe → état de binding fusionné remis à zéro (le renderer re-lie SET 0
		// au début de chaque passe ; on ne veut pas qu'un descripteur d'une passe précédente
		// « fuie » dans la suivante).
		ResetMergedBindings();

		// Fix #613 : RP courant = celui SYNTHÉTISÉ par CreateFramebuffer (formats RTV/DSV
		// RÉELS des attachments du FB). C'est la source de vérité pour résoudre le PSO au
		// bind. On retombe sur le rp explicite fourni si le FB n'en porte pas.
		mActiveRP = fbo->renderPassHandle.IsValid() ? fbo->renderPassHandle : rp;

		mActiveColorCount = fbo->rtvCount;
		for (uint32 i = 0; i < mActiveColorCount; i++) {
			mActiveColorTexIds[i] = fbo->colorTexIds[i];
			mDev->TransitionTextureState(mCmdList.Get(), mActiveColorTexIds[i], D3D12_RESOURCE_STATE_RENDER_TARGET);
		}
		mActiveDepthTexId = fbo->depthTexId;
		if (mActiveDepthTexId != 0) {
			mDev->TransitionTextureState(mCmdList.Get(), mActiveDepthTexId, D3D12_RESOURCE_STATE_DEPTH_WRITE);
		}

		// Bind render targets
		D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles[8];
		for (uint32 i = 0; i < fbo->rtvCount; i++)
			rtvHandles[i] = mDev->GetRTV(fbo->rtvIdxs[i]);

		D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle{};
		D3D12_CPU_DESCRIPTOR_HANDLE *pDsv = nullptr;
		if (fbo->dsvIdx != UINT_MAX) {
			dsvHandle = mDev->GetDSV(fbo->dsvIdx);
			pDsv = &dsvHandle;
		}

		mCmdList->OMSetRenderTargets(fbo->rtvCount, rtvHandles, FALSE, pDsv);

		// Clear CONDITIONNEL (parité DX11) : on n'efface QUE si la passe l'a demandé via
		// SetClearColor/SetClearDepth (loadOp=NK_CLEAR). Une passe LOAD (ex. Overlay2D sur le
		// swapchain) ne doit PAS effacer l'image déjà composée par la passe précédente (FXAA
		// → swapchain), sinon la 3D composée est remise à noir avant que les quelques quads
		// d'overlay ne soient dessinés → « écran noir 3D DX12 ».
		if (mPendingClearColor)
			for (uint32 i = 0; i < fbo->rtvCount; i++)
				mCmdList->ClearRenderTargetView(rtvHandles[i], mClearColor, 0, nullptr);
		if (pDsv && mPendingClearDepth)
			mCmdList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, mClearDepth,
											(UINT8)mClearStencil, 0, nullptr);
		mPendingClearColor = false;
		mPendingClearDepth = false;

		// Viewport & scissor par défaut
		D3D12_VIEWPORT vp{(float)area.x, (float)area.y, (float)area.width, (float)area.height, 0.f, 1.f};
		D3D12_RECT sc{area.x, area.y, (LONG)(area.x + area.width), (LONG)(area.y + area.height)};
		mCmdList->RSSetViewports(1, &vp);
		mCmdList->RSSetScissorRects(1, &sc);
		return true;
	}

	void NkDirectX12CommandBuffer::EndRenderPass() {
		if (!mCmdList)
			return;
		if (mPasseRejetee) { // (trr23) la passe refusee n'a rien ouvert
			mPasseRejetee = false;
			return;
		}
		for (uint32 i = 0; i < mActiveColorCount; i++) {
			if (mDev->IsSwapchainTexture(mActiveColorTexIds[i])) {
				mDev->TransitionTextureState(mCmdList.Get(), mActiveColorTexIds[i], D3D12_RESOURCE_STATE_PRESENT);
			}
		}
		mActiveColorCount = 0;
		mActiveDepthTexId = 0;
		mActiveRP = {}; // fix #613 : plus de passe active
	}

	// =============================================================================
	// Viewport & Scissor
	// =============================================================================
	void NkDirectX12CommandBuffer::SetViewport(const NkViewport &vp) {
		if (!mCmdList)
			return;
		D3D12_VIEWPORT v{vp.x, vp.y, vp.width, vp.height, vp.minDepth, vp.maxDepth};
		mCmdList->RSSetViewports(1, &v);
	}

	void NkDirectX12CommandBuffer::SetViewports(const NkViewport *vps, uint32 n) {
		if (!mCmdList)
			return;
		D3D12_VIEWPORT v[D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
		n = math::NkMin(n, (uint32)D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE);
		for (uint32 i = 0; i < n; i++)
			v[i] = {vps[i].x, vps[i].y, vps[i].width, vps[i].height, vps[i].minDepth, vps[i].maxDepth};
		mCmdList->RSSetViewports(n, v);
	}

	void NkDirectX12CommandBuffer::SetScissor(const NkRect2D &r) {
		if (!mCmdList)
			return;
		D3D12_RECT sc{r.x, r.y, (LONG)(r.x + r.width), (LONG)(r.y + r.height)};
		mCmdList->RSSetScissorRects(1, &sc);
	}

	void NkDirectX12CommandBuffer::SetScissors(const NkRect2D *rects, uint32 n) {
		if (!mCmdList)
			return;
		D3D12_RECT sc[D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
		n = math::NkMin(n, (uint32)D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE);
		for (uint32 i = 0; i < n; i++)
			sc[i] = {rects[i].x, rects[i].y, (LONG)(rects[i].x + rects[i].width), (LONG)(rects[i].y + rects[i].height)};
		mCmdList->RSSetScissorRects(n, sc);
	}

	// =============================================================================
	// Pipeline
	// =============================================================================
	void NkDirectX12CommandBuffer::BindGraphicsPipeline(NkPipelineHandle p) {
		if (!mCmdList)
			return;
		mRootSigBound = false; // nouveau pipeline : invalide tant que la root sig n'est pas posée
		auto *pipe = mDev->GetPipeline(p.id);
		if (!pipe || !pipe->pso || !pipe->rootSig)
			return;
		mIsCompute = false;
		// Fix #613 : résout le PSO dont les formats RTV/DSV matchent la passe COURANTE
		// (le PSO de base est baké pour 1 seul format ; un même pipeline est dessiné dans
		// des passes de formats différents — HDR R16F vs swapchain BGRA vs LDR RGBA8).
		// ResolvePipelineForRenderPass réutilise le PSO de base si compatible, sinon
		// construit/cache une variante. Fallback PSO de base si résolution échoue.
		ID3D12PipelineState *pso = mDev->ResolvePipelineForRenderPass(p.id, mActiveRP);
		mCmdList->SetPipelineState(pso ? pso : pipe->pso.Get());
		mCmdList->SetGraphicsRootSignature(pipe->rootSig.Get());
		mCmdList->IASetPrimitiveTopology(pipe->topology);
		for (uint32 i = 0; i < D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT; ++i)
			mVertexStrides[i] = pipe->vertexStrides[i];
		mRootSigBound = true;
	}

	void NkDirectX12CommandBuffer::BindComputePipeline(NkPipelineHandle p) {
		if (!mCmdList)
			return;
		mRootSigBound = false;
		auto *pipe = mDev->GetPipeline(p.id);
		if (!pipe || !pipe->pso || !pipe->rootSig)
			return;
		mIsCompute = true;
		mCmdList->SetPipelineState(pipe->pso.Get());
		mCmdList->SetComputeRootSignature(pipe->rootSig.Get());
		mRootSigBound = true;
	}

	// =============================================================================
	// Descriptor Set
	// =============================================================================
	void NkDirectX12CommandBuffer::ResetMergedBindings() {
		for (uint32 i = 0; i < kMergedCbv; ++i)
			mMergedCbv[i] = UINT_MAX;
		for (uint32 i = 0; i < kMergedSrv; ++i)
			mMergedSrv[i] = UINT_MAX;
		for (uint32 i = 0; i < kMergedUav; ++i)
			mMergedUav[i] = UINT_MAX;
		for (uint32 i = 0; i < kMergedSamp; ++i)
			mMergedSamp[i] = UINT_MAX;
		// Cache de déduplication du bloc sampler (cf. BindDescriptorSet) : invalidé à
		// chaque nouvelle passe pour ne jamais réutiliser un bloc ring d'une autre passe.
		mLastSampBase = UINT_MAX;
		mLastSampCount = 0;
		mLastSampCopiedBase = UINT_MAX;
	}

	void NkDirectX12CommandBuffer::BindDescriptorSet(NkDescSetHandle set, uint32 /*rootParamIdx*/,
													 uint32 * /*dynamicOffsets*/, uint32 /*dynOffsetCount*/) {
		if (!mCmdList || !mRootSigBound)
			return; // pas de root sig posée → SetRoot* invalide
		auto *ds = mDev->GetDescSet(set.id);
		if (!ds)
			return;

		using namespace NkDX12RootLayout;
		// Register SRV (t#) ou le converter NkSL->HLSL place le storage buffer en
		// lecture (ByteAddressBuffer). Ce SPIRV-Cross l'assigne toujours a t0.
		constexpr uint32 kStorageBufferSrvReg = 0;
		// TABLES LARGES + FUSION MULTI-SET : on ACCUMULE d'abord les descripteurs de CE set dans
		// l'état fusionné (mMerged*, persistant depuis le dernier BeginRenderPass), puis on alloue
		// UN bloc de ring frais et on y RECOPIE l'INTÉGRALITÉ de l'état fusionné. Ainsi le set 0
		// (caméra b0) lié plus tôt survit quand le set 1 (objet) est re-lié → plus de matrice
		// caméra garbage → géométrie correcte. Les slots vides (UINT_MAX) ne sont pas copiés
		// (VOLATILE : jamais accédés par le shader).

		// 1) Fusionner les bindings de ce set dans l'état persistant (staging index par slot).
		for (auto &b : ds->bindings) {
			switch (b.type) {
				case NkDescriptorType::NK_DescriptorType_Uniform_Buffer:
				case NkDescriptorType::NK_DescriptorType_Uniform_Buffer_Dynamic:
					// (02/12/2026, trr23) *Lie(e) : l'objet detruit donne le descripteur NUL (avant : Get*Index, UINT_MAX,
					// non copie, et le bloc de l'anneau gardait un descripteur perime). NkLiaisonsOrphelines.h.
					if (b.bufId != 0 && b.slot < kMergedCbv)
						mMergedCbv[b.slot] = mDev->CbvBufferLie(b.bufId);
					break;
				case NkDescriptorType::NK_DescriptorType_Sampled_Texture:
				case NkDescriptorType::NK_DescriptorType_Input_Attachment:
					if (b.texId != 0 && b.slot < kMergedSrv)
						mMergedSrv[b.slot] = mDev->SrvTextureLiee(b.texId);
					break;
				case NkDescriptorType::NK_DescriptorType_Storage_Buffer:
				case NkDescriptorType::NK_DescriptorType_Storage_Buffer_Dynamic:
					// Deux cas selon le pipeline :
					//  • COMPUTE : le converter NkSL->HLSL emet les storage buffers
					//    read-write comme des RWByteAddressBuffer (UAV) au register
					//    u<binding> (register=binding, cf fix SPIRV-Cross cls 6). On
					//    les binde donc en UAV a mMergedUav[b.slot] — exact miroir du
					//    fix DX11 (CSSetUnorderedAccessViews). Sans ca -> u# nul ->
					//    dispatch lit/ecrit rien -> resultat 0 (bug compute DX12).
					//  • GRAPHICS : SPIRV-Cross emet le storage buffer read-only
					//    (skinning) comme une SRV ByteAddressBuffer TOUJOURS assignee
					//    au register t0 (compteur SRV propre aux raw buffers). On la
					//    binde a mMergedSrv[0] — pas a t<binding>. Les router vers UAV
					//    laissait la SRV nulle -> bones=0 -> skin invisible sur DX12.
					if (b.bufId != 0) {
						if (mIsCompute) {
							if (b.slot < kMergedUav)
								mMergedUav[b.slot] = mDev->UavBufferLie(b.bufId); // (trr23)
						} else {
							mMergedSrv[kStorageBufferSrvReg] = mDev->SrvBufferLie(b.bufId); // (trr23)
						}
					}
					break;
				case NkDescriptorType::NK_DescriptorType_Storage_Texture:
					if (b.texId != 0 && b.slot < kMergedUav)
						mMergedUav[b.slot] = mDev->UavTextureLiee(b.texId); // (trr23)
					break;
				case NkDescriptorType::NK_DescriptorType_Sampler:
					if (b.sampId != 0 && b.slot < kMergedSamp)
						mMergedSamp[b.slot] = mDev->GetSamplerHeapIndex(b.sampId);
					break;
				case NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler:
					if (b.texId != 0 && b.slot < kMergedSrv)
						mMergedSrv[b.slot] = mDev->SrvTextureLiee(b.texId); // (trr23)
					if (b.sampId != 0 && b.slot < kMergedSamp)
						mMergedSamp[b.slot] = mDev->GetSamplerHeapIndex(b.sampId);
					break;
				case NkDescriptorType::NK_DescriptorType_Acceleration_Structure:
					// (13/11/2026) non pris en charge en DX12 avant DXR (plan RTX etape 5) : rien a lier
					break;
			}
		}

		// 2) Allouer un bloc de ring frais et y recopier TOUT l'état fusionné.
		const UINT csuBase = mDev->AllocCbvSrvUavRing(BLOCK_CBV_SRV_UAV);
		// SAMPLER : le heap sampler shader-visible est plafonné à 2048 par D3D12. Allouer
		// BLOCK_SAMPLER (=32) par draw épuisait le ring après 64 draws (2048/32) → en LIVE
		// (demo2 = ~327 draws/frame) le ring débordait AVANT le tonemap → sampBase=UINT_MAX
		// → la sampler table n'était PAS bindée → texture() échantillonnait sans sampler →
		// sortie CONSTANTE (scène plate grise, le bug live).
		// FIX en 2 temps :
		//  (a) n'allouer que le nombre de slots sampler réellement utilisés (plus haut
		//      slot + 1) au lieu de 32 ;
		//  (b) DÉDUPLIQUER : si l'état sampler fusionné est IDENTIQUE au dernier bloc
		//      alloué cette frame (cas ultra-fréquent : tous les draws partagent les mêmes
		//      samplers), réutiliser le bloc ring précédent au lieu d'en allouer un neuf.
		//      Cela borne la conso sampler au nombre de COMBINAISONS distinctes (~poignée)
		//      au lieu du nombre de draws → plus de débordement.
		UINT sampCount = 0;
		for (uint32 i = 0; i < kMergedSamp; ++i)
			if (mMergedSamp[i] != UINT_MAX)
				sampCount = i + 1;
		UINT sampBase = UINT_MAX;
		if (sampCount > 0) {
			// Signature du bloc sampler courant (slots utilisés + indices heap).
			bool same = (mLastSampBase != UINT_MAX && mLastSampCount == sampCount);
			if (same)
				for (uint32 i = 0; i < sampCount; ++i)
					if (mMergedSamp[i] != mLastSampVals[i]) {
						same = false;
						break;
					}
			if (same) {
				sampBase = mLastSampBase; // réutilise le bloc identique (pas de réalloc)
			} else {
				sampBase = mDev->AllocSamplerRing(sampCount);
				if (sampBase != UINT_MAX) {
					mLastSampBase = sampBase;
					mLastSampCount = sampCount;
					for (uint32 i = 0; i < sampCount; ++i)
						mLastSampVals[i] = mMergedSamp[i];
				}
			}
		}
		const bool sampNeedsCopy = (sampBase != UINT_MAX && sampBase != mLastSampCopiedBase);

		// DIAGNOSTIC (gated) : compteur de draws/frame + détection d'OVERFLOW du ring (csuBase=
		// UINT_MAX → bloc non alloué → SRV/CBV non bindés → draw « vide »). Le composite + texte
		// 2D sont en FIN de frame : si le ring déborde avant, ils échouent → gris + texte absent.
		{
			static int odbg = -1;
			static uint32 sDrawInFrame = 0;
			static uint32 sOverflowCount = 0;
			static uint64 sLastFrame = (uint64)-1;
			if (odbg == -1) {
				const char *v = getenv("NK_DX12_READBACK");
				odbg = (v && v[0] && v[0] != '0') ? 1 : 0;
			}
			if (odbg) {
				uint64 fn = mDev->GetFrameNumber();
				if (fn != sLastFrame) {
					if (sLastFrame != (uint64)-1 && sLastFrame % 60 == 0)
						NK_DX12_CB_LOG("DBG RINGFRAME frame=%llu draws=%u overflowDraws=%u",
									   (unsigned long long)sLastFrame, sDrawInFrame, sOverflowCount);
					sLastFrame = fn;
					sDrawInFrame = 0;
					sOverflowCount = 0;
				}
				sDrawInFrame++;
				if (csuBase == UINT_MAX)
					sOverflowCount++;
			}
		}

		if (csuBase != UINT_MAX) {
			for (uint32 i = 0; i < kMergedCbv; ++i)
				if (mMergedCbv[i] != UINT_MAX)
					mDev->CopyCbvSrvUavToRing(csuBase + OFF_CBV + i, mMergedCbv[i]);
			for (uint32 i = 0; i < kMergedSrv; ++i)
				if (mMergedSrv[i] != UINT_MAX)
					mDev->CopyCbvSrvUavToRing(csuBase + OFF_SRV + i, mMergedSrv[i]);
			for (uint32 i = 0; i < kMergedUav; ++i)
				if (mMergedUav[i] != UINT_MAX)
					mDev->CopyCbvSrvUavToRing(csuBase + OFF_UAV + i, mMergedUav[i]);
		}
		// Ne recopier les descripteurs sampler dans le ring QUE si un bloc NEUF a été
		// alloué (un bloc réutilisé contient déjà les bons descripteurs).
		if (sampBase != UINT_MAX && sampNeedsCopy) {
			for (uint32 i = 0; i < sampCount; ++i)
				if (mMergedSamp[i] != UINT_MAX)
					mDev->CopySamplerToRing(sampBase + i, mMergedSamp[i]);
			mLastSampCopiedBase = sampBase;
		}

		// DIAGNOSTIC (gated NK_DX12_READBACK) : sur les premiers draws graphics, logge les CBV
		// bindés (slot/bufId/4 premiers floats de la donnée mappée). Sert à vérifier que la
		// caméra (b0), les transforms/matériaux et les autres UBO atteignent bien le shader.
		{
			static int dbg = -1;
			static int cnt = 0;
			if (dbg == -1) {
				const char *v = getenv("NK_DX12_READBACK");
				dbg = (v && v[0] && v[0] != '0') ? 1 : 0;
			}
			if (dbg && !mIsCompute && cnt < 60) {
				for (auto &b : ds->bindings) {
					if (b.type == NkDescriptorType::NK_DescriptorType_Uniform_Buffer ||
						b.type == NkDescriptorType::NK_DescriptorType_Uniform_Buffer_Dynamic) {
						float f[4] = {0, 0, 0, 0};
						bool got = mDev->PeekBufferFloats(b.bufId, f, 4);
						NK_DX12_CB_LOG("DBG CBV draw#%d slot=%u bufId=%llu cbvIdx=%u csuBase=%u f0123=[%.3f %.3f %.3f "
									   "%.3f] mapped=%d",
									   cnt, b.slot, (unsigned long long)b.bufId,
									   (unsigned)(b.bufId ? mDev->GetBufferCbvIndex(b.bufId) : 0u), (unsigned)csuBase,
									   f[0], f[1], f[2], f[3], (int)got);
					}
				}
				cnt++;
			}
		}

		// DIAGNOSTIC SRV (gated NK_DX12_READBACK) : trace les draws qui ÉCHANTILLONNENT une texture
		// (texte 2D atlas, composite scène RT). Pour chaque SRV bindé : slot, texId, srvIdx staging,
		// index ring destination, mMergedSrv[slot], et l'état du ring (csuBase, head) → détecte
		// (a) srvIdx UINT_MAX/stale, (b) mismatch slot, (c) overflow ring (csuBase=UINT_MAX),
		// (d) slot non rempli. Logge ~200 draws (couvre toute la frame demo2 : géom+PP+2D).
		{
			static int sdbg = -1;
			static int scnt = 0;
			if (sdbg == -1) {
				const char *v = getenv("NK_DX12_READBACK");
				sdbg = (v && v[0] && v[0] != '0') ? 1 : 0;
			}
			if (sdbg && !mIsCompute && scnt < 400) {
				bool hasSrv = false;
				for (auto &b : ds->bindings)
					if (b.type == NkDescriptorType::NK_DescriptorType_Sampled_Texture ||
						b.type == NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler ||
						b.type == NkDescriptorType::NK_DescriptorType_Input_Attachment) {
						hasSrv = true;
						break;
					}
				if (hasSrv) {
					for (auto &b : ds->bindings) {
						if (b.type == NkDescriptorType::NK_DescriptorType_Sampled_Texture ||
							b.type == NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler ||
							b.type == NkDescriptorType::NK_DescriptorType_Input_Attachment) {
							UINT srvIdx = (b.texId ? mDev->GetTextureSrvIndex(b.texId) : UINT_MAX);
							UINT mergedV = (b.slot < kMergedSrv) ? mMergedSrv[b.slot] : 0xDEAD;
							UINT ringIdx =
								(csuBase != UINT_MAX && b.slot < kMergedSrv) ? (csuBase + OFF_SRV + b.slot) : UINT_MAX;
							NK_DX12_CB_LOG("DBG SRV draw#%d slot=%u texId=%llu srvIdxStaging=%u mergedSrv=%u "
										   "ringIdx=%u sampBase=%u csuBase=%u ringCap=%u",
										   scnt, b.slot, (unsigned long long)b.texId, (unsigned)srvIdx,
										   (unsigned)mergedV, (unsigned)ringIdx, (unsigned)sampBase, (unsigned)csuBase,
										   (unsigned)mDev->CbvSrvUavRing().capacity);
						}
					}
				}
				scnt++;
			}
		}

		if (csuBase != UINT_MAX) {
			D3D12_GPU_DESCRIPTOR_HANDLE h = mDev->CbvSrvUavRing().GPUFrom(csuBase);
			if (mIsCompute)
				mCmdList->SetComputeRootDescriptorTable(TABLE_CBV_SRV_UAV, h);
			else
				mCmdList->SetGraphicsRootDescriptorTable(TABLE_CBV_SRV_UAV, h);
		}
		if (sampBase != UINT_MAX) {
			D3D12_GPU_DESCRIPTOR_HANDLE h = mDev->SamplerRing().GPUFrom(sampBase);
			if (mIsCompute)
				mCmdList->SetComputeRootDescriptorTable(TABLE_SAMPLER, h);
			else
				mCmdList->SetGraphicsRootDescriptorTable(TABLE_SAMPLER, h);
		}
	}

	// =============================================================================
	// Push Constants (root constants, paramètre 0 de la root signature)
	// =============================================================================
	void NkDirectX12CommandBuffer::PushConstants(NkShaderStage /*stages*/, uint32 offset, uint32 size,
												 const void *data) {
		if (!mCmdList || !mRootSigBound)
			return; // sans root sig, SetRoot32BitConstants plante
		uint32 numConstants = size / 4;
		uint32 destOffset = offset / 4;
		// Clamp défensif : déborder les root constants déclarés est un UB qui
		// corrompt les root arguments suivants (table de descripteurs) → device
		// removed aléatoire. On tronque + log plutôt que de corrompre.
		using namespace NkDX12RootLayout;
		if (destOffset + numConstants > NUM_ROOT_CONSTANT_DWORDS) {
			NK_DX12_CB_LOG("[ERR] PushConstants: %u DWORDs @%u > root sig (%u) — tronqué\n", numConstants, destOffset,
						   (unsigned)NUM_ROOT_CONSTANT_DWORDS);
			if (destOffset >= NUM_ROOT_CONSTANT_DWORDS)
				return;
			numConstants = NUM_ROOT_CONSTANT_DWORDS - destOffset;
		}
		if (mIsCompute)
			mCmdList->SetComputeRoot32BitConstants(0, numConstants, data, destOffset);
		else
			mCmdList->SetGraphicsRoot32BitConstants(0, numConstants, data, destOffset);
	}

	// =============================================================================
	// Vertex / Index
	// =============================================================================
	void NkDirectX12CommandBuffer::BindVertexBuffer(uint32 binding, NkBufferHandle buf, uint64 offset) {
		if (!mCmdList)
			return;
		ID3D12Resource *res = mDev->GetDX12Buffer(buf.id);
		if (!res)
			return;
		D3D12_VERTEX_BUFFER_VIEW vbv{};
		vbv.BufferLocation = mDev->GetBufferGPUAddr(buf.id) + offset;
		vbv.SizeInBytes = (UINT)(res->GetDesc().Width - offset);
		vbv.StrideInBytes = (binding < D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT) ? mVertexStrides[binding] : 0;
		if (vbv.StrideInBytes == 0)
			vbv.StrideInBytes = 1;
		mCmdList->IASetVertexBuffers(binding, 1, &vbv);
	}

	void NkDirectX12CommandBuffer::BindVertexBuffers(uint32 first, const NkBufferHandle *bufs, const uint64 *offsets,
													 uint32 n) {
		if (!mCmdList)
			return;
		D3D12_VERTEX_BUFFER_VIEW vbvs[D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT];
		n = math::NkMin(n, (uint32)D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT);
		for (uint32 i = 0; i < n; i++) {
			ID3D12Resource *res = mDev->GetDX12Buffer(bufs[i].id);
			vbvs[i].BufferLocation = mDev->GetBufferGPUAddr(bufs[i].id) + offsets[i];
			vbvs[i].SizeInBytes = res ? (UINT)(res->GetDesc().Width - offsets[i]) : 0;
			uint32 slot = first + i;
			vbvs[i].StrideInBytes = (slot < D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT) ? mVertexStrides[slot] : 0;
			if (vbvs[i].StrideInBytes == 0)
				vbvs[i].StrideInBytes = 1;
		}
		mCmdList->IASetVertexBuffers(first, n, vbvs);
	}

	void NkDirectX12CommandBuffer::BindIndexBuffer(NkBufferHandle buf, NkIndexFormat fmt, uint64 offset) {
		if (!mCmdList)
			return;
		D3D12_INDEX_BUFFER_VIEW ibv{};
		ID3D12Resource *res = mDev->GetDX12Buffer(buf.id);
		ibv.BufferLocation = mDev->GetBufferGPUAddr(buf.id) + offset;
		ibv.SizeInBytes = res ? (UINT)(res->GetDesc().Width - offset) : 0;
		ibv.Format = fmt == NkIndexFormat::NK_IndexFormat_Uint16 ? DXGI_FORMAT_R16_UINT : DXGI_FORMAT_R32_UINT;
		mCmdList->IASetIndexBuffer(&ibv);
	}

	// =============================================================================
	// Draw
	// =============================================================================
	void NkDirectX12CommandBuffer::DrawImpl(uint32 vtx, uint32 inst, uint32 firstVtx, uint32 firstInst) {
		if (!mCmdList || mPasseRejetee) // (trr23) rien dans une passe refusee
			return;
		mCmdList->DrawInstanced(vtx, inst, firstVtx, firstInst);
	}

	void NkDirectX12CommandBuffer::DrawIndexedImpl(uint32 idx, uint32 inst, uint32 firstIdx, int32 vtxOff,
												   uint32 firstInst) {
		if (!mCmdList || mPasseRejetee) // (trr23)
			return;
		mCmdList->DrawIndexedInstanced(idx, inst, firstIdx, vtxOff, firstInst);
	}

	void NkDirectX12CommandBuffer::DrawIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 /*stride*/) {
		// Nécessite un ID3D12CommandSignature pré-créé
		// Simplification : on appelle ExecuteIndirect avec une signature draw standard
		(void)buf;
		(void)off;
		(void)cnt;
		// TODO: créer et cacher une DrawIndirectSignature dans le device
	}

	void NkDirectX12CommandBuffer::DrawIndexedIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 /*stride*/) {
		(void)buf;
		(void)off;
		(void)cnt;
		// TODO: signature DrawIndexedIndirect
	}

	// =============================================================================
	// Compute
	// =============================================================================
	void NkDirectX12CommandBuffer::Dispatch(uint32 gx, uint32 gy, uint32 gz) {
		if (!mCmdList)
			return;
		mCmdList->Dispatch(gx, gy, gz);
	}

	void NkDirectX12CommandBuffer::DispatchIndirect(NkBufferHandle buf, uint64 off) {
		(void)buf;
		(void)off;
		// TODO: signature DispatchIndirect
	}

	// =============================================================================
	// Copies
	// =============================================================================
	void NkDirectX12CommandBuffer::CopyBuffer(NkBufferHandle src, NkBufferHandle dst, const NkBufferCopyRegion &r) {
		if (!mCmdList)
			return;
		mCmdList->CopyBufferRegion(mDev->GetDX12Buffer(dst.id), r.dstOffset, mDev->GetDX12Buffer(src.id), r.srcOffset,
								   r.size);
	}

	// (02/12/2026, trr25 ; demande du coordinateur, defaut signale par noyaux-vitesse-3) LE REMPLISSAGE D'UN TAMPON SUR
	// DX12. Avant : le corps de base (un avertissement, RIEN d'efface) et NkTensorGpu::Clear rendait VRAI. Une vue RAW
	// (R32_TYPELESS) de la plage [offset, offset + size) est ecrite deux fois : dans l'anneau visible des nuanceurs (la
	// poignee GPU) et dans l'emplacement CPU garde (EmplacementEffacementCPU, lu par le pilote a l'enregistrement) ;
	// ClearUnorderedAccessViewUint remplit chaque mot de 32 bits avec `value`, puis une barriere UAV ordonne la suite. Le
	// tampon doit avoir une vue UAV (un tampon de stockage : ALLOW_UNORDERED_ACCESS) ; il est dans l'etat COMMON (promu
	// implicitement) ou UNORDERED_ACCESS (apres un Dispatch du meme enregistrement). Le contrat de Vulkan
	// (vkCmdFillBuffer) : offset et size multiples de 4 ; size = UINT64_MAX : jusqu'a la fin du tampon.
	void NkDirectX12CommandBuffer::ClearBuffer(NkBufferHandle buffer, uint32 value, uint64 offset, uint64 size) {
		if (!mCmdList) {
			logger.Warnf("[NkRHI_DX12] ClearBuffer REFUSE : aucun enregistrement en cours, RIEN n'a ete efface.");
			return;
		}
		ID3D12Resource *res = mDev->GetDX12Buffer(buffer.id);
		if (!res) {
			logger.Warnf("[NkRHI_DX12] ClearBuffer : tampon %llu introuvable, RIEN n'a ete efface.",
						 (unsigned long long)buffer.id);
			return;
		}
		const D3D12_RESOURCE_DESC rd = res->GetDesc();
		const uint64 total = (uint64)rd.Width;
		const uint64 octets = (size == UINT64_MAX) ? (offset < total ? total - offset : 0) : size;
		if ((offset % 4) != 0 || (octets % 4) != 0 || octets == 0 || offset + octets > total ||
			(rd.Flags & D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS) == 0) {
			logger.Warnf("[NkRHI_DX12] ClearBuffer REFUSE : offset=%llu size=%llu (tampon de %llu octets%s) ; il faut des "
						 "multiples de 4 dans le tampon, et un tampon de stockage (UAV). RIEN n'a ete efface.",
						 (unsigned long long)offset, (unsigned long long)octets, (unsigned long long)total,
						 (rd.Flags & D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS) ? "" : ", SANS UAV");
			return;
		}
		const D3D12_CPU_DESCRIPTOR_HANDLE cpu = mDev->EmplacementEffacementCPU();
		const UINT anneau = mDev->AllocCbvSrvUavRing(1);
		if (cpu.ptr == 0 || anneau == UINT_MAX) {
			logger.Warnf("[NkRHI_DX12] ClearBuffer REFUSE : plus de place pour les descripteurs (%s), RIEN n'a ete efface.",
						 cpu.ptr == 0 ? "reserve CPU pleine" : "anneau de l'image plein");
			return;
		}
		D3D12_UNORDERED_ACCESS_VIEW_DESC uavd{};
		uavd.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
		uavd.Format = DXGI_FORMAT_R32_TYPELESS;
		uavd.Buffer.FirstElement = offset / 4u;
		uavd.Buffer.NumElements = (UINT)(octets / 4u);
		uavd.Buffer.StructureByteStride = 0;
		uavd.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
		ID3D12Device *d3d = static_cast<ID3D12Device *>(mDev->GetNativeDevice());
		if (!d3d) {
			logger.Warnf("[NkRHI_DX12] ClearBuffer REFUSE : aucun peripherique natif, RIEN n'a ete efface.");
			return;
		}
		d3d->CreateUnorderedAccessView(res, nullptr, &uavd, mDev->CbvSrvUavRing().CPUFrom(anneau));
		d3d->CreateUnorderedAccessView(res, nullptr, &uavd, cpu);
		if (NkRhiEffacementMutation()) // la contre-epreuve du banc : l'ancien « vrai » menteur
			return;
		const UINT valeurs[4] = {value, value, value, value};
		mCmdList->ClearUnorderedAccessViewUint(mDev->CbvSrvUavRing().GPUFrom(anneau), cpu, res, valeurs, 0, nullptr);
		D3D12_RESOURCE_BARRIER b{};
		b.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
		b.UAV.pResource = res;
		mCmdList->ResourceBarrier(1, &b);
	}

	void NkDirectX12CommandBuffer::CopyBufferToTexture(NkBufferHandle src, NkTextureHandle dst,
													   const NkBufferTextureCopyRegion &r) {
		if (!mCmdList)
			return;
		D3D12_TEXTURE_COPY_LOCATION dstLoc{};
		dstLoc.pResource = mDev->GetDX12Texture(dst.id);
		dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		dstLoc.SubresourceIndex = r.mipLevel;

		D3D12_TEXTURE_COPY_LOCATION srcLoc{};
		srcLoc.pResource = mDev->GetDX12Buffer(src.id);
		srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
		srcLoc.PlacedFootprint.Offset = r.bufferOffset;
		srcLoc.PlacedFootprint.Footprint = {DXGI_FORMAT_R8G8B8A8_UNORM, r.width, r.height, r.depth > 0 ? r.depth : 1,
											r.bufferRowPitch};

		mCmdList->CopyTextureRegion(&dstLoc, r.x, r.y, r.z, &srcLoc, nullptr);
	}

	void NkDirectX12CommandBuffer::CopyTextureToBuffer(NkTextureHandle src, NkBufferHandle dst,
													   const NkBufferTextureCopyRegion &r) {
		if (!mCmdList)
			return;
		D3D12_TEXTURE_COPY_LOCATION srcLoc{};
		srcLoc.pResource = mDev->GetDX12Texture(src.id);
		srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		srcLoc.SubresourceIndex = r.mipLevel;

		D3D12_TEXTURE_COPY_LOCATION dstLoc{};
		dstLoc.pResource = mDev->GetDX12Buffer(dst.id);
		dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
		dstLoc.PlacedFootprint.Offset = r.bufferOffset;
		// Le footprint DOIT utiliser le format RÉEL de la texture source : un
		// hardcode R8G8B8A8_UNORM corrompait toute copie d'un RT non-RGBA8
		// (ex. HDR RGBA16F → octets mal interprétés / copie invalide).
		const DXGI_FORMAT fmt = mDev->GetTextureDXGIFormat(src.id);
		// RowPitch : bufferRowPitch==0 = « tight » côté API NKRHI (convention VK),
		// mais D3D12 EXIGE un pitch explicite ≥ width*bpp ET aligné 256
		// (D3D12_TEXTURE_DATA_PITCH_ALIGNMENT). Passer 0 tel quel = INVALID_CALL →
		// DEVICE REMOVED (cause racine du crash NK_CAPTURE DX12, diag 2026-07-22).
		uint32 texBpp = 4;
		switch (fmt) {
			case DXGI_FORMAT_R16G16B16A16_FLOAT:
				texBpp = 8;
				break;
			case DXGI_FORMAT_R32G32B32A32_FLOAT:
				texBpp = 16;
				break;
			case DXGI_FORMAT_R16_FLOAT:
				texBpp = 2;
				break;
			case DXGI_FORMAT_R32_FLOAT:
			case DXGI_FORMAT_D32_FLOAT:
				texBpp = 4;
				break;
			case DXGI_FORMAT_R8_UNORM:
				texBpp = 1;
				break;
			default:
				texBpp = 4; // RGBA8/BGRA8 et co.
				break;
		}
		uint32 rowPitch = r.bufferRowPitch > 0 ? r.bufferRowPitch : r.width * texBpp;
		rowPitch = (rowPitch + (D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1)) & ~(D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1);
		dstLoc.PlacedFootprint.Footprint = {fmt, r.width, r.height, r.depth > 0 ? r.depth : 1, rowPitch};

		D3D12_BOX box{r.x, r.y, r.z, r.x + r.width, r.y + r.height, r.z + (r.depth > 0 ? r.depth : 1)};
		mCmdList->CopyTextureRegion(&dstLoc, 0, 0, 0, &srcLoc, &box);
	}

	void NkDirectX12CommandBuffer::CopyTexture(NkTextureHandle src, NkTextureHandle dst, const NkTextureCopyRegion &r) {
		if (!mCmdList)
			return;
		D3D12_TEXTURE_COPY_LOCATION srcLoc{};
		srcLoc.pResource = mDev->GetDX12Texture(src.id);
		srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		srcLoc.SubresourceIndex = r.srcMip;

		D3D12_TEXTURE_COPY_LOCATION dstLoc{};
		dstLoc.pResource = mDev->GetDX12Texture(dst.id);
		dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		dstLoc.SubresourceIndex = r.dstMip;

		D3D12_BOX box{
			r.srcX, r.srcY, r.srcZ, r.srcX + r.width, r.srcY + r.height, r.srcZ + (r.depth > 0 ? r.depth : 1)};
		mCmdList->CopyTextureRegion(&dstLoc, r.dstX, r.dstY, r.dstZ, &srcLoc, &box);
	}

	void NkDirectX12CommandBuffer::BlitTexture(NkTextureHandle /*src*/, NkTextureHandle /*dst*/,
											   const NkTextureCopyRegion & /*r*/, NkFilter /*f*/) {
		// DX12 n'a pas de blit natif — nécessite un compute ou graphics pass de fullscreen
		// Laissé pour implémentation future dans un BlitHelper
	}

	// =============================================================================
	// Barriers
	// =============================================================================
	void NkDirectX12CommandBuffer::Barrier(const NkBufferBarrier *bb, uint32 bc, const NkTextureBarrier *tb,
										   uint32 tc) {
		if (!mCmdList)
			return;
		NkVector<D3D12_RESOURCE_BARRIER> barriers;
		barriers.Reserve(bc + tc);

		auto toDX12State = [](NkResourceState s) -> D3D12_RESOURCE_STATES {
			switch (s) {
				case NkResourceState::NK_ResourceState_Common:
					return D3D12_RESOURCE_STATE_COMMON;
				case NkResourceState::NK_ResourceState_Vertex_Buffer:
					return D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
				case NkResourceState::NK_ResourceState_Index_Buffer:
					return D3D12_RESOURCE_STATE_INDEX_BUFFER;
				case NkResourceState::NK_ResourceState_Uniform_Buffer:
					return D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
				case NkResourceState::NK_ResourceState_Unordered_Access:
					return D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
				case NkResourceState::NK_ResourceState_Shader_Read:
					return D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
				case NkResourceState::NK_ResourceState_Render_Target:
					return D3D12_RESOURCE_STATE_RENDER_TARGET;
				case NkResourceState::NK_ResourceState_Depth_Write:
					return D3D12_RESOURCE_STATE_DEPTH_WRITE;
				case NkResourceState::NK_ResourceState_Depth_Read:
					return D3D12_RESOURCE_STATE_DEPTH_READ;
				case NkResourceState::NK_ResourceState_Transfer_Src:
					return D3D12_RESOURCE_STATE_COPY_SOURCE;
				case NkResourceState::NK_ResourceState_Transfer_Dst:
					return D3D12_RESOURCE_STATE_COPY_DEST;
				case NkResourceState::NK_ResourceState_Indirect_Arg:
					return D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT;
				case NkResourceState::NK_ResourceState_Present:
					return D3D12_RESOURCE_STATE_PRESENT;
				default:
					return D3D12_RESOURCE_STATE_COMMON;
			}
		};

		for (uint32 i = 0; i < bc; i++) {
			D3D12_RESOURCE_BARRIER b{};
			b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
			b.Transition.pResource = mDev->GetDX12Buffer(bb[i].buffer.id);
			b.Transition.StateBefore = toDX12State(bb[i].stateBefore);
			b.Transition.StateAfter = toDX12State(bb[i].stateAfter);
			b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
			if (b.Transition.pResource && b.Transition.StateBefore != b.Transition.StateAfter)
				barriers.PushBack(b);
		}

		if (!barriers.empty())
			mCmdList->ResourceBarrier((UINT)barriers.Size(), barriers.Data());

		// Textures : on IGNORE le stateBefore fourni par l'appelant (render graph) car il
		// peut etre desynchronise du vrai etat de la ressource. Cause B (#527/#538) :
		// BeginRenderPass / les copies transitionnent via NkDX12Texture.state (suivi par le
		// device), tandis que ce Barrier() utilisait l'etat suivi en parallele par le render
		// graph -> divergence -> "before state" faux. On route donc TOUTES les transitions de
		// texture par TransitionTextureState(), qui lit/ecrit l'etat unique du device.
		for (uint32 i = 0; i < tc; i++) {
			if (!tb[i].texture.IsValid())
				continue;
			mDev->TransitionTextureState(mCmdList.Get(), tb[i].texture.id, toDX12State(tb[i].stateAfter));
		}
	}

	// =============================================================================
	// Debug
	// =============================================================================
	void NkDirectX12CommandBuffer::BeginDebugGroup(const char *name, float r, float g, float b) {
		// PIX events (nécessite WinPixEventRuntime)
		// PIXBeginEvent(mCmdList.Get(), PIX_COLOR_DEFAULT, name);
		(void)name;
		(void)r;
		(void)g;
		(void)b;
	}

	void NkDirectX12CommandBuffer::EndDebugGroup() {
		// PIXEndEvent(mCmdList.Get());
	}

	void NkDirectX12CommandBuffer::InsertDebugLabel(const char *name) {
		// PIXSetMarker(mCmdList.Get(), PIX_COLOR_DEFAULT, name);
		(void)name;
	}

	// (15/12/2026, rendu-tr-socle-3, A3) le chrono GPU : EndQuery dans CE tampon, retenue dans son masque pour etre
	// resolue a sa fermeture (End) ; une tranche par image en vol, tenue par le peripherique.
	void NkDirectX12CommandBuffer::WriteTimestamp(uint32 idx) {
		if (!mDev || !mCmdList || !mRecording || idx >= 128u)
			return;
		uint32 tranche = 0;
		if (!mDev->Dx12ChronoEcrire(mCmdList.Get(), idx, &tranche))
			return;
		if ((mChronoMasque[0] | mChronoMasque[1]) != 0 && tranche != mChronoTranche) {
			// une image a change pendant l'enregistrement de ce tampon : les requetes de l'ancienne tranche sont resolues
			mDev->Dx12ChronoResoudre(mCmdList.Get(), mChronoTranche, mChronoMasque);
			mChronoMasque[0] = mChronoMasque[1] = 0;
		}
		mChronoTranche = tranche;
		mChronoMasque[idx >> 6] |= 1ull << (idx & 63u);
	}

} // namespace nkentseu
#endif // NK_RHI_DX12_ENABLED
