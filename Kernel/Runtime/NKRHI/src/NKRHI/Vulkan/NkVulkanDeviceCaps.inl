/**
 * @file NkVulkanDeviceCaps.inl
 * @brief Les capacités du périphérique Vulkan (QueryCaps) et ses accesseurs internes vers les objets Vulkan
 *        (passes, framebuffers, tampons, images, pipelines, descripteurs), avec les contrôles d'usage et de
 *        résultat employés par le tampon de commandes.
 * @note Morceau de NkVulkanDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkVulkanDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Caps
	// =============================================================================
	void NkVulkanDevice::QueryCaps() {
		VkPhysicalDeviceProperties props;
		vkGetPhysicalDeviceProperties(mPhysicalDevice, &props);
		VkPhysicalDeviceFeatures feats;
		vkGetPhysicalDeviceFeatures(mPhysicalDevice, &feats);
		VkPhysicalDeviceMemoryProperties mp;
		vkGetPhysicalDeviceMemoryProperties(mPhysicalDevice, &mp);

		mCaps.maxTextureDim2D = props.limits.maxImageDimension2D;
		mCaps.maxTextureDim3D = props.limits.maxImageDimension3D;
		mCaps.maxTextureCubeSize = props.limits.maxImageDimensionCube;
		mCaps.maxTextureArrayLayers = props.limits.maxImageArrayLayers;
		mCaps.maxColorAttachments = props.limits.maxColorAttachments;
		mCaps.maxUniformBufferRange = props.limits.maxUniformBufferRange;
		mCaps.maxStorageBufferRange = (uint32)props.limits.maxStorageBufferRange;
		mCaps.maxPushConstantBytes = props.limits.maxPushConstantsSize;
		mCaps.maxVertexAttributes = props.limits.maxVertexInputAttributes;
		mCaps.maxVertexBindings = props.limits.maxVertexInputBindings;
		mCaps.maxComputeGroupSizeX = props.limits.maxComputeWorkGroupSize[0];
		mCaps.maxComputeGroupSizeY = props.limits.maxComputeWorkGroupSize[1];
		mCaps.maxComputeGroupSizeZ = props.limits.maxComputeWorkGroupSize[2];
		// (02/12/2026, demande de noyaux-vitesse) le nombre maximal de groupes d'un Dispatch, par axe
		mCaps.maxComputeWorkGroupCountX = props.limits.maxComputeWorkGroupCount[0];
		mCaps.maxComputeWorkGroupCountY = props.limits.maxComputeWorkGroupCount[1];
		mCaps.maxComputeWorkGroupCountZ = props.limits.maxComputeWorkGroupCount[2];
		mCaps.maxComputeSharedMemory = props.limits.maxComputeSharedMemorySize;
		mCaps.maxSamplerAnisotropy = (uint32)props.limits.maxSamplerAnisotropy;
		// (19/12/2026) sans la fonction samplerAnisotropy (activee plus haut seulement si la carte l'a),
		// un echantillonneur anisotrope est INVALIDE (VUID-VkSamplerCreateInfo-anisotropyEnable-01070) : la capacite
		// dit 1.
		if (!feats.samplerAnisotropy)
			mCaps.maxSamplerAnisotropy = 1;
		mCaps.minUniformBufferAlign = (uint32)props.limits.minUniformBufferOffsetAlignment;
		mCaps.minStorageBufferAlign = (uint32)props.limits.minStorageBufferOffsetAlignment;

		mCaps.tessellationShaders = feats.tessellationShader;
		mCaps.geometryShaders = feats.geometryShader;
		mCaps.computeShaders = true;
		// (13/11/2026, plan RTX etape 1) vrai seulement si demande ET pris en charge (CreateLogicalDevice)
		mCaps.rayQuery = mRtActive;
		mCaps.rayTracing = mRtActive;
		mCaps.drawIndirect = true;
		mCaps.multiViewport = feats.multiViewport;
		mCaps.independentBlend = feats.independentBlend;
		mCaps.logicOp = feats.logicOp;
		mCaps.textureCompressionBC = feats.textureCompressionBC;
		mCaps.textureCompressionETC2 = feats.textureCompressionETC2;
		mCaps.textureCompressionASTC = feats.textureCompressionASTC_LDR;
		mCaps.timestampQueries = props.limits.timestampComputeAndGraphics;
		mCaps.shaderFloat16 = true; // approximation
		// (25/12/2026) Les drapeaux MSAA sont LUS sur la carte, plus fabriqués. Avant :
		//   mCaps.msaa2x = mCaps.msaa4x = mCaps.msaa8x = true;
		// soit 2x, 4x et 8x promis sur toute carte, et 16x refusé même là où il existe. Un nombre
		// d'échantillons n'est honorable que s'il l'est à la fois pour une cible de couleur et pour une
		// cible de profondeur (une passe MSAA a les deux).
		const VkSampleCountFlags samples =
			props.limits.framebufferColorSampleCounts & props.limits.framebufferDepthSampleCounts;
		mCaps.msaa2x = (samples & VK_SAMPLE_COUNT_2_BIT) != 0;
		mCaps.msaa4x = (samples & VK_SAMPLE_COUNT_4_BIT) != 0;
		mCaps.msaa8x = (samples & VK_SAMPLE_COUNT_8_BIT) != 0;
		mCaps.msaa16x = (samples & VK_SAMPLE_COUNT_16_BIT) != 0;

		// VRAM
		for (uint32 i = 0; i < mp.memoryHeapCount; i++)
			if (mp.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
				mCaps.vramBytes += mp.memoryHeaps[i].size;
	}

	// =============================================================================
	// Accesseurs internes
	// =============================================================================
	VkRenderPass NkVulkanDevice::GetVkRenderPass(uint64 id) const {
		const auto *it = mRenderPasses.Find(id);
		return it ? it->renderPass : VK_NULL_HANDLE;
	}

	uint32 NkVulkanDevice::GetVkRenderPassColorCount(uint64 id) const {
		const auto *it = mRenderPasses.Find(id);
		return it ? (uint32)it->desc.colorAttachments.Size() : 0u;
	}

	bool NkVulkanDevice::GetVkRenderPassHasDepth(uint64 id) const {
		const auto *it = mRenderPasses.Find(id);
		return it ? it->desc.hasDepth : false;
	}

	VkFramebuffer NkVulkanDevice::GetVkFB(uint64 id) const {
		const auto *it = mFramebuffers.Find(id);
		return it ? it->framebuffer : VK_NULL_HANDLE;
	}

	VkRenderPass NkVulkanDevice::GetVkFramebufferRenderPass(uint64 id) const {
		const auto *it = mFramebuffers.Find(id);
		return it ? it->renderPass : VK_NULL_HANDLE;
	}

	uint32 NkVulkanDevice::GetVkFramebufferColorCount(uint64 id) const {
		const auto *it = mFramebuffers.Find(id);
		return it ? it->colorCount : 0u;
	}

	bool NkVulkanDevice::GetVkFramebufferHasDepth(uint64 id) const {
		const auto *it = mFramebuffers.Find(id);
		return it ? it->hasDepth : false;
	}

	NkRenderPassHandle NkVulkanDevice::GetFramebufferRenderPass(NkFramebufferHandle fb) const {
		const auto *it = mFramebuffers.Find(fb.id);
		return it ? it->renderPassHandle : NkRenderPassHandle{};
	}

	VkBuffer NkVulkanDevice::GetVkBuffer(uint64 id) const {
		const auto *it = mBuffers.Find(id);
		return it ? it->buffer : VK_NULL_HANDLE;
	}

	VkImage NkVulkanDevice::GetVkImage(uint64 id) const {
		const auto *it = mTextures.Find(id);
		return it ? it->image : VK_NULL_HANDLE;
	}

	VkImageView NkVulkanDevice::GetVkImageView(uint64 id) const {
		const auto *it = mTextures.Find(id);
		return it ? it->view : VK_NULL_HANDLE;
	}

	VkSampler NkVulkanDevice::GetVkSampler(uint64 id) const {
		const auto *it = mSamplers.Find(id);
		return it ? it->sampler : VK_NULL_HANDLE;
	}

	VkPipeline NkVulkanDevice::GetVkPipeline(uint64 id) const {
		const auto *it = mPipelines.Find(id);
		return it ? it->pipeline : VK_NULL_HANDLE;
	}

	VkPipelineLayout NkVulkanDevice::GetVkPipelineLayout(uint64 id) const {
		const auto *it = mPipelines.Find(id);
		return it ? it->layout : VK_NULL_HANDLE;
	}

	VkDescriptorSet NkVulkanDevice::GetVkDescSet(uint64 id) const {
		const auto *it = mDescSets.Find(id);
		return it ? it->set : VK_NULL_HANDLE;
	}

	// (02/12/2026) LES LIAISONS ORPHELINES (NkOrphanBindings.h). Vulkan detruit la vue tout de suite et le
	// VkDescriptorSet (le VkFramebuffer) la garde : le lier ensuite ferait lire une vue liberee. Une destruction fait
	// monter la generation ; le jeu est reverifie a sa prochaine liaison (une comparaison d'entiers sinon) et,
	// orphelin, il est REFUSE (le tampon de commandes saute alors les traces qui en dependent).
	bool NkVulkanDevice::SetUsable(uint64 setId) {
		auto *ds = mDescSets.Find(setId);
		if (!ds || NkRhiBindingMutation())
			return true; // inconnu : comme avant ; mutation : la contre-epreuve du banc (verification coupee)
		if (ds->generation != mGenerationDestructions) {
			threading::NkScopedLockMutex lock(mMutex);
			ds->orphan = false;
			for (uint32 k = 0; k < ds->nLinks && !ds->orphan; ++k) {
				const auto &l = ds->links[k];
				if ((l.texId != 0 && !mTextures.Find(l.texId)) || (l.bufId != 0 && !mBuffers.Find(l.bufId)) ||
					(l.sampId != 0 && !mSamplers.Find(l.sampId)))
					ds->orphan = true;
			}
			ds->generation = mGenerationDestructions;
		}
		if (!ds->orphan)
			return true;
		++mOrphanBindings;
		if (mOrphanBindings <= kNkRhiBindingLogMax)
			NK_VK_ERR(
				"LIAISON ORPHELINE : le jeu #%llu lie une ressource detruite : liaison REFUSEE, traces sautes (%llu "
				"en tout)\n",
				(unsigned long long)setId, (unsigned long long)mOrphanBindings);
		return false;
	}

	bool NkVulkanDevice::FramebufferUsable(uint64 fbId) {
		auto *fb = mFramebuffers.Find(fbId);
		if (!fb || NkRhiBindingMutation())
			return true;
		if (fb->generation != mGenerationDestructions) {
			threading::NkScopedLockMutex lock(mMutex);
			fb->orphan = false;
			for (uint32 k = 0; k < fb->nTex; ++k)
				if (fb->texIds[k] != 0 && !mTextures.Find(fb->texIds[k]))
					fb->orphan = true;
			fb->generation = mGenerationDestructions;
		}
		if (!fb->orphan)
			return true;
		++mOrphanBindings;
		if (mOrphanBindings <= kNkRhiBindingLogMax)
			NK_VK_ERR("LIAISON ORPHELINE : le framebuffer #%llu a une cible detruite : passe REFUSEE (%llu en tout)\n",
					  (unsigned long long)fbId, (unsigned long long)mOrphanBindings);
		return false;
	}

	// (02/12/2026, demande de noyaux-vitesse) LE RETOUR LU, jamais ignore : un appareil perdu devient l'erreur
	// nommee de NkIDevice (la premiere ; journalisee avec le nom Vulkan, que le garde-fou des courses reconnait).
	VkResult NkVulkanDevice::CheckResult(const char *ou, VkResult r) {
		// avant : la mutation etait testee avec les succes, dans le meme if ; elle passe en tete pour que la
		// contre-epreuve coupe aussi le releve des retours lus
		if (NkRhiSubmitMutation())
			return r;
		if (NkRhiReadbackLogging()) { // le releve : le nom de l'appel, une fois (par adresse : des litteraux)
			bool known = false;
			for (uint32 i = 0; i < mReadbackCount && !known; ++i)
				known = mReadbacks[i] == ou;
			if (!known && mReadbackCount < 32u)
				mReadbacks[mReadbackCount++] = ou;
		}
		if (r == VK_SUCCESS || r == VK_TIMEOUT || r == VK_NOT_READY || r == VK_SUBOPTIMAL_KHR)
			return r;
		NkDeviceError e = NkDeviceError::NK_DeviceError_Submit_Refused;
		const char *name = "VK_ERROR (autre)";
		if (r == VK_ERROR_DEVICE_LOST) {
			e = NkDeviceError::NK_DeviceError_Device_Lost;
			name = "VK_ERROR_DEVICE_LOST";
		} else if (r == VK_ERROR_OUT_OF_HOST_MEMORY || r == VK_ERROR_OUT_OF_DEVICE_MEMORY) {
			e = NkDeviceError::NK_DeviceError_Out_Of_Memory;
			name = r == VK_ERROR_OUT_OF_HOST_MEMORY ? "VK_ERROR_OUT_OF_HOST_MEMORY" : "VK_ERROR_OUT_OF_DEVICE_MEMORY";
		}
		if (RecordDeviceError(e, ou, (int64)r))
			NK_VK_ERR("ERREUR DU PERIPHERIQUE : %s : %s\n", name, mDeviceErrorText);
		return r;
	}

	// (02/12/2026) voir la declaration : le texte compare, sans la bibliotheque du C
	bool NkVulkanDevice::ReadbackRead(const char *ou) const {
		if (!ou)
			return false;
		for (uint32 i = 0; i < mReadbackCount; ++i) {
			const char *a = mReadbacks[i];
			const char *b = ou;
			while (*a && *a == *b) {
				++a;
				++b;
			}
			if (*a == 0 && *b == 0)
				return true;
		}
		return false;
	}

	bool NkVulkanDevice::IsComputePipeline(uint64 id) const {
		const auto *it = mPipelines.Find(id);
		return it && it->isCompute;
	}

	NkTextureDesc NkVulkanDevice::GetTextureDesc(uint64 id) const {
		const auto *it = mTextures.Find(id);
		return it ? it->desc : NkTextureDesc{};
	}

	NkBufferDesc NkVulkanDevice::GetBufferDesc(uint64 id) const {
		const auto *it = mBuffers.Find(id);
		return it ? it->desc : NkBufferDesc{};
	}

	NkGPUFormat NkVulkanDevice::GetSwapchainFormat() const {
		if (mSwapFormat == VK_FORMAT_B8G8R8A8_SRGB)
			return NkGPUFormat::NK_GPUFormat_BGRA8_SRGB;
		if (mSwapFormat == VK_FORMAT_B8G8R8A8_UNORM)
			return NkGPUFormat::NK_GPUFormat_BGRA8_Unorm;
		if (mSwapFormat == VK_FORMAT_R8G8B8A8_SRGB)
			return NkGPUFormat::NK_GPUFormat_RGBA8_SRGB;
		return NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
	}

