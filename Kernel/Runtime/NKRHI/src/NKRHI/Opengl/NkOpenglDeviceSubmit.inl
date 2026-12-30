/**
 * @file NkOpenglDeviceSubmit.inl
 * @brief La soumission du périphérique OpenGL : tampons de commandes, soumission et présentation, recréation de
 *        la surface, barrières (fences), début et fin d'image, redimensionnement.
 * @note Morceau de NkOpenglDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu :
 *       il se sert des fonctions internes (static) du fichier ; il ne se compile pas seul et ne s'inclut nulle
 *       part ailleurs. Les déclarations restent dans NkOpenglDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Command Buffers
	// =============================================================================
	NkICommandBuffer *NkOpenGLDevice::CreateCommandBuffer(NkCommandBufferType t) {
		return nkentseu::memory::NkGetDefaultAllocator().New<NkOpenGLCommandBuffer>(this, t);
	}

	void NkOpenGLDevice::DestroyCommandBuffer(NkICommandBuffer *&cb) {
		nkentseu::memory::NkGetDefaultAllocator().Delete(cb);
		cb = nullptr;
	}

	// =============================================================================
	// Submit & Sync
	// =============================================================================
	void NkOpenGLDevice::Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) {
		for (uint32 i = 0; i < n; i++) {
			auto *gl = dynamic_cast<NkOpenGLCommandBuffer *>(cbs[i]);
			if (gl)
				gl->Execute(this);
		}
		if (fence.IsValid()) {
			GLFenceObj *fenceObj = mFences.Find(fence.id);
			if (fenceObj) {
				if (fenceObj->sync)
					glDeleteSync(fenceObj->sync);
				fenceObj->sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
				fenceObj->signaled = false;
			}
		}
	}

	void NkOpenGLDevice::SubmitAndPresent(NkICommandBuffer *cb) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		// (25/12/2026) la premiere vraie image : fin du chargement, l'image bleu nuit ne se repose plus (le rejeu qui
		// suit dessine dans le tampon par defaut) ; la boucle sert desormais les evenements a chaque image.
		NkGlEndLoadingImage();
#endif
		Submit(&cb, 1, {});
		if (mInit.presentCallback) {
			mInit.presentCallback();
			return;
		}
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		if (mNativeHdc) {
			SwapBuffers(mNativeHdc);
		}
#elif defined(NKENTSEU_WINDOWING_XLIB)
		if (mGlxDisplay && mGlxWindow) {
			glXSwapBuffers(reinterpret_cast<Display *>(mGlxDisplay), static_cast<::Window>(mGlxWindow));
		}
#elif defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
			if (mEglDisplay && mEglSurface) {
				// On controle le retour d'eglSwapBuffers : un swap sur une surface EGL
				// liee a un ANativeWindow recree par l'OS echoue sinon en SILENCE
				// (EGL_BAD_SURFACE / EGL_BAD_NATIVE_WINDOW) et l'ecran reste noir sans
				// qu'aucune erreur GL ne soit levee.
				EGLDisplay dpy = reinterpret_cast<EGLDisplay>(mEglDisplay);
				EGLSurface surf = reinterpret_cast<EGLSurface>(mEglSurface);
				// (25/12/2026) L'ALPHA DU TAMPON ARRIERE REMIS A 1 AVANT LE SWAP : UNE ASSURANCE, PAS UNE CAUSE
				// PROUVEE. La configuration EGL demande 8 bits d'alpha (une couche RGBA : HarmonyOS n'affiche rien
				// sans, voir NKCanvas, NkOpenGLContext::InitEGL). HYPOTHESE : si le compositeur melange la fenetre
				// selon cet alpha et que les passes 3D y laissent moins que 1, la fenetre devient transparente et la
				// page reste NOIRE (Rodolf, son telephone, 25/12 : « s'installe bien mais la page est noire »). MESURE
				// sur l'emulateur (25/12) : alpha deja 255 au centre avant le geste ; l'hypothese n'y est donc pas
				// reproduite. On ecrit quand meme alpha = 1 sur tout le tampon arriere, couleurs intactes (masque
				// d'ecriture), puis l'etat GL est rendu tel quel. Les 8 premieres images disent au journal l'alpha lu
				// au centre, avant et apres. Contre-epreuve sur l'appareil : `setprop debug.nkrhi.mutation alphalibre`
				// saute ce geste.
				{
					bool skip = false;
#if defined(NKENTSEU_PLATFORM_ANDROID)
					char mutation[PROP_VALUE_MAX] = {0};
					skip = __system_property_get("debug.nkrhi.mutation", mutation) > 0 &&
							 ::strcmp(mutation, "alphalibre") == 0;
#endif
					GLint drawFramebuffer = 0, readFramebuffer = 0;
					glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer);
					glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer);
					glBindFramebuffer(GL_FRAMEBUFFER, 0);
					static int sAlphaLog = 0;
					const bool journal = sAlphaLog < 8;
					EGLint lw = 0, lh = 0;
					GLubyte before[4] = {0, 0, 0, 0};
					if (journal) {
						eglQuerySurface(dpy, surf, EGL_WIDTH, &lw);
						eglQuerySurface(dpy, surf, EGL_HEIGHT, &lh);
						glReadPixels(lw / 2, lh / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, before);
					}
					if (!skip) {
						GLboolean mask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
						GLfloat background[4] = {0.f, 0.f, 0.f, 0.f};
						glGetBooleanv(GL_COLOR_WRITEMASK, mask);
						glGetFloatv(GL_COLOR_CLEAR_VALUE, background);
						const GLboolean ciseaux = glIsEnabled(GL_SCISSOR_TEST);
						if (ciseaux)
							glDisable(GL_SCISSOR_TEST);
						glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_TRUE);
						glClearColor(0.f, 0.f, 0.f, 1.f);
						glClear(GL_COLOR_BUFFER_BIT);
						glColorMask(mask[0], mask[1], mask[2], mask[3]);
						glClearColor(background[0], background[1], background[2], background[3]);
						if (ciseaux)
							glEnable(GL_SCISSOR_TEST);
					}
					if (journal) {
						GLubyte after[4] = {0, 0, 0, 0};
						glReadPixels(lw / 2, lh / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, after);
						++sAlphaLog;
						logger.Infof("[NkRHI_GL][ES] alpha du tampon arriere au centre (%dx%d) : avant=%u apres=%u "
									 "(rvb %u,%u,%u)%s\n",
									 (int)lw, (int)lh, (unsigned)before[3], (unsigned)after[3], (unsigned)after[0],
									 (unsigned)after[1], (unsigned)after[2], skip ? " [mutation alphalibre]" : "");
					}
					glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(drawFramebuffer));
					glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(readFramebuffer));
				}
				EGLBoolean swapOk = eglSwapBuffers(dpy, surf);
				static int sSwapLog = 0;
				if (!swapOk || sSwapLog < 8) {
					sSwapLog++;
					EGLint sw = -1, sh = -1;
					eglQuerySurface(dpy, surf, EGL_WIDTH, &sw);
					eglQuerySurface(dpy, surf, EGL_HEIGHT, &sh);
					logger.Infof("[NkRHI_GL][ES] eglSwapBuffers ok=%d eglErr=0x%X surf=%p natWin=%p surfSize=%dx%d "
								 "curCtx=%p curSurf=%p\n",
								 (int)swapOk, (unsigned)eglGetError(), mEglSurface, mEglNativeWindow, (int)sw, (int)sh,
								 (void *)eglGetCurrentContext(), (void *)eglGetCurrentSurface(EGL_DRAW));
				}
			}
#elif defined(NKENTSEU_PLATFORM_MACOS)
			NkGLApplePresenter(mNsglContexte);
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// Pas de swap explicite sur le Web : le navigateur compose le canvas a la
			// fin du callback requestAnimationFrame. Un glFlush suffit pour pousser
			// les commandes avant le retour au navigateur.
			if (mWebGLContext) {
				glFlush();
			}
#endif
		// (02/12/2026, demande de noyaux-vitesse) LA PERTE DU CONTEXTE, lue apres la presentation : un contexte
		// reinitialise par le pilote (GL_GUILTY / INNOCENT / UNKNOWN_CONTEXT_RESET) devient l'erreur nommee de
		// NkIDevice (GetDeviceError, « peripherique perdu »), la premiere, journalisee une fois. LIMITE : sans contexte
		// robuste (strategie LOSE_CONTEXT_ON_RESET), le pilote peut ne jamais la signaler (GL_NO_ERROR) ; l'appel reste
		// sans danger. Contre-epreuve : NK_RHI_SOUMISSION_MUTATION ; banc : NK_RHI_GL_PERTE_SIMULEE (voir
		// NkOrphanBindings.h).
		if (glad_glGetGraphicsResetStatus && !NkRhiSubmitMutation()) {
			GLenum state = glad_glGetGraphicsResetStatus();
			const char *ou = "glGetGraphicsResetStatus (SubmitAndPresent)";
			static bool sReportLogged = false;
			if (NkRhiReadbackLogging() && !sReportLogged) {
				sReportLogged = true;
				NK_GL_LOG("RETOUR LU : %s\n", ou);
			}
			static bool sSimulated = false;
			if (state == GL_NO_ERROR && NkRhiGlSimulatedLoss() && !sSimulated) {
				sSimulated = true;
				state = GL_UNKNOWN_CONTEXT_RESET;
				ou = "glGetGraphicsResetStatus (SubmitAndPresent) (banc)";
			}
			if (state != GL_NO_ERROR && RecordDeviceError(NkDeviceError::NK_DeviceError_Device_Lost, ou, (int64)state))
				NK_GL_ERR("ERREUR DU PERIPHERIQUE : %s\n", mDeviceErrorText);
		}
	}

#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
	// Re-attache la surface EGL quand l'OS a recree la fenetre native (cf. le
	// contrat dans NkIDevice.h). Pattern eprouve de NKCanvas
	// (NkOpenGLContext::SurfaceRecreated) : release current -> destroy surface ->
	// create sur la nouvelle fenetre (meme config) -> re-make-current. Le contexte
	// GL (et donc TOUTES les ressources : textures, buffers, programmes, VAOs)
	// survit — seul le point de presentation change.
	bool NkOpenGLDevice::RecreateSurface(const NkSurfaceDesc &surf) {
		if (!mIsValid || !mEglDisplay || !mEglContext || !mEglConfig)
			return false;
#if defined(NKENTSEU_PLATFORM_ANDROID)
		void *newWin = reinterpret_cast<void *>(surf.nativeWindow);
#else // HarmonyOS
		void *newWin = reinterpret_cast<void *>(surf.ohNativeWindow);
#endif
		if (!newWin) {
			// Fenetre pas (encore) disponible : app en arriere-plan. On garde
			// l'ancienne surface ; l'appelant retentera au prochain Shown.
			return false;
		}
		// Generation de la surface demandee. HarmonyOS l'incremente a chaque
		// creation ; les autres plateformes laissent 0 et ne changent donc pas
		// de comportement.
#if defined(NKENTSEU_PLATFORM_HARMONYOS)
		const uint32 requestedGen = surf.ohSurfaceGeneration;
#else
		// Le champ n'existe QUE dans la branche HarmonyOS de NkSurfaceDesc :
		// le lire ailleurs ne compile pas. Zero est exactement ce que le
		// commentaire ci-dessus promet pour les autres plateformes, donc le
		// comportement ne change pas.
		//
		// Constate le 7 septembre 2026 en construisant NKRHI pour
		// Android-arm64 : « no member named 'ohSurfaceGeneration' in
		// 'nkentseu::NkSurfaceDesc' ». C'etait la seule erreur bloquant toute
		// la pile 3D sur Android.
		const uint32 requestedGen = 0u;
#endif
		if (newWin == mEglNativeWindow && mEglSurface && requestedGen == mEglSurfaceGeneration) {
			return true; // meme fenetre ET meme surface -> rien a faire
		}
		logger.Infof("[NkRHI_GL][ES] RecreateSurface : ANativeWindow %p -> %p\n", mEglNativeWindow, newWin);

		EGLDisplay dpy = reinterpret_cast<EGLDisplay>(mEglDisplay);
		// 1. Liberer le current (eglDestroySurface est interdit sur une surface
		//    encore courante).
		eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
		// 2. Detruire l'ancienne surface (pointait sur la fenetre morte).
		if (mEglSurface) {
			eglDestroySurface(dpy, reinterpret_cast<EGLSurface>(mEglSurface));
			mEglSurface = nullptr;
		}
		// 3. Creer la nouvelle surface sur la fenetre courante (meme retry que
		//    l'init : le splash/system peut tenir la connexion quelques ms).
		EGLSurface newSurf = EGL_NO_SURFACE;
		for (int attempt = 0; attempt < 10; ++attempt) {
			newSurf = eglCreateWindowSurface(dpy, reinterpret_cast<EGLConfig>(mEglConfig),
											 reinterpret_cast<EGLNativeWindowType>(newWin), nullptr);
			if (newSurf != EGL_NO_SURFACE)
				break;
			NK_GL_LOG("RecreateSurface : eglCreateWindowSurface essai %d/10 echoue (0x%x)\n", attempt + 1,
					  (int)eglGetError());
			usleep(50000);
		}
		if (newSurf == EGL_NO_SURFACE) {
			NK_GL_ERR("RecreateSurface : eglCreateWindowSurface failed\n");
			return false;
		}
		// 4. Re-lier le contexte existant sur la nouvelle surface.
		if (!eglMakeCurrent(dpy, newSurf, newSurf, reinterpret_cast<EGLContext>(mEglContext))) {
			NK_GL_ERR("RecreateSurface : eglMakeCurrent failed (0x%x)\n", (int)eglGetError());
			eglDestroySurface(dpy, newSurf);
			return false;
		}
		mEglSurface = newSurf;
		mEglNativeWindow = newWin;
		mEglSurfaceGeneration = requestedGen;
		// Taille de la nouvelle surface -> swapchain virtuelle.
		EGLint sw = 0, sh = 0;
		eglQuerySurface(dpy, newSurf, EGL_WIDTH, &sw);
		eglQuerySurface(dpy, newSurf, EGL_HEIGHT, &sh);
		if (sw > 0 && sh > 0 && ((uint32)sw != mWidth || (uint32)sh != mHeight))
			OnResize((uint32)sw, (uint32)sh);
		logger.Infof("[NkRHI_GL][ES] RecreateSurface OK (%dx%d)\n", (int)sw, (int)sh);
		return true;
	}
#endif

	NkFenceHandle NkOpenGLDevice::CreateFence(bool signaled) {
		threading::NkScopedLockMutex lock(mMutex);
		GLFenceObj f;
		f.signaled = signaled;
		if (signaled)
			f.sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
		uint64 hid = NextId();
		mFences[hid] = f;
		NkFenceHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyFence(NkFenceHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLFenceObj *fenceObj = mFences.Find(h.id);
		if (!fenceObj)
			return;
		if (fenceObj->sync)
			glDeleteSync(fenceObj->sync);
		mFences.Erase(h.id);
		h.id = 0;
	}

	bool NkOpenGLDevice::WaitFence(NkFenceHandle f, uint64 timeoutNs) {
		GLFenceObj *fenceObj = mFences.Find(f.id);
		if (!fenceObj)
			return false;
		if (!fenceObj->sync)
			return true;
		GLenum r = glClientWaitSync(fenceObj->sync, GL_SYNC_FLUSH_COMMANDS_BIT, (GLuint64)timeoutNs);
		if (r == GL_ALREADY_SIGNALED || r == GL_CONDITION_SATISFIED) {
			fenceObj->signaled = true;
			return true;
		}
		return false;
	}

	bool NkOpenGLDevice::IsFenceSignaled(NkFenceHandle f) {
		GLFenceObj *fenceObj = mFences.Find(f.id);
		if (!fenceObj)
			return false;
		if (!fenceObj->sync)
			return fenceObj->signaled;
		GLint v = 0;
		GLsizei l = 0;
		glGetSynciv(fenceObj->sync, GL_SYNC_STATUS, sizeof(v), &l, &v);
		return v == GL_SIGNALED;
	}

	void NkOpenGLDevice::ResetFence(NkFenceHandle f) {
		GLFenceObj *fenceObj = mFences.Find(f.id);
		if (!fenceObj)
			return;
		if (fenceObj->sync) {
			glDeleteSync(fenceObj->sync);
			fenceObj->sync = nullptr;
		}
		fenceObj->signaled = false;
	}

	void NkOpenGLDevice::WaitIdle() {
		glFinish();
	}

	// =============================================================================
	// Frame
	// =============================================================================
	bool NkOpenGLDevice::BeginFrame(NkFrameContext &frame) {
		frame.frameIndex = mFrameIndex;
		frame.frameNumber = mFrameNumber;
		// Réglage GLOBAL d'espace colorimétrique (cf. NkContextDesc::srgbSwapchain) :
		// GL_FRAMEBUFFER_SRGB encode gamma à l'écriture du framebuffer par défaut. On le
		// pose chaque frame (idempotent, contexte courant garanti) pour rester cohérent
		// avec VK/DX : false = UNORM (affichage direct), true = sRGB (encode auto).
		// Garde de CAPACITE (2026-09-04) : sans interrupteur (ES/WebGL2), ne pas poser
		// la question -- glDisable(0x8DB9) levait GL_INVALID_ENUM a chaque image sur Web.
		if (mHasFramebufferSrgbControl) {
			if (NkSwapchainFormatIsSrgb(mInit.context.swapchainFormat))
				glEnable(GL_FRAMEBUFFER_SRGB);
			else
				glDisable(GL_FRAMEBUFFER_SRGB);
		}
		return true;
	}

	void NkOpenGLDevice::EndFrame(NkFrameContext &) {
		mFrameIndex = (mFrameIndex + 1) % MAX_FRAMES;
		++mFrameNumber;
	}

	void NkOpenGLDevice::OnResize(uint32 w, uint32 h) {
		if (w == 0 || h == 0)
			return;
		mWidth = w;
		mHeight = h;
		// Mettre à jour le FBO swapchain virtuel
		GLFBO *fbo = mFramebuffers.Find(mSwapchainFB.id);
		if (fbo) {
			fbo->w = w;
			fbo->h = h;
		}
#if defined(NKENTSEU_PLATFORM_MACOS)
		// NSOpenGL ne suit pas seul la taille de sa vue : [contexte update].
		NkGLAppleUpdate(mNsglContexte);
#endif
		if (mInit.resizeCallback) {
			mInit.resizeCallback(w, h);
		}
	}

