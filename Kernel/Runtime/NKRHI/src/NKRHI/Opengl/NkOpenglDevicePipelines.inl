/**
 * @file NkOpenglDevicePipelines.inl
 * @brief Les pipelines du périphérique OpenGL : pipelines graphiques et de calcul (dont le pendant Web de
 *        glBindVertexBuffer), passes de rendu, framebuffers, dispositions et jeux de descripteurs.
 * @note Morceau de NkOpenglDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu :
 *       il se sert des fonctions internes (static) du fichier ; il ne se compile pas seul et ne s'inclut nulle
 *       part ailleurs. Les déclarations restent dans NkOpenglDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Pipelines
	// =============================================================================
	NkPipelineHandle NkOpenGLDevice::CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		GLShader *shader = mShaders.Find(d.shader.id);
		if (!shader)
			return {};

		GLPipeline p;
		p.program = shader->program;
		p.vertexLayout = d.vertexLayout;
		p.gfxDesc = d;
		p.isCompute = false;

		// Créer le VAO correspondant au vertex layout
#if defined(NK_OPENGL_ES)
		glGenVertexArrays(1, &p.vao);
		glBindVertexArray(p.vao);
#else
		glCreateVertexArrays(1, &p.vao);
#endif
		// NkUnorderedMap<uint32, uint32> bindingStride;
		// for (const auto& b : d.vertexLayout.bindings) {
		//     bindingStride[b.binding] = b.stride;
		// }

		for (uint32 i = 0; i < d.vertexLayout.attributes.Size(); i++) {
			auto &a = d.vertexLayout.attributes[i];
			auto &b = d.vertexLayout.bindings[a.binding];
			// uint32 stride = bindingStride[a.binding]; // Stride du binding associé
			uint32 stride = b.stride; // Stride du binding associé
#if defined(NK_OPENGL_ES)
			glEnableVertexAttribArray(a.location);
#else
			glEnableVertexArrayAttrib(p.vao, a.location);
#endif
			GLint compCount = 3;
			GLenum compType = GL_FLOAT;
			GLboolean norm = GL_FALSE;
			bool isInteger = false;
			switch (a.format) {
				case NkVertexFormat::NK_GPUFormat_R32_Uint:
					compCount = 1;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Uint:
					compCount = 2;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Uint:
					compCount = 4;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_R32_Sint:
					compCount = 1;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Sint:
					compCount = 2;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Sint:
					compCount = 4;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_R32_Float:
					compCount = 1;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Float:
					compCount = 2;
					break;
				case NkVertexFormat::NK_GPUFormat_RGB32_Float:
					compCount = 3;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Float:
					compCount = 4;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA8_Unorm:
				case NkVertexFormat::NK_GPUFormat_R8G8B8A8_Unorm_Packed:
					compCount = 4;
					compType = GL_UNSIGNED_BYTE;
					norm = GL_TRUE;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA8_Snorm:
					compCount = 4;
					compType = GL_BYTE;
					norm = GL_TRUE;
					break;
				case NkVertexFormat::NK_GPUFormat_A2B10G10R10_Unorm:
					compCount = 4;
					compType = GL_UNSIGNED_INT_2_10_10_10_REV;
					norm = GL_TRUE;
					break;
				default:
					break;
			}
				// IMPORTANT (ES) : glVertexAttribPointer/IPointer classiques exigent un
				// buffer DEJA lie sur GL_ARRAY_BUFFER au moment de l'appel — hors, ici,
				// à la création du pipeline, AUCUN vertex buffer n'est encore lié (il ne
				// l'est que plus tard, par tirage, via glBindVertexBuffer). Les appeler
				// ici capturait `offset` comme un POINTEUR CPU brut invalide dans le VAO
				// -> GL_INVALID_OPERATION (0x502) puis crash au premier draw. On utilise
				// donc le modele "vertex attrib binding" (ES 3.1+, disponible : nos
				// contextes ES sont créés en 3.2) : Format = géométrie de l'attribut
				// SEULE (sans buffer), Binding = association attribut<->binding index,
				// et c'est glBindVertexBuffer (déjà correct, cf. NkOpenglCommandBuffer)
				// qui fournit le buffer réel à chaque tirage. Exactement le pendant non-DSA
				// du chemin desktop (glVertexArrayAttribFormat/Binding) juste en-dessous.
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// WebGL2 = ES 3.0 : le modele "vertex attrib binding" (glVertexAttribFormat/
			// Binding/BindingDivisor, ES 3.1+) N'EXISTE PAS — les pointeurs glad sont
			// NULS ("GLAD: ERROR glVertexAttribFormat is NULL!" puis RuntimeError:
			// null function, constate sous Chrome headless). Sur Web, le format des
			// attributs est donc applique AU MOMENT DU BIND du vertex buffer, via
			// glVertexAttrib(I)Pointer classiques + glVertexAttribDivisor (tous ES 3.0),
			// dans NkOpenglWebBindVertexBuffer (appelee par GL_BindVertexBuffer).
			// Ici on a seulement active l'attribut dans le VAO du pipeline.
			(void)compCount;
			(void)compType;
			(void)norm;
			(void)isInteger;
		}
#else
			if (isInteger) {
#if defined(NK_OPENGL_ES)
				glVertexAttribIFormat(a.location, compCount, compType, (GLuint)a.offset);
#else
				glVertexArrayAttribIFormat(p.vao, a.location, compCount, compType, (GLuint)a.offset);
#endif
			} else {
#if defined(NK_OPENGL_ES)
				glVertexAttribFormat(a.location, compCount, compType, norm, (GLuint)a.offset);
#else
				glVertexArrayAttribFormat(p.vao, a.location, compCount, compType, norm, (GLuint)a.offset);
#endif
			}
#if defined(NK_OPENGL_ES)
			glVertexAttribBinding(a.location, a.binding);
#else
			glVertexArrayAttribBinding(p.vao, a.location, a.binding);
#endif
		}
		for (uint32 i = 0; i < d.vertexLayout.bindings.Size(); i++) {
			auto &b = d.vertexLayout.bindings[i];
			if (b.perInstance) {
#if defined(NK_OPENGL_ES)
				glVertexBindingDivisor(b.binding, 1);
#else
				glVertexArrayBindingDivisor(p.vao, b.binding, 1);
#endif
			}
		}
#endif // NKENTSEU_PLATFORM_EMSCRIPTEN
#if defined(NK_OPENGL_ES)
		glBindVertexArray(0);
#endif

		uint64 hid = NextId();
		mPipelines[hid] = p;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
	// =============================================================================
	// WebGL2 : application du vertex layout au bind du buffer (ES 3.0 pur)
	// =============================================================================
	// Pendant Web de glBindVertexBuffer : WebGL2 n'a pas le modele attrib-binding
	// (ES 3.1). On applique donc, pour chaque attribut du binding, le pointeur
	// classique (buffer ARRAY_BUFFER lie + glVertexAttrib(I)Pointer + divisor).
	// Le VAO du pipeline courant est deja lie (GL_BindPipeline) : l'etat est
	// capture dedans, comme sur les autres chemins.
	void NkOpenglWebBindVertexBuffer(NkOpenGLDevice *dev, uint64 pipelineId, uint32 binding, GLuint bufId, GLintptr off,
									 GLsizei stride) {
		auto *pipeline = dev->mPipelines.Find(pipelineId);
		if (!pipeline)
			return;
		const NkVertexLayout &vl = pipeline->vertexLayout;
		bool perInstance = false;
		for (uint32 i = 0; i < vl.bindings.Size(); ++i) {
			if (vl.bindings[i].binding == binding) {
				perInstance = vl.bindings[i].perInstance;
				break;
			}
		}
		// NKTEMP-DIAG : a retirer (instrumentation classes de buffers WebGL2)
		if (NkWebDiagEnabled())
			fprintf(stderr, "[WebDiag] BindVB gl=%u binding=%u\n", bufId, binding);
		glBindBuffer(GL_ARRAY_BUFFER, bufId);
		for (uint32 i = 0; i < vl.attributes.Size(); ++i) {
			const auto &a = vl.attributes[i];
			if (a.binding != binding)
				continue;
			GLint compCount = 3;
			GLenum compType = GL_FLOAT;
			GLboolean norm = GL_FALSE;
			bool isInteger = false;
			switch (a.format) { // meme decodage que CreateGraphicsPipeline
				case NkVertexFormat::NK_GPUFormat_R32_Uint:
					compCount = 1;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Uint:
					compCount = 2;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Uint:
					compCount = 4;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_R32_Sint:
					compCount = 1;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Sint:
					compCount = 2;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Sint:
					compCount = 4;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_R32_Float:
					compCount = 1;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Float:
					compCount = 2;
					break;
				case NkVertexFormat::NK_GPUFormat_RGB32_Float:
					compCount = 3;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Float:
					compCount = 4;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA8_Unorm:
				case NkVertexFormat::NK_GPUFormat_R8G8B8A8_Unorm_Packed:
					compCount = 4;
					compType = GL_UNSIGNED_BYTE;
					norm = GL_TRUE;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA8_Snorm:
					compCount = 4;
					compType = GL_BYTE;
					norm = GL_TRUE;
					break;
				case NkVertexFormat::NK_GPUFormat_A2B10G10R10_Unorm:
					compCount = 4;
					compType = GL_UNSIGNED_INT_2_10_10_10_REV;
					norm = GL_TRUE;
					break;
				default:
					break;
			}
			const void *ptr = (const void *)(size_t)((uint64)off + (uint64)a.offset);
			if (isInteger)
				glVertexAttribIPointer(a.location, compCount, compType, stride, ptr);
			else
				glVertexAttribPointer(a.location, compCount, compType, norm, stride, ptr);
			// divisor par ATTRIBUT en ES 3.0 (le divisor par binding est ES 3.1)
			glVertexAttribDivisor(a.location, perInstance ? 1u : 0u);
			glEnableVertexAttribArray(a.location);
		}
	}
#endif // NKENTSEU_PLATFORM_EMSCRIPTEN

	NkPipelineHandle NkOpenGLDevice::CreateComputePipeline(const NkComputePipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		GLShader *shader = mShaders.Find(d.shader.id);
		if (!shader)
			return {};

		GLPipeline p;
		p.program = shader->program;
		p.compDesc = d;
		p.isCompute = true;

		uint64 hid = NextId();
		mPipelines[hid] = p;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyPipeline(NkPipelineHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLPipeline *pipeline = mPipelines.Find(h.id);
		if (!pipeline)
			return;
		if (pipeline->vao)
			glDeleteVertexArrays(1, &pipeline->vao);
		mPipelines.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Render Passes & Framebuffers
	// =============================================================================
	NkRenderPassHandle NkOpenGLDevice::CreateRenderPass(const NkRenderPassDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mRenderPasses[hid] = d;
		NkRenderPassHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyRenderPass(NkRenderPassHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mRenderPasses.Erase(h.id);
		h.id = 0;
	}

	NkFramebufferHandle NkOpenGLDevice::CreateFramebuffer(const NkFramebufferDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		GLuint fbo = 0;
#if defined(NK_OPENGL_ES)
		glGenFramebuffers(1, &fbo);
		glBindFramebuffer(GL_FRAMEBUFFER, fbo);
#else
		glCreateFramebuffers(1, &fbo);
#endif

		for (uint32 i = 0; i < d.colorAttachments.Size(); i++) {
			GLTexture *texture = mTextures.Find(d.colorAttachments[i].id);
			if (texture) {
#if defined(NK_OPENGL_ES)
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, texture->target, texture->id, 0);
#else
				glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0 + i, texture->id, 0);
#endif
			}
		}
		if (d.depthAttachment.IsValid()) {
			GLTexture *texture = mTextures.Find(d.depthAttachment.id);
			if (texture) {
				const NkTextureDesc &desc = texture->desc;
				GLenum att = NkFormatHasStencil(desc.format) ? GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT;
#if defined(NK_OPENGL_ES)
				glFramebufferTexture2D(GL_FRAMEBUFFER, att, texture->target, texture->id, 0);
#else
				glNamedFramebufferTexture(fbo, att, texture->id, 0);
#endif
			}
		}

		// MRT : configurer les draw buffers pour TOUTES les cibles couleur.
		// Le defaut GL d'un FBO = GL_COLOR_ATTACHMENT0 SEUL -> sans cet appel,
		// les sorties fragment 1..N-1 (G-buffer deferred) etaient JETEES.
		if (d.colorAttachments.Size() > 1) {
			GLenum bufs[8];
			uint32 n = (uint32)d.colorAttachments.Size();
			if (n > 8)
				n = 8;
			for (uint32 i = 0; i < n; i++)
				bufs[i] = GL_COLOR_ATTACHMENT0 + i;
#if defined(NK_OPENGL_ES)
			glDrawBuffers((GLsizei)n, bufs); // FBO deja binde ci-dessus en ES
#else
			glNamedFramebufferDrawBuffers(fbo, (GLsizei)n, bufs);
#endif
		}

		// FBO depth-only (sans color attachment) : il faut explicitement dire que
		// ni le draw ni le read buffer ne sont color, sinon GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER.
		if (d.colorAttachments.Empty() && d.depthAttachment.IsValid()) {
#if defined(NK_OPENGL_ES)
			GLenum none = GL_NONE;
			glDrawBuffers(1, &none);
			glReadBuffer(GL_NONE);
#else
			glNamedFramebufferDrawBuffer(fbo, GL_NONE);
			glNamedFramebufferReadBuffer(fbo, GL_NONE);
#endif
		}

#if defined(NK_OPENGL_ES)
		GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
#else
		GLenum status = glCheckNamedFramebufferStatus(fbo, GL_FRAMEBUFFER);
#endif
		if (status != GL_FRAMEBUFFER_COMPLETE) {
			// Un FBO ne peut se creer que sur le thread qui detient le contexte.
			// Sans contexte courant, TOUS les appels GL sont des no-op silencieux
			// et le status renvoye ne veut rien dire : on le dit explicitement,
			// sinon on cherche un probleme d'attachement qui n'existe pas.
			//
			// Garde de CAPACITE (NK_EGL_AVAILABLE), PAS de dialecte (NK_OPENGL_ES) :
			// cf. la definition du macro en tete de fichier. Cette ligne a bloque le
			// build Web entier le 2026-09-02.
#if defined(NK_EGL_AVAILABLE)
			NK_GL_ERR("Framebuffer incomplete: 0x%X (ctx courant=%p, thread=%lu)\n", (unsigned)status,
					  (void *)eglGetCurrentContext(), (unsigned long)pthread_self());
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// DOUBLURE, pas trou : le Web n'a pas EGL mais expose EXACTEMENT le meme
			// renseignement -- le contexte courant. Le diagnostic garde donc sa valeur
			// la ou il servait le plus. (Meme appel qu'a la l. ~1507 de ce fichier.)
			NK_GL_ERR("Framebuffer incomplete: 0x%X (ctx WebGL courant=%d)\n", (unsigned)status,
					  (int)emscripten_webgl_get_current_context());
#else
				NK_GL_ERR("Framebuffer incomplete: 0x%X\n", (unsigned)status);
#endif
		}

#if !defined(NK_OPENGL_ES)
		// Cf. commentaire de CreateBuffer : diagnostic seul, désactivé sur ES.
		if (d.debugName)
			glObjectLabel(GL_FRAMEBUFFER, fbo, -1, d.debugName);
#endif

		uint64 hid = NextId();
		mFramebuffers[hid] = {fbo, d.width, d.height};
		NkFramebufferHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyFramebuffer(NkFramebufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLFBO *fbo = mFramebuffers.Find(h.id);
		if (!fbo)
			return;
		if (fbo->id != 0)
			glDeleteFramebuffers(1, &fbo->id);
		mFramebuffers.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Descriptor Sets (émulation GL)
	// =============================================================================
	NkDescSetHandle NkOpenGLDevice::CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mDescLayouts[hid] = {d};
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyDescriptorSetLayout(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mDescLayouts.Erase(h.id);
		h.id = 0;
	}

	NkDescSetHandle NkOpenGLDevice::AllocateDescriptorSet(NkDescSetHandle layoutHandle) {
		threading::NkScopedLockMutex lock(mMutex);
		GLDescSet ds;
		ds.layoutHandle = layoutHandle;
		uint64 hid = NextId();
		mDescSets[hid] = ds;
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::FreeDescriptorSet(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mDescSets.Erase(h.id);
		h.id = 0;
	}

	void NkOpenGLDevice::UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 n) {
		threading::NkScopedLockMutex lock(mMutex);
		for (uint32 i = 0; i < n; i++) {
			auto &w = writes[i];
			GLDescSet *set = mDescSets.Find(w.set.id);
			if (!set)
				continue;
			if (w.binding >= GLDescSet::kMaxBindings) // garde : jamais hors du tableau
				continue;
			auto &b = set->bindings[w.binding];
			b.type = w.type;
			if (w.buffer.IsValid()) {
				GLBuffer *buffer = mBuffers.Find(w.buffer.id);
				if (buffer) {
					b.bufferId = buffer->id;
					b.bufferOffset = w.bufferOffset;
					b.bufferRange = w.bufferRange;
					b.bufferSize = buffer->size;
				}
			}
			if (w.texture.IsValid()) {
				GLTexture *texture = mTextures.Find(w.texture.id);
				if (texture) {
					b.textureId = texture->id;
					b.textureTarget = texture->target;
				}
			}
			if (w.sampler.IsValid()) {
				GLSampler *sampler = mSamplers.Find(w.sampler.id);
				if (sampler) {
					b.samplerId = sampler->id;
					b.samplerState = *sampler;
				}
			}
		}
	}

	void NkOpenGLDevice::ApplyDescriptors(const GLDescSet &ds) {
		GLDescSetLayout *layoutObj = mDescLayouts.Find(ds.layoutHandle.id);
		if (!layoutObj)
			return;
		const NkDescriptorSetLayoutDesc &layout = layoutObj->desc;
		for (uint32 i = 0; i < layout.bindings.Size(); i++) {
			auto &lb = layout.bindings[i];
			if (lb.binding >= GLDescSet::kMaxBindings) // garde : jamais hors du tableau
				continue;
			auto &b = ds.bindings[lb.binding];
			switch (b.type) {
				case NkDescriptorType::NK_DescriptorType_Uniform_Buffer:
				case NkDescriptorType::NK_DescriptorType_Uniform_Buffer_Dynamic:
					if (b.bufferId) {
						// glBindBufferRange EXIGE offset+size <= taille du buffer : sinon
						// GL_INVALID_VALUE, le binding n'est PAS etabli et, sur les pilotes
						// GLES emules (goldfish/MEmu), l'etat de presentation est corrompu
						// -> ecran noir sans erreur remontee. L'ancien defaut 65536 quand
						// bufferRange==0 depassait quasi toujours la taille reelle de l'UBO.
						uint64 range = b.bufferRange;
						const uint64 avail = (b.bufferSize > b.bufferOffset) ? (b.bufferSize - b.bufferOffset) : 0;
						if (range == 0 || (avail > 0 && range > avail))
							range = avail;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
						// WebGL2 : les points de binding UBO sont BORNES par
						// GL_MAX_UNIFORM_BUFFER_BINDINGS (24 seulement sur SwiftShader,
						// le minimum spec). Le NkMaterialCollection UBO vit au binding
						// 25 : glBindBufferRange leve alors INVALID_VALUE ("index out
						// of range", constate 200+ fois/run, gl=30 range=1024) SANS
						// etablir le binding. Aucun shader de la scene 3D ne lit ce
						// bloc — on SAUTE le bind hors limite au lieu de spammer la
						// console (un remap complet programme+range serait requis le
						// jour ou un shader Web lira un bloc au-dela de la limite).
						{
							static GLint sMaxUboBindings = 0;
							if (sMaxUboBindings == 0)
								glGetIntegerv(GL_MAX_UNIFORM_BUFFER_BINDINGS, &sMaxUboBindings);
							if (sMaxUboBindings > 0 && (GLint)lb.binding >= sMaxUboBindings)
								break;
						}
#endif
						if (range > 0)
							glBindBufferRange(GL_UNIFORM_BUFFER, lb.binding, b.bufferId, (GLintptr)b.bufferOffset,
											  (GLsizeiptr)range);
						else
							glBindBufferBase(GL_UNIFORM_BUFFER, lb.binding, b.bufferId);
					}
					break;
				case NkDescriptorType::NK_DescriptorType_Storage_Buffer:
				case NkDescriptorType::NK_DescriptorType_Storage_Buffer_Dynamic:
					if (b.bufferId)
						glBindBufferBase(GL_SHADER_STORAGE_BUFFER, lb.binding, b.bufferId);
					break;
				case NkDescriptorType::NK_DescriptorType_Sampled_Texture:
				case NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler:
					if (b.textureId) {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
						// Unite remappee sous MAX_TEXTURE_IMAGE_UNITS=16 — MEME table
						// que le glUniform1i du link (NkWebRemapTexUnit), sinon la
						// texture serait liee sur une unite que le shader ne lit pas.
						glActiveTexture(GL_TEXTURE0 + NkWebRemapTexUnit(lb.binding));
						glBindTexture(b.textureTarget ? b.textureTarget : GL_TEXTURE_2D, b.textureId);
#elif defined(NK_OPENGL_ES)
						glActiveTexture(GL_TEXTURE0 + lb.binding);
						glBindTexture(b.textureTarget ? b.textureTarget : GL_TEXTURE_2D, b.textureId);
#else
							glBindTextureUnit(lb.binding, b.textureId);
#endif
					}
					if (b.samplerId) {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
						// WebGL2 : les objets sampler sont CORE et fiables (le bug
						// glBindSampler ne concernait que le driver GLES emule de
						// MEmu, cf. repli Android ci-dessous). Ils sont meme
						// INDISPENSABLES ici : ANGLE valide au draw que toute texture
						// depth lue par un sampler2DShadow a COMPARE_MODE actif
						// (INVALID_OPERATION NATIF sinon, sans message console — le
						// draw PBR echouait ainsi en boucle, prog PBR + fbo offscreen,
						// isole au post-callback glad). Le repli glTexParameteri ne
						// peut pas exprimer "compare ON via tShadowAtlas et OFF via
						// tShadowAtlasRaw" sur la MEME texture ; l'objet sampler (etat
						// par UNITE) si. Unite remappee comme le glActiveTexture
						// ci-dessus.
						glBindSampler(NkWebRemapTexUnit(lb.binding), b.samplerId);
#elif defined(NK_OPENGL_ES)
						// PAS de glBindSampler sur OpenGL ES : sur les pilotes GLES emules
						// (MEmu/goldfish), lier un objet sampler corrompt la presentation —
						// le rendu continue sans la moindre erreur GL, eglSwapBuffers renvoie
						// ok=1, mais le compositeur n'affiche plus que du NOIR (cause isolee
						// par bisection de commandes, cf. rapport). On applique donc l'etat
						// du sampler directement sur la texture liee, ce qui est le repli
						// classique GLES2 et donne le meme resultat visuel.
						const GLenum tgt = b.textureTarget ? b.textureTarget : GL_TEXTURE_2D;
						const GLSampler &sst = b.samplerState;
						glTexParameteri(tgt, GL_TEXTURE_MAG_FILTER, sst.magFilter);
						glTexParameteri(tgt, GL_TEXTURE_MIN_FILTER, sst.minFilter);
						glTexParameteri(tgt, GL_TEXTURE_WRAP_S, sst.wrapS);
						glTexParameteri(tgt, GL_TEXTURE_WRAP_T, sst.wrapT);
						glTexParameteri(tgt, GL_TEXTURE_WRAP_R, sst.wrapR);
						glTexParameterf(tgt, GL_TEXTURE_MIN_LOD, sst.minLod);
						glTexParameterf(tgt, GL_TEXTURE_MAX_LOD, sst.maxLod);
						if (sst.maxAnisotropy > 1.f && NkGLHasAnisotropicFilter())
							glTexParameterf(tgt, GL_TEXTURE_MAX_ANISOTROPY, sst.maxAnisotropy);
						glTexParameteri(tgt, GL_TEXTURE_COMPARE_MODE,
										sst.compareEnable ? GL_COMPARE_REF_TO_TEXTURE : GL_NONE);
						if (sst.compareEnable)
							glTexParameteri(tgt, GL_TEXTURE_COMPARE_FUNC, sst.compareFunc);
#else
							glBindSampler(lb.binding, b.samplerId);
#endif
					}
					break;
				case NkDescriptorType::NK_DescriptorType_Storage_Texture:
					if (b.textureId)
						glBindImageTexture(lb.binding, b.textureId, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA32F);
					break;
				default:
					break;
			}
		}
	}

