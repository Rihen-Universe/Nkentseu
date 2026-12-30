/**
 * @file NkSoftwareDevicePresenter.inl
 * @brief Les accesseurs internes du périphérique logiciel et sa présentation native, par plateforme : ouverture,
 *        fermeture, fenêtre HarmonyOS.
 * @note Morceau de NkSoftwareDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkSoftwareDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Accesseurs
	// =============================================================================
	NkSWBuffer *NkSoftwareDevice::GetBuf(uint64 id) {
		return mBuffers.Find(id);
	}

	NkSWTexture *NkSoftwareDevice::GetTex(uint64 id) {
		return mTextures.Find(id);
	}

	NkSWSampler *NkSoftwareDevice::GetSamp(uint64 id) {
		return mSamplers.Find(id);
	}

	NkSWShader *NkSoftwareDevice::GetShader(uint64 id) {
		return mShaders.Find(id);
	}

	NkSWPipeline *NkSoftwareDevice::GetPipe(uint64 id) {
		return mPipelines.Find(id);
	}

	NkSWDescSet *NkSoftwareDevice::GetDescSet(uint64 id) {
		return mDescSets.Find(id);
	}

	NkSWFramebuffer *NkSoftwareDevice::GetFBO(uint64 id) {
		return mFramebuffers.Find(id);
	}

	NkSWRenderPass *NkSoftwareDevice::GetRP(uint64 id) {
		return mRenderPasses.Find(id);
	}

	// =============================================================================
	//  InitNativePresenter â€” par plateforme
	// =============================================================================
	bool NkSoftwareDevice::InitNativePresenter(const NkSurfaceDesc &surf) {
		uint32 w = surf.width, h = surf.height;

// â”€â”€ Windows â€” GDI DIBSection
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		mData.hwnd = surf.hwnd;
		HWND hwnd = static_cast<HWND>(surf.hwnd);
		mData.hdc = GetDC(hwnd);

		BITMAPINFO bmi = {};
		bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		bmi.bmiHeader.biWidth = (LONG)w;
		bmi.bmiHeader.biHeight = -(LONG)h; // top-down
		bmi.bmiHeader.biPlanes = 1;
		bmi.bmiHeader.biBitCount = 32;
		bmi.bmiHeader.biCompression = BI_RGB;

		void *bits = nullptr;
		mData.dibBitmap = CreateDIBSection(static_cast<HDC>(mData.hdc), &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
		if (!mData.dibBitmap) {
			NK_SW_LOG("CreateDIBSection failed\n");
			return false;
		}

		mData.dibBits = bits;
		mData.dibDC = CreateCompatibleDC(static_cast<HDC>(mData.hdc));
		SelectObject(static_cast<HDC>(mData.dibDC), static_cast<HBITMAP>(mData.dibBitmap));
		return true;

// â”€â”€ Linux XLib â€” XShm (shared memory)
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
#elif defined(NKENTSEU_WINDOWING_XLIB)
		Display *display = static_cast<Display *>(surf.display);
		::Window xwin = (::Window)surf.window;
		mData.display = display;
		mData.window = xwin;

		// CrÃ©er un GC
		GC gc = XCreateGC(display, xwin, 0, nullptr);
		mData.gc = (void *)gc;
		mData.shmInfo = nullptr;

		// Essayer XShm (shared memory â€” plus rapide)
		// NB: int explicite (PAS `Bool`) â€” ici `Bool` se rÃ©sout en nkentseu::Bool
		// (alias bool) qui masque le Bool X11 (= int) attendu par XShmQueryVersion.
		int shmMajor, shmMinor;
		int pixmaps = 0;
		mData.useSHM = (XShmQueryVersion(display, &shmMajor, &shmMinor, &pixmaps) == True);
		if (mData.useSHM) {
			const char *wslInterop = std::getenv("WSL_INTEROP");
			const char *wslDistro = std::getenv("WSL_DISTRO_NAME");
			if ((wslInterop && *wslInterop) || (wslDistro && *wslDistro) ||
				(std::getenv("NK_X11_DISABLE_SHM") != nullptr)) {
				mData.useSHM = false;
			}
		}

		if (mData.useSHM) {
			XShmSegmentInfo *shm = nkentseu::memory::NkGetDefaultAllocator().New<XShmSegmentInfo>();
			Visual *vis = DefaultVisual(display, DefaultScreen(display));
			int depth = DefaultDepth(display, DefaultScreen(display));
			XImage *img = XShmCreateImage(display, vis, depth, ZPixmap, nullptr, shm, w, h);
			if (!img) {
				mData.useSHM = false;
				nkentseu::memory::NkGetDefaultAllocator().Delete(shm);
				goto fallback_xlib;
			}
			shm->shmid = shmget(IPC_PRIVATE, img->bytes_per_line * img->height, IPC_CREAT | 0777);
			if (shm->shmid < 0) {
				XDestroyImage(img);
				mData.useSHM = false;
				nkentseu::memory::NkGetDefaultAllocator().Delete(shm);
				goto fallback_xlib;
			}
			shm->shmaddr = img->data = (char *)shmat(shm->shmid, nullptr, 0);
			if (shm->shmaddr == (char *)-1) {
				img->data = nullptr;
				XDestroyImage(img);
				shmctl(shm->shmid, IPC_RMID, nullptr);
				mData.useSHM = false;
				nkentseu::memory::NkGetDefaultAllocator().Delete(shm);
				goto fallback_xlib;
			}
			shm->readOnly = False;
			if (!XShmAttach(display, shm)) {
				shmdt(shm->shmaddr);
				shmctl(shm->shmid, IPC_RMID, nullptr);
				img->data = nullptr;
				XDestroyImage(img);
				mData.useSHM = false;
				nkentseu::memory::NkGetDefaultAllocator().Delete(shm);
				goto fallback_xlib;
			}
			mData.ximage = img;
			mData.shmInfo = shm;
			mData.shmid = shm->shmid;
			NK_SW_LOG("XShm presenter OK (%ux%u)\n", w, h);
			return true;
		}

	fallback_xlib: {
		// Fallback : XImage classique
		Visual *vis = DefaultVisual(display, DefaultScreen(display));
		int depth = DefaultDepth(display, DefaultScreen(display));
		char *data = static_cast<char *>(nkentseu::memory::NkAlloc((nk_size)w * (nk_size)h * 4u));
		XImage *img = XCreateImage(display, vis, depth, ZPixmap, 0, data, w, h, 32, 0);
		mData.ximage = img;
		NK_SW_LOG("XImage (no SHM) presenter OK (%ux%u)\n", w, h);
		return img != nullptr;
	}

// â”€â”€ Linux XCB
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
#elif defined(NKENTSEU_WINDOWING_XCB)
		xcb_connection_t *conn = static_cast<xcb_connection_t *>(surf.connection);
		mData.connection = conn;
		mData.window = surf.window;

		xcb_screen_t *screen = xcb_setup_roots_iterator(xcb_get_setup(conn)).data;
		uint32 gcMask = XCB_GC_FOREGROUND | XCB_GC_BACKGROUND;
		uint32 gcValues[2] = {screen->black_pixel, screen->white_pixel};
		xcb_gcontext_t gc = xcb_generate_id(conn);
		xcb_create_gc(conn, gc, (xcb_window_t)surf.window, gcMask, gcValues);
		mData.gc = gc;
		xcb_flush(conn);
		return true;

// â”€â”€ Wayland â€” wl_shm
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
#elif defined(NKENTSEU_WINDOWING_WAYLAND)
		mData.wlDisplay = surf.display;
		mData.wlSurface = surf.surface;
		mData.wlBuffer = surf.shmBuffer;
		mData.shmPixels = surf.shmPixels;
		mData.waylandConfigured = surf.waylandConfigured;
		mData.shmStride = surf.shmStride ? surf.shmStride : (w * 4u);
		mData.shmSize = (uint64)mData.shmStride * (uint64)h;
		return (surf.display != nullptr && surf.surface != nullptr && surf.shmBuffer != nullptr &&
				surf.shmPixels != nullptr);

// â”€â”€ Android â€” ANativeWindow
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
#elif defined(NKENTSEU_PLATFORM_ANDROID)
		mData.nativeWindow = surf.nativeWindow;
		ANativeWindow_setBuffersGeometry(static_cast<ANativeWindow *>(surf.nativeWindow), (int32_t)w, (int32_t)h,
										 WINDOW_FORMAT_RGBA_8888);
		return surf.nativeWindow != nullptr;

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		// HarmonyOS Software Backend — Stratégie de présentation
		//
		// HarmonyOS tourne sur ARM64 (Kirin) → NEON disponible, OpenGL ES 3.2+,
		// Vulkan 1.0+. Le backend Software est donc un fallback de dernier recours.
		//
		// Méthode 1 (recommandée) : OHNativeWindow direct
		//   OH_NativeWindow_NativeWindowRequestBuffer() → lock pixels → memcpy → post
		//   Disponible si surf.ohNativeWindow est fourni par NkHarmonyOnSurfaceCreated.
		//
		// Méthode 2 (fallback) : callback bridge ArkTS
		//   NkHarmonyBridge.presentFrame(pixelData) → canvas.putImageData
		//   Utilisé si OHNativeWindow n'est pas accessible directement.

		mData.ohNativeWindow = surf.ohNativeWindow; // fourni par NkHarmonyOnSurfaceCreated
		mData.presentCallback = surf.presentCallback;

		if (!mData.ohNativeWindow && !mData.presentCallback) {
			NK_SW_LOG("[HarmonyOS] Aucun handle natif fourni. "
					  "Appeler SetHarmonyNativeWindow() après OnSurfaceCreated.\n");
			// Pas une erreur fatale — le handle peut arriver plus tard
			return true;
		}

		NK_SW_LOG("[HarmonyOS] Software presenter OK (%ux%u)\n", w, h);
		return true;
// â”€â”€ macOS â€” CGContext
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
#elif defined(NKENTSEU_PLATFORM_MACOS)
		mData.nsView = surf.view;
		// CGContext est recrÃ©Ã© Ã  chaque Present depuis drawRect: â€” pas de state ici
		return surf.view != nullptr;

// â”€â”€ WebAssembly
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		mData.canvasId = surf.canvasId;
		return surf.canvasId != nullptr;

#else
		return false;
#endif
	}

	// =============================================================================
	//  ShutdownNativePresenter
	// =============================================================================
	void NkSoftwareDevice::ShutdownNativePresenter() {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		if (mData.dibDC) {
			DeleteDC(static_cast<HDC>(mData.dibDC));
			mData.dibDC = nullptr;
		}
		if (mData.dibBitmap) {
			DeleteObject(static_cast<HBITMAP>(mData.dibBitmap));
			mData.dibBitmap = nullptr;
		}
		if (mData.hdc && mData.hwnd) {
			ReleaseDC(static_cast<HWND>(mData.hwnd), static_cast<HDC>(mData.hdc));
			mData.hdc = nullptr;
		}

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		// Libérer EGL si utilisé (méthode 3 — rare pour le backend software)
		if (mData.eglSurface || mData.eglContext) {
			// eglMakeCurrent(EGL_NO_DISPLAY, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
			// eglDestroySurface(mData.eglDisplay, mData.eglSurface);
			// eglDestroyContext(mData.eglDisplay, mData.eglContext);
			mData.eglSurface = nullptr;
			mData.eglContext = nullptr;
			mData.eglDisplay = nullptr;
		}
		mData.ohNativeWindow = nullptr;
		mData.presentCallback = nullptr;

#elif defined(NKENTSEU_WINDOWING_XLIB)
		if (mData.ximage) {
			Display *disp = static_cast<Display *>(mData.display);
			XImage *img = static_cast<XImage *>(mData.ximage);
			auto *shm = static_cast<XShmSegmentInfo *>(mData.shmInfo);
			if (mData.useSHM && shm) {
				XShmDetach(disp, shm);
				if (shm->shmaddr && shm->shmaddr != (char *)-1) {
					shmdt(shm->shmaddr);
				}
				if (shm->shmid >= 0) {
					shmctl(shm->shmid, IPC_RMID, nullptr);
				}
				nkentseu::memory::NkGetDefaultAllocator().Delete(shm);
				mData.shmInfo = nullptr;
				mData.shmid = -1;
				img->data = nullptr;
			} else {
				nkentseu::memory::NkFree(img->data);
				img->data = nullptr;
			}
			XDestroyImage(img);
			mData.ximage = nullptr;
		}
		if (mData.shmInfo) {
			nkentseu::memory::NkGetDefaultAllocator().Delete(static_cast<XShmSegmentInfo *>(mData.shmInfo));
			mData.shmInfo = nullptr;
		}
		mData.useSHM = false;
		if (mData.gc && mData.display) {
			XFreeGC(static_cast<Display *>(mData.display), static_cast<GC>(mData.gc));
			mData.gc = nullptr;
		}

#elif defined(NKENTSEU_WINDOWING_XCB)
		if (mData.gc && mData.connection) {
			xcb_free_gc(static_cast<xcb_connection_t *>(mData.connection), (xcb_gcontext_t)mData.gc);
			mData.gc = 0;
		}

#elif defined(NKENTSEU_WINDOWING_WAYLAND)
		// Wayland : mÃ©moire gÃ©rÃ©e par wl_shm â€” pas de libÃ©ration ici
		mData.wlDisplay = nullptr;
		mData.shmPixels = nullptr;
		mData.wlSurface = nullptr;
		mData.wlBuffer = nullptr;
		mData.waylandConfigured = false;
		mData.shmStride = 0;
		mData.shmSize = 0;
#endif
	}

	void NkSoftwareDevice::SetHarmonyNativeWindow(void *ohNativeWindow) {
#if defined(NKENTSEU_PLATFORM_HARMONYOS)
		// Appelé depuis NkHarmonyOnSurfaceCreated() côté C++ :
		//
		//   void NkHarmonyOnSurfaceCreated(OH_NativeXComponent* component,
		//                                  OHNativeWindow* window) {
		//       g_device->SetHarmonyNativeWindow(window);
		//       // Émettre NkWindowSurfaceCreatedEvent vers NkWESystem
		//   }
		//
		// Le handle peut arriver APRÈS Initialize() car la surface XComponent
		// est créée de façon asynchrone par ArkTS.
		mData.ohNativeWindow = ohNativeWindow;

		if (ohNativeWindow) {
			// Configurer le format et la taille du buffer natif
			// OHNativeWindow* win = static_cast<OHNativeWindow*>(ohNativeWindow);
			// OH_NativeWindow_NativeWindowHandleOpt(win, SET_FORMAT, PIXEL_FMT_RGBA_8888);
			// OH_NativeWindow_NativeWindowHandleOpt(win, SET_BUFFER_GEOMETRY,
			//                                       (int)mWidth, (int)mHeight);
			NK_SW_LOG("[HarmonyOS] OHNativeWindow set: %p\n", ohNativeWindow);
		}
#else
		(void)ohNativeWindow;
#endif
	}
