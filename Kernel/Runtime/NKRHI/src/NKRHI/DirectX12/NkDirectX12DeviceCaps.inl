/**
 * @file NkDirectX12DeviceCaps.inl
 * @brief Les capacités du périphérique DirectX 12 (QueryCaps) et ses accesseurs internes vers les objets D3D12
 *        (ressources, descripteurs, pipelines) employés par le tampon de commandes.
 * @note Morceau de NkDirectX12Device.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkDirectX12Device.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Caps
	// =============================================================================
	void NkDirectX12Device::QueryCaps() {
		D3D12_FEATURE_DATA_D3D12_OPTIONS opts{};
		mDevice->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &opts, sizeof(opts));

		mCaps.tessellationShaders = true;
		mCaps.geometryShaders = true;
		mCaps.computeShaders = NkDeviceInitComputeEnabledForApi(mInit, NkGraphicsApi::NK_GraphicsApi_DX12);
		mCaps.drawIndirect = true;
		mCaps.multiViewport = true;
		mCaps.independentBlend = true;
		mCaps.textureCompressionBC = true;
		mCaps.maxTextureDim2D = 16384;
		mCaps.maxTextureDim3D = 2048;
		mCaps.maxColorAttachments = 8;
		mCaps.maxVertexAttributes = 32;
		mCaps.maxPushConstantBytes = 128;
		mCaps.minUniformBufferAlign = 256;
		mCaps.maxComputeGroupSizeX = 1024;
		mCaps.maxComputeGroupSizeY = 1024;
		mCaps.maxComputeGroupSizeZ = 64;
		mCaps.msaa2x = mCaps.msaa4x = mCaps.msaa8x = true;
		mCaps.timestampQueries = true;
		mCaps.meshShaders = (opts.ResourceHeapTier >= D3D12_RESOURCE_HEAP_TIER_2);
	}

	// =============================================================================
	// Accesseurs internes
	// =============================================================================
	ID3D12Resource *NkDirectX12Device::GetDX12Buffer(uint64 id) const {
		auto it = mBuffers.Find(id);
		return it ? it->resource.Get() : nullptr;
	}

	ID3D12Resource *NkDirectX12Device::GetDX12Texture(uint64 id) const {
		auto it = mTextures.Find(id);
		return it ? it->resource.Get() : nullptr;
	}

	DXGI_FORMAT NkDirectX12Device::GetTextureDXGIFormat(uint64 id) const {
		auto it = mTextures.Find(id);
		return it ? ToDXGIFormat(it->desc.format) : DXGI_FORMAT_R8G8B8A8_UNORM;
	}

	D3D12_GPU_VIRTUAL_ADDRESS NkDirectX12Device::GetBufferGPUAddr(uint64 id) const {
		auto it = mBuffers.Find(id);
		return it ? it->gpuAddr : 0;
	}

	UINT NkDirectX12Device::GetBufferCbvIndex(uint64 id) const {
		auto it = mBuffers.Find(id);
		return it ? it->cbvIdx : UINT_MAX;
	}

	bool NkDirectX12Device::PeekBufferFloats(uint64 bufId, float *out, uint32 n, uint32 floatOffset) const {
		auto it = mBuffers.Find(bufId);
		if (!it || !it->mapped)
			return false;
		uint64 byteOff = (uint64)floatOffset * sizeof(float);
		if (byteOff + (uint64)n * sizeof(float) > it->desc.sizeBytes)
			return false;
		memcpy(out, (const uint8 *)it->mapped + byteOff, (size_t)n * sizeof(float));
		return true;
	}

	UINT NkDirectX12Device::GetBufferSrvIndex(uint64 id) const {
		auto it = mBuffers.Find(id);
		return it ? it->srvIdx : UINT_MAX;
	}

	UINT NkDirectX12Device::GetBufferUavIndex(uint64 id) const {
		auto it = mBuffers.Find(id);
		return it ? it->uavIdx : UINT_MAX;
	}

	UINT NkDirectX12Device::GetTextureSrvIndex(uint64 id) const {
		auto it = mTextures.Find(id);
		return it ? it->srvIdx : UINT_MAX;
	}

	UINT NkDirectX12Device::GetTextureUavIndex(uint64 id) const {
		auto it = mTextures.Find(id);
		return it ? it->uavIdx : UINT_MAX;
	}

	// (02/12/2026) LES LIAISONS ORPHELINES (NkOrphanBindings.h) -------------------------------------------
	UINT NkDirectX12Device::OrphanBinding(const char *what, uint64 id, UINT isNull) {
		if (NkRhiBindingMutation())
			return UINT_MAX; // la contre-epreuve du banc : le comportement d'avant (rien de copie, le bloc garde
							 // l'ancien)
		++mOrphanBindings;
		if (mOrphanBindings <= kNkRhiBindingLogMax)
			NK_DX12_ERR(
				"LIAISON ORPHELINE : %s #%llu detruit(e) encore lie(e) : descripteur nul a la place (%llu en tout)\n",
				what, (unsigned long long)id, (unsigned long long)mOrphanBindings);
		return isNull;
	}

	UINT NkDirectX12Device::SrvBoundTexture(uint64 id) {
		auto it = mTextures.Find(id);
		return it ? it->srvIdx : OrphanBinding("texture (SRV)", id, mNullSrvIdx);
	}

	UINT NkDirectX12Device::UavBoundTexture(uint64 id) {
		auto it = mTextures.Find(id);
		return it ? it->uavIdx : OrphanBinding("texture (UAV)", id, mNullUavIdx);
	}

	UINT NkDirectX12Device::CbvBoundBuffer(uint64 id) {
		auto it = mBuffers.Find(id);
		return it ? it->cbvIdx : OrphanBinding("tampon (CBV)", id, mDefaultCbvIdx);
	}

	UINT NkDirectX12Device::SrvBoundBuffer(uint64 id) {
		auto it = mBuffers.Find(id);
		return it ? it->srvIdx : OrphanBinding("tampon (SRV)", id, mNullSrvIdx);
	}

	UINT NkDirectX12Device::UavBoundBuffer(uint64 id) {
		auto it = mBuffers.Find(id);
		return it ? it->uavIdx : OrphanBinding("tampon (UAV)", id, mNullUavIdx);
	}

	bool NkDirectX12Device::FramebufferUsable(uint64 fbId) {
		auto *fb = mFramebuffers.Find(fbId);
		if (!fb)
			return false;
		if (NkRhiBindingMutation())
			return true;
		for (UINT i = 0; i < fb->rtvCount && i < 8; ++i)
			if (fb->colorTexIds[i] != 0 && !mTextures.Find(fb->colorTexIds[i])) {
				OrphanBinding("cible de couleur (passe refusee)", fb->colorTexIds[i], 0);
				return false;
			}
		if (fb->depthTexId != 0 && !mTextures.Find(fb->depthTexId)) {
			OrphanBinding("cible de profondeur (passe refusee)", fb->depthTexId, 0);
			return false;
		}
		return true;
	}

	// (02/12/2026, demande de noyaux-vitesse) le retour lu, jamais ignore (voir NkIDevice::NkDeviceError)
	void NkDirectX12Device::CheckRemoval(const char *ou, HRESULT hr) {
		if (mDeviceError != NkDeviceError::NK_DeviceError_None || NkRhiSubmitMutation())
			return;
		const HRESULT rr = mDevice ? mDevice->GetDeviceRemovedReason() : S_OK;
		if (SUCCEEDED(hr) && SUCCEEDED(rr))
			return;
		if (SUCCEEDED(rr) && (hr == DXGI_STATUS_OCCLUDED || hr == DXGI_ERROR_WAS_STILL_DRAWING))
			return; // pas des erreurs : une fenetre cachee, une image pas encore prete
		const HRESULT code = FAILED(rr) ? rr : hr;
		NkDeviceError e = NkDeviceError::NK_DeviceError_Submit_Refused;
		if (code == DXGI_ERROR_DEVICE_REMOVED || code == DXGI_ERROR_DEVICE_HUNG || code == DXGI_ERROR_DEVICE_RESET ||
			code == DXGI_ERROR_DRIVER_INTERNAL_ERROR)
			e = NkDeviceError::NK_DeviceError_Device_Lost;
		else if (code == E_OUTOFMEMORY)
			e = NkDeviceError::NK_DeviceError_Out_Of_Memory;
		if (RecordDeviceError(e, ou, (int64)(uint32)code))
			NK_DX12_ERR("ERREUR DU PERIPHERIQUE : %s\n", mDeviceErrorText);
	}

	UINT NkDirectX12Device::GetSamplerHeapIndex(uint64 id) const {
		auto it = mSamplers.Find(id);
		return it ? it->heapIdx : UINT_MAX;
	}

	bool NkDirectX12Device::IsSwapchainTexture(uint64 id) const {
		auto it = mTextures.Find(id);
		return it ? it->isSwapchain : false;
	}

	void NkDirectX12Device::TransitionTextureState(ID3D12GraphicsCommandList *cmd, uint64 textureId,
												   D3D12_RESOURCE_STATES to) {
		auto it = mTextures.Find(textureId);
		if (!it || !cmd)
			return;
		TransitionResource(cmd, it->resource.Get(), it->state, to);
		it->state = to;
	}

	const NkDX12Pipeline *NkDirectX12Device::GetPipeline(uint64 id) const {
		auto it = mPipelines.Find(id);
		return it;
	}

	const NkDX12DescSet *NkDirectX12Device::GetDescSet(uint64 id) const {
		auto it = mDescSets.Find(id);
		return it;
	}

	const NkDX12Framebuffer *NkDirectX12Device::GetFBO(uint64 id) const {
		auto it = mFramebuffers.Find(id);
		return it;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE NkDirectX12Device::GetRTV(UINT idx) const {
		D3D12_CPU_DESCRIPTOR_HANDLE h = mRtvHeap.cpuBase;
		h.ptr += (SIZE_T)idx * mRtvHeap.incrementSize;
		return h;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE NkDirectX12Device::GetDSV(UINT idx) const {
		D3D12_CPU_DESCRIPTOR_HANDLE h = mDsvHeap.cpuBase;
		h.ptr += (SIZE_T)idx * mDsvHeap.incrementSize;
		return h;
	}

