// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVulkanCommandBuffer.cpp
// =============================================================================
#ifdef NK_RHI_VK_ENABLED
#include "NkVulkanCommandBuffer.h"
#include "NkVulkanDevice.h"
#include <cstring>
#include "NKContainers/Sequential/NkVector.h"
#include "NKLogger/NkLog.h" // ClearBuffer : un refus doit se voir, pas se taire

#include "NKPlatform/NkPlatformDetect.h"

#ifdef VK_USE_PLATFORM_ANDROID_KHR
#ifdef NKENTSEU_PLATFORM_ANDROID
#include <vulkan/vulkan_android.h>
#include <android/native_window.h>
#endif
#endif

namespace nkentseu {

	NkVulkanCommandBuffer::NkVulkanCommandBuffer(NkVulkanDevice *dev, NkCommandBufferType type)
		: mDev(dev), mType(type) {
		VkCommandPoolCreateInfo cpci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
		cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		cpci.queueFamilyIndex = dev->GetGraphicsQueueFamilyIndex();
		vkCreateCommandPool(dev->GetVkDevice(), &cpci, nullptr, &mPool);

		VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
		ai.commandPool = mPool;
		ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		ai.commandBufferCount = 1;
		vkAllocateCommandBuffers(dev->GetVkDevice(), &ai, &mCmdBuf);
	}

	NkVulkanCommandBuffer::~NkVulkanCommandBuffer() {
		if (mCmdBuf)
			vkFreeCommandBuffers(mDev->GetVkDevice(), mPool, 1, &mCmdBuf);
		if (mPool)
			vkDestroyCommandPool(mDev->GetVkDevice(), mPool, nullptr);
	}

	bool NkVulkanCommandBuffer::Begin() {
		if (mCmdBuf == VK_NULL_HANDLE)
			return false;
		VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
		bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
		if (vkBeginCommandBuffer(mCmdBuf, &bi) != VK_SUCCESS) {
			mRecording = false;
			return false;
		}
		mRecording = true;
		mRejectedSets = 0; //
		mPassRejected = false;
		if (mDev) // (18/11/2026) le chrono GPU : la remise a zero de la tranche de l'image, hors passe de rendu
			mDev->VkChronoDebutCommandes(mCmdBuf);
		return true;
	}

	// (18/11/2026) le chrono GPU : pair = debut du chrono idx / 2, impair = sa fin
	void NkVulkanCommandBuffer::WriteTimestamp(uint32 idx) {
		if (mDev && mRecording)
			mDev->VkChronoEcrire(mCmdBuf, idx);
	}

	void NkVulkanCommandBuffer::End() {
		vkEndCommandBuffer(mCmdBuf);
		mRecording = false;
	}

	void NkVulkanCommandBuffer::Reset() {
		vkResetCommandBuffer(mCmdBuf, 0);
		mRecording = false;
	}

	// ── Render Pass ───────────────────────────────────────────────────────────────
	bool NkVulkanCommandBuffer::BeginRenderPass(NkRenderPassHandle rp, NkFramebufferHandle fb, const NkRect2D &area) {
		if (!mRecording || !fb.IsValid())
			return false;
		const VkFramebuffer vkFb = mDev->GetVkFB(fb.id);
		if (vkFb == VK_NULL_HANDLE)
			return false;
		// (02/12/2026) une cible detruite encore liee : la passe est REFUSEE (le VkFramebuffer garde une vue
		// liberee) ; ses traces sont sautes et EndRenderPass ne ferme rien. NkOrphanBindings.h.
		if (!mDev->FramebufferUsable(fb.id)) {
			mPassRejected = true;
			return false;
		}

		// Fallback : si l'appelant passe un renderPass null, on utilise celui
		// associe au framebuffer (stocke a sa creation). C'est la convention
		// OpenGL "le fb porte son rp implicite", qu'on duplique en Vulkan pour
		// que les sous-systemes ecrits "GL-style" (NkShadowSystem, NkRender2D)
		// n'aient pas a propager le rp explicitement.
		VkRenderPass vkRp = rp.IsValid() ? mDev->GetVkRP(rp.id) : VK_NULL_HANDLE;
		if (vkRp == VK_NULL_HANDLE) {
			vkRp = mDev->GetVkFramebufferRenderPass(fb.id);
		}
		if (vkRp == VK_NULL_HANDLE)
			return false;

		VkClearValue clears[9];
		// Si rp explicite : on utilise ses metadata. Sinon on prend celles du fb
		// (qui matchent le RP utilise pour creer le fb -> coherent avec vkRp ci-dessus).
		const uint32 colorCount =
			rp.IsValid() ? mDev->GetVkRenderPassColorCount(rp.id) : mDev->GetVkFramebufferColorCount(fb.id);
		const bool hasDepth =
			rp.IsValid() ? mDev->GetVkRenderPassHasDepth(rp.id) : mDev->GetVkFramebufferHasDepth(fb.id);
		uint32 clearCount = colorCount + (hasDepth ? 1u : 0u);
		if (clearCount > 9u)
			clearCount = 9u;
		for (uint32 i = 0; i < clearCount; ++i) {
			clears[i].color = {{mClearColor[0], mClearColor[1], mClearColor[2], mClearColor[3]}};
		}
		if (hasDepth && clearCount > 0) {
			clears[colorCount].depthStencil = {mClearDepth, mClearStencil};
		}

		VkRenderPassBeginInfo rpbi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
		rpbi.renderPass = vkRp;
		rpbi.framebuffer = vkFb;
		rpbi.renderArea.offset.x = area.x;
		rpbi.renderArea.offset.y = area.y;
		rpbi.renderArea.extent.width = area.width > 0 ? static_cast<uint32>(area.width) : 0u;
		rpbi.renderArea.extent.height = area.height > 0 ? static_cast<uint32>(area.height) : 0u;
		if (rpbi.renderArea.extent.width == 0 || rpbi.renderArea.extent.height == 0)
			return false;
		rpbi.clearValueCount = clearCount;
		rpbi.pClearValues = clearCount > 0 ? clears : nullptr;
		vkCmdBeginRenderPass(mCmdBuf, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
		// (12/11/2026, MSAA) les echantillons de la passe : BindGraphicsPipeline y accorde le pipeline
		mPasseHandle = rp.IsValid() ? rp : mDev->GetFramebufferRenderPass(fb);
		mPassSamples = rp.IsValid() ? mDev->GetVkRenderPassSamples(rp.id) : mDev->GetVkFramebufferSamples(fb.id);
		return true;
	}

	void NkVulkanCommandBuffer::EndRenderPass() {
		if (mPassRejected) { // la passe refusee n'a rien ouvert
			mPassRejected = false;
			return;
		}
		vkCmdEndRenderPass(mCmdBuf);
	}

	// ── Viewport & Scissor ────────────────────────────────────────────────────────
	void NkVulkanCommandBuffer::SetViewport(const NkViewport &vp) {
		VkViewport v = vp.flipY ? VkViewport{vp.x, vp.y + vp.height, vp.width, -vp.height, vp.minDepth, vp.maxDepth}
								: VkViewport{vp.x, vp.y, vp.width, vp.height, vp.minDepth, vp.maxDepth};
		vkCmdSetViewport(mCmdBuf, 0, 1, &v);
	}

	void NkVulkanCommandBuffer::SetViewports(const NkViewport *vps, uint32 n) {
		NkVector<VkViewport> v(n);
		for (uint32 i = 0; i < n; i++) {
			v[i] = vps[i].flipY
					   ? VkViewport{vps[i].x,		vps[i].y + vps[i].height, vps[i].width,
									-vps[i].height, vps[i].minDepth,		  vps[i].maxDepth}
					   : VkViewport{vps[i].x, vps[i].y, vps[i].width, vps[i].height, vps[i].minDepth, vps[i].maxDepth};
		}
		vkCmdSetViewport(mCmdBuf, 0, n, v.Data());
	}

	void NkVulkanCommandBuffer::SetScissor(const NkRect2D &r) {
		VkRect2D sc{};
		sc.offset.x = r.x;
		sc.offset.y = r.y;
		sc.extent.width = r.width > 0 ? static_cast<uint32>(r.width) : 0u;
		sc.extent.height = r.height > 0 ? static_cast<uint32>(r.height) : 0u;
		vkCmdSetScissor(mCmdBuf, 0, 1, &sc);
	}

	void NkVulkanCommandBuffer::SetScissors(const NkRect2D *r, uint32 n) {
		NkVector<VkRect2D> v(n);
		for (uint32 i = 0; i < n; i++) {
			v[i].offset.x = r[i].x;
			v[i].offset.y = r[i].y;
			v[i].extent.width = r[i].width > 0 ? static_cast<uint32>(r[i].width) : 0u;
			v[i].extent.height = r[i].height > 0 ? static_cast<uint32>(r[i].height) : 0u;
		}
		vkCmdSetScissor(mCmdBuf, 0, n, v.Data());
	}

	// ── Pipeline ──────────────────────────────────────────────────────────────────
	//
	// 🔴 UN PIPELINE INTROUVABLE NE SE LIE PAS. Jusqu'au 2026-09-07, ces deux
	// fonctions passaient le resultat de `GetVkPipeline(p.id)` a
	// `vkCmdBindPipeline` SANS LE REGARDER : sur un handle inconnu, la valeur est
	// `VK_NULL_HANDLE`, et lier un pipeline nul est un COMPORTEMENT INDEFINI en
	// Vulkan. Ce n'etait pas theorique — `NkVFXSystem::RenderDecals` lie
	// `mPipeDecal`, qui nait invalide (aucun shader ne lui est assigne), et il le
	// fait AVANT meme de verifier qu'il y a un decal a dessiner.
	//
	// Portee mesuree avant de toucher au socle, sur les quatre dorsaux et les cinq
	// points d'entree `Bind*` : DX12 les garde tous les cinq, DX11 trois sur cinq,
	// **Vulkan et OpenGL aucun**. C'est donc un alignement sur le contrat que DX12
	// tient deja, pas une invention.
	//
	// ⚠️ LE REFUS SE DIT UNE FOIS, PAS A CHAQUE IMAGE. Ces fonctions sont dans le
	// chemin le plus chaud du moteur — une ligne de journal par tirage coute des
	// centaines de fois un `printf` et noierait le journal qu'on essaie de rendre
	// lisible. Un temoin qui se declenche une fois nomme le defaut ; repete
	// soixante fois par seconde, il l'enterre.
	void NkVulkanCommandBuffer::BindGraphicsPipeline(NkPipelineHandle p) {
		// (12/11/2026, MSAA) un pipeline cree pour d'autres echantillons que ceux de la passe courante : sa
		// variante a ces echantillons (creee une fois par le dorsal) -- en 1x partout, rien ne change
		if (mPassSamples > 1 || mDev->GetVkPipelineSamples(p.id) > 1)
			if (mDev->GetVkPipelineSamples(p.id) != mPassSamples)
				p = mDev->PipelineSampleVariant(p, mPassSamples, mPasseHandle);
		const VkPipeline vkp = mDev->GetVkPipeline(p.id);
		if (vkp == VK_NULL_HANDLE) {
			static bool reported = false;
			if (!reported) {
				reported = true;
				logger.Errorf("[NkRHI_VK][ERR] BindGraphicsPipeline : pipeline id=%llu INTROUVABLE — non lie. "
							  "Lier VK_NULL_HANDLE est un comportement indefini ; le tirage qui suit "
							  "ne dessinera rien. (dit une seule fois)\n",
							  (unsigned long long)p.id);
			}
			return;
		}
		mBoundLayout = mDev->GetVkPipelineLayout(p.id);
		mIsCompute = false;
		vkCmdBindPipeline(mCmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS, vkp);
	}

	void NkVulkanCommandBuffer::BindComputePipeline(NkPipelineHandle p) {
		const VkPipeline vkp = mDev->GetVkPipeline(p.id);
		if (vkp == VK_NULL_HANDLE) {
			static bool reported = false;
			if (!reported) {
				reported = true;
				logger.Errorf("[NkRHI_VK][ERR] BindComputePipeline : pipeline id=%llu INTROUVABLE — non lie. "
							  "(dit une seule fois)\n",
							  (unsigned long long)p.id);
			}
			return;
		}
		mBoundLayout = mDev->GetVkPipelineLayout(p.id);
		mIsCompute = true;
		vkCmdBindPipeline(mCmdBuf, VK_PIPELINE_BIND_POINT_COMPUTE, vkp);
	}

	void NkVulkanCommandBuffer::BindDescriptorSet(NkDescSetHandle set, uint32 idx, uint32 *off, uint32 cnt) {
		// (02/12/2026) un jeu qui lie une ressource detruite est REFUSE (jamais lie : sa vue est liberee) ; les
		// traces qui suivent sont sautes jusqu'a une liaison saine au meme indice. NkOrphanBindings.h.
		const uint32 bit = idx < 32 ? (1u << idx) : 0u;
		if (!mDev->SetUsable(set.id)) {
			mRejectedSets |= bit;
			return;
		}
		mRejectedSets &= ~bit;
		VkDescriptorSet ds = mDev->GetVkDescSet(set.id);
		auto bp = mIsCompute ? VK_PIPELINE_BIND_POINT_COMPUTE : VK_PIPELINE_BIND_POINT_GRAPHICS;
		vkCmdBindDescriptorSets(mCmdBuf, bp, mBoundLayout, idx, 1, &ds, cnt, off);
	}

	void NkVulkanCommandBuffer::PushConstants(NkShaderStage stages, uint32 offset, uint32 size, const void *data) {
		// Conversion exhaustive : sinon NK_SLStage_All_Graphics (qui inclut GEOMETRY +
		// TESS_*) ne se traduisait qu'en VERTEX|FRAGMENT, ne matchant pas un
		// range pipeline declare avec NK_SLStage_All_Graphics -> validation error
		// VUID-vkCmdPushConstants-offset-01796.
		VkShaderStageFlags vkStages = 0;
		const uint32 s = (uint32)stages;
		if (s & (uint32)NkShaderStage::NK_SLStage_Vertex)
			vkStages |= VK_SHADER_STAGE_VERTEX_BIT;
		if (s & (uint32)NkShaderStage::NK_SLStage_Fragment)
			vkStages |= VK_SHADER_STAGE_FRAGMENT_BIT;
		if (s & (uint32)NkShaderStage::NK_SLStage_Geometry)
			vkStages |= VK_SHADER_STAGE_GEOMETRY_BIT;
		if (s & (uint32)NkShaderStage::NK_SLStage_Tess_Ctrl)
			vkStages |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
		if (s & (uint32)NkShaderStage::NK_SLStage_Tess_Eval)
			vkStages |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
		if (s & (uint32)NkShaderStage::NK_SLStage_Compute)
			vkStages |= VK_SHADER_STAGE_COMPUTE_BIT;
		if (vkStages == 0)
			vkStages = VK_SHADER_STAGE_ALL;
		vkCmdPushConstants(mCmdBuf, mBoundLayout, vkStages, offset, size, data);
	}

	void NkVulkanCommandBuffer::UpdateBuffer(NkBufferHandle buf, uint64 dstOffset, uint64 size, const void *data) {
		// vkCmdUpdateBuffer : limite a 64 KiB, alignement 4. Ideal pour les UBOs
		// per-draw (tailles typiques < 256B). Au-dela, il faudra passer par un
		// staging buffer + vkCmdCopyBuffer.
		VkBuffer b = mDev->GetVkBuffer(buf.id);
		if (b != VK_NULL_HANDLE) {
			vkCmdUpdateBuffer(mCmdBuf, b, (VkDeviceSize)dstOffset, (VkDeviceSize)size, data);
		}
	}

	// ── Vertex / Index ────────────────────────────────────────────────────────────
	void NkVulkanCommandBuffer::BindVertexBuffer(uint32 binding, NkBufferHandle buf, uint64 off) {
		VkBuffer b = mDev->GetVkBuffer(buf.id);
		VkDeviceSize vkOff = static_cast<VkDeviceSize>(off);
		vkCmdBindVertexBuffers(mCmdBuf, binding, 1, &b, &vkOff);
	}

	void NkVulkanCommandBuffer::BindVertexBuffers(uint32 first, const NkBufferHandle *bufs, const uint64 *offs,
												  uint32 n) {
		NkVector<VkBuffer> vb;
		vb.Resize(static_cast<NkVector<VkBuffer>::SizeType>(n));
		NkVector<VkDeviceSize> vo;
		vo.Resize(static_cast<NkVector<VkDeviceSize>::SizeType>(n), VkDeviceSize(0));
		for (uint32 i = 0; i < n; i++) {
			vb[i] = mDev->GetVkBuffer(bufs[i].id);
			vo[i] = offs[i];
		}
		vkCmdBindVertexBuffers(mCmdBuf, first, n, vb.Data(), vo.Data());
	}

	void NkVulkanCommandBuffer::BindIndexBuffer(NkBufferHandle buf, NkIndexFormat fmt, uint64 off) {
		vkCmdBindIndexBuffer(mCmdBuf, mDev->GetVkBuffer(buf.id), off,
							 fmt == NkIndexFormat::NK_IndexFormat_Uint16 ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32);
	}

	// ── Draw (les publiques comptent dans NkICommandBuffer, patron NVI) ──────────
	// (02/12/2026) chaque trace et chaque envoi est saute tant qu'un jeu refuse ou une passe refusee tient
	void NkVulkanCommandBuffer::DrawImpl(uint32 v, uint32 i, uint32 fv, uint32 fi) {
		if (mRejectedSets != 0 || mPassRejected)
			return;
		vkCmdDraw(mCmdBuf, v, i, fv, fi);
	}

	void NkVulkanCommandBuffer::DrawIndexedImpl(uint32 idx, uint32 inst, uint32 fi, int32 vo, uint32 fInst) {
		if (mRejectedSets != 0 || mPassRejected)
			return;
		vkCmdDrawIndexed(mCmdBuf, idx, inst, fi, vo, fInst);
	}

	void NkVulkanCommandBuffer::DrawIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) {
		if (mRejectedSets != 0 || mPassRejected)
			return;
		vkCmdDrawIndirect(mCmdBuf, mDev->GetVkBuffer(buf.id), off, cnt, stride);
	}

	void NkVulkanCommandBuffer::DrawIndexedIndirectImpl(NkBufferHandle buf, uint64 off, uint32 cnt, uint32 stride) {
		if (mRejectedSets != 0 || mPassRejected)
			return;
		vkCmdDrawIndexedIndirect(mCmdBuf, mDev->GetVkBuffer(buf.id), off, cnt, stride);
	}

	// ── Compute ───────────────────────────────────────────────────────────────────
	void NkVulkanCommandBuffer::Dispatch(uint32 gx, uint32 gy, uint32 gz) {
		if (mRejectedSets != 0)
			return;
		vkCmdDispatch(mCmdBuf, gx, gy, gz);
	}

	void NkVulkanCommandBuffer::DispatchIndirect(NkBufferHandle buf, uint64 off) {
		if (mRejectedSets != 0)
			return;
		vkCmdDispatchIndirect(mCmdBuf, mDev->GetVkBuffer(buf.id), off);
	}

	// ── Copies ────────────────────────────────────────────────────────────────────
	void NkVulkanCommandBuffer::CopyBuffer(NkBufferHandle s, NkBufferHandle d, const NkBufferCopyRegion &r) {
		VkBufferCopy cp{r.srcOffset, r.dstOffset, r.size};
		vkCmdCopyBuffer(mCmdBuf, mDev->GetVkBuffer(s.id), mDev->GetVkBuffer(d.id), 1, &cp);
	}

	// ── Remplissage (ClearBuffer) ────────────────────────────────────────────────
	// SEULE surcharge de `ClearBuffer` du depot a ce jour (2026-08-16). Le corps de
	// base de NkICommandBuffer journalise « non implemente » : les cinq autres
	// backends se signalent au lieu de mentir silencieusement.
	//
	// Contraintes de `vkCmdFillBuffer`, honorees ici plutot que supposees :
	//   - hors render pass (nos appelants enregistrent sur un command buffer
	//     compute ou transfert) ;
	//   - `offset` multiple de 4 ; `size` multiple de 4, ou VK_WHOLE_SIZE ;
	//   - le tampon doit porter TRANSFER_DST — c'est le cas de TOUS les tampons
	//     NKRHI (NkVulkanDevice.cpp:1067 pose TRANSFER_SRC | TRANSFER_DST sans
	//     condition), donc aucun appelant n'a a le demander.
	// VK_WHOLE_SIZE vaut ~0ULL, soit exactement le defaut UINT64_MAX de l'interface.
	void NkVulkanCommandBuffer::ClearBuffer(NkBufferHandle buffer, uint32 value, uint64 offset, uint64 size) {
		VkBuffer vb = mDev->GetVkBuffer(buffer.id);
		if (vb == VK_NULL_HANDLE) {
			logger.Warnf("[NkRHI_VK] ClearBuffer : tampon %llu introuvable, RIEN n'a ete mis a zero.",
						 (unsigned long long)buffer.id);
			return;
		}
		// Un alignement non respecte est un comportement indefini cote Vulkan. On
		// refuse plutot que de remplir « presque » la bonne plage : un clear partiel
		// silencieux serait exactement le defaut qu'on vient de corriger. Et on le
		// DIT — un refus muet vaut le no-op qu'on remplace.
		if ((offset % 4) != 0 || (size != UINT64_MAX && (size % 4) != 0)) {
			logger.Warnf("[NkRHI_VK] ClearBuffer REFUSE : offset=%llu et size=%llu doivent etre multiples de 4 "
						 "(vkCmdFillBuffer). RIEN n'a ete mis a zero.",
						 (unsigned long long)offset, (unsigned long long)size);
			return;
		}
		vkCmdFillBuffer(mCmdBuf, vb, offset, (size == UINT64_MAX) ? VK_WHOLE_SIZE : size, value);
	}

	void NkVulkanCommandBuffer::CopyBufferToTexture(NkBufferHandle s, NkTextureHandle d,
													const NkBufferTextureCopyRegion &r) {
		VkBufferImageCopy cp{};
		cp.bufferOffset = r.bufferOffset;
		cp.bufferRowLength = r.bufferRowPitch;
		cp.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, r.mipLevel, r.arrayLayer, 1};
		cp.imageOffset = {(int32)r.x, (int32)r.y, (int32)r.z};
		cp.imageExtent = {r.width, r.height, r.depth > 0 ? r.depth : 1};
		vkCmdCopyBufferToImage(mCmdBuf, mDev->GetVkBuffer(s.id), mDev->GetVkImage(d.id),
							   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
	}

	void NkVulkanCommandBuffer::CopyTextureToBuffer(NkTextureHandle s, NkBufferHandle d,
													const NkBufferTextureCopyRegion &r) {
		VkBufferImageCopy cp{};
		cp.bufferOffset = r.bufferOffset;
		cp.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, r.mipLevel, r.arrayLayer, 1};
		cp.imageOffset = {(int32)r.x, (int32)r.y, (int32)r.z};
		cp.imageExtent = {r.width, r.height, r.depth > 0 ? r.depth : 1};
		vkCmdCopyImageToBuffer(mCmdBuf, mDev->GetVkImage(s.id), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
							   mDev->GetVkBuffer(d.id), 1, &cp);
	}

	void NkVulkanCommandBuffer::CopyTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r) {
		VkImageCopy cp{};
		cp.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, r.srcMip, r.srcLayer, 1};
		cp.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, r.dstMip, r.dstLayer, 1};
		cp.srcOffset = {(int32)r.srcX, (int32)r.srcY, (int32)r.srcZ};
		cp.dstOffset = {(int32)r.dstX, (int32)r.dstY, (int32)r.dstZ};
		cp.extent = {r.width, r.height, r.depth > 0 ? r.depth : 1};
		vkCmdCopyImage(mCmdBuf, mDev->GetVkImage(s.id), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, mDev->GetVkImage(d.id),
					   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
	}

	void NkVulkanCommandBuffer::BlitTexture(NkTextureHandle s, NkTextureHandle d, const NkTextureCopyRegion &r,
											NkFilter filter) {
		VkImageBlit blit{};
		blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, r.srcMip, r.srcLayer, 1};
		blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, r.dstMip, r.dstLayer, 1};
		blit.srcOffsets[0] = {(int32)r.srcX, (int32)r.srcY, (int32)r.srcZ};
		blit.srcOffsets[1] = {(int32)(r.srcX + r.width), (int32)(r.srcY + r.height),
							  (int32)(r.srcZ + (r.depth > 0 ? r.depth : 1))};
		blit.dstOffsets[0] = {(int32)r.dstX, (int32)r.dstY, (int32)r.dstZ};
		blit.dstOffsets[1] = {(int32)(r.dstX + r.width), (int32)(r.dstY + r.height),
							  (int32)(r.dstZ + (r.depth > 0 ? r.depth : 1))};
		vkCmdBlitImage(mCmdBuf, mDev->GetVkImage(s.id), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, mDev->GetVkImage(d.id),
					   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit,
					   filter == NkFilter::NK_Filter_Nearest ? VK_FILTER_NEAREST : VK_FILTER_LINEAR);
	}

	// ── Barriers ──────────────────────────────────────────────────────────────────
	void NkVulkanCommandBuffer::Barrier(const NkBufferBarrier *bb, uint32 bc, const NkTextureBarrier *tb, uint32 tc) {
		NkVector<VkBufferMemoryBarrier> bufBarriers;
		NkVector<VkImageMemoryBarrier> imgBarriers;
		VkPipelineStageFlags srcStage = 0, dstStage = 0;

		auto toAccess = [](NkResourceState s, bool write) -> VkAccessFlags {
			switch (s) {
				case NkResourceState::NK_ResourceState_Uniform_Buffer:
					return VK_ACCESS_UNIFORM_READ_BIT;
				case NkResourceState::NK_ResourceState_Unordered_Access:
					return write ? VK_ACCESS_SHADER_WRITE_BIT : VK_ACCESS_SHADER_READ_BIT;
				case NkResourceState::NK_ResourceState_Shader_Read:
					return VK_ACCESS_SHADER_READ_BIT;
				case NkResourceState::NK_ResourceState_Render_Target:
					return VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
				case NkResourceState::NK_ResourceState_Depth_Write:
					return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
				case NkResourceState::NK_ResourceState_Transfer_Src:
					return VK_ACCESS_TRANSFER_READ_BIT;
				case NkResourceState::NK_ResourceState_Transfer_Dst:
					return VK_ACCESS_TRANSFER_WRITE_BIT;
				default:
					return VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
			}
		};
		auto toStage = [](NkPipelineStage s) -> VkPipelineStageFlags {
			if ((uint32)s & (uint32)NkPipelineStage::NK_PipelineStage_Compute_Shader)
				return VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
			if ((uint32)s & (uint32)NkPipelineStage::NK_PipelineStage_Transfer)
				return VK_PIPELINE_STAGE_TRANSFER_BIT;
			if ((uint32)s & (uint32)NkPipelineStage::NK_PipelineStage_Fragment_Shader)
				return VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
			if ((uint32)s & (uint32)NkPipelineStage::NK_PipelineStage_Vertex_Shader)
				return VK_PIPELINE_STAGE_VERTEX_SHADER_BIT;
			return VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		};

		for (uint32 i = 0; i < bc; i++) {
			VkBufferMemoryBarrier b{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
			b.srcAccessMask = toAccess(bb[i].stateBefore, true);
			b.dstAccessMask = toAccess(bb[i].stateAfter, false);
			b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			b.buffer = mDev->GetVkBuffer(bb[i].buffer.id);
			b.offset = 0;
			b.size = VK_WHOLE_SIZE;
			bufBarriers.PushBack(b);
			srcStage |= toStage(bb[i].srcStage);
			dstStage |= toStage(bb[i].dstStage);
		}

		auto toLayout = [](NkResourceState s) -> VkImageLayout {
			switch (s) {
				// CRITIQUE : NK_UNDEFINED doit mapper UNDEFINED, sinon le default
				// GENERAL casse les transitions initiales. Une barrier oldLayout=
				// GENERAL alors que l'image est en COLOR_ATTACHMENT_OPTIMAL (apres
				// CreateTexture) corrompt le tracking interne du driver et invalide
				// silencieusement les writes du Geometry pass dans le HDR.
				case NkResourceState::NK_ResourceState_Undefined:
					return VK_IMAGE_LAYOUT_UNDEFINED;
				case NkResourceState::NK_ResourceState_Render_Target:
					return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
				case NkResourceState::NK_ResourceState_Depth_Write:
					return VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
				case NkResourceState::NK_ResourceState_Depth_Read:
					return VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
				case NkResourceState::NK_ResourceState_Shader_Read:
					return VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
				case NkResourceState::NK_ResourceState_Unordered_Access:
					return VK_IMAGE_LAYOUT_GENERAL;
				case NkResourceState::NK_ResourceState_Transfer_Src:
					return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
				case NkResourceState::NK_ResourceState_Transfer_Dst:
					return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
				case NkResourceState::NK_ResourceState_Present:
					return VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
				default:
					return VK_IMAGE_LAYOUT_GENERAL;
			}
		};

		for (uint32 i = 0; i < tc; i++) {
			VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
			b.oldLayout = toLayout(tb[i].stateBefore);
			b.newLayout = toLayout(tb[i].stateAfter);
			b.srcAccessMask = toAccess(tb[i].stateBefore, true);
			b.dstAccessMask = toAccess(tb[i].stateAfter, false);
			b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			b.image = mDev->GetVkImage(tb[i].texture.id);
			// L'aspect mask doit refleter le format reel de l'image, pas le
			// state cible. Une shadow atlas (D32_SFLOAT) en transition
			// SHADER_READ -> SHADER_READ utilise toujours DEPTH_BIT, jamais
			// COLOR_BIT (sinon VUID-VkImageMemoryBarrier-subresourceRange-09601).
			const NkTextureDesc imgDesc = mDev->GetTextureDesc(tb[i].texture.id);
			VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
			if (NkFormatIsDepth(imgDesc.format)) {
				aspect = NkFormatHasStencil(imgDesc.format) ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
															: VK_IMAGE_ASPECT_DEPTH_BIT;
			}
			b.subresourceRange = {
				aspect, tb[i].baseMip, tb[i].mipCount == UINT32_MAX ? VK_REMAINING_MIP_LEVELS : tb[i].mipCount,
				tb[i].baseLayer, tb[i].layerCount == UINT32_MAX ? VK_REMAINING_ARRAY_LAYERS : tb[i].layerCount};
			imgBarriers.PushBack(b);
			srcStage |= toStage(tb[i].srcStage);
			dstStage |= toStage(tb[i].dstStage);
		}

		if (srcStage == 0)
			srcStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		if (dstStage == 0)
			dstStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;

		vkCmdPipelineBarrier(mCmdBuf, srcStage, dstStage, 0, 0, nullptr, (uint32)bufBarriers.Size(),
							 bufBarriers.Empty() ? nullptr : bufBarriers.Data(), (uint32)imgBarriers.Size(),
							 imgBarriers.Empty() ? nullptr : imgBarriers.Data());
	}

	// ── Mip generation ────────────────────────────────────────────────────────────
	void NkVulkanCommandBuffer::GenerateMipmaps(NkTextureHandle tex, NkFilter f) {
		// Déléguer au device (utilise EndOneShot en interne)
		mDev->GenerateMipmaps(tex, f);
	}

	// ── Debug ─────────────────────────────────────────────────────────────────────
	void NkVulkanCommandBuffer::BeginDebugGroup(const char *name, float r, float g, float b) {
		// Nécessite VK_EXT_debug_utils
		// VkDebugUtilsLabelEXT label{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT};
		// label.pLabelName=name; label.color[0]=r;label.color[1]=g;label.color[2]=b;label.color[3]=1.f;
		// vkCmdBeginDebugUtilsLabelEXT(mCmdBuf,&label);
		(void)name;
		(void)r;
		(void)g;
		(void)b;
	}

	void NkVulkanCommandBuffer::EndDebugGroup() {
		// vkCmdEndDebugUtilsLabelEXT(mCmdBuf);
	}

	void NkVulkanCommandBuffer::InsertDebugLabel(const char *name) {
		(void)name;
	}

} // namespace nkentseu
#endif // NK_RHI_VK_ENABLED
