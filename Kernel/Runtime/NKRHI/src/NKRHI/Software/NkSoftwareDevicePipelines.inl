/**
 * @file NkSoftwareDevicePipelines.inl
 * @brief Les pipelines du périphérique logiciel (graphique et calcul), les passes de rendu, les framebuffers, les
 *        ensembles de descripteurs et la création des tampons de commandes.
 * @note Morceau de NkSoftwareDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkSoftwareDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Pipelines
	// =============================================================================
	NkPipelineHandle NkSoftwareDevice::CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		NkSWPipeline p;
		p.shaderId = d.shader.id;
		p.isCompute = false;
		p.depthTest = d.depthStencil.depthTestEnable;
		p.depthWrite = d.depthStencil.depthWriteEnable;
		p.depthOp = d.depthStencil.depthCompareOp;
		// v4 : on respecte le cullMode demandé (le cœur swraster gère le winding, y-down).
		p.cullMode = d.rasterizer.cullMode;
		p.frontFace = d.rasterizer.frontFace;
		p.topology = d.topology;
		p.vertexStride = d.vertexLayout.bindings.Size() > 0 ? d.vertexLayout.bindings[0].stride : 0;
		if (d.blend.attachments.Size() > 0) {
			p.blendEnable = d.blend.attachments[0].blendEnable;
			p.srcColor = d.blend.attachments[0].srcColor;
			p.dstColor = d.blend.attachments[0].dstColor;
		}
		uint64 hid = NextId();
		mPipelines[hid] = p;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	NkPipelineHandle NkSoftwareDevice::CreateComputePipeline(const NkComputePipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		NkSWPipeline p;
		p.shaderId = d.shader.id;
		p.isCompute = true;
		uint64 hid = NextId();
		mPipelines[hid] = p;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	void NkSoftwareDevice::DestroyPipeline(NkPipelineHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mPipelines.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Render Passes & Framebuffers
	// =============================================================================
	NkRenderPassHandle NkSoftwareDevice::CreateRenderPass(const NkRenderPassDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mRenderPasses[hid] = {d};
		NkRenderPassHandle h;
		h.id = hid;
		return h;
	}

	void NkSoftwareDevice::DestroyRenderPass(NkRenderPassHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mRenderPasses.Erase(h.id);
		h.id = 0;
	}

	NkFramebufferHandle NkSoftwareDevice::CreateFramebuffer(const NkFramebufferDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);

		NkSWFramebuffer fb;
		fb.colorId = d.colorAttachments.Size() > 0 ? d.colorAttachments[0].id : 0;
		fb.depthId = d.depthAttachment.id;
		fb.w = d.width;
		fb.h = d.height;

		uint64 hid = NextId();
		mFramebuffers[hid] = fb;

		NkFramebufferHandle h;
		h.id = hid;
		return h;
	}

	void NkSoftwareDevice::DestroyFramebuffer(NkFramebufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mFramebuffers.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Descriptor Sets
	// =============================================================================
	NkDescSetHandle NkSoftwareDevice::CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mDescLayouts[hid] = {d};
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkSoftwareDevice::DestroyDescriptorSetLayout(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mDescLayouts.Erase(h.id);
		h.id = 0;
	}

	NkDescSetHandle NkSoftwareDevice::AllocateDescriptorSet(NkDescSetHandle layout) {
		threading::NkScopedLockMutex lock(mMutex);
		NkSWDescSet ds;
		uint64 hid = NextId();
		mDescSets[hid] = ds;
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkSoftwareDevice::FreeDescriptorSet(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mDescSets.Erase(h.id);
		h.id = 0;
	}

	void NkSoftwareDevice::UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 n) {
		threading::NkScopedLockMutex lock(mMutex);
		for (uint32 i = 0; i < n; i++) {
			auto &w = writes[i];
			auto *sit = mDescSets.Find(w.set.id);
			if (!sit)
				continue;
			NkSWDescSet::Binding b{w.binding, w.type, w.buffer.id, w.texture.id, w.sampler.id};
			bool found = false;
			for (auto &e : sit->bindings)
				if (e.slot == w.binding) {
					e = b;
					found = true;
					break;
				}
			if (!found)
				sit->bindings.PushBack(b);
		}
	}

	// =============================================================================
	// Command Buffers
	// =============================================================================
	NkICommandBuffer *NkSoftwareDevice::CreateCommandBuffer(NkCommandBufferType t) {
		return nkentseu::memory::NkGetDefaultAllocator().New<NkSoftwareCommandBuffer>(this, t);
	}

	void NkSoftwareDevice::DestroyCommandBuffer(NkICommandBuffer *&cb) {
		nkentseu::memory::NkGetDefaultAllocator().Delete(cb);
		cb = nullptr;
	}

