// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkOpenGLCommandBuffer.cpp
// =============================================================================
#include "NkOpenglCommandBuffer.h"
#include "NkOpenglDevice.h"
#include <cstdio>

namespace nkentseu {

	// Accès aux internals du device via amitié
	extern GLuint NkOpenglGetBufferID(NkOpenGLDevice *dev, uint64 id);
	extern GLuint NkOpenglGetTextureID(NkOpenGLDevice *dev, uint64 id);
	extern GLuint NkOpenglGetFBOID(NkOpenGLDevice *dev, uint64 id);
	extern GLuint NkOpenglGetSamplerID(NkOpenGLDevice *dev, uint64 id);
	extern void NkOpenglApplyRenderState(NkOpenGLDevice *dev, uint64 pipelineId);
	extern GLuint NkOpenglGetProgramID(NkOpenGLDevice *dev, uint64 id);
	extern GLuint NkOpenglGetVAOID(NkOpenGLDevice *dev, uint64 id);
	extern GLenum NkOpenglGetPrimitive(NkOpenGLDevice *dev, uint64 id);
	extern uint32 NkOpenglGetVertexStride(NkOpenGLDevice *dev, uint64 pipelineId, uint32 binding);
	extern bool NkOpenglIsCompute(NkOpenGLDevice *dev, uint64 id);
	extern void NkOpenglApplyDescSet(NkOpenGLDevice *dev, uint64 setId, const NkVector<uint32> &dynOff);

	// =============================================================================
	// Marqueur d'horodatage rejoue avec les commandes (2026-09-04) : pair = debut du
	// chrono idx/2, impair = fin. C'est ici que le GPU dessine, donc ici qu'on mesure.
	void NkOpenGLCommandBuffer::GL_WriteTimestamp(uint32 idx) {
		if (!mDev)
			return;
		if (idx & 1u)
			mDev->EndTimestampQuery(idx >> 1);
		else
			mDev->BeginTimestampQuery(idx >> 1);
	}

	void NkOpenGLCommandBuffer::Execute(NkOpenGLDevice *dev) {
		mDev = dev;
		for (auto &cmd : mCmds)
			cmd();
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_BeginRenderPass(NkRenderPassHandle rp, NkFramebufferHandle fb,
												   const NkRect2D &area) {
		GLuint fboId = NkOpenglGetFBOID(mDev, fb.id);
		glBindFramebuffer(GL_FRAMEBUFFER, fboId);
		glViewport(area.x, area.y, (GLsizei)area.width, (GLsizei)area.height);
#if defined(NK_OPENGL_ES)
		// Diagnostic temporaire (enquete ecran noir Tuto02Renderer Android) : ordre
		// et cible reels des BeginRenderPass/clear execute (le swapchain FBO0 est
		// partage par TOUTES les passes qui y ecrivent -> confirme ici si la passe
		// Overlay2D clear/dessine bien APRES FXAA_Final sur le MEME fbo, et avec
		// quelles valeurs de clear. A retirer une fois la cause confirmee.
		static int sRPLogCount = 0;
		if (sRPLogCount < 24) {
			sRPLogCount++;
			logger.Infof("[NkRHI_GL][ES] BeginRenderPass fbo=%u area=%d,%d,%ux%u clearColorPending=%d "
						 "clear=(%f,%f,%f,%f)\n",
						 fboId, area.x, area.y, area.width, area.height, (int)mClearColorPending, mClearR, mClearG,
						 mClearB, mClearA);
		}
#endif

		// Desactive scissor pour s'assurer que le clear ci-dessous affecte tout le
		// framebuffer (sinon une SetScissor laissee active par une passe precedente
		// limiterait le clear a la sous-region). Les passes qui veulent un scissor
		// doivent le re-activer explicitement via SetScissor apres BeginRenderPass.
		glDisable(GL_SCISSOR_TEST);

		// Ne clear QUE les attachments dont le loadOp etait CLEAR. Le RenderGraph
		// arme mClearColorPending/mClearDepthPending via SetClearColor/SetClearDepth
		// avant BeginRenderPass uniquement quand loadOp==CLEAR. Sans flag => LOAD,
		// donc on preserve l'attachment (pas de glClear sur ce bit).
		GLbitfield clearBits = 0;
		if (mClearColorPending) {
			glClearColor(mClearR, mClearG, mClearB, mClearA);
			clearBits |= GL_COLOR_BUFFER_BIT;
		}
		if (mClearDepthPending) {
			glClearDepthf(mClearDepth);
			glClearStencil((GLint)mClearStencil);
			clearBits |= GL_DEPTH_BUFFER_BIT;
		}
		if (clearBits != 0) {
			// glClear respecte glDepthMask et glColorMask : si depth-write est off,
			// GL_DEPTH_BUFFER_BIT est ignore. On force temporairement les masks ouvert.
			GLboolean prevDepthMask = GL_TRUE;
			GLboolean prevColMask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
			glGetBooleanv(GL_DEPTH_WRITEMASK, &prevDepthMask);
			glGetBooleanv(GL_COLOR_WRITEMASK, prevColMask);
			glDepthMask(GL_TRUE);
			glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
			glClear(clearBits);
			glDepthMask(prevDepthMask);
			glColorMask(prevColMask[0], prevColMask[1], prevColMask[2], prevColMask[3]);
		}

		// Reset des flags pour le prochain RP
		mClearColorPending = false;
		mClearDepthPending = false;

		(void)rp;
	}

	// =============================================================================
	// 🔴 UN PIPELINE INTROUVABLE NE SE LIE PAS — meme geste que du cote Vulkan, et
	// pour la meme raison. Sans cette garde, `NkOpenglGetProgramID` rend 0 sur un
	// handle inconnu et l'on executait `glUseProgram(0)` : le programme courant
	// etait DEBINDE, et tout ce qui suivait dessinait sans programme. C'est
	// litteralement le « Draw part sans programme » deja grave dans le CLAUDE.md
	// parent le 2026-09-03.
	//
	// Portee mesuree avant de toucher au socle, quatre dorsaux x cinq points
	// d'entree `Bind*` : DX12 les garde tous les cinq, DX11 trois sur cinq,
	// **Vulkan et OpenGL aucun**. Alignement sur le contrat que DX12 tient deja.
	//
	// ⚠️ LE REFUS SE DIT UNE FOIS. Chemin le plus chaud du moteur : une ligne par
	// tirage noierait le journal qu'on vient justement de rendre lisible.
	void NkOpenGLCommandBuffer::GL_BindGraphicsPipeline(NkPipelineHandle p) {
		const uint32 prog = NkOpenglGetProgramID(mDev, p.id);
		if (prog == 0) {
			static bool reported = false;
			if (!reported) {
				reported = true;
				logger.Errorf("[NkRHI_GL][ERR] BindGraphicsPipeline : pipeline id=%llu INTROUVABLE — non lie. "
							  "Lier 0 debinderait le programme courant, et le tirage suivant dessinerait "
							  "sans programme. (dit une seule fois)\n",
							  (unsigned long long)p.id);
			}
			return;
		}
		mBoundPipeline = p;
		mCurrentProgram = prog;
		mCurrentVAO = NkOpenglGetVAOID(mDev, p.id);
		mPrimitive = NkOpenglGetPrimitive(mDev, p.id);
		mIsCompute = false;

		glUseProgram(mCurrentProgram);
		glBindVertexArray(mCurrentVAO);

		// Le VAO qu'on vient de lier n'emporte NI le tampon d'indices NI les tampons
		// de sommets du precedent : on rend a celui-ci ce que l'appelant avait
		// demande. Sans ca, tout tirage suivant un changement de pipeline dessine sur
		// un VAO vide -- et avec des indices non lies, il ne dessine pas : il tombe.
		// Le raisonnement complet et la mesure sont dans NkOpenglCommandBuffer.h,
		// bloc « Ce que le VAO emporte ».
		GL_RebindVAOState();

		NkOpenglApplyRenderState(mDev, p.id);
	}

	// =============================================================================
	// Repose sur le VAO courant l'etat que l'appelant avait demande et que la
	// bascule de VAO vient d'emporter. Appele UNIQUEMENT depuis
	// GL_BindGraphicsPipeline, juste apres glBindVertexArray.
	//
	// Idempotent par construction : si l'appelant relie ses tampons juste apres
	// (l'ordre habituel pipeline-puis-maillage), il ecrase ces valeurs par les
	// memes ou par les siennes. Rien n'est repose tant que rien n'a ete demande.
	void NkOpenGLCommandBuffer::GL_RebindVAOState() {
		for (uint32 b = 0; b < kMaxVertexBindings; ++b) {
			const VertexBindingState &vb = mVertexBindings[b];
			if (!vb.set || vb.buf.id == 0)
				continue;
			GL_BindVertexBuffer(b, vb.buf, vb.off);
		}

		if (mIndexBufferSet && mIndexBuffer.id != 0)
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, NkOpenglGetBufferID(mDev, mIndexBuffer.id));
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_BindComputePipeline(NkPipelineHandle p) {
		mCurrentProgram = NkOpenglGetProgramID(mDev, p.id);
		mIsCompute = true;
		glUseProgram(mCurrentProgram);
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_BindDescriptorSet(NkDescSetHandle set, uint32 idx, const NkVector<uint32> &dynOff) {
		(void)idx;
		NkOpenglApplyDescSet(mDev, set.id, dynOff);
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::UpdateBuffer(NkBufferHandle buf, uint64 dstOffset, uint64 size, const void *data) {
		// Copie les donnees immediatement dans le command buffer (par valeur), et
		// enqueue un WriteBuffer differé. L'ecriture GPU se fait au moment de Execute()
		// du command buffer, dans l'ordre avec les binds/draws qui suivent.
		NkVector<uint8> bytes = CopyBytes(data, (uint32)size);
		Push([this, buf, dstOffset, bytes = traits::NkMove(bytes)] {
			mDev->WriteBuffer(buf, bytes.Data(), bytes.size(), dstOffset);
		});
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_BindVertexBuffer(uint32 binding, NkBufferHandle buf, uint64 off) {
		// Retenu pour etre repose apres une bascule de VAO (cf. GL_RebindVAOState).
		if (binding < kMaxVertexBindings) {
			mVertexBindings[binding].buf = buf;
			mVertexBindings[binding].off = off;
			mVertexBindings[binding].set = true;
		}

		GLuint bufId = NkOpenglGetBufferID(mDev, buf.id);
		uint32 stride = NkOpenglGetVertexStride(mDev, mBoundPipeline.id, binding);
		if (stride == 0)
			stride = 1;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 = ES 3.0 : glBindVertexBuffer (modele attrib-binding, ES 3.1)
		// n'existe pas. Le vertex layout du pipeline courant est applique ICI,
		// avec les pointeurs classiques (cf. NkOpenglWebBindVertexBuffer).
		NkOpenglWebBindVertexBuffer(mDev, mBoundPipeline.id, binding, bufId, (GLintptr)off, (GLsizei)stride);
#elif defined(NK_OPENGL_ES)
		// Le format (composantes/type/relativeoffset) est fixé une fois dans le VAO
		// à la création du pipeline (glVertexAttribFormat/IFormat + glVertexAttribBinding,
		// cf. NkOpenGLDevice::CreateGraphicsPipeline) ; glBindVertexBuffer ici ne fournit
		// QUE le buffer + stride réels pour ce binding, à chaque tirage.
		glBindVertexBuffer(binding, bufId, (GLintptr)off, (GLsizei)stride);
#else
		glBindVertexBuffer((GLuint)binding, bufId, (GLintptr)off, (GLsizei)stride);
#endif
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_BindIndexBuffer(NkBufferHandle buf, NkIndexFormat fmt, uint64 off) {
		mIndexFormat = fmt;
		mIndexOffset = off;

		// Retenu pour etre repose apres une bascule de VAO. C'est CE liage-la que la
		// bascule emportait, et son absence ne donnait pas un dessin faux mais un
		// plantage (cf. GL_RebindVAOState et le bloc du .h).
		mIndexBuffer = buf;
		mIndexBufferSet = true;

		GLuint bufId = NkOpenglGetBufferID(mDev, buf.id);
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// NKTEMP-DIAG : a retirer (instrumentation classes de buffers WebGL2)
		if (NkWebDiagEnabled())
			fprintf(stderr, "[WebDiag] BindIB gl=%u\n", bufId);
#endif
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bufId);
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_BindForIndirect(NkBufferHandle buf) {
		GLuint bufId = NkOpenglGetBufferID(mDev, buf.id);
		glBindBuffer(GL_DRAW_INDIRECT_BUFFER, bufId);
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_CopyBuffer(NkBufferHandle src, NkBufferHandle dst, const NkBufferCopyRegion &r) {
		GLuint s = NkOpenglGetBufferID(mDev, src.id);
		GLuint d = NkOpenglGetBufferID(mDev, dst.id);
#if defined(NK_OPENGL_ES)
		glBindBuffer(GL_COPY_READ_BUFFER, s);
		glBindBuffer(GL_COPY_WRITE_BUFFER, d);
		glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, (GLintptr)r.srcOffset, (GLintptr)r.dstOffset,
							(GLsizeiptr)r.size);
		glBindBuffer(GL_COPY_READ_BUFFER, 0);
		glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
#else
		glCopyNamedBufferSubData(s, d, (GLintptr)r.srcOffset, (GLintptr)r.dstOffset, (GLsizeiptr)r.size);
#endif
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_CopyBufferToTexture(NkBufferHandle src, NkTextureHandle dst,
													   const NkBufferTextureCopyRegion &r) {
		GLuint bufId = NkOpenglGetBufferID(mDev, src.id);
		GLuint texId = NkOpenglGetTextureID(mDev, dst.id);
		glBindBuffer(GL_PIXEL_UNPACK_BUFFER, bufId);
#if defined(NK_OPENGL_ES)
		glBindTexture(GL_TEXTURE_2D, texId);
		glTexSubImage2D(GL_TEXTURE_2D, (GLint)r.mipLevel, (GLint)r.x, (GLint)r.y, (GLsizei)r.width, (GLsizei)r.height,
						GL_RGBA, GL_UNSIGNED_BYTE, (const void *)r.bufferOffset);
		glBindTexture(GL_TEXTURE_2D, 0);
#else
		glTextureSubImage2D(texId, (GLint)r.mipLevel, (GLint)r.x, (GLint)r.y, (GLsizei)r.width, (GLsizei)r.height,
							GL_RGBA, GL_UNSIGNED_BYTE, (const void *)r.bufferOffset);
#endif
		glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_CopyTextureToBuffer(NkTextureHandle src, NkBufferHandle dst,
													   const NkBufferTextureCopyRegion &r) {
		GLuint texId = NkOpenglGetTextureID(mDev, src.id);
		GLuint bufId = NkOpenglGetBufferID(mDev, dst.id);
		glBindBuffer(GL_PIXEL_PACK_BUFFER, bufId);
#if defined(NK_OPENGL_ES)
		// OpenGL ES n'a pas glGetTextureImage ; on utilise glReadPixels sur un FBO
		GLuint fbo = 0;
		glGenFramebuffers(1, &fbo);
		glBindFramebuffer(GL_FRAMEBUFFER, fbo);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texId, (GLint)r.mipLevel);
		glReadPixels((GLint)r.x, (GLint)r.y, (GLsizei)r.width, (GLsizei)r.height, GL_RGBA, GL_UNSIGNED_BYTE,
					 (void *)r.bufferOffset);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDeleteFramebuffers(1, &fbo);
#else
		// (16/11/2026) le TYPE relu suit le format interne de la texture : une cible RGBA16F est
		// relue en demi-flottants (8 octets par pixel), RGBA32F en flottants (16), comme Vulkan copie ses pixels.
		// Avant, tout etait converti en RGBA8 (4 octets) : une cible flottante relue donnait des valeurs absurdes
		// (13 200, nan) a qui lisait 8 octets par pixel (banc NKSplatBancGPU --api=opengl, G1 a G4).
		// Un appelant qui a dimensionne son tampon a 4 octets par pixel garde l'ancienne conversion en RGBA8
		// (bornee a [0, 1]) : seul un tampon assez grand recoit les flottants.
		GLint internal = 0;
		glGetTextureLevelParameteriv(texId, (GLint)r.mipLevel, GL_TEXTURE_INTERNAL_FORMAT, &internal);
		GLint64 bufferSize = 0;
		glGetNamedBufferParameteri64v(bufId, GL_BUFFER_SIZE, &bufferSize);
		const GLint64 pixels = (GLint64)r.width * (GLint64)r.height;
		const GLint64 room = bufferSize - (GLint64)r.bufferOffset;
		GLenum type = GL_UNSIGNED_BYTE;
		GLsizei pixelBytes = 4;
		if (internal == GL_RGBA16F && room >= pixels * 8) {
			type = GL_HALF_FLOAT;
			pixelBytes = 8;
		} else if (internal == GL_RGBA32F && room >= pixels * 16) {
			type = GL_FLOAT;
			pixelBytes = 16;
		}
		glGetTextureImage(texId, (GLint)r.mipLevel, GL_RGBA, type, (GLsizei)(r.width * r.height) * pixelBytes,
						  (void *)r.bufferOffset);
#endif
		glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_CopyTexture(NkTextureHandle src, NkTextureHandle dst, const NkTextureCopyRegion &r) {
		GLuint s = NkOpenglGetTextureID(mDev, src.id);
		GLuint d = NkOpenglGetTextureID(mDev, dst.id);
#if defined(NK_OPENGL_ES)
		// glCopyImageSubData n'est pas disponible en ES 3.0, utiliser FBO blit
		GLuint srcFBO = 0, dstFBO = 0;
		glGenFramebuffers(1, &srcFBO);
		glGenFramebuffers(1, &dstFBO);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, srcFBO);
		glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s, (GLint)r.srcMip);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dstFBO);
		glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, d, (GLint)r.dstMip);
		glBlitFramebuffer((GLint)r.srcX, (GLint)r.srcY, (GLint)(r.srcX + r.width), (GLint)(r.srcY + r.height),
						  (GLint)r.dstX, (GLint)r.dstY, (GLint)(r.dstX + r.width), (GLint)(r.dstY + r.height),
						  GL_COLOR_BUFFER_BIT, GL_NEAREST);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
		glDeleteFramebuffers(1, &srcFBO);
		glDeleteFramebuffers(1, &dstFBO);
#else
		glCopyImageSubData(s, GL_TEXTURE_2D, (GLint)r.srcMip, (GLint)r.srcX, (GLint)r.srcY, (GLint)r.srcZ, d,
						   GL_TEXTURE_2D, (GLint)r.dstMip, (GLint)r.dstX, (GLint)r.dstY, (GLint)r.dstZ,
						   (GLsizei)r.width, (GLsizei)r.height, (GLsizei)r.depth);
#endif
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_BlitTexture(NkTextureHandle src, NkTextureHandle dst, const NkTextureCopyRegion &r,
											   NkFilter filter) {
		GLuint srcFBO = 0, dstFBO = 0;
		glGenFramebuffers(1, &srcFBO);
		glGenFramebuffers(1, &dstFBO);

		GLuint srcId = NkOpenglGetTextureID(mDev, src.id);
		GLuint dstId = NkOpenglGetTextureID(mDev, dst.id);

#if defined(NK_OPENGL_ES)
		glBindFramebuffer(GL_READ_FRAMEBUFFER, srcFBO);
		glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, srcId, (GLint)r.srcMip);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dstFBO);
		glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, dstId, (GLint)r.dstMip);
		glBlitFramebuffer((GLint)r.srcX, (GLint)r.srcY, (GLint)(r.srcX + r.width), (GLint)(r.srcY + r.height),
						  (GLint)r.dstX, (GLint)r.dstY, (GLint)(r.dstX + r.width), (GLint)(r.dstY + r.height),
						  GL_COLOR_BUFFER_BIT, filter == NkFilter::NK_Filter_Nearest ? GL_NEAREST : GL_LINEAR);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
#else
		glNamedFramebufferTexture(srcFBO, GL_COLOR_ATTACHMENT0, srcId, (GLint)r.srcMip);
		glNamedFramebufferTexture(dstFBO, GL_COLOR_ATTACHMENT0, dstId, (GLint)r.dstMip);
		glBlitNamedFramebuffer(srcFBO, dstFBO, (GLint)r.srcX, (GLint)r.srcY, (GLint)(r.srcX + r.width),
							   (GLint)(r.srcY + r.height), (GLint)r.dstX, (GLint)r.dstY, (GLint)(r.dstX + r.width),
							   (GLint)(r.dstY + r.height), GL_COLOR_BUFFER_BIT,
							   filter == NkFilter::NK_Filter_Nearest ? GL_NEAREST : GL_LINEAR);
#endif

		glDeleteFramebuffers(1, &srcFBO);
		glDeleteFramebuffers(1, &dstFBO);
	}

	// =============================================================================
	void NkOpenGLCommandBuffer::GL_GenerateMipmaps(NkTextureHandle tex) {
		GLuint id = NkOpenglGetTextureID(mDev, tex.id);
#if defined(NK_OPENGL_ES)
		glBindTexture(GL_TEXTURE_2D, id);
		glGenerateMipmap(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, 0);
#else
		glGenerateTextureMipmap(id);
#endif
	}

} // namespace nkentseu