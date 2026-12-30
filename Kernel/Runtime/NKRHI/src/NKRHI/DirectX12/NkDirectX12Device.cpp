// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkRHI_Device_DX12.cpp — Backend DirectX 12
// =============================================================================
#ifdef NK_RHI_DX12_ENABLED
#include "NkDirectX12Device.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NkDirectX12CommandBuffer.h"
#include "NKRHI/Core/NkGpuPolicy.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKLogger/NkLog.h"
#include "NKRHI/Core/NkOrphanBindings.h" // (02/12/2026)
#include "NKMemory/NkAllocator.h"
#include "NKSL/ShaderConvert/NkShaderConvert.h" // NkShaderCache : cache du DXIL/DXBC compilé
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <algorithm>
#include <cmath>
#include <d3d12sdklayers.h>
// DXC (vrai compilateur DX12 : HLSL SM6 -> DXIL). Disponible si le SDK Vulkan/
// Windows fournit dxc/dxcapi.h. Chargé dynamiquement (pas de lien dxcompiler.lib).
#if defined(__has_include)
#if __has_include(<dxc/dxcapi.h>)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wignored-attributes"
#pragma clang diagnostic ignored "-Wunknown-attributes"
// (08/10/2026) Le dxcapi.h du SDK Vulkan emploie l'annotation SAL `_Maybenull_` sans
// inclure <sal.h>. Les en-tetes de msys64 la definissent par ailleurs ; ceux de
// llvm-mingw (le compilateur que NKCode embarque) non : « unknown type name
// '_Maybenull_' ». Vide, comme partout hors de MSVC.
#ifndef _Maybenull_
#define _Maybenull_
#endif
#include <dxc/dxcapi.h>
#pragma clang diagnostic pop
#define NK_HAS_DXC 1
#endif
#endif

#define NK_DX12_LOG(...) logger_src.Infof("[NkRHI_DX12] " __VA_ARGS__)
// 🔴 UNE ERREUR SE JOURNALISE AU NIVEAU ERREUR. Jusqu'au 2026-09-07 cette
// macro appelait `Infof` : le `[ERR]` n'etait que du TEXTE dans le message,
// invisible a tout filtre de niveau. Mesure ce jour-la : les CINQ dorsaux du
// RHI faisaient pareil, pour 126 sites d'erreur au total, aucun au bon
// niveau. C'est ainsi qu'un shader refuse par le pilote a pu vivre invisible
// assez longtemps pour que Rodolf regle un parametre mort.
#define NK_DX12_ERR(...) logger_src.Errorf("[NkRHI_DX12][ERR] " __VA_ARGS__)
#define NK_DX12_CHECK(hr, msg)                                                                                         \
	do {                                                                                                               \
		if (FAILED(hr)) {                                                                                              \
			NK_DX12_ERR(msg " (hr=0x%X)\n", (unsigned)(hr));                                                           \
		}                                                                                                              \
	} while (0)

namespace nkentseu {

	namespace {
		// ── DX12 InfoQueue routage NkLog ─────────────────────────────────────────
		static void LogDX12Message(D3D12_MESSAGE_CATEGORY cat, D3D12_MESSAGE_SEVERITY sev, D3D12_MESSAGE_ID id,
								   const char *msg) {
			if (!msg)
				return;
			// Ceinture (le vrai fix = valeurs de clear optimisées matchées dans CreateTexture) :
			// on supprime le warning #820 "clear values do not match" pour ne JAMAIS flooder le
			// log (17k+ lignes/16s tuaient les FPS via le sink fichier) s'il subsiste un cas résiduel.
			if (id == D3D12_MESSAGE_ID_CLEARRENDERTARGETVIEW_MISMATCHINGCLEARVALUE ||
				id == D3D12_MESSAGE_ID_CLEARDEPTHSTENCILVIEW_MISMATCHINGCLEARVALUE)
				return;
			switch (sev) {
				case D3D12_MESSAGE_SEVERITY_CORRUPTION:
				case D3D12_MESSAGE_SEVERITY_ERROR:
					logger.Errorf("[NkRHI_DX12][%d/%d] %s", (int)cat, (int)id, msg);
					break;
				case D3D12_MESSAGE_SEVERITY_WARNING:
					logger.Warnf("[NkRHI_DX12][%d/%d] %s", (int)cat, (int)id, msg);
					break;
				case D3D12_MESSAGE_SEVERITY_INFO:
					logger.Debugf("[NkRHI_DX12][%d/%d] %s", (int)cat, (int)id, msg);
					break;
				default:
					logger.Tracef("[NkRHI_DX12][%d/%d] %s", (int)cat, (int)id, msg);
					break;
			}
		}

		static void __stdcall DX12MessageCallback(D3D12_MESSAGE_CATEGORY cat, D3D12_MESSAGE_SEVERITY sev,
												  D3D12_MESSAGE_ID id, LPCSTR pDescription, void * /*pContext*/) {
			LogDX12Message(cat, sev, id, pDescription);
		}

		// Fallback polling pour ID3D12InfoQueue (sans InfoQueue1). Appele dans EndFrame.
		static void DrainDX12InfoQueue(ID3D12InfoQueue *q) {
			if (!q)
				return;
			const UINT64 count = q->GetNumStoredMessagesAllowedByRetrievalFilter();
			for (UINT64 i = 0; i < count; ++i) {
				SIZE_T size = 0;
				q->GetMessage(i, nullptr, &size);
				if (size == 0)
					continue;
				NkVector<uint8> buf;
				buf.Resize(static_cast<uint32>(size));
				D3D12_MESSAGE *msg = reinterpret_cast<D3D12_MESSAGE *>(buf.Data());
				if (FAILED(q->GetMessage(i, msg, &size)))
					continue;
				LogDX12Message(msg->Category, msg->Severity, msg->ID, msg->pDescription);
			}
			q->ClearStoredMessages();
		}
	} // namespace

	// =============================================================================
	NkDirectX12Device::~NkDirectX12Device() {
		if (mIsValid)
			Shutdown();
	}

	// =============================================================================
#ifdef NK_HAS_DXC
	namespace {
		bool NkDxcAvailable(); // defini plus bas, avec NkDxcCompileHLSL
	}
#endif

	bool NkDirectX12Device::Initialize(const NkDeviceInitInfo &init) {
#ifdef NK_HAS_DXC
		// (02/12/2026) LE REFUS TOT ET PROPRE : sans la DXC verifiee a cote de l'executable, DX12 ne demarre pas
		// (le message DXC INTROUVABLE dit quoi faire). Avant : chaque nuanceur tentait FXC, qui refuse le PBR (X4510),
		// et l'echec venait 4 minutes plus tard (banc temps-reel-realiste-21_mesures/outils/dx12_refus.sh).
		// NK_DISABLE_DXC (outil de banc : FXC voulu) garde l'ancien chemin. Rien n'est encore cree ici : rien a
		// liberer.
		{
			char cut[4];
			const bool fxcWanted = GetEnvironmentVariableA("NK_DISABLE_DXC", cut, (DWORD)sizeof(cut)) > 0;
			if (!fxcWanted && !NkDxcAvailable()) {
				NK_DX12_ERR("le device DX12 REFUSE de demarrer : DXC introuvable (voir DXC INTROUVABLE ci-dessus).\n");
				return false;
			}
		}
#endif
		mInit = init;
		NkGpuPolicy::ApplyPreContext(mInit.context);

		const NkDirectX12Desc &dxCfg = mInit.context.dx12;
		const NkGpuSelectionDesc &gpuCfg = mInit.context.gpu;
		mVsync = dxCfg.vsync;
		mAllowTearing = dxCfg.allowTearing;
		mEnableComputeQueue = dxCfg.enableComputeQueue;
		mSwapchainBufferCount = math::NkMax(2u, math::NkMin<uint32>(dxCfg.swapchainBuffers, MAX_FRAMES));
		mRtvHeapCapacity = math::NkMax(8u, dxCfg.rtvHeapSize);
		mDsvHeapCapacity = math::NkMax(8u, dxCfg.dsvHeapSize);
		mSrvHeapCapacity = math::NkMax(64u, dxCfg.srvHeapSize);
		mSamplerHeapCapacity = math::NkMax(8u, dxCfg.samplerHeapSize);

		mHwnd = nullptr;
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		mHwnd = init.surface.hwnd;
#endif
		// Headless / compute-only : pas de HWND -> device SANS swapchain. Le device
		// DX12 (+ queues, heaps) n'exige pas de fenêtre ; seul le swapchain en a besoin.
		// Permet à NKAI (NKTensor) d'utiliser le GPU sans ouvrir de fenêtre.
		const bool headless = (mHwnd == nullptr);
		if (headless) {
			NK_DX12_LOG("Mode headless (pas de HWND) : compute/offscreen sans swapchain\n");
		}

		mWidth = NkDeviceInitWidth(init);
		mHeight = NkDeviceInitHeight(init);
		if (mWidth == 0)
			mWidth = 1280;
		if (mHeight == 0)
			mHeight = 720;

		UINT factoryFlags = 0;
#ifdef _DEBUG
		// Build Debug : debug layer DX12 actif par defaut (no-op si la feature Windows
		// « Graphics Tools » est absente — D3D12GetDebugInterface echoue gracieusement).
		const bool wantDebug = true;
#else
		const bool wantDebug = dxCfg.debugDevice || getenv("NK_DX12_DEBUG") != nullptr;
#endif
		if (wantDebug) {
			ComPtr<ID3D12Debug> debug;
			if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) {
				debug->EnableDebugLayer();
				factoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
				// GPU-Based Validation : config OU override par env NK_DX12_GBV (diag hazards de
				// barrier en LIVE — détecte les lectures de ressource dans un mauvais état que la
				// sérialisation de RenderDoc masque). Désactivé par défaut (coût GPU important).
				const bool wantGBV = dxCfg.gpuValidation || (getenv("NK_DX12_GBV") != nullptr);
				if (wantGBV) {
					ComPtr<ID3D12Debug1> debug1;
					if (SUCCEEDED(debug.As(&debug1))) {
						debug1->SetEnableGPUBasedValidation(TRUE);
						NK_DX12_LOG("GPU-Based Validation ACTIVE (NK_DX12_GBV)\n");
					}
				}
			}
		}
		// DRED (Device Removed Extended Data) : capture les auto-breadcrumbs GPU + page faults.
		// Sur un device removed (hang), on saura QUELLE opération GPU a hangé (diag resize DX12).
		{
			ComPtr<ID3D12DeviceRemovedExtendedDataSettings> dred;
			if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&dred)))) {
				dred->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
				dred->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
				NK_DX12_LOG("DRED activé (auto-breadcrumbs + page-fault)\n");
			}
		}

		NK_DX12_CHECK(CreateDXGIFactory2(factoryFlags, IID_PPV_ARGS(&mFactory)), "CreateDXGIFactory2");

		ComPtr<IDXGIAdapter1> adapter;
		int bestScore = -1000000;
		const uint32 preferredAdapterIndex =
			(dxCfg.preferredAdapter != UINT32_MAX)
				? dxCfg.preferredAdapter
				: ((gpuCfg.adapterIndex >= 0) ? static_cast<uint32>(gpuCfg.adapterIndex) : UINT32_MAX);
		for (UINT i = 0;; ++i) {
			ComPtr<IDXGIAdapter1> cand;
			if (mFactory->EnumAdapters1(i, &cand) == DXGI_ERROR_NOT_FOUND) {
				break;
			}
			DXGI_ADAPTER_DESC1 desc{};
			cand->GetDesc1(&desc);
			const bool isSoftware = (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
			if (isSoftware && !gpuCfg.allowSoftwareAdapter) {
				continue;
			}
			if (gpuCfg.vendorPreference != NkGpuVendor::NK_GpuVendor_Any &&
				!NkGpuPolicy::MatchesVendorPciId(static_cast<uint32>(desc.VendorId), gpuCfg.vendorPreference)) {
				continue;
			}
			if (SUCCEEDED(D3D12CreateDevice(cand.Get(), D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), nullptr))) {
				if (preferredAdapterIndex != UINT32_MAX && i == preferredAdapterIndex) {
					adapter = cand;
					break;
				}
				int score = static_cast<int>(desc.DedicatedVideoMemory >> 20);
				if (gpuCfg.preference == NkGpuPreference::NK_GpuPreference_High_Performance) {
					score += isSoftware ? -10000 : 1000;
				} else if (gpuCfg.preference == NkGpuPreference::NK_GpuPreference_Low_Power) {
					score += isSoftware ? -10000 : 200;
				} else {
					score += isSoftware ? -10000 : 700;
				}
				if (score > bestScore) {
					bestScore = score;
					adapter = cand;
				}
			}
		}

		if (!adapter) {
			mFactory->EnumWarpAdapter(IID_PPV_ARGS(&adapter));
		}
		if (!adapter) {
			NK_DX12_ERR("Aucun adapter DX12 disponible\n");
			return false;
		}

		HRESULT hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&mDevice));
		if (FAILED(hr) || !mDevice) {
			NK_DX12_ERR("D3D12CreateDevice failed (hr=0x%X)\n", (unsigned)hr);
			return false;
		}

		// InfoQueue : route validation messages vers NkLog (debug device seulement).
		// Tente d'abord InfoQueue1 (Win10 2004+ / Agility SDK) pour callback live ;
		// sinon fallback sur InfoQueue + polling cote EndFrame.
		if (wantDebug) {
			if (SUCCEEDED(mDevice.As(&mInfoQueue1)) && mInfoQueue1) {
				if (SUCCEEDED(mInfoQueue1->RegisterMessageCallback(
						DX12MessageCallback, D3D12_MESSAGE_CALLBACK_FLAG_NONE, nullptr, &mInfoQueueCookie))) {
					NK_DX12_LOG("InfoQueue1 callback enregistre (validation -> NkLog)\n");
				} else {
					mInfoQueue1.Reset();
				}
			}
			if (!mInfoQueue1 && SUCCEEDED(mDevice.As(&mInfoQueue)) && mInfoQueue) {
				NK_DX12_LOG("InfoQueue polling actif (fallback, validation -> NkLog)\n");
			}
		}

		// Command queue graphique
		D3D12_COMMAND_QUEUE_DESC qd{};
		qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
		qd.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
		NK_DX12_CHECK(mDevice->CreateCommandQueue(&qd, IID_PPV_ARGS(&mGraphicsQueue)), "CreateCommandQueue (graphics)");

		// Command queue compute
		qd.Type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
		if (mEnableComputeQueue) {
			mDevice->CreateCommandQueue(&qd, IID_PPV_ARGS(&mComputeQueue));
		}

		BOOL tearingSupported = FALSE;
		if (mFactory) {
			mFactory->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &tearingSupported,
										  sizeof(tearingSupported));
		}
		mTearingSupported = tearingSupported == TRUE;

		// Frame data
		for (uint32 i = 0; i < MAX_FRAMES; i++) {
			NK_DX12_CHECK(
				mDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&mFrameData[i].allocator)),
				"CreateCommandAllocator");
			NK_DX12_CHECK(mDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&mFrameData[i].fence)),
						  "CreateFence (frame)");
			mFrameData[i].fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		}

		InitDescriptorHeaps();
		if (!headless)
			CreateSwapchain(mWidth, mHeight);
		QueryCaps();

		mIsValid = true;
		NK_DX12_LOG("Initialisé (%u×%u, %u frames)\n", mWidth, mHeight, MAX_FRAMES);
		return true;
	}

	// =============================================================================
	void NkDirectX12Device::InitDescriptorHeaps() {
		auto makeHeap = [&](NkDX12DescHeap &heap, D3D12_DESCRIPTOR_HEAP_TYPE type, UINT capacity, bool shaderVisible) {
			D3D12_DESCRIPTOR_HEAP_DESC d{};
			d.Type = type;
			d.NumDescriptors = capacity;
			d.Flags = shaderVisible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
			HRESULT hr = mDevice->CreateDescriptorHeap(&d, IID_PPV_ARGS(&heap.heap));
			if (FAILED(hr) || !heap.heap) {
				heap.capacity = 0;
				heap.allocated = 0;
				heap.incrementSize = 0;
				heap.cpuBase = {};
				heap.gpuBase = {};
				NK_DX12_ERR("CreateDescriptorHeap failed (type=%u, hr=0x%X)\n", (unsigned)type, (unsigned)hr);
				return;
			}
			heap.cpuBase = heap.heap->GetCPUDescriptorHandleForHeapStart();
			if (shaderVisible)
				heap.gpuBase = heap.heap->GetGPUDescriptorHandleForHeapStart();
			heap.incrementSize = mDevice->GetDescriptorHandleIncrementSize(type);
			heap.capacity = capacity;
			heap.allocated = 0;
		};
		makeHeap(mRtvHeap, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, mRtvHeapCapacity, false);
		makeHeap(mDsvHeap, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, mDsvHeapCapacity, false);
		// STAGING (CPU, non shader-visible) : descripteurs persistants, source des copies.
		makeHeap(mCbvSrvUavHeap, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, mSrvHeapCapacity, false);
		makeHeap(mSamplerHeap, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, mSamplerHeapCapacity, false);
		// RINGS shader-visible : destination par draw (ring linéaire, reset/frame). Le heap
		// sampler shader-visible est plafonné à 2048 par D3D12.
		// Capacité CBV/SRV/UAV ring portée 32768→65536 (2026-06-23) : le bloc par-draw passe de
		// 56 à 72 descripteurs (NUM_CBV 16→32). 65536/72 ≈ 910 draws/frame de marge (avant :
		// 32768/72 ≈ 455). Bien sous la limite matérielle (1M descripteurs CBV/SRV/UAV Tier 1).
		// (01/12/2026) 65536 -> 73728 : le bloc passe de 72 a 80 (NUM_SRV 40) ; 73728 / 80 = 921 dessins, la
		// marge d'avant (910) gardee. Avant : 65536.
		makeHeap(mCbvSrvUavRing, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 73728, true);
		makeHeap(mSamplerRing, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 2048, true);
		mCbvSrvUavRingHead = 0;
		mSamplerRingHead = 0;
		InitNullDescriptors(); // descripteurs défaut pour remplir les slots non bindés
	}

	// =============================================================================
	// Ring de descripteurs shader-visible (alloc contiguë par draw)
	// =============================================================================
	void NkDirectX12Device::ResetDescriptorRingForFrame(uint32 /*frameIdx*/) {
		// Présent sérialisé (cf. SubmitAndPresent) → GPU idle entre frames → reset à 0 sûr.
		mCbvSrvUavRingHead = 0;
		mSamplerRingHead = 0;
	}

	UINT NkDirectX12Device::AllocCbvSrvUavRing(UINT count) {
		if (mCbvSrvUavRing.capacity == 0)
			return UINT_MAX;
		if (mCbvSrvUavRingHead + count > mCbvSrvUavRing.capacity)
			return UINT_MAX; // débordement → skip
		UINT base = mCbvSrvUavRingHead;
		mCbvSrvUavRingHead += count;
		return base;
	}

	UINT NkDirectX12Device::AllocSamplerRing(UINT count) {
		if (mSamplerRing.capacity == 0)
			return UINT_MAX;
		if (mSamplerRingHead + count > mSamplerRing.capacity)
			return UINT_MAX;
		UINT base = mSamplerRingHead;
		mSamplerRingHead += count;
		return base;
	}

	void NkDirectX12Device::CopyCbvSrvUavToRing(UINT destRingIdx, UINT srcStagingIdx) {
		if (srcStagingIdx == UINT_MAX || destRingIdx == UINT_MAX)
			return;
		if (!mDevice || mCbvSrvUavRing.capacity == 0)
			return;
		mDevice->CopyDescriptorsSimple(1, mCbvSrvUavRing.CPUFrom(destRingIdx), mCbvSrvUavHeap.CPUFrom(srcStagingIdx),
									   D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	}

	void NkDirectX12Device::CopySamplerToRing(UINT destRingIdx, UINT srcStagingIdx) {
		if (srcStagingIdx == UINT_MAX || destRingIdx == UINT_MAX)
			return;
		if (!mDevice || mSamplerRing.capacity == 0)
			return;
		mDevice->CopyDescriptorsSimple(1, mSamplerRing.CPUFrom(destRingIdx), mSamplerHeap.CPUFrom(srcStagingIdx),
									   D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
	}

	void NkDirectX12Device::InitNullDescriptors() {
		if (!mDevice)
			return;
		// SRV NULL (lecture = 0, jamais de hang). Format/dimension obligatoires.
		{
			D3D12_SHADER_RESOURCE_VIEW_DESC d{};
			d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			d.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			d.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			d.Texture2D.MipLevels = 1;
			mNullSrvIdx = mCbvSrvUavHeap.allocated;
			mDevice->CreateShaderResourceView(nullptr, &d, mCbvSrvUavHeap.AllocCPU());
		}
		// UAV NULL.
		{
			D3D12_UNORDERED_ACCESS_VIEW_DESC d{};
			d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			d.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
			mNullUavIdx = mCbvSrvUavHeap.allocated;
			mDevice->CreateUnorderedAccessView(nullptr, nullptr, &d, mCbvSrvUavHeap.AllocCPU());
		}
		// CBV défaut : petit buffer dummy 256 o.
		{
			D3D12_HEAP_PROPERTIES hp{};
			hp.Type = D3D12_HEAP_TYPE_UPLOAD;
			D3D12_RESOURCE_DESC rd{};
			rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
			rd.Width = 256;
			rd.Height = 1;
			rd.DepthOrArraySize = 1;
			rd.MipLevels = 1;
			rd.Format = DXGI_FORMAT_UNKNOWN;
			rd.SampleDesc = {1, 0};
			rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
			if (SUCCEEDED(mDevice->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd,
														   D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
														   IID_PPV_ARGS(&mDummyCbvBuffer)))) {
				D3D12_CONSTANT_BUFFER_VIEW_DESC cd{};
				cd.BufferLocation = mDummyCbvBuffer->GetGPUVirtualAddress();
				cd.SizeInBytes = 256;
				mDefaultCbvIdx = mCbvSrvUavHeap.allocated;
				mDevice->CreateConstantBufferView(&cd, mCbvSrvUavHeap.AllocCPU());
			}
		}
		// Sampler défaut (linéaire, wrap).
		{
			D3D12_SAMPLER_DESC d{};
			d.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
			d.AddressU = d.AddressV = d.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			d.MaxLOD = D3D12_FLOAT32_MAX;
			mDefaultSamplerIdx = mSamplerHeap.allocated;
			mDevice->CreateSampler(&d, mSamplerHeap.AllocCPU());
		}
	}

	void NkDirectX12Device::FillRingBlockDefaults(UINT csuBase, UINT sampBase) {
		using namespace NkDX12RootLayout;
		if (csuBase != UINT_MAX) {
			for (UINT i = 0; i < NUM_CBV; ++i)
				CopyCbvSrvUavToRing(csuBase + OFF_CBV + i, mDefaultCbvIdx);
			for (UINT i = 0; i < NUM_SRV; ++i)
				CopyCbvSrvUavToRing(csuBase + OFF_SRV + i, mNullSrvIdx);
			for (UINT i = 0; i < NUM_UAV; ++i)
				CopyCbvSrvUavToRing(csuBase + OFF_UAV + i, mNullUavIdx);
		}
		if (sampBase != UINT_MAX)
			for (UINT i = 0; i < NUM_SAMP; ++i)
				CopySamplerToRing(sampBase + i, mDefaultSamplerIdx);
	}

	void NkDirectX12Device::LogDREDOutput() {
		if (!mDevice || mDredLogged)
			return;
		mDredLogged = true;
		ComPtr<ID3D12DeviceRemovedExtendedData> dred;
		if (FAILED(mDevice->QueryInterface(IID_PPV_ARGS(&dred)))) {
			NK_DX12_ERR("DRED: interface indisponible (pas de breadcrumbs)\n");
			return;
		}
		D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT bc{};
		if (SUCCEEDED(dred->GetAutoBreadcrumbsOutput(&bc))) {
			const D3D12_AUTO_BREADCRUMB_NODE *node = bc.pHeadAutoBreadcrumbNode;
			int n = 0;
			while (node && n < 8) {
				UINT last = node->pLastBreadcrumbValue ? *node->pLastBreadcrumbValue : 0;
				const char *cl = node->pCommandListDebugNameA ? node->pCommandListDebugNameA : "?";
				NK_DX12_ERR("DRED node[%d] cmdlist='%s' completed=%u/%u\n", n, cl, last, node->BreadcrumbCount);
				if (node->pCommandHistory && last < node->BreadcrumbCount)
					NK_DX12_ERR("DRED   -> op HUNG enum=%u (cf D3D12_AUTO_BREADCRUMB_OP)\n",
								(unsigned)node->pCommandHistory[last]);
				node = node->pNext;
				n++;
			}
			if (n == 0)
				NK_DX12_ERR("DRED: aucun breadcrumb node\n");
		}
		D3D12_DRED_PAGE_FAULT_OUTPUT pf{};
		if (SUCCEEDED(dred->GetPageFaultAllocationOutput(&pf))) {
			NK_DX12_ERR("DRED page-fault VA=0x%llX\n", (unsigned long long)pf.PageFaultVA);
			const D3D12_DRED_ALLOCATION_NODE *a = pf.pHeadRecentFreedAllocationNode;
			int n = 0;
			while (a && n < 8) {
				NK_DX12_ERR("DRED   freed-recent[%d] '%s' type=%u\n", n, a->ObjectNameA ? a->ObjectNameA : "?",
							(unsigned)a->AllocationType);
				a = a->pNext;
				n++;
			}
		}
	}

	// =============================================================================
	void NkDirectX12Device::CreateSwapchain(uint32 w, uint32 h) {
		DXGI_SWAP_CHAIN_DESC1 scd{};
		scd.Width = w;
		scd.Height = h;
		scd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		scd.SampleDesc = {1, 0};
		scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		scd.BufferCount = mSwapchainBufferCount;
		scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		scd.Flags = (mAllowTearing && mTearingSupported) ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;

		ComPtr<IDXGISwapChain1> sc1;
		NK_DX12_CHECK(mFactory->CreateSwapChainForHwnd(mGraphicsQueue.Get(), mHwnd, &scd, nullptr, nullptr, &sc1),
					  "CreateSwapChainForHwnd");
		// Si la création échoue (ex. device removed pendant un resize), sc1 est null :
		// NE PAS déréférencer (sc1.As planterait en SIGSEGV). On abandonne proprement.
		if (!sc1) {
			mSwapchain.Reset();
			return;
		}
		sc1.As(&mSwapchain);

		NkRenderPassDesc rpd;
		rpd.AddColor(NkAttachmentDesc::Color(NkGPUFormat::NK_GPUFormat_BGRA8_Unorm))
			.SetDepth(NkAttachmentDesc::Depth());
		mSwapchainRP = CreateRenderPass(rpd);

		NkTextureDesc dd = NkTextureDesc::DepthStencil(w, h);
		NkTextureHandle depthH = CreateTexture(dd);
		mDepthTexId = depthH.id;

		// Swapchain images → textures NkDX12
		for (uint32 i = 0; i < mSwapchainBufferCount; i++) {
			ComPtr<ID3D12Resource> buf;
			mSwapchain->GetBuffer(i, IID_PPV_ARGS(&buf));

			uint64 tid = NextId();
			NkDX12Texture t;
			t.resource = buf;
			t.isSwapchain = true;
			t.format = DXGI_FORMAT_B8G8R8A8_UNORM;
			t.desc = NkTextureDesc::RenderTarget(w, h, NkGPUFormat::NK_GPUFormat_BGRA8_Unorm);
			t.state = D3D12_RESOURCE_STATE_PRESENT;

			// RTV
			t.rtvIdx = mRtvHeap.allocated;
			D3D12_CPU_DESCRIPTOR_HANDLE rtv = mRtvHeap.AllocCPU();
			mDevice->CreateRenderTargetView(buf.Get(), nullptr, rtv);

			mTextures[tid] = t;
			NkTextureHandle colorH;
			colorH.id = tid;

			NkFramebufferDesc fbd;
			fbd.renderPass = mSwapchainRP;
			fbd.colorAttachments.PushBack(colorH);
			fbd.depthAttachment = depthH;
			fbd.width = w;
			fbd.height = h;
			mSwapchainFBs.PushBack(CreateFramebuffer(fbd));
		}
		mBackBufferIdx = mSwapchain->GetCurrentBackBufferIndex();
	}

	void NkDirectX12Device::DestroySwapchain() {
		WaitIdle();
		for (const auto &fb : mSwapchainFBs) {
			auto it = mFramebuffers.Find(fb.id);
			if (!it)
				continue;
			for (uint32 i = 0; i < it->rtvCount; i++) {
				if (it->colorTexIds[i] != 0) {
					NkTextureHandle th;
					th.id = it->colorTexIds[i];
					DestroyTexture(th);
				}
			}
		}

		for (auto &fb : mSwapchainFBs)
			DestroyFramebuffer(fb);
		mSwapchainFBs.Clear();

		if (mDepthTexId != 0) {
			NkTextureHandle depthH;
			depthH.id = mDepthTexId;
			DestroyTexture(depthH);
			mDepthTexId = 0;
		}

		if (mSwapchainRP.IsValid())
			DestroyRenderPass(mSwapchainRP);
		mSwapchain.Reset();
		mBackBufferIdx = 0;
	}

	void NkDirectX12Device::ResizeSwapchain(uint32 w, uint32 h) {
		HRESULT rr0 = mDevice ? mDevice->GetDeviceRemovedReason() : 0;
		NK_DX12_LOG("ResizeSwapchain ENTRY %u×%u (cur %u×%u) deviceRemovedReason=0x%X\n", w, h, mWidth, mHeight,
					(unsigned)rr0);
		if (w == 0 || h == 0)
			return;
		if (w == mWidth && h == mHeight && mSwapchain)
			return; // taille inchangée → no-op
		// Device déjà perdu ? abandon propre (évite la cascade de CreateXxx en échec).
		if (mDevice && FAILED(mDevice->GetDeviceRemovedReason())) {
			NK_DX12_ERR("ResizeSwapchain: device removed, skip\n");
			return;
		}
		// Destroy+recreate complet. C'est SÛR pour UN resize (validé au démarrage). Le crash
		// venait des appels EN RAFALE pendant un drag (un WM_SIZE par message) → désormais
		// débouncé côté boucle de jeu (un seul resize après PollEvents). Cf. main.cpp.
		WaitIdle();
		DestroySwapchain();
		mWidth = w;
		mHeight = h;
		CreateSwapchain(w, h);
	}

	void NkDirectX12Device::Shutdown() {
		WaitIdle();
		// Drain final + desinscription du callback InfoQueue1 avant que le device parte.
		if (mInfoQueue1 && mInfoQueueCookie != 0) {
			mInfoQueue1->UnregisterMessageCallback(mInfoQueueCookie);
			mInfoQueueCookie = 0;
		}
		if (!mInfoQueue1 && mInfoQueue) {
			DrainDX12InfoQueue(mInfoQueue.Get());
		}
		mInfoQueue1.Reset();
		mInfoQueue.Reset();
		DestroySwapchain();
		for (auto &[id, b] : mBuffers)
			if (b.mapped)
				b.resource->Unmap(0, nullptr);
		mBuffers.Clear();
		mTextures.Clear();
		mSamplers.Clear();
		mShaders.Clear();
		mPipelines.Clear();
		mDeferredReleases.Clear(); // même si WaitIdle a échoué (device removed)
		mRenderPasses.Clear();
		mFramebuffers.Clear();
		mDescLayouts.Clear();
		mDescSets.Clear();
		for (uint32 i = 0; i < MAX_FRAMES; i++)
			if (mFrameData[i].fenceEvent)
				CloseHandle(mFrameData[i].fenceEvent);
		mIsValid = false;
		NK_DX12_LOG("Shutdown\n");
	}

	// =============================================================================
	// One-shot execution
	// =============================================================================
	void NkDirectX12Device::ExecuteOneShot(NkFunction<void(ID3D12GraphicsCommandList *)> fn) {
		ComPtr<ID3D12CommandAllocator> alloc;
		mDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc));
		ComPtr<ID3D12GraphicsCommandList> cmd;
		mDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc.Get(), nullptr, IID_PPV_ARGS(&cmd));

		fn(cmd.Get());
		cmd->Close();

		ID3D12CommandList *lists[] = {cmd.Get()};
		mGraphicsQueue->ExecuteCommandLists(1, lists);

		ComPtr<ID3D12Fence> fence;
		mDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
		mGraphicsQueue->Signal(fence.Get(), 1);
		HANDLE ev = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		fence->SetEventOnCompletion(1, ev);
		WaitForSingleObject(ev, INFINITE);
		CloseHandle(ev);
	}

	// =============================================================================
	// Resource transitions
	// =============================================================================
	void NkDirectX12Device::TransitionResource(ID3D12GraphicsCommandList *cmd, ID3D12Resource *res,
											   D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
		if (from == to)
			return;
		D3D12_RESOURCE_BARRIER b{};
		b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		b.Transition.pResource = res;
		b.Transition.StateBefore = from;
		b.Transition.StateAfter = to;
		b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		cmd->ResourceBarrier(1, &b);
	}

	// =============================================================================
	// Root Signature par défaut
	// =============================================================================
	ComPtr<ID3D12RootSignature> NkDirectX12Device::CreateDefaultRootSignature(bool compute) {
		// Root signature 1.1 (TABLES LARGES) :
		//   param 0 -> Root constants (b0, space1) — PushConstants (NUM_ROOT_CONSTANT_DWORDS = 128 o)
		//   param 1 -> table CBV b0-31 + SRV t0-31 + UAV u0-7 (space0)
		//   param 2 -> table SAMPLER s0-31 (space0)
		// Flag DESCRIPTORS_VOLATILE : seuls les descripteurs accédés par le shader doivent
		// être valides au draw → on ne copie que les ressources réellement bindées.
		(void)compute;
		using namespace NkDX12RootLayout;

		D3D12_DESCRIPTOR_RANGE1 csuRanges[3]{};
		auto fillRange = [](D3D12_DESCRIPTOR_RANGE1 &r, D3D12_DESCRIPTOR_RANGE_TYPE type, UINT num, UINT offset) {
			r.RangeType = type;
			r.NumDescriptors = num;
			r.BaseShaderRegister = 0;
			r.RegisterSpace = 0;
			r.Flags = D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE | D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE;
			r.OffsetInDescriptorsFromTableStart = offset;
		};
		fillRange(csuRanges[0], D3D12_DESCRIPTOR_RANGE_TYPE_CBV, NUM_CBV, OFF_CBV);
		fillRange(csuRanges[1], D3D12_DESCRIPTOR_RANGE_TYPE_SRV, NUM_SRV, OFF_SRV);
		fillRange(csuRanges[2], D3D12_DESCRIPTOR_RANGE_TYPE_UAV, NUM_UAV, OFF_UAV);

		D3D12_DESCRIPTOR_RANGE1 sampRange{};
		sampRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
		sampRange.NumDescriptors = NUM_SAMP;
		sampRange.BaseShaderRegister = 0;
		sampRange.RegisterSpace = 0;
		sampRange.Flags = D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE;
		sampRange.OffsetInDescriptorsFromTableStart = 0;

		D3D12_ROOT_PARAMETER1 params[NUM_PARAMS]{};
		params[ROOT_CONSTANTS].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		params[ROOT_CONSTANTS].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
		params[ROOT_CONSTANTS].Constants.ShaderRegister = 0;
		params[ROOT_CONSTANTS].Constants.RegisterSpace = 1; // space1 dédié → pas de collision cbuffer
		params[ROOT_CONSTANTS].Constants.Num32BitValues = NUM_ROOT_CONSTANT_DWORDS;

		params[TABLE_CBV_SRV_UAV].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		params[TABLE_CBV_SRV_UAV].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
		params[TABLE_CBV_SRV_UAV].DescriptorTable.NumDescriptorRanges = 3;
		params[TABLE_CBV_SRV_UAV].DescriptorTable.pDescriptorRanges = csuRanges;

		params[TABLE_SAMPLER].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		params[TABLE_SAMPLER].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
		params[TABLE_SAMPLER].DescriptorTable.NumDescriptorRanges = 1;
		params[TABLE_SAMPLER].DescriptorTable.pDescriptorRanges = &sampRange;

		D3D12_VERSIONED_ROOT_SIGNATURE_DESC vrsd{};
		vrsd.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
		vrsd.Desc_1_1.NumParameters = NUM_PARAMS;
		vrsd.Desc_1_1.pParameters = params;
		vrsd.Desc_1_1.NumStaticSamplers = 0;
		vrsd.Desc_1_1.pStaticSamplers = nullptr;
		vrsd.Desc_1_1.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

		ComPtr<ID3DBlob> blob, err;
		HRESULT hr = D3D12SerializeVersionedRootSignature(&vrsd, &blob, &err);
		if (FAILED(hr)) {
			NK_DX12_ERR("D3D12SerializeVersionedRootSignature failed (hr=0x%X)\n", (unsigned)hr);
			if (err && err->GetBufferPointer()) {
				NK_DX12_ERR("%s\n", (const char *)err->GetBufferPointer());
			}
			return {};
		}

		ComPtr<ID3D12RootSignature> rs;
		hr = mDevice->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rs));
		if (FAILED(hr)) {
			NK_DX12_ERR("CreateRootSignature failed (hr=0x%X)\n", (unsigned)hr);
			return {};
		}
		return rs;
	}

#include "NKRHI/DirectX12/NkDirectX12DeviceResources.inl"   // tampons, textures, échantillonneurs
#include "NKRHI/DirectX12/NkDirectX12DeviceShaders.inl"     // compilation HLSL (DXC puis FXC), shaders
#include "NKRHI/DirectX12/NkDirectX12DevicePipelines.inl"   // pipelines, passes, framebuffers, descripteurs, tampons de commandes
#include "NKRHI/DirectX12/NkDirectX12DeviceSubmit.inl"      // soumission, barrières, image, chrono GPU
#include "NKRHI/DirectX12/NkDirectX12DeviceCaps.inl"        // capacités, accesseurs internes
#include "NKRHI/DirectX12/NkDirectX12DeviceConversions.inl" // conversions vers les énumérations DXGI et D3D12

} // namespace nkentseu
#endif // NK_RHI_DX12_ENABLED
