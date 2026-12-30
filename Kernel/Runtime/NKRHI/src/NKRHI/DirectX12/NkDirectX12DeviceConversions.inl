/**
 * @file NkDirectX12DeviceConversions.inl
 * @brief Les conversions du périphérique DirectX 12 : formats, filtres, adressage, topologies, états de mélange
 *        et de ressource, des énumérations NKRHI vers celles de DXGI et de D3D12.
 * @note Morceau de NkDirectX12Device.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkDirectX12Device.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Conversions
	// =============================================================================
	DXGI_FORMAT NkDirectX12Device::ToDXGIFormat(NkGPUFormat f) {
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R8_Unorm:
				return DXGI_FORMAT_R8_UNORM;
			case NkGPUFormat::NK_GPUFormat_RG8_Unorm:
				return DXGI_FORMAT_R8G8_UNORM;
			case NkGPUFormat::NK_GPUFormat_RGBA8_Unorm:
				return DXGI_FORMAT_R8G8B8A8_UNORM;
			case NkGPUFormat::NK_GPUFormat_RGBA8_SRGB:
				return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
			case NkGPUFormat::NK_GPUFormat_BGRA8_Unorm:
				return DXGI_FORMAT_B8G8R8A8_UNORM;
			case NkGPUFormat::NK_GPUFormat_BGRA8_SRGB:
				return DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
			case NkGPUFormat::NK_GPUFormat_R16_Float:
				return DXGI_FORMAT_R16_FLOAT;
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
				return DXGI_FORMAT_R16G16_FLOAT;
			case NkGPUFormat::NK_GPUFormat_RGBA16_Float:
				return DXGI_FORMAT_R16G16B16A16_FLOAT;
			case NkGPUFormat::NK_GPUFormat_R32_Float:
				return DXGI_FORMAT_R32_FLOAT;
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
				return DXGI_FORMAT_R32G32_FLOAT;
			case NkGPUFormat::NK_GPUFormat_RGB32_Float:
				return DXGI_FORMAT_R32G32B32_FLOAT;
			case NkGPUFormat::NK_GPUFormat_RGBA32_Float:
				return DXGI_FORMAT_R32G32B32A32_FLOAT;
			case NkGPUFormat::NK_GPUFormat_R32_Uint:
				return DXGI_FORMAT_R32_UINT;
			case NkGPUFormat::NK_GPUFormat_RG32_Uint:
				return DXGI_FORMAT_R32G32_UINT;
			case NkGPUFormat::NK_GPUFormat_D16_Unorm:
				return DXGI_FORMAT_D16_UNORM;
			case NkGPUFormat::NK_GPUFormat_D32_Float:
				return DXGI_FORMAT_D32_FLOAT;
			case NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint:
				return DXGI_FORMAT_D24_UNORM_S8_UINT;
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm:
				return DXGI_FORMAT_BC1_UNORM;
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB:
				return DXGI_FORMAT_BC1_UNORM_SRGB;
			// ⚠️ Completes le 2026-09-07 : `NK_GPUFormat_BC3_SRGB` et `NK_GPUFormat_BC5_Snorm` tombaient
			// au `default:`, donc sur un format NON COMPRESSE. Le meme trou a fait
			// planter le pilote DX11 (33 Mo lus dans un tampon de 8) et produit 25
			// erreurs sur OpenGL. Trouve en cherchant le defaut dans TOUS les
			// dorsaux le jour ou il a ete corrige dans un seul.
			case NkGPUFormat::NK_GPUFormat_BC3_Unorm:
				return DXGI_FORMAT_BC3_UNORM;
			case NkGPUFormat::NK_GPUFormat_BC3_SRGB:
				return DXGI_FORMAT_BC3_UNORM_SRGB;
			case NkGPUFormat::NK_GPUFormat_BC5_Unorm:
				return DXGI_FORMAT_BC5_UNORM;
			case NkGPUFormat::NK_GPUFormat_BC5_Snorm:
				return DXGI_FORMAT_BC5_SNORM;
			case NkGPUFormat::NK_GPUFormat_BC7_Unorm:
				return DXGI_FORMAT_BC7_UNORM;
			case NkGPUFormat::NK_GPUFormat_BC7_SRGB:
				return DXGI_FORMAT_BC7_UNORM_SRGB;
			case NkGPUFormat::NK_GPUFormat_R11G11B10_Float:
				return DXGI_FORMAT_R11G11B10_FLOAT;
			case NkGPUFormat::NK_GPUFormat_A2B10G10R10_Unorm:
				return DXGI_FORMAT_R10G10B10A2_UNORM;
			default:
				return DXGI_FORMAT_R8G8B8A8_UNORM;
		}
	}

	DXGI_FORMAT NkDirectX12Device::ToDXGIVertexFormat(NkVertexFormat f) {
		switch (f) {
			case NkVertexFormat::NK_GPUFormat_R8_Unorm:
				return DXGI_FORMAT_R8_UNORM;
			case NkVertexFormat::NK_GPUFormat_RG8_Unorm:
				return DXGI_FORMAT_R8G8_UNORM;
			case NkVertexFormat::NK_GPUFormat_RGBA8_Unorm:
			case NkVertexFormat::NK_GPUFormat_R8G8B8A8_Unorm_Packed:
				return DXGI_FORMAT_R8G8B8A8_UNORM;
			case NkVertexFormat::NK_GPUFormat_RGBA8_Snorm:
				return DXGI_FORMAT_R8G8B8A8_SNORM;
			case NkVertexFormat::NK_GPUFormat_R16_Float:
				return DXGI_FORMAT_R16_FLOAT;
			case NkVertexFormat::NK_GPUFormat_RG16_Float:
				return DXGI_FORMAT_R16G16_FLOAT;
			case NkVertexFormat::NK_GPUFormat_RGBA16_Float:
				return DXGI_FORMAT_R16G16B16A16_FLOAT;
			case NkVertexFormat::NK_GPUFormat_R16_Uint:
				return DXGI_FORMAT_R16_UINT;
			case NkVertexFormat::NK_GPUFormat_RG16_Uint:
				return DXGI_FORMAT_R16G16_UINT;
			case NkVertexFormat::NK_GPUFormat_RGBA16_Uint:
				return DXGI_FORMAT_R16G16B16A16_UINT;
			case NkVertexFormat::NK_GPUFormat_R32_Float:
				return DXGI_FORMAT_R32_FLOAT;
			case NkVertexFormat::NK_GPUFormat_RG32_Float:
				return DXGI_FORMAT_R32G32_FLOAT;
			case NkVertexFormat::NK_GPUFormat_RGB32_Float:
				return DXGI_FORMAT_R32G32B32_FLOAT;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Float:
				return DXGI_FORMAT_R32G32B32A32_FLOAT;
			case NkVertexFormat::NK_GPUFormat_R32_Uint:
				return DXGI_FORMAT_R32_UINT;
			case NkVertexFormat::NK_GPUFormat_RG32_Uint:
				return DXGI_FORMAT_R32G32_UINT;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Uint:
				return DXGI_FORMAT_R32G32B32A32_UINT;
			case NkVertexFormat::NK_GPUFormat_R32_Sint:
				return DXGI_FORMAT_R32_SINT;
			case NkVertexFormat::NK_GPUFormat_RG32_Sint:
				return DXGI_FORMAT_R32G32_SINT;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Sint:
				return DXGI_FORMAT_R32G32B32A32_SINT;
			case NkVertexFormat::NK_GPUFormat_A2B10G10R10_Unorm:
				return DXGI_FORMAT_R10G10B10A2_UNORM;
			default:
				return DXGI_FORMAT_R32G32B32_FLOAT;
		}
	}

	D3D12_COMPARISON_FUNC NkDirectX12Device::ToDX12Compare(NkCompareOp op) {
		switch (op) {
			case NkCompareOp::NK_CompareOp_Never:
				return D3D12_COMPARISON_FUNC_NEVER;
			case NkCompareOp::NK_CompareOp_Less:
				return D3D12_COMPARISON_FUNC_LESS;
			case NkCompareOp::NK_CompareOp_Equal:
				return D3D12_COMPARISON_FUNC_EQUAL;
			case NkCompareOp::NK_CompareOp_Less_Equal:
				return D3D12_COMPARISON_FUNC_LESS_EQUAL;
			case NkCompareOp::NK_CompareOp_Greater:
				return D3D12_COMPARISON_FUNC_GREATER;
			case NkCompareOp::NK_CompareOp_Not_Equal:
				return D3D12_COMPARISON_FUNC_NOT_EQUAL;
			case NkCompareOp::NK_CompareOp_Greater_Equal:
				return D3D12_COMPARISON_FUNC_GREATER_EQUAL;
			default:
				return D3D12_COMPARISON_FUNC_ALWAYS;
		}
	}

	D3D12_BLEND NkDirectX12Device::ToDX12Blend(NkBlendFactor f) {
		switch (f) {
			case NkBlendFactor::NK_BlendFactor_Zero:
				return D3D12_BLEND_ZERO;
			case NkBlendFactor::NK_BlendFactor_One:
				return D3D12_BLEND_ONE;
			case NkBlendFactor::NK_BlendFactor_Src_Color:
				return D3D12_BLEND_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Color:
				return D3D12_BLEND_INV_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha:
				return D3D12_BLEND_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha:
				return D3D12_BLEND_INV_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Dst_Alpha:
				return D3D12_BLEND_DEST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Alpha:
				return D3D12_BLEND_INV_DEST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha_Saturate:
				return D3D12_BLEND_SRC_ALPHA_SAT;
			default:
				return D3D12_BLEND_ONE;
		}
	}

	D3D12_BLEND_OP NkDirectX12Device::ToDX12BlendOp(NkBlendOp op) {
		switch (op) {
			case NkBlendOp::NK_BlendOp_Add:
				return D3D12_BLEND_OP_ADD;
			case NkBlendOp::NK_BlendOp_Sub:
				return D3D12_BLEND_OP_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Rev_Sub:
				return D3D12_BLEND_OP_REV_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Min:
				return D3D12_BLEND_OP_MIN;
			case NkBlendOp::NK_BlendOp_Max:
				return D3D12_BLEND_OP_MAX;
			default:
				return D3D12_BLEND_OP_ADD;
		}
	}

	D3D12_STENCIL_OP NkDirectX12Device::ToDX12StencilOp(NkStencilOp op) {
		switch (op) {
			case NkStencilOp::NK_StencilOp_Keep:
				return D3D12_STENCIL_OP_KEEP;
			case NkStencilOp::NK_StencilOp_Zero:
				return D3D12_STENCIL_OP_ZERO;
			case NkStencilOp::NK_StencilOp_Replace:
				return D3D12_STENCIL_OP_REPLACE;
			case NkStencilOp::NK_StencilOp_Incr_Clamp:
				return D3D12_STENCIL_OP_INCR_SAT;
			case NkStencilOp::NK_StencilOp_Decr_Clamp:
				return D3D12_STENCIL_OP_DECR_SAT;
			case NkStencilOp::NK_StencilOp_Invert:
				return D3D12_STENCIL_OP_INVERT;
			case NkStencilOp::NK_StencilOp_Incr_Wrap:
				return D3D12_STENCIL_OP_INCR;
			case NkStencilOp::NK_StencilOp_Decr_Wrap:
				return D3D12_STENCIL_OP_DECR;
			default:
				return D3D12_STENCIL_OP_KEEP;
		}
	}

	D3D12_PRIMITIVE_TOPOLOGY NkDirectX12Device::ToDX12Topology(NkPrimitiveTopology t) {
		switch (t) {
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List:
				return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Strip:
				return D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_List:
				return D3D_PRIMITIVE_TOPOLOGY_LINELIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip:
				return D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Point_List:
				return D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Patch_List:
				return D3D_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST;
			default:
				return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
		}
	}

	D3D12_PRIMITIVE_TOPOLOGY_TYPE NkDirectX12Device::ToDX12TopologyType(NkPrimitiveTopology t) {
		switch (t) {
			case NkPrimitiveTopology::NK_PrimitiveTopology_Point_List:
				return D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_List:
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip:
				return D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Patch_List:
				return D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH;
			default:
				return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		}
	}

	D3D12_FILTER NkDirectX12Device::ToDX12Filter(NkFilter mag, NkFilter min, NkMipFilter mip, bool cmp) {
		if (cmp)
			return D3D12_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
		bool linMag = (mag == NkFilter::NK_Filter_Linear);
		bool linMin = (min == NkFilter::NK_Filter_Linear);
		bool linMip = (mip == NkMipFilter::NK_MipFilter_Linear);
		if (linMag && linMin && linMip)
			return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
		if (!linMag && !linMin && !linMip)
			return D3D12_FILTER_MIN_MAG_MIP_POINT;
		return D3D12_FILTER_MIN_MAG_LINEAR_MIP_POINT;
	}

	D3D12_TEXTURE_ADDRESS_MODE NkDirectX12Device::ToDX12Address(NkAddressMode a) {
		switch (a) {
			case NkAddressMode::NK_AddressMode_Repeat:
				return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			case NkAddressMode::NK_AddressMode_Mirrored_Repeat:
				return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
			case NkAddressMode::NK_AddressMode_Clamp_To_Edge:
				return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			case NkAddressMode::NK_AddressMode_Clamp_To_Border:
				return D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			default:
				return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		}
	}

	D3D12_RESOURCE_STATES NkDirectX12Device::ToDX12State(NkResourceState s) {
		switch (s) {
			case NkResourceState::NK_ResourceState_Common:
				return D3D12_RESOURCE_STATE_COMMON;
			case NkResourceState::NK_ResourceState_Vertex_Buffer:
				return D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
			case NkResourceState::NK_ResourceState_Index_Buffer:
				return D3D12_RESOURCE_STATE_INDEX_BUFFER;
			case NkResourceState::NK_ResourceState_Uniform_Buffer:
				return D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
			case NkResourceState::NK_ResourceState_Unordered_Access:
				return D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
			case NkResourceState::NK_ResourceState_Shader_Read:
				return D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
			case NkResourceState::NK_ResourceState_Render_Target:
				return D3D12_RESOURCE_STATE_RENDER_TARGET;
			case NkResourceState::NK_ResourceState_Depth_Write:
				return D3D12_RESOURCE_STATE_DEPTH_WRITE;
			case NkResourceState::NK_ResourceState_Depth_Read:
				return D3D12_RESOURCE_STATE_DEPTH_READ;
			case NkResourceState::NK_ResourceState_Transfer_Src:
				return D3D12_RESOURCE_STATE_COPY_SOURCE;
			case NkResourceState::NK_ResourceState_Transfer_Dst:
				return D3D12_RESOURCE_STATE_COPY_DEST;
			case NkResourceState::NK_ResourceState_Indirect_Arg:
				return D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT;
			case NkResourceState::NK_ResourceState_Present:
				return D3D12_RESOURCE_STATE_PRESENT;
			default:
				return D3D12_RESOURCE_STATE_COMMON;
		}
	}

