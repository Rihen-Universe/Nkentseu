// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkRHI_Device_Metal.mm : Backend Apple Metal
// Compilé en Objective-C++ (.mm)
// =============================================================================
#ifdef NK_RHI_METAL_ENABLED
#import "NkMetalDevice.h"
#import "NkMetalCommandBuffer.h"
#import <TargetConditionals.h> // TARGET_OS_OSX / TARGET_OS_IPHONE
#import <Metal/Metal.h>
#import <MetalKit/MetalKit.h>
#import <QuartzCore/CAMetalLayer.h>
#import <simd/simd.h>
#include "NKMemory/NkAllocator.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cmath>

#define NK_MTL_LOG(...) printf("[NkRHI_Metal] " __VA_ARGS__)
#define NK_MTL_ERR(...) printf("[NkRHI_Metal][ERR] " __VA_ARGS__)

namespace nkentseu {

	// Depth24Unorm_Stencil8 n'existe pas sur les GPU Apple (Apple Silicon) : on le
	// sait a l'initialisation du device (depth24Stencil8PixelFormatSupported).
	// Demande quand meme, la texture n'etait pas creee (nil) et la passe non plus.
	static bool sNkMtlDepth24Stencil8 = true;

	// =============================================================================
	static MTLPixelFormat ToMTLFormat(NkGPUFormat f) {
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R8_Unorm:
				return MTLPixelFormatR8Unorm;
			case NkGPUFormat::NK_GPUFormat_RG8_Unorm:
				return MTLPixelFormatRG8Unorm;
			case NkGPUFormat::NK_GPUFormat_RGBA8_Unorm:
				return MTLPixelFormatRGBA8Unorm;
			case NkGPUFormat::NK_GPUFormat_RGBA8_SRGB:
				return MTLPixelFormatRGBA8Unorm_sRGB;
			case NkGPUFormat::NK_GPUFormat_BGRA8_Unorm:
				return MTLPixelFormatBGRA8Unorm;
			case NkGPUFormat::NK_GPUFormat_BGRA8_SRGB:
				return MTLPixelFormatBGRA8Unorm_sRGB;
			case NkGPUFormat::NK_GPUFormat_R16_Float:
				return MTLPixelFormatR16Float;
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
				return MTLPixelFormatRG16Float;
			case NkGPUFormat::NK_GPUFormat_RGBA16_Float:
				return MTLPixelFormatRGBA16Float;
			case NkGPUFormat::NK_GPUFormat_R32_Float:
				return MTLPixelFormatR32Float;
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
				return MTLPixelFormatRG32Float;
			case NkGPUFormat::NK_GPUFormat_RGBA32_Float:
				return MTLPixelFormatRGBA32Float;
			case NkGPUFormat::NK_GPUFormat_R32_Uint:
				return MTLPixelFormatR32Uint;
			// Depth16Unorm = iOS 13+, Depth24Unorm_Stencil8 + BC* = macOS uniquement.
			// Sur iOS on retombe sur des formats universellement disponibles.
			case NkGPUFormat::NK_GPUFormat_D16_Unorm:
#if TARGET_OS_OSX
				return MTLPixelFormatDepth16Unorm;
#else
				return MTLPixelFormatDepth32Float;
#endif
			case NkGPUFormat::NK_GPUFormat_D32_Float:
				return MTLPixelFormatDepth32Float;
			case NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint:
#if TARGET_OS_OSX
				return sNkMtlDepth24Stencil8 ? MTLPixelFormatDepth24Unorm_Stencil8
											 : MTLPixelFormatDepth32Float_Stencil8;
#else
				return MTLPixelFormatDepth32Float_Stencil8;
#endif
			case NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint:
				return MTLPixelFormatDepth32Float_Stencil8;
#if TARGET_OS_OSX
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm:
				return MTLPixelFormatBC1_RGBA;
			case NkGPUFormat::NK_GPUFormat_BC3_Unorm:
				return MTLPixelFormatBC3_RGBA;
			case NkGPUFormat::NK_GPUFormat_BC5_Unorm:
				return MTLPixelFormatBC5_RGUnorm;
			case NkGPUFormat::NK_GPUFormat_BC7_Unorm:
				return MTLPixelFormatBC7_RGBAUnorm;
#endif
			case NkGPUFormat::NK_GPUFormat_R11G11B10_Float:
				return MTLPixelFormatRG11B10Float;
			case NkGPUFormat::NK_GPUFormat_A2B10G10R10_Unorm:
				return MTLPixelFormatBGR10A2Unorm;
			default:
				return MTLPixelFormatRGBA8Unorm;
		}
	}

	static MTLSamplerAddressMode ToMTLAddress(NkAddressMode a) {
		switch (a) {
			case NkAddressMode::NK_AddressMode_Repeat:
				return MTLSamplerAddressModeRepeat;
			case NkAddressMode::NK_AddressMode_Mirrored_Repeat:
				return MTLSamplerAddressModeMirrorRepeat;
			case NkAddressMode::NK_AddressMode_Clamp_To_Edge:
				return MTLSamplerAddressModeClampToEdge;
			case NkAddressMode::NK_AddressMode_Clamp_To_Border:
#if TARGET_OS_OSX
				return MTLSamplerAddressModeClampToBorderColor;
#else
				return MTLSamplerAddressModeClampToEdge; // ClampToBorderColor = iOS 14+
#endif
			default:
				return MTLSamplerAddressModeRepeat;
		}
	}

	static MTLSamplerMinMagFilter ToMTLFilter(NkFilter f) {
		return f == NkFilter::NK_Filter_Nearest ? MTLSamplerMinMagFilterNearest : MTLSamplerMinMagFilterLinear;
	}

	static MTLSamplerMipFilter ToMTLMipFilter(NkMipFilter f) {
		switch (f) {
			case NkMipFilter::NK_MipFilter_None:
				return MTLSamplerMipFilterNotMipmapped;
			case NkMipFilter::NK_MipFilter_Nearest:
				return MTLSamplerMipFilterNearest;
			default:
				return MTLSamplerMipFilterLinear;
		}
	}

	static MTLCompareFunction ToMTLCompare(NkCompareOp op) {
		switch (op) {
			case NkCompareOp::NK_CompareOp_Never:
				return MTLCompareFunctionNever;
			case NkCompareOp::NK_CompareOp_Less:
				return MTLCompareFunctionLess;
			case NkCompareOp::NK_CompareOp_Equal:
				return MTLCompareFunctionEqual;
			case NkCompareOp::NK_CompareOp_Less_Equal:
				return MTLCompareFunctionLessEqual;
			case NkCompareOp::NK_CompareOp_Greater:
				return MTLCompareFunctionGreater;
			case NkCompareOp::NK_CompareOp_Not_Equal:
				return MTLCompareFunctionNotEqual;
			case NkCompareOp::NK_CompareOp_Greater_Equal:
				return MTLCompareFunctionGreaterEqual;
			default:
				return MTLCompareFunctionAlways;
		}
	}

	static MTLBlendFactor ToMTLBlend(NkBlendFactor f) {
		switch (f) {
			case NkBlendFactor::NK_BlendFactor_Zero:
				return MTLBlendFactorZero;
			case NkBlendFactor::NK_BlendFactor_One:
				return MTLBlendFactorOne;
			case NkBlendFactor::NK_BlendFactor_Src_Color:
				return MTLBlendFactorSourceColor;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Color:
				return MTLBlendFactorOneMinusSourceColor;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha:
				return MTLBlendFactorSourceAlpha;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha:
				return MTLBlendFactorOneMinusSourceAlpha;
			case NkBlendFactor::NK_BlendFactor_Dst_Alpha:
				return MTLBlendFactorDestinationAlpha;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Alpha:
				return MTLBlendFactorOneMinusDestinationAlpha;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha_Saturate:
				return MTLBlendFactorSourceAlphaSaturated;
			default:
				return MTLBlendFactorOne;
		}
	}

	static MTLBlendOperation ToMTLBlendOp(NkBlendOp op) {
		switch (op) {
			case NkBlendOp::NK_BlendOp_Add:
				return MTLBlendOperationAdd;
			case NkBlendOp::NK_BlendOp_Sub:
				return MTLBlendOperationSubtract;
			case NkBlendOp::NK_BlendOp_Rev_Sub:
				return MTLBlendOperationReverseSubtract;
			case NkBlendOp::NK_BlendOp_Min:
				return MTLBlendOperationMin;
			case NkBlendOp::NK_BlendOp_Max:
				return MTLBlendOperationMax;
			default:
				return MTLBlendOperationAdd;
		}
	}

	static MTLStencilOperation ToMTLStencilOp(NkStencilOp op) {
		switch (op) {
			case NkStencilOp::NK_StencilOp_Keep:
				return MTLStencilOperationKeep;
			case NkStencilOp::NK_StencilOp_Zero:
				return MTLStencilOperationZero;
			case NkStencilOp::NK_StencilOp_Replace:
				return MTLStencilOperationReplace;
			case NkStencilOp::NK_StencilOp_Incr_Clamp:
				return MTLStencilOperationIncrementClamp;
			case NkStencilOp::NK_StencilOp_Decr_Clamp:
				return MTLStencilOperationDecrementClamp;
			case NkStencilOp::NK_StencilOp_Invert:
				return MTLStencilOperationInvert;
			case NkStencilOp::NK_StencilOp_Incr_Wrap:
				return MTLStencilOperationIncrementWrap;
			case NkStencilOp::NK_StencilOp_Decr_Wrap:
				return MTLStencilOperationDecrementWrap;
			default:
				return MTLStencilOperationKeep;
		}
	}

	static MTLPrimitiveType ToMTLTopology(NkPrimitiveTopology t) {
		switch (t) {
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List:
				return MTLPrimitiveTypeTriangle;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Strip:
				return MTLPrimitiveTypeTriangleStrip;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_List:
				return MTLPrimitiveTypeLine;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip:
				return MTLPrimitiveTypeLineStrip;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Point_List:
				return MTLPrimitiveTypePoint;
			default:
				return MTLPrimitiveTypeTriangle;
		}
	}

	static MTLVertexFormat ToMTLVertexFormat(NkVertexFormat f) {
		switch (f) {
			case NkVertexFormat::NK_GPUFormat_R32_Float:
				return MTLVertexFormatFloat;
			case NkVertexFormat::NK_GPUFormat_RG32_Float:
				return MTLVertexFormatFloat2;
			case NkVertexFormat::NK_GPUFormat_RGB32_Float:
				return MTLVertexFormatFloat3;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Float:
				return MTLVertexFormatFloat4;
			case NkVertexFormat::NK_GPUFormat_RG16_Float:
				return MTLVertexFormatHalf2;
			case NkVertexFormat::NK_GPUFormat_RGBA16_Float:
				return MTLVertexFormatHalf4;
			case NkVertexFormat::NK_GPUFormat_RGBA8_Unorm:
			case NkVertexFormat::NK_GPUFormat_R8G8B8A8_Unorm_Packed:
				return MTLVertexFormatUChar4Normalized;
			case NkVertexFormat::NK_GPUFormat_RGBA8_Snorm:
				return MTLVertexFormatChar4Normalized;
			case NkVertexFormat::NK_GPUFormat_R32_Uint:
				return MTLVertexFormatUInt;
			case NkVertexFormat::NK_GPUFormat_RG32_Uint:
				return MTLVertexFormatUInt2;
			case NkVertexFormat::NK_GPUFormat_RGB32_Uint:
				return MTLVertexFormatUInt3;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Uint:
				return MTLVertexFormatUInt4;
			case NkVertexFormat::NK_GPUFormat_R32_Sint:
				return MTLVertexFormatInt;
			case NkVertexFormat::NK_GPUFormat_RG32_Sint:
				return MTLVertexFormatInt2;
			case NkVertexFormat::NK_GPUFormat_RGBA32_Sint:
				return MTLVertexFormatInt4;
			case NkVertexFormat::NK_GPUFormat_RGBA16_Uint:
				return MTLVertexFormatUShort4;
			case NkVertexFormat::NK_GPUFormat_RGBA8_Uint:
				return MTLVertexFormatUChar4;
			case NkVertexFormat::NK_GPUFormat_RGBA8_Sint:
				return MTLVertexFormatChar4;
			case NkVertexFormat::NK_GPUFormat_RG8_Unorm:
				return MTLVertexFormatUChar2Normalized;
			case NkVertexFormat::NK_GPUFormat_R16_Float:
				return MTLVertexFormatHalf;
			case NkVertexFormat::NK_GPUFormat_A2B10G10R10_Unorm:
				return MTLVertexFormatUInt1010102Normalized;
			default:
				// Un format non traduit se DIT : Float3 en silence donnait des
				// sommets decales, sans erreur.
				NK_MTL_ERR("format de sommet %u non traduit : Float3 par defaut\n", (unsigned)f);
				return MTLVertexFormatFloat3;
		}
	}

	// =============================================================================
	void *NkMetalDevice::GetNativeDevice() const {
		return (__bridge void *)mDevice;
	}

	void *NkMetalDevice::GetNativeCommandQueue() const {
		return (__bridge void *)mQueue;
	}

	NkMetalDevice::~NkMetalDevice() {
		if (mIsValid)
			Shutdown();
	}

	bool NkMetalDevice::Initialize(const NkDeviceInitInfo &init) {
		const NkMetalDesc &desc = init.context.metal;

		// Headless / compute-only : pas de CAMetalLayer -> on cree juste le MTLDevice
		// + la queue (Metal n'exige pas de surface pour le compute). Sinon, la layer
		// est FOURNIE par l'appelant (NKRHI ne connait pas la couche fenetrage).
		//
		// ⚠️ LA LAYER ARRIVE PAR DEUX PORTES, et seule la premiere etait lue.
		//    CreateMetalFromLayer la pose dans context.metal ; mais tous les
		//    autres appelants (NkEditorRHIRenderer, les tutoriels, NkRenderer)
		//    passent `init.surface = window.GetSurfaceDesc()`, dont le dorsal
		//    Cocoa remplit `metalLayer`. Sans ce repli, ils obtenaient un device
		//    « HEADLESS » qui ne presentait rien (NKCraft --backend=metal, CI macOS
		//    du 2026-09-30).
		void *layerFournie = desc.metalLayer;
		if (!layerFournie) {
			layerFournie = (__bridge void *)init.surface.metalLayer;
		}
		const bool headless = (layerFournie == nullptr);

		// Format de presentation : celui DEMANDE (UNORM par defaut, comme GL, DX
		// et Vulkan). Il etait code en dur en sRGB : l'interface NKGui, ecrite pour
		// une chaine non sRGB, serait sortie delavee sur Metal seulement.
		switch (init.context.swapchainFormat) {
			case NkSwapchainFormat::NK_SwapchainFormat_BGRA8_SRGB:
			case NkSwapchainFormat::NK_SwapchainFormat_RGBA8_SRGB:
				mSwapFormat = NkGPUFormat::NK_GPUFormat_BGRA8_SRGB;
				break;
			default:
				// CAMetalLayer n'accepte pas RGBA8 : BGRA8 est son equivalent.
				mSwapFormat = NkGPUFormat::NK_GPUFormat_BGRA8_Unorm;
				break;
		}

		// Device : prefere celui fourni, sinon le device systeme par defaut.
		if (desc.preferredDevice) {
			mDevice = (__bridge id<MTLDevice>)desc.preferredDevice;
		} else {
			mDevice = MTLCreateSystemDefaultDevice();
		}
		if (!mDevice) {
			NK_MTL_ERR("MTLDevice indisponible\n");
			return false;
		}
		// 256 command buffers en vol au plus (64 par defaut) : de la marge pour
		// les envois synchrones (WriteTexture...) d'une meme image.
		mQueue = [mDevice newCommandQueueWithMaxCommandBufferCount:256];
#if TARGET_OS_OSX
		sNkMtlDepth24Stencil8 = mDevice.depth24Stencil8PixelFormatSupported;
#endif

		if (headless) {
			mLayer = nil;
			mWidth = 0;
			mHeight = 0;
			QueryCaps();
			mIsValid = true;
			NK_MTL_LOG("Initialisé HEADLESS (compute, sans layer) sur %s\n", [mDevice.name UTF8String]);
			return true;
		}

		mLayer = (__bridge CAMetalLayer *)layerFournie;
		mLayer.device = mDevice;
		mLayer.pixelFormat = ToMTLFormat(mSwapFormat); // meme format que CreateSwapchainObjects
		// OPAQUE : sans lui, un pixel d'alpha 0 laisse voir le fond BLANC de la
		// fenetre -- la scene 3D (sortie tonemap en alpha 0) disparaissait, seul
		// l'overlay 2D restait visible (CI macOS du 2026-09-30). Les autres API
		// ignorent l'alpha de la chaine d'echange ; Metal non, si on le laisse.
		mLayer.opaque = YES;

		// Dimensions : la layer est la source de verite (drawableSize, sinon bounds*scale).
		CGSize ds = mLayer.drawableSize;
		if (ds.width < 1.0 || ds.height < 1.0) {
			CGFloat scale = mLayer.contentsScale > 0.0 ? mLayer.contentsScale : 1.0;
			ds = CGSizeMake(mLayer.bounds.size.width * scale, mLayer.bounds.size.height * scale);
			mLayer.drawableSize = ds;
		}
		mWidth = (uint32)ds.width;
		mHeight = (uint32)ds.height;

		CreateSwapchainObjects();
		QueryCaps();

		mIsValid = true;
		NK_MTL_LOG("Initialisé (%u×%u) sur %s\n", mWidth, mHeight, [mDevice.name UTF8String]);
		return true;
	}

	void NkMetalDevice::CreateSwapchainObjects() {
		// Depth texture
		NkTextureDesc dd = NkTextureDesc::DepthStencil(mWidth, mHeight);
		mDepthTex = CreateTexture(dd);

		// Render pass metadata
		NkRenderPassDesc rpd;
		rpd.AddColor(NkAttachmentDesc::Color(mSwapFormat)).SetDepth(NkAttachmentDesc::Depth());
		mSwapchainRP = CreateRenderPass(rpd);

		// Framebuffer swapchain (la color attachment sera remplacée à chaque frame)
		NkFramebufferDesc fbd;
		fbd.renderPass = mSwapchainRP;
		// colorAttachments laisse vide ici (rempli dans BeginFrame avec le drawable).
		fbd.depthAttachment = mDepthTex;
		fbd.width = mWidth;
		fbd.height = mHeight;
		mSwapchainFB = CreateFramebuffer(fbd);
	}

	void NkMetalDevice::Shutdown() {
		WaitIdle();
		mBuffers.ForEach([](const uint64 &, NkMetalBuffer &b) {
			if (b.buf)
				[(__bridge id<MTLBuffer>)b.buf setPurgeableState:MTLPurgeableStateEmpty];
		});
		// (textures : rien a faire ici, ARC libere les id<MTLTexture>)
		mBuffers.Clear();
		mTextures.Clear();
		mSamplers.Clear();
		mShaders.Clear();
		mPipelines.Clear();
		mRenderPasses.Clear();
		mFramebuffers.Clear();
		mDescLayouts.Clear();
		mDescSets.Clear();
		mIsValid = false;
		NK_MTL_LOG("Shutdown\n");
	}

	// =============================================================================
	// Buffers
	// =============================================================================
	NkBufferHandle NkMetalDevice::CreateBuffer(const NkBufferDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		MTLResourceOptions opts = MTLResourceStorageModeShared; // CPU+GPU visible
		// Memoire unifiee (Apple Silicon, et le GPU paravirtualise de la CI) : un
		// tampon partage ne coute rien de plus, et MapBuffer marche dessus. Le
		// stockage prive ne sert qu'aux GPU a memoire dediee.
		if (desc.usage == NkResourceUsage::NK_ResourceUsage_Default && !mDevice.hasUnifiedMemory)
			opts = MTLResourceStorageModePrivate;

		id<MTLBuffer> buf = [mDevice newBufferWithLength:(NSUInteger)desc.sizeBytes options:opts];
		if (!buf)
			return {};

		if (desc.initialData) {
			if (opts != MTLResourceStorageModePrivate) {
				memcpy(buf.contents, desc.initialData, (size_t)desc.sizeBytes);
			} else {
				// Tampon prive : les donnees initiales n'etaient JAMAIS copiees.
				id<MTLBuffer> stage = [mDevice newBufferWithBytes:desc.initialData
														   length:(NSUInteger)desc.sizeBytes
														  options:MTLResourceStorageModeShared];
				id<MTLCommandBuffer> cmd = [mQueue commandBuffer];
				id<MTLBlitCommandEncoder> blit = [cmd blitCommandEncoder];
				[blit copyFromBuffer:stage
						 sourceOffset:0
							 toBuffer:buf
					destinationOffset:0
								 size:(NSUInteger)desc.sizeBytes];
				[blit endEncoding];
				[cmd commit];
				[cmd waitUntilCompleted];
			}
		}

		if (desc.debugName)
			buf.label = [NSString stringWithUTF8String:desc.debugName];

		uint64 hid = NextId();
		mBuffers[hid] = {(__bridge_retained void *)buf, desc};
		NkBufferHandle h;
		h.id = hid;
		return h;
	}

	void NkMetalDevice::DestroyBuffer(NkBufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto *it = mBuffers.Find(h.id);
		if (!it)
			return;
		if (it->buf)
			CFRelease(it->buf);
		mBuffers.Erase(h.id);
		h.id = 0;
	}

	bool NkMetalDevice::WriteBuffer(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		auto *it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		auto *b = (__bridge id<MTLBuffer>)it->buf;
		if (b.storageMode == MTLStorageModeShared) {
			memcpy((uint8 *)b.contents + off, data, (size_t)sz);
			return true;
		}
		// GPU-only : upload via staging + blit
		id<MTLBuffer> stage = [mDevice newBufferWithLength:sz options:MTLResourceStorageModeShared];
		memcpy(stage.contents, data, (size_t)sz);
		id<MTLCommandBuffer> cmd = [mQueue commandBuffer];
		id<MTLBlitCommandEncoder> blit = [cmd blitCommandEncoder];
		[blit copyFromBuffer:stage sourceOffset:0 toBuffer:b destinationOffset:off size:sz];
		[blit endEncoding];
		[cmd commit];
		[cmd waitUntilCompleted];
		return true;
	}

	bool NkMetalDevice::WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		auto *it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		auto *b = (__bridge id<MTLBuffer>)it->buf;
		if (b.storageMode == MTLStorageModeShared) {
			memcpy((uint8 *)b.contents + off, data, (size_t)sz);
			return true;
		}
		return WriteBuffer(buf, data, sz, off);
	}

	bool NkMetalDevice::ReadBuffer(NkBufferHandle buf, void *out, uint64 sz, uint64 off) {
		auto *it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		auto *b = (__bridge id<MTLBuffer>)it->buf;
		if (b.storageMode == MTLStorageModeShared) {
			memcpy(out, (uint8 *)b.contents + off, (size_t)sz);
			return true;
		}
		id<MTLBuffer> stage = [mDevice newBufferWithLength:sz options:MTLResourceStorageModeShared];
		id<MTLCommandBuffer> cmd = [mQueue commandBuffer];
		id<MTLBlitCommandEncoder> blit = [cmd blitCommandEncoder];
		[blit copyFromBuffer:b sourceOffset:off toBuffer:stage destinationOffset:0 size:sz];
		[blit endEncoding];
		[cmd commit];
		[cmd waitUntilCompleted];
		memcpy(out, stage.contents, (size_t)sz);
		return true;
	}

	NkMappedMemory NkMetalDevice::MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) {
		auto *it = mBuffers.Find(buf.id);
		if (!it)
			return {};
		auto *b = (__bridge id<MTLBuffer>)it->buf;
		if (b.storageMode != MTLStorageModeShared)
			return {};
		uint64 mapSz = sz > 0 ? sz : it->desc.sizeBytes - off;
		return {(uint8 *)b.contents + off, mapSz};
	}

	void NkMetalDevice::UnmapBuffer(NkBufferHandle) {
	} // No-op pour Metal shared

	// =============================================================================
	// Textures
	// =============================================================================
	NkTextureHandle NkMetalDevice::CreateTexture(const NkTextureDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		MTLTextureDescriptor *td = [[MTLTextureDescriptor alloc] init];
		td.pixelFormat = ToMTLFormat(desc.format);
		td.width = desc.width;
		td.height = desc.height;
		td.depth = desc.depth > 0 ? desc.depth : 1;
		td.mipmapLevelCount =
			desc.mipLevels == 0
				? (NSUInteger)(floor(log2((double)(desc.width > desc.height ? desc.width : desc.height))) + 1)
				: desc.mipLevels;
		td.arrayLength = desc.arrayLayers > 0 ? desc.arrayLayers : 1;
		td.sampleCount = (NSUInteger)desc.samples;
		td.storageMode = MTLStorageModePrivate;

		td.usage = MTLTextureUsageUnknown;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Shader_Resource))
			td.usage |= MTLTextureUsageShaderRead;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target))
			td.usage |= MTLTextureUsageRenderTarget;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Depth_Stencil))
			td.usage |= MTLTextureUsageRenderTarget;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Unordered_Access))
			td.usage |= MTLTextureUsageShaderWrite;
		if (td.usage == MTLTextureUsageUnknown)
			td.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget;

		switch (desc.type) {
			case NkTextureType::NK_TextureType_Cube: {
				// ⚠️ Les six faces d'un cube NE SONT PAS des couches en Metal :
				//    arrayLength compte des CUBES. Recopier arrayLayers (6) donnait
				//    « MTLTextureTypeCube requires that arrayLength is 1 » -- une
				//    assertion qui arretait le processus a l'initialisation de
				//    l'environnement de NKRenderer (CI macOS du 2026-09-30).
				const NSUInteger faces = desc.arrayLayers > 6 ? desc.arrayLayers : 6;
				td.arrayLength = faces / 6;
				td.textureType = (td.arrayLength > 1) ? MTLTextureTypeCubeArray : MTLTextureTypeCube;
				break;
			}
			case NkTextureType::NK_TextureType_Tex_3D:
				td.textureType = MTLTextureType3D;
				break;
			case NkTextureType::NK_TextureType_Tex_2D_Array:
				td.textureType = MTLTextureType2DArray;
				break;
			default:
				td.textureType = MTLTextureType2D;
				break;
		}

		id<MTLTexture> tex = [mDevice newTextureWithDescriptor:td];
		if (!tex)
			return {};

		if (desc.initialData) {
			uint32 bpp = NkFormatBytesPerPixel(desc.format);
			uint32 rp = desc.rowPitch > 0 ? desc.rowPitch : desc.width * bpp;
			MTLRegion region = MTLRegionMake2D(0, 0, desc.width, desc.height);
			// Pour un stockage private, on doit passer par un buffer staging + blit
			id<MTLBuffer> stage = [mDevice newBufferWithBytes:desc.initialData
													   length:rp * desc.height
													  options:MTLResourceStorageModeShared];
			id<MTLCommandBuffer> cmd = [mQueue commandBuffer];
			id<MTLBlitCommandEncoder> blit = [cmd blitCommandEncoder];
			[blit copyFromBuffer:stage
					   sourceOffset:0
				  sourceBytesPerRow:rp
				sourceBytesPerImage:rp * desc.height
						 sourceSize:MTLSizeMake(desc.width, desc.height, 1)
						  toTexture:tex
				   destinationSlice:0
				   destinationLevel:0
				  destinationOrigin:MTLOriginMake(0, 0, 0)];
			if (desc.mipLevels != 1)
				[blit generateMipmapsForTexture:tex];
			[blit endEncoding];
			[cmd commit];
			[cmd waitUntilCompleted];
		}

		if (desc.debugName)
			tex.label = [NSString stringWithUTF8String:desc.debugName];

		uint64 hid = NextId();
		mTextures[hid] = {(__bridge_retained void *)tex, desc, false};
		NkTextureHandle h;
		h.id = hid;
		return h;
	}

	void NkMetalDevice::DestroyTexture(NkTextureHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto *it = mTextures.Find(h.id);
		if (!it)
			return;
		if (!it->isSwapchain && it->tex)
			CFRelease(it->tex);
		mTextures.Erase(h.id);
		h.id = 0;
	}

	bool NkMetalDevice::WriteTexture(NkTextureHandle t, const void *p, uint32 rp) {
		auto *it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &desc = it->desc;
		return WriteTextureRegion(t, p, 0, 0, 0, desc.width, desc.height, 1, 0, 0, rp);
	}

	bool NkMetalDevice::WriteTextureRegion(NkTextureHandle t, const void *pixels, uint32 x, uint32 y, uint32 /*z*/,
										   uint32 w, uint32 h, uint32 /*d2*/, uint32 mip, uint32 slice,
										   uint32 rowPitch) {
		auto *it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto *tex = (__bridge id<MTLTexture>)it->tex;
		uint32 bpp = NkFormatBytesPerPixel(it->desc.format);
		uint32 rp = rowPitch > 0 ? rowPitch : w * bpp;
		id<MTLBuffer> stage = [mDevice newBufferWithBytes:pixels length:rp * h options:MTLResourceStorageModeShared];
		id<MTLCommandBuffer> cmd = [mQueue commandBuffer];
		id<MTLBlitCommandEncoder> blit = [cmd blitCommandEncoder];
		[blit copyFromBuffer:stage
				   sourceOffset:0
			  sourceBytesPerRow:rp
			sourceBytesPerImage:rp * h
					 sourceSize:MTLSizeMake(w, h, 1)
					  toTexture:tex
			   destinationSlice:slice
			   destinationLevel:mip
			  destinationOrigin:MTLOriginMake(x, y, 0)];
		[blit endEncoding];
		[cmd commit];
		[cmd waitUntilCompleted];
		return true;
	}

	bool NkMetalDevice::GenerateMipmaps(NkTextureHandle t, NkFilter) {
		auto *it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto *tex = (__bridge id<MTLTexture>)it->tex;
		id<MTLCommandBuffer> cmd = [mQueue commandBuffer];
		id<MTLBlitCommandEncoder> blit = [cmd blitCommandEncoder];
		[blit generateMipmapsForTexture:tex];
		[blit endEncoding];
		[cmd commit];
		[cmd waitUntilCompleted];
		return true;
	}

	// =============================================================================
	// Samplers
	// =============================================================================
	NkSamplerHandle NkMetalDevice::CreateSampler(const NkSamplerDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		MTLSamplerDescriptor *sd = [[MTLSamplerDescriptor alloc] init];
		sd.magFilter = ToMTLFilter(d.magFilter);
		sd.minFilter = ToMTLFilter(d.minFilter);
		sd.mipFilter = ToMTLMipFilter(d.mipFilter);
		sd.sAddressMode = ToMTLAddress(d.addressU);
		sd.tAddressMode = ToMTLAddress(d.addressV);
		sd.rAddressMode = ToMTLAddress(d.addressW);
		sd.lodMinClamp = d.minLod;
		sd.lodMaxClamp = d.maxLod;
		sd.maxAnisotropy = (NSUInteger)d.maxAnisotropy;
		sd.compareFunction = d.compareEnable ? ToMTLCompare(d.compareOp) : MTLCompareFunctionNever;
		id<MTLSamplerState> ss = [mDevice newSamplerStateWithDescriptor:sd];
		uint64 hid = NextId();
		mSamplers[hid] = {(__bridge_retained void *)ss};
		NkSamplerHandle h;
		h.id = hid;
		return h;
	}

	void NkMetalDevice::DestroySampler(NkSamplerHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto *it = mSamplers.Find(h.id);
		if (!it)
			return;
		if (it->ss)
			CFRelease(it->ss);
		mSamplers.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Shaders (MSL source ou bibliothèque pré-compilée)
	// =============================================================================
	NkShaderHandle NkMetalDevice::CreateShader(const NkShaderDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		NkMetalShader sh;
		for (uint32 i = 0; i < desc.stages.Size(); i++) {
			auto &s = desc.stages[i];
			id<MTLLibrary> lib = nil;

			if (s.mslSource) {
				NSError *err = nil;
				NSString *src = [NSString stringWithUTF8String:s.mslSource];
				lib = [mDevice newLibraryWithSource:src options:nil error:&err];
				if (err)
					NK_MTL_ERR("Shader MSL '%s' : %s\n", desc.debugName ? desc.debugName : "?",
							   [err.localizedDescription UTF8String]);
			} else if (!s.spirvBinary.Empty()) {
				// Metal ne lit pas nativement le SPIR-V : conversion en MSL requise
				// (SPIRV-Cross) en pré-build.
				NK_MTL_ERR("Metal: SPIR-V non supporté directement, utiliser MSL\n");
				continue;
			} else if (s.metalIRData && s.metalIRSize) {
				// Metal IR / metallib précompilé fourni comme blob mémoire.
				dispatch_data_t dd = dispatch_data_create(s.metalIRData, (size_t)s.metalIRSize,
														  dispatch_get_main_queue(), DISPATCH_DATA_DESTRUCTOR_DEFAULT);
				NSError *err = nil;
				lib = [mDevice newLibraryWithData:dd error:&err];
				if (err)
					NK_MTL_ERR("metallib (data): %s\n", [err.localizedDescription UTF8String]);
			}

			if (!lib)
				continue;
			// Ressources lues (ensemble, binding), ecrites par SpirvToMsl.
			if (s.mslSource) {
				const char *p = s.mslSource;
				while ((p = strstr(p, "// nk_rsrc ")) != nullptr) {
					unsigned ens = 0, bnd = 0;
					if (sscanf(p, "// nk_rsrc %u %u", &ens, &bnd) == 2) {
						const uint32 key = (ens << 16) | (bnd & 0xFFFFu);
						bool already = false;
						for (uint32 k = 0; k < sh.ressources.Size(); ++k)
							already = already || sh.ressources[k] == key;
						if (!already)
							sh.ressources.PushBack(key);
					}
					p += 11;
				}
			}
			const char *entry = s.entryPoint ? s.entryPoint : "main";
			NSString *fn = [NSString stringWithUTF8String:entry];
			id<MTLFunction> func = [lib newFunctionWithName:fn];
			// ⚠️ `main` N'EXISTE PAS EN MSL : c'est un nom reserve. Chaque
			//    generateur en choisit un autre -- `main0` pour SPIRV-Cross,
			//    `main_entry` pour le generateur MSL de NKSL -- et les appelants
			//    passent `main` par habitude GLSL. Si le nom demande manque, on
			//    prend la SEULE fonction de la bibliotheque qui a le bon etage
			//    (vertex / fragment / kernel) ; s'il y en a plusieurs, on refuse
			//    plutot que de deviner.
			if (!func) {
				MTLFunctionType wanted = MTLFunctionTypeVertex;
				if (s.stage == NkShaderStage::NK_SLStage_Fragment)
					wanted = MTLFunctionTypeFragment;
				else if (s.stage == NkShaderStage::NK_SLStage_Compute)
					wanted = MTLFunctionTypeKernel;
				id<MTLFunction> found = nil;
				uint32 candidates = 0;
				for (NSString *name in lib.functionNames) {
					id<MTLFunction> f = [lib newFunctionWithName:name];
					if (f && f.functionType == wanted) {
						++candidates;
						found = f;
					}
				}
				if (candidates == 1) {
					func = found;
					NK_MTL_LOG("Fonction '%s' absente : etage trouve sous le nom '%s'\n", entry,
							   [found.name UTF8String]);
				}
			}
			if (!func) {
				NK_MTL_ERR("Fonction '%s' introuvable dans le shader\n", entry);
				continue;
			}

			void *retained = (__bridge_retained void *)func;
			switch (s.stage) {
				case NkShaderStage::NK_SLStage_Vertex:
					sh.vert = retained;
					break;
				case NkShaderStage::NK_SLStage_Fragment:
					sh.frag = retained;
					break;
				case NkShaderStage::NK_SLStage_Compute:
					sh.comp = retained;
					// Taille de groupe : « // nk_threadgroup X Y Z », ecrit en tete du
					// MSL par NkShaderConverter::SpirvToMsl (LocalSize du SPIR-V).
					if (s.mslSource) {
						const char *wg = strstr(s.mslSource, "// nk_threadgroup ");
						unsigned gx = 1, gy = 1, gz = 1;
						if (wg && sscanf(wg, "// nk_threadgroup %u %u %u", &gx, &gy, &gz) == 3) {
							sh.tgX = gx ? gx : 1;
							sh.tgY = gy ? gy : 1;
							sh.tgZ = gz ? gz : 1;
						}
					}
					break;
				default:
					CFRelease(retained);
					break;
			}
		}
		uint64 hid = NextId();
		mShaders[hid] = sh;
		NkShaderHandle h;
		h.id = hid;
		return h;
	}

	void NkMetalDevice::DestroyShader(NkShaderHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto *it = mShaders.Find(h.id);
		if (!it)
			return;
		if (it->vert)
			CFRelease(it->vert);
		if (it->frag)
			CFRelease(it->frag);
		if (it->comp)
			CFRelease(it->comp);
		mShaders.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Pipelines
	// =============================================================================
	NkPipelineHandle NkMetalDevice::CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto *sit = mShaders.Find(d.shader.id);
		if (!sit)
			return {};
		auto &sh = *sit;

		// REFUS NOMME : sans fonction de sommets, Metal ne rend pas une erreur,
		// il ARRETE le processus (« validateWithDevice: failed assertion
		// vertexFunction must not be nil »). C'est ce qui tuait Tuto02..05 sur la
		// CI macOS du 2026-09-30 : CreateShader avait recu du SPIR-V sans MSL et
		// n'avait donc produit aucune fonction. Un pipeline invalide se rattrape ;
		// un abort, non.
		if (!sh.vert) {
			NK_MTL_ERR("Pipeline refuse : le shader n'a pas de fonction de sommets (aucune source MSL "
					   "fournie, ou compilation MSL en echec -- voir les erreurs Shader ci-dessus)\n");
			return {};
		}

		// Etat de base : formats de la passe DONNEE (sinon ceux de la chaine
		// d'echange). D'autres viendront a la liaison (ResolveRenderPipeline).
		const NkMetalPassFormats base = FormatsDeLaPasse(d.renderPass);
		void *rpsoBase = BuildRenderPipeline(d, sh.vert, sh.frag, base);
		if (!rpsoBase)
			return {};
		id<MTLRenderPipelineState> rpso = (__bridge_transfer id<MTLRenderPipelineState>)rpsoBase;

		// Depth-stencil state
		MTLDepthStencilDescriptor *dsd = [[MTLDepthStencilDescriptor alloc] init];
		dsd.depthCompareFunction =
			d.depthStencil.depthTestEnable ? ToMTLCompare(d.depthStencil.depthCompareOp) : MTLCompareFunctionAlways;
		dsd.depthWriteEnabled = d.depthStencil.depthWriteEnable;
		if (d.depthStencil.stencilEnable) {
			MTLStencilDescriptor *sf = [[MTLStencilDescriptor alloc] init];
			sf.stencilFailureOperation = ToMTLStencilOp(d.depthStencil.front.failOp);
			sf.depthFailureOperation = ToMTLStencilOp(d.depthStencil.front.depthFailOp);
			sf.depthStencilPassOperation = ToMTLStencilOp(d.depthStencil.front.passOp);
			sf.stencilCompareFunction = ToMTLCompare(d.depthStencil.front.compareOp);
			dsd.frontFaceStencil = sf;
			MTLStencilDescriptor *sb = [[MTLStencilDescriptor alloc] init];
			sb.stencilFailureOperation = ToMTLStencilOp(d.depthStencil.back.failOp);
			sb.depthFailureOperation = ToMTLStencilOp(d.depthStencil.back.depthFailOp);
			sb.depthStencilPassOperation = ToMTLStencilOp(d.depthStencil.back.passOp);
			sb.stencilCompareFunction = ToMTLCompare(d.depthStencil.back.compareOp);
			dsd.backFaceStencil = sb;
		}
		id<MTLDepthStencilState> dss = [mDevice newDepthStencilStateWithDescriptor:dsd];

		NkMetalPipeline p;
		p.rpso = (__bridge_retained void *)rpso;
		p.dss = (__bridge_retained void *)dss;
		p.isCompute = false;
		p.primitive = (uint32)ToMTLTopology(d.topology);
		p.desc = d;
		p.baseSig = base.Signature();
		p.ressources = sh.ressources;
		p.vert = sh.vert ? (void *)CFRetain(sh.vert) : nullptr;
		p.frag = sh.frag ? (void *)CFRetain(sh.frag) : nullptr;
		// frontFace est donne dans la convention du moteur (NDC, comme OpenGL) ;
		// Metal, comme D3D et le Vulkan au viewport retourne, juge l'enroulement A
		// L'ECRAN, ou il s'inverse. Vulkan (NkVulkanDevice, « effectiveFace ») et
		// DX11/DX12 (FrontCounterClockwise = !CCW) l'inversent deja ; sans cela,
		// Metal cullait les faces AVANT : on voyait l'interieur des objets, eclaire
		// par en dessous (CI du 2026-10-01, sphere de Tuto03).
		p.frontFaceCCW = d.rasterizer.frontFace != NkFrontFace::NK_FrontFace_CCW;
		p.cullMode = d.rasterizer.cullMode == NkCullMode::NK_CullMode_None	  ? 0
					 : d.rasterizer.cullMode == NkCullMode::NK_CullMode_Front ? 1
																			  : 2;
		p.depthBiasConst = d.rasterizer.depthBiasConst;
		p.depthBiasSlope = d.rasterizer.depthBiasSlope;
		p.depthBiasClamp = d.rasterizer.depthBiasClamp;

		uint64 hid = NextId();
		mPipelines[hid] = p;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	// Formats d'une passe declaree (NkRenderPassDesc) ; passe inconnue : ceux de
	// la chaine d'echange.
	NkMetalPassFormats NkMetalDevice::FormatsDeLaPasse(NkRenderPassHandle rp) const {
		NkMetalPassFormats f;
		const NkMetalRenderPass *rpit = rp.IsValid() ? mRenderPasses.Find(rp.id) : nullptr;
		if (rpit) {
			f.colorCount = rpit->desc.colorAttachments.Size() < 8 ? rpit->desc.colorAttachments.Size() : 8;
			for (uint32 i = 0; i < f.colorCount; ++i)
				f.color[i] = (uint32)ToMTLFormat(rpit->desc.colorAttachments[i].format);
			if (f.colorCount > 0)
				f.samples = (uint32)rpit->desc.colorAttachments[0].samples;
			if (rpit->desc.hasDepth) {
				const MTLPixelFormat df = ToMTLFormat(rpit->desc.depthAttachment.format);
				f.depth = (uint32)df;
				if (df == MTLPixelFormatDepth32Float_Stencil8
#if TARGET_OS_OSX
					|| df == MTLPixelFormatDepth24Unorm_Stencil8
#endif
				)
					f.stencil = (uint32)df;
			}
		} else {
			f.colorCount = 1;
			f.color[0] = (uint32)ToMTLFormat(mSwapFormat);
			f.depth = (uint32)MTLPixelFormatDepth32Float;
		}
		if (f.samples == 0)
			f.samples = 1;
		return f;
	}

	void *NkMetalDevice::BuildRenderPipeline(const NkGraphicsPipelineDesc &d, void *vert, void *frag,
											 const NkMetalPassFormats &f) {
		MTLRenderPipelineDescriptor *pd = [[MTLRenderPipelineDescriptor alloc] init];
		pd.vertexFunction = (__bridge id<MTLFunction>)vert;
		if (frag)
			pd.fragmentFunction = (__bridge id<MTLFunction>)frag;
		pd.sampleCount = f.samples > 0 ? f.samples : 1;

		// Vertex descriptor. La liaison de sommets B vit en buffer(26 + B)
		// (NkMslConventions.h) : en buffer(B), elle ecrasait le tampon de camera
		// (binding 0) que BindDescriptorSet venait de poser.
		if (d.vertexLayout.attributes.Size() > 0) {
			MTLVertexDescriptor *vd = [[MTLVertexDescriptor alloc] init];
			for (uint32 i = 0; i < d.vertexLayout.attributes.Size(); i++) {
				auto &a = d.vertexLayout.attributes[i];
				vd.attributes[a.location].format = ToMTLVertexFormat(a.format);
				vd.attributes[a.location].offset = a.offset;
				vd.attributes[a.location].bufferIndex = kNkMslVertexBufferBase + a.binding;
			}
			for (uint32 i = 0; i < d.vertexLayout.bindings.Size(); i++) {
				auto &b = d.vertexLayout.bindings[i];
				const uint32 idx = kNkMslVertexBufferBase + b.binding;
				vd.layouts[idx].stride = b.stride;
				vd.layouts[idx].stepFunction =
					b.perInstance ? MTLVertexStepFunctionPerInstance : MTLVertexStepFunctionPerVertex;
			}
			pd.vertexDescriptor = vd;
		}
		switch (d.topology) {
			case NkPrimitiveTopology::NK_PrimitiveTopology_Point_List:
				pd.inputPrimitiveTopology = MTLPrimitiveTopologyClassPoint;
				break;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_List:
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip:
				pd.inputPrimitiveTopology = MTLPrimitiveTopologyClassLine;
				break;
			default:
				pd.inputPrimitiveTopology = MTLPrimitiveTopologyClassTriangle;
				break;
		}

		// Formats des cibles : ceux de la passe, EXACTEMENT (Metal refuse de
		// dessiner avec un pipeline d'un autre format que l'attachement).
		for (uint32 i = 0; i < f.colorCount && i < 8; i++)
			pd.colorAttachments[i].pixelFormat = (MTLPixelFormat)f.color[i];
		pd.depthAttachmentPixelFormat = (MTLPixelFormat)f.depth;
		pd.stencilAttachmentPixelFormat = (MTLPixelFormat)f.stencil;

		// Blend (seulement sur les attachements qui existent)
		for (uint32 i = 0; i < d.blend.attachments.Size() && i < f.colorCount && i < 8; i++) {
			auto &a = d.blend.attachments[i];
			pd.colorAttachments[i].blendingEnabled = a.blendEnable;
			pd.colorAttachments[i].sourceRGBBlendFactor = ToMTLBlend(a.srcColor);
			pd.colorAttachments[i].destinationRGBBlendFactor = ToMTLBlend(a.dstColor);
			pd.colorAttachments[i].rgbBlendOperation = ToMTLBlendOp(a.colorOp);
			pd.colorAttachments[i].sourceAlphaBlendFactor = ToMTLBlend(a.srcAlpha);
			pd.colorAttachments[i].destinationAlphaBlendFactor = ToMTLBlend(a.dstAlpha);
			pd.colorAttachments[i].alphaBlendOperation = ToMTLBlendOp(a.alphaOp);
			pd.colorAttachments[i].writeMask = a.colorWriteMask & 0xF;
		}

		NSError *err = nil;
		id<MTLRenderPipelineState> rpso = [mDevice newRenderPipelineStateWithDescriptor:pd error:&err];
		if (!rpso) {
			NK_MTL_ERR("Pipeline '%s' : %s\n", d.debugName ? d.debugName : "?",
					   err ? [err.localizedDescription UTF8String] : "?");
			return nullptr;
		}
		return (__bridge_retained void *)rpso;
	}

	void *NkMetalDevice::ResolveRenderPipeline(uint64 id, const NkMetalPassFormats &f) {
		threading::NkScopedLockMutex lock(mMutex);
		auto *pipe = mPipelines.Find(id);
		if (!pipe || pipe->isCompute)
			return nullptr;
		const uint64 sig = f.Signature();
		if (sig == pipe->baseSig)
			return pipe->rpso;
		for (uint32 i = 0; i < pipe->variants.Size(); ++i)
			if (pipe->variants[i].sig == sig)
				return pipe->variants[i].rpso; // nullptr si la construction a echoue : ne pas reessayer
		NkMetalPipeline::Variant v;
		v.sig = sig;
		v.rpso = pipe->vert ? BuildRenderPipeline(pipe->desc, pipe->vert, pipe->frag, f) : nullptr;
		pipe->variants.PushBack(v);
		return v.rpso;
	}

	NkPipelineHandle NkMetalDevice::CreateComputePipeline(const NkComputePipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto *sit = mShaders.Find(d.shader.id);
		if (!sit)
			return {};
		id<MTLFunction> comp = (__bridge id<MTLFunction>)sit->comp;
		if (!comp)
			return {};
		NSError *err = nil;
		id<MTLComputePipelineState> cpso = [mDevice newComputePipelineStateWithFunction:comp error:&err];
		if (err) {
			NK_MTL_ERR("ComputePipeline: %s\n", [err.localizedDescription UTF8String]);
			return {};
		}
		NkMetalPipeline p;
		p.cpso = (__bridge_retained void *)cpso;
		p.isCompute = true;
		p.ressources = sit->ressources;
		p.tgX = sit->tgX;
		p.tgY = sit->tgY;
		p.tgZ = sit->tgZ;
		uint64 hid = NextId();
		mPipelines[hid] = p;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	void NkMetalDevice::DestroyPipeline(NkPipelineHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto *it = mPipelines.Find(h.id);
		if (!it)
			return;
		if (it->rpso)
			CFRelease(it->rpso);
		if (it->cpso)
			CFRelease(it->cpso);
		if (it->dss)
			CFRelease(it->dss);
		if (it->vert)
			CFRelease(it->vert);
		if (it->frag)
			CFRelease(it->frag);
		for (uint32 i = 0; i < it->variants.Size(); ++i)
			if (it->variants[i].rpso)
				CFRelease(it->variants[i].rpso);
		mPipelines.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Render Passes & Framebuffers
	// =============================================================================
	NkRenderPassHandle NkMetalDevice::CreateRenderPass(const NkRenderPassDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mRenderPasses[hid] = {d};
		NkRenderPassHandle h;
		h.id = hid;
		return h;
	}

	void NkMetalDevice::DestroyRenderPass(NkRenderPassHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mRenderPasses.Erase(h.id);
		h.id = 0;
	}

	NkFramebufferHandle NkMetalDevice::CreateFramebuffer(const NkFramebufferDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		NkMetalFramebuffer fb;
		fb.colorCount = d.colorAttachments.Size();
		for (uint32 i = 0; i < d.colorAttachments.Size(); i++)
			fb.colorAttachments[i] = d.colorAttachments[i];
		fb.depthAttachment = d.depthAttachment;
		fb.w = d.width;
		fb.h = d.height;
		fb.renderPassId = d.renderPass.id;
		uint64 hid = NextId();
		mFramebuffers[hid] = fb;
		NkFramebufferHandle h;
		h.id = hid;
		return h;
	}

	void NkMetalDevice::DestroyFramebuffer(NkFramebufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mFramebuffers.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Descriptor Sets
	// =============================================================================
	NkDescSetHandle NkMetalDevice::CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mDescLayouts[hid] = {d};
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkMetalDevice::DestroyDescriptorSetLayout(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mDescLayouts.Erase(h.id);
		h.id = 0;
	}

	NkDescSetHandle NkMetalDevice::AllocateDescriptorSet(NkDescSetHandle layout) {
		threading::NkScopedLockMutex lock(mMutex);
		NkMetalDescSet ds;
		ds.layoutId = layout.id;
		uint64 hid = NextId();
		mDescSets[hid] = ds;
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkMetalDevice::FreeDescriptorSet(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mDescSets.Erase(h.id);
		h.id = 0;
	}

	void NkMetalDevice::UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 n) {
		threading::NkScopedLockMutex lock(mMutex);
		for (uint32 i = 0; i < n; i++) {
			auto &w = writes[i];
			auto *sit = mDescSets.Find(w.set.id);
			if (!sit)
				continue;
			NkMetalDescSet::Binding b{w.binding, w.type, w.buffer.id, w.texture.id, w.sampler.id, w.bufferOffset};
			bool found = false;
			for (uint32 j = 0; j < sit->bindings.Size(); j++)
				if (sit->bindings[j].slot == w.binding) {
					sit->bindings[j] = b;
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
	NkICommandBuffer *NkMetalDevice::CreateCommandBuffer(NkCommandBufferType t) {
		return nkentseu::memory::NkGetDefaultAllocator().New<NkMetalCommandBuffer>(this, t);
	}

	void NkMetalDevice::DestroyCommandBuffer(NkICommandBuffer *&cb) {
		nkentseu::memory::NkGetDefaultAllocator().Delete(cb);
		cb = nullptr;
	}

	// =============================================================================
	// Submit
	// =============================================================================
	void NkMetalDevice::Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) {
		for (uint32 i = 0; i < n; i++) {
			auto *m = dynamic_cast<NkMetalCommandBuffer *>(cbs[i]);
			if (m)
				m->CommitAndWait();
		}
		if (fence.IsValid()) {
			auto *it = mFences.Find(fence.id);
			if (it)
				it->signaled = true;
		}
	}

	void NkMetalDevice::SubmitAndPresent(NkICommandBuffer *cb) {
		auto *m = dynamic_cast<NkMetalCommandBuffer *>(cb);
		if (m)
			m->CommitAndPresent((__bridge void *)mCurrentDrawable);
		mCurrentDrawable = nil;
	}

	// =============================================================================
	// Fence
	// =============================================================================
	NkFenceHandle NkMetalDevice::CreateFence(bool signaled) {
		uint64 hid = NextId();
		mFences[hid] = {signaled};
		NkFenceHandle h;
		h.id = hid;
		return h;
	}

	void NkMetalDevice::DestroyFence(NkFenceHandle &h) {
		mFences.Erase(h.id);
		h.id = 0;
	}

	bool NkMetalDevice::WaitFence(NkFenceHandle f, uint64) {
		auto *it = mFences.Find(f.id);
		return it && it->signaled;
	}

	bool NkMetalDevice::IsFenceSignaled(NkFenceHandle f) {
		auto *it = mFences.Find(f.id);
		return it && it->signaled;
	}

	void NkMetalDevice::ResetFence(NkFenceHandle f) {
		auto *it = mFences.Find(f.id);
		if (it)
			it->signaled = false;
	}

	void NkMetalDevice::WaitIdle() {
		id<MTLCommandBuffer> cmd = [mQueue commandBuffer];
		[cmd commit];
		[cmd waitUntilCompleted];
	}

	// =============================================================================
	// Frame
	// =============================================================================
	bool NkMetalDevice::BeginFrame(NkFrameContext &frame) {
		mCurrentDrawable = [mLayer nextDrawable];
		if (!mCurrentDrawable)
			return false;

		// Mettre à jour le framebuffer swapchain avec le drawable courant. UNE
		// entree, reutilisee : la texture de l'image precedente est relachee ici.
		if (mSwapColorId == 0)
			mSwapColorId = NextId();
		const uint64 colorId = mSwapColorId;
		{
			auto *previous = mTextures.Find(colorId);
			if (previous && previous->tex)
				CFRelease(previous->tex);
		}
		NkMetalTexture swt{};
		swt.tex = (__bridge_retained void *)mCurrentDrawable.texture;
		swt.isSwapchain = true;
		swt.desc = NkTextureDesc::RenderTarget(mWidth, mHeight, mSwapFormat);
		mTextures[colorId] = swt;

		// Mettre à jour le framebuffer
		auto *fbit = mFramebuffers.Find(mSwapchainFB.id);
		if (fbit) {
			NkTextureHandle ch;
			ch.id = colorId;
			fbit->colorAttachments[0] = ch;
			fbit->colorCount = 1;
		}

		frame.frameIndex = mFrameIndex;
		frame.frameNumber = mFrameNumber;
		return true;
	}

	void NkMetalDevice::EndFrame(NkFrameContext &) {
		mFrameIndex = (mFrameIndex + 1) % MAX_FRAMES;
		++mFrameNumber;
	}

	void NkMetalDevice::OnResize(uint32 w, uint32 h) {
		if (w == 0 || h == 0)
			return;
		WaitIdle();
		mWidth = w;
		mHeight = h;
		mLayer.drawableSize = CGSizeMake(w, h);

		// Recréer depth
		if (mDepthTex.IsValid())
			DestroyTexture(mDepthTex);
		NkTextureDesc dd = NkTextureDesc::DepthStencil(w, h);
		mDepthTex = CreateTexture(dd);

		auto *fbit = mFramebuffers.Find(mSwapchainFB.id);
		if (fbit) {
			fbit->depthAttachment = mDepthTex;
			fbit->w = w;
			fbit->h = h;
		}
	}

	// =============================================================================
	// Caps
	// =============================================================================
	void NkMetalDevice::QueryCaps() {
		mCaps.tessellationShaders = true;
		mCaps.computeShaders = true;
		mCaps.drawIndirect = true;
		mCaps.multiViewport = false; // Metal 3+
		mCaps.independentBlend = true;
#if TARGET_OS_OSX
		mCaps.textureCompressionBC = true; // Macs (Intel/AMD/Apple Silicon en rosetta) : BC
#else
		mCaps.textureCompressionBC = false; // iOS/GPU Apple : ASTC/ETC/PVRTC, pas de BC
#endif
		mCaps.textureCompressionASTC = true;
		mCaps.maxTextureDim2D = 16384;
		mCaps.maxTextureDim3D = 2048;
		mCaps.maxColorAttachments = 8;
		mCaps.maxVertexAttributes = 31;
		mCaps.maxPushConstantBytes = 4096; // argument buffers ou vertex bytes
		mCaps.minUniformBufferAlign = 256;
		mCaps.timestampQueries = true;
		mCaps.msaa2x = mCaps.msaa4x = mCaps.msaa8x = true;
		// Mesh shaders = Metal 3 (Apple7+/famille recente) : indispo sur SDK anciens
		// (les enums MTLGPUFamilyApple6/Metal3 n'existent pas avant iOS 13/16).
		// Conservativement false ici ; a affiner avec @available sur SDK recent.
		mCaps.meshShaders = false;
	}

	// =============================================================================
	// Accesseurs internes
	// =============================================================================
	void *NkMetalDevice::GetMTLBuffer(uint64 id) const {
		auto *it = mBuffers.Find(id);
		return it ? it->buf : nullptr;
	}

	void *NkMetalDevice::GetMTLTexture(uint64 id) const {
		auto *it = mTextures.Find(id);
		return it ? it->tex : nullptr;
	}

	void *NkMetalDevice::GetMTLSampler(uint64 id) const {
		auto *it = mSamplers.Find(id);
		return it ? it->ss : nullptr;
	}

	const NkMetalPipeline *NkMetalDevice::GetPipeline(uint64 id) const {
		return mPipelines.Find(id);
	}

	const NkMetalDescSet *NkMetalDevice::GetDescSet(uint64 id) const {
		return mDescSets.Find(id);
	}

	const NkMetalFramebuffer *NkMetalDevice::GetFBO(uint64 id) const {
		return mFramebuffers.Find(id);
	}

	const NkMetalRenderPass *NkMetalDevice::GetRenderPass(uint64 id) const {
		return mRenderPasses.Find(id);
	}

	uint32 NkMetalDevice::GetTextureBytesPerPixel(uint64 id) const {
		auto *it = mTextures.Find(id);
		return it ? NkFormatBytesPerPixel(it->desc.format) : 4u;
	}

} // namespace nkentseu
#endif // NK_RHI_METAL_ENABLED
