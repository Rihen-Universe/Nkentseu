/**
 * @file NkVulkanDeviceConversions.inl
 * @brief Les conversions du périphérique Vulkan : formats, filtres, adressage, comparaisons, mélange, topologies,
 *        rastérisation, échantillons, types d'image et de vue, étapes, descripteurs, chargement et rangement,
 *        dispositions d'image et formats de sommets, des énumérations NKRHI vers celles de Vulkan.
 * @note Morceau de NkVulkanDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkVulkanDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Conversions Vk
	// =============================================================================
	VkFormat NkVulkanDevice::ToVkFormat(NkGPUFormat f) {
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R8_Unorm:
				return VK_FORMAT_R8_UNORM;
			case NkGPUFormat::NK_GPUFormat_RG8_Unorm:
				return VK_FORMAT_R8G8_UNORM;
			case NkGPUFormat::NK_GPUFormat_RGBA8_Unorm:
				return VK_FORMAT_R8G8B8A8_UNORM;
			case NkGPUFormat::NK_GPUFormat_RGBA8_SRGB:
				return VK_FORMAT_R8G8B8A8_SRGB;
			case NkGPUFormat::NK_GPUFormat_BGRA8_Unorm:
				return VK_FORMAT_B8G8R8A8_UNORM;
			case NkGPUFormat::NK_GPUFormat_BGRA8_SRGB:
				return VK_FORMAT_B8G8R8A8_SRGB;
			case NkGPUFormat::NK_GPUFormat_R16_Float:
				return VK_FORMAT_R16_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
				return VK_FORMAT_R16G16_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_RGBA16_Float:
				return VK_FORMAT_R16G16B16A16_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_R32_Float:
				return VK_FORMAT_R32_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
				return VK_FORMAT_R32G32_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_RGB32_Float:
				return VK_FORMAT_R32G32B32_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_RGBA32_Float:
				return VK_FORMAT_R32G32B32A32_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_R32_Uint:
				return VK_FORMAT_R32_UINT;
			case NkGPUFormat::NK_GPUFormat_RG32_Uint:
				return VK_FORMAT_R32G32_UINT;
			case NkGPUFormat::NK_GPUFormat_D16_Unorm:
				return VK_FORMAT_D16_UNORM;
			case NkGPUFormat::NK_GPUFormat_D32_Float:
				return VK_FORMAT_D32_SFLOAT;
			case NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint:
				return VK_FORMAT_D24_UNORM_S8_UINT;
			case NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint:
				return VK_FORMAT_D32_SFLOAT_S8_UINT;
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm:
				return VK_FORMAT_BC1_RGB_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB:
				return VK_FORMAT_BC1_RGB_SRGB_BLOCK;
			// ⚠️ Completes le 2026-09-07 : `NK_GPUFormat_BC3_SRGB` et `NK_GPUFormat_BC5_Snorm` tombaient
			// au `default:`, donc sur un format NON COMPRESSE. Le meme trou a fait
			// planter le pilote DX11 (33 Mo lus dans un tampon de 8) et produit 25
			// erreurs sur OpenGL. Trouve en cherchant le defaut dans TOUS les
			// dorsaux le jour ou il a ete corrige dans un seul.
			case NkGPUFormat::NK_GPUFormat_BC3_Unorm:
				return VK_FORMAT_BC3_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC3_SRGB:
				return VK_FORMAT_BC3_SRGB_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC5_Unorm:
				return VK_FORMAT_BC5_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC5_Snorm:
				return VK_FORMAT_BC5_SNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC7_Unorm:
				return VK_FORMAT_BC7_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_BC7_SRGB:
				return VK_FORMAT_BC7_SRGB_BLOCK;
			case NkGPUFormat::NK_GPUFormat_ETC2_RGB_Unorm:
				return VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_ASTC_4_X4_Unorm:
				return VK_FORMAT_ASTC_4x4_UNORM_BLOCK;
			case NkGPUFormat::NK_GPUFormat_ASTC_4_X4_SRGB:
				return VK_FORMAT_ASTC_4x4_SRGB_BLOCK;
			case NkGPUFormat::NK_GPUFormat_R11G11B10_Float:
				return VK_FORMAT_B10G11R11_UFLOAT_PACK32;
			case NkGPUFormat::NK_GPUFormat_A2B10G10R10_Unorm:
				return VK_FORMAT_A2B10G10R10_UNORM_PACK32;
			default:
				return VK_FORMAT_R8G8B8A8_UNORM;
		}
	}

	VkFilter NkVulkanDevice::ToVkFilter(NkFilter f) {
		return f == NkFilter::NK_Filter_Nearest ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
	}

	VkSamplerMipmapMode NkVulkanDevice::ToVkMipFilter(NkMipFilter f) {
		return f == NkMipFilter::NK_MipFilter_Nearest ? VK_SAMPLER_MIPMAP_MODE_NEAREST : VK_SAMPLER_MIPMAP_MODE_LINEAR;
	}

	VkSamplerAddressMode NkVulkanDevice::ToVkAddressMode(NkAddressMode a) {
		switch (a) {
			case NkAddressMode::NK_AddressMode_Repeat:
				return VK_SAMPLER_ADDRESS_MODE_REPEAT;
			case NkAddressMode::NK_AddressMode_Mirrored_Repeat:
				return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
			case NkAddressMode::NK_AddressMode_Clamp_To_Edge:
				return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
			case NkAddressMode::NK_AddressMode_Clamp_To_Border:
				return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
			default:
				return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		}
	}

	VkCompareOp NkVulkanDevice::ToVkCompareOp(NkCompareOp op) {
		switch (op) {
			case NkCompareOp::NK_CompareOp_Never:
				return VK_COMPARE_OP_NEVER;
			case NkCompareOp::NK_CompareOp_Less:
				return VK_COMPARE_OP_LESS;
			case NkCompareOp::NK_CompareOp_Equal:
				return VK_COMPARE_OP_EQUAL;
			case NkCompareOp::NK_CompareOp_Less_Equal:
				return VK_COMPARE_OP_LESS_OR_EQUAL;
			case NkCompareOp::NK_CompareOp_Greater:
				return VK_COMPARE_OP_GREATER;
			case NkCompareOp::NK_CompareOp_Not_Equal:
				return VK_COMPARE_OP_NOT_EQUAL;
			case NkCompareOp::NK_CompareOp_Greater_Equal:
				return VK_COMPARE_OP_GREATER_OR_EQUAL;
			default:
				return VK_COMPARE_OP_ALWAYS;
		}
	}

	VkBlendFactor NkVulkanDevice::ToVkBlendFactor(NkBlendFactor f) {
		switch (f) {
			case NkBlendFactor::NK_BlendFactor_Zero:
				return VK_BLEND_FACTOR_ZERO;
			case NkBlendFactor::NK_BlendFactor_One:
				return VK_BLEND_FACTOR_ONE;
			case NkBlendFactor::NK_BlendFactor_Src_Color:
				return VK_BLEND_FACTOR_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Color:
				return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha:
				return VK_BLEND_FACTOR_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha:
				return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Dst_Alpha:
				return VK_BLEND_FACTOR_DST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Alpha:
				return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha_Saturate:
				return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
			default:
				return VK_BLEND_FACTOR_ONE;
		}
	}

	VkBlendOp NkVulkanDevice::ToVkBlendOp(NkBlendOp op) {
		switch (op) {
			case NkBlendOp::NK_BlendOp_Add:
				return VK_BLEND_OP_ADD;
			case NkBlendOp::NK_BlendOp_Sub:
				return VK_BLEND_OP_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Rev_Sub:
				return VK_BLEND_OP_REVERSE_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Min:
				return VK_BLEND_OP_MIN;
			case NkBlendOp::NK_BlendOp_Max:
				return VK_BLEND_OP_MAX;
			default:
				return VK_BLEND_OP_ADD;
		}
	}

	VkPrimitiveTopology NkVulkanDevice::ToVkTopology(NkPrimitiveTopology t) {
		switch (t) {
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List:
				return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Strip:
				return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_List:
				return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip:
				return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Point_List:
				return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Patch_List:
				return VK_PRIMITIVE_TOPOLOGY_PATCH_LIST;
			default:
				return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		}
	}

	VkPolygonMode NkVulkanDevice::ToVkPolygonMode(NkFillMode f) {
		switch (f) {
			case NkFillMode::NK_FillMode_Wireframe:
				return VK_POLYGON_MODE_LINE;
			case NkFillMode::NK_FillMode_Point:
				return VK_POLYGON_MODE_POINT;
			default:
				return VK_POLYGON_MODE_FILL;
		}
	}

	VkCullModeFlags NkVulkanDevice::ToVkCullMode(NkCullMode c) {
		switch (c) {
			case NkCullMode::NK_CullMode_None:
				return VK_CULL_MODE_NONE;
			case NkCullMode::NK_CullMode_Front:
				return VK_CULL_MODE_FRONT_BIT;
			default:
				return VK_CULL_MODE_BACK_BIT;
		}
	}

	VkFrontFace NkVulkanDevice::ToVkFrontFace(NkFrontFace f) {
		return f == NkFrontFace::NK_FrontFace_CW ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
	}

	VkSampleCountFlagBits NkVulkanDevice::ToVkSamples(NkSampleCount s) {
		switch (s) {
			case NkSampleCount::NK_SampleCount_S2:
				return VK_SAMPLE_COUNT_2_BIT;
			case NkSampleCount::NK_SampleCount_S4:
				return VK_SAMPLE_COUNT_4_BIT;
			case NkSampleCount::NK_SampleCount_S8:
				return VK_SAMPLE_COUNT_8_BIT;
			case NkSampleCount::NK_SampleCount_S16:
				return VK_SAMPLE_COUNT_16_BIT;
			default:
				return VK_SAMPLE_COUNT_1_BIT;
		}
	}

	VkImageType NkVulkanDevice::ToVkImageType(NkTextureType t) {
		switch (t) {
			case NkTextureType::NK_TextureType_Tex_1D:
				return VK_IMAGE_TYPE_1D;
			case NkTextureType::NK_TextureType_Tex_3D:
				return VK_IMAGE_TYPE_3D;
			default:
				return VK_IMAGE_TYPE_2D;
		}
	}

	VkImageViewType NkVulkanDevice::ToVkImageViewType(NkTextureType t, bool cube, uint32 layers) {
		if (cube && layers > 6)
			return VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
		if (cube)
			return VK_IMAGE_VIEW_TYPE_CUBE;
		switch (t) {
			case NkTextureType::NK_TextureType_Tex_1D:
				return VK_IMAGE_VIEW_TYPE_1D;
			case NkTextureType::NK_TextureType_Tex_3D:
				return VK_IMAGE_VIEW_TYPE_3D;
			case NkTextureType::NK_TextureType_Tex_2D_Array:
				return VK_IMAGE_VIEW_TYPE_2D_ARRAY;
			default:
				return VK_IMAGE_VIEW_TYPE_2D;
		}
	}

	VkShaderStageFlagBits NkVulkanDevice::ToVkShaderStage(NkShaderStage s) {
		switch (s) {
			case NkShaderStage::NK_SLStage_Vertex:
				return VK_SHADER_STAGE_VERTEX_BIT;
			case NkShaderStage::NK_SLStage_Fragment:
				return VK_SHADER_STAGE_FRAGMENT_BIT;
			case NkShaderStage::NK_SLStage_Geometry:
				return VK_SHADER_STAGE_GEOMETRY_BIT;
			case NkShaderStage::NK_SLStage_Tess_Ctrl:
				return VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
			case NkShaderStage::NK_SLStage_Tess_Eval:
				return VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
			case NkShaderStage::NK_SLStage_Compute:
				return VK_SHADER_STAGE_COMPUTE_BIT;
			default:
				return VK_SHADER_STAGE_ALL;
		}
	}

	VkDescriptorType NkVulkanDevice::ToVkDescriptorType(NkDescriptorType t) {
		switch (t) {
			case NkDescriptorType::NK_DescriptorType_Uniform_Buffer:
				return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			case NkDescriptorType::NK_DescriptorType_Uniform_Buffer_Dynamic:
				return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
			case NkDescriptorType::NK_DescriptorType_Storage_Buffer:
				return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			case NkDescriptorType::NK_DescriptorType_Storage_Buffer_Dynamic:
				return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
			case NkDescriptorType::NK_DescriptorType_Sampled_Texture:
				return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
			case NkDescriptorType::NK_DescriptorType_Storage_Texture:
				return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
			case NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler:
				return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			case NkDescriptorType::NK_DescriptorType_Sampler:
				return VK_DESCRIPTOR_TYPE_SAMPLER;
			case NkDescriptorType::NK_DescriptorType_Input_Attachment:
				return VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
			case NkDescriptorType::NK_DescriptorType_Acceleration_Structure:
				return VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
			default:
				return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		}
	}

	VkAttachmentLoadOp NkVulkanDevice::ToVkLoadOp(NkLoadOp op) {
		switch (op) {
			case NkLoadOp::NK_LoadOp_Clear:
				return VK_ATTACHMENT_LOAD_OP_CLEAR;
			case NkLoadOp::NK_LoadOp_Load:
				return VK_ATTACHMENT_LOAD_OP_LOAD;
			default:
				return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		}
	}

	VkAttachmentStoreOp NkVulkanDevice::ToVkStoreOp(NkStoreOp op) {
		switch (op) {
			case NkStoreOp::NK_StoreOp_Store:
				return VK_ATTACHMENT_STORE_OP_STORE;
			default:
				return VK_ATTACHMENT_STORE_OP_DONT_CARE;
		}
	}

	VkImageLayout NkVulkanDevice::ToVkImageLayout(NkResourceState s) {
		switch (s) {
			case NkResourceState::NK_ResourceState_Undefined:
				return VK_IMAGE_LAYOUT_UNDEFINED;
			case NkResourceState::NK_ResourceState_Render_Target:
				return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			case NkResourceState::NK_ResourceState_Depth_Read:
				return VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
			case NkResourceState::NK_ResourceState_Depth_Write:
				return VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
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
	}

	VkVertexInputRate NkVulkanDevice::ToVkInputRate(bool inst) {
		return inst ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX;
	}

	VkFormat NkVulkanDevice::ToVkVertexFormat(NkVertexFormat f) {
		switch (f) {
			case NkVertexFormat::NK_GPUFormat_R8_Unorm:
				return VK_FORMAT_R8_UNORM;
			case NkVertexFormat::NK_GPUFormat_RG8_Unorm:
				return VK_FORMAT_R8G8_UNORM;
			case NkVertexFormat::NK_GPUFormat_RGBA8_Unorm:
			case NkVertexFormat::NK_GPUFormat_R8G8B8A8_Unorm_Packed:
				return VK_FORMAT_R8G8B8A8_UNORM;
			case NkVertexFormat::NK_GPUFormat_RGBA8_Snorm:
				return VK_FORMAT_R8G8B8A8_SNORM;
			case NkVertexFormat::NK_GPUFormat_R16_Float:
				return VK_FORMAT_R16_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_RG16_Float:
				return VK_FORMAT_R16G16_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_RGBA16_Float:
				return VK_FORMAT_R16G16B16A16_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_R16_Uint:
				return VK_FORMAT_R16_UINT;
			case NkVertexFormat::NK_GPUFormat_RG16_Uint:
				return VK_FORMAT_R16G16_UINT;
			case NkVertexFormat::NK_GPUFormat_RGBA16_Uint:
				return VK_FORMAT_R16G16B16A16_UINT;
			case NkVertexFormat::NK_GPUFormat_R32_Float:
				return VK_FORMAT_R32_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_RG32_Float:
				return VK_FORMAT_R32G32_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_RGB32_Float:
				return VK_FORMAT_R32G32B32_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Float:
				return VK_FORMAT_R32G32B32A32_SFLOAT;
			case NkVertexFormat::NK_GPUFormat_R32_Uint:
				return VK_FORMAT_R32_UINT;
			case NkVertexFormat::NK_GPUFormat_RG32_Uint:
				return VK_FORMAT_R32G32_UINT;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Uint:
				return VK_FORMAT_R32G32B32A32_UINT;
			case NkVertexFormat::NK_GPUFormat_R32_Sint:
				return VK_FORMAT_R32_SINT;
			case NkVertexFormat::NK_GPUFormat_RG32_Sint:
				return VK_FORMAT_R32G32_SINT;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Sint:
				return VK_FORMAT_R32G32B32A32_SINT;
			case NkVertexFormat::NK_GPUFormat_A2B10G10R10_Unorm:
				return VK_FORMAT_A2B10G10R10_UNORM_PACK32;
			default:
				return VK_FORMAT_R32G32B32_SFLOAT;
		}
	}

