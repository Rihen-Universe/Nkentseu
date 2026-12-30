#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkRHI_Device_GL.h — Implémentation OpenGL du NkIDevice
// Supporte OpenGL 4.3+ (compute, SSBO, DSA)
// =============================================================================
/**
 * @file NkOpenglDevice.h
 * @brief Le dorsal OpenGL de NkIDevice (OpenGL 4.3 et plus en DSA ; 4.1 core sous macOS par doublures ; WebGL2
 *        sous Emscripten), et les accès internes que lit NkOpenGLCommandBuffer.
 * @note Toutes les commandes GL tournent sur le fil du contexte. On ne crée pas ce périphérique à la main :
 *       NkDeviceFactory::CreateForApi(NK_GraphicsApi_OpenGL, init).
 * @ingroup RHIModule
 */
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/Associative/NkUnorderedMap.h"
#include "NKThreading/NkMutex.h"
#include "NKCore/NkAtomic.h"
#include "NKContainers/Sequential/NkVector.h"

#ifndef NK_NO_GLAD2
#include <glad/gl.h>
#endif

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace nkentseu {

	// Implémentation interne d'un command buffer GL
	class NkOpenGLCommandBuffer;
	class NkOpenGLDevice;

	/**
	 * @fn NkOpenglGetBufferID
	 * @brief Le nom GL d'un tampon.
	 * @param dev Le périphérique.
	 * @param id L'identifiant du NkBufferHandle.
	 * @return Le nom GL, 0 si l'identifiant est inconnu.
	 */
	GLuint NkOpenglGetBufferID(NkOpenGLDevice *dev, uint64 id);

	// Interrupteur du diagnostic verbeux par-liaison (BindVB / BindIB).
	// DEFAUT : ETEINT. Allumer avec NK_WEB_DIAG=1.
	// ⚠️ Mesure du 2026-09-02 : laisse actif, il produit 12 411 lignes et
	// 1,8 Mo de journal par execution headless -- il ralentit la page et
	// FAUSSE TOUTE MESURE DE PERFORMANCE WEB. Un diagnostic qui ne s'eteint
	// pas cesse d'etre un instrument et devient un biais.
	/**
	 * @fn NkWebDiagEnabled
	 * @brief Dit si le diagnostic verbeux de chaque liaison de tampon est allumé (NK_WEB_DIAG=1, ou ?diag=1 sur
	 *        la page web).
	 * @return Vrai s'il est allumé ; lu une seule fois. Éteint par défaut : allumé, il fausse les mesures.
	 */
	bool NkWebDiagEnabled() noexcept;
	/**
	 * @fn NkOpenglGetTextureID
	 * @brief Le nom GL d'une texture.
	 * @param dev Le périphérique.
	 * @param id L'identifiant du NkTextureHandle.
	 * @return Le nom GL, 0 si l'identifiant est inconnu.
	 */
	GLuint NkOpenglGetTextureID(NkOpenGLDevice *dev, uint64 id);
	/**
	 * @fn NkOpenglGetFBOID
	 * @brief Le nom GL d'un framebuffer.
	 * @param dev Le périphérique.
	 * @param id L'identifiant du NkFramebufferHandle.
	 * @return Le nom GL, 0 si l'identifiant est inconnu (0 est aussi le framebuffer par défaut).
	 */
	GLuint NkOpenglGetFBOID(NkOpenGLDevice *dev, uint64 id);
	/**
	 * @fn NkOpenglGetSamplerID
	 * @brief Le nom GL d'un échantillonneur.
	 * @param dev Le périphérique.
	 * @param id L'identifiant du NkSamplerHandle.
	 * @return Le nom GL, 0 si l'identifiant est inconnu.
	 */
	GLuint NkOpenglGetSamplerID(NkOpenGLDevice *dev, uint64 id);
	/**
	 * @fn NkOpenglGetProgramID
	 * @brief Le programme GL d'un pipeline.
	 * @param dev Le périphérique.
	 * @param id L'identifiant du NkPipelineHandle.
	 * @return Le nom du programme, 0 si l'identifiant est inconnu.
	 */
	GLuint NkOpenglGetProgramID(NkOpenGLDevice *dev, uint64 id);
	/**
	 * @fn NkOpenglGetVAOID
	 * @brief Le VAO d'un pipeline.
	 * @param dev Le périphérique.
	 * @param id L'identifiant du NkPipelineHandle.
	 * @return Le nom du VAO, 0 si l'identifiant est inconnu.
	 */
	GLuint NkOpenglGetVAOID(NkOpenGLDevice *dev, uint64 id);
	/**
	 * @fn NkOpenglGetPrimitive
	 * @brief La primitive GL d'un pipeline, tirée de sa topologie.
	 * @param dev Le périphérique.
	 * @param id L'identifiant du NkPipelineHandle.
	 * @return GL_TRIANGLES, GL_LINES... ; GL_TRIANGLES si l'identifiant est inconnu.
	 */
	GLenum NkOpenglGetPrimitive(NkOpenGLDevice *dev, uint64 id);
	/**
	 * @fn NkOpenglIsCompute
	 * @brief Dit si un pipeline est un pipeline de calcul.
	 * @param dev Le périphérique.
	 * @param id L'identifiant du NkPipelineHandle.
	 * @return Vrai pour un pipeline de calcul ; faux sinon, et si l'identifiant est inconnu.
	 */
	bool NkOpenglIsCompute(NkOpenGLDevice *dev, uint64 id);
	/**
	 * @fn NkOpenglGetVertexStride
	 * @brief Le pas des sommets d'une liaison de la disposition d'un pipeline.
	 * @param dev Le périphérique.
	 * @param pipelineId L'identifiant du pipeline.
	 * @param binding Le numéro de liaison de sommets.
	 * @return Le pas en octets, 0 si le pipeline est inconnu.
	 */
	uint32 NkOpenglGetVertexStride(NkOpenGLDevice *dev, uint64 pipelineId, uint32 binding);
	/**
	 * @fn NkOpenglApplyRenderState
	 * @brief Applique les états fixes d'un pipeline graphique (pixellisation, profondeur, mélange) au contexte.
	 * @param dev Le périphérique.
	 * @param pipelineId L'identifiant du pipeline ; inconnu ou de calcul : rien.
	 */
	void NkOpenglApplyRenderState(NkOpenGLDevice *dev, uint64 pipelineId);
	/**
	 * @fn NkOpenglApplyDescSet
	 * @brief Lie les ressources d'un jeu de descripteurs au contexte.
	 * @param dev Le périphérique.
	 * @param setId L'identifiant du jeu ; inconnu : rien.
	 * @param dynOff Les décalages dynamiques. Défaut connu : ils sont IGNORÉS sous OpenGL.
	 */
	void NkOpenglApplyDescSet(NkOpenGLDevice *dev, uint64 setId, const NkVector<uint32> &dynOff);
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
	// WebGL2 (ES 3.0) : pas de modele attrib-binding (ES 3.1) — le vertex layout
	// est applique au bind du buffer via glVertexAttrib(I)Pointer + divisor
	// (cf. NkOpenglDevice.cpp, appele par GL_BindVertexBuffer).
	/**
	 * @brief Lie un tampon de sommets sous WebGL2 en posant les attributs de la liaison (glVertexAttribPointer et
	 *        diviseur), faute du modèle attrib-binding.
	 * @param dev Le périphérique.
	 * @param pipelineId Le pipeline dont la disposition de sommets décrit la liaison.
	 * @param binding Le numéro de liaison de sommets.
	 * @param bufId Le nom GL du tampon.
	 * @param off Le décalage en octets dans le tampon.
	 * @param stride Le pas des sommets en octets.
	 */
	void NkOpenglWebBindVertexBuffer(NkOpenGLDevice *dev, uint64 pipelineId, uint32 binding, GLuint bufId, GLintptr off,
									 GLsizei stride);
#endif

	/**
	 * @class NkOpenGLDevice
	 * @brief Le périphérique OpenGL : il émule les jeux de descripteurs par une table de liaisons, garde les
	 *        objets GL dans des tables indexées par identifiant, et présente par le contexte de la fenêtre.
	 * @note Mono-fil : toutes les méthodes sur le fil qui porte le contexte GL courant.
	 */
	class NkOpenGLDevice final : public NkIDevice {
		public:
			NkOpenGLDevice() = default;
			~NkOpenGLDevice() override;

			bool Initialize(const NkDeviceInitInfo &init) override;
			void Shutdown() override;

			bool IsValid() const override {
				return mIsValid;
			}

			NkGraphicsApi GetApi() const override {
				return NkGraphicsApi::NK_GraphicsApi_OpenGL;
			}

			bool IsSwapchainSrgb() const override {
				return NkSwapchainFormatIsSrgb(mInit.context.swapchainFormat);
			}

			const NkDeviceCaps &GetCaps() const override {
				return mCaps;
			}

			// ── Buffers ───────────────────────────────────────────────────────────────
			NkBufferHandle CreateBuffer(const NkBufferDesc &d) override;
			void DestroyBuffer(NkBufferHandle &h) override;
			bool WriteBuffer(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) override;
			bool WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) override;
			bool ReadBuffer(NkBufferHandle buf, void *out, uint64 sz, uint64 off) override;
			NkMappedMemory MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) override;
			void UnmapBuffer(NkBufferHandle buf) override;

			// ── Textures ──────────────────────────────────────────────────────────────
			NkTextureHandle CreateTexture(const NkTextureDesc &d) override;
			void DestroyTexture(NkTextureHandle &h) override;
			bool WriteTexture(NkTextureHandle t, const void *p, uint32 rp) override;
			bool WriteTextureRegion(NkTextureHandle t, const void *p, uint32 x, uint32 y, uint32 z, uint32 w, uint32 h,
									uint32 d2, uint32 mip, uint32 layer, uint32 rp) override;
			bool GenerateMipmaps(NkTextureHandle t, NkFilter f) override;

			// ── Samplers ──────────────────────────────────────────────────────────────
			NkSamplerHandle CreateSampler(const NkSamplerDesc &d) override;
			void DestroySampler(NkSamplerHandle &h) override;

			// ── Shaders ───────────────────────────────────────────────────────────────
			NkShaderHandle CreateShader(const NkShaderDesc &d) override;
			void DestroyShader(NkShaderHandle &h) override;

			// ── Pipelines ─────────────────────────────────────────────────────────────
			NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) override;
			NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &d) override;
			void DestroyPipeline(NkPipelineHandle &h) override;

			// ── Render Passes & Framebuffers ──────────────────────────────────────────
			NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &d) override;
			void DestroyRenderPass(NkRenderPassHandle &h) override;
			NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &d) override;
			void DestroyFramebuffer(NkFramebufferHandle &h) override;

			NkFramebufferHandle GetSwapchainFramebuffer() const override {
				return mSwapchainFB;
			}

			NkRenderPassHandle GetSwapchainRenderPass() const override {
				return mSwapchainRP;
			}

			NkGPUFormat GetSwapchainFormat() const override {
				return mSwapchainFormat;
			}

			NkGPUFormat GetSwapchainDepthFormat() const override {
				return NkGPUFormat::NK_GPUFormat_D32_Float;
			}

			uint32 GetSwapchainWidth() const override {
				return mWidth;
			}

			uint32 GetSwapchainHeight() const override {
				return mHeight;
			}

			// ── Descriptor Sets ───────────────────────────────────────────────────────
			NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) override;
			void DestroyDescriptorSetLayout(NkDescSetHandle &h) override;
			NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle layoutHandle) override;
			void FreeDescriptorSet(NkDescSetHandle &h) override;
			void UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 n) override;

			// ── Command Buffers ───────────────────────────────────────────────────────
			NkICommandBuffer *CreateCommandBuffer(NkCommandBufferType t) override;
			void DestroyCommandBuffer(NkICommandBuffer *&cb) override;

			// ── Submit & Sync ─────────────────────────────────────────────────────────
			void Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) override;
			void SubmitAndPresent(NkICommandBuffer *cb) override;
			NkFenceHandle CreateFence(bool signaled) override;
			void DestroyFence(NkFenceHandle &h) override;
			bool WaitFence(NkFenceHandle f, uint64 timeoutNs) override;
			bool IsFenceSignaled(NkFenceHandle f) override;
			void ResetFence(NkFenceHandle f) override;
			void WaitIdle() override;

			// ── Frame management ──────────────────────────────────────────────────────
			bool BeginFrame(NkFrameContext &frame) override;
			void EndFrame(NkFrameContext &frame) override;

			// ── Chrono GPU (2026-09-04) : glQueryCounter(GL_TIMESTAMP), anneau de 4 frames ──
			// GetTimestampResults rend la frame la plus ancienne DISPONIBLE sans bloquer ;
			// sans glQueryCounter (WebGL2 / GLES), il rend faux et le dit une fois.
			void BeginTimestampQuery(uint32 index) override;
			void EndTimestampQuery(uint32 index) override;
			bool GetTimestampResults(uint64 *outNs, uint32 count) override;
			bool GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) override;

			float32 GetTimestampPeriodNs() override {
				return 1.f; // GL_TIMESTAMP est deja en nanosecondes
			}

			uint32 GetFrameIndex() const override {
				return mFrameIndex;
			}

			uint32 GetMaxFramesInFlight() const override {
				return MAX_FRAMES;
			}

			uint64 GetFrameNumber() const override {
				return mFrameNumber;
			}

			void OnResize(uint32 w, uint32 h) override;
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
			bool RecreateSurface(const NkSurfaceDesc &surf) override;
#endif

			void *GetNativeDevice() const override {
				return nullptr;
			}

			// Combien de televersements COMPRESSES le pilote a refuses depuis le
			// debut. Existe pour qu'un banc puisse EXIGER zero : le 2026-09-05, 25
			// refus sont passes inaperçus parce que rien ne les comptait.
			// Compte les erreurs vues par le post-callback de GLAD sur un appel
			// dont le nom contient « Compressed ». Defini dans le .cpp : le
			// compteur est global (le callback de GLAD n'a pas de contexte).
			[[nodiscard]] uint32 GetCompressedUploadErrors() const override;

			void *GetNativeCommandQueue() const override {
				return nullptr;
			}

		private:
			static constexpr uint32 kTsRing =
				8; // 8 : jusqu'a 8 paires d'un meme chrono entre deux lectures (profil SPH)
			static constexpr uint32 kTsIdx =
				32; // 0 = la frame, 1 = la passe VFX (2026-09-04) ; 4.. = le profil du SPH par passe (2026-09-05)
			uint32 mTsQuery[kTsIdx][kTsRing][2] = {};
			bool mTsIssued[kTsIdx][kTsRing] = {};
			uint32 mTsSlot[kTsIdx] = {};
			bool mTsMissingReported = false;
			friend GLuint NkOpenglGetBufferID(NkOpenGLDevice *dev, uint64 id);
			friend GLuint NkOpenglGetTextureID(NkOpenGLDevice *dev, uint64 id);
			friend GLuint NkOpenglGetFBOID(NkOpenGLDevice *dev, uint64 id);
			friend GLuint NkOpenglGetSamplerID(NkOpenGLDevice *dev, uint64 id);
			friend GLuint NkOpenglGetProgramID(NkOpenGLDevice *dev, uint64 id);
			friend GLuint NkOpenglGetVAOID(NkOpenGLDevice *dev, uint64 id);
			friend GLenum NkOpenglGetPrimitive(NkOpenGLDevice *dev, uint64 id);
			friend bool NkOpenglIsCompute(NkOpenGLDevice *dev, uint64 id);
			friend uint32 NkOpenglGetVertexStride(NkOpenGLDevice *dev, uint64 pipelineId, uint32 binding);
			friend void NkOpenglApplyRenderState(NkOpenGLDevice *dev, uint64 pipelineId);
			friend void NkOpenglApplyDescSet(NkOpenGLDevice *dev, uint64 setId, const NkVector<uint32> &dynOff);
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			friend void NkOpenglWebBindVertexBuffer(NkOpenGLDevice *dev, uint64 pipelineId, uint32 binding,
													GLuint bufId, GLintptr off, GLsizei stride);
#endif

			void QueryCaps();

			// Conversion formats
			static GLenum ToGLInternalFormat(NkGPUFormat f);
			static GLenum ToGLBaseFormat(NkGPUFormat f);
			static GLenum ToGLType(NkGPUFormat f);
			static GLenum ToGLTextureTarget(NkTextureType t, NkSampleCount s);
			static GLenum ToGLFilter(NkFilter f, NkMipFilter mf);
			static GLenum ToGLWrap(NkAddressMode a);
			static GLenum ToGLCompareOp(NkCompareOp op);
			static GLenum ToGLBlendFactor(NkBlendFactor f);
			static GLenum ToGLBlendOp(NkBlendOp op);
			static GLenum ToGLPrimitive(NkPrimitiveTopology t);
			static GLenum ToGLShaderStage(NkShaderStage s);
			static GLenum ToGLBufferUsage(NkResourceUsage u, NkBindFlags b);

			// Pool d'IDs
			uint64 NextId() {
				return ++mNextId;
			}

			NkAtomic<uint64> mNextId{0};

			// ── Stockage des ressources (ID → objet GL) ───────────────────────────────
			struct GLBuffer {
					GLuint id = 0;
					uint64 size = 0;
					NkResourceUsage usage{};
					NkBindFlags bind{};
			};

			struct GLTexture {
					GLuint id = 0;
					GLenum target = 0;
					NkTextureDesc desc{};
			};

			struct GLSampler {
					GLuint id = 0;
					// Etat du sampler conserve : sur OpenGL ES on N'UTILISE PAS les objets
					// sampler (glBindSampler casse la presentation sur les pilotes GLES
					// emules, cf. NkOpenglDevice.cpp) — on applique ces parametres
					// directement sur la texture liee via glTexParameteri.
					GLint magFilter = 0;
					GLint minFilter = 0;
					GLint wrapS = 0;
					GLint wrapT = 0;
					GLint wrapR = 0;
					float minLod = 0.f;
					float maxLod = 0.f;
					float maxAnisotropy = 1.f;
					bool compareEnable = false;
					GLint compareFunc = 0;
			};

			struct GLShader {
					GLuint program = 0;
			};

			struct GLPipeline {
					GLuint program = 0;
					NkVertexLayout vertexLayout;
					GLuint vao = 0; // VAO par pipeline
					NkGraphicsPipelineDesc gfxDesc;
					NkComputePipelineDesc compDesc;
					bool isCompute = false;
			};

			struct GLFBO {
					GLuint id = 0;
					uint32 w = 0, h = 0;
			};

			// GL n'a pas de descriptor sets natifs — on les émule via un slot binding table
			struct GLDescSetLayout {
					NkDescriptorSetLayoutDesc desc;
			};

			struct GLDescSet {
					NkDescSetHandle layoutHandle;

					/**
					 * @struct Binding
					 * @brief Une liaison du jeu émulé : le tampon (avec sa plage et sa taille réelle), ou la texture
					 *        et son échantillonneur, posés sur le point de liaison du même numéro.
					 */
					struct Binding {
							NkDescriptorType type{};
							GLuint bufferId = 0;
							uint64 bufferOffset = 0;
							uint64 bufferRange = 0;
							uint64 bufferSize = 0; // taille REELLE du buffer GL (borne glBindBufferRange)
							GLuint textureId = 0;
							GLenum textureTarget = 0; // GL_TEXTURE_2D / GL_TEXTURE_CUBE_MAP etc.
							GLuint samplerId = 0;
							GLSampler samplerState{}; // ES : parametres appliques a la texture
					};

					// (01/12/2026) 32 -> 40 : le tableau est INDEXE par le numero de binding ; le jeu global de
					// NkRender3D a les bindings 32 a 35 (les reflets dans l'ecran). Au-dela : ignore
					// (UpdateDescriptorSets, ApplyDescriptors), au lieu d'ecrire hors du tableau. Avant : `}
					// bindings[32];`
					static constexpr uint32 kMaxBindings = 40;
					Binding bindings[kMaxBindings];
			};

			// Fence GL → GLsync
			struct GLFenceObj {
					GLsync sync = nullptr;
					bool signaled = false;
			};

			NkUnorderedMap<uint64, GLBuffer> mBuffers;
			NkUnorderedMap<uint64, GLTexture> mTextures;
			NkUnorderedMap<uint64, GLSampler> mSamplers;
			NkUnorderedMap<uint64, GLShader> mShaders;
			NkUnorderedMap<uint64, GLPipeline> mPipelines;
			NkUnorderedMap<uint64, GLFBO> mFramebuffers;
			NkUnorderedMap<uint64, NkRenderPassDesc> mRenderPasses;
			NkUnorderedMap<uint64, GLDescSetLayout> mDescLayouts;
			NkUnorderedMap<uint64, GLDescSet> mDescSets;
			NkUnorderedMap<uint64, GLFenceObj> mFences;

			mutable threading::NkMutex mMutex;

			// Swapchain "virtuel" (framebuffer 0 = back buffer GL)
			NkFramebufferHandle mSwapchainFB;
			NkRenderPassHandle mSwapchainRP;
			NkGPUFormat mSwapchainFormat = NkGPUFormat::NK_GPUFormat_RGBA8_SRGB;

			NkDeviceInitInfo mInit{};
			NkDeviceCaps mCaps{};
			bool mIsValid = false;
			// GL_FRAMEBUFFER_SRGB a un interrupteur (bureau, ou ES avec EXT_sRGB_write_control) ;
			// sinon BeginFrame ne le touche pas (WebGL2 : GL_INVALID_ENUM a chaque image, 2026-09-04).
			bool mHasFramebufferSrgbControl = true;
			uint32 mWidth = 0, mHeight = 0;
			uint32 mFrameIndex = 0;
			uint64 mFrameNumber = 0;
			static constexpr uint32 MAX_FRAMES = 3;

#if defined(NKENTSEU_PLATFORM_WINDOWS)
			HWND mNativeHwnd = nullptr;
			bool mOwnsHeadlessWindow = false; // fenêtre cachée créée par nous (compute headless)
			HDC mNativeHdc = nullptr;
			HGLRC mNativeGlrc = nullptr;
			BOOL(WINAPI *mWglSwapIntervalExt)(int) = nullptr;
#elif defined(NKENTSEU_WINDOWING_XLIB)
			// Contexte GLX (Linux/X11). Types opaques (void*/XID) pour NE PAS tirer
			// <X11/Xlib.h> dans ce header (macros None/Status/Bool polluantes). Le .cpp
			// caste vers Display*/GLXContext. mGlxWindow = ::Window = XID = unsigned long.
			void *mGlxDisplay = nullptr;  // Display*
			unsigned long mGlxWindow = 0; // ::Window
			void *mGlxContext = nullptr;  // GLXContext
#elif defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
			// Contexte EGL (Android/HarmonyOS). Types opaques (void*) pour NE PAS tirer
			// <EGL/egl.h> dans ce header (mêmes raisons que GLX ci-dessus : le .cpp caste).
			void *mEglDisplay = nullptr; // EGLDisplay
			void *mEglSurface = nullptr; // EGLSurface
			void *mEglContext = nullptr; // EGLContext
			void *mEglConfig = nullptr;	 // EGLConfig
			// ANativeWindow*/OHNativeWindow* sur lequel mEglSurface a ete creee —
			// compare au NkSurfaceDesc courant dans RecreateSurface() pour detecter
			// une fenetre native recreee par l'OS (cf. NkIDevice::RecreateSurface).
			void *mEglNativeWindow = nullptr;
			// Generation de la surface effectivement liee. Comparer le seul
			// pointeur ne suffit pas : au retour d'arriere-plan, HarmonyOS
			// detruit puis recree la surface en reutilisant souvent la MEME
			// adresse. On gardait alors une EGLSurface morte.
			uint32 mEglSurfaceGeneration = 0;
#elif defined(NKENTSEU_PLATFORM_MACOS)
			// Contexte NSOpenGL 4.1 core (NkOpenglAppleContext.mm). Opaques et
			// RETENUS : ce header reste du C++ pur, l'Objective-C vit dans le .mm.
			void *mNsglContexte = nullptr; // NSOpenGLContext*
			void *mNsglFormat = nullptr;   // NSOpenGLPixelFormat*
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// Contexte WebGL (Emscripten). Handle opaque (long) pour NE PAS tirer
			// <emscripten/html5.h> dans ce header — meme logique que GLX/EGL ci-dessus.
			long mWebGLContext = 0; // EMSCRIPTEN_WEBGL_CONTEXT_HANDLE
#endif

			// Compile un shader GL stage
			GLuint CompileGLStage(GLenum stage, const char *src);
			// Lie les descriptors avant un draw/dispatch
			void ApplyDescriptors(const GLDescSet &ds);
	};

} // namespace nkentseu
