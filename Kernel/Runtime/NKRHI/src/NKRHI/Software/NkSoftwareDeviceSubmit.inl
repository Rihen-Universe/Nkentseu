/**
 * @file NkSoftwareDeviceSubmit.inl
 * @brief La soumission du périphérique logiciel : envoi des tampons de commandes, lancer de rayons CPU, recherche
 *        des tampons uniformes et des textures liés, présentation, résolution SSAA, barrières (fences), début et
 *        fin d'image.
 * @note Morceau de NkSoftwareDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkSoftwareDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Submit
	// =============================================================================
	void NkSoftwareDevice::Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) {
		for (uint32 i = 0; i < n; i++) {
			auto *sw = dynamic_cast<NkSoftwareCommandBuffer *>(cbs[i]);
			if (sw)
				sw->Execute(this);
		}

		if (fence.IsValid()) {
			auto *it = mFences.Find(fence.id);
			if (it)
				it->signaled = true;
		}
	}

	void NkSoftwareDevice::SubmitAndPresent(NkICommandBuffer *cb) {
		NkICommandBuffer *cbs[] = {cb};
		Submit(cbs, 1, {});
		Present();
	}

	// v4 Phase 4 — BPR : l'app fournit sa caméra (view/proj). On en déduit l'inverse view-proj
	// pour reconstruire la géométrie monde à partir du clip-space des draws.
	void NkSoftwareDevice::SetRtCamera(const math::NkMat4f &view, const math::NkMat4f &proj) {
		mRtView = view;
		mRtProj = proj;
		mRtInvVP = (proj * view).Inverse();
		mRtHasCamera = true;
	}

	// Collecte un triangle (sommets en clip-space) → monde, poussé dans la scène BPR.
	void NkSoftwareDevice::RtAddTriangle(const NkVertexSoftware &a, const NkVertexSoftware &b,
										 const NkVertexSoftware &c) {
		auto toWorld = [&](const NkVertexSoftware &v) -> swtrace::NkV3 {
			const math::NkVec4 wh = mRtInvVP * v.position; // clip → monde (homogène)
			const float iw = (std::fabs(wh.w) > 1e-8f) ? 1.f / wh.w : 0.f;
			return swtrace::NkV3(wh.x * iw, wh.y * iw, wh.z * iw);
		};
		swtrace::NkTri t;
		t.v0 = toWorld(a);
		t.v1 = toWorld(b);
		t.v2 = toWorld(c);
		t.color = swtrace::NkV3(a.color.x, a.color.y, a.color.z); // albedo = couleur du sommet
		t.reflect = 0.f;
		mRtScene.PushBack(t);
	}

	// Rend la scène BPR dans buf : géométrie de l'app si collectée, sinon scène built-in animée.
	void NkSoftwareDevice::RtRenderInto(uint8 *buf, int w, int h, bool bgra) {
		if (mRtHasCamera && !mRtScene.Empty()) {
			const swtrace::NkV3 ld = swtrace::Normalize(swtrace::NkV3(-0.6f, -1.f, -0.4f));
			swtrace::RenderScene(buf, w, h, mRtView, mRtProj, mRtScene.Data(), (int)mRtScene.Size(), ld,
								 swtrace::NkV3(0.55f, 0.75f, 0.95f), swtrace::NkQuality::Live(), bgra);
		} else {
			swtrace::RenderLive(buf, w, h, (uint32)mFrameNumber, bgra);
		}
	}

	// Récupère les octets d'un UBO lié à (set, binding) pour le shader taillé NKRenderer.
	// Recherche d'un UBO dans un seul set slot (helper interne).
	const uint8 *NkSoftwareDevice::SwFindUBOInSet(uint32 set, uint32 binding) {
		if (set >= kMaxCurSets || mCurDescSets[set] == 0)
			return nullptr;
		auto *ds = GetDescSet(mCurDescSets[set]);
		if (!ds)
			return nullptr;
		for (uint32 i = 0; i < (uint32)ds->bindings.Size(); ++i) {
			const auto &b = ds->bindings[i];
			if (b.slot == binding && b.bufId &&
				(b.type == NkDescriptorType::NK_DescriptorType_Uniform_Buffer ||
				 b.type == NkDescriptorType::NK_DescriptorType_Uniform_Buffer_Dynamic)) {
				auto *buf = GetBuf(b.bufId);
				return (buf && !buf->data.Empty()) ? buf->data.Data() : nullptr;
			}
		}
		return nullptr;
	}

	const uint8 *NkSoftwareDevice::SwGetUBOBytes(uint32 set, uint32 binding) {
		// Cache thread_local (4 entrées) : (gen,set,binding) -> ptr. La résolution suivante itère
		// les bindings + balaie les sets ; l'appeler PAR PIXEL coûtait cher. Clé = SwBindGen()
		// (constante pendant la rasterisation MT d'un draw), donc sûr sans verrou.
		struct UEnt {
				uint64 gen;
				uint32 sb;
				const uint8 *ptr;
		};

		static thread_local UEnt uc[4] = {};
		const uint64 gen = mBindGen;
		const uint32 sb = (set << 16) | binding;
		for (int i = 0; i < 4; ++i)
			if (uc[i].gen == gen && uc[i].sb == sb)
				return uc[i].ptr;
		const uint8 *res = nullptr;
		if (!(res = SwFindUBOInSet(set, binding))) {
			for (uint32 s = 0; s < kMaxCurSets && !res; ++s)
				if (s != set)
					res = SwFindUBOInSet(s, binding);
		}
		static thread_local uint32 ur = 0;
		uc[ur & 3] = {gen, sb, res};
		++ur;
		return res;
	}

	const NkSWTexture *NkSoftwareDevice::SwFindTexInSet(uint32 set, uint32 binding) {
		if (set >= kMaxCurSets || mCurDescSets[set] == 0)
			return nullptr;
		auto *ds = GetDescSet(mCurDescSets[set]);
		if (!ds)
			return nullptr;
		for (uint32 i = 0; i < (uint32)ds->bindings.Size(); ++i) {
			const auto &b = ds->bindings[i];
			if (b.slot == binding && b.texId &&
				(b.type == NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler ||
				 b.type == NkDescriptorType::NK_DescriptorType_Sampled_Texture)) {
				return GetTex(b.texId);
			}
		}
		return nullptr;
	}

	const NkSWTexture *NkSoftwareDevice::SwGetTexAt(uint32 set, uint32 binding) {
		struct TEnt {
				uint64 gen;
				uint32 sb;
				const NkSWTexture *ptr;
		};

		static thread_local TEnt tc[4] = {};
		const uint64 gen = mBindGen;
		const uint32 sb = (set << 16) | binding;
		for (int i = 0; i < 4; ++i)
			if (tc[i].gen == gen && tc[i].sb == sb)
				return tc[i].ptr;
		const NkSWTexture *res = SwFindTexInSet(set, binding);
		for (uint32 s = 0; s < kMaxCurSets && !res; ++s)
			if (s != set)
				res = SwFindTexInSet(s, binding); // modèle aplati
		static thread_local uint32 tr = 0;
		tc[tr & 3] = {gen, sb, res};
		++tr;
		return res;
	}

	void NkSoftwareDevice::Present() {
		if (mInit.presentCallback) {
			mInit.presentCallback();
			return;
		}

		// v4 Phase 4 : mode BPR — ray-trace la scène dans le backbuffer (ordre natif) avant présentation.
		if (mRtMode) {
			auto *fbit = mFramebuffers.Find(mSwapchainFB.id);
			auto *tit = fbit ? mTextures.Find(fbit->colorId) : nullptr;
			if (tit && !tit->mips.Empty()) {
				const int W = (int)tit->Width(0), H = (int)tit->Height(0);
				uint8 *dst = tit->mips[0].Data();
				const bool bgra = (NK_SW_PIXEL_BGRA != 0);
				const int s = (int)(mRtScale < 1u ? 1u : mRtScale);
				if (s <= 1 || W < s || H < s) {
					RtRenderInto(dst, W, H, bgra);
				} else {
					// Rendu RT basse résolution (1/s) puis upscale nearest → gros gain de fluidité.
					const int lowW = W / s, lowH = H / s;
					if (mRtLowBuf.Size() < (NkVector<uint8>::SizeType)((usize)lowW * lowH * 4u))
						mRtLowBuf.Assign((uint8)0, (NkVector<uint8>::SizeType)((usize)lowW * lowH * 4u));
					uint8 *low = mRtLowBuf.Data();
					RtRenderInto(low, lowW, lowH, bgra);
					for (int y = 0; y < H; ++y) {
						const uint8 *srow = low + (usize)(y * lowH / H) * lowW * 4u;
						uint8 *drow = dst + (usize)y * W * 4u;
						for (int x = 0; x < W; ++x) {
							const uint8 *sp = srow + (usize)(x * lowW / W) * 4u;
							uint8 *dp = drow + (usize)x * 4u;
							dp[0] = sp[0];
							dp[1] = sp[1];
							dp[2] = sp[2];
							dp[3] = sp[3];
						}
					}
				}
			}
		}

		if (mSSAA > 1)
			ResolveFramebuffer();
		const uint8 *pixels = BackbufferPixels();
		if (!pixels || mWidth == 0 || mHeight == 0)
			return;

		usize pixelSize = mWidth * mHeight * 4u;

#if defined(NKENTSEU_PLATFORM_WINDOWS)
		// Copier pixels vers DIBSection puis BitBlt vers l'ecran
		if (mData.dibBits && mData.dibDC && mData.hdc) {
			// DIRECT memcpy : le framebuffer est déjà en BGRA (ordre GDI)
			// grâce à NK_SW_PIXEL_BGRA dans NkSWPixel.h
			memcpy(mData.dibBits, pixels, pixelSize);
			BitBlt(static_cast<HDC>(mData.hdc), 0, 0, (int)mWidth, (int)mHeight, static_cast<HDC>(mData.dibDC), 0, 0,
				   SRCCOPY);
		}

#elif defined(NKENTSEU_WINDOWING_XLIB)
		Display *disp = static_cast<Display *>(mData.display);
		XImage *img = static_cast<XImage *>(mData.ximage);
		GC gc = static_cast<GC>(mData.gc);
		if (!img)
			return;

		// Copier pixels (RGBA â†’ BGRA si nÃ©cessaire selon le visual)
		if (img->byte_order == LSBFirst) {
			// Convertir RGBA8 â†’ BGRA8 pour X11
			uint32 count = mWidth * mHeight;
			uint32 *src = (uint32 *)pixels;
			uint32 *dst = (uint32 *)img->data;
			for (uint32 i = 0; i < count; ++i) {
				uint32 p = src[i];
				dst[i] = ((p & 0x000000FF) << 16) | // Râ†’B
						 (p & 0x0000FF00) |			// G
						 ((p & 0x00FF0000) >> 16) | // Bâ†’R
						 (p & 0xFF000000);			// A
			}
		} else {
			memcpy(img->data, pixels, pixelSize);
		}

		if (mData.useSHM) {
			XShmSegmentInfo shm;
			shm.shmid = mData.shmid;
			shm.shmaddr = img->data;
			XShmPutImage(disp, (::Window)mData.window, gc, img, 0, 0, 0, 0, mWidth, mHeight, False);
		} else {
			XPutImage(disp, (::Window)mData.window, gc, img, 0, 0, 0, 0, mWidth, mHeight);
		}
		XFlush(disp);

#elif defined(NKENTSEU_WINDOWING_XCB)
		xcb_connection_t *conn = static_cast<xcb_connection_t *>(mData.connection);
		if (!conn)
			return;
		xcb_put_image(conn, XCB_IMAGE_FORMAT_Z_PIXMAP, (xcb_window_t)mData.window, (xcb_gcontext_t)mData.gc,
					  (uint16_t)mWidth, (uint16_t)mHeight, 0, 0, 0, 24, (uint32_t)pixelSize, (const uint8_t *)pixels);
		xcb_flush(conn);

#elif defined(NKENTSEU_WINDOWING_WAYLAND)
		auto *wlDisplay = static_cast<wl_display *>(mData.wlDisplay);
		auto *wlSurface = static_cast<wl_surface *>(mData.wlSurface);
		auto *wlBuffer = static_cast<wl_buffer *>(mData.wlBuffer);
		auto *shmPixels = static_cast<uint8 *>(mData.shmPixels);
		if (!mData.waylandConfigured || !wlSurface || !wlBuffer || !shmPixels)
			return;

		const uint32 stride = mData.shmStride ? mData.shmStride : (mWidth * 4u);
		if (stride < 4u)
			return;

		const uint32 maxRows = static_cast<uint32>(mData.shmSize / stride);
		const uint32 rows = math::NkMin(mHeight, maxRows);
		const uint32 cols = math::NkMin(mWidth, stride / 4u);

		// Wayland SHM ARGB8888 on little-endian is stored as BGRA bytes.
		for (uint32 y = 0; y < rows; ++y) {
			const uint8 *src = pixels + y * (4u * mWidth);
			uint8 *dst = shmPixels + static_cast<uint64>(y) * static_cast<uint64>(stride);
			for (uint32 x = 0; x < cols; ++x) {
				dst[x * 4u + 0u] = src[x * 4u + 2u]; // B <- R
				dst[x * 4u + 1u] = src[x * 4u + 1u]; // G
				dst[x * 4u + 2u] = src[x * 4u + 0u]; // R <- B
				dst[x * 4u + 3u] = 255u;			 // A
			}
		}

		wl_surface_attach(wlSurface, wlBuffer, 0, 0);
		wl_surface_damage(wlSurface, 0, 0, (int32_t)mWidth, (int32_t)mHeight);
		wl_surface_commit(wlSurface);
		if (wlDisplay) {
			wl_display_flush(wlDisplay);
		}

#elif defined(NKENTSEU_PLATFORM_ANDROID)
		ANativeWindow *win = static_cast<ANativeWindow *>(mData.nativeWindow);

		if (!win)
			return;

		ANativeWindow_Buffer buf;
		ARect bounds = {0, 0, (int32_t)mWidth, (int32_t)mHeight};

		if (ANativeWindow_lock(win, &buf, &bounds) == 0) {
			uint32 copyW = math::NkMin((uint32)buf.stride, mWidth);

			for (uint32 y = 0; y < mHeight && y < (uint32)buf.height; ++y) {
				memcpy((uint8_t *)buf.bits + y * buf.stride * 4, pixels + y * (4u * mWidth), copyW * 4);
			}

			ANativeWindow_unlockAndPost(win);
		}

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		// Le framebuffer est en RGBA8888 (NK_SW_PIXEL_BGRA = 0 sur HarmonyOS).
		// OHNativeWindow attend du RGBA_8888 — pas de swap de canaux.
		//
		// Méthode 1 : OHNativeWindow direct (NDK API 9+)
		if (mData.ohNativeWindow) {
			OHNativeWindow *win = static_cast<OHNativeWindow *>(mData.ohNativeWindow);

			// Configurer le format RGBA_8888 (à faire une fois lors de l'init)
			// OH_NativeWindow_NativeWindowHandleOpt(win, SET_FORMAT, PIXEL_FMT_RGBA_8888);
			// OH_NativeWindow_NativeWindowHandleOpt(win, SET_BUFFER_GEOMETRY, (int)mWidth, (int)mHeight);

			OHNativeWindowBuffer *buffer = nullptr;
			int fenceFd = -1;

			int32_t ret = OH_NativeWindow_NativeWindowRequestBuffer(win, &buffer, &fenceFd);
			if (ret == 0 && buffer) {
				// Signature SDK : BufferHandle *OH_NativeWindow_GetBufferHandleFromNative(buffer)
				// (1 argument, retourne le handle — PAS d'out-param). Les pixels ne sont
				// accessibles qu'après mmap du fd du handle (cf. sample NDK drawing).
				BufferHandle *handle = OH_NativeWindow_GetBufferHandleFromNative(buffer);
				if (handle) {
					void *addr =
						mmap(handle->virAddr, (size_t)handle->size, PROT_READ | PROT_WRITE, MAP_SHARED, handle->fd, 0);
					if (addr != MAP_FAILED) {
						// Copie ligne à ligne : la surface peut être plus large que
						// l'image (stride en octets), pas de swap de canaux (RGBA = RGBA).
						const uint32 rowBytes = 4u * mWidth;
						const uint32 dstStride = (uint32)handle->stride;
						const uint32 copyBytes = rowBytes < dstStride ? rowBytes : dstStride;
						const uint32 rows = mHeight < (uint32)handle->height ? mHeight : (uint32)handle->height;
						for (uint32 y = 0; y < rows; ++y)
							memcpy((uint8 *)addr + (usize)y * dstStride, pixels + (usize)y * rowBytes, copyBytes);
						munmap(addr, (size_t)handle->size);
					}
				}
				// Soumettre le buffer (le fence est transmis au compositeur)
				OH_NativeWindow_NativeWindowFlushBuffer(win, buffer, fenceFd, {});
			}
			return;
		}

		// Méthode 2 : callback bridge ArkTS (presentCallback fourni par NkHarmonyBridge)
		// Le callback reçoit les pixels RGBA et les présente via PixelMap + ImageBitmap.
		if (mData.presentCallback) {
			using PresentFn = void (*)(const uint8 *pixels, uint32 w, uint32 h);
			auto fn = reinterpret_cast<PresentFn>(mData.presentCallback);
			fn(pixels, mWidth, mHeight);
			return;
		}

		// Pas de handle — frame silencieusement ignorée
		// (normal pendant la phase d'initialisation avant OnSurfaceCreated)

#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// clang-format off
		EM_ASM(
			{
				var id = UTF8ToString($0);
				var canvas = null;
				if (id && id.length > 0) {
					canvas = document.getElementById(id.charAt(0) === '#' ? id.substring(1) : id);
				}
				if (!canvas && Module['canvas']) {
					canvas = Module['canvas'];
				}
				if (!canvas)
					return;

				var ctx = canvas.getContext('2d');
				if (!ctx)
					return;

				var imgData = ctx.createImageData($1, $2);
				var src = new Uint8Array(Module.HEAPU8.buffer, $3, $1 * $2 * 4);
				imgData.data.set(src);
				ctx.putImageData(imgData, 0, 0);
			},
			mData.canvasId, (int)mWidth, (int)mHeight, (int)(uintptr_t)pixels);
		// clang-format on
#endif

		// #if defined(NKENTSEU_PLATFORM_WINDOWS)
		//     HWND hwnd = mInit.surface.hwnd;
		//     const uint8* pixels = BackbufferPixels();
		//     if (!hwnd || !pixels || mWidth == 0 || mHeight == 0) return;

		//     HDC hdc = GetDC(hwnd);
		//     if (!hdc) return;

		//     BITMAPINFO bmi{};
		//     bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
		//     bmi.bmiHeader.biWidth       = static_cast<LONG>(mWidth);
		//     bmi.bmiHeader.biHeight      = -static_cast<LONG>(mHeight);  // top-down
		//     bmi.bmiHeader.biPlanes      = 1;
		//     bmi.bmiHeader.biBitCount    = 32;
		//     bmi.bmiHeader.biCompression = BI_RGB

		//     // BI_RGB avec 32 bpp : GDI interprète les pixels comme BGRX
		//     // Le framebuffer est maintenant en BGRA → compatible direct !
		//     StretchDIBits(hdc,
		//         0, 0, static_cast<int>(mWidth), static_cast<int>(mHeight),
		//         0, 0, static_cast<int>(mWidth), static_cast<int>(mHeight),
		//         pixels, &bmi, DIB_RGB_COLORS, SRCCOPY);
		//     ReleaseDC(hwnd, hdc);
		// #endif
	}

	const uint8 *NkSoftwareDevice::BackbufferPixels() const {
		// v4 Phase 2 : si SSAA actif, on présente le buffer résolu (taille fenêtre)
		if (mSSAA > 1)
			return mResolveBuf.Empty() ? nullptr : mResolveBuf.Data();

		const auto *fbit = mFramebuffers.Find(mSwapchainFB.id);

		if (!fbit)
			return nullptr;

		const auto *tit = mTextures.Find(fbit->colorId);

		if (!tit || tit->mips.Empty())
			return nullptr;

		return tit->mips[0].Data();
	}

	// =============================================================================
	// v4 Phase 2 : résolution SSAA — box downsample hi-res → mResolveBuf (fenêtre)
	// Moyenne mSSAA×mSSAA sous-échantillons par pixel de sortie. Ordre d'octets natif
	// préservé (moyenne par position d'octet, indépendante de BGRA/RGBA).
	// =============================================================================
	void NkSoftwareDevice::ResolveFramebuffer() {
		if (mSSAA <= 1)
			return;
		const auto *fbit = mFramebuffers.Find(mSwapchainFB.id);
		if (!fbit)
			return;
		const auto *tit = mTextures.Find(fbit->colorId);
		if (!tit || tit->mips.Empty())
			return;

		const uint8 *src = tit->mips[0].Data();
		const uint32 ss = mSSAA;
		const uint32 hiW = mWidth * ss;
		const uint32 inv = ss * ss;

		if (mResolveBuf.Size() < (NkVector<uint8>::SizeType)((usize)mWidth * mHeight * 4u))
			mResolveBuf.Assign((uint8)0, (NkVector<uint8>::SizeType)((usize)mWidth * mHeight * 4u));
		uint8 *dst = mResolveBuf.Data();

		for (uint32 y = 0; y < mHeight; ++y) {
			for (uint32 x = 0; x < mWidth; ++x) {
				uint32 a0 = 0, a1 = 0, a2 = 0, a3 = 0;
				for (uint32 sy = 0; sy < ss; ++sy) {
					const uint8 *row = src + ((usize)(y * ss + sy) * hiW + (usize)x * ss) * 4u;
					for (uint32 sx = 0; sx < ss; ++sx) {
						a0 += row[sx * 4 + 0];
						a1 += row[sx * 4 + 1];
						a2 += row[sx * 4 + 2];
						a3 += row[sx * 4 + 3];
					}
				}
				uint8 *o = dst + ((usize)y * mWidth + x) * 4u;
				o[0] = (uint8)(a0 / inv);
				o[1] = (uint8)(a1 / inv);
				o[2] = (uint8)(a2 / inv);
				o[3] = (uint8)(a3 / inv);
			}
		}
	}

	// =============================================================================
	// Fence
	// =============================================================================
	NkFenceHandle NkSoftwareDevice::CreateFence(bool signaled) {
		uint64 hid = NextId();
		mFences[hid] = {signaled};
		NkFenceHandle h;
		h.id = hid;
		return h;
	}

	void NkSoftwareDevice::DestroyFence(NkFenceHandle &h) {
		mFences.Erase(h.id);
		h.id = 0;
	}

	bool NkSoftwareDevice::WaitFence(NkFenceHandle f, uint64) {
		auto *it = mFences.Find(f.id);
		return it && it->signaled;
	}

	bool NkSoftwareDevice::IsFenceSignaled(NkFenceHandle f) {
		auto *it = mFences.Find(f.id);
		return it && it->signaled;
	}

	void NkSoftwareDevice::ResetFence(NkFenceHandle f) {
		auto *it = mFences.Find(f.id);
		if (it)
			it->signaled = false;
	}

	// =============================================================================
	// Frame
	// =============================================================================
	bool NkSoftwareDevice::BeginFrame(NkFrameContext &frame) {
		if (mRtMode)
			mRtScene.Clear(); // v4 Phase 4 : réinitialiser la géométrie BPR collectée
		// Clear depth
		auto *fbit = mFramebuffers.Find(mSwapchainFB.id);
		if (fbit) {
			auto *reported = mTextures.Find(fbit->depthId);
			if (reported && !reported->mips.Empty()) {
				float32 one = 1.0f;
				uint32 count = reported->Width() * reported->Height();
				for (uint32 i = 0; i < count; i++)
					memcpy(reported->mips[0].Data() + i * 4, &one, 4);
			}
		}
		frame.frameIndex = mFrameIndex;
		frame.frameNumber = mFrameNumber;
		return true;
	}

	void NkSoftwareDevice::EndFrame(NkFrameContext &) {
		++mFrameNumber;
	}

	void NkSoftwareDevice::OnResize(uint32 w, uint32 h) {
		if (w == 0 || h == 0)
			return;
		ShutdownNativePresenter();

		mInit.surface.height = h;
		mInit.surface.width = w;

		if (!InitNativePresenter(mInit.surface)) {
			NK_SW_LOG("OnResize: InitNativePresenter failed\n");
			mIsValid = false;
		}

		mData.width = w;
		mData.height = h;
		mWidth = w;
		mHeight = h;

		DestroyFramebuffer(mSwapchainFB);
		DestroyRenderPass(mSwapchainRP);

		CreateSwapchainObjects();

		if (mInit.resizeCallback) {
			mInit.resizeCallback(w, h);
		}
	}

