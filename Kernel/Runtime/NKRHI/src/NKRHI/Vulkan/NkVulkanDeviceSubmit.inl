/**
 * @file NkVulkanDeviceSubmit.inl
 * @brief La soumission du périphérique Vulkan : tampons de commandes, envoi, soumission avec présentation,
 *        barrières (fences), chrono GPU par requêtes d'horodatage, début et fin d'image, redimensionnement.
 * @note Morceau de NkVulkanDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkVulkanDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Command Buffers
	// =============================================================================
	NkICommandBuffer *NkVulkanDevice::CreateCommandBuffer(NkCommandBufferType t) {
		return nkentseu::memory::NkGetDefaultAllocator().New<NkVulkanCommandBuffer>(this, t);
	}

	void NkVulkanDevice::DestroyCommandBuffer(NkICommandBuffer *&cb) {
		nkentseu::memory::NkGetDefaultAllocator().Delete(cb);
		cb = nullptr;
	}

	// =============================================================================
	// Submit
	// =============================================================================
	void NkVulkanDevice::Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) {
		NkVector<VkCommandBuffer> vkcbs;
		for (uint32 i = 0; i < n; i++) {
			auto *vk = dynamic_cast<NkVulkanCommandBuffer *>(cbs[i]);
			if (vk)
				vkcbs.PushBack(vk->GetVkCommandBuffer());
		}
		VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
		si.commandBufferCount = (uint32)vkcbs.Size();
		si.pCommandBuffers = vkcbs.Data();
		VkFence vkFence = VK_NULL_HANDLE;
		if (fence.IsValid()) {
			auto it = mFences.Find(fence.id);
			if (it)
				vkFence = it->fence;
		}
		// (02/12/2026, demande de noyaux-vitesse) le retour LU (avant : ignore) : CheckResult
		CheckResult("vkQueueSubmit (Submit)", vkQueueSubmit(mGraphicsQueue, 1, &si, vkFence));
	}

	void NkVulkanDevice::SubmitAndPresent(NkICommandBuffer *cb) {
		if (!mFrameAcquired || mSwapchain == VK_NULL_HANDLE || cb == nullptr)
			return;

		auto &frame = mFrames[mFrameIndex];
		auto *vkcb = dynamic_cast<NkVulkanCommandBuffer *>(cb);
		VkCommandBuffer cmdBuf = vkcb ? vkcb->GetVkCommandBuffer() : VK_NULL_HANDLE;
		if (cmdBuf == VK_NULL_HANDLE)
			return;

		// Fence must be unsignaled before vkQueueSubmit.
		vkResetFences(mDevice, 1, &frame.inFlightFence);

		VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
		si.waitSemaphoreCount = 1;
		si.pWaitSemaphores = &frame.imageAvailable;
		si.pWaitDstStageMask = &waitStage;
		si.commandBufferCount = 1;
		si.pCommandBuffers = &cmdBuf;
		si.signalSemaphoreCount = 1;
		si.pSignalSemaphores = &frame.renderFinished;
		if (CheckResult("vkQueueSubmit (SubmitAndPresent)",
						vkQueueSubmit(mGraphicsQueue, 1, &si, frame.inFlightFence)) != VK_SUCCESS) {
			return; // l'echec est nomme (GetDeviceError), plus un retour muet
		}

		VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
		pi.waitSemaphoreCount = 1;
		pi.pWaitSemaphores = &frame.renderFinished;
		pi.swapchainCount = 1;
		pi.pSwapchains = &mSwapchain;
		pi.pImageIndices = &mCurrentImageIdx;
		VkResult r = vkQueuePresentKHR(mPresentQueue, &pi);
		if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) {
			RecreateSwapchain(mWidth, mHeight);
		} else {
			CheckResult("vkQueuePresentKHR", r); //
		}

		// External command buffer is reused every frame. Keep submission serialized.
		CheckResult("vkWaitForFences (SubmitAndPresent)",
					vkWaitForFences(mDevice, 1, &frame.inFlightFence, VK_TRUE, UINT64_MAX)); //
		mFrameSubmitted = true;
	}

	// =============================================================================
	// Fence
	// =============================================================================
	NkFenceHandle NkVulkanDevice::CreateFence(bool signaled) {
		VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
		if (signaled)
			fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
		VkFence f = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateFence(mDevice, &fi, nullptr, &f));
		uint64 hid = NextId();
		mFences[hid] = {f};
		NkFenceHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyFence(NkFenceHandle &h) {
		auto it = mFences.Find(h.id);
		if (!it)
			return;
		vkDestroyFence(mDevice, it->fence, nullptr);
		mFences.Erase(h.id);
		h.id = 0;
	}

	bool NkVulkanDevice::WaitFence(NkFenceHandle f, uint64 to) {
		auto it = mFences.Find(f.id);
		if (!it)
			return false;
		// le retour LU ; avant : return vkWaitForFences(...) == VK_SUCCESS;
		return CheckResult("vkWaitForFences (WaitFence)", vkWaitForFences(mDevice, 1, &it->fence, VK_TRUE, to)) ==
			   VK_SUCCESS;
	}

	bool NkVulkanDevice::IsFenceSignaled(NkFenceHandle f) {
		auto it = mFences.Find(f.id);
		if (!it)
			return false;
		// le retour LU ; avant : return vkGetFenceStatus(mDevice, it->fence) == VK_SUCCESS;
		return CheckResult("vkGetFenceStatus (IsFenceSignaled)", vkGetFenceStatus(mDevice, it->fence)) == VK_SUCCESS;
	}

	void NkVulkanDevice::ResetFence(NkFenceHandle f) {
		auto it = mFences.Find(f.id);
		if (!it)
			return;
		vkResetFences(mDevice, 1, &it->fence);
	}

	void NkVulkanDevice::WaitIdle() {
		CheckResult("vkDeviceWaitIdle (WaitIdle)", vkDeviceWaitIdle(mDevice)); // avant : l'appel nu
	}

	// =============================================================================
	// Frame
	// =============================================================================
	// (18/11/2026) LE CHRONO GPU VULKAN (voir NkVulkanDevice.h). Une tranche de requetes par
	// image en vol ; la tranche est remise a zero par le premier tampon de commandes commence dans l'image (hors
	// passe de rendu : vkCmdResetQueryPool l'exige), lue apres l'attente de sa barriere (BeginFrame). Une requete ne
	// s'ecrit qu'une fois par remise a zero : un second debut du meme chrono dans la meme image est ignore.
	void NkVulkanDevice::VkChronoDebutCommandes(VkCommandBuffer cb) {
		if (mChronoPool == VK_NULL_HANDLE || cb == VK_NULL_HANDLE || mChronoSubmitted[mFrameIndex])
			return;
		vkCmdResetQueryPool(cb, mChronoPool, mFrameIndex * kNkVkChronos * 2u, kNkVkChronos * 2u);
		mChronoSubmitted[mFrameIndex] = true;
		mChronoBegins[mFrameIndex] = 0;
		mChronoEnds[mFrameIndex] = 0;
	}

	void NkVulkanDevice::VkChronoEcrire(VkCommandBuffer cb, uint32 idx) {
		const uint32 k = idx >> 1;
		if (cb == VK_NULL_HANDLE || k >= kNkVkChronos || mChronoRefuse)
			return;
		if (mChronoPool == VK_NULL_HANDLE) {
			// la premiere demande cree la reserve ; la mesure commence a l'image suivante (tranche remise a zero)
			VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
			qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
			qi.queryCount = MAX_FRAMES * kNkVkChronos * 2u;
			if (!mCaps.timestampQueries || vkCreateQueryPool(mDevice, &qi, nullptr, &mChronoPool) != VK_SUCCESS) {
				mChronoRefuse = true;
				mChronoPool = VK_NULL_HANDLE;
				NK_VK_LOG("chrono GPU absent : horodatages refuses par la carte (timestampComputeAndGraphics = %d)\n",
						  mCaps.timestampQueries ? 1 : 0);
				return;
			}
			VkPhysicalDeviceProperties pr{};
			vkGetPhysicalDeviceProperties(mPhysicalDevice, &pr);
			mChronoPeriodNs = (float64)pr.limits.timestampPeriod;
			for (uint32 f = 0; f < MAX_FRAMES; ++f)
				mChronoSubmitted[f] = false;
			return;
		}
		if (!mChronoSubmitted[mFrameIndex])
			return;
		const uint64 bit = 1ull << k;
		const bool end = (idx & 1u) != 0u;
		if (end ? ((mChronoEnds[mFrameIndex] & bit) || !(mChronoBegins[mFrameIndex] & bit))
				: (mChronoBegins[mFrameIndex] & bit))
			return;
		vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, mChronoPool,
							mFrameIndex * kNkVkChronos * 2u + idx);
		if (end)
			mChronoEnds[mFrameIndex] |= bit;
		else
			mChronoBegins[mFrameIndex] |= bit;
	}

	void NkVulkanDevice::ChronoCollect(uint32 slice) {
		if (mChronoPool == VK_NULL_HANDLE || slice >= MAX_FRAMES || !mChronoSubmitted[slice])
			return;
		const uint64 complets = mChronoBegins[slice] & mChronoEnds[slice];
		for (uint32 k = 0; k < kNkVkChronos; ++k) {
			if (!(complets & (1ull << k)))
				continue;
			uint64 v[2] = {0, 0};
			if (vkGetQueryPoolResults(mDevice, mChronoPool, slice * kNkVkChronos * 2u + 2u * k, 2u, sizeof(v), v,
									  sizeof(uint64), VK_QUERY_RESULT_64_BIT) != VK_SUCCESS)
				continue;
			if (mChronoResN[k] == kNkVkChronoRing) { // plein : le plus ancien est perdu
				mChronoResLu[k] = (mChronoResLu[k] + 1u) % kNkVkChronoRing;
				--mChronoResN[k];
			}
			const uint32 s = (mChronoResLu[k] + mChronoResN[k]) % kNkVkChronoRing;
			mChronoRes[k][s][0] = (uint64)((float64)v[0] * mChronoPeriodNs);
			mChronoRes[k][s][1] = (uint64)((float64)v[1] * mChronoPeriodNs);
			++mChronoResN[k];
		}
		mChronoSubmitted[slice] = false; // a remettre a zero avant toute nouvelle ecriture
		mChronoBegins[slice] = 0;
		mChronoEnds[slice] = 0;
	}

	bool NkVulkanDevice::GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) {
		if (index >= kNkVkChronos || mChronoResN[index] == 0)
			return false;
		const uint32 s = mChronoResLu[index];
		t0 = mChronoRes[index][s][0];
		t1 = mChronoRes[index][s][1];
		mChronoResLu[index] = (s + 1u) % kNkVkChronoRing;
		--mChronoResN[index];
		return true;
	}

	bool NkVulkanDevice::BeginFrame(NkFrameContext &frame) {
		if (mSwapchain == VK_NULL_HANDLE || mWidth == 0 || mHeight == 0)
			return false;

		auto &fd = mFrames[mFrameIndex];
		// Wait previous usage of this frame slot.
		// le retour LU ; avant : vkWaitForFences(mDevice, 1, &fd.inFlightFence, VK_TRUE, UINT64_MAX);
		CheckResult("vkWaitForFences (BeginFrame)",
					vkWaitForFences(mDevice, 1, &fd.inFlightFence, VK_TRUE, UINT64_MAX));
		ChronoCollect(mFrameIndex);		   // (18/11/2026) les horodatages de cette tranche sont termines
		CollectDeferredSubmits(false, 0u); // (19/11) les ecritures sans attente finies

		constexpr uint64 kAcquireTimeoutNs = 1000000000ull; // 1s
		for (int attempt = 0; attempt < 2; ++attempt) {
			VkResult r = vkAcquireNextImageKHR(mDevice, mSwapchain, kAcquireTimeoutNs, fd.imageAvailable,
											   VK_NULL_HANDLE, &mCurrentImageIdx);

			if (r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR) {
				frame.frameIndex = mFrameIndex;
				frame.frameNumber = mFrameNumber;
				frame.frameFence = NkFenceHandle::Null();
				mFrameAcquired = true;
				mFrameSubmitted = false;
				return true;
			}
			if (r == VK_ERROR_OUT_OF_DATE_KHR) {
				RecreateSwapchain(mWidth, mHeight);
				continue;
			}
			// un autre echec (appareil perdu...) devient l'erreur nommee ; avant : le retour muet seul
			CheckResult("vkAcquireNextImageKHR (BeginFrame)", r);
			return false;
		}
		return false;
	}

	void NkVulkanDevice::EndFrame(NkFrameContext &) {
		auto &frame = mFrames[mFrameIndex];

		// If BeginFrame succeeded but rendering path aborted, consume the acquire semaphore
		// and rebuild swapchain to avoid acquire starvation and signaled-semaphore reuse.
		if (mFrameAcquired && !mFrameSubmitted && mSwapchain != VK_NULL_HANDLE) {
			VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
			VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
			si.waitSemaphoreCount = 1;
			si.pWaitSemaphores = &frame.imageAvailable;
			si.pWaitDstStageMask = &waitStage;
			si.commandBufferCount = 0;
			si.pCommandBuffers = nullptr;
			si.signalSemaphoreCount = 0;
			si.pSignalSemaphores = nullptr;
			// les retours LUS ; avant : if (vkQueueSubmit(...) == VK_SUCCESS) {
			// vkQueueWaitIdle(mGraphicsQueue); }
			if (CheckResult("vkQueueSubmit (EndFrame)", vkQueueSubmit(mGraphicsQueue, 1, &si, VK_NULL_HANDLE)) ==
				VK_SUCCESS) {
				CheckResult("vkQueueWaitIdle (EndFrame)", vkQueueWaitIdle(mGraphicsQueue));
			}
			if (mWidth > 0 && mHeight > 0) {
				RecreateSwapchain(mWidth, mHeight);
			}
		}

		mFrameAcquired = false;
		mFrameSubmitted = false;
		mFrameIndex = (mFrameIndex + 1) % MAX_FRAMES;
		++mFrameNumber;
	}

	void NkVulkanDevice::OnResize(uint32 w, uint32 h) {
		if (w == 0 || h == 0)
			return;
		mWidth = w;
		mHeight = h;
		RecreateSwapchain(w, h);
	}

