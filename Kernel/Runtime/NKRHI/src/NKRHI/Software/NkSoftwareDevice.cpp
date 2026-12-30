// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkRHI_Device_SW.cpp — Software Rasterizer
// =============================================================================
#include "NkSoftwareDevice.h"
#include "NkSoftwareCommandBuffer.h"
#include "NKRHI/Core/NkGpuPolicy.h"
#include "NKLogger/NkLog.h"
#include "NKCore/NkTraits.h"
#include "NKMemory/NkAllocator.h"
#include "NkSWFastPath.h"
#include "Trace/NkSWRayTrace.h" // v4 Phase 4 : ray-tracing CPU (BPR, fondation)
// v5 Phase A : VM bytecode NkSL (exécute les vrais shaders sur software)
#include "NKSL/NKSL.h"
#include "NKRHI/SL/NkSLIntegration.h"
#include "NKSL/VM/NkSLVM.h"
#include "NKSL/VM/NkSLByteCodeIO.h"
#include <cstdlib> // getenv

// #include "NKRHI/Core/NkSkSL.h"

#include <cstring>
#include <cmath>
#include <algorithm>
#include <cassert>

#if defined(NKENTSEU_PLATFORM_HARMONYOS)
#include <sys/mman.h> // mmap/munmap du BufferHandle natif (présentation logicielle)
#include <unistd.h>
#endif

#define NK_SW_LOG(...) logger_src.Infof("[NkRHI_SW] " __VA_ARGS__)

namespace nkentseu {

#include "NKRHI/Software/NkSoftwareDeviceRasterizer.inl" // textures logicielles, rastériseur

	// =============================================================================
	// NkSoftwareDevice
	// =============================================================================
	NkSoftwareDevice::~NkSoftwareDevice() {
		if (mIsValid)
			Shutdown();
	}

	bool NkSoftwareDevice::Initialize(const NkDeviceInitInfo &init) {
		InitNativePresenter(init.surface);

		mInit = init;
		NkGpuPolicy::ApplyPreContext(mInit.context);

		const NkSoftwareDesc &swCfg = mInit.context.software;
		mWidth = NkDeviceInitWidth(init);
		mHeight = NkDeviceInitHeight(init);
		if (mWidth == 0)
			mData.width = mWidth = 512;
		if (mHeight == 0)
			mData.height = mHeight = 512;
		mUseSse = swCfg.useSSE;
		mThreadCount =
			swCfg.threadCount > 0 ? swCfg.threadCount : math::NkMax(1u, (uint32)std::thread::hardware_concurrency());
		if (!swCfg.threading) {
			mThreadCount = 1;
		}

		// v4 Phase 2 : SSAA opt-in (NK_SW_SSAA=1..4, défaut 1 = off)
		{
			const char *e = std::getenv("NK_SW_SSAA");
			uint32 s = e ? (uint32)std::atoi(e) : 1u;
			mSSAA = s < 1u ? 1u : (s > 4u ? 4u : s);
		}

		// v4 Phase 4 : mode BPR ray-tracing live (NK_SW_RT=1) — chaque Present ray-trace.
		{
			const char *e = std::getenv("NK_SW_RT");
			mRtMode = (e && e[0] == '1');
		}
		// Resolution scale du RT : rendu à 1/scale puis upscale (défaut 4 ; plus grand = plus fluide).
		{
			const char *e = std::getenv("NK_SW_RT_SCALE");
			uint32 s = e ? (uint32)std::atoi(e) : 4u;
			mRtScale = s < 1u ? 1u : (s > 16u ? 16u : s);
		}

		// Garde-fou : signaler un toggle debug qui plombe la perf (piège NK_SW_NOMT).
		if (const char *e = std::getenv("NK_SW_NOMT"))
			if (e[0] == '1')
				NK_SW_LOG("ATTENTION: NK_SW_NOMT=1 actif -> rendu MONO-THREAD force (debug). Retire la variable pour "
						  "la perf.\n");

		CreateSwapchainObjects();

		mCaps.computeShaders = NkDeviceInitComputeEnabledForApi(mInit, NkGraphicsApi::NK_GraphicsApi_Software);
		mCaps.drawIndirect = false;
		mCaps.multiViewport = false;
		mCaps.independentBlend = true;
		mCaps.maxTextureDim2D = 4096;
		mCaps.maxColorAttachments = 1;
		mCaps.maxVertexAttributes = 16;
		mCaps.maxPushConstantBytes = 256;

		mIsValid = true;
		// swfast::GetThreadPool().Init(mThreadCount);
		NK_SW_LOG("Initialisé (%u×%u, %u threads, SSE=%s)\n", mWidth, mHeight, mThreadCount, mUseSse ? "on" : "off");

		// v4 Phase 4 : self-test ray-tracing (NK_SW_RT_TEST=1) → Build/Captures/rt_selftest.ppm
		if (const char *e = std::getenv("NK_SW_RT_TEST")) {
			if (e[0] == '1') {
				swtrace::SelfTest("Build/Captures/rt_selftest.ppm");
				NK_SW_LOG("Ray-trace self-test ecrit: Build/Captures/rt_selftest.ppm\n");
			}
		}
		return true;
	}

	void NkSoftwareDevice::CreateSwapchainObjects() {
		// v4 Phase 2 : le swapchain est rendu à la résolution SSAA (hiW×hiH),
		// puis résolu (downsample) vers mResolveBuf (taille fenêtre) au Present.
		const uint32 hiW = mWidth * mSSAA;
		const uint32 hiH = mHeight * mSSAA;

		// Color backbuffer
		NkTextureDesc cd;
		cd.format = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
		cd.width = hiW;
		cd.height = hiH;
		cd.bindFlags = NkBindFlags::NK_BindFlags_Render_Target | NkBindFlags::NK_BindFlags_Shader_Resource;
		cd.debugName = "SW_Backbuffer";
		auto colorH = CreateTexture(cd);

		// Depth buffer
		NkTextureDesc dd;
		dd.format = NkGPUFormat::NK_GPUFormat_D32_Float;
		dd.width = hiW;
		dd.height = hiH;
		dd.bindFlags = NkBindFlags::NK_BindFlags_Depth_Stencil;
		dd.debugName = "SW_Depthbuffer";
		auto depthH = CreateTexture(dd);

		NkRenderPassDesc rpd;
		rpd.AddColor(NkAttachmentDesc::Color(NkGPUFormat::NK_GPUFormat_RGBA8_Unorm))
			.SetDepth(NkAttachmentDesc::Depth());
		mSwapchainRP = CreateRenderPass(rpd);

		NkFramebufferDesc fbd;
		fbd.renderPass = mSwapchainRP;
		fbd.colorAttachments.PushBack(colorH);
		fbd.depthAttachment = depthH;
		fbd.width = hiW;
		fbd.height = hiH;
		mSwapchainFB = CreateFramebuffer(fbd);

		// Buffer de résolution taille-fenêtre (uniquement si SSAA actif)
		if (mSSAA > 1)
			mResolveBuf.Assign((uint8)0, (NkVector<uint8>::SizeType)(mWidth * mHeight * 4u));
	}

	void NkSoftwareDevice::Shutdown() {
		// swfast::GetThreadPool().Shutdown();
		mBuffers.Clear();
		mTextures.Clear();
		mSamplers.Clear();
		mShaders.Clear();
		mPipelines.Clear();
		mRenderPasses.Clear();
		mFramebuffers.Clear();
		mDescLayouts.Clear();
		mDescSets.Clear();
		ShutdownNativePresenter();
		mIsValid = false;
		NK_SW_LOG("Shutdown\n");
	}

	// =============================================================================
	// Buffers
	// =============================================================================
	NkBufferHandle NkSoftwareDevice::CreateBuffer(const NkBufferDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		NkSWBuffer b;
		b.desc = desc;
		b.data.Resize((size_t)desc.sizeBytes, 0);
		if (desc.initialData)
			memcpy(b.data.Data(), desc.initialData, (size_t)desc.sizeBytes);
		uint64 hid = NextId();
		mBuffers[hid] = traits::NkMove(b);
		NkBufferHandle h;
		h.id = hid;
		return h;
	}

	void NkSoftwareDevice::DestroyBuffer(NkBufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mBuffers.Erase(h.id);
		h.id = 0;
	}

	bool NkSoftwareDevice::WriteBuffer(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		auto *it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		if (off + sz > it->data.Size())
			return false;
		memcpy(it->data.Data() + off, data, (size_t)sz);
		return true;
	}

	bool NkSoftwareDevice::WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		return WriteBuffer(buf, data, sz, off);
	}

	bool NkSoftwareDevice::ReadBuffer(NkBufferHandle buf, void *out, uint64 sz, uint64 off) {
		auto *it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		memcpy(out, it->data.Data() + off, (size_t)sz);
		return true;
	}

	NkMappedMemory NkSoftwareDevice::MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) {
		auto *it = mBuffers.Find(buf.id);
		if (!it)
			return {};
		uint64 mapSz = sz > 0 ? sz : it->desc.sizeBytes - off;
		it->mapped = true;
		return {it->data.Data() + off, mapSz};
	}

	void NkSoftwareDevice::UnmapBuffer(NkBufferHandle buf) {
		auto *it = mBuffers.Find(buf.id);
		if (it)
			it->mapped = false;
	}

	// =============================================================================
	// Textures
	// =============================================================================
	NkTextureHandle NkSoftwareDevice::CreateTexture(const NkTextureDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		NkSWTexture t;
		t.desc = desc;
		t.isRenderTarget = NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target) ||
						   NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Depth_Stencil);

		// Render target couleur HDR (RGBA16F=8 o/px) : on la stocke en **RGBA32F** (16 o/px, float
		// linéaire, ordre RGBA). Le rasterizer écrit alors ses valeurs SANS clamp [0,1] (chemin
		// `colorFloat`) → le tonemap lit le VRAI HDR (rolloff des hautes lumières, traînées des
		// point lights), au lieu de l'ancien remap RGBA8 qui écrasait tout à [0,1]. Le stride de
		// ligne est désormais W*colorBpp (plus de W*4 hardcodé). Les RT ≤4 o/px restent RGBA8/BGRA.
		const bool isColorRT = NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target) &&
							   !NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Depth_Stencil);
		if (isColorRT && NkFormatBytesPerPixel(desc.format) > 4u)
			t.desc.format = NkGPUFormat::NK_GPUFormat_RGBA32_Float;

		// 🔴 Le rasteriseur logiciel ne sait pas ECHANTILLONNER un bloc compresse
		// (il lit un pixel a une adresse, il ne decode pas BC1). Sans ce refus,
		// `Bpp()` rendrait 0 et la texture serait allouee VIDE : aucune erreur,
		// un rendu noir. Un refus dit vaut mieux qu'un zero silencieux.
		if (NkFormatIsBlockCompressed(t.desc.format)) {
			logger.Warnf("[NkRHI_SW] format par blocs non supporte par le dorsal logiciel : texture refusee "
						 "(utiliser un dorsal materiel)\n");
			return {};
		}
		uint32 bpp = NkFormatBytesPerPixel(t.desc.format);
		// FIX heap-overflow (NKRenderer sur software) : le rasterizer et les clears écrivent
		// toujours 4 octets/pixel. Un format inconnu (NkFormatBytesPerPixel → 0) donnait une
		// allocation de 0 octet, et une render target < 4 o/pixel (R8/RG8) était sous-allouée →
		// écriture au-delà → corruption du heap (nœuds de map) → crash aléatoire dans Find.
		uint32 allocBpp = (bpp == 0u) ? 4u : bpp;
		if (t.isRenderTarget && allocBpp < 4u)
			allocBpp = 4u;
		// Cubemaps (6 faces), arrays (cascades CSM), 3D : allouer toutes les couches.
		const uint32 layers = math::NkMax(1u, desc.arrayLayers) * math::NkMax(1u, desc.depth);

		uint32 mipCount =
			desc.mipLevels == 0
				? (uint32)(math::NkFloor(math::NkLog2(static_cast<float32>(math::NkMax(desc.width, desc.height)))) +
						   1.0f)
				: desc.mipLevels;

		uint32 w = desc.width, hgt = desc.height;
		for (uint32 m = 0; m < mipCount; m++) {
			const uint32 texels = math::NkMax(1u, w) * math::NkMax(1u, hgt) * layers;
			uint32 sz = texels * allocBpp;
			uint8 value = (uint8)(desc.format == NkGPUFormat::NK_GPUFormat_D32_Float ? 0x3F : 0);
			t.mips.EmplaceBack(sz, value);
			// Init depth à 1.0 (toutes les couches)
			if (desc.format == NkGPUFormat::NK_GPUFormat_D32_Float) {
				float32 one = 1.0f;
				for (uint32 i = 0; i < texels; i++)
					memcpy(t.mips[m].Data() + i * 4, &one, 4);
			}
			w >>= 1;
			hgt >>= 1;
		}

		if (desc.initialData) {
			uint32 rp = desc.rowPitch > 0 ? desc.rowPitch : desc.width * bpp;
			uint32 dataSz = math::NkMin((uint32)t.mips[0].Size(), rp * desc.height);
			memcpy(t.mips[0].Data(), desc.initialData, dataSz);
		}

		uint64 hid = NextId();
		mTextures[hid] = traits::NkMove(t);
		NkTextureHandle textureHandle;
		textureHandle.id = hid;
		return textureHandle;
	}

	void NkSoftwareDevice::DestroyTexture(NkTextureHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mTextures.Erase(h.id);
		h.id = 0;
	}

	bool NkSoftwareDevice::WriteTexture(NkTextureHandle t, const void *p, uint32 rp) {
		auto *it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &tex = *it;
		uint32 bpp = tex.Bpp();
		uint32 stride = rp > 0 ? rp : tex.Width() * bpp;
		for (uint32 y = 0; y < tex.Height(); y++)
			memcpy(tex.mips[0].Data() + y * tex.Width() * bpp, (const uint8 *)p + y * stride, tex.Width() * bpp);
		return true;
	}

	bool NkSoftwareDevice::WriteTextureRegion(NkTextureHandle t, const void *pixels, uint32 x, uint32 y, uint32 /*z*/,
											  uint32 w, uint32 h, uint32 /*d2*/, uint32 mip, uint32 /*layer*/,
											  uint32 rowPitch) {
		auto *it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &tex = *it;
		if (mip >= tex.mips.Size())
			return false;
		uint32 bpp = tex.Bpp();
		uint32 stride = rowPitch > 0 ? rowPitch : w * bpp;
		for (uint32 row = 0; row < h; row++) {
			uint32 dstY = y + row;
			if (dstY >= tex.Height(mip))
				break;
			memcpy(tex.mips[mip].Data() + (dstY * tex.Width(mip) + x) * bpp, (const uint8 *)pixels + row * stride,
				   math::NkMin(w * bpp, (tex.Width(mip) - x) * bpp));
		}
		return true;
	}

	bool NkSoftwareDevice::GenerateMipmaps(NkTextureHandle t, NkFilter f) {
		auto *it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &tex = *it;
		for (uint32 m = 1; m < (uint32)tex.mips.Size(); m++) {
			uint32 sw = tex.Width(m - 1), sh = tex.Height(m - 1);
			uint32 dw = tex.Width(m), dh = tex.Height(m);
			for (uint32 y = 0; y < dh; y++)
				for (uint32 x = 0; x < dw; x++) {
					NkSWColor c = tex.Sample((x + .5f) / dw, (y + .5f) / dh, m - 1);
					tex.Write(x, y, c, m);
				}
		}
		return true;
	}

	// =============================================================================
	// Samplers
	// =============================================================================
	NkSamplerHandle NkSoftwareDevice::CreateSampler(const NkSamplerDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mSamplers[hid] = {d};
		NkSamplerHandle h;
		h.id = hid;
		return h;
	}

	void NkSoftwareDevice::DestroySampler(NkSamplerHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mSamplers.Erase(h.id);
		h.id = 0;
	}

#include "NKRHI/Software/NkSoftwareDeviceShaders.inl"   // shaders (fonctions CPU, NKSL vers la machine virtuelle)
#include "NKRHI/Software/NkSoftwareDevicePipelines.inl" // pipelines, passes, framebuffers, descripteurs, tampons de commandes
#include "NKRHI/Software/NkSoftwareDeviceSubmit.inl"    // soumission, présentation, résolution SSAA, barrières, image
#include "NKRHI/Software/NkSoftwareDevicePresenter.inl" // accesseurs, présentation native par plateforme

} // namespace nkentseu
