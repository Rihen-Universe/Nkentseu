/**
 * @file NkOpenglDeviceConversions.inl
 * @brief Les conversions du périphérique OpenGL : formats, types, cibles, filtres, adressage, comparaisons,
 *        mélanges, primitives, étapes de shader et usages de tampon vers leurs énumérations GL.
 * @note Morceau de NkOpenglDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkOpenglDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Conversions GL
	// =============================================================================
	GLenum NkOpenGLDevice::ToGLInternalFormat(NkGPUFormat f) {
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R8_Unorm:
				return GL_R8;
			case NkGPUFormat::NK_GPUFormat_RG8_Unorm:
				return GL_RG8;
			case NkGPUFormat::NK_GPUFormat_RGBA8_Unorm:
				return GL_RGBA8;
			case NkGPUFormat::NK_GPUFormat_RGBA8_SRGB:
				return GL_SRGB8_ALPHA8;
			case NkGPUFormat::NK_GPUFormat_BGRA8_Unorm:
				return GL_RGBA8; // swizzle manuel
			case NkGPUFormat::NK_GPUFormat_BGRA8_SRGB:
				return GL_SRGB8_ALPHA8;
			case NkGPUFormat::NK_GPUFormat_R16_Float:
				return GL_R16F;
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
				return GL_RG16F;
			case NkGPUFormat::NK_GPUFormat_RGBA16_Float:
				return GL_RGBA16F;
			case NkGPUFormat::NK_GPUFormat_R32_Float:
				return GL_R32F;
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
				return GL_RG32F;
			case NkGPUFormat::NK_GPUFormat_RGB32_Float:
				return GL_RGB32F;
			case NkGPUFormat::NK_GPUFormat_RGBA32_Float:
				return GL_RGBA32F;
			case NkGPUFormat::NK_GPUFormat_R32_Uint:
				return GL_R32UI;
			case NkGPUFormat::NK_GPUFormat_R16_Uint:
				return GL_R16UI;
			case NkGPUFormat::NK_GPUFormat_RGBA16_Uint:
				return GL_RGBA16UI;
			case NkGPUFormat::NK_GPUFormat_D16_Unorm:
				return GL_DEPTH_COMPONENT16;
			case NkGPUFormat::NK_GPUFormat_D32_Float:
				return GL_DEPTH_COMPONENT32F;
			case NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint:
				return GL_DEPTH24_STENCIL8;
			case NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint:
				return GL_DEPTH32F_STENCIL8;
			// ⚠️ LES VARIANTES sRGB MANQUAIENT, ET C'EST CE QUI A COUTE 25 ERREURS
			// GL_INVALID_ENUM sur la machine de Rodolf le 2026-09-05. Sans elles,
			// `NK_GPUFormat_BC1_RGB_SRGB` tombait dans le `default` -> `GL_RGBA8` : la
			// texture etait ALLOUEE non compressee, puis on lui envoyait un
			// sous-bloc compresse. Le pilote refusait, 25 fois (12 + 13 mips des
			// deux cartes couleur), et l'image restait noire.
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm:
				return GL_COMPRESSED_RGB_S3TC_DXT1_EXT;
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB:
				return GL_COMPRESSED_SRGB_S3TC_DXT1_EXT;
			case NkGPUFormat::NK_GPUFormat_BC3_Unorm:
				return GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
			case NkGPUFormat::NK_GPUFormat_BC3_SRGB:
				return GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT;
			case NkGPUFormat::NK_GPUFormat_BC5_Unorm:
				return GL_COMPRESSED_RG_RGTC2;
			case NkGPUFormat::NK_GPUFormat_BC5_Snorm:
				return GL_COMPRESSED_SIGNED_RG_RGTC2;
			case NkGPUFormat::NK_GPUFormat_BC7_Unorm:
				return GL_COMPRESSED_RGBA_BPTC_UNORM;
			case NkGPUFormat::NK_GPUFormat_BC7_SRGB:
				return GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM;
			case NkGPUFormat::NK_GPUFormat_R11G11B10_Float:
				return GL_R11F_G11F_B10F;
			default:
				// 🔴 LA GARDE. Le defaut `GL_RGBA8` est raisonnable pour un format
				// lineaire inconnu — il l'est CATASTROPHIQUEMENT pour un format par
				// blocs : la texture s'alloue non compressee et chaque
				// televersement compresse rend GL_INVALID_ENUM, en silence a
				// l'ecran. C'est ce qui est arrive le 2026-09-05. Le prochain
				// format bloc ajoute a `NkGPUFormat` sans sa ligne ici sera DIT,
				// pas subi 25 fois.
				if (NkFormatIsBlockCompressed(f)) {
					NK_GL_ERR("format par blocs sans equivalent OpenGL (enum %d) : la texture ne peut pas etre "
							  "allouee compressee\n",
							  (int)f);
					return 0; // 0 n'est pas un format valide : l'appelant DOIT refuser
				}
				return GL_RGBA8;
		}
	}

	GLenum NkOpenGLDevice::ToGLBaseFormat(NkGPUFormat f) {
		if (NkFormatIsDepth(f))
			return NkFormatHasStencil(f) ? GL_DEPTH_STENCIL : GL_DEPTH_COMPONENT;
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R8_Unorm:
			case NkGPUFormat::NK_GPUFormat_R16_Float:
			case NkGPUFormat::NK_GPUFormat_R32_Float:
			case NkGPUFormat::NK_GPUFormat_R32_Uint:
				return GL_RED;
			case NkGPUFormat::NK_GPUFormat_RG8_Unorm:
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
				return GL_RG;
			case NkGPUFormat::NK_GPUFormat_RGB32_Float:
				return GL_RGB;
			default:
				return GL_RGBA;
		}
	}

	GLenum NkOpenGLDevice::ToGLType(NkGPUFormat f) {
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R16_Float:
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
			case NkGPUFormat::NK_GPUFormat_RGBA16_Float:
				return GL_HALF_FLOAT;
			case NkGPUFormat::NK_GPUFormat_R32_Float:
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
			case NkGPUFormat::NK_GPUFormat_RGB32_Float:
			case NkGPUFormat::NK_GPUFormat_RGBA32_Float:
			case NkGPUFormat::NK_GPUFormat_D32_Float:
				return GL_FLOAT;
			case NkGPUFormat::NK_GPUFormat_R32_Uint:
			case NkGPUFormat::NK_GPUFormat_RGBA16_Uint:
				return GL_UNSIGNED_INT;
			case NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint:
				return GL_UNSIGNED_INT_24_8;
			case NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint:
				return GL_FLOAT_32_UNSIGNED_INT_24_8_REV;
			default:
				return GL_UNSIGNED_BYTE;
		}
	}

	GLenum NkOpenGLDevice::ToGLTextureTarget(NkTextureType t, NkSampleCount s) {
		bool msaa = s > NkSampleCount::NK_SampleCount_S1;
		switch (t) {
			case NkTextureType::NK_TextureType_Tex_1D:
				return GL_TEXTURE_1D;
			case NkTextureType::NK_TextureType_Tex_2D:
				return msaa ? GL_TEXTURE_2D_MULTISAMPLE : GL_TEXTURE_2D;
			case NkTextureType::NK_TextureType_Tex_3D:
				return GL_TEXTURE_3D;
			case NkTextureType::NK_TextureType_Cube:
				return GL_TEXTURE_CUBE_MAP;
			case NkTextureType::NK_TextureType_Tex_2D_Array:
				return GL_TEXTURE_2D_ARRAY;
			case NkTextureType::NK_TextureType_Cube_Array:
				return GL_TEXTURE_CUBE_MAP_ARRAY;
			default:
				return GL_TEXTURE_2D;
		}
	}

	GLenum NkOpenGLDevice::ToGLFilter(NkFilter f, NkMipFilter mf) {
		if (mf == NkMipFilter::NK_MipFilter_None)
			return f == NkFilter::NK_Filter_Nearest ? GL_NEAREST : GL_LINEAR;
		if (mf == NkMipFilter::NK_MipFilter_Nearest)
			return f == NkFilter::NK_Filter_Nearest ? GL_NEAREST_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_NEAREST;
		return f == NkFilter::NK_Filter_Nearest ? GL_NEAREST_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_LINEAR;
	}

	GLenum NkOpenGLDevice::ToGLWrap(NkAddressMode a) {
		switch (a) {
			case NkAddressMode::NK_AddressMode_Repeat:
				return GL_REPEAT;
			case NkAddressMode::NK_AddressMode_Mirrored_Repeat:
				return GL_MIRRORED_REPEAT;
			case NkAddressMode::NK_AddressMode_Clamp_To_Edge:
				return GL_CLAMP_TO_EDGE;
			case NkAddressMode::NK_AddressMode_Clamp_To_Border:
#if defined(NK_OPENGL_ES)
				// GL_CLAMP_TO_BORDER (0x812D) est DESKTOP-ONLY : OpenGL ES 3.x et WebGL2
				// ne connaissent que REPEAT / MIRRORED_REPEAT / CLAMP_TO_EDGE (le border
				// clamp n'y existe que via EXT_texture_border_clamp). Le passer a
				// glSamplerParameteri/glTexParameteri leve GL_INVALID_ENUM
				// ("samplerParameter: invalid parameter") et laisse le sampler
				// partiellement configure. CLAMP_TO_EDGE est le repli standard.
				return GL_CLAMP_TO_EDGE;
#else
				return GL_CLAMP_TO_BORDER;
#endif
			default:
				return GL_REPEAT;
		}
	}

	GLenum NkOpenGLDevice::ToGLCompareOp(NkCompareOp op) {
		switch (op) {
			case NkCompareOp::NK_CompareOp_Never:
				return GL_NEVER;
			case NkCompareOp::NK_CompareOp_Less:
				return GL_LESS;
			case NkCompareOp::NK_CompareOp_Equal:
				return GL_EQUAL;
			case NkCompareOp::NK_CompareOp_Less_Equal:
				return GL_LEQUAL;
			case NkCompareOp::NK_CompareOp_Greater:
				return GL_GREATER;
			case NkCompareOp::NK_CompareOp_Not_Equal:
				return GL_NOTEQUAL;
			case NkCompareOp::NK_CompareOp_Greater_Equal:
				return GL_GEQUAL;
			case NkCompareOp::NK_CompareOp_Always:
				return GL_ALWAYS;
			default:
				return GL_LEQUAL;
		}
	}

	GLenum NkOpenGLDevice::ToGLBlendFactor(NkBlendFactor f) {
		switch (f) {
			case NkBlendFactor::NK_BlendFactor_Zero:
				return GL_ZERO;
			case NkBlendFactor::NK_BlendFactor_One:
				return GL_ONE;
			case NkBlendFactor::NK_BlendFactor_Src_Color:
				return GL_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Color:
				return GL_ONE_MINUS_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_Dst_Color:
				return GL_DST_COLOR;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Color:
				return GL_ONE_MINUS_DST_COLOR;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha:
				return GL_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha:
				return GL_ONE_MINUS_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Dst_Alpha:
				return GL_DST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Alpha:
				return GL_ONE_MINUS_DST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Constant_Color:
				return GL_CONSTANT_COLOR;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Constant_Color:
				return GL_ONE_MINUS_CONSTANT_COLOR;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha_Saturate:
				return GL_SRC_ALPHA_SATURATE;
			default:
				return GL_ONE;
		}
	}

	GLenum NkOpenGLDevice::ToGLBlendOp(NkBlendOp op) {
		switch (op) {
			case NkBlendOp::NK_BlendOp_Add:
				return GL_FUNC_ADD;
			case NkBlendOp::NK_BlendOp_Sub:
				return GL_FUNC_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Rev_Sub:
				return GL_FUNC_REVERSE_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Min:
				return GL_MIN;
			case NkBlendOp::NK_BlendOp_Max:
				return GL_MAX;
			default:
				return GL_FUNC_ADD;
		}
	}

	GLenum NkOpenGLDevice::ToGLPrimitive(NkPrimitiveTopology t) {
		switch (t) {
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List:
				return GL_TRIANGLES;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Strip:
				return GL_TRIANGLE_STRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Fan:
				return GL_TRIANGLE_FAN;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_List:
				return GL_LINES;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip:
				return GL_LINE_STRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Point_List:
				return GL_POINTS;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Patch_List:
				return GL_PATCHES;
			default:
				return GL_TRIANGLES;
		}
	}

	GLenum NkOpenGLDevice::ToGLShaderStage(NkShaderStage s) {
		switch (s) {
			case NkShaderStage::NK_SLStage_Vertex:
				return GL_VERTEX_SHADER;
			case NkShaderStage::NK_SLStage_Fragment:
				return GL_FRAGMENT_SHADER;
			case NkShaderStage::NK_SLStage_Geometry:
				return GL_GEOMETRY_SHADER;
			case NkShaderStage::NK_SLStage_Tess_Ctrl:
				return GL_TESS_CONTROL_SHADER;
			case NkShaderStage::NK_SLStage_Tess_Eval:
				return GL_TESS_EVALUATION_SHADER;
			case NkShaderStage::NK_SLStage_Compute:
				return GL_COMPUTE_SHADER;
			default:
				return GL_VERTEX_SHADER;
		}
	}

	GLenum NkOpenGLDevice::ToGLBufferUsage(NkResourceUsage u, NkBindFlags) {
		switch (u) {
			case NkResourceUsage::NK_ResourceUsage_Upload:
				return GL_DYNAMIC_DRAW;
			case NkResourceUsage::NK_ResourceUsage_Readback:
				return GL_DYNAMIC_READ;
			case NkResourceUsage::NK_ResourceUsage_Immutable:
				return GL_STATIC_DRAW;
			default:
				return GL_DYNAMIC_COPY;
		}
	}
