/**
 * @file NkMetalRenderer2D.mm
 * @brief rendu 2D de NKCanvas sur Metal (Objective-C++, ARC)
 * @details Un seul couple de nuanceurs MSL (compile au lancement : pas de .metallib a
 *          livrer), huit etats de pipeline (un par NkBlendMode), une texture blanche
 *          1x1 pour la geometrie sans texture, et un anneau de tampons protege par un
 *          semaphore : l'image N+3 attend que le GPU ait fini l'image N avant de
 *          reecrire son tampon.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkMetalRenderer2D.h"
#if defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_IOS)

#include "NKCanvas/Backend/Metal/NkMetalContext.h"
#include "NKCanvas/Core/NkNativeContextAccess.h"
#include "NKCanvas/Renderer/Resources/NkTexture.h"
#include "NKCanvas/Renderer/Resources/NkTextureBackend.h"
#include "NKCanvas/Renderer/Resources/NkShaderBackend.h"
#include "NKCanvas/Renderer/Targets/NkRenderTextureBackend.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKLogger/NkLog.h"

#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include <dispatch/dispatch.h>
#include <cstring>

#define NK_MTL2D_LOG(...) logger.Infof("[NkMetal-2D] " __VA_ARGS__)
#define NK_MTL2D_ERR(...) logger.Errorf("[NkMetal-2D] " __VA_ARGS__)

namespace nkentseu {
	namespace renderer {

		// ── MSL ──────────────────────────────────────────────────────────────────
		// Meme calcul que le HLSL de DX11 : la projection (colonne-major, comme
		// NkView2D::ToProjectionMatrix) fois la position en pixels ; Y vers le
		// haut en NDC, viewport en haut-gauche, comme Metal nativement.
		static const char *kNkMetal2DMsl = R"MSL(
#include <metal_stdlib>
using namespace metal;
struct Nk2DIn  { float2 pos [[attribute(0)]]; float2 uv [[attribute(1)]]; float4 col [[attribute(2)]]; };
struct Nk2DOut { float4 pos [[position]]; float2 uv; float4 col; };
vertex Nk2DOut nk2d_vs(Nk2DIn v [[stage_in]], constant float4x4 &proj [[buffer(1)]]) {
    Nk2DOut o;
    o.pos = proj * float4(v.pos, 0.0, 1.0);
    o.uv  = v.uv;
    o.col = v.col;
    return o;
}
fragment float4 nk2d_fs(Nk2DOut i [[stage_in]], texture2d<float> tex [[texture(0)]], sampler smp [[sampler(0)]]) {
    return tex.sample(smp, i.uv) * i.col;
}
)MSL";

		// ── Registre des textures (appels statiques de NkTextureBackend) ─────────
		// Identifiant 1-based (0 = invalide), comme DX11. Les objets Metal sont
		// retenus par CFBridgingRetain et rendus a la destruction.
		struct NkMetal2DTexture {
				void *tex = nullptr;	 // id<MTLTexture>
				void *sampler = nullptr; // id<MTLSamplerState>
				NkTextureFilter filter = NkTextureFilter::NK_TextureFilter_Linear;
				NkTextureWrap wrap = NkTextureWrap::NK_TextureWrap_Clamp;
				uint32 width = 0, height = 0;
				bool alive = false;
				uint32 levels = 1; // niveaux reduits de la texture (1 = le niveau 0 seul)
		};

		static struct {
				id<MTLDevice> device = nil;
				NkVector<NkMetal2DTexture> entries; // index = id - 1
		} gMtl2D;

		static NkMetal2DTexture *NkMtl2DEntry(uint32 ident) {
			if (ident == 0 || ident > gMtl2D.entries.Size())
				return nullptr;
			NkMetal2DTexture *e = &gMtl2D.entries[ident - 1];
			return e->alive ? e : nullptr;
		}

		static id<MTLSamplerState> Mtl2DSampler(NkTextureFilter f, NkTextureWrap w, bool withLevels = false) {
			if (!gMtl2D.device)
				return nil;
			MTLSamplerDescriptor *sd = [[MTLSamplerDescriptor alloc] init];
			const MTLSamplerMinMagFilter mm = (f == NkTextureFilter::NK_TextureFilter_Nearest)
												  ? MTLSamplerMinMagFilterNearest
												  : MTLSamplerMinMagFilterLinear;
			sd.minFilter = mm;
			sd.magFilter = mm;
			// trilineaire quand la texture a des niveaux ; « au plus proche » les ignore (pixel art net)
			sd.mipFilter = (withLevels && f != NkTextureFilter::NK_TextureFilter_Nearest)
							   ? MTLSamplerMipFilterLinear
							   : MTLSamplerMipFilterNotMipmapped;
			MTLSamplerAddressMode a = MTLSamplerAddressModeClampToEdge;
			if (w == NkTextureWrap::NK_TextureWrap_Repeat)
				a = MTLSamplerAddressModeRepeat;
			else if (w == NkTextureWrap::NK_TextureWrap_Mirror_Repeat)
				a = MTLSamplerAddressModeMirrorRepeat;
			sd.sAddressMode = a;
			sd.tAddressMode = a;
			sd.rAddressMode = a;
			return [gMtl2D.device newSamplerStateWithDescriptor:sd];
		}

		static void Mtl2DRebuildSampler(NkMetal2DTexture *e) {
			if (!e)
				return;
			if (e->sampler)
				CFBridgingRelease(e->sampler);
			id<MTLSamplerState> s = Mtl2DSampler(e->filter, e->wrap, e->levels > 1u);
			e->sampler = s ? (void *)CFBridgingRetain(s) : nullptr;
		}

		static void Mtl2DWrite(id<MTLTexture> tex, uint32 x, uint32 y, uint32 w, uint32 h, const uint8 *rgba) {
			if (!tex || !rgba || w == 0 || h == 0)
				return;
			[tex replaceRegion:MTLRegionMake2D(x, y, w, h) mipmapLevel:0 withBytes:rgba bytesPerRow:(NSUInteger)w * 4u];
		}

		static uint32 Mtl2DCreate(uint32 w, uint32 h, const uint8 *rgba) {
			if (!gMtl2D.device || w == 0 || h == 0)
				return 0;
			MTLTextureDescriptor *td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
																						  width:w
																						 height:h
																					  mipmapped:NO];
			td.usage = MTLTextureUsageShaderRead;
			// Stockage par defaut (gere sur macOS, partage sur iOS) : replaceRegion
			// y ecrit directement, sans tampon intermediaire ni attente.
			id<MTLTexture> tex = [gMtl2D.device newTextureWithDescriptor:td];
			if (!tex)
				return 0;
			Mtl2DWrite(tex, 0, 0, w, h, rgba);

			NkMetal2DTexture e;
			e.tex = (void *)CFBridgingRetain(tex);
			e.width = w;
			e.height = h;
			e.alive = true;
			Mtl2DRebuildSampler(&e);
			gMtl2D.entries.PushBack(e);
			return (uint32)gMtl2D.entries.Size();
		}

		// NkTextureBackend::CreateMips : memes octets que les autres dorsaux (NkBuildMipChain). NON EPROUVE ici
		// (aucune machine Apple) : meme logique que Mtl2DCreate, un replaceRegion par niveau.
		static uint32 Mtl2DCreateMips(uint32 w, uint32 h, uint32 n, const uint8 *const *niv) {
			if (!gMtl2D.device || w == 0 || h == 0 || n < 2u || !niv)
				return 0;
			MTLTextureDescriptor *td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
																						  width:w
																						 height:h
																					  mipmapped:YES];
			td.usage = MTLTextureUsageShaderRead;
			if (td.mipmapLevelCount != n) // meme regle que NkMipLevelCount ; sinon on ne devine pas
				return 0;
			id<MTLTexture> tex = [gMtl2D.device newTextureWithDescriptor:td];
			if (!tex)
				return 0;
			for (uint32 l = 0; l < n; ++l) {
				uint32 lw = w >> l, lh = h >> l;
				if (lw == 0)
					lw = 1;
				if (lh == 0)
					lh = 1;
				[tex replaceRegion:MTLRegionMake2D(0, 0, lw, lh)
					   mipmapLevel:l
						 withBytes:niv[l]
					   bytesPerRow:(NSUInteger)lw * 4u];
			}
			NkMetal2DTexture e;
			e.tex = (void *)CFBridgingRetain(tex);
			e.width = w;
			e.height = h;
			e.alive = true;
			e.levels = n;
			Mtl2DRebuildSampler(&e);
			gMtl2D.entries.PushBack(e);
			return (uint32)gMtl2D.entries.Size();
		}

		static void Mtl2DUpdate(uint32 ident, uint32 x, uint32 y, uint32 w, uint32 h, const uint8 *rgba) {
			NkMetal2DTexture *e = NkMtl2DEntry(ident);
			if (!e || !e->tex)
				return;
			// La police de NKGui passe par Create PUIS Update : sans Update, l'atlas
			// restait vide et le texte invisible.
			Mtl2DWrite((__bridge id<MTLTexture>)e->tex, x, y, w, h, rgba);
		}

		static void Mtl2DDestroy(uint32 ident) {
			NkMetal2DTexture *e = NkMtl2DEntry(ident);
			if (!e)
				return;
			if (e->sampler)
				CFBridgingRelease(e->sampler);
			if (e->tex)
				CFBridgingRelease(e->tex);
			*e = NkMetal2DTexture{};
		}

		static void Mtl2DFilter(uint32 ident, NkTextureFilter f) {
			if (NkMetal2DTexture *e = NkMtl2DEntry(ident)) {
				e->filter = f;
				Mtl2DRebuildSampler(e);
			}
		}

		static void Mtl2DRepetition(uint32 ident, NkTextureWrap w) {
			if (NkMetal2DTexture *e = NkMtl2DEntry(ident)) {
				e->wrap = w;
				Mtl2DRebuildSampler(e);
			}
		}

		// =============================================================================
		NkMetalRenderer2D::~NkMetalRenderer2D() {
			if (mIsValid)
				Shutdown();
		}

		bool NkMetalRenderer2D::Initialize(NkIGraphicsContext *ctx) {
			if (mIsValid)
				return false;
			if (!ctx || ctx->GetApi() != NkGraphicsApi::NK_GraphicsApi_Metal) {
				NK_MTL2D_ERR("contexte Metal requis\n");
				return false;
			}
			NkMetalContextData *d = NkNativeContext::Metal(ctx);
			if (!d || !d->device || !d->layer) {
				NK_MTL2D_ERR("donnees du contexte Metal invalides\n");
				return false;
			}
			mCtx = ctx;
			gMtl2D.device = (__bridge id<MTLDevice>)d->device;

			if (!CreatePipelines())
				return false;

			// Texture blanche 1x1 : la geometrie sans texture (NkTexture::GetWhiteTexture
			// rend nullptr) l'echantillonne.
			{
				MTLTextureDescriptor *td =
					[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
																	   width:1
																	  height:1
																   mipmapped:NO];
				td.usage = MTLTextureUsageShaderRead;
				id<MTLTexture> blanche = [gMtl2D.device newTextureWithDescriptor:td];
				const uint32 white = 0xFFFFFFFFu;
				Mtl2DWrite(blanche, 0, 0, 1, 1, (const uint8 *)&white);
				mTextureBlanche = blanche ? (void *)CFBridgingRetain(blanche) : nullptr;
				id<MTLSamplerState> s =
					Mtl2DSampler(NkTextureFilter::NK_TextureFilter_Linear, NkTextureWrap::NK_TextureWrap_Clamp);
				mWhiteSampler = s ? (void *)CFBridgingRetain(s) : nullptr;
			}

			{
				MTLDepthStencilDescriptor *dsd = [[MTLDepthStencilDescriptor alloc] init];
				dsd.depthCompareFunction = MTLCompareFunctionAlways;
				dsd.depthWriteEnabled = NO;
				id<MTLDepthStencilState> dss = [gMtl2D.device newDepthStencilStateWithDescriptor:dsd];
				mDepthDisabled = dss ? (void *)CFBridgingRetain(dss) : nullptr;
			}

			dispatch_semaphore_t sem = dispatch_semaphore_create(kImagesEnVol);
			mSemaphore = (void *)CFBridgingRetain(sem);

			// Vue et viewport initiaux : la taille de la surface en PIXELS.
			const NkContextInfo info = ctx->GetInfo();
			const uint32 W = info.windowWidth > 0 ? info.windowWidth : (d->width > 0 ? d->width : 800);
			const uint32 H = info.windowHeight > 0 ? info.windowHeight : (d->height > 0 ? d->height : 600);
			mDefaultView.center = {W * 0.5f, H * 0.5f};
			mDefaultView.size = {(float32)W, (float32)H};
			mCurrentView = mDefaultView;
			mViewport = {0, 0, (int32)W, (int32)H};
			float32 proj[16];
			mCurrentView.ToProjectionMatrix(proj);
			UploadProjection(proj);

			{
				NkTextureBackend backend{};
				backend.Create = &Mtl2DCreate;
				backend.CreateMips = &Mtl2DCreateMips; // non eprouve ici
				backend.Update = &Mtl2DUpdate;
				backend.Destroy = &Mtl2DDestroy;
				backend.SetFilter = &Mtl2DFilter;
				backend.SetWrap = &Mtl2DRepetition;
				NkTextureSetBackend(backend);
			}
			// Pas encore de nuanceurs utilisateur ni de textures de rendu en Metal :
			// les deux le DISENT au lieu de ne rien dessiner en silence.
			NkShaderInstallUnsupportedBackend("Metal");
			NkRenderTextureInstallUnsupportedBackend("Metal");

			mIsValid = true;
			NK_MTL2D_LOG("pret (%ux%u pixels, %s)\n", W, H, [gMtl2D.device.name UTF8String]);
			return true;
		}

		bool NkMetalRenderer2D::CreatePipelines() {
			NSError *err = nil;
			id<MTLLibrary> lib = [gMtl2D.device newLibraryWithSource:[NSString stringWithUTF8String:kNkMetal2DMsl]
															 options:nil
															   error:&err];
			if (!lib) {
				NK_MTL2D_ERR("MSL : %s\n", err ? [err.localizedDescription UTF8String] : "?");
				return false;
			}
			id<MTLFunction> vs = [lib newFunctionWithName:@"nk2d_vs"];
			id<MTLFunction> fs = [lib newFunctionWithName:@"nk2d_fs"];
			if (!vs || !fs) {
				NK_MTL2D_ERR("nk2d_vs / nk2d_fs introuvables\n");
				return false;
			}

			// NkVertex2D : x, y, u, v (float), r, g, b, a (octets) -- 20 octets.
			MTLVertexDescriptor *vd = [[MTLVertexDescriptor alloc] init];
			vd.attributes[0].format = MTLVertexFormatFloat2;
			vd.attributes[0].offset = 0;
			vd.attributes[0].bufferIndex = 0;
			vd.attributes[1].format = MTLVertexFormatFloat2;
			vd.attributes[1].offset = 8;
			vd.attributes[1].bufferIndex = 0;
			vd.attributes[2].format = MTLVertexFormatUChar4Normalized;
			vd.attributes[2].offset = 16;
			vd.attributes[2].bufferIndex = 0;
			vd.layouts[0].stride = sizeof(NkVertex2D);
			vd.layouts[0].stepFunction = MTLVertexStepFunctionPerVertex;

			NkMetalContextData *d = NkNativeContext::Metal(mCtx);
			CAMetalLayer *layer = (__bridge CAMetalLayer *)d->layer;

			// Un pipeline par mode de fusion, dans l'ordre de NkBlendMode. Memes
			// facteurs que DX11 (NkDX11Renderer2D::CreateStates).
			struct Fusion {
					bool active;
					MTLBlendFactor src, dst;
					MTLBlendOperation op;
					MTLBlendFactor srcA, dstA;
			};

			const Fusion fusions[kModesDeFusion] = {
				/* NK_BlendMode_Alpha */ {true, MTLBlendFactorSourceAlpha, MTLBlendFactorOneMinusSourceAlpha,
										  MTLBlendOperationAdd, MTLBlendFactorOne, MTLBlendFactorOneMinusSourceAlpha},
				/* NK_BlendMode_Add */
				{true, MTLBlendFactorSourceAlpha, MTLBlendFactorOne, MTLBlendOperationAdd, MTLBlendFactorOne,
				 MTLBlendFactorOne},
				/* NK_BlendMode_Multiply */
				{true, MTLBlendFactorDestinationColor, MTLBlendFactorZero, MTLBlendOperationAdd, MTLBlendFactorOne,
				 MTLBlendFactorZero},
				/* NK_BlendMode_None */
				{false, MTLBlendFactorOne, MTLBlendFactorZero, MTLBlendOperationAdd, MTLBlendFactorOne,
				 MTLBlendFactorZero},
				/* NK_BlendMode_Screen */
				{true, MTLBlendFactorOne, MTLBlendFactorOneMinusSourceColor, MTLBlendOperationAdd, MTLBlendFactorOne,
				 MTLBlendFactorOneMinusSourceAlpha},
				/* NK_BlendMode_Darken */
				{true, MTLBlendFactorOne, MTLBlendFactorOne, MTLBlendOperationMin, MTLBlendFactorOne,
				 MTLBlendFactorOneMinusSourceAlpha},
				/* NK_BlendMode_Lighten */
				{true, MTLBlendFactorOne, MTLBlendFactorOne, MTLBlendOperationMax, MTLBlendFactorOne,
				 MTLBlendFactorOneMinusSourceAlpha},
				/* NK_BlendMode_Plus_Lighter */
				{true, MTLBlendFactorOne, MTLBlendFactorOne, MTLBlendOperationAdd, MTLBlendFactorOne,
				 MTLBlendFactorOneMinusSourceAlpha},
			};

			for (uint32 i = 0; i < kModesDeFusion; ++i) {
				MTLRenderPipelineDescriptor *pd = [[MTLRenderPipelineDescriptor alloc] init];
				pd.vertexFunction = vs;
				pd.fragmentFunction = fs;
				pd.vertexDescriptor = vd;
				pd.sampleCount = d->sampleCount > 0 ? d->sampleCount : 1;
				// La passe du contexte : couleur au format de la CAMetalLayer, et
				// une profondeur Depth32Float (toujours creee par NkMetalContext).
				pd.colorAttachments[0].pixelFormat = layer.pixelFormat;
				pd.depthAttachmentPixelFormat = d->depthTexture ? MTLPixelFormatDepth32Float : MTLPixelFormatInvalid;
				const Fusion &f = fusions[i];
				pd.colorAttachments[0].blendingEnabled = f.active ? YES : NO;
				pd.colorAttachments[0].sourceRGBBlendFactor = f.src;
				pd.colorAttachments[0].destinationRGBBlendFactor = f.dst;
				pd.colorAttachments[0].rgbBlendOperation = f.op;
				pd.colorAttachments[0].sourceAlphaBlendFactor = f.srcA;
				pd.colorAttachments[0].destinationAlphaBlendFactor = f.dstA;
				pd.colorAttachments[0].alphaBlendOperation = MTLBlendOperationAdd;
				id<MTLRenderPipelineState> ps = [gMtl2D.device newRenderPipelineStateWithDescriptor:pd error:&err];
				if (!ps) {
					NK_MTL2D_ERR("pipeline %u : %s\n", i, err ? [err.localizedDescription UTF8String] : "?");
					return false;
				}
				mPipelines[i] = (void *)CFBridgingRetain(ps);
			}
			return true;
		}

		void NkMetalRenderer2D::Shutdown() {
			if (!mIsValid)
				return;
			// Attendre que le GPU ait rendu tous les tampons de l'anneau.
			if (mSemaphore) {
				dispatch_semaphore_t sem = (__bridge dispatch_semaphore_t)mSemaphore;
				for (uint32 i = 0; i < kImagesEnVol; ++i)
					dispatch_semaphore_wait(sem, dispatch_time(DISPATCH_TIME_NOW, (int64_t)NSEC_PER_SEC));
				for (uint32 i = 0; i < kImagesEnVol; ++i)
					dispatch_semaphore_signal(sem);
			}
			{
				NkTextureBackend empty{};
				NkTextureSetBackend(empty);
			}
			for (usize i = 0; i < gMtl2D.entries.Size(); ++i)
				Mtl2DDestroy((uint32)(i + 1));
			gMtl2D.entries.Clear();
			gMtl2D.device = nil;

			for (uint32 i = 0; i < kImagesEnVol; ++i) {
				if (mRing[i])
					CFBridgingRelease(mRing[i]);
				mRing[i] = nullptr;
			}
			for (uint32 i = 0; i < kModesDeFusion; ++i) {
				if (mPipelines[i])
					CFBridgingRelease(mPipelines[i]);
				mPipelines[i] = nullptr;
			}
			if (mDepthDisabled)
				CFBridgingRelease(mDepthDisabled);
			if (mTextureBlanche)
				CFBridgingRelease(mTextureBlanche);
			if (mWhiteSampler)
				CFBridgingRelease(mWhiteSampler);
			if (mSemaphore)
				CFBridgingRelease(mSemaphore);
			mDepthDisabled = mTextureBlanche = mWhiteSampler = mSemaphore = nullptr;
			mIsValid = false;
			NK_MTL2D_LOG("arret\n");
		}

		void NkMetalRenderer2D::Clear(const NkColor2D &col) {
			// La couleur arrive au contexte par NkRenderWindow::Clear (SetClearColor)
			// avant Begin ; on la repose pour qui appelle Clear seul.
			if (mCtx) {
				const math::NkColorF c = col.ToColorF();
				mCtx->SetClearColor(c.r, c.g, c.b, c.a);
			}
		}

		void NkMetalRenderer2D::BeginBackend() {
			mFrameOpen = false;
			if (!mIsValid || !mCtx)
				return;
			// Au plus kImagesEnVol images en vol : l'anneau de l'image N+3 n'est
			// reecrit qu'une fois l'image N rendue par le GPU.
			// Borne a une seconde : une image ouverte mais jamais presentee (Display
			// oublie) ne doit pas bloquer l'application pour toujours.
			dispatch_semaphore_t sem = (__bridge dispatch_semaphore_t)mSemaphore;
			dispatch_semaphore_wait(sem, dispatch_time(DISPATCH_TIME_NOW, (int64_t)NSEC_PER_SEC));
			if (!mCtx->BeginFrame()) {
				dispatch_semaphore_signal(sem); // pas d'image : rien a attendre
				return;
			}
			mFrameOpen = true;
			mCase = (mCase + 1) % kImagesEnVol;
			mOffset = 0;

			NkMetalContextData *d = NkNativeContext::Metal(mCtx);
			id<MTLRenderCommandEncoder> enc = (__bridge id<MTLRenderCommandEncoder>)d->currentEncoder;
			[enc setDepthStencilState:(__bridge id<MTLDepthStencilState>)mDepthDisabled];
			[enc setCullMode:MTLCullModeNone];
		}

		void NkMetalRenderer2D::EndBackend() {
			if (!mFrameOpen)
				return;
			NkMetalContextData *d = NkNativeContext::Metal(mCtx);
			id<MTLCommandBuffer> cmdb = (__bridge id<MTLCommandBuffer>)d->commandBuffer;
			dispatch_semaphore_t sem = (__bridge dispatch_semaphore_t)mSemaphore;
			[cmdb addCompletedHandler:^(id<MTLCommandBuffer>) {
			  dispatch_semaphore_signal(sem);
			}];
			mCtx->EndFrame();
			mFrameOpen = false;
		}

		bool NkMetalRenderer2D::EnsureCapacity(uint64 bytes) {
			id<MTLBuffer> buf = (__bridge id<MTLBuffer>)mRing[mCase];
			const uint64 required = mOffset + bytes;
			if (buf && buf.length >= required)
				return true;
			// Trop petit : un tampon plus grand POUR LA SUITE de cette image. Les
			// commandes deja encodees retiennent l'ancien (Metal retient les
			// ressources d'un command buffer) : le relacher ici est sans danger.
			uint64 size = buf ? (uint64)buf.length * 2u : (uint64)(8u << 20);
			while (size < bytes)
				size *= 2u;
			id<MTLBuffer> created =
				[gMtl2D.device newBufferWithLength:(NSUInteger)size
										   options:MTLResourceStorageModeShared | MTLResourceCPUCacheModeWriteCombined];
			if (!created)
				return false;
			if (mRing[mCase])
				CFBridgingRelease(mRing[mCase]);
			mRing[mCase] = (void *)CFBridgingRetain(created);
			mOffset = 0;
			return true;
		}

		void NkMetalRenderer2D::SubmitBatches(const NkBatchGroup *groups, uint32 groupCount, const NkVertex2D *verts,
											  uint32 vCount, const uint32 *idx, uint32 iCount) {
			if (!mIsValid || !mFrameOpen || !vCount || !iCount)
				return;
			NkMetalContextData *d = NkNativeContext::Metal(mCtx);
			id<MTLRenderCommandEncoder> enc = (__bridge id<MTLRenderCommandEncoder>)d->currentEncoder;
			if (!enc)
				return;

			// Sommets puis indices, chacun aligne sur 256 octets.
			auto aligner = [](uint64 v) {
				// Arrondi au multiple de 256 supérieur.
				return (v + 255u) & ~(uint64)255u;
			};
			const uint64 vertexBytes = (uint64)vCount * sizeof(NkVertex2D);
			const uint64 indexBytes = (uint64)iCount * sizeof(uint32);
			mOffset = aligner(mOffset);
			if (!EnsureCapacity(aligner(vertexBytes) + indexBytes + 256u))
				return;
			id<MTLBuffer> buf = (__bridge id<MTLBuffer>)mRing[mCase];
			const uint64 decV = aligner(mOffset);
			const uint64 decI = aligner(decV + vertexBytes);
			memcpy((uint8 *)buf.contents + decV, verts, (size_t)vertexBytes);
			memcpy((uint8 *)buf.contents + decI, idx, (size_t)indexBytes);
			mOffset = decI + indexBytes;

			[enc setVertexBuffer:buf offset:(NSUInteger)decV atIndex:0];
			[enc setVertexBytes:mProj length:sizeof(mProj) atIndex:1];

			// Viewport (pixels, origine haut-gauche) et scissor : Metal ARRETE le
			// processus sur un scissor qui deborde de la cible -- on rogne a la
			// taille de la surface.
			const int32 targetW = (int32)(d->width > 0 ? d->width : (uint32)mViewport.width);
			const int32 targetH = (int32)(d->height > 0 ? d->height : (uint32)mViewport.height);
			MTLViewport vp{(double)mViewport.left,
						   (double)mViewport.top,
						   (double)mViewport.width,
						   (double)mViewport.height,
						   0.0,
						   1.0};
			[enc setViewport:vp];
			NkRect2i sc = mScissorEnabled ? mScissor : mViewport;
			int32 x0 = sc.x < 0 ? 0 : sc.x, y0 = sc.y < 0 ? 0 : sc.y;
			int32 x1 = sc.x + sc.width, y1 = sc.y + sc.height;
			if (x1 > targetW)
				x1 = targetW;
			if (y1 > targetH)
				y1 = targetH;
			if (x1 <= x0 || y1 <= y0)
				return; // tout est rogne : rien a dessiner
			MTLScissorRect rs{(NSUInteger)x0, (NSUInteger)y0, (NSUInteger)(x1 - x0), (NSUInteger)(y1 - y0)};
			[enc setScissorRect:rs];

			int32 lastPipeline = -1;
			for (uint32 g = 0; g < groupCount; ++g) {
				const NkBatchGroup &grp = groups[g];
				if (grp.indexCount == 0)
					continue;
				int32 p = (int32)grp.blendMode;
				if (p < 0 || p >= (int32)kModesDeFusion)
					p = 0; // mode inconnu : alpha, comme les autres dorsaux
				if (p != lastPipeline) {
					[enc setRenderPipelineState:(__bridge id<MTLRenderPipelineState>)mPipelines[p]];
					lastPipeline = p;
				}
				id<MTLTexture> tex = (__bridge id<MTLTexture>)mTextureBlanche;
				id<MTLSamplerState> smp = (__bridge id<MTLSamplerState>)mWhiteSampler;
				if (grp.texture) {
					if (NkMetal2DTexture *e = NkMtl2DEntry(grp.texture->GetGPUId())) {
						if (e->tex)
							tex = (__bridge id<MTLTexture>)e->tex;
						if (e->sampler)
							smp = (__bridge id<MTLSamplerState>)e->sampler;
					}
				}
				[enc setFragmentTexture:tex atIndex:0];
				[enc setFragmentSamplerState:smp atIndex:0];
				[enc drawIndexedPrimitives:MTLPrimitiveTypeTriangle
								indexCount:grp.indexCount
								 indexType:MTLIndexTypeUInt32
							   indexBuffer:buf
						 indexBufferOffset:(NSUInteger)(decI + (uint64)grp.indexStart * sizeof(uint32))];
			}
		}

		void NkMetalRenderer2D::UploadProjection(const float32 proj[16]) {
			memcpy(mProj, proj, sizeof(mProj));
		}

		void NkMetalRenderer2D::ApplyScissor(bool enabled, const NkRect2i &rect) {
			mScissorEnabled = enabled;
			mScissor = rect;
		}

	} // namespace renderer
} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS || NKENTSEU_PLATFORM_IOS
