// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkRHI_Device_DX11.cpp — Backend DirectX 11.1
//
// LEVIER NK_DX11_WARP (rendu-tr-socle-33, 22/12/2026) : NK_DX11_WARP=1 (exactement) cree le peripherique en WARP, le
// rasteriseur logiciel de Windows (le PROCESSEUR seul, aucun adaptateur materiel enumere ni ouvert) : pour mesurer
// le rendu DX11 quand la carte est prise. Prouve : journal « Adaptateur : Microsoft Basic Render Driver (VendorId
// 0x1414 ; levier NK_DX11_WARP 1) », le processus absent de nvidia-smi ; l'image WARP = l'image DX11 de la carte
// (ecart moyen 0,037/255). Lent (~7 min une image 960 x 600 du rendu realiste). Sans la variable : le chemin d'avant.
// =============================================================================
#ifdef NK_RHI_DX11_ENABLED
#include "NkDirectX11Device.h"
#include "NkDirectX11CommandBuffer.h"
#include "NKRHI/Core/NkGpuPolicy.h"
#include "NKLogger/NkLog.h"
#include "NKRHI/Core/NkLiaisonsOrphelines.h" // (02/12/2026, trr23)
#include "NKMemory/NkAllocator.h"
#include "NKSL/ShaderConvert/NkShaderConvert.h" // NkShaderCache : cache du DXBC compilé
#include <cstring>
#include <cwchar>
#include <algorithm>
#include <d3d11sdklayers.h>

#define NK_DX11_LOG(...) logger_src.Infof("[NkRHI_DX11] " __VA_ARGS__)
// 🔴 UNE ERREUR SE JOURNALISE AU NIVEAU ERREUR. Jusqu'au 2026-09-07 cette
// macro appelait `Infof` : le `[ERR]` n'etait que du TEXTE dans le message,
// invisible a tout filtre de niveau. Mesure ce jour-la : les CINQ dorsaux du
// RHI faisaient pareil, pour 126 sites d'erreur au total, aucun au bon
// niveau. C'est ainsi qu'un shader refuse par le pilote a pu vivre invisible
// assez longtemps pour que Rodolf regle un parametre mort.
#define NK_DX11_ERR(...) logger_src.Errorf("[NkRHI_DX11][ERR] " __VA_ARGS__)
#define NK_DX11_CHECK(hr, msg)                                                                                         \
	do {                                                                                                               \
		if (FAILED(hr)) {                                                                                              \
			NK_DX11_ERR(msg " (hr=0x%X)\n", (unsigned)(hr));                                                           \
		}                                                                                                              \
	} while (0)
#define NK_DX11_SAFE(p)                                                                                                \
	if (p) {                                                                                                           \
		(p)->Release();                                                                                                \
		(p) = nullptr;                                                                                                 \
	}

namespace nkentseu {
	namespace {

		static int ScoreDxgiAdapter(const DXGI_ADAPTER_DESC1 &desc, NkGpuPreference preference) {
			int score = static_cast<int>(desc.DedicatedVideoMemory >> 20);
			const bool isSoftware = (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
			if (isSoftware)
				score -= 10000;

			const wchar_t *name = desc.Description;
			const bool likelyIntegrated = (wcsstr(name, L"Intel") != nullptr) || (wcsstr(name, L"UHD") != nullptr) ||
										  (wcsstr(name, L"Iris") != nullptr);

			switch (preference) {
				case NkGpuPreference::NK_GpuPreference_High_Performance:
					score += likelyIntegrated ? 200 : 1500;
					break;
				case NkGpuPreference::NK_GpuPreference_Low_Power:
					score += likelyIntegrated ? 1500 : 200;
					break;
				case NkGpuPreference::NK_GpuPreference_Default:
				default:
					score += likelyIntegrated ? 700 : 1000;
					break;
			}
			return score;
		}

		static DXGI_FORMAT ToDx11DepthTextureFormat(const NkTextureDesc &desc, bool forTextureResource) {
			if (desc.format == NkGPUFormat::NK_GPUFormat_D32_Float) {
				return forTextureResource ? DXGI_FORMAT_R32_TYPELESS : DXGI_FORMAT_D32_FLOAT;
			}
			return forTextureResource ? DXGI_FORMAT_R24G8_TYPELESS : DXGI_FORMAT_D24_UNORM_S8_UINT;
		}

		static DXGI_FORMAT ToDx11DepthSrvFormat(const NkTextureDesc &desc) {
			if (desc.format == NkGPUFormat::NK_GPUFormat_D32_Float) {
				return DXGI_FORMAT_R32_FLOAT;
			}
			return DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
		}

		// ── DX11 InfoQueue drain ─────────────────────────────────────────────
		// Lit les messages accumules dans l'InfoQueue depuis la frame precedente
		// et les route vers NkLog. Appele une fois par frame dans EndFrame.
		// No-op si InfoQueue n'a pas pu etre acquise (device non debug).
		static void DrainDX11InfoQueue(ID3D11InfoQueue *q) {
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
				D3D11_MESSAGE *msg = reinterpret_cast<D3D11_MESSAGE *>(buf.Data());
				if (FAILED(q->GetMessage(i, msg, &size)))
					continue;
				switch (msg->Severity) {
					case D3D11_MESSAGE_SEVERITY_CORRUPTION:
					case D3D11_MESSAGE_SEVERITY_ERROR:
						logger.Errorf("[NkRHI_DX11][%d/%d] %s", (int)msg->Category, (int)msg->ID, msg->pDescription);
						break;
					case D3D11_MESSAGE_SEVERITY_WARNING:
						logger.Warnf("[NkRHI_DX11][%d/%d] %s", (int)msg->Category, (int)msg->ID, msg->pDescription);
						break;
					case D3D11_MESSAGE_SEVERITY_INFO:
						logger.Debugf("[NkRHI_DX11][%d/%d] %s", (int)msg->Category, (int)msg->ID, msg->pDescription);
						break;
					default:
						logger.Tracef("[NkRHI_DX11][%d/%d] %s", (int)msg->Category, (int)msg->ID, msg->pDescription);
						break;
				}
			}
			q->ClearStoredMessages();
		}

	} // namespace

	NkDirectX11Device::~NkDirectX11Device() {
		if (mIsValid)
			Shutdown();
	}

	// =============================================================================
	bool NkDirectX11Device::Initialize(const NkDeviceInitInfo &init) {
		mInit = init;
		NkGpuPolicy::ApplyPreContext(mInit.context);

		const NkDirectX11Desc &dxCfg = mInit.context.dx11;
		const NkGpuSelectionDesc &gpuCfg = mInit.context.gpu;
		mVsync = dxCfg.vsync;
		mAllowTearing = dxCfg.allowTearing && !mVsync;
		mSwapchainBufferCount = math::NkMax(2u, dxCfg.swapchainBuffers);
		mMsaaSamples = math::NkMax(1u, dxCfg.msaaSamples);
		mMsaaQuality = dxCfg.msaaQuality;
		mMinFeatureLevel =
			dxCfg.minFeatureLevel == 0 ? D3D_FEATURE_LEVEL_11_0 : static_cast<D3D_FEATURE_LEVEL>(dxCfg.minFeatureLevel);
		if (mMinFeatureLevel != D3D_FEATURE_LEVEL_11_1 && mMinFeatureLevel != D3D_FEATURE_LEVEL_11_0) {
			mMinFeatureLevel = D3D_FEATURE_LEVEL_11_0;
		}

		mHwnd = nullptr;
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		mHwnd = init.surface.hwnd;
#endif
		// Headless / compute-only : pas de HWND -> device SANS swapchain (offscreen
		// + compute). Le device DX11 lui-même n'exige pas de fenêtre ; seul le
		// swapchain en a besoin. On ne rejette donc plus l'absence de HWND — c'est
		// ce qui permet à NKAI (NKTensor) d'utiliser le GPU sans ouvrir de fenêtre.
		const bool headless = (mHwnd == nullptr);
		if (headless) {
			NK_DX11_LOG("Mode headless (pas de HWND) : compute/offscreen sans swapchain\n");
		}

		mWidth = NkDeviceInitWidth(init);
		mHeight = NkDeviceInitHeight(init);
		if (mWidth == 0)
			mWidth = 1280;
		if (mHeight == 0)
			mHeight = 720;

		// Le device RHI cree son contexte DX11 depuis la surface.
		UINT flags = dxCfg.debugDevice ? D3D11_CREATE_DEVICE_DEBUG : 0;

		D3D_FEATURE_LEVEL requestedLevels[2] = {
			D3D_FEATURE_LEVEL_11_1,
			D3D_FEATURE_LEVEL_11_0,
		};
		UINT requestedLevelCount = 2;
		if (mMinFeatureLevel == D3D_FEATURE_LEVEL_11_1) {
			requestedLevels[0] = D3D_FEATURE_LEVEL_11_1;
			requestedLevelCount = 1;
		}
		D3D_FEATURE_LEVEL createdLevel = D3D_FEATURE_LEVEL_11_0;

		// (rendu-tr-socle-33, 22/12/2026) LE LEVIER NK_DX11_WARP. Avec NK_DX11_WARP=1 (exactement), le peripherique
		// est cree DIRECTEMENT en WARP (le rasteriseur logiciel de Windows, sur le processeur) : aucun adaptateur
		// materiel n'est enumere ni ouvert. Sert a mesurer le rendu DX11 quand la carte est prise (Ilyana).
		// Sans la variable (ou toute autre valeur) : le chemin d'avant, inchange (WARP n'y reste qu'un repli quand
		// aucun adaptateur n'est trouve). Le nom de l'adaptateur retenu est journalise plus bas, dans les deux cas.
		const char *warpEnv = getenv("NK_DX11_WARP");
		const bool forceWarp = warpEnv && warpEnv[0] == '1' && warpEnv[1] == '\0';

		IDXGIAdapter1 *selectedAdapter = nullptr;
		IDXGIFactory1 *enumFactory = nullptr;
		// (33) avant : if (SUCCEEDED(CreateDXGIFactory1(...)) && enumFactory) { ; sous le levier, pas d'enumeration.
		if (!forceWarp && SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void **)&enumFactory)) && enumFactory) {
			struct Candidate {
					IDXGIAdapter1 *adapter = nullptr;
					UINT index = 0;
					DXGI_ADAPTER_DESC1 desc{};
					int score = 0;
			};

			NkVector<Candidate> candidates;
			const NkGpuVendor requestedVendor = gpuCfg.vendorPreference;
			const bool strictVendor = requestedVendor != NkGpuVendor::NK_GpuVendor_Any;
			const uint32 preferredAdapterIndex =
				(dxCfg.preferredAdapter != UINT32_MAX)
					? dxCfg.preferredAdapter
					: ((gpuCfg.adapterIndex >= 0) ? static_cast<uint32>(gpuCfg.adapterIndex) : UINT32_MAX);

			for (UINT i = 0;; ++i) {
				IDXGIAdapter1 *cand = nullptr;
				if (enumFactory->EnumAdapters1(i, &cand) == DXGI_ERROR_NOT_FOUND) {
					break;
				}

				DXGI_ADAPTER_DESC1 desc{};
				cand->GetDesc1(&desc);

				if ((desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) && !gpuCfg.allowSoftwareAdapter) {
					cand->Release();
					continue;
				}
				if (strictVendor &&
					!NkGpuPolicy::MatchesVendorPciId(static_cast<uint32>(desc.VendorId), requestedVendor)) {
					cand->Release();
					continue;
				}

				Candidate c{};
				c.adapter = cand;
				c.index = i;
				c.desc = desc;
				c.score = ScoreDxgiAdapter(desc, gpuCfg.preference);
				candidates.PushBack(c);
			}

			if (!candidates.Empty()) {
				if (preferredAdapterIndex != UINT32_MAX) {
					for (uint32 i = 0; i < candidates.Size(); ++i) {
						if (candidates[i].index == preferredAdapterIndex) {
							selectedAdapter = candidates[i].adapter;
							break;
						}
					}
				}

				if (!selectedAdapter) {
					int bestScore = -1000000;
					for (uint32 i = 0; i < candidates.Size(); ++i) {
						if (candidates[i].score > bestScore) {
							bestScore = candidates[i].score;
							selectedAdapter = candidates[i].adapter;
						}
					}
				}

				for (uint32 i = 0; i < candidates.Size(); ++i) {
					if (candidates[i].adapter != selectedAdapter) {
						candidates[i].adapter->Release();
					}
				}
			}
		}
		NK_DX11_SAFE(enumFactory);

		ID3D11Device *baseDevice = nullptr;
		ID3D11DeviceContext *baseContext = nullptr;

		// (33) le type de pilote : sans le levier, exactement celui d'avant (UNKNOWN avec un adaptateur, sinon
		// HARDWARE) ; avec le levier, selectedAdapter est nul (pas d'enumeration) et le type est WARP.
		// Avant : selectedAdapter ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE, dans les deux appels.
		const D3D_DRIVER_TYPE driverType =
			selectedAdapter ? D3D_DRIVER_TYPE_UNKNOWN : (forceWarp ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE);
		HRESULT hr = D3D11CreateDevice(selectedAdapter, driverType, nullptr, flags, requestedLevels,
									   requestedLevelCount, D3D11_SDK_VERSION, &baseDevice, &createdLevel, &baseContext);

		// Retry sans la couche DEBUG si elle n'est pas installée (Graphics Tools absent).
		if (FAILED(hr) && (flags & D3D11_CREATE_DEVICE_DEBUG)) {
			flags &= ~D3D11_CREATE_DEVICE_DEBUG;
			hr = D3D11CreateDevice(selectedAdapter, driverType, nullptr, flags, requestedLevels, requestedLevelCount,
								   D3D11_SDK_VERSION, &baseDevice, &createdLevel, &baseContext);
		}
		if (FAILED(hr) && !selectedAdapter) {
			hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, requestedLevels, requestedLevelCount,
								   D3D11_SDK_VERSION, &baseDevice, &createdLevel, &baseContext);
		}
		NK_DX11_SAFE(selectedAdapter);
		(void)createdLevel;
		if (FAILED(hr) || !baseDevice || !baseContext) {
			NK_DX11_ERR("D3D11CreateDevice failed (hr=0x%X)\n", (unsigned)hr);
			NK_DX11_SAFE(baseContext);
			NK_DX11_SAFE(baseDevice);
			return false;
		}

		hr = baseDevice->QueryInterface(__uuidof(ID3D11Device1), (void **)&mDevice);
		if (FAILED(hr) || !mDevice) {
			NK_DX11_ERR("QueryInterface(ID3D11Device1) failed (hr=0x%X)\n", (unsigned)hr);
			NK_DX11_SAFE(baseContext);
			NK_DX11_SAFE(baseDevice);
			return false;
		}
		hr = baseContext->QueryInterface(__uuidof(ID3D11DeviceContext1), (void **)&mContext);
		NK_DX11_SAFE(baseContext);
		NK_DX11_SAFE(baseDevice);
		if (FAILED(hr) || !mContext) {
			NK_DX11_ERR("QueryInterface(ID3D11DeviceContext1) failed (hr=0x%X)\n", (unsigned)hr);
			NK_DX11_SAFE(mDevice);
			return false;
		}

		// (rendu-tr-socle-33) le nom de l'adaptateur retenu (« Microsoft Basic Render Driver » sous WARP) : la preuve
		// du levier NK_DX11_WARP dans le journal. Lecture seule, aucun effet sur le rendu.
		{
			IDXGIDevice *dxgiDevNom = nullptr;
			IDXGIAdapter *adaptNom = nullptr;
			if (SUCCEEDED(mDevice->QueryInterface(__uuidof(IDXGIDevice), (void **)&dxgiDevNom)) && dxgiDevNom &&
				SUCCEEDED(dxgiDevNom->GetAdapter(&adaptNom)) && adaptNom) {
				DXGI_ADAPTER_DESC descNom{};
				if (SUCCEEDED(adaptNom->GetDesc(&descNom))) {
					char nom[128];
					uint32 n = 0;
					for (; n + 1 < 128u && descNom.Description[n] != 0; ++n) {
						nom[n] = (descNom.Description[n] < 128) ? static_cast<char>(descNom.Description[n]) : '?';
					}
					nom[n] = '\0';
					NK_DX11_LOG("Adaptateur : %s (VendorId 0x%04X ; levier NK_DX11_WARP %s)\n", nom,
								(unsigned)descNom.VendorId, forceWarp ? "1" : "absent");
				}
			}
			NK_DX11_SAFE(adaptNom);
			NK_DX11_SAFE(dxgiDevNom);
		}

		// InfoQueue. DIAG TEMP : couche debug forcée → ne PAS muter (les messages partent
		// sur OutputDebugString, visibles sous gdb) + BREAK sur CORRUPTION/ERROR pour
		// s'arrêter EXACTEMENT à la commande fautive avant le crash FinishCommandList.
		const bool debugOn = (flags & D3D11_CREATE_DEVICE_DEBUG) != 0;
		if (debugOn) {
			if (SUCCEEDED(mDevice->QueryInterface(__uuidof(ID3D11InfoQueue), (void **)&mInfoQueue)) && mInfoQueue) {
				NK_DX11_LOG("InfoQueue actif (validation drainee vers NkLog)\n");
			}
		}

		// Créer la factory DXGI + swapchain (uniquement si on a une fenêtre).
		CreateDXGIFactory1(__uuidof(IDXGIFactory2), (void **)&mFactory);
		if (!headless)
			CreateSwapchain(mWidth, mHeight);
		QueryCaps();

		// Pool de samplers partagés (s12..s15) — modèle static samplers pour les
		// shaders NkSL→HLSL (cf. NkSLCodeGenHLSL kNkSLSamplerPoolBase). DX11 plafonne
		// à 16 samplers : on mutualise un petit pool fixe au lieu d'un sampler par
		// texture (PBR a ~24 textures). Les 4 significations correspondent aux slots
		// que le générateur cible : wrap / clamp / point / comparison.
		{
			D3D11_SAMPLER_DESC sd{};
			sd.MinLOD = 0;
			sd.MaxLOD = D3D11_FLOAT32_MAX;
			sd.MaxAnisotropy = 1;
			// s12 wrap (linear/repeat)
			sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
			sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
			sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
			mDevice->CreateSamplerState(&sd, &mPoolSamplers[0]);
			// s13 clamp (linear/clamp)
			sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
			mDevice->CreateSamplerState(&sd, &mPoolSamplers[1]);
			// s14 point (point/clamp)
			sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
			mDevice->CreateSamplerState(&sd, &mPoolSamplers[2]);
			// s15 comparison (linear/clamp, LESS_EQUAL)
			sd.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
			sd.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
			mDevice->CreateSamplerState(&sd, &mPoolSamplers[3]);
		}

		// Cbuffer d'émulation des push constants (b13) : DX11 n'a pas de push
		// constants, on les écrit dans ce cbuffer dynamique (cf. PushConstants).
		{
			// USAGE_DEFAULT + UpdateSubresource (PAS dynamic/Map) : sur un contexte
			// DIFFÉRÉ, Map(WRITE_DISCARD) d'un cbuffer déjà bindé est instable (crash
			// FinishCommandList). UpdateSubresource est la voie recommandée pour des
			// constantes par-draw enregistrées dans un command list différé.
			D3D11_BUFFER_DESC bd{};
			bd.ByteWidth = kPushConstantBytes;
			bd.Usage = D3D11_USAGE_DEFAULT;
			bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
			bd.CPUAccessFlags = 0;
			mDevice->CreateBuffer(&bd, nullptr, &mPushConstantCB);
		}

		mIsValid = true;
		NK_DX11_LOG("Initialisé (%u×%u)\n", mWidth, mHeight);
		return true;
	}

	void NkDirectX11Device::CreateSwapchain(uint32 w, uint32 h) {
		DXGI_SWAP_CHAIN_DESC1 scd{};
		scd.Width = w;
		scd.Height = h;
		scd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		scd.SampleDesc = {1, 0};
		scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		scd.BufferCount = mSwapchainBufferCount;
		scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		scd.Flags = mAllowTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;

		IDXGIDevice2 *dxgiDev = nullptr;
		mDevice->QueryInterface(__uuidof(IDXGIDevice2), (void **)&dxgiDev);
		IDXGIAdapter *adapter = nullptr;
		if (dxgiDev)
			dxgiDev->GetAdapter(&adapter);
		IDXGIFactory2 *factory = nullptr;
		if (adapter)
			adapter->GetParent(__uuidof(IDXGIFactory2), (void **)&factory);
		if (factory) {
			HRESULT hr = factory->CreateSwapChainForHwnd(mDevice, mHwnd, &scd, nullptr, nullptr, &mSwapchain);
			NK_DX11_CHECK(hr, "CreateSwapChainForHwnd");
		}
		NK_DX11_SAFE(factory);
		NK_DX11_SAFE(adapter);
		NK_DX11_SAFE(dxgiDev);
		if (!mSwapchain) {
			NK_DX11_ERR("Swapchain creation failed\n");
			return;
		}

		// Back buffer texture
		ID3D11Texture2D *bb = nullptr;
		HRESULT hr = mSwapchain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&bb);
		NK_DX11_CHECK(hr, "IDXGISwapChain::GetBuffer");
		if (!bb)
			return;
		uint64 colorId = NextId();
		NkDX11Texture swt;
		swt.tex = bb;
		swt.isSwapchain = true;
		swt.desc = NkTextureDesc::RenderTarget(w, h, NkGPUFormat::NK_GPUFormat_BGRA8_Unorm);
		mDevice->CreateRenderTargetView(bb, nullptr, &swt.rtv);
		mTextures[colorId] = swt;
		NkTextureHandle colorH;
		colorH.id = colorId;
		mSwapchainColorTex = colorH;

		// Depth
		NkTextureDesc dd = NkTextureDesc::DepthStencil(w, h);
		auto depthH = CreateTexture(dd);
		mSwapchainDepthTex = depthH;

		// Render pass
		NkRenderPassDesc rpd;
		rpd.AddColor(NkAttachmentDesc::Color(NkGPUFormat::NK_GPUFormat_BGRA8_Unorm)).SetDepth(NkAttachmentDesc::Depth());
		mSwapchainRP = CreateRenderPass(rpd);

		NkFramebufferDesc fbd;
		fbd.renderPass = mSwapchainRP;
		fbd.colorAttachments.PushBack(colorH);
		fbd.depthAttachment = depthH;
		fbd.width = w;
		fbd.height = h;
		mSwapchainFB = CreateFramebuffer(fbd);
	}

	void NkDirectX11Device::DestroySwapchain() {
		if (mContext)
			mContext->OMSetRenderTargets(0, nullptr, nullptr);
		DestroyFramebuffer(mSwapchainFB);
		DestroyRenderPass(mSwapchainRP);
		// CRUCIAL : relâcher EXPLICITEMENT le back-buffer (tex + rtv). DestroyTexture
		// SKIP les textures isSwapchain, et DestroyFramebuffer ne libère aucune texture.
		// Or le back-buffer (obtenu via GetBuffer) garde une référence sur le swapchain :
		// sans ce release, NK_DX11_SAFE(mSwapchain) NE libère PAS le swapchain (refcount>0)
		// -> CreateSwapchain crée un nouveau swapchain FLIP sur le MÊME HWND alors que
		// l'ancien vit encore -> conflit DXGI / HANG au resize (+ fuite d'un back-buffer
		// à chaque redimensionnement).
		{
			threading::NkScopedLockMutex lock(mMutex);
			auto *ct = mTextures.Find(mSwapchainColorTex.id);
			if (ct) {
				NK_DX11_SAFE(ct->rtv);
				NK_DX11_SAFE(ct->tex);
			}
			mTextures.Erase(mSwapchainColorTex.id);
			mSwapchainColorTex.id = 0;
		}
		if (mSwapchainDepthTex.id)
			DestroyTexture(mSwapchainDepthTex); // depth normal
		NK_DX11_SAFE(mSwapchain);
	}

	void NkDirectX11Device::ResizeSwapchain(uint32 w, uint32 h) {
		NK_DX11_LOG("ResizeSwapchain -> %ux%u (avant: %ux%u)\n", w, h, mWidth, mHeight);
		if (w == 0 || h == 0)
			return;
		// Pas encore de swapchain -> création initiale.
		if (!mSwapchain) {
			CreateSwapchain(w, h);
			return;
		}

		// IMPORTANT : on utilise IDXGISwapChain::ResizeBuffers (le standard DX11) au lieu
		// de DÉTRUIRE + RECRÉER le swapchain. Le destroy+recreate laissait, sur certains
		// pilotes (NVIDIA + flip-model), le NOUVEAU swapchain dans un état "occlus" tant
		// qu'un event fenêtre (minimize) ne le rafraîchissait pas : le rendu continuait
		// (DX11 dessine) mais Present n'affichait plus -> ÉCRAN FIGÉ après un maximize,
		// débloqué seulement au minimize. ResizeBuffers garde le MÊME swapchain -> aucun
		// état occlus, présentation immédiate à la nouvelle taille. (Diag gdb : thread
		// principal en plein rendu, pas bloqué -> problème de présentation, pas de hang.)
		WaitIdle();
		// ClearState() relâche TOUTES les liaisons du contexte immédiat (RTV/DSV/SRV/
		// buffers/shaders). Indispensable AVANT ResizeBuffers : sinon le back-buffer
		// reste bindé en render target (résidu de la dernière frame exécutée) -> une
		// référence en cours -> ResizeBuffers échoue en DXGI_ERROR_INVALID_CALL (0x887A0001)
		// -> fallback recreate -> swapchain occlus -> ÉCRAN FIGÉ après maximize.
		// (OMSetRenderTargets(0,null,null) seul ne suffisait pas.)
		if (mContext) {
			mContext->ClearState();
		}
		// Relâcher les ressources dépendantes de la taille — MAIS garder mSwapchain.
		DestroyFramebuffer(mSwapchainFB);
		DestroyRenderPass(mSwapchainRP);
		{
			threading::NkScopedLockMutex lock(mMutex);
			auto *ct = mTextures.Find(mSwapchainColorTex.id);
			if (ct) {
				NK_DX11_SAFE(ct->rtv);
				NK_DX11_SAFE(ct->tex);
			}
			mTextures.Erase(mSwapchainColorTex.id);
			mSwapchainColorTex.id = 0;
		}
		if (mSwapchainDepthTex.id)
			DestroyTexture(mSwapchainDepthTex);
		if (mContext)
			mContext->Flush();

		HRESULT hr = mSwapchain->ResizeBuffers(mSwapchainBufferCount, w, h, DXGI_FORMAT_B8G8R8A8_UNORM,
											   mAllowTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0);
		if (FAILED(hr)) {
			// Repli dur : recréer intégralement (rare — device removed, etc.).
			NK_DX11_CHECK(hr, "ResizeBuffers");
			NK_DX11_SAFE(mSwapchain);
			CreateSwapchain(w, h);
			return;
		}

		// Ré-acquérir le back-buffer + recréer RTV / depth / render pass / framebuffer
		// (partie identique à la fin de CreateSwapchain, mais SANS recréer le swapchain).
		ID3D11Texture2D *bb = nullptr;
		mSwapchain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&bb);
		if (!bb)
			return;
		uint64 colorId = NextId();
		NkDX11Texture swt;
		swt.tex = bb;
		swt.isSwapchain = true;
		swt.desc = NkTextureDesc::RenderTarget(w, h, NkGPUFormat::NK_GPUFormat_BGRA8_Unorm);
		mDevice->CreateRenderTargetView(bb, nullptr, &swt.rtv);
		mTextures[colorId] = swt;
		NkTextureHandle colorH;
		colorH.id = colorId;
		mSwapchainColorTex = colorH;

		NkTextureDesc dd = NkTextureDesc::DepthStencil(w, h);
		mSwapchainDepthTex = CreateTexture(dd);

		NkRenderPassDesc rpd;
		rpd.AddColor(NkAttachmentDesc::Color(NkGPUFormat::NK_GPUFormat_BGRA8_Unorm)).SetDepth(NkAttachmentDesc::Depth());
		mSwapchainRP = CreateRenderPass(rpd);

		NkFramebufferDesc fbd;
		fbd.renderPass = mSwapchainRP;
		fbd.colorAttachments.PushBack(colorH);
		fbd.depthAttachment = mSwapchainDepthTex;
		fbd.width = w;
		fbd.height = h;
		mSwapchainFB = CreateFramebuffer(fbd);
	}

	void NkDirectX11Device::DrainInfoQueue() {
		DrainDX11InfoQueue(mInfoQueue);
	}

	void NkDirectX11Device::Shutdown() {
		WaitIdle();
		ChronoLiberer(); // (15/12/2026, A3) les requetes du chrono GPU
		DrainDX11InfoQueue(mInfoQueue);
		NK_DX11_SAFE(mInfoQueue);
		DestroySwapchain();
		for (auto &[id, b] : mBuffers)
			NK_DX11_SAFE(b.buf);
		for (auto &[id, t] : mTextures)
			if (!t.isSwapchain) {
				NK_DX11_SAFE(t.tex);
				NK_DX11_SAFE(t.tex3d);
				NK_DX11_SAFE(t.srv);
				NK_DX11_SAFE(t.rtv);
				NK_DX11_SAFE(t.dsv);
				NK_DX11_SAFE(t.uav);
			}
		for (auto &[id, s] : mSamplers)
			NK_DX11_SAFE(s.ss);
		for (int i = 0; i < 4; i++)
			NK_DX11_SAFE(mPoolSamplers[i]);
		NK_DX11_SAFE(mPushConstantCB);
		for (auto &[id, sh] : mShaders) {
			NK_DX11_SAFE(sh.vs);
			NK_DX11_SAFE(sh.ps);
			NK_DX11_SAFE(sh.cs);
			NK_DX11_SAFE(sh.gs);
			NK_DX11_SAFE(sh.vsBlob);
		}
		for (auto &[id, p] : mPipelines) {
			NK_DX11_SAFE(p.vs);
			NK_DX11_SAFE(p.ps);
			NK_DX11_SAFE(p.cs);
			NK_DX11_SAFE(p.il);
			NK_DX11_SAFE(p.rs);
			NK_DX11_SAFE(p.dss);
			NK_DX11_SAFE(p.bs);
		}
		NK_DX11_SAFE(mFactory);
		NK_DX11_SAFE(mContext);
		NK_DX11_SAFE(mDevice);
		mIsValid = false;
		NK_DX11_LOG("Shutdown\n");
	}

	// =============================================================================
	// Buffers
	// =============================================================================
	NkBufferHandle NkDirectX11Device::CreateBuffer(const NkBufferDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		D3D11_BUFFER_DESC bd{};
		bd.ByteWidth = (UINT)desc.sizeBytes;
		switch (desc.usage) {
			case NkResourceUsage::NK_ResourceUsage_Upload:
				bd.Usage = D3D11_USAGE_DYNAMIC;
				bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
				break;
			case NkResourceUsage::NK_ResourceUsage_Readback:
				bd.Usage = D3D11_USAGE_STAGING;
				// READ (le consommateur mappe le résultat) + WRITE (CopyTextureToBuffer y écrit les pixels
				// de la staging texture, DX11 n'ayant pas de copie GPU texture→buffer).
				bd.CPUAccessFlags = D3D11_CPU_ACCESS_READ | D3D11_CPU_ACCESS_WRITE;
				break;
			case NkResourceUsage::NK_ResourceUsage_Immutable:
				bd.Usage = D3D11_USAGE_IMMUTABLE;
				break;
			default:
				bd.Usage = D3D11_USAGE_DEFAULT;
				break;
		}
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Vertex_Buffer))
			bd.BindFlags |= D3D11_BIND_VERTEX_BUFFER;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Index_Buffer))
			bd.BindFlags |= D3D11_BIND_INDEX_BUFFER;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Uniform_Buffer))
			bd.BindFlags |= D3D11_BIND_CONSTANT_BUFFER;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Shader_Resource))
			bd.BindFlags |= D3D11_BIND_SHADER_RESOURCE;

		// Storage buffer : ByteAddressBuffer (RAW). SPIRV-Cross transpile un
		// `readonly buffer { mat4 bones[]; }` GLSL en `ByteAddressBuffer` HLSL
		// (acces .Load par offset octet), PAS en `StructuredBuffer`. Il faut
		// donc des vues RAW (R32_TYPELESS + FLAG_RAW), pas STRUCTURED. Une vue
		// structured (stride 4) etait incompatible -> le VS skin lisait des
		// bones = 0 -> mesh a l'origine -> INVISIBLE sur DX11.
		bool isStorage =
			NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Storage_Buffer) || desc.type == NkBufferType::NK_BufferType_Storage;
		if (isStorage) {
			bd.BindFlags |= D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
			bd.MiscFlags |= D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS;
		}

		// Type flags selon le type de buffer
		if (desc.type == NkBufferType::NK_BufferType_Vertex)
			bd.BindFlags |= D3D11_BIND_VERTEX_BUFFER;
		if (desc.type == NkBufferType::NK_BufferType_Index)
			bd.BindFlags |= D3D11_BIND_INDEX_BUFFER;
		if (desc.type == NkBufferType::NK_BufferType_Uniform) {
			bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
			bd.MiscFlags = 0;
		}

		D3D11_SUBRESOURCE_DATA *pData = nullptr, data{};
		if (desc.initialData) {
			data.pSysMem = desc.initialData;
			pData = &data;
		}

		// D3D11 interdit un buffer IMMUTABLE sans donnees initiales (E_INVALIDARG).
		// Repli sur DEFAULT quand l'appelant demande IMMUTABLE sans initialData
		// (ex. VBO de 96 octets rempli plus tard) -> evite l'echec de creation.
		if (bd.Usage == D3D11_USAGE_IMMUTABLE && !pData)
			bd.Usage = D3D11_USAGE_DEFAULT;

		ID3D11Buffer *buf = nullptr;
		HRESULT hr = mDevice->CreateBuffer(&bd, pData, &buf);
		if (FAILED(hr)) {
			logger.Errorf("[NkRHI_DX11][ERR] CreateBuffer hr=0x%08X | ByteWidth=%u Usage=%d Bind=0x%X Misc=0x%X "
						  "CPU=0x%X type=%d initData=%d\n",
						  (unsigned)hr, bd.ByteWidth, (int)bd.Usage, bd.BindFlags, bd.MiscFlags, bd.CPUAccessFlags,
						  (int)desc.type, pData ? 1 : 0);
		}
		NK_DX11_CHECK(hr, "CreateBuffer");

		NkDX11Buffer rec{};
		rec.buf = buf;
		rec.desc = desc;
		// Miroir CPU pour les buffers dynamiques : cf. NkDX11Buffer::shadow et
		// WriteBuffer (Map WRITE_DISCARD jette tout le contenu precedent).
		// NK_BufferType_Staging exclu : toujours ecrit en entier a l'offset 0 (upload de
		// texture), et potentiellement tres gros -> pas de miroir inutile.
		if (desc.usage == NkResourceUsage::NK_ResourceUsage_Upload && desc.sizeBytes > 0 &&
			desc.type != NkBufferType::NK_BufferType_Staging) {
			rec.shadow.Resize((size_t)desc.sizeBytes);
			memset(rec.shadow.Data(), 0, (size_t)desc.sizeBytes);
			if (desc.initialData)
				memcpy(rec.shadow.Data(), desc.initialData, (size_t)desc.sizeBytes);
		}
		// Vues RAW pour les storage buffers (lecture SRV en VS/PS, UAV compute).
		if (isStorage && buf) {
			const UINT numWords = (UINT)(desc.sizeBytes / sizeof(uint32));
			D3D11_SHADER_RESOURCE_VIEW_DESC sd{};
			sd.Format = DXGI_FORMAT_R32_TYPELESS;
			sd.ViewDimension = D3D11_SRV_DIMENSION_BUFFEREX;
			sd.BufferEx.FirstElement = 0;
			sd.BufferEx.NumElements = numWords;
			sd.BufferEx.Flags = D3D11_BUFFEREX_SRV_FLAG_RAW;
			if (FAILED(mDevice->CreateShaderResourceView(buf, &sd, &rec.srv)))
				rec.srv = nullptr;
			D3D11_UNORDERED_ACCESS_VIEW_DESC ud{};
			ud.Format = DXGI_FORMAT_R32_TYPELESS;
			ud.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
			ud.Buffer.FirstElement = 0;
			ud.Buffer.NumElements = numWords;
			ud.Buffer.Flags = D3D11_BUFFER_UAV_FLAG_RAW;
			if (FAILED(mDevice->CreateUnorderedAccessView(buf, &ud, &rec.uav)))
				rec.uav = nullptr;
		}
		uint64 hid = NextId();
		mBuffers[hid] = rec;
		NkBufferHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX11Device::DestroyBuffer(NkBufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mBuffers.Find(h.id);
		if (!it)
			return;
		NK_DX11_SAFE(it->srv);
		NK_DX11_SAFE(it->uav);
		NK_DX11_SAFE(it->buf);
		mBuffers.Erase(h.id);
		++mGenerationDestructions; // (trr23) les jeux qui le liaient seront reverifies
		h.id = 0;
	}

	bool NkDirectX11Device::WriteBuffer(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		D3D11_MAPPED_SUBRESOURCE ms{};
		if (it->desc.usage == NkResourceUsage::NK_ResourceUsage_Upload) {
			// ── DIAG (NK_DX11_WRITEDIAG=1) : compte les ecritures PARTIELLES, seul
			//    cas ou l'ancien chemin (Map DISCARD + memcpy a l'offset) detruisait
			//    le reste du buffer. `destructives` = ecritures dont la zone hors
			//    [off, off+sz) etait deja significative (off>0 ou fin non couverte).
			static int32 wdiag = -1;
			if (wdiag == -1) {
				const char *v = getenv("NK_DX11_WRITEDIAG");
				wdiag = (v && v[0] && v[0] != '0') ? 1 : 0;
			}
			if (wdiag) {
				static uint64 nTotal = 0;
				static uint64 nPartial = 0;
				static uint64 nOffset = 0;
				nTotal++;
				const bool partial = (off > 0) || (sz < it->desc.sizeBytes);
				if (partial)
					nPartial++;
				if (off > 0)
					nOffset++;
				if (partial) {
					static uint64 nDump = 0;
					if (nDump < 30ull) {
						nDump++;
						logger.Infof("[DX11Write][PARTIELLE #%llu] bufId=%llu type=%d taille=%llu ecrit=[%llu,%llu) "
									 "-> zone DETRUITE par DISCARD = [%llu,%llu) (%llu octets)\n",
									 nDump, (unsigned long long)buf.id, (int)it->desc.type,
									 (unsigned long long)it->desc.sizeBytes, (unsigned long long)off,
									 (unsigned long long)(off + sz), (unsigned long long)(off + sz),
									 (unsigned long long)it->desc.sizeBytes,
									 (unsigned long long)(it->desc.sizeBytes - (off + sz)));
					}
				}
				if ((nTotal % 2000ull) == 0ull) {
					logger.Infof("[DX11Write] total=%llu partielles=%llu (off>0)=%llu -> ecritures qui "
								 "DETRUISAIENT le reste du buffer avec Map(WRITE_DISCARD)\n",
								 nTotal, nPartial, nOffset);
				}
			}
			// NK_DX11_NOSHADOW=1 : retablit l'ancien comportement (destructif) pour
			// mesurer l'ecart avant/apres sans recompiler.
			static int32 noshadow = -1;
			if (noshadow == -1) {
				const char *v = getenv("NK_DX11_NOSHADOW");
				noshadow = (v && v[0] && v[0] != '0') ? 1 : 0;
			}
			const bool full = (off == 0) && (sz >= it->desc.sizeBytes);
			if (noshadow || full || it->shadow.Empty()) {
				// Ecriture COMPLETE : DISCARD est exact, rien a preserver.
				mContext->Map(it->buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms);
				memcpy((uint8 *)ms.pData + off, data, (size_t)sz);
				mContext->Unmap(it->buf, 0);
				if (!noshadow && !it->shadow.Empty() && off + sz <= (uint64)it->shadow.Size())
					memcpy(it->shadow.Data() + off, data, (size_t)sz);
			} else {
				// Ecriture PARTIELLE : on patche le miroir CPU puis on reuploade le
				// buffer COMPLET. Sans ca, tout ce qui est hors [off, off+sz) devient
				// indefini (contenu jete par DISCARD) -> geometrie/matrices aleatoires
				// une frame sur deux = le clignotement propre a DX11.
				if (off + sz > (uint64)it->shadow.Size())
					return false;
				memcpy(it->shadow.Data() + off, data, (size_t)sz);
				mContext->Map(it->buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms);
				memcpy(ms.pData, it->shadow.Data(), it->shadow.Size());
				mContext->Unmap(it->buf, 0);
			}
		} else {
			D3D11_BOX box{(UINT)off, 0, 0, (UINT)(off + sz), 1, 1};
			mContext->UpdateSubresource(it->buf, 0, &box, data, 0, 0);
		}
		return true;
	}

	bool NkDirectX11Device::WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 sz, uint64 off) {
		return WriteBuffer(buf, data, sz, off);
	}

	bool NkDirectX11Device::ReadBuffer(NkBufferHandle buf, void *out, uint64 sz, uint64 off) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return false;
		// Créer un staging buffer temporaire
		D3D11_BUFFER_DESC bd{};
		bd.ByteWidth = (UINT)sz;
		bd.Usage = D3D11_USAGE_STAGING;
		bd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
		ID3D11Buffer *staging = nullptr;
		mDevice->CreateBuffer(&bd, nullptr, &staging);
		D3D11_BOX box{(UINT)off, 0, 0, (UINT)(off + sz), 1, 1};
		mContext->CopySubresourceRegion(staging, 0, 0, 0, 0, it->buf, 0, &box);
		D3D11_MAPPED_SUBRESOURCE ms{};
		// Map ECHOUE -> pas de memcpy. Inoffensif tant que l'appel BLOQUE (un Map
		// bloquant ne rend presque jamais d'echec), mais le jour ou quelqu'un
		// posera D3D11_MAP_FLAG_DO_NOT_WAIT, DXGI_ERROR_WAS_STILL_DRAWING
		// deviendrait un retour NORMAL et frequent : lire pData nul cesserait
		// d'etre improbable pour devenir regulier. L'optimisation evidente
		// armerait le defaut -- desamorce ici plutot que decrit ailleurs.
		if (FAILED(mContext->Map(staging, 0, D3D11_MAP_READ, 0, &ms)) || !ms.pData) {
			staging->Release();
			return false;
		}
		memcpy(out, ms.pData, (size_t)sz);
		mContext->Unmap(staging, 0);
		staging->Release();
		return true;
	}

	NkMappedMemory NkDirectX11Device::MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return {};
		// Readback (staging) : lecture ; sinon buffer dynamique d'upload : WRITE_DISCARD.
		const D3D11_MAP mode =
			(it->desc.usage == NkResourceUsage::NK_ResourceUsage_Readback) ? D3D11_MAP_READ : D3D11_MAP_WRITE_DISCARD;
		D3D11_MAPPED_SUBRESOURCE ms{};
		// Echec -> memoire NULLE, jamais « nul + decalage » : ajouter un decalage
		// a un pointeur nul rend un pointeur NON NUL et invalide, qui traverse
		// intact le `if (!ptr)` de l'appelant. L'echec doit rester visible.
		if (FAILED(mContext->Map(it->buf, 0, mode, 0, &ms)) || !ms.pData)
			return {};
		uint64 mapSz = sz > 0 ? sz : it->desc.sizeBytes - off;
		return {(uint8 *)ms.pData + off, mapSz};
	}

	void NkDirectX11Device::UnmapBuffer(NkBufferHandle buf) {
		auto it = mBuffers.Find(buf.id);
		if (!it)
			return;
		mContext->Unmap(it->buf, 0);
	}

	// =============================================================================
	// Textures
	// =============================================================================
	NkTextureHandle NkDirectX11Device::CreateTexture(const NkTextureDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		const bool isDepth = NkFormatIsDepth(desc.format);
		const bool wantsSrv = NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Shader_Resource);

		DXGI_FORMAT resourceFormat = ToDXGIFormat(desc.format);
		DXGI_FORMAT dsvFormat = ToDx11DepthTextureFormat(desc, false);
		DXGI_FORMAT srvFormat = ToDx11DepthSrvFormat(desc);
		if (isDepth) {
			resourceFormat = ToDx11DepthTextureFormat(desc, wantsSrv);
		}

		// ── Textures 3D volumétriques (VoxelAO, LUT couleur 3D…) ─────────────────
		// DX11 EXIGE ID3D11Texture3D : créer une Texture2D avec depth>1 puis faire un
		// UpdateSubresource du volume -> box profondeur invalide -> DEVICE REMOVED
		// (cause du « blanc » DX11). On crée ici la vraie ressource 3D + SRV/UAV 3D.
		if (desc.type == NkTextureType::NK_TextureType_Tex_3D || desc.depth > 1) {
			uint32 mip3 = desc.mipLevels;
			if (mip3 == 0) {
				mip3 = 1;
				uint32 dmax = math::NkMax(desc.width, math::NkMax(desc.height, desc.depth));
				while (dmax > 1) {
					dmax >>= 1;
					++mip3;
				}
			}
			D3D11_TEXTURE3D_DESC t3{};
			t3.Width = desc.width;
			t3.Height = desc.height;
			t3.Depth = math::NkMax(1u, desc.depth);
			t3.MipLevels = mip3;
			t3.Format = resourceFormat;
			t3.Usage = D3D11_USAGE_DEFAULT;
			if (wantsSrv)
				t3.BindFlags |= D3D11_BIND_SHADER_RESOURCE;
			if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target))
				t3.BindFlags |= D3D11_BIND_RENDER_TARGET;
			if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Unordered_Access))
				t3.BindFlags |= D3D11_BIND_UNORDERED_ACCESS;
			if (mip3 != 1 && (t3.BindFlags & D3D11_BIND_RENDER_TARGET))
				t3.MiscFlags |= D3D11_RESOURCE_MISC_GENERATE_MIPS;

			D3D11_SUBRESOURCE_DATA i3{};
			D3D11_SUBRESOURCE_DATA *pI3 = nullptr;
			if (desc.initialData) {
				i3.pSysMem = desc.initialData;
				// Blocs compris : `width * octets-par-pixel` rendait 0 sur BC/ETC2/ASTC.
				i3.SysMemPitch = desc.rowPitch > 0 ? desc.rowPitch : NkFormatRowPitch(desc.format, desc.width);
				i3.SysMemSlicePitch =
					i3.SysMemPitch * NkFormatRowCount(desc.format, desc.height); // pas entre 2 tranches Z
				pI3 = &i3;
			}
			ID3D11Texture3D *vtex = nullptr;
			HRESULT hr3 = mDevice->CreateTexture3D(&t3, pI3, &vtex);
			NK_DX11_CHECK(hr3, "CreateTexture3D");
			if (FAILED(hr3) || !vtex)
				return {};
			NkDX11Texture t3o;
			t3o.tex3d = vtex;
			t3o.desc = desc;
			if (t3.BindFlags & D3D11_BIND_SHADER_RESOURCE) {
				D3D11_SHADER_RESOURCE_VIEW_DESC sd{};
				sd.Format = ToDXGIFormat(desc.format);
				sd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE3D;
				sd.Texture3D.MipLevels = t3.MipLevels;
				hr3 = mDevice->CreateShaderResourceView(vtex, &sd, &t3o.srv);
				NK_DX11_CHECK(hr3, "CreateShaderResourceView(3D)");
			}
			if (t3.BindFlags & D3D11_BIND_UNORDERED_ACCESS) {
				D3D11_UNORDERED_ACCESS_VIEW_DESC ud{};
				ud.Format = ToDXGIFormat(desc.format, true);
				ud.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE3D;
				ud.Texture3D.WSize = t3.Depth;
				hr3 = mDevice->CreateUnorderedAccessView(vtex, &ud, &t3o.uav);
				NK_DX11_CHECK(hr3, "CreateUnorderedAccessView(3D)");
			}
			uint64 hid = NextId();
			mTextures[hid] = t3o;
			NkTextureHandle h;
			h.id = hid;
			return h;
		}

		D3D11_TEXTURE2D_DESC td{};
		td.Width = desc.width;
		td.Height = desc.height;
		// mipLevels==0 => chaine complete (floor(log2(maxDim))+1), comme DX12/VK/GL.
		// (avant : 0 -> 1 mip seulement, ce qui empechait les mipmaps -> aliasing.)
		uint32 mipCount = desc.mipLevels;
		if (mipCount == 0) {
			mipCount = 1;
			uint32 d = desc.width > desc.height ? desc.width : desc.height;
			while (d > 1) {
				d >>= 1;
				++mipCount;
			}
		}
		td.MipLevels = mipCount;
		// Texture avec données initiales ET plusieurs mips : on ne fournit QUE le mip de
		// base (1 subresource). DX11 exige sinon une SUBRESOURCE_DATA par mip → erreur
		// "pInitialData[k].SysMemPitch cannot be 0" → CreateTexture2D échoue (ex. awesomeface
		// → face de cube sans texture). Solution : créer avec GENERATE_MIPS (→ RENDER_TARGET),
		// sans données au create, puis uploader le mip 0 et générer les mips sur le GPU.
		const bool genMips = (desc.initialData != nullptr) && mipCount > 1 && !isDepth;
		td.ArraySize = math::NkMax(1u, desc.arrayLayers);
		td.Format = resourceFormat;
		td.SampleDesc.Count = (UINT)math::NkMax(1u, (uint32)desc.samples);
		td.SampleDesc.Quality = 0;
		td.Usage = D3D11_USAGE_DEFAULT;
		if (wantsSrv)
			td.BindFlags |= D3D11_BIND_SHADER_RESOURCE;
		if (genMips)
			td.BindFlags |= D3D11_BIND_RENDER_TARGET; // requis pour GenerateMips
		if (!isDepth && NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Render_Target))
			td.BindFlags |= D3D11_BIND_RENDER_TARGET;
		if (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Depth_Stencil))
			td.BindFlags |= D3D11_BIND_DEPTH_STENCIL;
		if (!isDepth && NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Unordered_Access))
			td.BindFlags |= D3D11_BIND_UNORDERED_ACCESS;

		if (td.SampleDesc.Count > 1) {
			UINT qualityLevels = 0;
			mDevice->CheckMultisampleQualityLevels(td.Format, td.SampleDesc.Count, &qualityLevels);
			if (qualityLevels == 0) {
				td.SampleDesc.Count = 1;
				td.SampleDesc.Quality = 0;
			} else {
				td.SampleDesc.Quality = (UINT)math::NkMin<uint32>(mMsaaQuality, qualityLevels - 1);
			}
		}

		if (td.MipLevels != 1 && (td.BindFlags & D3D11_BIND_RENDER_TARGET))
			td.MiscFlags |= D3D11_RESOURCE_MISC_GENERATE_MIPS;
		if (desc.type == NkTextureType::NK_TextureType_Cube || desc.type == NkTextureType::NK_TextureType_Cube_Array)
			td.MiscFlags |= D3D11_RESOURCE_MISC_TEXTURECUBE;

		D3D11_SUBRESOURCE_DATA initData{};
		D3D11_SUBRESOURCE_DATA *pInit = nullptr;
		// En mode genMips, NE PAS passer de données au create (upload + GenerateMips après).
		if (desc.initialData && !genMips) {
			initData.pSysMem = desc.initialData;
			initData.SysMemPitch = desc.rowPitch > 0 ? desc.rowPitch : NkFormatRowPitch(desc.format, desc.width);
			initData.SysMemSlicePitch = initData.SysMemPitch * NkFormatRowCount(desc.format, desc.height);
			pInit = &initData;
		}

		ID3D11Texture2D *tex = nullptr;
		HRESULT hr = mDevice->CreateTexture2D(&td, pInit, &tex);
		NK_DX11_CHECK(hr, "CreateTexture2D");
		if (FAILED(hr) || !tex) {
			return {};
		}

		NkDX11Texture t;
		t.tex = tex;
		t.desc = desc;

		if (td.BindFlags & D3D11_BIND_SHADER_RESOURCE) {
			D3D11_SHADER_RESOURCE_VIEW_DESC sd{};
			if (NkFormatIsDepth(desc.format)) {
				sd.Format = srvFormat;
			} else {
				sd.Format = ToDXGIFormat(desc.format);
			}
			if (desc.type == NkTextureType::NK_TextureType_Cube) {
				sd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
				sd.TextureCube.MipLevels = td.MipLevels;
			} else {
				sd.ViewDimension = desc.samples > NkSampleCount::NK_SampleCount_S1 ? D3D11_SRV_DIMENSION_TEXTURE2DMS
																	   : D3D11_SRV_DIMENSION_TEXTURE2D;
				sd.Texture2D.MipLevels = td.MipLevels;
			}
			hr = mDevice->CreateShaderResourceView(tex, &sd, &t.srv);
			NK_DX11_CHECK(hr, "CreateShaderResourceView");
		}
		if (td.BindFlags & D3D11_BIND_RENDER_TARGET) {
			hr = mDevice->CreateRenderTargetView(tex, nullptr, &t.rtv);
			NK_DX11_CHECK(hr, "CreateRenderTargetView");
		}
		if (td.BindFlags & D3D11_BIND_DEPTH_STENCIL) {
			D3D11_DEPTH_STENCIL_VIEW_DESC dd{};
			dd.Format = dsvFormat;
			dd.ViewDimension =
				desc.samples > NkSampleCount::NK_SampleCount_S1 ? D3D11_DSV_DIMENSION_TEXTURE2DMS : D3D11_DSV_DIMENSION_TEXTURE2D;
			hr = mDevice->CreateDepthStencilView(tex, &dd, &t.dsv);
			NK_DX11_CHECK(hr, "CreateDepthStencilView");
		}
		if (td.BindFlags & D3D11_BIND_UNORDERED_ACCESS) {
			hr = mDevice->CreateUnorderedAccessView(tex, nullptr, &t.uav);
			NK_DX11_CHECK(hr, "CreateUnorderedAccessView");
		}

		// genMips : uploader le mip 0 puis générer la chaîne de mips sur le GPU.
		if (genMips && t.srv) {
			uint32 pitch = desc.rowPitch > 0 ? desc.rowPitch : NkFormatRowPitch(desc.format, desc.width);
			mContext->UpdateSubresource(tex, 0, nullptr, desc.initialData, pitch,
										pitch * NkFormatRowCount(desc.format, desc.height));
			// ⚠️ `GenerateMips` ne fonctionne PAS sur un format par blocs : le
			// materiel ne sait pas filtrer des blocs compresses. Un actif cuit
			// porte ses mips, il ne passe donc jamais par ici — et si un appelant
			// le demandait quand meme, il faut qu'il le sache.
			if (NkFormatIsBlockCompressed(desc.format))
				logger.Warnf("[NkRHI_DX11] GenerateMips sur un format par blocs : ignore (les mips d'un "
							 "actif compresse se CUISENT, le GPU ne peut pas les generer)\n");
			else
				mContext->GenerateMips(t.srv);
		}

		uint64 hid = NextId();
		mTextures[hid] = t;
		NkTextureHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX11Device::DestroyTexture(NkTextureHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mTextures.Find(h.id);
		if (!it)
			return;
		if (!it->isSwapchain) {
			NK_DX11_SAFE(it->tex);
			NK_DX11_SAFE(it->tex3d);
			NK_DX11_SAFE(it->srv);
			NK_DX11_SAFE(it->rtv);
			NK_DX11_SAFE(it->dsv);
			NK_DX11_SAFE(it->uav);
		}
		mTextures.Erase(h.id);
		++mGenerationDestructions; // (trr23) les jeux et framebuffers qui la liaient seront reverifies
		h.id = 0;
	}

	bool NkDirectX11Device::WriteTexture(NkTextureHandle t, const void *p, uint32 rp) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &desc = it->desc;
		uint32 pitch = rp > 0 ? rp : NkFormatRowPitch(desc.format, desc.width);
		// Resource() = tex 2D OU tex3d (volume). SlicePitch = pitch*height (plan/tranche Z).
		mContext->UpdateSubresource(it->Resource(), 0, nullptr, p, pitch, pitch * desc.height);
		return true;
	}

	bool NkDirectX11Device::WriteTextureRegion(NkTextureHandle t, const void *p, uint32 x, uint32 y, uint32 z, uint32 w,
											   uint32 h, uint32 d2, uint32 mip, uint32 layer, uint32 rp) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		auto &desc = it->desc;
		uint32 pitch = rp > 0 ? rp : NkFormatRowPitch(desc.format, w);
		D3D11_BOX box{x, y, z, x + w, y + h, z + d2};
		uint32 sub = D3D11CalcSubresource(mip, layer, desc.mipLevels ? desc.mipLevels : 1);
		// (15/12/2026, rendu-tr-socle-12) LES DERNIERS NIVEAUX D'UNE TEXTURE PAR BLOCS RESTAIENT NOIRS. D3D11 refuse, sans
		// erreur rendue, une zone dont les bords ne tombent pas sur un bloc : les niveaux 2x2 et 1x1 d'un actif cuit (BC1 a
		// BC7) n'etaient jamais ecrits et valaient zero. Vu de loin, ou ces niveaux servent, le gazon devenait une bande
		// noire a l'horizon (DirectX 11 seul). La zone va jusqu'au bord du bloc, comme la taille physique du niveau.
		if (NkFormatIsBlockCompressed(desc.format)) {
			uint32 bw = 1, bh = 1;
			NkFormatBlockDim(desc.format, bw, bh);
			box.right = (box.right + bw - 1) / bw * bw;
			box.bottom = (box.bottom + bh - 1) / bh * bh;
		}
		mContext->UpdateSubresource(it->Resource(), sub, &box, p, pitch, pitch * h); // Resource() = 2D ou 3D
		return true;
	}

	bool NkDirectX11Device::GenerateMipmaps(NkTextureHandle t, NkFilter) {
		auto it = mTextures.Find(t.id);
		if (!it)
			return false;
		if (it->srv)
			mContext->GenerateMips(it->srv);
		return true;
	}

	// =============================================================================
	// Samplers
	// =============================================================================
	NkSamplerHandle NkDirectX11Device::CreateSampler(const NkSamplerDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		D3D11_SAMPLER_DESC sd{};
		// Anisotrope si maxAnisotropy>1 : anti-aliasing a angle rasant (sols, etc.).
		// Avec mipmaps, l'anisotrope echantillonne le long du footprint -> rendu
		// propre identique a OpenGL (qui honore deja GL_TEXTURE_MAX_ANISOTROPY).
		if (!d.compareEnable && d.maxAnisotropy > 1.f)
			sd.Filter = D3D11_FILTER_ANISOTROPIC;
		else
			sd.Filter = ToDX11Filter(d.magFilter, d.minFilter, d.mipFilter, d.compareEnable);
		sd.AddressU = ToDX11Address(d.addressU);
		sd.AddressV = ToDX11Address(d.addressV);
		sd.AddressW = ToDX11Address(d.addressW);
		sd.MipLODBias = d.mipLodBias;
		sd.MaxAnisotropy = (UINT)d.maxAnisotropy;
		sd.ComparisonFunc = d.compareEnable ? ToDX11Compare(d.compareOp) : D3D11_COMPARISON_NEVER;
		sd.MinLOD = d.minLod;
		sd.MaxLOD = d.maxLod;
		ID3D11SamplerState *ss = nullptr;
		mDevice->CreateSamplerState(&sd, &ss);
		uint64 hid = NextId();
		mSamplers[hid] = {ss};
		NkSamplerHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX11Device::DestroySampler(NkSamplerHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mSamplers.Find(h.id);
		if (!it)
			return;
		NK_DX11_SAFE(it->ss);
		mSamplers.Erase(h.id);
		++mGenerationDestructions; // (trr23)
		h.id = 0;
	}

	// =============================================================================
	// Shaders (compilation HLSL runtime avec D3DCompile)
	// =============================================================================
	NkShaderHandle NkDirectX11Device::CreateShader(const NkShaderDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		NkDX11Shader sh;
		for (uint32 i = 0; i < desc.stages.Size(); i++) {
			auto &s = desc.stages[i];
			const char *src = s.hlslSource;
			if (!src) {
				NK_DX11_ERR("DX11 shader: manque le source HLSL (stage %d)\n", i);
				continue;
			}

			const char *target = nullptr;
			const char *entry = s.entryPoint ? s.entryPoint : "main";
			switch (s.stage) {
				case NkShaderStage::NK_SLStage_Vertex:
					target = "vs_5_0";
					break;
				case NkShaderStage::NK_SLStage_Fragment:
					target = "ps_5_0";
					break;
				case NkShaderStage::NK_SLStage_Compute:
					target = "cs_5_0";
					break;
				case NkShaderStage::NK_SLStage_Geometry:
					target = "gs_5_0";
					break;
				default:
					continue;
			}

			ID3DBlob *code = nullptr;
			ID3DBlob *err = nullptr;
			// ── CACHE DXBC ───────────────────────────────────────────────────────────
			// D3DCompile des gros shaders (PBR/Toon/Anime ~10-22KB, boucles d'ombre) prend
			// 20-30s CHACUN. On cache le bytecode DXBC compilé (clé = hash du HLSL) pour ne
			// compiler qu'UNE seule fois : les runs suivants rechargent le DXBC instantanément.
			const NkString dxbcFmt = NkString("dxbc_") + target; // ex. dxbc_vs_5_0
			const uint64 dxbcKey = NkShaderCache::ComputeKey(NkString(src), s.stage, dxbcFmt);
			{
				auto cachedDxbc = NkShaderCache::Global().Load(dxbcKey);
				if (cachedDxbc.success && !cachedDxbc.binary.IsEmpty()) {
					if (SUCCEEDED(D3DCreateBlob(cachedDxbc.binary.Size(), &code)) && code)
						memcpy(code->GetBufferPointer(), cachedDxbc.binary.Data(), cachedDxbc.binary.Size());
				}
			}
			if (!code) {
				// SKIP_OPTIMIZATION : clang-mingw ne définit PAS `_DEBUG` (macro MSVC) ; sans
				// ça fxc optimise/déroule les gros shaders → compile 30-40s. PAS de
				// PREFER_FLOW_CONTROL (inutile avec NkSL→HLSL : pas de gradient en boucle).
				UINT flags = D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_SKIP_OPTIMIZATION;
#ifdef _DEBUG
				flags |= D3DCOMPILE_DEBUG;
#endif
				HRESULT hr = D3DCompile(src, (SIZE_T)strlen(src), nullptr, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
										entry, target, flags, 0, &code, &err);
				if (FAILED(hr)) {
					if (err) {
						NK_DX11_ERR("Shader error: %s\n", (char *)err->GetBufferPointer());
						err->Release();
						err = nullptr;
					}
					NK_DX11_ERR("CreateShader ABANDONNE (stage %u, hr=0x%X) : aucun handle ne sera rendu.\n",
								(unsigned)s.stage, (unsigned)hr);
					// 🔴 ON ABANDONNE LE SHADER ENTIER. Ici se tenait un `continue`,
					// et c'est lui qui a coute le plus cher de la semaine : l'etage
					// refuse etait SAUTE, la boucle continuait, et la fonction rendait
					// un handle PARFAITEMENT VALIDE pour un shader ampute. Le pipeline
					// se declarait ensuite `pipeline_valid=1`.
					//
					// Ce que ca a produit, mesure le 2026-09-07 : `shadowalpha.frag`
					// refuse par le pilote (`error X3004: undeclared identifier
					// 'gl_fragcoord'`), donc l'ombre proportionnelle MORTE sur DX11 —
					// un objet a 12 % d'opacite y projetait une ombre pleine — et
					// Rodolf reglait un parametre inerte sans que rien ne l'en avertisse.
					// Le defaut de generation s'est corrige en cinquante lignes ; ce
					// `continue` est la raison pour laquelle personne ne l'avait vu.
					//
					// ⚠️ DX11 etait le SEUL des quatre dorsaux a faire ca : OpenGL,
					// Vulkan et DX12 rendent tous `{}` sur echec de compilation. Ce
					// n'est donc pas un changement de contrat, c'est un alignement sur
					// le contrat que les trois autres respectaient deja.
					//
					// On libere ce que les etages precedents ont deja cree, sinon
					// l'abandon fuit des objets COM que plus personne ne detient.
					NK_DX11_SAFE(sh.vs);
					NK_DX11_SAFE(sh.ps);
					NK_DX11_SAFE(sh.cs);
					NK_DX11_SAFE(sh.gs);
					NK_DX11_SAFE(sh.vsBlob);
					if (code)
						code->Release();
					return {};
				}
				// Sauver le DXBC compilé (réutilisé aux prochains runs).
				NkShaderConvertResult toCache;
				toCache.success = true;
				toCache.binary.Resize((uint32)code->GetBufferSize());
				memcpy(toCache.binary.Data(), code->GetBufferPointer(), code->GetBufferSize());
				NkShaderCache::Global().Save(dxbcKey, toCache);
			}

			switch (s.stage) {
				case NkShaderStage::NK_SLStage_Vertex:
					mDevice->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &sh.vs);
					sh.vsBlob = code;
					code = nullptr; // garder le blob pour InputLayout
					break;
				case NkShaderStage::NK_SLStage_Fragment:
					mDevice->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &sh.ps);
					break;
				case NkShaderStage::NK_SLStage_Compute:
					mDevice->CreateComputeShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &sh.cs);
					break;
				case NkShaderStage::NK_SLStage_Geometry:
					mDevice->CreateGeometryShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &sh.gs);
					break;
				default:
					break;
			}
			if (err)
				err->Release();
			if (code)
				code->Release();
		}
		uint64 hid = NextId();
		mShaders[hid] = sh;
		NkShaderHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX11Device::DestroyShader(NkShaderHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mShaders.Find(h.id);
		if (!it)
			return;
		NK_DX11_SAFE(it->vs);
		NK_DX11_SAFE(it->ps);
		NK_DX11_SAFE(it->cs);
		NK_DX11_SAFE(it->gs);
		NK_DX11_SAFE(it->vsBlob);
		mShaders.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Pipelines
	// =============================================================================
	NkPipelineHandle NkDirectX11Device::CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto sit = mShaders.Find(d.shader.id);
		if (!sit)
			return {};
		auto &sh = *sit;

		NkDX11Pipeline p;
		// AddRef : le pipeline PARTAGE les pointeurs VS/PS du shader. Sans AddRef, le
		// shutdown release p.vs PUIS sh.vs (même objet) → double-release → crash.
		p.vs = sh.vs;
		p.ps = sh.ps;
		if (p.vs)
			p.vs->AddRef();
		if (p.ps)
			p.ps->AddRef();
		p.topology = ToDX11Topology(d.topology);
		p.isCompute = false;
		for (uint32 i = 0; i < d.vertexLayout.bindings.Size(); ++i) {
			const auto &b = d.vertexLayout.bindings[i];
			if (b.binding < D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT) {
				p.vertexStrides[b.binding] = b.stride;
			}
		}

		// Input Layout
		if (sh.vsBlob && d.vertexLayout.attributes.Size() > 0) {
			NkVector<D3D11_INPUT_ELEMENT_DESC> elems(d.vertexLayout.attributes.Size());
			for (uint32 i = 0; i < d.vertexLayout.attributes.Size(); i++) {
				auto &a = d.vertexLayout.attributes[i];
				elems[i].SemanticName = a.semanticName ? a.semanticName : "TEXCOORD";
				elems[i].SemanticIndex = a.semanticIdx;
				// BUG FIX : utiliser ToDXGIFormat (mapping enum correct) au lieu d'un
				// fmtTable indexe par la valeur d'enum brute. NkGPUFormat::NK_GPUFormat_RG32_Float=23,
				// NK_GPUFormat_RGB32_Float=24 (pas 1/2) -> l'ancien fmtTable[min(fmt,15)] donnait
				// R32G32B32A32_SINT (16 octets) pour TOUS les attributs vertex. L'IA lisait
				// alors 16 octets/attribut ; pour le DERNIER sommet ca depassait le vertex
				// buffer -> DX11 renvoyait 0 -> UV=(0,0) -> dernier triangle "effondre".
				elems[i].Format = ToDXGIFormat(a.format);
				elems[i].InputSlot = a.binding;
				elems[i].AlignedByteOffset = a.offset;
				// Trouver le binding pour savoir si c'est instancé
				bool instanced = false;
				for (uint32 j = 0; j < d.vertexLayout.bindings.Size(); j++)
					if (d.vertexLayout.bindings[j].binding == a.binding) {
						instanced = d.vertexLayout.bindings[j].perInstance;
						break;
					}
				elems[i].InputSlotClass = instanced ? D3D11_INPUT_PER_INSTANCE_DATA : D3D11_INPUT_PER_VERTEX_DATA;
				elems[i].InstanceDataStepRate = instanced ? 1 : 0;
			}
			mDevice->CreateInputLayout(elems.Data(), (UINT)elems.size(), sh.vsBlob->GetBufferPointer(),
									   sh.vsBlob->GetBufferSize(), &p.il);
		}

		// Rasterizer state
		D3D11_RASTERIZER_DESC1 rd{};
		rd.FillMode = d.rasterizer.fillMode == NkFillMode::NK_FillMode_Solid ? D3D11_FILL_SOLID : D3D11_FILL_WIREFRAME;
		rd.CullMode = d.rasterizer.cullMode == NkCullMode::NK_CullMode_None	  ? D3D11_CULL_NONE
					  : d.rasterizer.cullMode == NkCullMode::NK_CullMode_Front ? D3D11_CULL_FRONT
																	  : D3D11_CULL_BACK;
		// ⚠️ RECALIBRAGE D'ENROULEMENT (essai groupe 1), CALQUE SUR CELUI DE VULKAN.
		// Le sens d'enroulement se determine sur l'AIRE SIGNEE en coordonnees de
		// framebuffer. Negativer Y en sortie du nuanceur de sommets en inverse le
		// signe -- exactement comme le viewport a hauteur negative de Vulkan, qui
		// est deja compense ici (NkVulkanDevice.cpp:1735, meme raison, meme place).
		// DX portait donc la MEME inversion, mais IMPLICITE, dans la negation du
		// generateur. La negation retiree, elle doit devenir EXPLICITE, sinon DX
		// cesse d'enrouler comme GL -- qui, lui, negate toujours.
		// Ce n'est PAS une compensation neuve : c'est la meme convention que Vulkan
		// declare deja, rendue visible sur le dorsal qui la portait en cachette.

		rd.FrontCounterClockwise = d.rasterizer.frontFace != NkFrontFace::NK_FrontFace_CCW;
		rd.DepthClipEnable = d.rasterizer.depthClip;
		rd.ScissorEnable = d.rasterizer.scissorTest;
		rd.MultisampleEnable = d.rasterizer.multisampleEnable;
		rd.DepthBias = (INT)d.rasterizer.depthBiasConst;
		rd.SlopeScaledDepthBias = d.rasterizer.depthBiasSlope;
		rd.DepthBiasClamp = d.rasterizer.depthBiasClamp;
		mDevice->CreateRasterizerState1(&rd, &p.rs);

		// Depth stencil
		D3D11_DEPTH_STENCIL_DESC dsd{};
		dsd.DepthEnable = d.depthStencil.depthTestEnable;
		dsd.DepthWriteMask = d.depthStencil.depthWriteEnable ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
		dsd.DepthFunc = ToDX11Compare(d.depthStencil.depthCompareOp);
		dsd.StencilEnable = d.depthStencil.stencilEnable;
		auto conv = [&](const NkStencilOpState &s) -> D3D11_DEPTH_STENCILOP_DESC {
			return {ToDX11StencilOp(s.failOp), ToDX11StencilOp(s.depthFailOp), ToDX11StencilOp(s.passOp),
					ToDX11Compare(s.compareOp)};
		};
		dsd.FrontFace = conv(d.depthStencil.front);
		dsd.BackFace = conv(d.depthStencil.back);
		mDevice->CreateDepthStencilState(&dsd, &p.dss);

		// Blend
		D3D11_BLEND_DESC1 bsd{};
		bsd.AlphaToCoverageEnable = d.blend.alphaToCoverage;
		bsd.IndependentBlendEnable = d.blend.attachments.Size() > 1;
		for (uint32 i = 0; i < d.blend.attachments.Size(); i++) {
			auto &a = d.blend.attachments[i];
			bsd.RenderTarget[i].BlendEnable = a.blendEnable;
			bsd.RenderTarget[i].SrcBlend = ToDX11Blend(a.srcColor);
			bsd.RenderTarget[i].DestBlend = ToDX11Blend(a.dstColor);
			bsd.RenderTarget[i].BlendOp = ToDX11BlendOp(a.colorOp);
			bsd.RenderTarget[i].SrcBlendAlpha = ToDX11Blend(a.srcAlpha);
			bsd.RenderTarget[i].DestBlendAlpha = ToDX11Blend(a.dstAlpha);
			bsd.RenderTarget[i].BlendOpAlpha = ToDX11BlendOp(a.alphaOp);
			bsd.RenderTarget[i].RenderTargetWriteMask = a.colorWriteMask & 0xF;
		}
		mDevice->CreateBlendState1(&bsd, &p.bs);

		uint64 hid = NextId();
		mPipelines[hid] = p;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	NkPipelineHandle NkDirectX11Device::CreateComputePipeline(const NkComputePipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		auto sit = mShaders.Find(d.shader.id);
		if (!sit)
			return {};
		NkDX11Pipeline p;
		p.cs = sit->cs;
		p.isCompute = true;
		if (p.cs)
			p.cs->AddRef(); // partagé avec le shader → AddRef (cf. CreateGraphicsPipeline)
		uint64 hid = NextId();
		mPipelines[hid] = p;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX11Device::DestroyPipeline(NkPipelineHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mPipelines.Find(h.id);
		if (!it)
			return;
		NK_DX11_SAFE(it->vs);
		NK_DX11_SAFE(it->ps);
		NK_DX11_SAFE(it->cs); // refs AddRef'd à la création
		NK_DX11_SAFE(it->il);
		NK_DX11_SAFE(it->rs);
		NK_DX11_SAFE(it->dss);
		NK_DX11_SAFE(it->bs);
		mPipelines.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Render Passes & Framebuffers
	// =============================================================================
	NkRenderPassHandle NkDirectX11Device::CreateRenderPass(const NkRenderPassDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mRenderPasses[hid] = {d};
		NkRenderPassHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX11Device::DestroyRenderPass(NkRenderPassHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mRenderPasses.Erase(h.id);
		h.id = 0;
	}

	NkFramebufferHandle NkDirectX11Device::CreateFramebuffer(const NkFramebufferDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		NkDX11Framebuffer fb;
		fb.w = d.width;
		fb.h = d.height;
		for (uint32 i = 0; i < d.colorAttachments.Size(); i++) {
			auto it = mTextures.Find(d.colorAttachments[i].id);
			if (it) {
				fb.colorTexIds[fb.rtvCount] = d.colorAttachments[i].id; // (trr23)
				fb.rtvs[fb.rtvCount++] = it->rtv;
			}
		}
		if (d.depthAttachment.IsValid()) {
			auto it = mTextures.Find(d.depthAttachment.id);
			if (it) {
				fb.dsv = it->dsv;
				fb.depthTexId = d.depthAttachment.id; // (trr23)
			}
		}
		fb.generation = mGenerationDestructions; // (trr23) verifie a sa creation
		uint64 hid = NextId();
		mFramebuffers[hid] = fb;
		NkFramebufferHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX11Device::DestroyFramebuffer(NkFramebufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mFramebuffers.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Descriptor Sets
	// =============================================================================
	NkDescSetHandle NkDirectX11Device::CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mDescLayouts[hid] = {d};
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX11Device::DestroyDescriptorSetLayout(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mDescLayouts.Erase(h.id);
		h.id = 0;
	}

	NkDescSetHandle NkDirectX11Device::AllocateDescriptorSet(NkDescSetHandle layoutHandle) {
		threading::NkScopedLockMutex lock(mMutex);
		NkDX11DescSet ds;
		ds.layoutId = layoutHandle.id;
		uint64 hid = NextId();
		mDescSets[hid] = ds;
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX11Device::FreeDescriptorSet(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mDescSets.Erase(h.id);
		h.id = 0;
	}

	void NkDirectX11Device::UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 n) {
		threading::NkScopedLockMutex lock(mMutex);
		for (uint32 i = 0; i < n; i++) {
			auto &w = writes[i];
			auto sit = mDescSets.Find(w.set.id);
			if (!sit)
				continue;
			auto &ds = *sit;
			// Trouver ou créer le slot
			NkDX11DescSet::Slot *slot = nullptr;
			for (uint32 j = 0; j < ds.count; j++)
				if (ds.slots[j].slot == w.binding) {
					slot = &ds.slots[j];
					break;
				}
			if (!slot) {
				if (ds.count >= NkDX11DescSet::kMaxSlots) // (trr19) garde : jamais hors du tableau
					continue;
				slot = &ds.slots[ds.count++];
				slot->slot = w.binding;
			}
			slot->type = w.type;
			if (w.buffer.IsValid()) {
				auto bit = mBuffers.Find(w.buffer.id);
				if (bit) {
					slot->kind = NkDX11DescSet::Slot::NK_Slot_Buffer;
					slot->buf = bit->buf;
					// Storage buffer : on stocke aussi ses vues RAW pour pouvoir
					// le binder en SRV (VS/PS skinning) ou UAV (compute).
					slot->srv = bit->srv;
					slot->uav = bit->uav;
					slot->bufId = w.buffer.id; // (trr23) d'ou viennent ces pointeurs
					slot->texId = 0;
				}
			}
			if (w.texture.IsValid()) {
				auto tit = mTextures.Find(w.texture.id);
				if (tit) {
					slot->srv = tit->srv;
					slot->uav = tit->uav;
					slot->texId = w.texture.id; // (trr23)
					slot->bufId = 0;
					slot->kind = slot->ss ? NkDX11DescSet::Slot::NK_Slot_Texture_And_Sampler : NkDX11DescSet::Slot::NK_Slot_Texture;
				}
			}
			if (w.sampler.IsValid()) {
				auto sit2 = mSamplers.Find(w.sampler.id);
				if (sit2) {
					slot->ss = sit2->ss;
					slot->sampId = w.sampler.id; // (trr23)
					slot->kind = slot->srv ? NkDX11DescSet::Slot::NK_Slot_Texture_And_Sampler : NkDX11DescSet::Slot::NK_Slot_Sampler;
				}
			}
		}
	}

	void NkDirectX11Device::ApplyDescSet(uint64 id) {
		auto it = mDescSets.Find(id);
		if (!it)
			return;
		if (it->generation != mGenerationDestructions) { // (trr23) jamais une vue d'une ressource detruite
			threading::NkScopedLockMutex lock(mMutex);
			VerifierJeu(*it);
		}
		for (uint32 i = 0; i < it->count; i++) {
			auto &s = it->slots[i];
			switch (s.kind) {
				case NkDX11DescSet::Slot::NK_Slot_Buffer:
					if (s.type == NkDescriptorType::NK_DescriptorType_Uniform_Buffer) {
						mContext->VSSetConstantBuffers(s.slot, 1, &s.buf);
						mContext->PSSetConstantBuffers(s.slot, 1, &s.buf);
						mContext->CSSetConstantBuffers(s.slot, 1, &s.buf);
					} else if ((s.type == NkDescriptorType::NK_DescriptorType_Storage_Buffer ||
								s.type == NkDescriptorType::NK_DescriptorType_Storage_Buffer_Dynamic) &&
							   s.srv) {
						// Storage buffer lu en graphics (skinning) -> SRV VS/PS a
						// t0 (le ByteAddressBuffer du converter est toujours t0).
						ID3D11ShaderResourceView *srvBones = s.srv;
						mContext->VSSetShaderResources(0, 1, &srvBones);
						mContext->PSSetShaderResources(0, 1, &srvBones);
					} else if (s.uav) {
						mContext->CSSetUnorderedAccessViews(s.slot, 1, &s.uav, nullptr);
					}
					break;
				case NkDX11DescSet::Slot::NK_Slot_Texture:
					mContext->VSSetShaderResources(s.slot, 1, &s.srv);
					mContext->PSSetShaderResources(s.slot, 1, &s.srv);
					mContext->CSSetShaderResources(s.slot, 1, &s.srv);
					break;
				case NkDX11DescSet::Slot::NK_Slot_Sampler:
					mContext->VSSetSamplers(s.slot, 1, &s.ss);
					mContext->PSSetSamplers(s.slot, 1, &s.ss);
					mContext->CSSetSamplers(s.slot, 1, &s.ss);
					break;
				case NkDX11DescSet::Slot::NK_Slot_Texture_And_Sampler:
					mContext->VSSetShaderResources(s.slot, 1, &s.srv);
					mContext->PSSetShaderResources(s.slot, 1, &s.srv);
					mContext->CSSetShaderResources(s.slot, 1, &s.srv);
					mContext->VSSetSamplers(s.slot, 1, &s.ss);
					mContext->PSSetSamplers(s.slot, 1, &s.ss);
					mContext->CSSetSamplers(s.slot, 1, &s.ss);
					break;
				default:
					break;
			}
		}
	}

	void NkDirectX11Device::ApplyPipeline(uint64 id) {
		auto it = mPipelines.Find(id);
		if (!it)
			return;
		auto &p = *it;
		if (p.isCompute) {
			mContext->CSSetShader(p.cs, nullptr, 0);
			return;
		}
		mContext->VSSetShader(p.vs, nullptr, 0);
		mContext->PSSetShader(p.ps, nullptr, 0);
		if (p.il)
			mContext->IASetInputLayout(p.il);
		if (p.rs)
			mContext->RSSetState(p.rs);
		if (p.dss)
			mContext->OMSetDepthStencilState(p.dss, 0);
		if (p.bs) {
			float factors[4] = {0, 0, 0, 0};
			mContext->OMSetBlendState(p.bs, factors, 0xFFFFFFFF);
		}
		mContext->IASetPrimitiveTopology(p.topology);
	}

	// =============================================================================
	// Command Buffer
	// =============================================================================
	NkICommandBuffer *NkDirectX11Device::CreateCommandBuffer(NkCommandBufferType t) {
		return nkentseu::memory::NkGetDefaultAllocator().New<NkDirectX11CommandBuffer>(this, t);
	}

	void NkDirectX11Device::DestroyCommandBuffer(NkICommandBuffer *&cb) {
		nkentseu::memory::NkGetDefaultAllocator().Delete(cb);
		cb = nullptr;
	}

	// =============================================================================
	// Submit
	// =============================================================================
	void NkDirectX11Device::Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) {
		for (uint32 i = 0; i < n; i++) {
			auto *dx = dynamic_cast<NkDirectX11CommandBuffer *>(cbs[i]);
			if (dx)
				dx->Execute(this);
		}
		VerifierRetrait("Submit (ExecuteCommandList)", S_OK); // (trr23) un retrait du peripherique ne reste pas muet
		if (fence.IsValid()) {
			auto it = mFences.Find(fence.id);
			if (it)
				it->signaled = true;
		}
	}

	void NkDirectX11Device::SubmitAndPresent(NkICommandBuffer *cb) {
		Submit(&cb, 1, {});
		if (!mSwapchain)
			return;
		const UINT syncInterval = mVsync ? 1u : 0u;
		const UINT flags = (!mVsync && mAllowTearing) ? DXGI_PRESENT_ALLOW_TEARING : 0u;
		SonderFond();
		HRESULT phr = mSwapchain->Present(syncInterval, flags);
		VerifierRetrait("Present", phr); // (trr23) lu, jamais ignore
		// DIAG gated (NK_DX11_PRESENT_DIAG) : log si Present ne renvoie pas S_OK
		// (DXGI_STATUS_OCCLUDED=0x087A0001, DEVICE_REMOVED=0x887A0005...) + la taille
		// courante -> sert à diagnostiquer le "figeage après maximize" (occlusion).
		static int sPdiag = -1;
		if (sPdiag == -1) {
			const char *v = getenv("NK_DX11_PRESENT_DIAG");
			sPdiag = (v && v[0] && v[0] != '0') ? 1 : 0;
		}
		if (sPdiag && phr != S_OK) {
			NK_DX11_LOG("Present hr=0x%08X size=%ux%u sync=%u (OCCLUDED=0x087A0001)\n", (unsigned)phr, mWidth, mHeight,
						syncInterval);
		}
	}

	NkGPUFormat NkDirectX11Device::GetSwapchainFormat() const {
		// NK_DX11_FORMAT_ANCIEN=1 : CONTRE-EPREUVE, le mot faux d'avant le 16/12/2026
		static const bool sAncien = [] {
			const char *v = getenv("NK_DX11_FORMAT_ANCIEN");
			return v && v[0] == '1';
		}();
		return sAncien ? NkGPUFormat::NK_GPUFormat_BGRA8_SRGB : NkGPUFormat::NK_GPUFormat_BGRA8_Unorm;
	}

	// (16/12/2026, nkcraft-textures-5) NK_DX11_FOND=<fichier> et NK_DX11_FOND_IMAGE=<n> : l'image n telle qu'elle part a l'ecran,
	// relue dans la chaine d'echange avant sa presentation (« largeur hauteur », puis les octets BGRA). Sans la variable : rien.
	void NkDirectX11Device::SonderFond() {
		static const char *const sFichier = getenv("NK_DX11_FOND");
		if (!sFichier || !sFichier[0])
			return;
		static const char *const sQuand = getenv("NK_DX11_FOND_IMAGE");
		static int sReste = sQuand ? atoi(sQuand) : 60;
		if (sReste < 0 || sReste-- > 0)
			return;
		ID3D11Texture2D *bb = nullptr, *lu = nullptr;
		if (FAILED(mSwapchain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&bb)) || !bb)
			return;
		D3D11_TEXTURE2D_DESC d{};
		bb->GetDesc(&d);
		d.Usage = D3D11_USAGE_STAGING;
		d.BindFlags = 0;
		d.MiscFlags = 0;
		d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
		D3D11_MAPPED_SUBRESOURCE m{};
		if (SUCCEEDED(mDevice->CreateTexture2D(&d, nullptr, &lu)) && lu) {
			mContext->CopyResource(lu, bb);
			if (SUCCEEDED(mContext->Map(lu, 0, D3D11_MAP_READ, 0, &m))) {
				if (FILE *f = fopen(sFichier, "wb")) {
					fprintf(f, "%u %u\n", d.Width, d.Height);
					for (UINT y = 0; y < d.Height; ++y)
						fwrite((const char *)m.pData + (size_t)y * m.RowPitch, 4u, d.Width, f);
					fclose(f);
				}
				mContext->Unmap(lu, 0);
			}
			lu->Release();
		}
		bb->Release();
	}

	// Fence (émulation CPU pour DX11)
	NkFenceHandle NkDirectX11Device::CreateFence(bool signaled) {
		uint64 hid = NextId();
		mFences[hid] = {0, signaled};
		NkFenceHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX11Device::DestroyFence(NkFenceHandle &h) {
		mFences.Erase(h.id);
		h.id = 0;
	}

	bool NkDirectX11Device::WaitFence(NkFenceHandle f, uint64) {
		auto it = mFences.Find(f.id);
		if (!it)
			return false;
		return it->signaled;
	}

	bool NkDirectX11Device::IsFenceSignaled(NkFenceHandle f) {
		auto it = mFences.Find(f.id);
		return it && it->signaled;
	}

	void NkDirectX11Device::ResetFence(NkFenceHandle f) {
		auto it = mFences.Find(f.id);
		if (it)
			it->signaled = false;
	}

	void NkDirectX11Device::WaitIdle() {
		mContext->Flush();
	}

	// Frame
	bool NkDirectX11Device::BeginFrame(NkFrameContext &frame) {
		frame.frameIndex = mFrameIndex;
		frame.frameNumber = mFrameNumber;
		// (15/12/2026, A3) le chrono GPU : la tranche de cette image est recoltee (elle date de MAX_FRAMES images), puis
		// rouverte sous une nouvelle requete disjointe ; les horodatages de l'image ne s'ecrivent que dans une tranche ouverte.
		if (mChronoCree && mContext) {
			ChronoRecolter(mFrameIndex);
			mContext->Begin(mChronoDisjoint[mFrameIndex]);
			mChronoEtat[mFrameIndex] = 1;
		}
		return true;
	}

	void NkDirectX11Device::EndFrame(NkFrameContext &) {
		if (mChronoCree && mContext && mChronoEtat[mFrameIndex] == 1) { // (15/12/2026, A3) fin de la requete disjointe
			mContext->End(mChronoDisjoint[mFrameIndex]);
			mChronoEtat[mFrameIndex] = 2;
		}
		DrainDX11InfoQueue(mInfoQueue);
		mFrameIndex = (mFrameIndex + 1) % MAX_FRAMES;
		++mFrameNumber;
	}

	// =============================================================================
	// (15/12/2026, rendu-tr-socle-3, A3) LE CHRONO GPU DX11 (modele : NkVulkanDevice::VkChronoEcrire / ChronoRecolter)
	// =============================================================================
	void NkDirectX11Device::ChronoLiberer() {
		for (uint32 f = 0; f < MAX_FRAMES; ++f) {
			NK_DX11_SAFE(mChronoDisjoint[f]);
			for (uint32 i = 0; i < kNkDx11Chronos * 2u; ++i)
				NK_DX11_SAFE(mChronoRequetes[f][i]);
			mChronoEtat[f] = 0;
			mChronoDebuts[f] = 0;
			mChronoFins[f] = 0;
		}
		mChronoCree = false;
	}

	void NkDirectX11Device::Dx11ChronoEcrire(ID3D11DeviceContext *ctx, uint32 idx) {
		const uint32 k = idx >> 1;
		if (ctx == nullptr || k >= kNkDx11Chronos || mChronoRefuse || mDevice == nullptr)
			return;
		if (!mChronoCree) {
			// la premiere demande cree les requetes ; la mesure commence a l'image suivante (BeginFrame ouvre la tranche)
			D3D11_QUERY_DESC qd{};
			qd.Query = D3D11_QUERY_TIMESTAMP;
			D3D11_QUERY_DESC qdj{};
			qdj.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;
			bool ok = true;
			for (uint32 f = 0; f < MAX_FRAMES && ok; ++f) {
				ok = SUCCEEDED(mDevice->CreateQuery(&qdj, &mChronoDisjoint[f]));
				for (uint32 i = 0; i < kNkDx11Chronos * 2u && ok; ++i)
					ok = SUCCEEDED(mDevice->CreateQuery(&qd, &mChronoRequetes[f][i]));
			}
			if (!ok) {
				ChronoLiberer();
				mChronoRefuse = true;
				NK_DX11_LOG("chrono GPU absent : CreateQuery(TIMESTAMP) refuse\n");
				return;
			}
			mChronoCree = true;
			return;
		}
		const uint32 f = mFrameIndex;
		if (mChronoEtat[f] != 1)
			return;
		const uint64 bit = 1ull << k;
		const bool fin = (idx & 1u) != 0u;
		if (fin ? ((mChronoFins[f] & bit) || !(mChronoDebuts[f] & bit)) : (mChronoDebuts[f] & bit))
			return;
		ctx->End(mChronoRequetes[f][idx]); // sur le contexte differe : la requete part avec la liste de commandes
		if (fin)
			mChronoFins[f] |= bit;
		else
			mChronoDebuts[f] |= bit;
	}

	void NkDirectX11Device::ChronoRecolter(uint32 tranche) {
		if (tranche >= MAX_FRAMES || mChronoEtat[tranche] == 0 || mContext == nullptr)
			return;
		if (mChronoEtat[tranche] == 1) // une image ouverte sans EndFrame : fermee ici
			mContext->End(mChronoDisjoint[tranche]);
		mChronoEtat[tranche] = 0;
		const uint64 complets = mChronoDebuts[tranche] & mChronoFins[tranche];
		mChronoDebuts[tranche] = 0;
		mChronoFins[tranche] = 0;
		if (complets == 0)
			return;
		// La tranche date de MAX_FRAMES images : elle est presque toujours prete. Sinon, attente BORNEE (250 ms), comme
		// Vulkan attend la barriere de cette image dans BeginFrame ; au-dela, la tranche est jetee et comptee perdue.
		const ULONGLONG limite = GetTickCount64() + 250u;
		D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj{};
		HRESULT hr;
		while ((hr = mContext->GetData(mChronoDisjoint[tranche], &dj, sizeof(dj), 0)) == S_FALSE && GetTickCount64() < limite)
			SwitchToThread();
		if (hr != S_OK || dj.Disjoint || dj.Frequency == 0) {
			++mChronoPerdues; // horloge disjointe (frequence changee) ou resultat absent : rien de faux n'est rendu
			return;
		}
		const float64 nsParTic = 1e9 / (float64)dj.Frequency;
		for (uint32 k = 0; k < kNkDx11Chronos; ++k) {
			if (!(complets & (1ull << k)))
				continue;
			UINT64 v[2] = {0, 0};
			bool ok = true;
			for (uint32 j = 0; j < 2u && ok; ++j) {
				while ((hr = mContext->GetData(mChronoRequetes[tranche][2u * k + j], &v[j], sizeof(UINT64), 0)) == S_FALSE &&
					   GetTickCount64() < limite)
					SwitchToThread();
				ok = (hr == S_OK);
			}
			if (!ok || v[1] < v[0]) {
				++mChronoPerdues;
				continue;
			}
			if (mChronoResN[k] == kNkDx11ChronoAnneau) { // plein : le plus ancien est perdu
				mChronoResLu[k] = (mChronoResLu[k] + 1u) % kNkDx11ChronoAnneau;
				--mChronoResN[k];
			}
			const uint32 s = (mChronoResLu[k] + mChronoResN[k]) % kNkDx11ChronoAnneau;
			// t0 converti seul, la duree convertie a part : un grand compteur de tics ne mange pas la precision de l'ecart
			mChronoRes[k][s][0] = (uint64)((float64)v[0] * nsParTic);
			mChronoRes[k][s][1] = mChronoRes[k][s][0] + (uint64)((float64)(v[1] - v[0]) * nsParTic);
			++mChronoResN[k];
		}
	}

	bool NkDirectX11Device::GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) {
		if (index >= kNkDx11Chronos || mChronoResN[index] == 0)
			return false;
		const uint32 s = mChronoResLu[index];
		t0 = mChronoRes[index][s][0];
		t1 = mChronoRes[index][s][1];
		mChronoResLu[index] = (s + 1u) % kNkDx11ChronoAnneau;
		--mChronoResN[index];
		return true;
	}

	void NkDirectX11Device::OnResize(uint32 w, uint32 h) {
		// SOUS 32 px : refuse. Une fenetre minimisee annonce un rect placeholder
		// (~160x28), jamais nul -- ce rect cassait les cibles derivees du rendu
		// (bloom /32 -> hauteur 0 -> CreateTexture2D E_INVALIDARG) et tuait
		// l'application a la restauration (defaut 4.3 NKCraft). Garde AU
		// DEVICE : quel que soit le chemin d'appel, la taille degeneree ne passe
		// plus ; la vraie taille arrive avec la restauration.
		if (w < 32 || h < 32)
			return;
		// TAILLE INCHANGEE : NE RIEN FAIRE. Minimiser la fenetre produit un
		// evenement de redimensionnement a la MEME taille ; on refaisait alors
		// tout le travail -- ClearState, ResizeBuffers, reconstruction du graphe
		// de rendu -- sur une fenetre qui n'a plus de surface visible, et
		// l'application mourait la (constate par Rihen : elle se ferme en
		// minimisant). Le backend DX12 avait deja ce no-op ; DX11 ne l'avait pas.
		if (mSwapchain && w == mWidth && h == mHeight)
			return;
		// Poser mWidth AVANT rendait le journal menteur : ResizeSwapchain trace
		// « avant: » en lisant ces champs, et affichait donc deja la NOUVELLE
		// taille -- ce qui donnait l'illusion d'un redimensionnement inutile
		// alors qu'il etait bien reel. On les pose apres.
		ResizeSwapchain(w, h);
		mWidth = w;
		mHeight = h;
	}

	// =============================================================================
	// Caps
	// =============================================================================
	void NkDirectX11Device::QueryCaps() {
		D3D11_FEATURE_DATA_D3D11_OPTIONS2 opts{};
		mDevice->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS2, &opts, sizeof(opts));
		mCaps.tessellationShaders = true;
		mCaps.geometryShaders = true;
		mCaps.computeShaders = NkDeviceInitComputeEnabledForApi(mInit, NkGraphicsApi::NK_GFX_API_DX11);
		mCaps.drawIndirect = true;
		mCaps.multiViewport = true;
		mCaps.independentBlend = true;
		mCaps.logicOp = true;
		mCaps.textureCompressionBC = true;
		mCaps.maxTextureDim2D = 16384;
		mCaps.maxTextureDim3D = 2048;
		mCaps.maxColorAttachments = 8;
		mCaps.maxVertexAttributes = 16;
		mCaps.maxPushConstantBytes = 128;
		mCaps.minUniformBufferAlign = 256;
		mCaps.msaa2x = mCaps.msaa4x = mCaps.msaa8x = true;
	}

	// =============================================================================
	// Accès internes
	// =============================================================================
	ID3D11Buffer *NkDirectX11Device::GetDXBuffer(uint64 id) const {
		auto it = mBuffers.Find(id);
		return it ? it->buf : nullptr;
	}

	ID3D11Texture2D *NkDirectX11Device::GetDXTexture(uint64 id) const {
		auto it = mTextures.Find(id);
		return it ? it->tex : nullptr;
	}

	ID3D11ShaderResourceView *NkDirectX11Device::GetSRV(uint64 id) const {
		auto it = mTextures.Find(id);
		return it ? it->srv : nullptr;
	}

	ID3D11UnorderedAccessView *NkDirectX11Device::GetUAV(uint64 id) const {
		auto it = mTextures.Find(id);
		return it ? it->uav : nullptr;
	}

	const NkDX11Pipeline *NkDirectX11Device::GetPipeline(uint64 id) const {
		auto it = mPipelines.Find(id);
		return it;
	}

	// (02/12/2026, trr23) LES LIAISONS ORPHELINES (NkLiaisonsOrphelines.h). Le jeu et le framebuffer gardent des
	// pointeurs BRUTS de vues ; une texture, un tampon ou un echantillonneur detruit fait monter la generation, et la
	// porte suivante (GetDescSet, GetFBO, ApplyDescSet) reverifie : la vue d'un objet disparu est RETIREE, jamais relue.
	// Le cout : une comparaison d'entiers par liaison tant que rien n'est detruit. Avant : `return it;` sans verification.
	const NkDX11DescSet *NkDirectX11Device::GetDescSet(uint64 id) {
		auto it = mDescSets.Find(id);
		if (it && it->generation != mGenerationDestructions) {
			threading::NkScopedLockMutex lock(mMutex);
			VerifierJeu(*it);
		}
		return it;
	}

	const NkDX11Framebuffer *NkDirectX11Device::GetFBO(uint64 id) {
		auto it = mFramebuffers.Find(id);
		if (it && it->generation != mGenerationDestructions) {
			threading::NkScopedLockMutex lock(mMutex);
			VerifierFramebuffer(*it);
		}
		return it;
	}

	void NkDirectX11Device::NoterLiaisonOrpheline(const char *quoi, uint64 id, uint32 liaison) {
		++mLiaisonsOrphelines;
		if (mLiaisonsOrphelines <= kNkRhiLiaisonsJournalMax)
			NK_DX11_ERR("LIAISON ORPHELINE : %s #%llu detruit(e) encore lie(e) (liaison %u) : vue retiree, jamais relue "
						"(%llu en tout)\n",
						quoi, (unsigned long long)id, (unsigned)liaison, (unsigned long long)mLiaisonsOrphelines);
	}

	void NkDirectX11Device::VerifierJeu(NkDX11DescSet &ds) {
		if (NkRhiLiaisonsMutation())
			return; // la contre-epreuve du banc : la verification coupee (le comportement d'avant)
		for (uint32 i = 0; i < ds.count; i++) {
			auto &s = ds.slots[i];
			bool touche = false;
			if (s.bufId != 0 && !mBuffers.Find(s.bufId)) {
				NoterLiaisonOrpheline("tampon", s.bufId, s.slot);
				s.buf = nullptr;
				s.srv = nullptr;
				s.uav = nullptr;
				s.bufId = 0;
				touche = true;
			}
			if (s.texId != 0 && !mTextures.Find(s.texId)) {
				NoterLiaisonOrpheline("texture", s.texId, s.slot);
				s.srv = nullptr;
				s.uav = nullptr;
				s.texId = 0;
				touche = true;
			}
			if (s.sampId != 0 && !mSamplers.Find(s.sampId)) {
				NoterLiaisonOrpheline("echantillonneur", s.sampId, s.slot);
				s.ss = nullptr;
				s.sampId = 0;
				touche = true;
			}
			if (touche) { // le genre suit ce qui reste (seulement pour une liaison retouchee ici)
				if (s.kind == NkDX11DescSet::Slot::NK_Slot_Buffer)
					s.kind = s.buf ? NkDX11DescSet::Slot::NK_Slot_Buffer : NkDX11DescSet::Slot::NK_Slot_None;
				else if (s.srv || s.uav)
					s.kind = s.ss ? NkDX11DescSet::Slot::NK_Slot_Texture_And_Sampler : NkDX11DescSet::Slot::NK_Slot_Texture;
				else
					s.kind = s.ss ? NkDX11DescSet::Slot::NK_Slot_Sampler : NkDX11DescSet::Slot::NK_Slot_None;
			}
		}
		ds.generation = mGenerationDestructions;
	}

	void NkDirectX11Device::VerifierFramebuffer(NkDX11Framebuffer &fb) {
		if (NkRhiLiaisonsMutation())
			return;
		for (uint32 i = 0; i < fb.rtvCount && i < 8; i++)
			if (fb.colorTexIds[i] != 0 && !mTextures.Find(fb.colorTexIds[i])) {
				NoterLiaisonOrpheline("cible de couleur", fb.colorTexIds[i], i);
				fb.rtvs[i] = nullptr;
				fb.colorTexIds[i] = 0;
			}
		if (fb.depthTexId != 0 && !mTextures.Find(fb.depthTexId)) {
			NoterLiaisonOrpheline("cible de profondeur", fb.depthTexId, 0);
			fb.dsv = nullptr;
			fb.depthTexId = 0;
		}
		fb.generation = mGenerationDestructions;
	}

	// (02/12/2026, trr23, demande de noyaux-vitesse) le retour lu, jamais ignore : un HRESULT d'echec, ou un retrait du
	// peripherique, devient l'erreur nommee de NkIDevice (la premiere, journalisee une fois).
	void NkDirectX11Device::VerifierRetrait(const char *ou, HRESULT hr) {
		if (mErreurPeripherique != NkErreurPeripherique::NK_ErreurPeripherique_Aucune || NkRhiSoumissionMutation())
			return;
		HRESULT rr = mDevice ? mDevice->GetDeviceRemovedReason() : S_OK;
		if (SUCCEEDED(hr) && SUCCEEDED(rr))
			return;
		const HRESULT code = FAILED(rr) ? rr : hr;
		NkErreurPeripherique e = NkErreurPeripherique::NK_ErreurPeripherique_Soumission_Refusee;
		if (code == DXGI_ERROR_DEVICE_REMOVED || code == DXGI_ERROR_DEVICE_HUNG || code == DXGI_ERROR_DEVICE_RESET ||
			code == DXGI_ERROR_DRIVER_INTERNAL_ERROR)
			e = NkErreurPeripherique::NK_ErreurPeripherique_Peripherique_Perdu;
		else if (code == E_OUTOFMEMORY)
			e = NkErreurPeripherique::NK_ErreurPeripherique_Memoire_Epuisee;
		else if (hr == DXGI_STATUS_OCCLUDED || hr == DXGI_ERROR_WAS_STILL_DRAWING)
			return; // pas des erreurs : une fenetre cachee, une image pas encore prete
		if (NoterErreurPeripherique(e, ou, (int64)(uint32)code))
			NK_DX11_ERR("ERREUR DU PERIPHERIQUE : %s\n", mErreurPeripheriqueTexte);
	}

	// =============================================================================
	// Conversions
	// =============================================================================
	DXGI_FORMAT NkDirectX11Device::ToDXGIFormat(NkGPUFormat f, bool) {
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
			// 🔴 LES HUIT FORMATS PAR BLOCS, PAS QUATRE. Le RHI en declare HUIT
			// (`NkTypes.h:131-138`) ; ce commutateur n'en mappait que quatre, et
			// les quatre variantes SRGB/SNORM tombaient au `default:` — c'est-a-dire
			// sur `DXGI_FORMAT_R8G8B8A8_UNORM`, un format NON COMPRESSE de 4 octets
			// par pixel.
			//
			// CE QUE CA PRODUISAIT, mesure le 2026-09-07 : une carte BC1 sRGB de
			// 4096 etait creee comme RGBA8, puis `UpdateSubresource` recevait ses
			// 8 Mo de blocs avec un pas de 8192 — le pilote lisait alors
			// 8192 x 4096 = 33 Mo dans un tampon de 8 Mo. SIGSEGV dans
			// `nvwgf2umx.dll`, a chaque relecture d'un actif cuit
			// (`--demo=TexturesPBR`, tous les lancements apres le premier).
			//
			// ⚠️ ET C'EST LE MEME DEFAUT QUE `ToGLInternalFormat` AVAIT, corrige
			// il y a deux jours : `NK_GPUFormat_BC1_RGB_SRGB` y tombait sur `GL_RGBA8` et
			// produisait 25 erreurs GL. **Le trou existait dans les DEUX dorsaux ;
			// seul celui d'OpenGL avait ete vu.** Quand un defaut de correspondance
			// de formats est trouve dans un dorsal, il se cherche dans tous les
			// autres le jour meme — c'est ce que je n'avais pas fait.
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm:
				return DXGI_FORMAT_BC1_UNORM;
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB:
				return DXGI_FORMAT_BC1_UNORM_SRGB;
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
			default:
				return DXGI_FORMAT_R8G8B8A8_UNORM;
		}
	}

	D3D11_FILTER NkDirectX11Device::ToDX11Filter(NkFilter mag, NkFilter min, NkMipFilter mip, bool cmp) {
		bool aniso = false; // détection simplifiée
		if (cmp)
			return D3D11_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
		if (mag == NkFilter::NK_Filter_Linear && min == NkFilter::NK_Filter_Linear && mip == NkMipFilter::NK_MipFilter_Linear)
			return D3D11_FILTER_MIN_MAG_MIP_LINEAR;
		if (mag == NkFilter::NK_Filter_Nearest && min == NkFilter::NK_Filter_Nearest && mip == NkMipFilter::NK_MipFilter_Nearest)
			return D3D11_FILTER_MIN_MAG_MIP_POINT;
		return D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
	}

	D3D11_TEXTURE_ADDRESS_MODE NkDirectX11Device::ToDX11Address(NkAddressMode a) {
		switch (a) {
			case NkAddressMode::NK_AddressMode_Repeat:
				return D3D11_TEXTURE_ADDRESS_WRAP;
			case NkAddressMode::NK_AddressMode_Mirrored_Repeat:
				return D3D11_TEXTURE_ADDRESS_MIRROR;
			case NkAddressMode::NK_AddressMode_Clamp_To_Edge:
				return D3D11_TEXTURE_ADDRESS_CLAMP;
			case NkAddressMode::NK_AddressMode_Clamp_To_Border:
				return D3D11_TEXTURE_ADDRESS_BORDER;
			default:
				return D3D11_TEXTURE_ADDRESS_WRAP;
		}
	}

	D3D11_COMPARISON_FUNC NkDirectX11Device::ToDX11Compare(NkCompareOp op) {
		switch (op) {
			case NkCompareOp::NK_CompareOp_Never:
				return D3D11_COMPARISON_NEVER;
			case NkCompareOp::NK_CompareOp_Less:
				return D3D11_COMPARISON_LESS;
			case NkCompareOp::NK_CompareOp_Equal:
				return D3D11_COMPARISON_EQUAL;
			case NkCompareOp::NK_CompareOp_Less_Equal:
				return D3D11_COMPARISON_LESS_EQUAL;
			case NkCompareOp::NK_CompareOp_Greater:
				return D3D11_COMPARISON_GREATER;
			case NkCompareOp::NK_CompareOp_Not_Equal:
				return D3D11_COMPARISON_NOT_EQUAL;
			case NkCompareOp::NK_CompareOp_Greater_Equal:
				return D3D11_COMPARISON_GREATER_EQUAL;
			default:
				return D3D11_COMPARISON_ALWAYS;
		}
	}

	D3D11_BLEND NkDirectX11Device::ToDX11Blend(NkBlendFactor f) {
		switch (f) {
			case NkBlendFactor::NK_BlendFactor_Zero:
				return D3D11_BLEND_ZERO;
			case NkBlendFactor::NK_BlendFactor_One:
				return D3D11_BLEND_ONE;
			case NkBlendFactor::NK_BlendFactor_Src_Color:
				return D3D11_BLEND_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Color:
				return D3D11_BLEND_INV_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha:
				return D3D11_BLEND_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha:
				return D3D11_BLEND_INV_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Dst_Alpha:
				return D3D11_BLEND_DEST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Alpha:
				return D3D11_BLEND_INV_DEST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha_Saturate:
				return D3D11_BLEND_SRC_ALPHA_SAT;
			default:
				return D3D11_BLEND_ONE;
		}
	}

	D3D11_BLEND_OP NkDirectX11Device::ToDX11BlendOp(NkBlendOp op) {
		switch (op) {
			case NkBlendOp::NK_BlendOp_Add:
				return D3D11_BLEND_OP_ADD;
			case NkBlendOp::NK_BlendOp_Sub:
				return D3D11_BLEND_OP_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Rev_Sub:
				return D3D11_BLEND_OP_REV_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Min:
				return D3D11_BLEND_OP_MIN;
			case NkBlendOp::NK_BlendOp_Max:
				return D3D11_BLEND_OP_MAX;
			default:
				return D3D11_BLEND_OP_ADD;
		}
	}

	D3D11_STENCIL_OP NkDirectX11Device::ToDX11StencilOp(NkStencilOp op) {
		switch (op) {
			case NkStencilOp::NK_StencilOp_Keep:
				return D3D11_STENCIL_OP_KEEP;
			case NkStencilOp::NK_StencilOp_Zero:
				return D3D11_STENCIL_OP_ZERO;
			case NkStencilOp::NK_StencilOp_Replace:
				return D3D11_STENCIL_OP_REPLACE;
			case NkStencilOp::NK_StencilOp_Incr_Clamp:
				return D3D11_STENCIL_OP_INCR_SAT;
			case NkStencilOp::NK_StencilOp_Decr_Clamp:
				return D3D11_STENCIL_OP_DECR_SAT;
			case NkStencilOp::NK_StencilOp_Invert:
				return D3D11_STENCIL_OP_INVERT;
			case NkStencilOp::NK_StencilOp_Incr_Wrap:
				return D3D11_STENCIL_OP_INCR;
			case NkStencilOp::NK_StencilOp_Decr_Wrap:
				return D3D11_STENCIL_OP_DECR;
			default:
				return D3D11_STENCIL_OP_KEEP;
		}
	}

	D3D11_PRIMITIVE_TOPOLOGY NkDirectX11Device::ToDX11Topology(NkPrimitiveTopology t) {
		switch (t) {
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List:
				return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Strip:
				return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_List:
				return D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip:
				return D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Point_List:
				return D3D11_PRIMITIVE_TOPOLOGY_POINTLIST;
			default:
				return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
		}
	}

} // namespace nkentseu
#endif // NK_RHI_DX11_ENABLED
