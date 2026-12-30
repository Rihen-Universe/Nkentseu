/**
 * @file NkVulkanDeviceResources.inl
 * @brief Les ressources du périphérique Vulkan : tampons (création, écriture, lecture, projection), textures
 *        (création, écriture, régions synchrones et différées, mipmaps) et échantillonneurs.
 * @note Morceau de NkVulkanDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkVulkanDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Buffers
	// =============================================================================
	// Helper : assume mMutex deja pris. Cree le VkBuffer + alloc, l'enregistre
	// dans mBuffers, et signale via outNeedsAsyncUpload si l'appelant doit faire
	// un WriteBuffer hors-lock pour finaliser l'upload (cas memoire device-local).
	NkBufferHandle NkVulkanDevice::CreateBufferUnlocked(const NkBufferDesc &desc, bool *outNeedsAsyncUpload) {
		if (outNeedsAsyncUpload)
			*outNeedsAsyncUpload = false;

		VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		bci.size = desc.sizeBytes;
		bci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Vertex_Buffer))
			bci.usage |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Index_Buffer))
			bci.usage |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Uniform_Buffer))
			bci.usage |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Storage_Buffer))
			bci.usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Indirect_Args))
			bci.usage |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
		switch (desc.type) {
			case NkBufferType::NK_BufferType_Vertex:
				bci.usage |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
				break;
			case NkBufferType::NK_BufferType_Index:
				bci.usage |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
				break;
			case NkBufferType::NK_BufferType_Uniform:
				bci.usage |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
				break;
			case NkBufferType::NK_BufferType_Storage:
				bci.usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
				break;
			case NkBufferType::NK_BufferType_Indirect:
				bci.usage |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
				break;
			default:
				break;
		}
		bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		VkBuffer buf = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateBuffer(mDevice, &bci, nullptr, &buf));

		VkMemoryRequirements req;
		vkGetBufferMemoryRequirements(mDevice, buf, &req);
		VkMemoryPropertyFlags memProps;
		switch (desc.usage) {
			case NkResourceUsage::NK_ResourceUsage_Upload:
				memProps = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
				break;
			case NkResourceUsage::NK_ResourceUsage_Readback:
				memProps = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
				break;
			default:
				memProps = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
				break;
		}
		auto alloc = AllocateMemory(req, memProps);
		vkBindBufferMemory(mDevice, buf, alloc.memory, 0);

		if (desc.debugName) {
			VkDebugUtilsObjectNameInfoEXT ni{VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT};
			ni.objectType = VK_OBJECT_TYPE_BUFFER;
			ni.objectHandle = (uint64)buf;
			ni.pObjectName = desc.debugName;
			// vkSetDebugUtilsObjectNameEXT(mDevice,&ni); // Si extension disponible
		}

		// Upload initial : si memoire mappee on copie direct, sinon on signale a
		// l'appelant (qui doit relacher le lock avant WriteBuffer pour eviter le
		// deadlock — WriteBuffer alloue un staging via la version publique avec lock).
		if (desc.initialData) {
			if (alloc.mapped) {
				memcpy(alloc.mapped, desc.initialData, (size_t)desc.sizeBytes);
			} else if (outNeedsAsyncUpload) {
				*outNeedsAsyncUpload = true;
			}
		}

		uint64 hid = NextId();
		mBuffers[hid] = {buf, alloc, desc};
		NkBufferHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyBufferUnlocked(NkBufferHandle &h) {
		auto it = mBuffers.Find(h.id);
		if (!it)
			return;
		vkDestroyBuffer(mDevice, it->buffer, nullptr);
		FreeMemory(it->alloc);
		mBuffers.Erase(h.id);
		++mGenerationDestructions; //
		h.id = 0;
	}

	NkBufferHandle NkVulkanDevice::CreateBuffer(const NkBufferDesc &desc) {
		bool needsAsyncUpload = false;
		NkBufferHandle h;
		{
			threading::NkScopedLockMutex lock(mMutex);
			h = CreateBufferUnlocked(desc, &needsAsyncUpload);
		}
		if (needsAsyncUpload) {
			WriteBuffer(h, desc.initialData, desc.sizeBytes, 0);
		}
		return h;
	}

	void NkVulkanDevice::DestroyBuffer(NkBufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		DestroyBufferUnlocked(h);
	}

	bool NkVulkanDevice::WriteBuffer(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		if (it->alloc.mapped) {
			memcpy((uint8 *)it->alloc.mapped + off, data, (size_t)sz);
			return true;
		}
		// Via staging
		NkBufferDesc sd = NkBufferDesc::Staging(sz);
		auto stageH = CreateBuffer(sd);
		auto &stage = mBuffers[stageH.id];
		memcpy(stage.alloc.mapped, data, (size_t)sz);
		auto cmd = BeginOneShot();
		VkBufferCopy cp{0, off, sz};
		vkCmdCopyBuffer(cmd, stage.buffer, it->buffer, 1, &cp);
		EndOneShot(cmd);
		DestroyBuffer(stageH);
		return true;
	}

	bool NkVulkanDevice::WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		if (it->alloc.mapped) {
			memcpy((uint8 *)it->alloc.mapped + off, data, (size_t)sz);
			return true;
		}
		return WriteBuffer(buf, data, sz, off);
	}

	bool NkVulkanDevice::ReadBuffer(NkBufferHandle buf, void *out, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		if (it->alloc.mapped) {
			memcpy(out, (uint8 *)it->alloc.mapped + off, (size_t)sz);
			return true;
		}
		// Readback via staging
		NkBufferDesc sd = NkBufferDesc::Staging(sz);
		sd.usage = NkResourceUsage::NK_ResourceUsage_Readback;
		auto stageH = CreateBuffer(sd);
		auto &stage = mBuffers[stageH.id];
		auto cmd = BeginOneShot();
		// Barrière : rendre VISIBLES au transfer les écritures antérieures (dont les
		// stores d'un compute shader). Sans ça, la copie de readback peut lire des
		// données périmées (ex. 0) — Vulkan exige la barrière explicite (contrairement
		// à DX11 où le contexte immédiat sérialise). cf compute NkTensor -> readback.
		VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
		mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
		mb.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0,
							 nullptr, 0, nullptr);
		VkBufferCopy cp{off, 0, sz};
		vkCmdCopyBuffer(cmd, it->buffer, stage.buffer, 1, &cp);
		EndOneShot(cmd);
		memcpy(out, stage.alloc.mapped, (size_t)sz);
		DestroyBuffer(stageH);
		return true;
	}

	NkMappedMemory NkVulkanDevice::MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return {};
		uint64 mapSz = sz > 0 ? sz : it->desc.sizeBytes - off;
		if (it->alloc.mapped)
			return {(uint8 *)it->alloc.mapped + off, mapSz};
		void *ptr = nullptr;
		// Echec -> memoire NULLE, jamais un pointeur nul accompagne d'une TAILLE
		// non nulle : l'appelant y lirait une plage qu'il croit valide.
		if (vkMapMemory(mDevice, it->alloc.memory, off, mapSz, 0, &ptr) != VK_SUCCESS || !ptr)
			return {};
		return {ptr, mapSz};
	}

	void NkVulkanDevice::UnmapBuffer(NkBufferHandle buf) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return;
		if (!it->alloc.mapped)
			vkUnmapMemory(mDevice, it->alloc.memory);
	}

	// =============================================================================
	// Textures
	// =============================================================================
	NkTextureHandle NkVulkanDevice::CreateTexture(const NkTextureDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		// (25/12/2026) Un nombre d'échantillons que le contrat refuse (3, 7, 32, 64, ou 16 sur une carte qui
		// ne l'a pas) est REFUSÉ ici, avec un journal. Avant, ToVkSamples le ramenait en silence à 1 (ou
		// passait à Vulkan un 16 que la carte n'a pas) et rendait une texture valide : l'appelant croyait
		// avoir du MSAA (banc NkMsaaVulkanCheck : 4 OK / 5 FAIL).
		if (!mCaps.SupportsSamples(desc.samples)) {
			NK_VK_ERR("CreateTexture : %u échantillons refusés (cette carte honore au plus %u)\n",
					  static_cast<uint32>(desc.samples), mCaps.MaxSamples());
			return {};
		}
		VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
		ici.imageType = ToVkImageType(desc.type);
		ici.format = ToVkFormat(desc.format);
		ici.extent = {desc.width, desc.height, desc.depth};
		ici.mipLevels =
			desc.mipLevels == 0 ? (uint32)(floor(log2(std::max(desc.width, desc.height))) + 1) : desc.mipLevels;
		ici.arrayLayers = desc.arrayLayers;
		ici.samples = ToVkSamples(desc.samples);
		ici.tiling = VK_IMAGE_TILING_OPTIMAL;
		ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		ici.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Shader_Resource))
			ici.usage |= VK_IMAGE_USAGE_SAMPLED_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Unordered_Access))
			ici.usage |= VK_IMAGE_USAGE_STORAGE_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target))
			ici.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Depth_Stencil))
			ici.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		if (desc.type == NkTextureType::NK_TextureType_Cube || desc.type == NkTextureType::NK_TextureType_Cube_Array)
			ici.flags |= VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;

		VkImage img = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateImage(mDevice, &ici, nullptr, &img));

		VkMemoryRequirements req;
		vkGetImageMemoryRequirements(mDevice, img, &req);
		auto alloc = AllocateMemory(req, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		vkBindImageMemory(mDevice, img, alloc.memory, 0);

		// Image view
		VkImageAspectFlags aspect =
			NkFormatIsDepth(desc.format)
				? (NkFormatHasStencil(desc.format) ? VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT
												   : VK_IMAGE_ASPECT_DEPTH_BIT)
				: VK_IMAGE_ASPECT_COLOR_BIT;

		VkImageViewCreateInfo ivci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
		ivci.image = img;
		ivci.viewType = ToVkImageViewType(desc.type,
										  desc.type == NkTextureType::NK_TextureType_Cube ||
											  desc.type == NkTextureType::NK_TextureType_Cube_Array,
										  desc.arrayLayers);
		ivci.format = ici.format;
		ivci.subresourceRange = {aspect, 0, ici.mipLevels, 0, desc.arrayLayers};
		VkImageView view = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateImageView(mDevice, &ivci, nullptr, &view));

		// Upload données initiales — utilise les helpers Unlocked car mMutex est
		// deja pris (NkMutex non recursif : appeler CreateBuffer/DestroyBuffer
		// publics ici causerait un deadlock).
		if (desc.initialData) {
			// Arithmetique de BLOCS : `width * octets-par-pixel` rendait 0 sur
			// tout format compresse (2026-09-05). `NkFormatRowPitch` compte des
			// rangees de blocs quand il le faut, et `NkFormatRowCount` dit
			// combien il y en a — une texture 4x4 en BC1 fait UNE rangee, pas
			// quatre.
			uint32 rowPitch = desc.rowPitch > 0 ? desc.rowPitch : NkFormatRowPitch(desc.format, desc.width);
			uint64 imgSz = (uint64)rowPitch * NkFormatRowCount(desc.format, desc.height);
			NkBufferDesc sd = NkBufferDesc::Staging(imgSz);
			bool stagingNeedsAsyncUpload = false;
			auto stageH = CreateBufferUnlocked(sd, &stagingNeedsAsyncUpload);
			auto &stage = mBuffers[stageH.id];
			memcpy(stage.alloc.mapped, desc.initialData, (size_t)imgSz);
			auto cmd = BeginOneShot();
			// Transitionner TOUS les mips/layers en TRANSFER_DST avant l'upload :
			// sinon les mips 1..N restent en UNDEFINED, puis le blit chain les
			// utilise comme dst (= violation VUID-vkCmdBlitImage-dstImageLayout)
			// et la transition finale ligne 949 bug parce que mip N-1 n'a jamais
			// ete en TRANSFER_DST. Resultat : les mips 1..N finissent en UNDEFINED
			// et generent VUID-vkCmdDraw-None-09600 quand le shader sample.
			TransitionImage(cmd, img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, aspect, 0,
							ici.mipLevels, 0, desc.arrayLayers);
			VkBufferImageCopy cp{};
			cp.imageSubresource = {aspect, 0, 0, 1};
			cp.imageExtent = {desc.width, desc.height, 1};
			vkCmdCopyBufferToImage(cmd, stage.buffer, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
			if (ici.mipLevels > 1) {
				// Blit mip chain
				for (uint32 m = 1; m < ici.mipLevels; m++) {
					TransitionImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
									VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, aspect, m - 1, 1);
					VkImageBlit blit{};
					blit.srcSubresource = {aspect, m - 1, 0, 1};
					blit.dstSubresource = {aspect, m, 0, 1};
					blit.srcOffsets[1] = {static_cast<int32>(std::max(1u, desc.width >> (m - 1))),
										  static_cast<int32>(std::max(1u, desc.height >> (m - 1))), 1};
					blit.dstOffsets[1] = {static_cast<int32>(std::max(1u, desc.width >> m)),
										  static_cast<int32>(std::max(1u, desc.height >> m)), 1};
					vkCmdBlitImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, img,
								   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
					TransitionImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
									VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, aspect, m - 1, 1);
				}
				TransitionImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
								VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, aspect, ici.mipLevels - 1, 1);
			} else {
				TransitionImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
								VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, aspect);
			}
			EndOneShot(cmd);
			DestroyBufferUnlocked(stageH);
		} else {
			// Transition vers le layout attendu pour TOUTES les mips et layers
			// (les cubemaps ont arrayLayers=6 ; sinon les faces 1..5 restent
			// en UNDEFINED -> validation error VUID-vkCmdDraw-None-09600 quand
			// le shader sample la cubemap).
			VkImageLayout targetLayout = NkFormatIsDepth(desc.format)
											 ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
											 : (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target)
													? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
													: VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			if (targetLayout != VK_IMAGE_LAYOUT_UNDEFINED) {
				auto cmd = BeginOneShot();
				TransitionImage(cmd, img, VK_IMAGE_LAYOUT_UNDEFINED, targetLayout, aspect, 0, ici.mipLevels, 0,
								desc.arrayLayers);
				EndOneShot(cmd);
			}
		}

		// Cache du layout final apres transitions ci-dessus. Pour les textures
		// sans initialData mais avec un bindFlag exploitable, on a deja transit
		// toutes les sous-ressources vers le layout cible — il faut que
		// it->layout reflete la realite, sinon le 1er WriteTextureRegion sur la
		// face 0 va emettre une transition src=UNDEFINED -> TRANSFER_DST
		// (correct), mais le layout cache reste UNDEFINED meme apres l'init,
		// et Vulkan validation peut diverger quand on track les transitions.
		VkImageLayout cachedLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		if (desc.initialData) {
			cachedLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		} else {
			VkImageLayout target = NkFormatIsDepth(desc.format)
									   ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
									   : (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target)
											  ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
											  : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			if (target != VK_IMAGE_LAYOUT_UNDEFINED)
				cachedLayout = target;
		}
		uint64 hid = NextId();
		NkVkTexture t;
		t.image = img;
		t.view = view;
		t.alloc = alloc;
		t.desc = desc;
		t.layout = cachedLayout;
		mTextures[hid] = t;
		NkTextureHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyTexture(NkTextureHandle &h) {
		CollectDeferredSubmits(true, h.id); // (19/11) une ecriture sans attente de cette texture finit avant
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mTextures.Find(h.id);
		if (!it)
			return;
		if (!it->isSwapchain) {
			vkDestroyImageView(mDevice, it->view, nullptr);
			vkDestroyImage(mDevice, it->image, nullptr);
			FreeMemory(it->alloc);
		}
		mTextures.Erase(h.id);
		++mGenerationDestructions; // les jeux et framebuffers qui la liaient seront reverifies
		h.id = 0;
	}

	bool NkVulkanDevice::WriteTexture(NkTextureHandle t, const void *p, uint32 rp) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &desc = it->desc;
		// Phase H.6 : pour les textures 3D, on doit ecrire les `desc.depth`
		// slices, pas juste 1. Sinon les voxels Z > 0 restent uninitialized
		// et le sample retourne 0 (Vulkan layout UNDEFINED).
		uint32 d = (desc.type == NkTextureType::NK_TextureType_Tex_3D) ? desc.depth : 1;
		return WriteTextureRegion(t, p, 0, 0, 0, desc.width, desc.height, d, 0, 0, rp);
	}

	bool NkVulkanDevice::WriteTextureRegion(NkTextureHandle t, const void *pixels, uint32 x, uint32 y, uint32 z,
											uint32 w, uint32 h, uint32 d2, uint32 mip, uint32 layer, uint32 rowPitch) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &desc = it->desc;
		// Blocs compris : sur un format compresse, `rp` est une rangee de blocs
		// et `NkFormatRowCount(h)` en donne le nombre.
		uint32 rp = rowPitch > 0 ? rowPitch : NkFormatRowPitch(desc.format, w);
		uint64 sz = (uint64)rp * NkFormatRowCount(desc.format, h) * d2;
		NkBufferDesc sd = NkBufferDesc::Staging(sz);
		auto stageH = CreateBuffer(sd);
		auto &stage = mBuffers[stageH.id];
		memcpy(stage.alloc.mapped, pixels, (size_t)sz);
		VkImageAspectFlags aspect =
			NkFormatIsDepth(desc.format) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
		auto cmd = BeginOneShot();
		TransitionImage(cmd, it->image, it->layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, aspect, mip, 1, layer, 1);
		VkBufferImageCopy cp{};
		cp.imageSubresource = {aspect, mip, layer, 1};
		cp.imageOffset = {(int32)x, (int32)y, (int32)z};
		cp.imageExtent = {w, h, d2};
		vkCmdCopyBufferToImage(cmd, stage.buffer, it->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
		TransitionImage(cmd, it->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
						aspect, mip, 1, layer, 1);
		EndOneShot(cmd);
		it->layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		DestroyBuffer(stageH);
		return true;
	}

	// (19/11/2026) L'ECRITURE SANS ATTENTE (critere S du rendu temps reel : un soleil anime sans
	// image au-dela de 50 ms). WriteTextureRegion attend la carte (EndOneShot : vkQueueWaitIdle, donc toutes les images
	// en vol) : sur une carte partagee, UNE ecriture du ciel de fond a coute 65 ms au fil de l'image (serie z8). Ici la
	// meme copie part sur la meme file avec une barriere de fin (VkFence), sans attente ; le tampon de transit et la
	// liste de commandes sont liberes quand elle est passee. L'ordre de la file fait voir la nouvelle texture a tout ce
	// qui est soumis apres, comme avant. Les barrieres d'image prennent toutes les etapes : une lecture de l'image
	// d'avant (calcul compris) peut encore tourner. NK_RHI_ECRITURE_SYNCHRONE=1 : l'ecriture d'avant (contre-epreuve).
	bool NkVulkanDevice::WriteTextureRegionAsync(NkTextureHandle t, const void *pixels, uint32 x, uint32 y, uint32 z,
												 uint32 w, uint32 h, uint32 d2, uint32 mip, uint32 layer,
												 uint32 rowPitch) {
		static const bool sSynchronous = getenv("NK_RHI_ECRITURE_SYNCHRONE") != nullptr;
		if (sSynchronous)
			return WriteTextureRegion(t, pixels, x, y, z, w, h, d2, mip, layer, rowPitch);
		CollectDeferredSubmits(false, 0u);
		auto it = mTextures.Find(t.id);
		if (!it || !pixels)
			return false;
		auto &desc = it->desc;
		const uint32 rp = rowPitch > 0 ? rowPitch : NkFormatRowPitch(desc.format, w);
		const uint64 sz = (uint64)rp * NkFormatRowCount(desc.format, h) * d2;
		// un tampon de transit garde (de la taille a deux fois la taille), sinon un neuf
		NkBufferHandle stageH;
		uint64 transitSize = sz;
		{
			threading::NkScopedLockMutex lock(mSubmitsMutex);
			for (usize i = 0u; i < mFreeTransits.Size(); ++i)
				if (mFreeTransits[i].size >= sz && mFreeTransits[i].size <= sz * 2u) {
					stageH = mFreeTransits[i].h;
					transitSize = mFreeTransits[i].size;
					mFreeTransitsBytes -= transitSize;
					mFreeTransits[i] = mFreeTransits[mFreeTransits.Size() - 1u];
					mFreeTransits.Resize(mFreeTransits.Size() - 1u);
					break;
				}
		}
		if (!stageH.IsValid()) {
			NkBufferDesc sd = NkBufferDesc::Staging(sz);
			stageH = CreateBuffer(sd);
		}
		auto &stage = mBuffers[stageH.id];
		if (!stage.alloc.mapped) {
			DestroyBuffer(stageH);
			return false;
		}
		memcpy(stage.alloc.mapped, pixels, (size_t)sz);
		const VkImageAspectFlags aspect =
			NkFormatIsDepth(desc.format) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
		auto cmd = BeginOneShot();
		VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
		b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.image = it->image;
		b.subresourceRange = {aspect, mip, 1, layer, 1};
		b.oldLayout = it->layout;
		b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
		b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0,
							 nullptr, 1, &b);
		VkBufferImageCopy cp{};
		cp.imageSubresource = {aspect, mip, layer, 1};
		cp.imageOffset = {(int32)x, (int32)y, (int32)z};
		cp.imageExtent = {w, h, d2};
		vkCmdCopyBufferToImage(cmd, stage.buffer, it->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
		b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0,
							 nullptr, 1, &b);
		vkEndCommandBuffer(cmd);
		VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
		VkFence fence = VK_NULL_HANDLE;
		VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
		si.commandBufferCount = 1;
		si.pCommandBuffers = &cmd;
		// le retour de l'envoi differe LU ; avant : vkQueueSubmit(mGraphicsQueue, 1, &si, fence) != VK_SUCCESS
		if (vkCreateFence(mDevice, &fi, nullptr, &fence) != VK_SUCCESS ||
			CheckResult("vkQueueSubmit (envoi differe)", vkQueueSubmit(mGraphicsQueue, 1, &si, fence)) != VK_SUCCESS) {
			vkQueueWaitIdle(mGraphicsQueue);
			if (fence != VK_NULL_HANDLE)
				vkDestroyFence(mDevice, fence, nullptr);
			vkFreeCommandBuffers(mDevice, mOneShotPool, 1, &cmd);
			DestroyBuffer(stageH);
			return false;
		}
		it->layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		threading::NkScopedLockMutex lock(mSubmitsMutex);
		NkVkDeferredSubmit e;
		e.fence = fence;
		e.cmd = cmd;
		e.stage = stageH;
		e.tex = t.id;
		e.size = transitSize;
		mDeferredSubmits.PushBack(e);
		return true;
	}

	void NkVulkanDevice::CollectDeferredSubmits(bool wait, uint64 tex) {
		NkVector<NkVkDeferredSubmit> finis;
		{
			threading::NkScopedLockMutex lock(mSubmitsMutex);
			if (mDeferredSubmits.Empty())
				return;
			usize k = 0u;
			for (usize i = 0u; i < mDeferredSubmits.Size(); ++i) {
				NkVkDeferredSubmit &e = mDeferredSubmits[i];
				// les retours LUS (VK_NOT_READY n'est pas une erreur) ; avant : les deux appels nus
				bool finished =
					CheckResult("vkGetFenceStatus (envoi differe)", vkGetFenceStatus(mDevice, e.fence)) == VK_SUCCESS;
				if (!finished && wait && (tex == 0u || e.tex == tex))
					finished = CheckResult("vkWaitForFences (envoi differe)",
										   vkWaitForFences(mDevice, 1, &e.fence, VK_TRUE, UINT64_MAX)) == VK_SUCCESS;
				if (finished)
					finis.PushBack(e);
				else
					mDeferredSubmits[k++] = e;
			}
			mDeferredSubmits.Resize(k);
		}
		const uint64 kMaxGuard = 128ull * 1024ull * 1024ull;
		for (usize i = 0u; i < finis.Size(); ++i) {
			vkDestroyFence(mDevice, finis[i].fence, nullptr);
			vkFreeCommandBuffers(mDevice, mOneShotPool, 1, &finis[i].cmd);
			bool guard = false;
			if (!wait || tex != 0u) { // a l'arret (attendre, tex = 0) : tout est libere
				threading::NkScopedLockMutex lock(mSubmitsMutex);
				if (mFreeTransitsBytes + finis[i].size <= kMaxGuard) {
					NkVkFreeTransit l;
					l.h = finis[i].stage;
					l.size = finis[i].size;
					mFreeTransits.PushBack(l);
					mFreeTransitsBytes += finis[i].size;
					guard = true;
				}
			}
			if (!guard)
				DestroyBuffer(finis[i].stage);
		}
		if (wait && tex == 0u) { // l'arret : les tampons gardes aussi
			NkVector<NkVkFreeTransit> freeList;
			{
				threading::NkScopedLockMutex lock(mSubmitsMutex);
				freeList = mFreeTransits;
				mFreeTransits.Clear();
				mFreeTransitsBytes = 0u;
			}
			for (usize i = 0u; i < freeList.Size(); ++i)
				DestroyBuffer(freeList[i].h);
		}
	}

	bool NkVulkanDevice::GenerateMipmaps(NkTextureHandle t, NkFilter filter) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &desc = it->desc;
		auto cmd = BeginOneShot();
		VkImageAspectFlags aspect =
			NkFormatIsDepth(desc.format) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
		uint32 mips = desc.mipLevels;
		TransitionImage(cmd, it->image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
						aspect, 0, 1);
		for (uint32 m = 1; m < mips; m++) {
			TransitionImage(cmd, it->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, aspect, m,
							1);
			VkImageBlit blit{};
			blit.srcSubresource = {aspect, m - 1, 0, desc.arrayLayers};
			blit.dstSubresource = {aspect, m, 0, desc.arrayLayers};
			blit.srcOffsets[1] = {static_cast<int32>(std::max(1u, desc.width >> (m - 1))),
								  static_cast<int32>(std::max(1u, desc.height >> (m - 1))), 1};
			blit.dstOffsets[1] = {static_cast<int32>(std::max(1u, desc.width >> m)),
								  static_cast<int32>(std::max(1u, desc.height >> m)), 1};
			vkCmdBlitImage(cmd, it->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, it->image,
						   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit,
						   filter == NkFilter::NK_Filter_Nearest ? VK_FILTER_NEAREST : VK_FILTER_LINEAR);
			TransitionImage(cmd, it->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
							aspect, m, 1);
		}
		TransitionImage(cmd, it->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
						aspect, 0, mips);
		EndOneShot(cmd);
		return true;
	}

	// =============================================================================
	// Samplers
	// =============================================================================
	NkSamplerHandle NkVulkanDevice::CreateSampler(const NkSamplerDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		VkSamplerCreateInfo sci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
		sci.magFilter = ToVkFilter(d.magFilter);
		sci.minFilter = ToVkFilter(d.minFilter);
		sci.mipmapMode = ToVkMipFilter(d.mipFilter);
		sci.addressModeU = ToVkAddressMode(d.addressU);
		sci.addressModeV = ToVkAddressMode(d.addressV);
		sci.addressModeW = ToVkAddressMode(d.addressW);
		sci.mipLodBias = d.mipLodBias;
		sci.minLod = d.minLod;
		sci.maxLod = d.maxLod;
		sci.anisotropyEnable = d.maxAnisotropy > 1.f ? VK_TRUE : VK_FALSE;
		sci.maxAnisotropy = d.maxAnisotropy;
		sci.compareEnable = d.compareEnable ? VK_TRUE : VK_FALSE;
		sci.compareOp = ToVkCompareOp(d.compareOp);
		VkSampler s = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateSampler(mDevice, &sci, nullptr, &s));
		uint64 hid = NextId();
		mSamplers[hid] = {s};
		NkSamplerHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroySampler(NkSamplerHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mSamplers.Find(h.id);
		if (!it)
			return;
		vkDestroySampler(mDevice, it->sampler, nullptr);
		mSamplers.Erase(h.id);
		++mGenerationDestructions; //
		h.id = 0;
	}

