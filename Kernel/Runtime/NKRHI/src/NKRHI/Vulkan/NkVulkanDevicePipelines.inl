/**
 * @file NkVulkanDevicePipelines.inl
 * @brief Les shaders (SPIR-V) et les pipelines du périphérique Vulkan (graphique et calcul, variantes
 *        d'échantillonnage), les passes de rendu, les framebuffers et les ensembles de descripteurs (dispositions,
 *        réserves, allocation, mise à jour).
 * @note Morceau de NkVulkanDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkVulkanDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Shaders (SPIR-V uniquement en Vulkan)
	// =============================================================================
	NkShaderHandle NkVulkanDevice::CreateShader(const NkShaderDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		NkVkShader sh;
		bool shaderBuildFailed = false;
		for (uint32 i = 0; i < desc.stages.Size(); i++) {
			auto &s = desc.stages[i];

			// Données SPIR-V définitives (soit fournies, soit compilées depuis GLSL)
			const void *spirvPtr = s.spirvBinary.Data();
			uint64 spirvSz = s.spirvBinary.Size();
			NkGLSLCompileResult compiled; // maintenu en vie jusqu'à vkCreateShaderModule

			if ((!spirvPtr || spirvSz == 0) && s.glslSource) {
				// Fallback : compile GLSL → SPIR-V à la volée
				compiled = NkGLSLToSPIRV(s.stage, s.glslSource, s.entryPoint);
				if (!compiled.success) {
					NK_VK_ERR("GLSL→SPIR-V échoué (stage %d): %s\n", i, compiled.errorLog ? compiled.errorLog : "?");
					shaderBuildFailed = true;
					break;
				}
				spirvPtr = compiled.spirv.Data();
				spirvSz = (uint64)(compiled.spirv.Size() * sizeof(uint32));
				NK_VK_LOG("GLSL→SPIR-V OK (stage %d, %u mots)\n", i, (uint32)compiled.spirv.Size());
			}

			if (!spirvPtr || spirvSz == 0) {
				NK_VK_ERR("Vulkan nécessite SPIR-V ou GLSL (stage %d)\n", i);
				shaderBuildFailed = true;
				break;
			}

			VkShaderModuleCreateInfo smci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
			smci.codeSize = (size_t)spirvSz;
			smci.pCode = (const uint32 *)spirvPtr;
			VkShaderModule mod = VK_NULL_HANDLE;
			const VkResult modRes = vkCreateShaderModule(mDevice, &smci, nullptr, &mod);
			if (modRes != VK_SUCCESS || mod == VK_NULL_HANDLE) {
				NK_VK_ERR("vkCreateShaderModule échoué (stage %d, err=%d)\n", i, (int)modRes);
				shaderBuildFailed = true;
				break;
			}
			sh.stages.PushBack({mod, ToVkShaderStage(s.stage), s.entryPoint ? s.entryPoint : "main"});
		}
		if (shaderBuildFailed || sh.stages.Empty()) {
			for (auto &st : sh.stages) {
				vkDestroyShaderModule(mDevice, st.module, nullptr);
			}
			return {};
		}
		uint64 hid = NextId();
		mShaders[hid] = sh;
		NkShaderHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyShader(NkShaderHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mShaders.Find(h.id);
		if (!it)
			return;
		for (auto &s : it->stages)
			vkDestroyShaderModule(mDevice, s.module, nullptr);
		mShaders.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Pipelines
	// =============================================================================
	NkPipelineHandle NkVulkanDevice::CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto sit = mShaders.Find(d.shader.id);
		if (!sit) {
			NK_VK_ERR("CreateGraphicsPipeline '%s': shader handle id=%llu introuvable\n",
					  d.debugName ? d.debugName : "?", (unsigned long long)d.shader.id);
			return {};
		}
		auto rpit = mRenderPasses.Find(d.renderPass.id);
		// Fallback : si l'appelant n'a pas specifie de renderPass (cas typique des
		// sous-systemes ecrits "OpenGL-style"), on utilise le renderPass swapchain.
		// VK garantit la compatibilite tant que les attachments ont memes formats
		// / samples, et le swapchain RP (1 color + 1 depth) couvre la majorite des
		// cas. Pour des passes specifiques (depth-only, MRT, etc), l'appelant doit
		// explicitement passer pd.renderPass = <son RP>.
		if (!rpit && mSwapchainRP.IsValid() && d.renderPass.id == 0) {
			NK_VK_LOG("CreateGraphicsPipeline '%s': pas de renderPass specifie, "
					  "fallback sur swapchain RP (compatible color+depth standard)\n",
					  d.debugName ? d.debugName : "?");
			rpit = mRenderPasses.Find(mSwapchainRP.id);
		}
		if (!rpit) {
			NK_VK_ERR("CreateGraphicsPipeline '%s': renderPass handle id=%llu introuvable "
					  "(VK exige un renderPass par pipeline)\n",
					  d.debugName ? d.debugName : "?", (unsigned long long)d.renderPass.id);
			return {};
		}
		auto toVkStageFlags = [](NkShaderStage stages) -> VkShaderStageFlags {
			const uint32 bits = (uint32)stages;
			VkShaderStageFlags out = 0;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Vertex)
				out |= VK_SHADER_STAGE_VERTEX_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Fragment)
				out |= VK_SHADER_STAGE_FRAGMENT_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Geometry)
				out |= VK_SHADER_STAGE_GEOMETRY_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Tess_Ctrl)
				out |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Tess_Eval)
				out |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Compute)
				out |= VK_SHADER_STAGE_COMPUTE_BIT;
#ifdef VK_SHADER_STAGE_MESH_BIT_EXT
			if (bits & (uint32)NkShaderStage::NK_SLStage_Mesh)
				out |= VK_SHADER_STAGE_MESH_BIT_EXT;
#endif
#ifdef VK_SHADER_STAGE_TASK_BIT_EXT
			if (bits & (uint32)NkShaderStage::NK_SLStage_Task)
				out |= VK_SHADER_STAGE_TASK_BIT_EXT;
#endif
			return out != 0 ? out : VK_SHADER_STAGE_ALL;
		};

		// Shader stages
		NkVector<VkPipelineShaderStageCreateInfo> stages;
		for (auto &s : sit->stages) {
			VkPipelineShaderStageCreateInfo ssci{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
			ssci.stage = s.stage;
			ssci.module = s.module;
			ssci.pName = s.entryPoint.c_str();
			stages.PushBack(ssci);
		}

		// Vertex input
		NkVector<VkVertexInputBindingDescription> bindings;
		NkVector<VkVertexInputAttributeDescription> attribs;
		for (uint32 i = 0; i < d.vertexLayout.bindings.Size(); i++) {
			auto &b = d.vertexLayout.bindings[i];
			bindings.PushBack({b.binding, b.stride, ToVkInputRate(b.perInstance)});
		}
		for (uint32 i = 0; i < d.vertexLayout.attributes.Size(); i++) {
			auto &a = d.vertexLayout.attributes[i];
			attribs.PushBack({a.location, a.binding, ToVkVertexFormat(a.format), a.offset});
		}
		VkPipelineVertexInputStateCreateInfo visci{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
		visci.vertexBindingDescriptionCount = (uint32)bindings.Size();
		visci.pVertexBindingDescriptions = bindings.Data();
		visci.vertexAttributeDescriptionCount = (uint32)attribs.Size();
		visci.pVertexAttributeDescriptions = attribs.Data();

		VkPipelineInputAssemblyStateCreateInfo iasci{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
		iasci.topology = ToVkTopology(d.topology);
		iasci.primitiveRestartEnable = VK_FALSE;

		// Viewport dynamique
		VkPipelineViewportStateCreateInfo vpsci{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
		vpsci.viewportCount = 1;
		vpsci.scissorCount = 1;

		VkPipelineRasterizationStateCreateInfo rsci{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
		rsci.polygonMode = ToVkPolygonMode(d.rasterizer.fillMode);
		rsci.cullMode = ToVkCullMode(d.rasterizer.cullMode);
		// COMPENSATION Y VULKAN : coherence viewport / winding.
		// Le moteur inverse Y sur Vulkan via un viewport a HAUTEUR NEGATIVE
		// (NkViewport::flipY, cf. NkVulkanCommandBuffer::SetViewport). Vulkan
		// determine le sens d'enroulement (winding) en coordonnees de FRAMEBUFFER,
		// APRES la transformation viewport : une hauteur negative inverse le signe
		// de l'aire signee, donc un triangle CCW en NDC devient CW a l'ecran.
		// Sans compensation, `frontFace` transmis tel quel fait culler les faces
		// AVANT au lieu des faces ARRIERE : on voit l'interieur des objets, donc
		// des normales opposees -> le dessus du sol s'eclaire comme son dessous
		// (bug d'eclairage Vulkan). GL/DX11/DX12 n'ont pas ce viewport inverse.
		// On inverse donc frontFace ICI, dans l'etat de RASTERISATION uniquement :
		// ni la projection, ni la vue, ni les normales ne sont touchees.
		// NK_VK_NOFACEFIX=1 retablit l'ancien comportement (A/B sans recompiler).
		static int32 sNoFaceFix = -1;
		if (sNoFaceFix == -1) {
			const char *vff = getenv("NK_VK_NOFACEFIX");
			sNoFaceFix = (vff && vff[0] && vff[0] != '0') ? 1 : 0;
		}
		const NkFrontFace wantedFace = d.rasterizer.frontFace;
		const NkFrontFace effectiveFace =
			sNoFaceFix ? wantedFace
					   : (wantedFace == NkFrontFace::NK_FrontFace_CCW ? NkFrontFace::NK_FrontFace_CW
																	  : NkFrontFace::NK_FrontFace_CCW);
		rsci.frontFace = ToVkFrontFace(effectiveFace);
		rsci.depthClampEnable = d.rasterizer.depthClip ? VK_FALSE : VK_TRUE;
		rsci.depthBiasEnable = d.rasterizer.depthBiasConst != 0.f || d.rasterizer.depthBiasSlope != 0.f;
		rsci.depthBiasConstantFactor = d.rasterizer.depthBiasConst;
		rsci.depthBiasSlopeFactor = d.rasterizer.depthBiasSlope;
		rsci.depthBiasClamp = d.rasterizer.depthBiasClamp;
		rsci.lineWidth = 1.f;

		VkPipelineMultisampleStateCreateInfo msci{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
		// (12/11/2026, MSAA) les echantillons sont ceux de la PASSE quand elle est connue (Vulkan les exige
		// egaux a ceux des attachements) : un pipeline cree pendant la passe Geometry multi-echantillonnee
		// sans le dire devient multi-echantillonne ; ailleurs, sa variante (PipelineSampleVariant)
		NkSampleCount pipeSamples = d.samples;
		if (d.renderPass.IsValid() && mRenderPasses.Find(d.renderPass.id))
			pipeSamples = (NkSampleCount)GetVkRenderPassSamples(d.renderPass.id);
		msci.rasterizationSamples = ToVkSamples(pipeSamples);
		msci.alphaToCoverageEnable = d.blend.alphaToCoverage;

		// Depth/stencil
		VkPipelineDepthStencilStateCreateInfo dssci{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
		dssci.depthTestEnable = d.depthStencil.depthTestEnable;
		dssci.depthWriteEnable = d.depthStencil.depthWriteEnable;
		dssci.depthCompareOp = ToVkCompareOp(d.depthStencil.depthCompareOp);
		dssci.stencilTestEnable = d.depthStencil.stencilEnable;

		// Blend attachments
		NkVector<VkPipelineColorBlendAttachmentState> blendAttachs(d.blend.attachments.Size());
		for (uint32 i = 0; i < d.blend.attachments.Size(); i++) {
			auto &a = d.blend.attachments[i];
			blendAttachs[i].blendEnable = a.blendEnable;
			blendAttachs[i].srcColorBlendFactor = ToVkBlendFactor(a.srcColor);
			blendAttachs[i].dstColorBlendFactor = ToVkBlendFactor(a.dstColor);
			blendAttachs[i].colorBlendOp = ToVkBlendOp(a.colorOp);
			blendAttachs[i].srcAlphaBlendFactor = ToVkBlendFactor(a.srcAlpha);
			blendAttachs[i].dstAlphaBlendFactor = ToVkBlendFactor(a.dstAlpha);
			blendAttachs[i].alphaBlendOp = ToVkBlendOp(a.alphaOp);
			blendAttachs[i].colorWriteMask = a.colorWriteMask & 0xF;
		}
		// (20/11/2026) AUTANT D'ETATS DE FUSION QUE LA PASSE A DE CIBLES (Vulkan l'exige). Une passe
		// a plusieurs cibles (Geometry avec la cible des reflets dans l'ecran, NK_SSR=1) recoit aussi les pipelines qui
		// n'en declarent qu'une (ciel, feuillage, lignes...) : les cibles en plus sont completees SANS ECRITURE (masque
		// 0 : la cible garde son effacement) ; a l'inverse, les etats en trop d'un pipeline sont retires (la sortie du
		// nuanceur sans cible est ignoree). Passe a une seule cible et pipeline a un seul etat : rien ne change (au
		// bit).
		if (d.renderPass.IsValid()) {
			if (const auto *rpe = mRenderPasses.Find(d.renderPass.id)) {
				const uint32 nTargets = (uint32)rpe->desc.colorAttachments.Size();
				while ((uint32)blendAttachs.Size() < nTargets) {
					VkPipelineColorBlendAttachmentState without{};
					without.blendEnable = VK_FALSE;
					without.colorWriteMask = 0;
					blendAttachs.PushBack(without);
				}
				if ((uint32)blendAttachs.Size() > nTargets && nTargets > 0u)
					blendAttachs.Resize(nTargets);
			}
		}
		VkPipelineColorBlendStateCreateInfo cbsci{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
		cbsci.attachmentCount = (uint32)blendAttachs.Size();
		cbsci.pAttachments = blendAttachs.Data();

		VkDynamicState dynStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
		VkPipelineDynamicStateCreateInfo dsci{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
		dsci.dynamicStateCount = 2;
		dsci.pDynamicStates = dynStates;

		// Pipeline layout (descriptor set layouts + push constants)
		NkVector<VkDescriptorSetLayout> setLayouts;
		for (uint32 i = 0; i < d.descriptorSetLayouts.Size(); ++i) {
			auto *lit = mDescLayouts.Find(d.descriptorSetLayouts[i].id);
			if (!lit) {
				NK_VK_ERR("CreateGraphicsPipeline: missing descriptor set layout id=%llu\n",
						  (unsigned long long)d.descriptorSetLayouts[i].id);
				return {};
			}
			setLayouts.PushBack(lit->layout);
		}

		NkVector<VkPushConstantRange> pushRanges;
		if (!d.pushConstants.IsEmpty()) {
			for (uint32 i = 0; i < d.pushConstants.Size(); ++i) {
				VkPushConstantRange pcr{};
				pcr.stageFlags = toVkStageFlags(d.pushConstants[i].stages);
				pcr.offset = d.pushConstants[i].offset;
				pcr.size = d.pushConstants[i].size;
				pushRanges.PushBack(pcr);
			}
		} else {
			pushRanges.PushBack({VK_SHADER_STAGE_ALL, 0, 128});
		}

		VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
		plci.setLayoutCount = (uint32)setLayouts.Size();
		plci.pSetLayouts = setLayouts.IsEmpty() ? nullptr : setLayouts.Data();
		plci.pushConstantRangeCount = (uint32)pushRanges.Size();
		plci.pPushConstantRanges = pushRanges.Data();
		VkPipelineLayout layout = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreatePipelineLayout(mDevice, &plci, nullptr, &layout));

		VkGraphicsPipelineCreateInfo gpci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
		gpci.stageCount = (uint32)stages.Size();
		gpci.pStages = stages.Data();
		gpci.pVertexInputState = &visci;
		gpci.pInputAssemblyState = &iasci;
		gpci.pViewportState = &vpsci;
		gpci.pRasterizationState = &rsci;
		gpci.pMultisampleState = &msci;
		gpci.pDepthStencilState = &dssci;
		gpci.pColorBlendState = &cbsci;
		gpci.pDynamicState = &dsci;
		gpci.layout = layout;
		gpci.renderPass = rpit->renderPass;
		gpci.subpass = d.subpass;

		VkPipeline pipe = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateGraphicsPipelines(mDevice, VK_NULL_HANDLE, 1, &gpci, nullptr, &pipe));

		const VkDescriptorSetLayout firstSetLayout = setLayouts.IsEmpty() ? VK_NULL_HANDLE : setLayouts[0];
		uint64 hid = NextId();
		NkVkPipeline vp;
		vp.pipeline = pipe;
		vp.layout = layout;
		vp.descLayout = firstSetLayout;
		vp.isCompute = false;
		// (12/11/2026, MSAA) de quoi en faire une variante a un autre nombre d'echantillons
		vp.samples = (uint32)pipeSamples;
		vp.desc = d;
		vp.desc.debugName = nullptr; // la chaine de l'appelant ne vit pas forcement aussi longtemps
		mPipelines[hid] = vp;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	uint32 NkVulkanDevice::GetVkPipelineSamples(uint64 id) const {
		const auto *it = mPipelines.Find(id);
		return it ? it->samples : 1u;
	}

	NkPipelineHandle NkVulkanDevice::PipelineSampleVariant(NkPipelineHandle p, uint32 samples, NkRenderPassHandle rp) {
		const int32 k = samples == 2 ? 0 : (samples == 4 ? 1 : (samples == 8 ? 2 : (samples == 1 ? 3 : -1)));
		if (k < 0)
			return p;
		NkGraphicsPipelineDesc d;
		{
			threading::NkScopedLockMutex lock(mMutex);
			auto *it = mPipelines.Find(p.id);
			if (!it || it->isCompute || it->samples == samples)
				return p;
			if (it->variants[k] != 0 && mPipelines.Find(it->variants[k]))
				return NkPipelineHandle{it->variants[k]};
			d = it->desc;
		}
		d.samples = (NkSampleCount)samples;
		if (rp.IsValid())
			d.renderPass = rp;
		d.debugName = "variante MSAA";
		// hors du verrou : CreateGraphicsPipeline le prend lui-meme
		const NkPipelineHandle v = CreateGraphicsPipeline(d);
		if (!v.IsValid())
			return p;
		threading::NkScopedLockMutex lock(mMutex);
		auto *it = mPipelines.Find(p.id);
		if (it)
			it->variants[k] = v.id;
		NK_VK_LOG("Pipeline id=%llu : variante a %u echantillon(s) creee (id=%llu)\n", (unsigned long long)p.id,
				  (unsigned)samples, (unsigned long long)v.id);
		return v;
	}

	uint32 NkVulkanDevice::GetVkRenderPassSamples(uint64 id) const {
		const auto *it = mRenderPasses.Find(id);
		if (!it)
			return 1u;
		if (!it->desc.colorAttachments.IsEmpty())
			return (uint32)it->desc.colorAttachments[0].samples;
		return it->desc.hasDepth ? (uint32)it->desc.depthAttachment.samples : 1u;
	}

	uint32 NkVulkanDevice::GetVkFramebufferSamples(uint64 id) const {
		const auto *it = mFramebuffers.Find(id);
		return it ? GetVkRenderPassSamples(it->renderPassHandle.id) : 1u;
	}

	NkPipelineHandle NkVulkanDevice::CreateComputePipeline(const NkComputePipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto sit = mShaders.Find(d.shader.id);
		if (!sit)
			return {};
		if (sit->stages.Empty())
			return {};

		// Descriptor set layouts du pipeline (SANS ça, les SSBO/UBO du kernel ne sont
		// bindés à RIEN -> le compute lit/écrit du vide -> résultat 0). Le graphique
		// le faisait déjà ; le compute l'ignorait. cf NKTensor GPU (bindings 0..N).
		NkVector<VkDescriptorSetLayout> setLayouts;
		for (uint32 i = 0; i < d.descriptorSetLayouts.Size(); ++i) {
			auto *lit = mDescLayouts.Find(d.descriptorSetLayouts[i].id);
			if (!lit) {
				NK_VK_ERR("CreateComputePipeline: descriptor set layout id=%llu absent\n",
						  (unsigned long long)d.descriptorSetLayouts[i].id);
				return {};
			}
			setLayouts.PushBack(lit->layout);
		}
		VkPushConstantRange pcr{VK_SHADER_STAGE_COMPUTE_BIT, 0, 128};
		VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
		plci.setLayoutCount = (uint32)setLayouts.Size();
		plci.pSetLayouts = setLayouts.IsEmpty() ? nullptr : setLayouts.Data();
		plci.pushConstantRangeCount = 1;
		plci.pPushConstantRanges = &pcr;
		VkPipelineLayout layout = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreatePipelineLayout(mDevice, &plci, nullptr, &layout));

		VkComputePipelineCreateInfo cpci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
		cpci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		cpci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
		cpci.stage.module = sit->stages[0].module;
		cpci.stage.pName = sit->stages[0].entryPoint.c_str();
		cpci.layout = layout;

		VkPipeline pipe = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateComputePipelines(mDevice, VK_NULL_HANDLE, 1, &cpci, nullptr, &pipe));

		uint64 hid = NextId();
		mPipelines[hid] = {pipe, layout, VK_NULL_HANDLE, true};
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyPipeline(NkPipelineHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mPipelines.Find(h.id);
		if (!it)
			return;
		// (12/11) ses variantes a d'autres nombres d'echantillons partent avec lui
		for (int32 k = 0; k < 4; ++k)
			if (it->variants[k] != 0) {
				if (auto *v = mPipelines.Find(it->variants[k])) {
					vkDestroyPipeline(mDevice, v->pipeline, nullptr);
					vkDestroyPipelineLayout(mDevice, v->layout, nullptr);
					mPipelines.Erase(it->variants[k]);
				}
			}
		it = mPipelines.Find(h.id);
		if (!it)
			return;
		vkDestroyPipeline(mDevice, it->pipeline, nullptr);
		vkDestroyPipelineLayout(mDevice, it->layout, nullptr);
		mPipelines.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Render Passes
	// =============================================================================
	// Helper : assume mMutex deja pris. Permet a CreateFramebuffer d'auto-creer
	// un RP "implicite" (compatible attachments du fb) sans deadlocker.
	NkRenderPassHandle NkVulkanDevice::CreateRenderPassUnlocked(const NkRenderPassDesc &d) {
		NkVector<VkAttachmentDescription> attachments;
		NkVector<VkAttachmentReference> colorRefs;
		VkAttachmentReference depthRef{};

		for (uint32 i = 0; i < d.colorAttachments.Size(); i++) {
			auto &a = d.colorAttachments[i];
			VkAttachmentDescription ad{};
			ad.format = ToVkFormat(a.format);
			ad.samples = ToVkSamples(a.samples);
			ad.loadOp = ToVkLoadOp(a.loadOp);
			ad.storeOp = ToVkStoreOp(a.storeOp);
			ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
			ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
			ad.initialLayout = a.loadOp == NkLoadOp::NK_LoadOp_Load ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
																	: VK_IMAGE_LAYOUT_UNDEFINED;
			ad.finalLayout = (mCreatingSwapchainRenderPass || d.finalForPresent)
								 ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
								 : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			colorRefs.PushBack({(uint32)attachments.Size(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL});
			attachments.PushBack(ad);
		}
		if (d.hasDepth) {
			auto &a = d.depthAttachment;
			VkAttachmentDescription ad{};
			ad.format = ToVkFormat(a.format);
			ad.samples = ToVkSamples(a.samples);
			ad.loadOp = ToVkLoadOp(a.loadOp);
			ad.storeOp = ToVkStoreOp(a.storeOp);
			ad.stencilLoadOp = ToVkLoadOp(a.stencilLoad);
			ad.stencilStoreOp = ToVkStoreOp(a.stencilStore);
			ad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			// finalLayout = DEPTH_STENCIL_ATTACHMENT toujours. Le NkRenderGraph
			// fait sa propre track des layouts et insere des TextureBarrier
			// explicites avant les pass consommatrices (cf NkRenderGraph::
			// InsertBarriers). Si on finalisait en SHADER_READ ici, le graph
			// aurait un old=DEPTH_WRITE qui ne matche pas le actual=SHADER_READ
			// -> VUID-VkImageMemoryBarrier-oldLayout-01197. Source de verite
			// pour les transitions = NkRenderGraph, pas les RPs.
			ad.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
			depthRef = {(uint32)attachments.Size(), VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
			attachments.PushBack(ad);
		}

		VkSubpassDescription spd{};
		spd.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		spd.colorAttachmentCount = (uint32)colorRefs.Size();
		spd.pColorAttachments = colorRefs.Data();
		if (d.hasDepth)
			spd.pDepthStencilAttachment = &depthRef;

		// Dependance d'entree EXTERNAL -> subpass 0 (version d'origine).
		VkSubpassDependency dep{};
		dep.srcSubpass = VK_SUBPASS_EXTERNAL;
		dep.dstSubpass = 0;
		dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
		dep.dstStageMask = dep.srcStageMask;
		dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

		VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
		rpci.attachmentCount = (uint32)attachments.Size();
		rpci.pAttachments = attachments.Data();
		rpci.subpassCount = 1;
		rpci.pSubpasses = &spd;
		rpci.dependencyCount = 1;
		rpci.pDependencies = &dep;

		VkRenderPass rp = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateRenderPass(mDevice, &rpci, nullptr, &rp));
		uint64 hid = NextId();
		mRenderPasses[hid] = {rp, d};
		NkRenderPassHandle h;
		h.id = hid;
		return h;
	}

	NkRenderPassHandle NkVulkanDevice::CreateRenderPass(const NkRenderPassDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		return CreateRenderPassUnlocked(d);
	}

	void NkVulkanDevice::DestroyRenderPass(NkRenderPassHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mRenderPasses.Find(h.id);
		if (!it)
			return;
		vkDestroyRenderPass(mDevice, it->renderPass, nullptr);
		mRenderPasses.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Framebuffers
	// =============================================================================
	NkFramebufferHandle NkVulkanDevice::CreateFramebuffer(const NkFramebufferDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto rpit = mRenderPasses.Find(d.renderPass.id);

		// Fallback : si l'appelant n'a pas fourni de renderPass (convention
		// OpenGL "le fb porte tout"), on en cree un automatiquement a partir
		// des formats des attachments. Garantit un fb VK toujours utilisable
		// par BeginRenderPass(rp=null, fb).
		NkRenderPassHandle implicitRP{};
		if (!rpit && d.renderPass.id == 0) {
			NkRenderPassDesc rpd;
			rpd.colorAttachments.Reserve((uint32)d.colorAttachments.Size());
			for (uint32 i = 0; i < d.colorAttachments.Size(); ++i) {
				auto *tx = mTextures.Find(d.colorAttachments[i].id);
				if (!tx)
					return {};
				NkAttachmentDesc ad;
				ad.format = tx->desc.format;
				ad.samples = tx->desc.samples;
				ad.loadOp = NkLoadOp::NK_LoadOp_Clear;
				ad.storeOp = NkStoreOp::NK_StoreOp_Store;
				rpd.colorAttachments.PushBack(ad);
			}
			if (d.depthAttachment.IsValid()) {
				auto *tx = mTextures.Find(d.depthAttachment.id);
				if (!tx)
					return {};
				rpd.depthAttachment.format = tx->desc.format;
				rpd.depthAttachment.samples = tx->desc.samples;
				rpd.depthAttachment.loadOp = NkLoadOp::NK_LoadOp_Clear;
				rpd.depthAttachment.storeOp = NkStoreOp::NK_StoreOp_Store;
				rpd.hasDepth = true;
			}
			implicitRP = CreateRenderPassUnlocked(rpd);
			rpit = mRenderPasses.Find(implicitRP.id);
		}

		if (!rpit)
			return {};

		// Track le NkRenderPassHandle public (soit fourni, soit l'auto-cree).
		const NkRenderPassHandle rpHandle = (d.renderPass.id != 0) ? d.renderPass : implicitRP;

		NkVector<VkImageView> views;
		uint64 viewIds[9] = {}; // les textures des vues, pour reconnaitre une cible detruite
		uint32 nViewIds = 0;
		for (uint32 i = 0; i < d.colorAttachments.Size(); i++) {
			auto it = mTextures.Find(d.colorAttachments[i].id);
			if (it) {
				views.PushBack(it->view);
				if (nViewIds < 9)
					viewIds[nViewIds++] = d.colorAttachments[i].id;
			}
		}
		if (d.depthAttachment.IsValid()) {
			auto it = mTextures.Find(d.depthAttachment.id);
			if (it) {
				views.PushBack(it->view);
				if (nViewIds < 9)
					viewIds[nViewIds++] = d.depthAttachment.id;
			}
		}
		VkFramebufferCreateInfo fci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
		fci.renderPass = (VkRenderPass)rpit->renderPass;
		fci.attachmentCount = (uint32)views.Size();
		fci.pAttachments = views.Data();
		fci.width = d.width;
		fci.height = d.height;
		fci.layers = d.layers;
		VkFramebuffer fb = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateFramebuffer(mDevice, &fci, nullptr, &fb));
		uint64 hid = NextId();
		NkVkFramebuffer fbRec{};
		fbRec.framebuffer = fb;
		fbRec.w = d.width;
		fbRec.h = d.height;
		fbRec.renderPass = rpit->renderPass;
		fbRec.renderPassHandle = rpHandle;
		fbRec.colorCount = (uint32)rpit->desc.colorAttachments.Size();
		fbRec.hasDepth = rpit->desc.hasDepth;
		for (uint32 k = 0; k < nViewIds; ++k) //
			fbRec.texIds[k] = viewIds[k];
		fbRec.nTex = nViewIds;
		fbRec.generation = mGenerationDestructions;
		mFramebuffers[hid] = fbRec;
		NkFramebufferHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyFramebuffer(NkFramebufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mFramebuffers.Find(h.id);
		if (!it)
			return;
		vkDestroyFramebuffer(mDevice, it->framebuffer, nullptr);
		mFramebuffers.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Descriptor Sets
	// =============================================================================
	NkDescSetHandle NkVulkanDevice::CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto toVkStageFlags = [](NkShaderStage stages) -> VkShaderStageFlags {
			const uint32 bits = (uint32)stages;
			VkShaderStageFlags out = 0;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Vertex)
				out |= VK_SHADER_STAGE_VERTEX_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Fragment)
				out |= VK_SHADER_STAGE_FRAGMENT_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Geometry)
				out |= VK_SHADER_STAGE_GEOMETRY_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Tess_Ctrl)
				out |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Tess_Eval)
				out |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
			if (bits & (uint32)NkShaderStage::NK_SLStage_Compute)
				out |= VK_SHADER_STAGE_COMPUTE_BIT;
#ifdef VK_SHADER_STAGE_MESH_BIT_EXT
			if (bits & (uint32)NkShaderStage::NK_SLStage_Mesh)
				out |= VK_SHADER_STAGE_MESH_BIT_EXT;
#endif
#ifdef VK_SHADER_STAGE_TASK_BIT_EXT
			if (bits & (uint32)NkShaderStage::NK_SLStage_Task)
				out |= VK_SHADER_STAGE_TASK_BIT_EXT;
#endif
			return out != 0 ? out : VK_SHADER_STAGE_ALL;
		};
		NkVector<VkDescriptorSetLayoutBinding> bindings(d.bindings.Size());
		for (uint32 i = 0; i < d.bindings.Size(); i++) {
			bindings[i].binding = d.bindings[i].binding;
			bindings[i].descriptorType = ToVkDescriptorType(d.bindings[i].type);
			bindings[i].descriptorCount = d.bindings[i].count;
			bindings[i].stageFlags = toVkStageFlags(d.bindings[i].stages);
		}
		// Pour chaque binding : flag UPDATE_AFTER_BIND_BIT pour permettre les
		// BindTextureSampler (= vkUpdateDescriptorSets) tant que le set est
		// bindé à un cmd buffer en cours d'execution (cf. pool flag plus haut).
		// Pattern courant pour les renderers : re-bind tex entre draws sans
		// invalider le cmd buffer.
		NkVector<VkDescriptorBindingFlags> bindingFlags(d.bindings.Size());
		for (uint32 i = 0; i < d.bindings.Size(); ++i) {
			bindingFlags[i] = VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
			// (13/11/2026, plan RTX etape 1) une TLAS ne se met a jour apres liaison que si la carte le permet
			if (d.bindings[i].type == NkDescriptorType::NK_DescriptorType_Acceleration_Structure && !mRtUpdateAfterBind)
				bindingFlags[i] = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
		}
		VkDescriptorSetLayoutBindingFlagsCreateInfo bfci{
			VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
		bfci.bindingCount = (uint32)bindingFlags.Size();
		bfci.pBindingFlags = bindingFlags.Data();

		VkDescriptorSetLayoutCreateInfo dlci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
		dlci.pNext = &bfci;
		dlci.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
		dlci.bindingCount = (uint32)bindings.Size();
		dlci.pBindings = bindings.Data();
		VkDescriptorSetLayout layout = VK_NULL_HANDLE;
		NK_VK_CHECK(vkCreateDescriptorSetLayout(mDevice, &dlci, nullptr, &layout));
		uint64 hid = NextId();
		mDescLayouts[hid] = {layout, d};
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::DestroyDescriptorSetLayout(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mDescLayouts.Find(h.id);
		if (!it)
			return;
		vkDestroyDescriptorSetLayout(mDevice, it->layout, nullptr);
		mDescLayouts.Erase(h.id);
		h.id = 0;
	}

	// (21/12/2026) UN POOL DE DESCRIPTEURS DE PLUS ; il devient celui qui donne. Faux : la carte refuse.
	bool NkVulkanDevice::OpenDescPool() {
		VkDescriptorPool fresh = VK_NULL_HANDLE;
		VkDescriptorPoolSize poolSizes[] = {
			// 20480 : supporte la croissance dynamique du pool object-UBO de NkRender3D
			// (cap max 4096 × 2 frames × 2 UBO/set = 16384) + globals/lights/mirror.
			{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 20480},
			{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 256},
			{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000},
			{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 256},
			{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4096},
			{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000},
			{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 256},
			{VK_DESCRIPTOR_TYPE_SAMPLER, 256},
			{VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 64},
			// (13/11/2026, plan RTX etape 1) les TLAS lues par rayQuery : cette derniere entree n'est COMPTEE que si
			// les structures d'acceleration sont actives (le type n'existe pas sans l'extension)
			{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 64},
		};
		VkDescriptorPoolCreateInfo dpci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
		// UPDATE_AFTER_BIND_BIT : permet de updater un descriptor set tant qu'il
		// est bindé à un cmd buffer (sans ce flag, vkUpdateDescriptorSets sur
		// un set bindé invalide le cmd buffer entier : VUID-...commandBuffer-
		// recording). Pattern Vulkan 1.2+ standard pour les renderers qui
		// re-bindent textures/samplers entre draws (cas Render2D atlas, etc).
		dpci.flags =
			VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT | VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
		dpci.maxSets = 12288; // cap 4096 × 2 frames = 8192 sets objet + globals/mirror/matériaux
		dpci.poolSizeCount = (uint32)(sizeof(poolSizes) / sizeof(poolSizes[0])) - (mRtActive ? 0u : 1u);
		dpci.pPoolSizes = poolSizes;
		NK_VK_CHECKRET(vkCreateDescriptorPool(mDevice, &dpci, nullptr, &fresh), "vkCreateDescriptorPool");
		mDescPool = fresh;
		mDescPools.PushBack(fresh);
		return true;
	}

	NkDescSetHandle NkVulkanDevice::AllocateDescriptorSet(NkDescSetHandle layoutHandle) {
		threading::NkScopedLockMutex lock(mMutex);
		auto lit = mDescLayouts.Find(layoutHandle.id);
		if (!lit)
			return {};
		VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
		ai.descriptorPool = mDescPool;
		ai.descriptorSetCount = 1;
		ai.pSetLayouts = &lit->layout;
		VkDescriptorSet set = VK_NULL_HANDLE;
		// (20/11/2026) UN REFUS REND UNE POIGNEE INVALIDE. Avant : le refus (le pool plein :
		// VK_ERROR_OUT_OF_POOL_MEMORY, -1000069000) etait journalise puis un jeu NUL etait enregistre sous une poignee
		// VALIDE ; l'appelant, qui teste IsValid(), l'ecrivait et le liait : le pilote plantait plus loin (NKCraft des
		// 4 lampes allumees : la croissance du pool d'objets de NkRender3D jusqu'a 4096 x 3 images en vol).
		VkResult r = vkAllocateDescriptorSets(mDevice, &ai, &set);
		// (21/12/2026) LE POOL PLEIN EN OUVRE UN AUTRE. Avant, le pool d'objets de NkRender3D plafonnait a 3 775
		// dessins par image (12 288 jeux pour trois images en vol) : une grande scene perdait les dessins suivants. La
		// place rendue dans les autres pools sert d'abord ; un jeu que meme un pool neuf refuse ne le garde pas ouvert.
		if (r == VK_ERROR_OUT_OF_POOL_MEMORY || r == VK_ERROR_FRAGMENTED_POOL) {
			static const char *sUnique = getenv("NK_VK_POOL_UNIQUE"); // 1 : le refus d'avant (la contre-epreuve)
			if (!(sUnique && sUnique[0] == '1')) {
				const VkDescriptorPool full = mDescPool;
				for (usize i = 0; i < mDescPools.Size() && r != VK_SUCCESS; ++i) {
					if (mDescPools[i] == full)
						continue;
					ai.descriptorPool = mDescPools[i];
					set = VK_NULL_HANDLE;
					r = vkAllocateDescriptorSets(mDevice, &ai, &set);
					if (r == VK_SUCCESS)
						mDescPool = mDescPools[i];
				}
				if (r != VK_SUCCESS && OpenDescPool()) {
					ai.descriptorPool = mDescPool;
					set = VK_NULL_HANDLE;
					r = vkAllocateDescriptorSets(mDevice, &ai, &set);
					if (r == VK_SUCCESS) {
						NK_VK_LOG("pool de descripteurs plein : le numero %u s'ouvre\n", (unsigned)mDescPools.Size());
					} else {
						vkDestroyDescriptorPool(mDevice, mDescPool, nullptr);
						mDescPools.PopBack();
						mDescPool = full;
					}
				}
			}
		}
		if (r != VK_SUCCESS || set == VK_NULL_HANDLE) {
			NK_VK_ERR("vkAllocateDescriptorSets refuse : VkResult=%d (poignee invalide rendue)\n", (int)r);
			return {};
		}
		uint64 hid = NextId();
		mDescSets[hid] = {set, layoutHandle.id};
		mDescSets[hid].pool = mDescPool;
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkVulkanDevice::FreeDescriptorSet(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mDescSets.Find(h.id);
		if (!it)
			return;
		vkFreeDescriptorSets(mDevice, it->pool, 1, &it->set);
		mDescSets.Erase(h.id);
		h.id = 0;
	}

	void NkVulkanDevice::UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 n) {
		NkVector<VkWriteDescriptorSet> vkWrites;
		NkVector<VkDescriptorBufferInfo> bufInfos;
		bufInfos.Reserve(n);
		NkVector<VkDescriptorImageInfo> imgInfos;
		imgInfos.Reserve(n);
		// (13/11/2026, plan RTX etape 1) les TLAS : la structure et son enregistrement chaine (adresses stables :
		// reserve)
		NkVector<VkAccelerationStructureKHR> asHandles;
		asHandles.Reserve(n);
		NkVector<VkWriteDescriptorSetAccelerationStructureKHR> asInfos;
		asInfos.Reserve(n);

		for (uint32 i = 0; i < n; i++) {
			auto &w = writes[i];
			auto sit = mDescSets.Find(w.set.id);
			if (!sit)
				continue;
			{ // (02/12/2026) ce que la liaison lie, par identifiant ; le jeu sera reverifie a sa liaison
				const uint32 key = w.binding | (w.arrayElem << 16);
				uint32 k = 0;
				while (k < sit->nLinks && sit->links[k].key != key)
					++k;
				if (k == sit->nLinks && sit->nLinks < NkVkDescSet::kMaxLinks) {
					sit->links[k].key = key;
					++sit->nLinks;
				}
				if (k < sit->nLinks) {
					sit->links[k].texId = w.texture.id;
					sit->links[k].bufId = w.buffer.id;
					sit->links[k].sampId = w.sampler.id;
				}
				sit->generation = 0;
			}
			VkWriteDescriptorSet ws{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
			ws.dstSet = sit->set;
			ws.dstBinding = w.binding;
			ws.dstArrayElement = w.arrayElem;
			ws.descriptorType = ToVkDescriptorType(w.type);
			ws.descriptorCount = 1;

			if (w.type == NkDescriptorType::NK_DescriptorType_Acceleration_Structure) {
				auto ait = mAccels.Find(w.accelStruct.id);
				if (!mRtActive || !ait || ait->as == VK_NULL_HANDLE)
					continue;
				asHandles.PushBack(ait->as);
				VkWriteDescriptorSetAccelerationStructureKHR wa{
					VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
				wa.accelerationStructureCount = 1;
				wa.pAccelerationStructures = &asHandles[asHandles.Size() - 1];
				asInfos.PushBack(wa);
				ws.pNext = &asInfos[asInfos.Size() - 1];
			} else if (w.buffer.IsValid()) {
				auto bit = mBuffers.Find(w.buffer.id);
				if (!bit)
					continue;
				bufInfos.PushBack({bit->buffer, w.bufferOffset, w.bufferRange > 0 ? w.bufferRange : VK_WHOLE_SIZE});
				ws.pBufferInfo = &bufInfos[bufInfos.Size() - 1];
			} else if (w.texture.IsValid()) {
				auto tit = mTextures.Find(w.texture.id);
				VkSampler samp = VK_NULL_HANDLE;
				if (w.sampler.IsValid()) {
					auto sit2 = mSamplers.Find(w.sampler.id);
					if (sit2)
						samp = sit2->sampler;
				}
				if (!tit)
					continue;
				// Convention : la layout dans le descriptor doit etre celle attendue par
				// le shader au moment du sample/load. Pour les sampled images on force
				// SHADER_READ_ONLY_OPTIMAL (toutes les mips/layers seront mises dans cet
				// etat par CreateTexture/Blit chain), pour les storage images GENERAL.
				// Cela evite les erreurs VUID-vkCmdDraw-None-09600 quand un caller laisse
				// textureLayout = NK_UNDEFINED ou NK_TRANSFER_DST par accident.
				VkImageLayout descLayout;
				switch (w.type) {
					case NkDescriptorType::NK_DescriptorType_Sampled_Texture:
					case NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler:
					case NkDescriptorType::NK_DescriptorType_Input_Attachment:
						descLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
						break;
					case NkDescriptorType::NK_DescriptorType_Storage_Texture:
						descLayout = VK_IMAGE_LAYOUT_GENERAL;
						break;
					default:
						descLayout = ToVkImageLayout(w.textureLayout);
						break;
				}
				imgInfos.PushBack({samp, tit->view, descLayout});
				ws.pImageInfo = &imgInfos[imgInfos.Size() - 1];
			}
			vkWrites.PushBack(ws);
		}
		if (!vkWrites.Empty())
			vkUpdateDescriptorSets(mDevice, (uint32)vkWrites.Size(), vkWrites.Data(), 0, nullptr);
	}

