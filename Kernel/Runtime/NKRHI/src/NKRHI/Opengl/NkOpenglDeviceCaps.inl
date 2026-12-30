/**
 * @file NkOpenglDeviceCaps.inl
 * @brief Les capacités du périphérique OpenGL : requêtes glGetIntegerv gardées (file d'erreurs vidée avant, relue
 *        après), détection des extensions (calcul, SSBO, sRGB, anisotrope) et QueryCaps.
 * @note Morceau de NkOpenglDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu :
 *       il se sert des fonctions internes (static) du fichier ; il ne se compile pas seul et ne s'inclut nulle
 *       part ailleurs. Les déclarations restent dans NkOpenglDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =====================================================================
	// INTERROGATION DES CAPACITES -- deux pieges neutralises (2026-09-02)
	// =====================================================================
	// PIEGE 1 : glGetIntegerv N'ECRIT RIEN quand il echoue. Les 17 requetes de
	// QueryCaps partageaient UNE seule variable jamais reinitialisee : chaque
	// capacite ratee heritait de la derniere reussie. Mesure sous WebGL2 : six
	// capacites d'affilee recevaient MAX_UNIFORM_BLOCK_SIZE (~65536), dont une
	// anisotropie de 65536. Les capacites n'etaient pas manquantes : elles
	// etaient FAUSSES ET PLAUSIBLES -- aucune a zero, toutes l'air renseignees.
	//
	// PIEGE 2 : une file d'erreurs non vidue fait attribuer a une requete
	// l'echec de la precedente. On vide AVANT, on relit APRES.
	//
	// 📌 Et la vraie parade est en amont des deux : NE PAS POSER LA QUESTION
	// quand la cible n'a pas la fonctionnalite (cf. NkGLHasComputeAndSSBO).
	// Meme famille que la garde EGL : demander a une cible ce qu'elle n'a pas.
	static bool NkGLHasAnisotropicFilter();

	static void NkGLClearErrors() {
		for (int guard = 0; guard < 64 && glGetError() != GL_NO_ERROR; ++guard) {
		}
	}

	// Rend false ET remet `out` a zero si la requete echoue : jamais la valeur
	// du voisin, jamais un chiffre credible sorti de nulle part.
	static bool NkGLQueryCap(GLenum pname, GLint &out) {
		NkGLClearErrors();
		out = 0;
		glGetIntegerv(pname, &out);
		if (glGetError() != GL_NO_ERROR) {
			out = 0;
			return false;
		}
		return true;
	}

	static bool NkGLQueryCapIndexed(GLenum pname, GLuint index, GLint &out) {
		NkGLClearErrors();
		out = 0;
		glGetIntegeri_v(pname, index, &out);
		if (glGetError() != GL_NO_ERROR) {
			out = 0;
			return false;
		}
		return true;
	}

	// Compute et SSBO arrivent ENSEMBLE (GL 4.3 / ES 3.1). WebGL2 n'en a aucun,
	// quelle que soit la version que le contexte annonce -- c'est pour ca que le
	// test de version ne suffit pas et que la cible est traitee a part.
	static bool NkGLHasComputeAndSSBO() {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		return false;
#else
		GLint update = 0, min = 0;
		if (!NkGLQueryCap(GL_MAJOR_VERSION, update) || !NkGLQueryCap(GL_MINOR_VERSION, min))
			return false;
#if defined(NK_OPENGL_ES)
		return (update > 3) || (update == 3 && min >= 1);
#else
		return (update > 4) || (update == 4 && min >= 3);
#endif
#endif
	}

	// L'interrupteur GL_FRAMEBUFFER_SRGB est une capacite de BUREAU (GL 3.0 /
	// ARB_framebuffer_sRGB). En OpenGL ES et WebGL2, l'encodage sRGB est decide par
	// le FORMAT du framebuffer, pas par un interrupteur : glEnable/glDisable(0x8DB9)
	// leve GL_INVALID_ENUM. Mesure le 2026-09-04 sur le journal de Rodolf puis en
	// headless : « WebGL: INVALID_ENUM: disable: invalid capability » x33, puis
	// `[WebDiag] GLERR 0x500 in glDisable(cap=0x8DB9)` -- BeginFrame le posait a
	// CHAQUE image. Seule l'extension EXT_sRGB_write_control rend l'interrupteur a
	// ES ; on la demande, et sans elle on NE POSE PAS la question (meme famille
	// que la garde EGL et que NkGLHasComputeAndSSBO : ne pas demander a une cible
	// ce qu'elle n'a pas). Sur ES sans l'extension, le format du swapchain fait
	// foi : c'est deja ce que la cible fait toute seule.
	static bool NkGLHasFramebufferSrgbControl() {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		static int cached = -1;
		if (cached < 0) {
			cached = 0;
			EMSCRIPTEN_WEBGL_CONTEXT_HANDLE ctx = emscripten_webgl_get_current_context();
			if (ctx != 0 && emscripten_webgl_enable_extension(ctx, "EXT_sRGB_write_control"))
				cached = 1;
		}
		return cached == 1;
#elif defined(NK_OPENGL_ES)
		static int cached = -1;
		if (cached < 0) {
			const char *ext = (const char *)glGetString(GL_EXTENSIONS);
			cached = (ext && strstr(ext, "GL_EXT_sRGB_write_control") != nullptr) ? 1 : 0;
		}
		return cached == 1;
#else
		return true; // GL 3.3+ core, exige par ce device
#endif
	}

	void NkOpenGLDevice::QueryCaps() {
		GLint v = 0;
		mHasFramebufferSrgbControl = NkGLHasFramebufferSrgbControl();
		if (!mHasFramebufferSrgbControl)
			NK_GL_LOG("GL_FRAMEBUFFER_SRGB : pas d'interrupteur sur ce contexte (ES/WebGL2 sans "
					  "EXT_sRGB_write_control) -- le format du swapchain fait foi, BeginFrame ne le pose pas\n");

		// -- capacites universelles (present sur toutes les cibles GL/ES) -----
		if (NkGLQueryCap(GL_MAX_TEXTURE_SIZE, v))
			mCaps.maxTextureDim2D = (uint32)v;
		if (NkGLQueryCap(GL_MAX_3D_TEXTURE_SIZE, v))
			mCaps.maxTextureDim3D = (uint32)v;
		if (NkGLQueryCap(GL_MAX_CUBE_MAP_TEXTURE_SIZE, v))
			mCaps.maxTextureCubeSize = (uint32)v;
		if (NkGLQueryCap(GL_MAX_ARRAY_TEXTURE_LAYERS, v))
			mCaps.maxTextureArrayLayers = (uint32)v;
		if (NkGLQueryCap(GL_MAX_COLOR_ATTACHMENTS, v))
			mCaps.maxColorAttachments = (uint32)v;
		if (NkGLQueryCap(GL_MAX_VERTEX_ATTRIBS, v))
			mCaps.maxVertexAttributes = (uint32)v;
		if (NkGLQueryCap(GL_MAX_UNIFORM_BLOCK_SIZE, v))
			mCaps.maxUniformBufferRange = (uint32)v;
		if (NkGLQueryCap(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, v))
			mCaps.minUniformBufferAlign = (uint32)v;
		// Unites de texture du fragment -- la limite qui a fait tomber le Web le
		// 2026-09-02 (PBR : 17 demandes pour 16 accordees par ANGLE). Si la
		// requete echoue, NkGLQueryCap n'ecrit RIEN et le champ garde son defaut
		// DECIDE de 16 : le minimum garanti, jamais un zero ni la valeur de la
		// variable voisine (`v` est partagee -- c'est exactement le defaut des
		// sept capacites fausses et plausibles corrige plus bas).
		if (NkGLQueryCap(GL_MAX_TEXTURE_IMAGE_UNITS, v) && v > 0)
			mCaps.maxFragmentTextureUnits = (uint32)v;

		// -- compute et SSBO : on NE POSE PAS la question si la cible n'en a pas
		// Une capacite absente vaut ZERO, jamais un defaut optimiste : un
		// maxComputeGroupSizeX non nul sur une cible sans compute est exactement
		// le genre de valeur sur laquelle une decision de rendu se construit.
		if (NkGLHasComputeAndSSBO()) {
			if (NkGLQueryCap(GL_MAX_SHADER_STORAGE_BLOCK_SIZE, v))
				mCaps.maxStorageBufferRange = (uint32)v;
			if (NkGLQueryCap(GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT, v))
				mCaps.minStorageBufferAlign = (uint32)v;
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 0, v))
				mCaps.maxComputeGroupSizeX = (uint32)v;
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 1, v))
				mCaps.maxComputeGroupSizeY = (uint32)v;
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 2, v))
				mCaps.maxComputeGroupSizeZ = (uint32)v;
			if (NkGLQueryCap(GL_MAX_COMPUTE_SHARED_MEMORY_SIZE, v))
				mCaps.maxComputeSharedMemory = (uint32)v;
			// (02/12/2026, demande de noyaux-vitesse) le nombre maximal de groupes d'un Dispatch, par axe
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 0, v))
				mCaps.maxComputeWorkGroupCountX = (uint32)v;
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 1, v))
				mCaps.maxComputeWorkGroupCountY = (uint32)v;
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 2, v))
				mCaps.maxComputeWorkGroupCountZ = (uint32)v;
		} else {
			mCaps.maxStorageBufferRange = 0;
			mCaps.minStorageBufferAlign = 0;
			mCaps.maxComputeGroupSizeX = 0;
			mCaps.maxComputeGroupSizeY = 0;
			mCaps.maxComputeGroupSizeZ = 0;
			mCaps.maxComputeSharedMemory = 0;
			mCaps.maxComputeWorkGroupCountX = 0; // pas de calcul
			mCaps.maxComputeWorkGroupCountY = 0;
			mCaps.maxComputeWorkGroupCountZ = 0;
		}

		// -- anisotropie : extension, absente du coeur WebGL2 ------------------
		// 1 = filtrage isotrope, la valeur JUSTE quand l'extension manque.
		if (NkGLHasAnisotropicFilter() && NkGLQueryCap(GL_MAX_TEXTURE_MAX_ANISOTROPY, v))
			mCaps.maxSamplerAnisotropy = (uint32)v;
		else
			mCaps.maxSamplerAnisotropy = 1;

		// La file est rendue PROPRE : sans ca, la premiere verification d'erreur
		// du reste du moteur heriterait des INVALID_ENUM d'ici et accuserait un
		// innocent.
		NkGLClearErrors();
		mCaps.computeShaders = NkDeviceInitComputeEnabledForApi(mInit, NkGraphicsApi::NK_GraphicsApi_OpenGL);
#if defined(NK_GL_41)
		// 4.1 core : ni calcul ni SSBO -- on le DIT au moteur au lieu de le laisser
		// tirer des dispatch que la doublure refuserait (NkOpenglCompat41.cpp).
		if (!NkGLHasComputeAndSSBO())
			mCaps.computeShaders = false;
#endif
#if defined(NK_GL_SIMULATE_41)
		// Simulation : les limites d'Apple, pas celles de la carte du PC.
		mCaps.computeShaders = false;
		if (mCaps.maxFragmentTextureUnits == 0 || mCaps.maxFragmentTextureUnits > 16)
			mCaps.maxFragmentTextureUnits = 16;
#endif
		mCaps.geometryShaders = true;
		mCaps.tessellationShaders = true;
		mCaps.drawIndirect = true;
		mCaps.multiViewport = true;
		mCaps.independentBlend = true;
		mCaps.timestampQueries = true;
		// BC (S3TC/DXT) est un format DESKTOP. Sur ES/WebGL2 il n'existe que par
		// extension, et l'annoncer `true` sans l'avoir est une promesse faite au
		// code : le moteur choisirait un format que le televersement refusera.
		// Un drapeau de capacite dit ce que la cible A, pas ce qu'on souhaite.
#if defined(NK_OPENGL_ES)
		mCaps.textureCompressionBC = false;
#else
		// 🔴 LES ERREURS DU PILOTE VONT AU JOURNAL, ET SE COMPTENT.
		// Par defaut, GLAD ecrit « GLAD: ERROR 1280 in ... » sur stderr et
		// CONSOMME l'erreur dans son post-callback. Deux consequences payees le
		// 2026-09-05 : les 25 refus de televersement compresse n'ont atteint aucun
		// journal, et un `glGetError()` place apres GLAD rendait toujours
		// `GL_NO_ERROR` — un compteur qui ne pouvait pas voir. On prend donc la
		// place du callback.
		gladSetGLPostCallback(&NkGladPostCallback);

		// 🔴 ON LA LIT, ON NE LA SUPPOSE PAS. `true` en dur etait une promesse
		// faite au code : le moteur choisit BC1, et le televersement le refuse.
		// S3TC est presque partout sur bureau — « presque » n'est pas « toujours »,
		// et le jour ou ce n'est pas la, il vaut mieux cuire en brut que remplir
		// l'ecran d'erreurs. Meme regle que pour le dorsal logiciel.
		{
			bool s3tc = false;
			GLint nExt = 0;
			glGetIntegerv(GL_NUM_EXTENSIONS, &nExt);
			for (GLint i = 0; i < nExt && !s3tc; ++i) {
				const char *e = (const char *)glGetStringi(GL_EXTENSIONS, (GLuint)i);
				if (e && (strstr(e, "texture_compression_s3tc") != nullptr))
					s3tc = true;
			}
			mCaps.textureCompressionBC = s3tc;
			if (!s3tc)
				NK_GL_ERR("EXT_texture_compression_s3tc absente : les actifs seront cuits en BRUT\n");
		}
#endif

		// MSAA support
		GLint maxS = 0;
		// GL_MAX_COLOR_TEXTURE_SAMPLES est DESKTOP-ONLY (GL 3.2+). ES et WebGL2
		// exposent GL_MAX_SAMPLES. La requete brute echouait donc sur Web et
		// laissait maxS a 0 : les quatre drapeaux msaa* tombaient a false sans
		// que rien ne le dise. Dernier representant, dans cette meme fonction, de
		// la famille « demander a une cible ce qu'elle n'a pas ».
#if defined(NK_OPENGL_ES)
		NkGLQueryCap(GL_MAX_SAMPLES, maxS);
#else
		NkGLQueryCap(GL_MAX_COLOR_TEXTURE_SAMPLES, maxS);
#endif
		mCaps.msaa2x = maxS >= 2;
		mCaps.msaa4x = maxS >= 4;
		mCaps.msaa8x = maxS >= 8;
		mCaps.msaa16x = maxS >= 16;
	}

