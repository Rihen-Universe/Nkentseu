/**
 * @file NkDirectX12DeviceResources.inl
 * @brief Les ressources du périphérique DirectX 12 : tampons (création, écriture, lecture, projection), textures
 *        (création, écriture, régions, mipmaps) et échantillonneurs.
 * @note Morceau de NkDirectX12Device.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkDirectX12Device.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Buffers
	// =============================================================================
	NkBufferHandle NkDirectX12Device::CreateBuffer(const NkBufferDesc &desc) {
		bool uploadAfterCreate = false;
		const void *uploadData = desc.initialData;
		NkBufferHandle h;

		{
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);

			D3D12_HEAP_TYPE heapType = D3D12_HEAP_TYPE_DEFAULT;
			D3D12_RESOURCE_STATES initState = D3D12_RESOURCE_STATE_COMMON;
			bool persistentMap = false;

			switch (desc.usage) {
				case NkResourceUsage::NK_ResourceUsage_Upload:
					heapType = D3D12_HEAP_TYPE_UPLOAD;
					initState = D3D12_RESOURCE_STATE_GENERIC_READ;
					persistentMap = true;
					break;
				case NkResourceUsage::NK_ResourceUsage_Readback:
					heapType = D3D12_HEAP_TYPE_READBACK;
					initState = D3D12_RESOURCE_STATE_COPY_DEST;
					persistentMap = true;
					break;
				default:
					break;
			}

			// Aligner la taille sur 256 pour les CBV
			uint64 alignedSize = desc.sizeBytes;
			if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Uniform_Buffer) ||
				desc.type == NkBufferType::NK_BufferType_Uniform)
				alignedSize = (alignedSize + 255) & ~255ull;

			D3D12_RESOURCE_DESC rd{};
			rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
			rd.Alignment = 0;
			rd.Width = alignedSize;
			rd.Height = 1;
			rd.DepthOrArraySize = 1;
			rd.MipLevels = 1;
			rd.Format = DXGI_FORMAT_UNKNOWN;
			rd.SampleDesc.Count = 1;
			rd.SampleDesc.Quality = 0;
			rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
			rd.Flags = D3D12_RESOURCE_FLAG_NONE;
			// Un storage buffer reçoit un UAV plus bas (CreateUnorderedAccessView). DX12
			// EXIGE que la ressource ait été créée avec ALLOW_UNORDERED_ACCESS, sinon la
			// création de l'UAV retire le device (DXGI_ERROR_INVALID_CALL). Le flag n'est
			// valide que sur un heap DEFAULT (interdit sur UPLOAD/READBACK).
			if ((NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Storage_Buffer) ||
				 desc.type == NkBufferType::NK_BufferType_Storage) &&
				heapType == D3D12_HEAP_TYPE_DEFAULT)
				rd.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

			D3D12_HEAP_PROPERTIES hp{};
			hp.Type = heapType;
			hp.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
			hp.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
			hp.CreationNodeMask = 1;
			hp.VisibleNodeMask = 1;

			ComPtr<ID3D12Resource> res;
			HRESULT hr = mDevice->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, initState, nullptr,
														  IID_PPV_ARGS(&res));
			if (FAILED(hr) || !res) {
				NK_DX12_ERR("CreateCommittedResource (buffer) failed (hr=0x%X)\n", (unsigned)hr);
				return {};
			}

			NkDX12Buffer b;
			b.resource = res;
			b.gpuAddr = res->GetGPUVirtualAddress();
			b.desc = desc;
			b.state = initState;

			if (persistentMap) {
				D3D12_RANGE r{};
				hr = res->Map(0, &r, &b.mapped);
				if (FAILED(hr)) {
					NK_DX12_ERR("Map(buffer) failed (hr=0x%X)\n", (unsigned)hr);
					return {};
				}
			}

			// Créer les vues selon les flags
			if (desc.type == NkBufferType::NK_BufferType_Uniform ||
				NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Uniform_Buffer)) {
				b.cbvIdx = mCbvSrvUavHeap.allocated;
				D3D12_CONSTANT_BUFFER_VIEW_DESC cbvd{};
				cbvd.BufferLocation = b.gpuAddr;
				cbvd.SizeInBytes = (UINT)alignedSize;
				mDevice->CreateConstantBufferView(&cbvd, mCbvSrvUavHeap.AllocCPU());
			}

			if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Storage_Buffer) ||
				desc.type == NkBufferType::NK_BufferType_Storage) {
				b.srvIdx = mCbvSrvUavHeap.allocated;
				// RAW (ByteAddressBuffer) : SPIRV-Cross convertit un `readonly buffer`
				// GLSL en `ByteAddressBuffer` HLSL (acces .Load<T> par offset octet),
				// PAS en `StructuredBuffer<T>`. Une vue STRUCTURED (stride 4) serait
				// incompatible avec le ByteAddressBuffer du shader -> lecture invalide.
				// RAW exige R32_TYPELESS + FLAG_RAW + NumElements en mots de 4 octets.
				D3D12_SHADER_RESOURCE_VIEW_DESC srvd{};
				srvd.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
				srvd.Format = DXGI_FORMAT_R32_TYPELESS;
				srvd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
				srvd.Buffer.NumElements = (UINT)(desc.sizeBytes / sizeof(uint32_t));
				srvd.Buffer.StructureByteStride = 0;
				srvd.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_RAW;
				mDevice->CreateShaderResourceView(res.Get(), &srvd, mCbvSrvUavHeap.AllocCPU());

				b.uavIdx = mCbvSrvUavHeap.allocated;
				D3D12_UNORDERED_ACCESS_VIEW_DESC uavd{};
				uavd.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
				// RAW (comme la SRV ci-dessus) : SPIRV-Cross convertit un `buffer` GLSL
				// read-write en `RWByteAddressBuffer` HLSL (acces .Store<T>/.Load<T> par
				// offset octet), PAS en `RWStructuredBuffer<T>`. Une UAV STRUCTURED
				// (stride 4, FLAG_NONE) est INCOMPATIBLE avec le RWByteAddressBuffer du
				// shader -> writes perdues -> resultat compute 0 (bug DX12). RAW exige
				// R32_TYPELESS + FLAG_RAW + NumElements en mots de 4 octets.
				uavd.Format = DXGI_FORMAT_R32_TYPELESS;
				uavd.Buffer.NumElements = (UINT)(desc.sizeBytes / sizeof(uint32_t));
				uavd.Buffer.StructureByteStride = 0;
				uavd.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
				mDevice->CreateUnorderedAccessView(res.Get(), nullptr, &uavd, mCbvSrvUavHeap.AllocCPU());
			}

			// Upload données initiales
			if (uploadData) {
				if (b.mapped) {
					memcpy(b.mapped, uploadData, (size_t)desc.sizeBytes);
				} else {
					// Important: ne pas créer un staging buffer sous ce lock (deadlock récursif).
					uploadAfterCreate = true;
				}
			}

			uint64 hid = NextId();
			mBuffers[hid] = b;
			h.id = hid;
		}

		if (uploadAfterCreate) {
			WriteBuffer(h, uploadData, desc.sizeBytes, 0);
		}
		return h;
	}

	void NkDirectX12Device::DestroyBuffer(NkBufferHandle &h) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		auto it = mBuffers.Find(h.id);
		if (!it)
			return;
		if (it->mapped)
			it->resource->Unmap(0, nullptr);
		DeferRelease(it->resource); // même hazard que DestroyPipeline
		mBuffers.Erase(h.id);
		h.id = 0;
	}

	bool NkDirectX12Device::WriteBuffer(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		if (it->mapped) {
			memcpy((uint8 *)it->mapped + off, data, (size_t)sz);
			return true;
		}
		// Via upload
		NkBufferDesc sd = NkBufferDesc::Staging(sz);
		auto stageH = CreateBuffer(sd);
		auto &stage = mBuffers[stageH.id];
		memcpy(stage.mapped, data, (size_t)sz);
		ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
			auto prevState = it->state;
			TransitionResource(cmd, it->resource.Get(), prevState, D3D12_RESOURCE_STATE_COPY_DEST);
			cmd->CopyBufferRegion(it->resource.Get(), off, stage.resource.Get(), 0, sz);
			TransitionResource(cmd, it->resource.Get(), D3D12_RESOURCE_STATE_COPY_DEST, prevState);
		});
		DestroyBuffer(stageH);
		return true;
	}

	bool NkDirectX12Device::WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		if (it->mapped) {
			memcpy((uint8 *)it->mapped + off, data, (size_t)sz);
			return true;
		}
		return WriteBuffer(buf, data, sz, off);
	}

	bool NkDirectX12Device::ReadBuffer(NkBufferHandle buf, void *out, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		if (it->mapped) {
			memcpy(out, (uint8 *)it->mapped + off, (size_t)sz);
			return true;
		}
		NkBufferDesc sd = NkBufferDesc::Staging(sz);
		sd.usage = NkResourceUsage::NK_ResourceUsage_Readback;
		auto stageH = CreateBuffer(sd);
		auto &stage = mBuffers[stageH.id];
		ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
			TransitionResource(cmd, it->resource.Get(), it->state, D3D12_RESOURCE_STATE_COPY_SOURCE);
			cmd->CopyBufferRegion(stage.resource.Get(), 0, it->resource.Get(), off, sz);
			TransitionResource(cmd, it->resource.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, it->state);
		});
		memcpy(out, stage.mapped, (size_t)sz);
		DestroyBuffer(stageH);
		return true;
	}

	NkMappedMemory NkDirectX12Device::MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return {};
		if (it->mapped) {
			uint64 mapSz = sz > 0 ? sz : it->desc.sizeBytes - off;
			return {(uint8 *)it->mapped + off, mapSz};
		}
		void *ptr = nullptr;
		D3D12_RANGE r{};
		// Echec -> memoire NULLE, jamais « nul + decalage » : ajouter un decalage
		// a un pointeur nul rend un pointeur NON NUL et invalide, qui traverse
		// intact le `if (!ptr)` de l'appelant. L'echec doit rester visible.
		if (FAILED(it->resource->Map(0, &r, &ptr)) || !ptr)
			return {};
		uint64 mapSz = sz > 0 ? sz : it->desc.sizeBytes - off;
		return {(uint8 *)ptr + off, mapSz};
	}

	void NkDirectX12Device::UnmapBuffer(NkBufferHandle buf) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return;
		if (!it->mapped)
			it->resource->Unmap(0, nullptr);
	}

	// =============================================================================
	// Textures
	// =============================================================================
	NkTextureHandle NkDirectX12Device::CreateTexture(const NkTextureDesc &desc) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);

		DXGI_FORMAT fmt = ToDXGIFormat(desc.format);
		bool isDepth = NkFormatIsDepth(desc.format);
		const bool depthSrvRequested = isDepth && NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Shader_Resource);
		// Textures 3D volumétriques (VoxelAO, LUT couleur 3D…). DX12 EXIGE
		// D3D12_RESOURCE_DIMENSION_TEXTURE3D + des vues SRV/UAV TEXTURE3D ; sans cela
		// un UAV ne peut pas être créé sur une ressource sans ALLOW_UNORDERED_ACCESS
		// -> "Removing Device" (cause du crash DX12 demo5 VoxelAO).
		const bool is3D = (desc.type == NkTextureType::NK_TextureType_Tex_3D) || (desc.depth > 1);
		DXGI_FORMAT dsvFormat = DXGI_FORMAT_UNKNOWN;
		DXGI_FORMAT depthSrvFormat = DXGI_FORMAT_UNKNOWN;

		D3D12_RESOURCE_DESC rd{};
		rd.Dimension = is3D ? D3D12_RESOURCE_DIMENSION_TEXTURE3D : D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		rd.Width = desc.width;
		rd.Height = desc.height;
		rd.DepthOrArraySize = is3D ? (UINT16)math::NkMax(desc.depth, 1u) : (UINT16)math::NkMax(desc.arrayLayers, 1u);
		rd.MipLevels = (UINT16)(desc.mipLevels == 0 ? (uint32)(floor(log2(math::NkMax(desc.width, desc.height))) + 1)
													: desc.mipLevels);
		rd.SampleDesc = {(UINT)desc.samples, 0};
		rd.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

		if (isDepth) {
			if (desc.format == NkGPUFormat::NK_GPUFormat_D32_Float) {
				rd.Format = depthSrvRequested ? DXGI_FORMAT_R32_TYPELESS : DXGI_FORMAT_D32_FLOAT;
				dsvFormat = DXGI_FORMAT_D32_FLOAT;
				depthSrvFormat = DXGI_FORMAT_R32_FLOAT;
			} else {
				rd.Format = depthSrvRequested ? DXGI_FORMAT_R24G8_TYPELESS : DXGI_FORMAT_D24_UNORM_S8_UINT;
				dsvFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
				depthSrvFormat = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
			}
			rd.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
		} else {
			rd.Format = fmt;
			rd.Flags = D3D12_RESOURCE_FLAG_NONE;
			if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target))
				rd.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
			if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Unordered_Access))
				rd.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		}

		// Valeur de clear OPTIMISÉE : DOIT matcher la couleur/depth réellement utilisée au
		// clear (sinon D3D12 warning #820 "clear values do not match" → clear lent + flood
		// de logs qui tue les FPS). On prend la valeur fournie par le desc (le render graph
		// la renseigne avec la couleur de clear de la passe qui écrit ce RT).
		D3D12_CLEAR_VALUE clearVal{};
		D3D12_CLEAR_VALUE *pClear = nullptr;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target) && !isDepth) {
			clearVal.Format = rd.Format;
			clearVal.Color[0] = desc.optClearColor.r;
			clearVal.Color[1] = desc.optClearColor.g;
			clearVal.Color[2] = desc.optClearColor.b;
			clearVal.Color[3] = desc.optClearColor.a;
			pClear = &clearVal;
		} else if (isDepth) {
			clearVal.Format = dsvFormat;
			clearVal.DepthStencil = {desc.optClearDepth, 0};
			pClear = &clearVal;
		}

		D3D12_RESOURCE_STATES initState = isDepth ? D3D12_RESOURCE_STATE_DEPTH_WRITE
												  : (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target)
														 ? D3D12_RESOURCE_STATE_RENDER_TARGET
														 : D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

		D3D12_HEAP_PROPERTIES hp{};
		hp.Type = D3D12_HEAP_TYPE_DEFAULT;
		hp.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
		hp.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
		hp.CreationNodeMask = 1;
		hp.VisibleNodeMask = 1;
		ComPtr<ID3D12Resource> res;
		HRESULT hr =
			mDevice->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, initState, pClear, IID_PPV_ARGS(&res));
		if (FAILED(hr) || !res) {
			NK_DX12_ERR("CreateCommittedResource (texture) failed (hr=0x%X)\n", (unsigned)hr);
			return {};
		}

		NkDX12Texture t;
		t.resource = res;
		t.desc = desc;
		t.format = rd.Format;
		t.state = initState;

		// Créer les vues
		if (isDepth) {
			t.dsvIdx = mDsvHeap.allocated;
			D3D12_DEPTH_STENCIL_VIEW_DESC dsvd{};
			dsvd.Format = dsvFormat;
			dsvd.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
			mDevice->CreateDepthStencilView(res.Get(), &dsvd, mDsvHeap.AllocCPU());

			if (depthSrvRequested) {
				t.srvIdx = mCbvSrvUavHeap.allocated;
				D3D12_SHADER_RESOURCE_VIEW_DESC srvd{};
				srvd.Format = depthSrvFormat;
				srvd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
				srvd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
				srvd.Texture2D.MipLevels = rd.MipLevels;
				mDevice->CreateShaderResourceView(res.Get(), &srvd, mCbvSrvUavHeap.AllocCPU());
			}
		} else {
			if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target)) {
				t.rtvIdx = mRtvHeap.allocated;
				mDevice->CreateRenderTargetView(res.Get(), nullptr, mRtvHeap.AllocCPU());
			}
			if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Shader_Resource) ||
				(!NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target) && !isDepth)) {
				t.srvIdx = mCbvSrvUavHeap.allocated;
				D3D12_SHADER_RESOURCE_VIEW_DESC srvd{};
				srvd.Format = fmt;
				srvd.ViewDimension =
					is3D ? D3D12_SRV_DIMENSION_TEXTURE3D
						 : (desc.type == NkTextureType::NK_TextureType_Cube ? D3D12_SRV_DIMENSION_TEXTURECUBE
																			: D3D12_SRV_DIMENSION_TEXTURE2D);
				srvd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
				if (is3D)
					srvd.Texture3D.MipLevels = rd.MipLevels;
				else if (desc.type == NkTextureType::NK_TextureType_Cube)
					srvd.TextureCube.MipLevels = rd.MipLevels;
				else
					srvd.Texture2D.MipLevels = rd.MipLevels;
				mDevice->CreateShaderResourceView(res.Get(), &srvd, mCbvSrvUavHeap.AllocCPU());
			}
			if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Unordered_Access)) {
				t.uavIdx = mCbvSrvUavHeap.allocated;
				D3D12_UNORDERED_ACCESS_VIEW_DESC uavd{};
				D3D12_UNORDERED_ACCESS_VIEW_DESC *pUavd = nullptr;
				if (is3D) {
					uavd.Format = fmt;
					uavd.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE3D;
					uavd.Texture3D.MipSlice = 0;
					uavd.Texture3D.FirstWSlice = 0;
					uavd.Texture3D.WSize = (UINT)math::NkMax(desc.depth, 1u);
					pUavd = &uavd;
				}
				mDevice->CreateUnorderedAccessView(res.Get(), nullptr, pUavd, mCbvSrvUavHeap.AllocCPU());
			}
		}

		// Upload données initiales
		if (desc.initialData) {
			uint32 bpp = NkFormatBytesPerPixel(desc.format);
			uint32 rowPitch = desc.rowPitch > 0 ? desc.rowPitch : desc.width * bpp;
			// DX12 exige que le RowPitch du placed-footprint soit aligné sur 256 octets
			// (D3D12_TEXTURE_DATA_PITCH_ALIGNMENT) ; sinon CopyTextureRegion provoque une
			// faute GPU -> "Removing Device". On copie donc ligne par ligne dans le
			// staging avec un pitch aligné, et on déclare ce pitch dans le footprint.
			const uint32 kPitchAlign = 256u; // D3D12_TEXTURE_DATA_PITCH_ALIGNMENT
			uint32 alignedRowPitch = (rowPitch + (kPitchAlign - 1)) & ~(kPitchAlign - 1);
			uint64 imgSz = (uint64)alignedRowPitch * desc.height;

			NkBufferDesc sd = NkBufferDesc::Staging(imgSz);
			auto stageH = CreateBuffer(sd);
			auto &stage = mBuffers[stageH.id];
			for (uint32 y = 0; y < desc.height; ++y) {
				memcpy((uint8 *)stage.mapped + (uint64)y * alignedRowPitch,
					   (const uint8 *)desc.initialData + (uint64)y * rowPitch, (size_t)rowPitch);
			}

			ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
				TransitionResource(cmd, res.Get(), initState, D3D12_RESOURCE_STATE_COPY_DEST);
				D3D12_TEXTURE_COPY_LOCATION dst{};
				dst.pResource = res.Get();
				dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
				dst.SubresourceIndex = 0;
				D3D12_TEXTURE_COPY_LOCATION src{};
				src.pResource = stage.resource.Get();
				src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
				src.PlacedFootprint.Offset = 0;
				src.PlacedFootprint.Footprint = {rd.Format, desc.width, desc.height, 1, alignedRowPitch};
				cmd->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
				TransitionResource(cmd, res.Get(), D3D12_RESOURCE_STATE_COPY_DEST,
								   D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
			});
			t.state = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
			DestroyBuffer(stageH);

			// ── Génération des MIPS (CPU box-filter) ──────────────────────────────
			// BUG corrigé : DX12 n'a PAS de GenerateMips natif (la fonction device est un
			// no-op), contrairement à DX11 (ID3D11DeviceContext::GenerateMips) et VK
			// (vkCmdBlitImage). Sans ça, seul le mip 0 était uploadé et les mips 1..N
			// restaient NON-INITIALISÉS → les textures de matériau (albedo/normal/ORM,
			// chargées avec mip chain complète) échantillonnaient du garbage à LOD>0 →
			// cube/sol BLANC ou bruité sur DX12 alors que DX11/VK/GL affichaient la texture.
			// On génère donc les mips sur CPU (downsample box 2x2) pour les formats 4 o/texel
			// (RGBA8 UNORM/SRGB — le cas des textures de matériau) et on upload chaque mip.
			const uint32 realMips = (uint32)rd.MipLevels;
			if (realMips > 1 && bpp == 4 && desc.arrayLayers <= 1 && !is3D) {
				// Copie du mip 0 source (sans padding) pour démarrer la chaîne.
				NkVector<uint8> cur;
				cur.Resize(desc.width * desc.height * 4);
				for (uint32 y = 0; y < desc.height; ++y)
					memcpy(cur.Data() + (uint64)y * desc.width * 4,
						   (const uint8 *)desc.initialData + (uint64)y * rowPitch, (size_t)(desc.width * 4));
				uint32 mw = desc.width, mh = desc.height;
				for (uint32 mip = 1; mip < realMips; ++mip) {
					uint32 pw = mw, ph = mh;
					mw = mw > 1 ? mw >> 1 : 1;
					mh = mh > 1 ? mh >> 1 : 1;
					NkVector<uint8> dwn;
					dwn.Resize(mw * mh * 4);
					for (uint32 y = 0; y < mh; ++y) {
						for (uint32 x = 0; x < mw; ++x) {
							// Box 2x2 (clamp aux dims du mip parent).
							uint32 x0 = (x * 2 < pw) ? x * 2 : pw - 1, x1 = (x * 2 + 1 < pw) ? x * 2 + 1 : pw - 1;
							uint32 y0 = (y * 2 < ph) ? y * 2 : ph - 1, y1 = (y * 2 + 1 < ph) ? y * 2 + 1 : ph - 1;
							const uint8 *a = cur.Data() + ((uint64)y0 * pw + x0) * 4;
							const uint8 *b = cur.Data() + ((uint64)y0 * pw + x1) * 4;
							const uint8 *c = cur.Data() + ((uint64)y1 * pw + x0) * 4;
							const uint8 *d = cur.Data() + ((uint64)y1 * pw + x1) * 4;
							uint8 *o = dwn.Data() + ((uint64)y * mw + x) * 4;
							for (int ch = 0; ch < 4; ++ch)
								o[ch] = (uint8)(((uint32)a[ch] + b[ch] + c[ch] + d[ch] + 2) >> 2);
						}
					}
					// Upload de ce mip (pitch 256-aligné + barrières COPY_DEST).
					{
						uint32 mrp = mw * 4;
						uint32 mAligned = (mrp + 255u) & ~255u;
						uint64 msz = (uint64)mAligned * mh;
						NkBufferDesc msd = NkBufferDesc::Staging(msz);
						auto mStageH = CreateBuffer(msd);
						auto &mStage = mBuffers[mStageH.id];
						for (uint32 y = 0; y < mh; ++y)
							memcpy((uint8 *)mStage.mapped + (uint64)y * mAligned, dwn.Data() + (uint64)y * mrp,
								   (size_t)mrp);
						ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
							TransitionResource(cmd, res.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
											   D3D12_RESOURCE_STATE_COPY_DEST);
							D3D12_TEXTURE_COPY_LOCATION dst{};
							dst.pResource = res.Get();
							dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
							dst.SubresourceIndex = mip;
							D3D12_TEXTURE_COPY_LOCATION src{};
							src.pResource = mStage.resource.Get();
							src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
							src.PlacedFootprint.Offset = 0;
							src.PlacedFootprint.Footprint = {rd.Format, mw, mh, 1, mAligned};
							cmd->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
							TransitionResource(cmd, res.Get(), D3D12_RESOURCE_STATE_COPY_DEST,
											   D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
						});
						DestroyBuffer(mStageH);
					}
					cur = dwn; // le mip courant devient la source du suivant
				}
			}
		}

		uint64 hid = NextId();
		mTextures[hid] = t;
		NkTextureHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX12Device::DestroyTexture(NkTextureHandle &h) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		auto it = mTextures.Find(h.id);
		if (!it)
			return;
		// Release différé (même hazard que DestroyPipeline). Exception : les
		// images swapchain — DXGI exige que TOUTES les références backbuffer
		// soient relâchées avant la recréation (resize), et DestroySwapchain
		// fait déjà un WaitIdle avant.
		if (!it->isSwapchain)
			DeferRelease(it->resource);
		mTextures.Erase(h.id);
		h.id = 0;
	}

	bool NkDirectX12Device::WriteTexture(NkTextureHandle t, const void *p, uint32 rp) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &desc = it->desc;
		// Profondeur REELLE : passer 1 en dur n'uploadait que la premiere tranche
		// d'une texture 3D (grille de voxels du GI/AO) — les autres gardaient un
		// contenu indetermine, d'ou un rendu qui variait d'une frame a l'autre.
		return WriteTextureRegion(t, p, 0, 0, 0, desc.width, desc.height, desc.depth, 0, 0, rp);
	}

	bool NkDirectX12Device::WriteTextureRegion(NkTextureHandle t, const void *pixels, uint32 x, uint32 y, uint32 z,
											   uint32 w, uint32 h, uint32 d2, uint32 mip, uint32 layer,
											   uint32 rowPitch) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		// -- LE COMPTE DE RANGEES SE COMPTE EN BLOCS, PAS EN PIXELS ----------------
		// `NkTypes.h:176` l'ecrit depuis toujours : un octet-par-pixel n'existe pas
		// pour un format par blocs, et les dorsaux doivent passer par
		// `NkFormatRowPitch` / `NkFormatImageSize`. OpenGL branche sur
		// `NkFormatIsBlockCompressed`, DX11 et Vulkan appellent `NkFormatRowPitch` ;
		// **DX12 etait le seul des quatre a n'avoir jamais recu le traitement par
		// blocs**. Le pas de ligne, lui, arrivait juste (l'appelant passe son vrai
		// `rowPitch`) : c'est le NOMBRE DE RANGEES qui etait faux. La boucle tournait
		// `h` fois -- en PIXELS -- alors qu'une image BC n'a que `(h+3)/4` rangees de
		// BLOCS. Elle lisait donc QUATRE FOIS la taille du tampon source, hors des
		// donnees : plantage dans `memmove`, avant la premiere image, et **sans une
		// seule ligne d'erreur** puisqu'il n'y a rien a journaliser dans une lecture
		// hors bornes. Mesure du 2026-09-07, pile sur la scene de Rodolf :
		//     memmove <- WriteTextureRegion <- CreateFromBaked <- LoadBaked
		// Ne se declenche qu'avec une texture CUITE COMPRESSEE -- ce que le banc ne
		// charge pas, et ce que son projet charge.
		//
		// ⚠️ LES DEUX UNITES NE SE MELANGENT PAS, et c'est le piege de cet endroit :
		// `rowCount` et les pas comptent en RANGEES DE BLOCS ; le `Footprint`
		// ci-dessous declare `{w, h}` en TEXELS (c'est ce que D3D12 attend pour un
		// format BC, avec RowPitch en octets d'une rangee de blocs). Corriger un cote
		// sans l'autre redonne un plantage ou une image decalee.
		const bool blocks = NkFormatIsBlockCompressed(it->desc.format);
		uint32 bw = 1, bh = 1;
		if (blocks) {
			NkFormatBlockDim(it->desc.format, bw, bh);
			if (bw == 0)
				bw = 1;
			if (bh == 0)
				bh = 1;
		}
		// -- ET LA REGION SE DECLARE ALIGNEE SUR LE BLOC ---------------------------
		// Un bloc BC couvre 4x4 texels **meme quand le mip est plus petit** : un mip
		// 2x2 est physiquement UN bloc. D3D12 l'exige, et sa couche de validation le
		// dit mot pour mot (NK_DX12_DEBUG=1, mesure du 2026-09-07) :
		//   « CopyTextureRegion: The coordinates in pSrcBox are not aligned properly.
		//     When the format is BC1_TYPELESS, left & right must be a multiple of 4
		//     and top & bottom must be a multiple of 4. left is 0, right is 2, top is
		//     0, and bottom is 2. »
		// `CreateFromBaked` televerse TOUS les niveaux : il arrive fatalement aux 2x2
		// et 1x1. Les suites — command list non fermee, RemoveDevice, Signal — n'en
		// sont que les consequences.
		//
		// ⚠️ CE N'EST PAS LA MEME FAUTE QUE LE COMPTE DE RANGEES ci-dessus, et les
		// deux se ressemblent assez pour qu'on corrige l'une en croyant fermer
		// l'autre : la premiere lisait hors du tampon SOURCE (plantage CPU dans
		// memmove), celle-ci declare au GPU une region que le format interdit
		// (plantage dans D3D12Core, pendant la copie). Il fallait les deux.
		const uint32 wAlign = blocks ? (((w + bw - 1) / bw) * bw) : w;
		const uint32 hAlign = blocks ? (((h + bh - 1) / bh) * bh) : h;
		uint32 rp = rowPitch > 0 ? rowPitch : NkFormatRowPitch(it->desc.format, w);
		// Rangees a recopier : de BLOCS si le format est par blocs, de pixels sinon.
		const uint32 rowCount = blocks ? ((h + bh - 1) / bh) : h;
		// RowPitch du placed-footprint aligné sur 256 (D3D12_TEXTURE_DATA_PITCH_ALIGNMENT),
		// sinon CopyTextureRegion -> faute GPU -> "Removing Device".
		const uint32 kPitchAlign = 256u;
		uint32 alignedRowPitch = (rp + (kPitchAlign - 1)) & ~(kPitchAlign - 1);
		// Textures 3D : le staging porte les d tranches a la suite. Pour un placed
		// footprint, D3D12 deduit le slice pitch de RowPitch x Height — les tranches
		// doivent donc etre contigues a ce pas, pas au pas source.
		const uint32 depthCount = d2 > 0 ? d2 : 1;
		const uint64 alignedSlicePitch = (uint64)alignedRowPitch * rowCount;
		const uint64 srcSlicePitch = (uint64)rp * rowCount;
		uint64 sz = alignedSlicePitch * depthCount;
		NkBufferDesc sd = NkBufferDesc::Staging(sz);
		auto stageH = CreateBuffer(sd);
		auto &stage = mBuffers[stageH.id];
		for (uint32 slice = 0; slice < depthCount; ++slice) {
			for (uint32 row = 0; row < rowCount; ++row) {
				memcpy((uint8 *)stage.mapped + slice * alignedSlicePitch + (uint64)row * alignedRowPitch,
					   (const uint8 *)pixels + slice * srcSlicePitch + (uint64)row * rp, (size_t)rp);
			}
		}

		auto prevState = it->state;
		ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
			TransitionResource(cmd, it->resource.Get(), prevState, D3D12_RESOURCE_STATE_COPY_DEST);
			D3D12_TEXTURE_COPY_LOCATION dst{};
			dst.pResource = it->resource.Get();
			dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
			// Subresource = mip + arrayLayer * mipLevels (identique a D3D11CalcSubresource).
			// Bug IBL/cubemap DX12 : on ignorait `layer` -> les 6 faces d'un cubemap (et les
			// tranches d'un array) ecrivaient toutes dans la sous-ressource du mip 0 face 0,
			// laissant les faces 1..5 noires -> skybox/IBL noir, metal PBR reflechit du noir.
			{
				// Nombre de mips REEL de la ressource (gere le cas desc.mipLevels==0 = chaine
				// complete, resolu en MipLevels concret a la creation).
				uint32 mips = (uint32)it->resource->GetDesc().MipLevels;
				if (mips == 0)
					mips = 1;
				dst.SubresourceIndex = mip + layer * mips;
			}
			D3D12_TEXTURE_COPY_LOCATION src{};
			src.pResource = stage.resource.Get();
			src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
			src.PlacedFootprint.Offset = 0;
			src.PlacedFootprint.Footprint = {it->format, wAlign, hAlign, depthCount, alignedRowPitch};
			// Le staging ne contient que la région w×h×d (0-based) ; le décalage
			// destination (x,y,z) est passé à CopyTextureRegion. Pour un format par
			// blocs, `wAlign`/`hAlign` arrondissent au bloc supérieur — sans quoi un
			// mip plus petit qu'un bloc décrit une région que le format interdit.
			D3D12_BOX box{0, 0, 0, wAlign, hAlign, depthCount};
			cmd->CopyTextureRegion(&dst, x, y, z, &src, &box);
			TransitionResource(cmd, it->resource.Get(), D3D12_RESOURCE_STATE_COPY_DEST, prevState);
		});
		DestroyBuffer(stageH);
		return true;
	}

	bool NkDirectX12Device::GenerateMipmaps(NkTextureHandle, NkFilter) {
		// DX12 n'a pas de GenerateMips natif — nécessite un compute shader séparé
		// Pour l'instant on retourne true (les mips sont générés à la création si mipLevels>1)
		return true;
	}

	// =============================================================================
	// Samplers
	// =============================================================================
	NkSamplerHandle NkDirectX12Device::CreateSampler(const NkSamplerDesc &d) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		D3D12_SAMPLER_DESC sd{};
		// Anisotrope si maxAnisotropy>1 : anti-aliasing a angle rasant (avec mipmaps).
		if (!d.compareEnable && d.maxAnisotropy > 1.f)
			sd.Filter = D3D12_FILTER_ANISOTROPIC;
		else
			sd.Filter = ToDX12Filter(d.magFilter, d.minFilter, d.mipFilter, d.compareEnable);
		sd.AddressU = ToDX12Address(d.addressU);
		sd.AddressV = ToDX12Address(d.addressV);
		sd.AddressW = ToDX12Address(d.addressW);
		sd.MipLODBias = d.mipLodBias;
		sd.MaxAnisotropy = (UINT)d.maxAnisotropy;
		sd.ComparisonFunc = d.compareEnable ? ToDX12Compare(d.compareOp) : D3D12_COMPARISON_FUNC_NEVER;
		sd.MinLOD = d.minLod;
		sd.MaxLOD = d.maxLod;

		UINT idx = mSamplerHeap.allocated;
		mDevice->CreateSampler(&sd, mSamplerHeap.AllocCPU());

		uint64 hid = NextId();
		mSamplers[hid] = {idx};
		NkSamplerHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX12Device::DestroySampler(NkSamplerHandle &h) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		mSamplers.Erase(h.id);
		h.id = 0;
	}

