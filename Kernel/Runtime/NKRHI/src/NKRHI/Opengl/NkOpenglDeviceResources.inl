/**
 * @file NkOpenglDeviceResources.inl
 * @brief Les ressources du périphérique OpenGL : tampons (création, écriture, lecture, projection), textures
 *        (création, écriture, régions, mipmaps, filtrage anisotrope) et échantillonneurs.
 * @note Morceau de NkOpenglDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu :
 *       il se sert des fonctions internes (static) du fichier ; il ne se compile pas seul et ne s'inclut nulle
 *       part ailleurs. Les déclarations restent dans NkOpenglDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Buffers
	// =============================================================================
	NkBufferHandle NkOpenGLDevice::CreateBuffer(const NkBufferDesc &desc) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		NkGlPomperChargement("gl : creation d'un tampon"); // (25/12/2026) voir NkGlPomperChargement
#endif
		if (desc.sizeBytes == 0)
			return {};
		threading::NkScopedLockMutex lock(mMutex);

		GLuint id = 0;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : le PREMIER bind non-COPY fige la "classe" du buffer (index vs
		// autre) et tout bind ulterieur d'une autre classe est un INVALID_OPERATION
		// ("buffers bound to non ELEMENT_ARRAY_BUFFER targets can not be bound...",
		// constate — nos descs ont souvent type=NK_BufferType_Index mais bindFlags=NONE).
		// COPY_READ/COPY_WRITE sont EXEMPTES : upload initial via COPY_WRITE, la
		// classe sera fixee par le premier bind reel (ARRAY / ELEMENT_ARRAY / UBO).
		glGenBuffers(1, &id);
		GLenum usage = ToGLBufferUsage(desc.usage, desc.bindFlags);
		const bool isIndex = desc.type == NkBufferType::NK_BufferType_Index ||
							 NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Index_Buffer);
		if (isIndex) {
			// Buffer d'INDEX : la classe "element" doit etre fixee ICI, des la
			// creation. Constate en boucle de rendu : le tout PREMIER
			// glBindBuffer(GL_ELEMENT_ARRAY_BUFFER) echouait deja en
			// INVALID_OPERATION ("buffers bound to non ELEMENT_ARRAY_BUFFER
			// targets...") -> un chemin intermediaire classait le buffer "other"
			// avant son premier bind index, et TOUS les draws indexes etaient
			// alors rejetes (scene invisible). En le liant une fois sur
			// ELEMENT_ARRAY_BUFFER a la creation, la classe est correcte et tout
			// bind fautif ulterieur devient bruyant au lieu de casser les draws.
			// PRECAUTION VAO : ELEMENT_ARRAY_BUFFER est un etat DU VAO courant —
			// on passe par le VAO 0 (defaut, jamais utilise par nos pipelines)
			// pour ne pas ecraser l'IBO d'un pipeline deja cree.
			GLint prevVAO = 0;
			glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVAO);
			glBindVertexArray(0);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)desc.sizeBytes, desc.initialData, usage);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
			glBindVertexArray((GLuint)prevVAO);
		} else {
			glBindBuffer(GL_COPY_WRITE_BUFFER, id);
			glBufferData(GL_COPY_WRITE_BUFFER, (GLsizeiptr)desc.sizeBytes, desc.initialData, usage);
			glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
		}
#elif defined(NK_OPENGL_ES)
		glGenBuffers(1, &id);
		GLenum target =
			(NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Uniform_Buffer))	? GL_UNIFORM_BUFFER
			: (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Storage_Buffer)) ? GL_SHADER_STORAGE_BUFFER
			: (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Vertex_Buffer))	? GL_ARRAY_BUFFER
			: (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Index_Buffer))	? GL_ELEMENT_ARRAY_BUFFER
																					: GL_COPY_READ_BUFFER; // fallback
		glBindBuffer(target, id);
		GLenum usage = ToGLBufferUsage(desc.usage, desc.bindFlags);
		glBufferData(target, (GLsizeiptr)desc.sizeBytes, desc.initialData, usage);
		glBindBuffer(target, 0);
#else
		glCreateBuffers(1, &id);
		GLenum usage = ToGLBufferUsage(desc.usage, desc.bindFlags);
		glNamedBufferData(id, (GLsizeiptr)desc.sizeBytes, desc.initialData, usage);
#endif

#if !defined(NK_OPENGL_ES)
		// Purement diagnostique (RenderDoc/débogueur) : sans impact voulu sur le
		// rendu. GL_KHR_debug est core en ES 3.2, mais certains pilotes ES émulés
		// (observé : goldfish/Adreno virtualisé) ne l'implémentent pas vraiment et
		// répondent "called unimplemented OpenGL ES API" — désactivé sur mobile/ES
		// par précaution (même choix que NKCanvas, qui n'utilise pas cette API).
		if (desc.debugName) {
			glObjectLabel(GL_BUFFER, id, -1, desc.debugName);
		}
#endif

		uint64 hid = NextId();
		mBuffers[hid] = {id, desc.sizeBytes, desc.usage, desc.bindFlags};

		NkBufferHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyBuffer(NkBufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLBuffer *buffer = mBuffers.Find(h.id);
		if (!buffer)
			return;
		glDeleteBuffers(1, &buffer->id);
		mBuffers.Erase(h.id);
		h.id = 0;
	}

	bool NkOpenGLDevice::WriteBuffer(NkBufferHandle buf, const void *data, uint64 size, uint64 offset) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		NkGlPomperChargement("gl : ecriture d'un tampon"); // (25/12/2026) avant le verrou du peripherique
#endif
		threading::NkScopedLockMutex lock(mMutex);
		GLBuffer *buffer = mBuffers.Find(buf.id);
		if (!buffer || !data)
			return false;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : cible NEUTRE (ne fige pas la classe du buffer, cf. CreateBuffer).
		glBindBuffer(GL_COPY_WRITE_BUFFER, buffer->id);
		glBufferSubData(GL_COPY_WRITE_BUFFER, (GLintptr)offset, (GLsizeiptr)size, data);
		glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
#elif defined(NK_OPENGL_ES)
		GLenum target = (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Uniform_Buffer))	  ? GL_UNIFORM_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Storage_Buffer)) ? GL_SHADER_STORAGE_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Vertex_Buffer))  ? GL_ARRAY_BUFFER
																							  : GL_ELEMENT_ARRAY_BUFFER;
		glBindBuffer(target, buffer->id);
		glBufferSubData(target, (GLintptr)offset, (GLsizeiptr)size, data);
		glBindBuffer(target, 0);
#else
		glNamedBufferSubData(buffer->id, (GLintptr)offset, (GLsizeiptr)size, data);
#endif
		return true;
	}

	bool NkOpenGLDevice::WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 size, uint64 offset) {
		threading::NkScopedLockMutex lock(mMutex);
		GLBuffer *buffer = mBuffers.Find(buf.id);
		if (!buffer || !data)
			return false;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : cible neutre + pas de vrai map (emulation Emscripten) — un
		// simple glBufferSubData est equivalent et evite la classe de cible.
		glBindBuffer(GL_COPY_WRITE_BUFFER, buffer->id);
		glBufferSubData(GL_COPY_WRITE_BUFFER, (GLintptr)offset, (GLsizeiptr)size, data);
		glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
#elif defined(NK_OPENGL_ES)
		GLenum target = (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Uniform_Buffer))	  ? GL_UNIFORM_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Storage_Buffer)) ? GL_SHADER_STORAGE_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Vertex_Buffer))  ? GL_ARRAY_BUFFER
																							  : GL_ELEMENT_ARRAY_BUFFER;
		glBindBuffer(target, buffer->id);
		void *ptr = glMapBufferRange(target, (GLintptr)offset, (GLsizeiptr)size,
									 GL_MAP_WRITE_BIT | GL_MAP_UNSYNCHRONIZED_BIT | GL_MAP_INVALIDATE_RANGE_BIT);
		if (!ptr) {
			glBindBuffer(target, 0);
			return false;
		}
		memcpy(ptr, data, (size_t)size);
		glUnmapBuffer(target);
		glBindBuffer(target, 0);
#else
		void *ptr = glMapNamedBufferRange(buffer->id, (GLintptr)offset, (GLsizeiptr)size,
										  GL_MAP_WRITE_BIT | GL_MAP_UNSYNCHRONIZED_BIT | GL_MAP_INVALIDATE_RANGE_BIT);
		if (!ptr)
			return false;
		memcpy(ptr, data, (size_t)size);
		glUnmapNamedBuffer(buffer->id);
#endif
		return true;
	}

	bool NkOpenGLDevice::ReadBuffer(NkBufferHandle buf, void *out, uint64 size, uint64 offset) {
		threading::NkScopedLockMutex lock(mMutex);
		GLBuffer *buffer = mBuffers.Find(buf.id);
		if (!buffer)
			return false;

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : cible neutre (classe du buffer non figee, cf. CreateBuffer).
		glBindBuffer(GL_COPY_READ_BUFFER, buffer->id);
		void *ptr = glMapBufferRange(GL_COPY_READ_BUFFER, (GLintptr)offset, (GLsizeiptr)size, GL_MAP_READ_BIT);
		if (ptr) {
			memcpy(out, ptr, (size_t)size);
			glUnmapBuffer(GL_COPY_READ_BUFFER);
		}
		glBindBuffer(GL_COPY_READ_BUFFER, 0);
		return ptr != nullptr;
#elif defined(NK_OPENGL_ES)
		GLenum target = NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Uniform_Buffer)	? GL_UNIFORM_BUFFER
						: NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Storage_Buffer) ? GL_SHADER_STORAGE_BUFFER
						: NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Vertex_Buffer)	? GL_ARRAY_BUFFER
																							: GL_ELEMENT_ARRAY_BUFFER;
		glBindBuffer(target, buffer->id);
		void *ptr = glMapBufferRange(target, (GLintptr)offset, (GLsizeiptr)size, GL_MAP_READ_BIT);
		if (ptr) {
			memcpy(out, ptr, (size_t)size);
			glUnmapBuffer(target);
		}
		glBindBuffer(target, 0);
		return ptr != nullptr;
#else
		glGetNamedBufferSubData(buffer->id, (GLintptr)offset, (GLsizeiptr)size, out);
		return true;
#endif
	}

	NkMappedMemory NkOpenGLDevice::MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) {
		threading::NkScopedLockMutex lock(mMutex);
		GLBuffer *buffer = mBuffers.Find(buf.id);
		if (!buffer)
			return {};
		uint64 mapSz = sz > 0 ? sz : buffer->size - off;
		// Flags d'accès selon l'usage du buffer :
		//  - NK_ResourceUsage_Readback : lecture CPU (capture/readback) → GL_MAP_READ_BIT.
		//  - sinon        : écriture CPU → GL_MAP_WRITE_BIT.
		// PAS de PERSISTENT/COHERENT : nos buffers sont créés par
		// glNamedBufferData (storage MUTABLE) et ces flags exigent un storage
		// immutable (glBufferStorage) → GL_INVALID_OPERATION 1282 garanti
		// (c'était le bug : MapBuffer échouait pour TOUS les buffers GL).
		const GLbitfield access =
			(buffer->usage == NkResourceUsage::NK_ResourceUsage_Readback) ? GL_MAP_READ_BIT : GL_MAP_WRITE_BIT;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : cible neutre (map emule par Emscripten, upload au Unmap).
		glBindBuffer(GL_COPY_WRITE_BUFFER, buffer->id);
		void *ptr = glMapBufferRange(GL_COPY_WRITE_BUFFER, (GLintptr)off, (GLsizeiptr)mapSz, access);
		glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
		if (!ptr)
			return {};
		return {ptr, mapSz};
#elif defined(NK_OPENGL_ES)
		GLenum target = (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Uniform_Buffer))	  ? GL_UNIFORM_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Storage_Buffer)) ? GL_SHADER_STORAGE_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Vertex_Buffer))  ? GL_ARRAY_BUFFER
																							  : GL_ELEMENT_ARRAY_BUFFER;
		glBindBuffer(target, buffer->id);
		void *ptr = glMapBufferRange(target, (GLintptr)off, (GLsizeiptr)mapSz, access);
		glBindBuffer(target, 0);
		if (!ptr)
			return {};
		return {ptr, mapSz};
#else
		void *ptr = glMapNamedBufferRange(buffer->id, (GLintptr)off, (GLsizeiptr)mapSz, access);
		// Echec -> memoire NULLE, jamais un pointeur nul accompagne d'une TAILLE
		// non nulle : l'appelant y lirait une plage qu'il croit valide.
		if (!ptr)
			return {};
		return {ptr, mapSz};
#endif
	}

	void NkOpenGLDevice::UnmapBuffer(NkBufferHandle buf) {
		GLBuffer *buffer = mBuffers.Find(buf.id);
		if (buffer) {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// WebGL2 : meme cible neutre que MapBuffer (l'emulation Emscripten
			// flush l'ecriture au Unmap via glBufferSubData sur cette cible).
			glBindBuffer(GL_COPY_WRITE_BUFFER, buffer->id);
			glUnmapBuffer(GL_COPY_WRITE_BUFFER);
			glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
#elif defined(NK_OPENGL_ES)
			GLenum target =
				(NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Uniform_Buffer))	  ? GL_UNIFORM_BUFFER
				: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Storage_Buffer)) ? GL_SHADER_STORAGE_BUFFER
				: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Vertex_Buffer))  ? GL_ARRAY_BUFFER
																					  : GL_ELEMENT_ARRAY_BUFFER;
			glBindBuffer(target, buffer->id);
			glUnmapBuffer(target);
			glBindBuffer(target, 0);
#else
			glUnmapNamedBuffer(buffer->id);
#endif
		}
	}

	// =============================================================================
	// Textures
	// =============================================================================
	NkTextureHandle NkOpenGLDevice::CreateTexture(const NkTextureDesc &desc) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		NkGlPomperChargement("gl : creation d'une texture"); // (25/12/2026) avant le verrou du peripherique
#endif
		threading::NkScopedLockMutex lock(mMutex);
		GLuint id = 0;
		GLenum target = ToGLTextureTarget(desc.type, desc.samples);
#if defined(NK_OPENGL_ES)
		glGenTextures(1, &id);
		glBindTexture(target, id);
#else
		glCreateTextures(target, 1, &id);
#endif

		const uint32 maxDim = desc.width > desc.height ? desc.width : desc.height;
		uint32 mips = desc.mipLevels == 0 ? (uint32)(std::floor(std::log2((double)maxDim)) + 1) : desc.mipLevels;

		GLenum internal = ToGLInternalFormat(desc.format);

		switch (desc.type) {
			case NkTextureType::NK_TextureType_Tex_2D:
				if (desc.samples > NkSampleCount::NK_SampleCount_S1) {
#if defined(NK_OPENGL_ES)
					// OpenGL ES n'a pas de texture storage multisample, on utilise renderbuffer ou on ignore
					// Pour simplifier, on stocke comme texture normale
					glTexStorage2D(target, mips, internal, desc.width, desc.height);
#else
					glTextureStorage2DMultisample(id, (GLsizei)desc.samples, internal, desc.width, desc.height,
												  GL_TRUE);
#endif
				} else {
#if defined(NK_OPENGL_ES)
					glTexStorage2D(target, mips, internal, desc.width, desc.height);
#else
					glTextureStorage2D(id, mips, internal, desc.width, desc.height);
#endif
				}
				break;
			case NkTextureType::NK_TextureType_Tex_2D_Array:
#if defined(NK_OPENGL_ES)
				glTexStorage3D(target, mips, internal, desc.width, desc.height, desc.arrayLayers);
#else
				glTextureStorage3D(id, mips, internal, desc.width, desc.height, desc.arrayLayers);
#endif
				break;
			case NkTextureType::NK_TextureType_Cube:
#if defined(NK_OPENGL_ES)
				glTexStorage2D(target, mips, internal, desc.width, desc.height);
#else
				glTextureStorage2D(id, mips, internal, desc.width, desc.height);
#endif
				break;
			case NkTextureType::NK_TextureType_Cube_Array:
#if defined(NK_OPENGL_ES)
				glTexStorage3D(target, mips, internal, desc.width, desc.height, desc.arrayLayers);
#else
				glTextureStorage3D(id, mips, internal, desc.width, desc.height, desc.arrayLayers);
#endif
				break;
			case NkTextureType::NK_TextureType_Tex_3D:
#if defined(NK_OPENGL_ES)
				glTexStorage3D(target, mips, internal, desc.width, desc.height, desc.depth);
#else
				glTextureStorage3D(id, mips, internal, desc.width, desc.height, desc.depth);
#endif
				break;
			case NkTextureType::NK_TextureType_Tex_1D:
#if defined(NK_OPENGL_ES)
				// OpenGL ES ne supporte pas 1D textures
				NK_GL_ERR("1D textures not supported on OpenGL ES\n");
#else
				glTextureStorage1D(id, mips, internal, desc.width);
#endif
				break;
		}

		// Un format par blocs sans equivalent OpenGL a fait rendre 0 a
		// `ToGLInternalFormat` : refuser ICI, avant d'allouer, plutot que
		// d'envoyer des sous-blocs a une texture RGBA8.
		if (NkFormatIsBlockCompressed(desc.format) && internal == 0) {
			NK_GL_ERR("texture par blocs refusee : aucun format interne OpenGL pour l'enum %d\n", (int)desc.format);
			++gNkGlCompressedErrors;
			return {};
		}

		if (desc.initialData && NkFormatIsBlockCompressed(desc.format)) {
			// ⚠️ UN FORMAT PAR BLOCS NE PASSE PAS PAR `glTexSubImage`. Le pilote
			// y lirait les octets compresses comme des pixels bruts : aucune
			// erreur, une image fausse. C'est `glCompressedTexSubImage`, et il
			// veut la TAILLE EN OCTETS du niveau, pas un pas de ligne.
			const GLsizei size = (GLsizei)NkFormatImageSize(desc.format, desc.width, desc.height);
#if defined(NK_OPENGL_ES)
			glBindTexture(target, id);
			glCompressedTexSubImage2D(target, 0, 0, 0, desc.width, desc.height, internal, size, desc.initialData);
#else
			glCompressedTextureSubImage2D(id, 0, 0, 0, desc.width, desc.height, internal, size, desc.initialData);
#endif
			// 🔴 LU, PAS SUPPOSE. Un televersement compresse qui echoue ne rend
			// rien : la texture reste noire et le chiffre de chargement, lui,
			// s'ameliore. C'est exactement ce qui est arrive le 2026-09-05 —
			// 25 erreurs a l'ecran de Rodolf, aucune dans le journal.
			// Le verdict est compte par le post-callback de GLAD (voir
			// `NkGladPostCallback`) : un `glGetError()` ici rendrait toujours
			// GL_NO_ERROR, puisque GLAD vient de vider la file.
			// Pas de `glGenerateMipmap` ici : le materiel ne sait pas filtrer des
			// blocs compresses. Un actif compresse PORTE ses mips ; s'il n'en a
			// pas, il n'en aura pas.
			if (mips > 1)
				NK_GL_ERR("mips demandes sur un format par blocs : ils doivent etre CUITS, le GPU ne peut pas les "
						  "generer\n");
		} else if (desc.initialData) {
			GLenum base = ToGLBaseFormat(desc.format), type2 = ToGLType(desc.format);
			uint32 rp = desc.rowPitch > 0 ? desc.rowPitch : NkFormatRowPitch(desc.format, desc.width);
			const uint32 bpp = NkFormatBytesPerPixel(desc.format);
			glPixelStorei(GL_UNPACK_ROW_LENGTH, rp / (bpp > 0 ? bpp : 1u));
#if defined(NK_OPENGL_ES)
			glTexSubImage2D(target, 0, 0, 0, desc.width, desc.height, base, type2, desc.initialData);
#else
			glTextureSubImage2D(id, 0, 0, 0, desc.width, desc.height, base, type2, desc.initialData);
#endif
			glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
			if (mips > 1) {
#if defined(NK_OPENGL_ES)
				glGenerateMipmap(target);
#else
				glGenerateTextureMipmap(id);
#endif
			}
		}

#if defined(NK_OPENGL_ES)
		glBindTexture(target, 0);
#endif

#if !defined(NK_OPENGL_ES)
		// Cf. commentaire de CreateBuffer : diagnostic seul, désactivé sur ES.
		if (desc.debugName)
			glObjectLabel(GL_TEXTURE, id, -1, desc.debugName);
#endif

		uint64 hid = NextId();
		mTextures[hid] = {id, target, desc};
		NkTextureHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyTexture(NkTextureHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLTexture *texture = mTextures.Find(h.id);
		if (!texture)
			return;
		glDeleteTextures(1, &texture->id);
		mTextures.Erase(h.id);
		h.id = 0;
	}

	bool NkOpenGLDevice::WriteTexture(NkTextureHandle t, const void *p, uint32 rp) {
		GLTexture *texture = mTextures.Find(t.id);
		if (!texture)
			return false;
		const NkTextureDesc &desc = texture->desc;
		// Phase H.6 : pour les textures 3D, ecrire les `desc.depth` slices.
		uint32 d = (desc.type == NkTextureType::NK_TextureType_Tex_3D) ? desc.depth : 1;
		return WriteTextureRegion(t, p, 0, 0, 0, desc.width, desc.height, d, 0, 0, rp);
	}

	bool NkOpenGLDevice::WriteTextureRegion(NkTextureHandle t, const void *pixels, uint32 x, uint32 y, uint32 z,
											uint32 w, uint32 h, uint32 d2, uint32 mip, uint32 layer, uint32 rowPitch) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		NkGlPomperChargement("gl : ecriture d'une texture"); // (25/12/2026) voir NkGlPomperChargement
#endif
		GLTexture *texture = mTextures.Find(t.id);
		if (!texture || !pixels)
			return false;
		const NkTextureDesc &desc = texture->desc;
		// ── Formats par blocs : chemin COMPRESSE, et il sort d'ici ──────────
		// `glTexSubImage` prendrait les octets compresses pour des pixels : pas
		// d'erreur, une image fausse. Et l'offset/la taille se comptent en
		// BLOCS, d'ou `NkFormatImageSize` plutot qu'un pas de ligne.
		if (NkFormatIsBlockCompressed(desc.format)) {
			const GLenum internal = ToGLInternalFormat(desc.format);
			if (internal == 0) {
				NK_GL_ERR("niveau %u refuse : aucun format interne OpenGL pour l'enum %d\n", (unsigned)mip,
						  (int)desc.format);
				++gNkGlCompressedErrors;
				return false;
			}
			const GLsizei size = (GLsizei)NkFormatImageSize(desc.format, w, h);
#if defined(NK_OPENGL_ES)
			glBindTexture(texture->target, texture->id);
			if (desc.type == NkTextureType::NK_TextureType_Cube)
				glCompressedTexSubImage2D(GLenum(GL_TEXTURE_CUBE_MAP_POSITIVE_X + layer), (GLint)mip, (GLint)x,
										  (GLint)y, (GLsizei)w, (GLsizei)h, internal, size, pixels);
			else
				glCompressedTexSubImage2D(texture->target, (GLint)mip, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h,
										  internal, size, pixels);
			glBindTexture(texture->target, 0);
#else
			if (desc.type == NkTextureType::NK_TextureType_Cube || desc.arrayLayers > 1)
				glCompressedTextureSubImage3D(texture->id, (GLint)mip, (GLint)x, (GLint)y, (GLint)layer, (GLsizei)w,
											  (GLsizei)h, 1, internal, size, pixels);
			else
				glCompressedTextureSubImage2D(texture->id, (GLint)mip, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h,
											  internal, size, pixels);
#endif
			// Le verdict du pilote, LU. Sans ça, un niveau refuse laisse la
			// texture noire et personne ne l'apprend avant de regarder l'ecran.
			// Idem : c'est le post-callback de GLAD qui voit et compte.
			return true;
		}

		GLenum base = ToGLBaseFormat(desc.format), type2 = ToGLType(desc.format);
		uint32 bpp = NkFormatBytesPerPixel(desc.format);
		uint32 rp2 = rowPitch > 0 ? rowPitch : w * bpp;
		glPixelStorei(GL_UNPACK_ROW_LENGTH, rp2 / (bpp > 0 ? bpp : 1u));
#if defined(NK_OPENGL_ES)
		glBindTexture(texture->target, texture->id);
		if (desc.type == NkTextureType::NK_TextureType_Tex_2D) {
			glTexSubImage2D(texture->target, (GLint)mip, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h, base, type2,
							pixels);
		} else if (desc.type == NkTextureType::NK_TextureType_Cube) {
			// Sur ES non-DSA : cible specifique a la face. Layer 0..5 -> +X, -X, +Y, -Y, +Z, -Z.
			GLenum face = GL_TEXTURE_CUBE_MAP_POSITIVE_X + layer;
			glTexSubImage2D(face, (GLint)mip, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h, base, type2, pixels);
		} else if (desc.type == NkTextureType::NK_TextureType_Tex_3D ||
				   desc.type == NkTextureType::NK_TextureType_Tex_2D_Array ||
				   desc.type == NkTextureType::NK_TextureType_Cube_Array) {
			glTexSubImage3D(texture->target, (GLint)mip, (GLint)x, (GLint)y, (GLint)(layer + z), (GLsizei)w, (GLsizei)h,
							(GLsizei)d2, base, type2, pixels);
		}
		glBindTexture(texture->target, 0);
#else
		if (desc.type == NkTextureType::NK_TextureType_Tex_2D) {
			glTextureSubImage2D(texture->id, (GLint)mip, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h, base, type2,
								pixels);
		} else if (desc.type == NkTextureType::NK_TextureType_Tex_3D ||
				   desc.type == NkTextureType::NK_TextureType_Tex_2D_Array ||
				   desc.type == NkTextureType::NK_TextureType_Cube ||
				   desc.type == NkTextureType::NK_TextureType_Cube_Array) {
			// En DSA, cubemap = TEX2D_ARRAY a 6 layers : on upload face N comme layer N
			// via glTextureSubImage3D. Sans ce cas, les faces n'etaient PAS uploadees
			// (bug silencieux de l'ancien code -> cubemap restait noire).
			glTextureSubImage3D(texture->id, (GLint)mip, (GLint)x, (GLint)y, (GLint)(layer + z), (GLsizei)w, (GLsizei)h,
								(GLsizei)d2, base, type2, pixels);
		}
#endif
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
		return true;
	}

	bool NkOpenGLDevice::GenerateMipmaps(NkTextureHandle t, NkFilter) {
		GLTexture *texture = mTextures.Find(t.id);
		if (!texture)
			return false;
#if defined(NK_OPENGL_ES)
		glBindTexture(texture->target, texture->id);
		glGenerateMipmap(texture->target);
		glBindTexture(texture->target, 0);
#else
		glGenerateTextureMipmap(texture->id);
#endif
		return true;
	}

	// =============================================================================
	// Extension EXT_texture_filter_anisotropic
	// =============================================================================
	// Le filtrage anisotrope n'appartient PAS au coeur d'OpenGL ES ni de WebGL2 :
	// c'est une extension (GL_TEXTURE_MAX_ANISOTROPY = 0x84FE). Emettre son enum
	// quand elle est absente leve GL_INVALID_ENUM et laisse l'objet sampler (ou la
	// texture) partiellement configure cote pilote — exactement le meme piege que
	// GL_TEXTURE_LOD_BIAS deja neutralise en ES.
	//   - desktop / GLES natif : presente partout (core depuis GL 4.6) -> true,
	//     aucun changement de comportement.
	//   - WebGL2 : interrogee UNE SEULE FOIS sur le contexte courant. Chrome/
	//     SwiftShader headless ne l'expose pas, d'ou la cascade
	//     "samplerParameter: invalid parameter".
	static bool NkGLHasAnisotropicFilter() {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		static int cached = -1;
		if (cached < 0) {
			cached = 0;
			EMSCRIPTEN_WEBGL_CONTEXT_HANDLE ctx = emscripten_webgl_get_current_context();
			if (ctx != 0 && emscripten_webgl_enable_extension(ctx, "EXT_texture_filter_anisotropic"))
				cached = 1;
		}
		return cached == 1;
#else
		return true;
#endif
	}

	// =============================================================================
	// Samplers
	// =============================================================================
	NkSamplerHandle NkOpenGLDevice::CreateSampler(const NkSamplerDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		GLuint id = 0;
#if defined(NK_OPENGL_ES)
		glGenSamplers(1, &id);
#else
		glCreateSamplers(1, &id);
#endif
		glSamplerParameteri(id, GL_TEXTURE_MAG_FILTER, (GLint)ToGLFilter(d.magFilter, NkMipFilter::NK_MipFilter_None));
		glSamplerParameteri(id, GL_TEXTURE_MIN_FILTER, (GLint)ToGLFilter(d.minFilter, d.mipFilter));
		glSamplerParameteri(id, GL_TEXTURE_WRAP_S, (GLint)ToGLWrap(d.addressU));
		glSamplerParameteri(id, GL_TEXTURE_WRAP_T, (GLint)ToGLWrap(d.addressV));
		glSamplerParameteri(id, GL_TEXTURE_WRAP_R, (GLint)ToGLWrap(d.addressW));
#if !defined(NK_OPENGL_ES)
		// GL_TEXTURE_LOD_BIAS n'existe PAS en OpenGL ES (absent de ES 2.0/3.x) :
		// l'appeler leve GL_INVALID_ENUM et laisse l'objet sampler partiellement
		// initialise cote pilote.
		glSamplerParameterf(id, GL_TEXTURE_LOD_BIAS, d.mipLodBias);
#endif
		glSamplerParameterf(id, GL_TEXTURE_MIN_LOD, d.minLod);
		glSamplerParameterf(id, GL_TEXTURE_MAX_LOD, d.maxLod);
		// Extension-only : cf. NkGLHasAnisotropicFilter (absente du coeur WebGL2).
		if (d.maxAnisotropy > 1.f && NkGLHasAnisotropicFilter())
			glSamplerParameterf(id, GL_TEXTURE_MAX_ANISOTROPY, d.maxAnisotropy);
		if (d.compareEnable) {
			glSamplerParameteri(id, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
			glSamplerParameteri(id, GL_TEXTURE_COMPARE_FUNC, (GLint)ToGLCompareOp(d.compareOp));
		}
		GLSampler s{};
		s.id = id;
		s.magFilter = (GLint)ToGLFilter(d.magFilter, NkMipFilter::NK_MipFilter_None);
		s.minFilter = (GLint)ToGLFilter(d.minFilter, d.mipFilter);
		s.wrapS = (GLint)ToGLWrap(d.addressU);
		s.wrapT = (GLint)ToGLWrap(d.addressV);
		s.wrapR = (GLint)ToGLWrap(d.addressW);
		s.minLod = d.minLod;
		s.maxLod = d.maxLod;
		s.maxAnisotropy = d.maxAnisotropy;
		s.compareEnable = d.compareEnable;
		s.compareFunc = (GLint)ToGLCompareOp(d.compareOp);
		uint64 hid = NextId();
		mSamplers[hid] = s;
		NkSamplerHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroySampler(NkSamplerHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLSampler *sampler = mSamplers.Find(h.id);
		if (!sampler)
			return;
		glDeleteSamplers(1, &sampler->id);
		mSamplers.Erase(h.id);
		h.id = 0;
	}

