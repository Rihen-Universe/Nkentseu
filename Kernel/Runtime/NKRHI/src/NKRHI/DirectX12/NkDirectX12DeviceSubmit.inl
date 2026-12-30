/**
 * @file NkDirectX12DeviceSubmit.inl
 * @brief La soumission du périphérique DirectX 12 : envoi des tampons de commandes, relectures de diagnostic
 *        (grille HDR, profondeur, centre de l'image), soumission avec présentation, barrières (fences), début et
 *        fin d'image, chrono GPU par requêtes d'horodatage.
 * @note Morceau de NkDirectX12Device.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkDirectX12Device.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Submit
	// =============================================================================
	void NkDirectX12Device::Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) {
		NkVector<ID3D12CommandList *> lists;
		for (uint32 i = 0; i < n; i++) {
			auto *dx = dynamic_cast<NkDirectX12CommandBuffer *>(cbs[i]);
			if (dx && dx->GetCmdList())
				lists.PushBack(dx->GetCmdList());
		}
		if (!lists.empty())
			mGraphicsQueue->ExecuteCommandLists((UINT)lists.size(), lists.Data());
		CheckRemoval("Submit (ExecuteCommandLists)", S_OK); // un retrait ne reste pas muet
		if (fence.IsValid()) {
			auto it = mFences.Find(fence.id);
			if (it) {
				it->value++;
				mGraphicsQueue->Signal(it->fence.Get(), it->value);
			}
		}
	}

	// Décodeur half-float (IEEE 754 binary16) → float. Utilisé par le diag de grille HDR.
	static float NkHalfToFloat(uint16 h) {
		uint32 sign = (uint32)(h & 0x8000) << 16;
		uint32 exp = (h >> 10) & 0x1F;
		uint32 mant = h & 0x3FF;
		uint32 f;
		if (exp == 0) {
			if (mant == 0) {
				f = sign;
			} else {
				exp = 127 - 15 + 1;
				while ((mant & 0x400) == 0) {
					mant <<= 1;
					exp--;
				}
				mant &= 0x3FF;
				f = sign | (exp << 23) | (mant << 13);
			}
		} else if (exp == 0x1F) {
			f = sign | 0x7F800000 | (mant << 13);
		} else {
			f = sign | ((exp - 15 + 127) << 23) | (mant << 13);
		}
		float out;
		memcpy(&out, &f, 4);
		return out;
	}

	// DIAGNOSTIC (gated NK_DX12_READBACK>=2) : copie tout le HDR RT plein écran dans un staging
	// READBACK, puis échantillonne une grille 16x16 et compte les points qui s'écartent
	// nettement du fond ambiant → prouve si la géométrie 3D se rend (clusters) ou est
	// dégénérée (tout == fond). Staging = ID3D12Resource COM (pas de heap NKMemory).
	void NkDirectX12Device::ReadbackHDRGridDiag(ID3D12Resource *res, D3D12_RESOURCE_STATES prev, uint32 tw, uint32 th) {
		if (!res)
			return;
		const uint32 bpp = 8; // RGBA16F
		const uint32 kAlign = 256u;
		uint32 rowPitch = (tw * bpp + (kAlign - 1)) & ~(kAlign - 1);
		uint64 total = (uint64)rowPitch * th;

		D3D12_HEAP_PROPERTIES hp{};
		hp.Type = D3D12_HEAP_TYPE_READBACK;
		D3D12_RESOURCE_DESC rd{};
		rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		rd.Width = total;
		rd.Height = 1;
		rd.DepthOrArraySize = 1;
		rd.MipLevels = 1;
		rd.Format = DXGI_FORMAT_UNKNOWN;
		rd.SampleDesc = {1, 0};
		rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		ComPtr<ID3D12Resource> st;
		if (FAILED(mDevice->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST,
													nullptr, IID_PPV_ARGS(&st))) ||
			!st)
			return;

		ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
			TransitionResource(cmd, res, prev, D3D12_RESOURCE_STATE_COPY_SOURCE);
			D3D12_TEXTURE_COPY_LOCATION s{};
			s.pResource = res;
			s.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
			s.SubresourceIndex = 0;
			D3D12_TEXTURE_COPY_LOCATION d{};
			d.pResource = st.Get();
			d.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
			d.PlacedFootprint.Offset = 0;
			d.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
			d.PlacedFootprint.Footprint.Width = tw;
			d.PlacedFootprint.Footprint.Height = th;
			d.PlacedFootprint.Footprint.Depth = 1;
			d.PlacedFootprint.Footprint.RowPitch = rowPitch;
			cmd->CopyTextureRegion(&d, 0, 0, 0, &s, nullptr);
			TransitionResource(cmd, res, D3D12_RESOURCE_STATE_COPY_SOURCE, prev);
		});

		void *m = nullptr;
		D3D12_RANGE rr{0, (SIZE_T)total};
		if (FAILED(st->Map(0, &rr, &m)) || !m)
			return;
		const uint8 *base = (const uint8 *)m;

		// Fond ambiant approx (luminance) : on échantillonne le coin (0,0) comme référence.
		const uint16 *p00 = (const uint16 *)(base);
		float bg_r = NkHalfToFloat(p00[0]), bg_g = NkHalfToFloat(p00[1]), bg_b = NkHalfToFloat(p00[2]);
		float bgLum = 0.299f * bg_r + 0.587f * bg_g + 0.114f * bg_b;

		const int G = 16;
		int nonBg = 0, bright = 0;
		float maxLum = -1.f, minLum = 1e9f;
		int maxX = 0, maxY = 0;
		NkString row;
		for (int gy = 0; gy < G; ++gy) {
			for (int gx = 0; gx < G; ++gx) {
				uint32 x = (uint32)((gx + 0.5f) / G * tw);
				uint32 y = (uint32)((gy + 0.5f) / G * th);
				if (x >= tw)
					x = tw - 1;
				if (y >= th)
					y = th - 1;
				const uint16 *px = (const uint16 *)(base + (uint64)y * rowPitch + (uint64)x * bpp);
				float r = NkHalfToFloat(px[0]), g = NkHalfToFloat(px[1]), b = NkHalfToFloat(px[2]);
				float lum = 0.299f * r + 0.587f * g + 0.114f * b;
				if (lum > maxLum) {
					maxLum = lum;
					maxX = (int)x;
					maxY = (int)y;
				}
				if (lum < minLum)
					minLum = lum;
				// « non-fond » = écart relatif > 25% de la luminance du fond + marge absolue.
				bool nb = (lum > bgLum * 1.25f + 0.02f) || (lum < bgLum * 0.75f - 0.001f);
				if (nb)
					nonBg++;
				if (lum > bgLum * 2.0f + 0.1f)
					bright++;
				row += (lum > bgLum * 2.0f + 0.1f) ? '#' : (nb ? '+' : '.');
			}
			NK_DX12_LOG("READBACK HDRGRID %s\n", row.CStr());
			row.Clear();
		}
		NK_DX12_LOG("READBACK HDRGRID SUMMARY bgLum=%.4f nonBg=%d/256 bright=%d minLum=%.4f maxLum=%.4f at(%d,%d)\n",
					bgLum, nonBg, bright, minLum, maxLum, maxX, maxY);
		st->Unmap(0, nullptr);
	}

	// DIAGNOSTIC (gated NK_DX12_READBACK>=2) : grille de profondeurs sur une texture DEPTH
	// (atlas d'ombre D32_FLOAT). Compte les texels avec une profondeur < 1.0 (= géométrie
	// rendue). Staging = ID3D12Resource COM. La depth se copie en R32_FLOAT.
	void NkDirectX12Device::ReadbackDepthGridDiag(ID3D12Resource *res, D3D12_RESOURCE_STATES prev, uint32 tw, uint32 th,
												  uint64 tid) {
		if (!res)
			return;
		const uint32 bpp = 4; // R32_FLOAT
		const uint32 kAlign = 256u;
		uint32 rowPitch = (tw * bpp + (kAlign - 1)) & ~(kAlign - 1);
		uint64 total = (uint64)rowPitch * th;

		D3D12_HEAP_PROPERTIES hp{};
		hp.Type = D3D12_HEAP_TYPE_READBACK;
		D3D12_RESOURCE_DESC rd{};
		rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		rd.Width = total;
		rd.Height = 1;
		rd.DepthOrArraySize = 1;
		rd.MipLevels = 1;
		rd.Format = DXGI_FORMAT_UNKNOWN;
		rd.SampleDesc = {1, 0};
		rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		ComPtr<ID3D12Resource> st;
		if (FAILED(mDevice->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST,
													nullptr, IID_PPV_ARGS(&st))) ||
			!st)
			return;

		ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
			TransitionResource(cmd, res, prev, D3D12_RESOURCE_STATE_COPY_SOURCE);
			D3D12_TEXTURE_COPY_LOCATION s{};
			s.pResource = res;
			s.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
			s.SubresourceIndex = 0;
			D3D12_TEXTURE_COPY_LOCATION d{};
			d.pResource = st.Get();
			d.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
			d.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R32_FLOAT;
			d.PlacedFootprint.Footprint.Width = tw;
			d.PlacedFootprint.Footprint.Height = th;
			d.PlacedFootprint.Footprint.Depth = 1;
			d.PlacedFootprint.Footprint.RowPitch = rowPitch;
			cmd->CopyTextureRegion(&d, 0, 0, 0, &s, nullptr);
			TransitionResource(cmd, res, D3D12_RESOURCE_STATE_COPY_SOURCE, prev);
		});

		void *m = nullptr;
		D3D12_RANGE rr{0, (SIZE_T)total};
		if (FAILED(st->Map(0, &rr, &m)) || !m)
			return;
		const uint8 *base = (const uint8 *)m;
		const int G = 16;
		int written = 0;
		float dmin = 1e9f, dmax = -1e9f;
		for (int gy = 0; gy < G; ++gy) {
			for (int gx = 0; gx < G; ++gx) {
				uint32 x = (uint32)((gx + 0.5f) / G * tw);
				uint32 y = (uint32)((gy + 0.5f) / G * th);
				if (x >= tw)
					x = tw - 1;
				if (y >= th)
					y = th - 1;
				float dv;
				memcpy(&dv, base + (uint64)y * rowPitch + (uint64)x * bpp, 4);
				if (dv < 0.9999f)
					written++;
				if (dv < dmin)
					dmin = dv;
				if (dv > dmax)
					dmax = dv;
			}
		}
		NK_DX12_LOG("READBACK SHADOWATLAS id=%llu %ux%u written(<1.0)=%d/256 dmin=%.4f dmax=%.4f\n",
					(unsigned long long)tid, tw, th, written, dmin, dmax);
		st->Unmap(0, nullptr);
	}

	// DIAGNOSTIC readback : lire le pixel central du backbuffer courant et le loguer.
	// Gate stricte sur la variable d'env NK_DX12_READBACK. Le staging est un ID3D12Resource
	// COM (Release auto via ComPtr) — PAS du heap NKMemory, donc aucune règle Alloc/Free
	// NKMemory n'est violée ici.
	void NkDirectX12Device::ReadbackBackbufferCenterDiag() {
		static int sEnabled = -1;
		static bool sDumpedRTs = false;
		if (sEnabled == -1) {
			const char *v = getenv("NK_DX12_READBACK");
			sEnabled = (v && v[0] && v[0] != '0') ? (v[0] - '0' >= 2 ? 2 : 1) : 0;
			if (sEnabled)
				NK_DX12_LOG("READBACK diag ACTIF niveau=%d (NK_DX12_READBACK)\n", sEnabled);
		}
		if (!sEnabled || !mDevice)
			return;

		// Niveau 2 : une seule fois (3e frame, RG stabilisé), dumpe le centre de TOUS les RT
		// offscreen (non-swapchain) ayant un RTV → révèle quelle passe produit/perd l'image.
		if (sEnabled >= 2 && !sDumpedRTs && mFrameNumber >= 3) {
			sDumpedRTs = true;

			// CUBEMAP diag : pour chaque cube (arrayLayers>=6), lit 5 texels (centre + 4 coins)
			// des faces 0/2/4. Permet de distinguer : faces identiques (upload dupliqué),
			// faces différentes mais plates (source plate), ou variation interne (contenu OK
			// → bug = sampling). Lit le format RGBA32F (16 o/texel) ou RGBA8 (4 o).
			for (auto &[ctid, ct] : mTextures) {
				if (ct.isSwapchain || !ct.resource)
					continue;
				uint32 layers = (ct.desc.type == NkTextureType::NK_TextureType_Cube) ? 6u : (uint32)ct.desc.arrayLayers;
				if (layers < 6)
					continue; // pas un cube
				uint32 cw = (uint32)ct.desc.width, chh = (uint32)ct.desc.height;
				if (cw < 4 || chh < 4)
					continue;
				DXGI_FORMAT cf = ct.format;
				uint32 cbpp = (cf == DXGI_FORMAT_R32G32B32A32_FLOAT)   ? 16u
							  : (cf == DXGI_FORMAT_R16G16B16A16_FLOAT) ? 8u
																	   : 4u;
				uint32 mipsReal = (uint32)ct.resource->GetDesc().MipLevels;
				if (mipsReal == 0)
					mipsReal = 1;
				for (uint32 face : {0u, 2u, 4u}) {
					// points : centre + 4 positions internes pour mesurer la variation.
					struct PT {
							uint32 x, y;
					};

					PT pts[3] = {{cw / 2, chh / 2}, {cw / 4, chh / 4}, {(3 * cw) / 4, (3 * chh) / 4}};
					float vals[3][4] = {};
					for (int pi = 0; pi < 3; ++pi) {
						D3D12_HEAP_PROPERTIES hp{};
						hp.Type = D3D12_HEAP_TYPE_READBACK;
						D3D12_RESOURCE_DESC rd{};
						rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
						rd.Width = 256;
						rd.Height = 1;
						rd.DepthOrArraySize = 1;
						rd.MipLevels = 1;
						rd.Format = DXGI_FORMAT_UNKNOWN;
						rd.SampleDesc = {1, 0};
						rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
						ComPtr<ID3D12Resource> cst;
						if (FAILED(mDevice->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd,
																	D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
																	IID_PPV_ARGS(&cst))) ||
							!cst)
							continue;
						ID3D12Resource *cres = ct.resource.Get();
						D3D12_RESOURCE_STATES cprev = ct.state;
						UINT subres = 0 + face * mipsReal; // mip0 de la face
						uint32 cpx = pts[pi].x, cpy = pts[pi].y;
						ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
							TransitionResource(cmd, cres, cprev, D3D12_RESOURCE_STATE_COPY_SOURCE);
							D3D12_TEXTURE_COPY_LOCATION s{};
							s.pResource = cres;
							s.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
							s.SubresourceIndex = subres;
							D3D12_TEXTURE_COPY_LOCATION d{};
							d.pResource = cst.Get();
							d.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
							d.PlacedFootprint.Footprint.Format = cf;
							d.PlacedFootprint.Footprint.Width = 1;
							d.PlacedFootprint.Footprint.Height = 1;
							d.PlacedFootprint.Footprint.Depth = 1;
							d.PlacedFootprint.Footprint.RowPitch = 256;
							D3D12_BOX b{cpx, cpy, 0, cpx + 1, cpy + 1, 1};
							cmd->CopyTextureRegion(&d, 0, 0, 0, &s, &b);
							TransitionResource(cmd, cres, D3D12_RESOURCE_STATE_COPY_SOURCE, cprev);
						});
						void *mm = nullptr;
						D3D12_RANGE rrr{0, 16};
						if (SUCCEEDED(cst->Map(0, &rrr, &mm)) && mm) {
							if (cbpp == 16) {
								memcpy(vals[pi], mm, 16);
							} else {
								const uint8 *bb = (const uint8 *)mm;
								for (int k = 0; k < 4; k++)
									vals[pi][k] = bb[k] / 255.f;
							}
							cst->Unmap(0, nullptr);
						}
					}
					NK_DX12_LOG("READBACK CUBE id=%llu %ux%u fmt=%d face=%u center=[%.3f %.3f %.3f] q1=[%.3f %.3f "
								"%.3f] q3=[%.3f %.3f %.3f]\n",
								(unsigned long long)ctid, cw, chh, (int)cf, face, vals[0][0], vals[0][1], vals[0][2],
								vals[1][0], vals[1][1], vals[1][2], vals[2][0], vals[2][1], vals[2][2]);
				}
			}

			for (auto &[tid, t] : mTextures) {
				if (t.isSwapchain || t.rtvIdx == UINT_MAX || !t.resource)
					continue;
				if (t.desc.depth > 1)
					continue; // skip 3D
				UINT tw = (UINT)t.desc.width, th = (UINT)t.desc.height;
				if (tw == 0 || th == 0)
					continue;
				UINT px = tw / 2, py = th / 2;
				D3D12_HEAP_PROPERTIES hp{};
				hp.Type = D3D12_HEAP_TYPE_READBACK;
				D3D12_RESOURCE_DESC rd{};
				rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
				rd.Width = 256;
				rd.Height = 1;
				rd.DepthOrArraySize = 1;
				rd.MipLevels = 1;
				rd.Format = DXGI_FORMAT_UNKNOWN;
				rd.SampleDesc = {1, 0};
				rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
				ComPtr<ID3D12Resource> st;
				if (FAILED(mDevice->CreateCommittedResource(
						&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&st))) ||
					!st)
					continue;
				ID3D12Resource *res = t.resource.Get();
				D3D12_RESOURCE_STATES prev = t.state;
				DXGI_FORMAT rfmt = t.format;
				ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
					TransitionResource(cmd, res, prev, D3D12_RESOURCE_STATE_COPY_SOURCE);
					D3D12_TEXTURE_COPY_LOCATION s{};
					s.pResource = res;
					s.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
					s.SubresourceIndex = 0;
					D3D12_TEXTURE_COPY_LOCATION d{};
					d.pResource = st.Get();
					d.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
					d.PlacedFootprint.Footprint.Format = rfmt;
					d.PlacedFootprint.Footprint.Width = 1;
					d.PlacedFootprint.Footprint.Height = 1;
					d.PlacedFootprint.Footprint.Depth = 1;
					d.PlacedFootprint.Footprint.RowPitch = 256;
					D3D12_BOX b{px, py, 0, px + 1, py + 1, 1};
					cmd->CopyTextureRegion(&d, 0, 0, 0, &s, &b);
					TransitionResource(cmd, res, D3D12_RESOURCE_STATE_COPY_SOURCE, prev);
				});
				void *m = nullptr;
				D3D12_RANGE rr{0, 16};
				if (SUCCEEDED(st->Map(0, &rr, &m)) && m) {
					const uint8 *b = (const uint8 *)m;
					NK_DX12_LOG("READBACK RT id=%llu %ux%u fmt=%d center bytes=%02X%02X%02X%02X %02X%02X%02X%02X\n",
								(unsigned long long)tid, tw, th, (int)rfmt, b[0], b[1], b[2], b[3], b[4], b[5], b[6],
								b[7]);
					st->Unmap(0, nullptr);
				}

				// GRILLE sur le HDR RT plein écran (fmt 10 = R16G16B16A16_FLOAT à pleine résol.)
				// → distingue « géométrie dégénérée » (tout == fond ambiant) de « objets rendus »
				// (clusters brillants). Half-float décodé en float ; comptage des points dont la
				// luminance s'écarte nettement du fond ambiant (~0.10,0.10,0.14).
				if (rfmt == DXGI_FORMAT_R16G16B16A16_FLOAT && tw >= mWidth && th >= mHeight) {
					ReadbackHDRGridDiag(res, prev, tw, th);
				}
			}

			// Atlas d'ombre = texture DEPTH (dsvIdx, pas de rtvIdx → ignorée par la boucle RT).
			// On échantillonne une grille de profondeurs : si tout == 1.0 → rien rendu dans
			// l'atlas (toute la scène « non occluse » → SampleCmp devrait rendre 1=éclairé, pas
			// 0). Si des valeurs < 1.0 existent → l'atlas contient des profondeurs valides.
			for (auto &[tid, t] : mTextures) {
				if (t.isSwapchain || t.dsvIdx == UINT_MAX || !t.resource)
					continue;
				UINT tw = (UINT)t.desc.width, th = (UINT)t.desc.height;
				if (tw < 256 || th < 256)
					continue; // cible l'atlas d'ombre (grand)
				ReadbackDepthGridDiag(t.resource.Get(), t.state, tw, th, tid);
			}
		}

		// Backbuffer courant : texture color[0] du framebuffer swapchain actif.
		if (mBackBufferIdx >= mSwapchainFBs.Size())
			return;
		auto fbIt = mFramebuffers.Find(mSwapchainFBs[mBackBufferIdx].id);
		if (!fbIt || fbIt->rtvCount == 0)
			return;
		auto texIt = mTextures.Find(fbIt->colorTexIds[0]);
		if (!texIt || !texIt->resource)
			return;
		ID3D12Resource *bb = texIt->resource.Get();

		// GRILLE BACKBUFFER (1x/s) : copie tout le backbuffer BGRA8 et échantillonne une grille
		// 16x16 → prouve si la SCÈNE (sphères colorées) est dans le backbuffer présenté LIVE,
		// ou seulement du gris uniforme. Distingue « fond au centre » d'un « backbuffer plat ».
		{
			static uint64 sLastGridFrame = (uint64)-1;
			if (mFrameNumber != sLastGridFrame && (mFrameNumber % 30 == 0)) {
				sLastGridFrame = mFrameNumber;
				const uint32 bbpp = 4;
				const uint32 kA = 256u;
				uint32 rp = (mWidth * bbpp + (kA - 1)) & ~(kA - 1);
				uint64 tot = (uint64)rp * mHeight;
				D3D12_HEAP_PROPERTIES bhp{};
				bhp.Type = D3D12_HEAP_TYPE_READBACK;
				D3D12_RESOURCE_DESC brd{};
				brd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
				brd.Width = tot;
				brd.Height = 1;
				brd.DepthOrArraySize = 1;
				brd.MipLevels = 1;
				brd.Format = DXGI_FORMAT_UNKNOWN;
				brd.SampleDesc = {1, 0};
				brd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
				ComPtr<ID3D12Resource> bst;
				if (SUCCEEDED(mDevice->CreateCommittedResource(&bhp, D3D12_HEAP_FLAG_NONE, &brd,
															   D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
															   IID_PPV_ARGS(&bst))) &&
					bst) {
					DXGI_FORMAT bfmt = texIt->format;
					ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
						TransitionResource(cmd, bb, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE);
						D3D12_TEXTURE_COPY_LOCATION s{};
						s.pResource = bb;
						s.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
						s.SubresourceIndex = 0;
						D3D12_TEXTURE_COPY_LOCATION d{};
						d.pResource = bst.Get();
						d.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
						d.PlacedFootprint.Footprint.Format = bfmt;
						d.PlacedFootprint.Footprint.Width = mWidth;
						d.PlacedFootprint.Footprint.Height = mHeight;
						d.PlacedFootprint.Footprint.Depth = 1;
						d.PlacedFootprint.Footprint.RowPitch = rp;
						cmd->CopyTextureRegion(&d, 0, 0, 0, &s, nullptr);
						TransitionResource(cmd, bb, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PRESENT);
					});
					void *m = nullptr;
					D3D12_RANGE rr{0, (SIZE_T)tot};
					if (SUCCEEDED(bst->Map(0, &rr, &m)) && m) {
						const uint8 *base = (const uint8 *)m;
						const int G = 16;
						int colored = 0, distinct = 0;
						NkString row;
						// ref = coin haut-gauche (souvent fond)
						uint8 ref0 = base[0], ref1 = base[1], ref2 = base[2];
						for (int gy = 0; gy < G; ++gy) {
							for (int gx = 0; gx < G; ++gx) {
								uint32 x = (uint32)((gx + 0.5f) / G * mWidth);
								uint32 y = (uint32)((gy + 0.5f) / G * mHeight);
								if (x >= mWidth)
									x = mWidth - 1;
								if (y >= mHeight)
									y = mHeight - 1;
								const uint8 *px = base + (uint64)y * rp + (uint64)x * bbpp;
								// BGRA : couleur « saturée » si max-min des canaux RGB > 30 (objet coloré).
								int B = px[0], Gc = px[1], R = px[2];
								int mx = R > Gc ? (R > B ? R : B) : (Gc > B ? Gc : B);
								int mn = R < Gc ? (R < B ? R : B) : (Gc < B ? Gc : B);
								bool col = (mx - mn) > 30;
								int dr = R - ref2, dg = Gc - ref1, db = B - ref0;
								bool diff = (dr * dr + dg * dg + db * db) > 900;
								if (col)
									colored++;
								if (diff)
									distinct++;
								row += col ? '#' : (diff ? '+' : '.');
							}
							row.Clear();
						}
						// Corréler avec la luminance HDR du même frame : trouver le HDR RT plein
						// écran (R16F) et lire son max sur une grille → savoir si l'intermittence
						// est dans le HDR (lighting) ou seulement au tonemap/composite.
						float hdrMax = -1.f;
						for (auto &[htid, ht] : mTextures) {
							if (ht.isSwapchain || ht.rtvIdx == UINT_MAX || !ht.resource)
								continue;
							if (ht.format != DXGI_FORMAT_R16G16B16A16_FLOAT)
								continue;
							if (ht.desc.width < mWidth || ht.desc.height < mHeight)
								continue;
							// lire 16 texels en diagonale via une copie pleine ligne — simplifié :
							// copier 1 ligne centrale et prendre le max.
							uint32 hw = (uint32)ht.desc.width, hh = (uint32)ht.desc.height;
							uint32 hbpp = 8;
							uint32 hrp = (hw * hbpp + 255) & ~255u;
							D3D12_HEAP_PROPERTIES hhp{};
							hhp.Type = D3D12_HEAP_TYPE_READBACK;
							D3D12_RESOURCE_DESC hrd{};
							hrd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
							hrd.Width = hrp;
							hrd.Height = 1;
							hrd.DepthOrArraySize = 1;
							hrd.MipLevels = 1;
							hrd.Format = DXGI_FORMAT_UNKNOWN;
							hrd.SampleDesc = {1, 0};
							hrd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
							ComPtr<ID3D12Resource> hst;
							if (FAILED(mDevice->CreateCommittedResource(&hhp, D3D12_HEAP_FLAG_NONE, &hrd,
																		D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
																		IID_PPV_ARGS(&hst))) ||
								!hst)
								break;
							ID3D12Resource *hres = ht.resource.Get();
							D3D12_RESOURCE_STATES hprev = ht.state;
							uint32 midY = hh / 2;
							ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
								TransitionResource(cmd, hres, hprev, D3D12_RESOURCE_STATE_COPY_SOURCE);
								D3D12_TEXTURE_COPY_LOCATION s{};
								s.pResource = hres;
								s.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
								s.SubresourceIndex = 0;
								D3D12_TEXTURE_COPY_LOCATION d{};
								d.pResource = hst.Get();
								d.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
								d.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
								d.PlacedFootprint.Footprint.Width = hw;
								d.PlacedFootprint.Footprint.Height = 1;
								d.PlacedFootprint.Footprint.Depth = 1;
								d.PlacedFootprint.Footprint.RowPitch = hrp;
								D3D12_BOX b{0, midY, 0, hw, midY + 1, 1};
								cmd->CopyTextureRegion(&d, 0, 0, 0, &s, &b);
								TransitionResource(cmd, hres, D3D12_RESOURCE_STATE_COPY_SOURCE, hprev);
							});
							void *hm = nullptr;
							D3D12_RANGE hrr{0, (SIZE_T)hrp};
							if (SUCCEEDED(hst->Map(0, &hrr, &hm)) && hm) {
								const uint16 *line = (const uint16 *)hm;
								for (uint32 x = 0; x < hw; x += 16) {
									float r = NkHalfToFloat(line[x * 4 + 0]), g = NkHalfToFloat(line[x * 4 + 1]),
										  b = NkHalfToFloat(line[x * 4 + 2]);
									float l = 0.299f * r + 0.587f * g + 0.114f * b;
									if (l > hdrMax)
										hdrMax = l;
								}
								hst->Unmap(0, nullptr);
							}
							break; // un seul HDR RT
						}
						NK_DX12_LOG("BBGRID SUMMARY frame=%llu bbIdx=%u frameIdx=%u colored=%d/256 distinct=%d/256 "
									"hdrMaxMidLine=%.4f\n",
									(unsigned long long)mFrameNumber, mBackBufferIdx, mFrameIndex, colored, distinct,
									hdrMax);

						// DUMP BMP PLEINE RÉSOLUTION du backbuffer présenté LIVE (gated). Dumpe
						// UNE frame « plate » (colored<10) ET une fois UNE frame « colorée »
						// (colored>100) → comparer si le texte HUD apparaît sur les frames colorées.
						static bool sDumpedFlat = false, sDumpedColored = false;
						bool doFlat = (!sDumpedFlat && colored < 10 && mFrameNumber > 100);
						bool doColored = (!sDumpedColored && colored > 100 && mFrameNumber > 100);
						if (doFlat || doColored) {
							if (doFlat)
								sDumpedFlat = true;
							else
								sDumpedColored = true;
							char path[256];
							nkentseu::NkSnprintf(path, sizeof(path), "logs/bb_live_%s_f%llu.bmp",
												 doColored ? "COLORED" : "flat", (unsigned long long)mFrameNumber);
							FILE *f = fopen(path, "wb");
							if (f) {
								const uint32 W = mWidth, H = mHeight;
								const uint32 imgSize = W * H * 4;
								const uint32 fileSize = 54 + imgSize;
								uint8 hdr[54] = {0};
								hdr[0] = 'B';
								hdr[1] = 'M';
								hdr[2] = fileSize & 0xFF;
								hdr[3] = (fileSize >> 8) & 0xFF;
								hdr[4] = (fileSize >> 16) & 0xFF;
								hdr[5] = (fileSize >> 24) & 0xFF;
								hdr[10] = 54; // pixel data offset
								hdr[14] = 40; // DIB header size
								hdr[18] = W & 0xFF;
								hdr[19] = (W >> 8) & 0xFF;
								hdr[20] = (W >> 16) & 0xFF;
								hdr[21] = (W >> 24) & 0xFF;
								// hauteur NÉGATIVE → top-down (sinon BMP est bottom-up et l'image serait inversée)
								int32 negH = -(int32)H;
								hdr[22] = negH & 0xFF;
								hdr[23] = (negH >> 8) & 0xFF;
								hdr[24] = (negH >> 16) & 0xFF;
								hdr[25] = (negH >> 24) & 0xFF;
								hdr[26] = 1;  // planes
								hdr[28] = 32; // bpp
								hdr[34] = imgSize & 0xFF;
								hdr[35] = (imgSize >> 8) & 0xFF;
								hdr[36] = (imgSize >> 16) & 0xFF;
								hdr[37] = (imgSize >> 24) & 0xFF;
								fwrite(hdr, 1, 54, f);
								// Copier ligne par ligne (le staging a un rowPitch aligné 256, le BMP non).
								for (uint32 y = 0; y < H; ++y)
									fwrite(base + (uint64)y * rp, 1, (size_t)W * 4, f);
								fclose(f);
								NK_DX12_LOG("DUMP backbuffer -> %s (%ux%u)\n", path, W, H);
							}
						}
						bst->Unmap(0, nullptr);
					}
				}
			}
		}

		const UINT cx = mWidth / 2;
		const UINT cy = mHeight / 2;

		// Staging READBACK : 1 ligne de 256 octets (footprint aligné DX12 minimal).
		D3D12_HEAP_PROPERTIES hp{};
		hp.Type = D3D12_HEAP_TYPE_READBACK;
		D3D12_RESOURCE_DESC rd{};
		rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		rd.Width = 256;
		rd.Height = 1;
		rd.DepthOrArraySize = 1;
		rd.MipLevels = 1;
		rd.Format = DXGI_FORMAT_UNKNOWN;
		rd.SampleDesc = {1, 0};
		rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		ComPtr<ID3D12Resource> staging;
		if (FAILED(mDevice->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST,
													nullptr, IID_PPV_ARGS(&staging))) ||
			!staging) {
			NK_DX12_ERR("READBACK: staging alloc failed\n");
			return;
		}

		// Le backbuffer est en PRESENT à cet instant (EndRenderPass l'y remet). On le passe
		// en COPY_SOURCE, on copie la box 1x1 du centre, puis on le remet en PRESENT.
		ExecuteOneShot([&](ID3D12GraphicsCommandList *cmd) {
			TransitionResource(cmd, bb, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE);

			D3D12_TEXTURE_COPY_LOCATION src{};
			src.pResource = bb;
			src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
			src.SubresourceIndex = 0;

			D3D12_TEXTURE_COPY_LOCATION dst{};
			dst.pResource = staging.Get();
			dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
			dst.PlacedFootprint.Offset = 0;
			dst.PlacedFootprint.Footprint.Format = texIt->format;
			dst.PlacedFootprint.Footprint.Width = 1;
			dst.PlacedFootprint.Footprint.Height = 1;
			dst.PlacedFootprint.Footprint.Depth = 1;
			dst.PlacedFootprint.Footprint.RowPitch = 256;

			D3D12_BOX box{cx, cy, 0, cx + 1, cy + 1, 1};
			cmd->CopyTextureRegion(&dst, 0, 0, 0, &src, &box);

			TransitionResource(cmd, bb, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PRESENT);
		});

		void *mapped = nullptr;
		D3D12_RANGE rr{0, 4};
		if (SUCCEEDED(staging->Map(0, &rr, &mapped)) && mapped) {
			const uint8 *px = (const uint8 *)mapped;
			// Backbuffer = B8G8R8A8_UNORM → octets B,G,R,A. On logue en RGBA pour lisibilité.
			NK_DX12_LOG("READBACK center(%u,%u) RGBA=(%u,%u,%u,%u) [fmt=%d]\n", cx, cy, (unsigned)px[2],
						(unsigned)px[1], (unsigned)px[0], (unsigned)px[3], (int)texIt->format);
			staging->Unmap(0, nullptr);
		} else {
			NK_DX12_ERR("READBACK: map failed\n");
		}
	}

	void NkDirectX12Device::SubmitAndPresent(NkICommandBuffer *cb) {
		auto &fd = mFrameData[mFrameIndex];

		NkICommandBuffer *cbs[] = {cb};
		Submit(cbs, 1, {});

		// DIAGNOSTIC (gated NK_DX12_READBACK) : capturer le pixel central avant Present.
		ReadbackBackbufferCenterDiag();

		fd.Signal(mGraphicsQueue.Get(), ++mFenceValue);
		const UINT syncInterval = mVsync ? 1u : 0u;
		const UINT flags = (!mVsync && mAllowTearing && mTearingSupported) ? DXGI_PRESENT_ALLOW_TEARING : 0u;
		HRESULT phr = mSwapchain->Present(syncInterval, flags);
		CheckRemoval("Present", phr); // l'erreur nommee de NkIDevice
		if (FAILED(phr)) {
			HRESULT rr = mDevice ? mDevice->GetDeviceRemovedReason() : 0;
			NK_DX12_ERR("Present FAILED hr=0x%X deviceRemovedReason=0x%X\n", (unsigned)phr, (unsigned)rr);
			LogDREDOutput(); // dump la dernière opération GPU avant le hang (1 seule fois)
		}
		mBackBufferIdx = mSwapchain->GetCurrentBackBufferIndex();

		// Keep command-buffer allocator reuse safe in the current architecture.
		if (fd.fence->GetCompletedValue() < fd.fenceValue) {
			fd.fence->SetEventOnCompletion(fd.fenceValue, fd.fenceEvent);
			WaitForSingleObject(fd.fenceEvent, INFINITE);
		}
		// La frame fd.fenceValue est complète : release des objets différés datés
		// jusqu'à cette valeur (cf. mDeferredReleases).
		if (!getenv("NK_DX12_NODRAIN")) // diag : NK_DX12_NODRAIN=1 => fuite volontaire
			DrainDeferredReleases(fd.fenceValue);
	}

	// =============================================================================
	// Fence
	// =============================================================================
	NkFenceHandle NkDirectX12Device::CreateFence(bool signaled) {
		DX12Fence f;
		mDevice->CreateFence(signaled ? 1 : 0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&f.fence));
		f.value = signaled ? 1 : 0;
		f.event = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		uint64 hid = NextId();
		mFences[hid] = std::move(f);
		NkFenceHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX12Device::DestroyFence(NkFenceHandle &h) {
		auto it = mFences.Find(h.id);
		if (!it)
			return;
		CloseHandle(it->event);
		mFences.Erase(h.id);
		h.id = 0;
	}

	bool NkDirectX12Device::WaitFence(NkFenceHandle f, uint64 timeoutNs) {
		auto it = mFences.Find(f.id);
		if (!it)
			return false;
		if (it->fence->GetCompletedValue() < it->value) {
			it->fence->SetEventOnCompletion(it->value, it->event);
			DWORD ms = timeoutNs == UINT64_MAX ? INFINITE : (DWORD)(timeoutNs / 1000000);
			WaitForSingleObject(it->event, ms);
		}
		return it->fence->GetCompletedValue() >= it->value;
	}

	bool NkDirectX12Device::IsFenceSignaled(NkFenceHandle f) {
		auto it = mFences.Find(f.id);
		if (!it)
			return false;
		return it->fence->GetCompletedValue() >= it->value;
	}

	void NkDirectX12Device::ResetFence(NkFenceHandle f) {
		auto it = mFences.Find(f.id);
		if (!it)
			return;
		it->value = 0;
		mDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&it->fence));
	}

	void NkDirectX12Device::WaitIdle() {
		// Null-safe : si le device a été retiré (DEVICE_REMOVED), CreateFence échoue et
		// renvoie un fence null — déréférencer fence->SetEventOnCompletion crasherait.
		// Ce chemin est notamment emprunté par le cleanup après un échec d'init.
		if (!mDevice || !mGraphicsQueue)
			return;
		ComPtr<ID3D12Fence> fence;
		HRESULT hr = mDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
		if (FAILED(hr) || !fence) {
			NK_DX12_ERR("WaitIdle: CreateFence failed (hr=0x%X, device removed ?)\n", (unsigned)hr);
			return;
		}
		if (FAILED(mGraphicsQueue->Signal(fence.Get(), 1)))
			return;
		HANDLE ev = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		if (!ev)
			return;
		fence->SetEventOnCompletion(1, ev);
		WaitForSingleObject(ev, INFINITE);
		CloseHandle(ev);
		DrainDeferredReleases(UINT64_MAX); // GPU idle : tout peut partir
	}

	// =============================================================================
	// Frame
	// =============================================================================
	bool NkDirectX12Device::BeginFrame(NkFrameContext &frame) {
		if (!mSwapchain)
			return false;
		mFrameData[mFrameIndex].WaitAndReset(mGraphicsQueue.Get());
		ResetDescriptorRingForFrame(mFrameIndex); // ring de descripteurs : nouvelle frame
		// (15/12/2026, A3) le chrono GPU : la barriere de cette image est passee, sa tranche est lue puis rouverte
		if (mChronoHeap) {
			ChronoCollect(mFrameIndex);
			mChronoArmed[mFrameIndex] = true;
		}
		frame.frameIndex = mFrameIndex;
		frame.frameNumber = mFrameNumber;
		mBackBufferIdx = mSwapchain->GetCurrentBackBufferIndex();
		return true;
	}

	// =============================================================================
	// (15/12/2026, A3) LE CHRONO GPU DX12 (modele : NkVulkanDevice::VkChronoEcrire / ChronoCollect)
	// =============================================================================
	bool NkDirectX12Device::Dx12ChronoWrite(ID3D12GraphicsCommandList *cl, uint32 idx, uint32 *slice) {
		const uint32 k = idx >> 1;
		if (cl == nullptr || k >= kNkDx12Chronos || mChronoRefuse || !mDevice || !mGraphicsQueue)
			return false;
		if (!mChronoHeap) {
			// la premiere demande cree le tas et le tampon de relecture ; la mesure commence a l'image suivante
			UINT64 freq = 0;
			D3D12_QUERY_HEAP_DESC qh{};
			qh.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
			qh.Count = MAX_FRAMES * kNkDx12Chronos * 2u;
			D3D12_HEAP_PROPERTIES hp{};
			hp.Type = D3D12_HEAP_TYPE_READBACK;
			D3D12_RESOURCE_DESC rd{};
			rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
			rd.Width = (UINT64)qh.Count * sizeof(UINT64);
			rd.Height = 1;
			rd.DepthOrArraySize = 1;
			rd.MipLevels = 1;
			rd.Format = DXGI_FORMAT_UNKNOWN;
			rd.SampleDesc = {1, 0};
			rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
			if (FAILED(mGraphicsQueue->GetTimestampFrequency(&freq)) || freq == 0 ||
				FAILED(mDevice->CreateQueryHeap(&qh, IID_PPV_ARGS(&mChronoHeap))) ||
				FAILED(mDevice->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST,
														nullptr, IID_PPV_ARGS(&mChronoReadback)))) {
				mChronoHeap.Reset();
				mChronoReadback.Reset();
				mChronoRefuse = true;
				NK_DX12_LOG("chrono GPU absent : tas de requetes TIMESTAMP refuse (frequence %llu)\n",
							(unsigned long long)freq);
				return false;
			}
			mChronoNsParTic = 1e9 / (float64)freq;
			for (uint32 f = 0; f < MAX_FRAMES; ++f)
				mChronoArmed[f] = false;
			return false;
		}
		const uint32 f = mFrameIndex;
		if (!mChronoArmed[f])
			return false;
		const uint64 bit = 1ull << k;
		const bool end = (idx & 1u) != 0u;
		if (end ? ((mChronoEnds[f] & bit) || !(mChronoBegins[f] & bit)) : (mChronoBegins[f] & bit))
			return false;
		cl->EndQuery(mChronoHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, f * kNkDx12Chronos * 2u + idx);
		if (end)
			mChronoEnds[f] |= bit;
		else
			mChronoBegins[f] |= bit;
		if (slice)
			*slice = f;
		return true;
	}

	void NkDirectX12Device::Dx12ChronoResolve(ID3D12GraphicsCommandList *cl, uint32 slice, const uint64 mask[2]) {
		if (cl == nullptr || !mChronoHeap || !mChronoReadback || slice >= MAX_FRAMES)
			return;
		// des suites contigues de requetes ecrites par CE tampon : une resolution chacune (jamais une requete non
		// ecrite)
		const uint32 base = slice * kNkDx12Chronos * 2u;
		uint32 i = 0;
		while (i < kNkDx12Chronos * 2u) {
			if (!(mask[i >> 6] & (1ull << (i & 63u)))) {
				++i;
				continue;
			}
			uint32 j = i;
			while (j < kNkDx12Chronos * 2u && (mask[j >> 6] & (1ull << (j & 63u))))
				++j;
			cl->ResolveQueryData(mChronoHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, base + i, j - i, mChronoReadback.Get(),
								 (UINT64)(base + i) * sizeof(UINT64));
			for (uint32 q = i; q < j; ++q)
				mChronoResolved[slice][q >> 6] |= 1ull << (q & 63u);
			i = j;
		}
	}

	void NkDirectX12Device::ChronoCollect(uint32 slice) {
		if (slice >= MAX_FRAMES || !mChronoArmed[slice] || !mChronoReadback)
			return;
		const uint64 complets = mChronoBegins[slice] & mChronoEnds[slice];
		const uint32 base = slice * kNkDx12Chronos * 2u;
		if (complets != 0) {
			D3D12_RANGE lu{(SIZE_T)base * sizeof(UINT64), (SIZE_T)(base + kNkDx12Chronos * 2u) * sizeof(UINT64)};
			void *p = nullptr;
			if (SUCCEEDED(mChronoReadback->Map(0, &lu, &p)) && p) {
				const UINT64 *v = (const UINT64 *)p + base;
				for (uint32 k = 0; k < kNkDx12Chronos; ++k) {
					const uint32 q0 = 2u * k, q1 = 2u * k + 1u;
					const bool resolved = (mChronoResolved[slice][q0 >> 6] & (1ull << (q0 & 63u))) &&
										  (mChronoResolved[slice][q1 >> 6] & (1ull << (q1 & 63u)));
					if (!(complets & (1ull << k)) || !resolved || v[q1] < v[q0])
						continue;
					if (mChronoResN[k] == kNkDx12ChronoRing) { // plein : le plus ancien est perdu
						mChronoResLu[k] = (mChronoResLu[k] + 1u) % kNkDx12ChronoRing;
						--mChronoResN[k];
					}
					const uint32 s = (mChronoResLu[k] + mChronoResN[k]) % kNkDx12ChronoRing;
					// t0 converti seul, la duree a part : un grand compteur de tics ne mange pas la precision de
					// l'ecart
					mChronoRes[k][s][0] = (uint64)((float64)v[q0] * mChronoNsParTic);
					mChronoRes[k][s][1] = mChronoRes[k][s][0] + (uint64)((float64)(v[q1] - v[q0]) * mChronoNsParTic);
					++mChronoResN[k];
				}
				D3D12_RANGE nothing{0, 0};
				mChronoReadback->Unmap(0, &nothing);
			}
		}
		mChronoArmed[slice] = false;
		mChronoBegins[slice] = 0;
		mChronoEnds[slice] = 0;
		mChronoResolved[slice][0] = 0;
		mChronoResolved[slice][1] = 0;
	}

	bool NkDirectX12Device::GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) {
		if (index >= kNkDx12Chronos || mChronoResN[index] == 0)
			return false;
		const uint32 s = mChronoResLu[index];
		t0 = mChronoRes[index][s][0];
		t1 = mChronoRes[index][s][1];
		mChronoResLu[index] = (s + 1u) % kNkDx12ChronoRing;
		--mChronoResN[index];
		return true;
	}

	void NkDirectX12Device::EndFrame(NkFrameContext &) {
		// InfoQueue1 livre les messages via callback ; polling necessaire seulement
		// si on est tombe sur le fallback InfoQueue.
		if (!mInfoQueue1 && mInfoQueue) {
			DrainDX12InfoQueue(mInfoQueue.Get());
		}
		mFrameIndex = (mFrameIndex + 1) % MAX_FRAMES;
		++mFrameNumber;
	}

	void NkDirectX12Device::OnResize(uint32 w, uint32 h) {
		// SOUS 32 px : refuse (meme garde que DX11). Une fenetre minimisee
		// annonce un rect placeholder (~160x28), jamais nul -- ce rect cassait
		// les cibles derivees du rendu et tuait l'application a la restauration
		// (defaut 4.3 NKCraft).
		if (w < 32 || h < 32)
			return;
		// NE PAS poser mWidth/mHeight ici : ResizeSwapchain les compare à w/h pour son no-op
		// (même taille). Si on les posait avant, la garde verrait w==mWidth et SKIPPERAIT
		// toujours le resize → swapchain figé à l'ancienne taille dans une fenêtre redimensionnée
		// → mismatch → DXGI retire le device (faux DEVICE_HUNG). ResizeSwapchain pose mWidth après.
		ResizeSwapchain(w, h);
	}

