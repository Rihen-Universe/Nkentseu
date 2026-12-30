/**
 * @file NkDirectX12DevicePipelines.inl
 * @brief Les pipelines du périphérique DirectX 12 (graphique et calcul, PSO par format de passe, libérations
 *        différées), les passes de rendu et framebuffers (métadonnées seules en DX12), les ensembles de
 *        descripteurs et la création des tampons de commandes.
 * @note Morceau de NkDirectX12Device.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkDirectX12Device.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Pipelines
	// =============================================================================
	// ─────────────────────────────────────────────────────────────────────────────
	// Fix #613 : helpers de formats RTV/DSV pour les variantes PSO.
	// ─────────────────────────────────────────────────────────────────────────────
	void NkDirectX12Device::RenderPassFormats(NkRenderPassHandle rp, UINT &numRT, DXGI_FORMAT rtvFormats[8],
											  DXGI_FORMAT &dsvFormat) const {
		// (appelant détient déjà mMutex)
		auto rpit = mRenderPasses.Find(rp.id);
		if (rpit) {
			numRT = (UINT)rpit->desc.colorAttachments.Size();
			if (numRT > 8)
				numRT = 8;
			for (UINT i = 0; i < numRT; i++)
				rtvFormats[i] = ToDXGIFormat(rpit->desc.colorAttachments[i].format);
			for (UINT i = numRT; i < 8; i++)
				rtvFormats[i] = DXGI_FORMAT_UNKNOWN;
			dsvFormat = DXGI_FORMAT_UNKNOWN;
			if (rpit->desc.hasDepth)
				dsvFormat = NkFormatIsDepth(rpit->desc.depthAttachment.format) ? DXGI_FORMAT_D32_FLOAT
																			   : DXGI_FORMAT_D24_UNORM_S8_UINT;
		} else {
			// Fallback swapchain (cf. GetSwapchainFormat : B8G8R8A8_UNORM + D32_FLOAT).
			numRT = 1;
			rtvFormats[0] = DXGI_FORMAT_B8G8R8A8_UNORM;
			for (UINT i = 1; i < 8; i++)
				rtvFormats[i] = DXGI_FORMAT_UNKNOWN;
			dsvFormat = DXGI_FORMAT_D32_FLOAT;
		}
	}

	uint64 NkDirectX12Device::FmtSignature(UINT numRT, const DXGI_FORMAT *rtvFormats, DXGI_FORMAT dsvFormat) {
		// FNV-1a 64 bits sur (numRT, RTVFormats[0..numRT-1], dsvFormat).
		uint64 h = 1469598103934665603ull;
		auto mix = [&](uint32 v) {
			for (int b = 0; b < 4; b++) {
				h ^= (uint8)(v >> (b * 8));
				h *= 1099511628211ull;
			}
		};
		mix(numRT);
		for (UINT i = 0; i < numRT && i < 8; i++)
			mix((uint32)rtvFormats[i]);
		mix((uint32)dsvFormat);
		return h;
	}

	// Construit un PSO graphics avec un jeu EXPLICITE de formats RTV/DSV (le reste du
	// state vient de d). rootSig est partagée par toutes les variantes du pipeline.
	ComPtr<ID3D12PipelineState> NkDirectX12Device::BuildGraphicsPSO(const NkGraphicsPipelineDesc &d,
																	ID3D12RootSignature *rootSig, UINT numRT,
																	const DXGI_FORMAT *rtvFormats,
																	DXGI_FORMAT dsvFormat) {
		// (appelant détient déjà mMutex)
		auto sit = mShaders.Find(d.shader.id);
		if (!sit)
			return nullptr;
		auto &sh = *sit;
		if (sh.vs.bytecode.empty())
			return nullptr;

		// Input Layout
		NkVector<D3D12_INPUT_ELEMENT_DESC> elems;
		for (uint32 i = 0; i < d.vertexLayout.attributes.Size(); i++) {
			auto &a = d.vertexLayout.attributes[i];
			bool instanced = false;
			for (uint32 j = 0; j < d.vertexLayout.bindings.Size(); j++)
				if (d.vertexLayout.bindings[j].binding == a.binding) {
					instanced = d.vertexLayout.bindings[j].perInstance;
					break;
				}
			D3D12_INPUT_ELEMENT_DESC e{};
			e.SemanticName = a.semanticName ? a.semanticName : "TEXCOORD";
			e.SemanticIndex = a.semanticIdx;
			e.Format = ToDXGIVertexFormat(a.format);
			e.InputSlot = a.binding;
			e.AlignedByteOffset = a.offset;
			e.InputSlotClass =
				instanced ? D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA : D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
			e.InstanceDataStepRate = instanced ? 1 : 0;
			elems.PushBack(e);
		}

		D3D12_GRAPHICS_PIPELINE_STATE_DESC psd{};
		psd.pRootSignature = rootSig;
		psd.VS = sh.vs.Bc();
		if (!sh.gs.bytecode.empty())
			psd.GS = sh.gs.Bc();
		if (!sh.hs.bytecode.empty())
			psd.HS = sh.hs.Bc();
		if (!sh.ds.bytecode.empty())
			psd.DS = sh.ds.Bc();

		psd.InputLayout = {elems.Data(), (UINT)elems.size()};
		psd.PrimitiveTopologyType = ToDX12TopologyType(d.topology);

		// Rasterizer
		psd.RasterizerState.FillMode =
			d.rasterizer.fillMode == NkFillMode::NK_FillMode_Solid ? D3D12_FILL_MODE_SOLID : D3D12_FILL_MODE_WIREFRAME;
		psd.RasterizerState.CullMode = d.rasterizer.cullMode == NkCullMode::NK_CullMode_None	? D3D12_CULL_MODE_NONE
									   : d.rasterizer.cullMode == NkCullMode::NK_CullMode_Front ? D3D12_CULL_MODE_FRONT
																								: D3D12_CULL_MODE_BACK;
		// ⚠️ RECALIBRAGE D'ENROULEMENT (essai groupe 1), CALQUE SUR CELUI DE VULKAN.
		// Le sens d'enroulement se determine sur l'AIRE SIGNEE en coordonnees de
		// framebuffer. Negativer Y en sortie du nuanceur de sommets en inverse le
		// signe -- exactement comme le viewport a hauteur negative de Vulkan, qui
		// est deja compense ici (NkVulkanDevice.cpp:1735, meme raison, meme place).
		// DX portait donc la MEME inversion, mais IMPLICITE, dans la negation du
		// generateur. La negation retiree, elle doit devenir EXPLICITE, sinon DX
		// cesse d'enrouler comme GL -- qui, lui, negate toujours.
		// Ce n'est PAS une compensation neuve : c'est la meme convention que Vulkan
		// declare deja, rendue visible sur le dorsal qui la portait en cachette.

		psd.RasterizerState.FrontCounterClockwise = d.rasterizer.frontFace != NkFrontFace::NK_FrontFace_CCW;
		psd.RasterizerState.DepthClipEnable = d.rasterizer.depthClip;
		psd.RasterizerState.DepthBias = (INT)d.rasterizer.depthBiasConst;
		psd.RasterizerState.SlopeScaledDepthBias = d.rasterizer.depthBiasSlope;
		psd.RasterizerState.MultisampleEnable = d.rasterizer.multisampleEnable;

		// Depth-stencil
		psd.DepthStencilState.DepthEnable = d.depthStencil.depthTestEnable;
		psd.DepthStencilState.DepthWriteMask =
			d.depthStencil.depthWriteEnable ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
		psd.DepthStencilState.DepthFunc = ToDX12Compare(d.depthStencil.depthCompareOp);
		psd.DepthStencilState.StencilEnable = d.depthStencil.stencilEnable;
		auto convSt = [&](const NkStencilOpState &s) -> D3D12_DEPTH_STENCILOP_DESC {
			return {ToDX12StencilOp(s.failOp), ToDX12StencilOp(s.depthFailOp), ToDX12StencilOp(s.passOp),
					ToDX12Compare(s.compareOp)};
		};
		psd.DepthStencilState.FrontFace = convSt(d.depthStencil.front);
		psd.DepthStencilState.BackFace = convSt(d.depthStencil.back);

		// Blend
		psd.BlendState.AlphaToCoverageEnable = d.blend.alphaToCoverage;
		psd.BlendState.IndependentBlendEnable = d.blend.attachments.Size() > 1;
		for (uint32 i = 0; i < d.blend.attachments.Size() && i < 8; i++) {
			auto &a = d.blend.attachments[i];
			psd.BlendState.RenderTarget[i].BlendEnable = a.blendEnable;
			psd.BlendState.RenderTarget[i].SrcBlend = ToDX12Blend(a.srcColor);
			psd.BlendState.RenderTarget[i].DestBlend = ToDX12Blend(a.dstColor);
			psd.BlendState.RenderTarget[i].BlendOp = ToDX12BlendOp(a.colorOp);
			psd.BlendState.RenderTarget[i].SrcBlendAlpha = ToDX12Blend(a.srcAlpha);
			psd.BlendState.RenderTarget[i].DestBlendAlpha = ToDX12Blend(a.dstAlpha);
			psd.BlendState.RenderTarget[i].BlendOpAlpha = ToDX12BlendOp(a.alphaOp);
			psd.BlendState.RenderTarget[i].RenderTargetWriteMask = a.colorWriteMask & 0xF;
		}

		psd.SampleMask = UINT_MAX;
		psd.SampleDesc = {(UINT)d.samples >= 1 ? (UINT)d.samples : 1u, 0};

		// ── Formats RTV/DSV EXPLICITES (fix #613) ──────────────────────────────────
		psd.NumRenderTargets = numRT;
		for (UINT i = 0; i < numRT && i < 8; i++)
			psd.RTVFormats[i] = rtvFormats[i];
		psd.DSVFormat = dsvFormat;

		if (numRT > 0 && sh.ps.bytecode.empty()) {
			NK_DX12_ERR("BuildGraphicsPSO: missing pixel shader with color outputs\n");
			return nullptr;
		}
		// PS attaché même avec 0 RTV (passe depth-only) : un PS discard-only est
		// légal en D3D12 et NÉCESSAIRE pour les ombres alpha-testées (ShadowAlpha).
		// Ne l'attacher que si numRT>0 exécutait la passe shadow SANS le discard →
		// ombre pleine sur les casters masked (bug DX12 « trous absents »).
		if (!sh.ps.bytecode.empty())
			psd.PS = sh.ps.Bc();

		ComPtr<ID3D12PipelineState> pso;
		HRESULT hr = mDevice->CreateGraphicsPipelineState(&psd, IID_PPV_ARGS(&pso));
		if (SUCCEEDED(hr) && pso && d.debugName && *d.debugName) {
			// Nom ANSI (WKPDID_D3DDebugObjectName) : apparaît dans les messages de
			// validation/DRED à la place de « Unnamed Object » : indispensable pour
			// tracer QUEL PSO est en cause (diag 921 / device removed).
			static const GUID kD3DDebugObjectName = {
				0x429b8c22, 0x9188, 0x4b0c, {0x87, 0x42, 0xac, 0xb0, 0xbf, 0x85, 0xc2, 0x71}};
			pso->SetPrivateData(kD3DDebugObjectName, (UINT)strlen(d.debugName), d.debugName);
		}
		if (FAILED(hr) || !pso) {
			NK_DX12_ERR("CreateGraphicsPipelineState failed (hr=0x%X)\n", (unsigned)hr);
			NK_DX12_ERR("  PSO desc: numInputElems=%u NumRenderTargets=%u RTV0=%d DSVFormat=%d "
						"DepthEnable=%d topoType=%d sampleCount=%u VS=%zu PS=%zu rootSig=%p\n",
						(unsigned)elems.size(), (unsigned)psd.NumRenderTargets, (int)psd.RTVFormats[0],
						(int)psd.DSVFormat, (int)psd.DepthStencilState.DepthEnable, (int)psd.PrimitiveTopologyType,
						(unsigned)psd.SampleDesc.Count, (size_t)sh.vs.bytecode.size(), (size_t)sh.ps.bytecode.size(),
						(void *)rootSig);
			for (uint32 ie = 0; ie < (uint32)elems.size(); ie++)
				NK_DX12_ERR("    in[%u] sem=%s idx=%u fmt=%d slot=%u off=%u\n", ie,
							elems[ie].SemanticName ? elems[ie].SemanticName : "(null)",
							(unsigned)elems[ie].SemanticIndex, (int)elems[ie].Format, (unsigned)elems[ie].InputSlot,
							(unsigned)elems[ie].AlignedByteOffset);
			if (mInfoQueue)
				DrainDX12InfoQueue(mInfoQueue.Get());
			return nullptr;
		}
		return pso;
	}

	// Résout le PSO de pipelineId compatible avec le RP actif (formats RTV/DSV). Réutilise
	// le PSO de base si signature identique ; sinon construit/cache une variante.
	ID3D12PipelineState *NkDirectX12Device::ResolvePipelineForRenderPass(uint64 pipelineId, NkRenderPassHandle rp) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		auto *pipe = mPipelines.Find(pipelineId);
		if (!pipe || pipe->isCompute)
			return nullptr;

		UINT numRT;
		DXGI_FORMAT rtv[8];
		DXGI_FORMAT dsv;
		RenderPassFormats(rp, numRT, rtv, dsv);
		uint64 sig = FmtSignature(numRT, rtv, dsv);

		if (sig == pipe->baseFmtSig)
			return pipe->pso.Get(); // PSO de base déjà compatible

		for (auto &v : pipe->variants)
			if (v.sig == sig && v.pso)
				return v.pso.Get();

		// Nouvelle variante : reconstruire avec les formats du RP courant.
		ComPtr<ID3D12PipelineState> pso = BuildGraphicsPSO(pipe->desc, pipe->rootSig.Get(), numRT, rtv, dsv);
		if (!pso) {
			// Echec build : retomber sur le PSO de base (au pire #613, mais pas de crash).
			return pipe->pso.Get();
		}
		NK_DX12_LOG("Resolve: variante pso=%p pour id=%llu name='%s' (sig=%llx numRT=%u rtv0=%d)\n", (void *)pso.Get(),
					(unsigned long long)pipelineId, pipe->desc.debugName ? pipe->desc.debugName : "?",
					(unsigned long long)sig, numRT, (int)rtv[0]);
		NkDX12Pipeline::NkPsoVariant nv;
		nv.sig = sig;
		nv.pso = pso;
		pipe->variants.PushBack(nv);
		return pso.Get();
	}

	NkPipelineHandle NkDirectX12Device::CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		auto sit = mShaders.Find(d.shader.id);
		if (!sit)
			return {};
		auto &sh = *sit;
		if (sh.vs.bytecode.empty()) {
			NK_DX12_ERR("CreateGraphicsPipeline: missing vertex shader bytecode\n");
			return {};
		}

		auto rootSig = CreateDefaultRootSignature(false);
		if (!rootSig) {
			NK_DX12_ERR("CreateGraphicsPipeline: root signature invalid\n");
			return {};
		}

		// Formats RTV/DSV du PSO de BASE = ceux de d.renderPass (ou fallback swapchain).
		// Le bon format pour chaque passe est ensuite garanti au 1er bind via
		// ResolvePipelineForRenderPass (fix #613) qui construit une variante au besoin.
		UINT numRT;
		DXGI_FORMAT rtv[8];
		DXGI_FORMAT dsv;
		RenderPassFormats(d.renderPass, numRT, rtv, dsv);

		ComPtr<ID3D12PipelineState> pso = BuildGraphicsPSO(d, rootSig.Get(), numRT, rtv, dsv);
		if (!pso)
			return {}; // BuildGraphicsPSO a déjà loggé le détail.

		NkDX12Pipeline p;
		p.pso = pso;
		p.rootSig = rootSig;
		p.isCompute = false;
		p.topology = ToDX12Topology(d.topology);
		p.desc = d;									  // pour reconstruire les variantes
		p.baseFmtSig = FmtSignature(numRT, rtv, dsv); // signature du PSO de base
		for (uint32 i = 0; i < d.vertexLayout.bindings.Size(); ++i) {
			const NkVertexBinding &b = d.vertexLayout.bindings[i];
			if (b.binding < D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT)
				p.vertexStrides[b.binding] = b.stride;
		}

		uint64 hid = NextId();
		mPipelines[hid] = std::move(p);
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	NkPipelineHandle NkDirectX12Device::CreateComputePipeline(const NkComputePipelineDesc &d) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		auto sit = mShaders.Find(d.shader.id);
		if (!sit)
			return {};
		auto &sh = *sit;
		if (sh.cs.bytecode.empty()) {
			NK_DX12_ERR("CreateComputePipeline: missing compute shader bytecode\n");
			return {};
		}

		auto rootSig = CreateDefaultRootSignature(true);
		if (!rootSig) {
			NK_DX12_ERR("CreateComputePipeline: root signature invalid\n");
			return {};
		}

		D3D12_COMPUTE_PIPELINE_STATE_DESC cpd{};
		cpd.pRootSignature = rootSig.Get();
		cpd.CS = sh.cs.Bc();

		ComPtr<ID3D12PipelineState> pso;
		HRESULT hr = mDevice->CreateComputePipelineState(&cpd, IID_PPV_ARGS(&pso));
		if (FAILED(hr) || !pso) {
			NK_DX12_ERR("CreateComputePipelineState failed (hr=0x%X)\n", (unsigned)hr);
			return {};
		}

		NkDX12Pipeline p;
		p.pso = pso;
		p.rootSig = rootSig;
		p.isCompute = true;
		uint64 hid = NextId();
		mPipelines[hid] = std::move(p);
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX12Device::DeferRelease(const ComPtr<IUnknown> &obj) {
		if (!obj)
			return;
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		NkDeferredRelease e;
		e.obj = obj;
		e.fenceValue = mFenceValue + 1; // valeur signalée à la FIN de la frame courante
		mDeferredReleases.PushBack(std::move(e));
	}

	void NkDirectX12Device::DrainDeferredReleases(UINT64 completedFence) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		for (uint32 i = 0; i < mDeferredReleases.Size();) {
			if (mDeferredReleases[i].fenceValue <= completedFence) {
				mDeferredReleases[i] = std::move(mDeferredReleases[mDeferredReleases.Size() - 1]);
				mDeferredReleases.PopBack();
			} else {
				++i;
			}
		}
	}

	void NkDirectX12Device::DestroyPipeline(NkPipelineHandle &h) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		// Release DIFFÉRÉ : le PSO peut être référencé par la cmd list en cours
		// d'enregistrement ou une frame en vol (cf. mDeferredReleases).
		auto *pipe = mPipelines.Find(h.id);
		if (pipe) {
			NK_DX12_LOG("DestroyPipeline id=%llu pso=%p name='%s' (release differe fence=%llu)\n",
						(unsigned long long)h.id, (void *)pipe->pso.Get(),
						pipe->desc.debugName ? pipe->desc.debugName : "?", (unsigned long long)(mFenceValue + 1));
			DeferRelease(pipe->pso);
			DeferRelease(pipe->rootSig);
			for (auto &v : pipe->variants)
				DeferRelease(v.pso);
		}
		mPipelines.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Render Passes & Framebuffers (metadata only en DX12)
	// =============================================================================
	NkRenderPassHandle NkDirectX12Device::CreateRenderPass(const NkRenderPassDesc &d) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		uint64 hid = NextId();
		mRenderPasses[hid] = {d};
		NkRenderPassHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX12Device::DestroyRenderPass(NkRenderPassHandle &h) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		mRenderPasses.Erase(h.id);
		h.id = 0;
	}

	NkFramebufferHandle NkDirectX12Device::CreateFramebuffer(const NkFramebufferDesc &d) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		NkDX12Framebuffer fb;
		fb.w = d.width;
		fb.h = d.height;

		// Cause A (ecran noir DX12) : on synthetise un NkRenderPass dont les formats
		// d'attachments = formats REELS des textures du FB. Ce RP est expose via
		// GetFramebufferRenderPass() ; le renderer s'en sert pour creer ses PSO offscreen
		// (Geometry R16F, post-process R8/R16...). Sans ca, pd.renderPass reste {} cote
		// renderer => CreateGraphicsPipeline tombe sur le fallback swapchain B8G8R8A8_UNORM
		// => RENDER_TARGET_FORMAT_MISMATCH_PIPELINE_STATE (#613) au draw, rien ne s'affiche.
		// (Le FB peut aussi etre cree avec un d.renderPass explicite : on le respecte alors.)
		NkRenderPassDesc rpd;

		for (uint32 i = 0; i < d.colorAttachments.Size(); i++) {
			auto it = mTextures.Find(d.colorAttachments[i].id);
			if (it) {
				fb.rtvIdxs[fb.rtvCount] = it->rtvIdx;
				fb.colorTexIds[fb.rtvCount] = d.colorAttachments[i].id;
				fb.rtvCount++;
				NkAttachmentDesc ad;
				ad.format = it->desc.format;		  // format reel de la texture RT
				ad.loadOp = NkLoadOp::NK_LoadOp_Load; // sans incidence sur la compat PSO
				ad.storeOp = NkStoreOp::NK_StoreOp_Store;
				rpd.AddColor(ad);
			}
		}
		if (d.depthAttachment.IsValid()) {
			auto it = mTextures.Find(d.depthAttachment.id);
			if (it) {
				fb.dsvIdx = it->dsvIdx;
				fb.depthTexId = d.depthAttachment.id;
				NkAttachmentDesc dad;
				dad.format = it->desc.format;
				dad.loadOp = NkLoadOp::NK_LoadOp_Load;
				dad.storeOp = NkStoreOp::NK_StoreOp_Store;
				rpd.SetDepth(dad);
			}
		}

		// Respecte un renderPass fourni explicitement ; sinon synthetise depuis les formats.
		if (d.renderPass.IsValid() && mRenderPasses.Find(d.renderPass.id)) {
			fb.renderPassHandle = d.renderPass;
		} else {
			uint64 rpid = NextId();
			mRenderPasses[rpid] = {rpd};
			fb.renderPassHandle.id = rpid;
		}

		uint64 hid = NextId();
		mFramebuffers[hid] = fb;
		NkFramebufferHandle h;
		h.id = hid;
		return h;
	}

	NkRenderPassHandle NkDirectX12Device::GetFramebufferRenderPass(NkFramebufferHandle fb) const {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		const auto *it = mFramebuffers.Find(fb.id);
		return it ? it->renderPassHandle : NkRenderPassHandle{};
	}

	void NkDirectX12Device::DestroyFramebuffer(NkFramebufferHandle &h) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		// Libere le RP synthetise par CreateFramebuffer (sauf si c'est le RP swapchain
		// partage ou un RP fourni explicitement et detenu ailleurs).
		if (auto *fbo = mFramebuffers.Find(h.id)) {
			if (fbo->renderPassHandle.IsValid() && fbo->renderPassHandle.id != mSwapchainRP.id)
				mRenderPasses.Erase(fbo->renderPassHandle.id);
		}
		mFramebuffers.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Descriptor Sets
	// =============================================================================
	NkDescSetHandle NkDirectX12Device::CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		uint64 hid = NextId();
		mDescLayouts[hid] = {d};
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX12Device::DestroyDescriptorSetLayout(NkDescSetHandle &h) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		mDescLayouts.Erase(h.id);
		h.id = 0;
	}

	NkDescSetHandle NkDirectX12Device::AllocateDescriptorSet(NkDescSetHandle layout) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		NkDX12DescSet ds;
		ds.layoutId = layout.id;
		uint64 hid = NextId();
		mDescSets[hid] = ds;
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX12Device::FreeDescriptorSet(NkDescSetHandle &h) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		mDescSets.Erase(h.id);
		h.id = 0;
	}

	void NkDirectX12Device::UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 n) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		for (uint32 i = 0; i < n; i++) {
			auto &w = writes[i];
			auto sit = mDescSets.Find(w.set.id);
			if (!sit)
				continue;

			NkDX12DescSet::Binding b;
			b.slot = w.binding;
			b.type = w.type;
			b.bufId = w.buffer.id;
			b.texId = w.texture.id;
			b.sampId = w.sampler.id;

			// Remplacer si le slot existe déjà
			bool found = false;
			for (auto &existing : sit->bindings)
				if (existing.slot == w.binding) {
					existing = b;
					found = true;
					break;
				}
			if (!found)
				sit->bindings.PushBack(b);
		}
	}

	// =============================================================================
	// Command Buffers
	// =============================================================================
	NkICommandBuffer *NkDirectX12Device::CreateCommandBuffer(NkCommandBufferType t) {
		NkDirectX12CommandBuffer *cb = nkentseu::memory::NkGetDefaultAllocator().New<NkDirectX12CommandBuffer>(this, t);
		if (!cb->IsValid()) {
			nkentseu::memory::NkGetDefaultAllocator().Delete(cb);
			return nullptr;
		}
		return cb;
	}

	void NkDirectX12Device::DestroyCommandBuffer(NkICommandBuffer *&cb) {
		nkentseu::memory::NkGetDefaultAllocator().Delete(cb);
		cb = nullptr;
	}

