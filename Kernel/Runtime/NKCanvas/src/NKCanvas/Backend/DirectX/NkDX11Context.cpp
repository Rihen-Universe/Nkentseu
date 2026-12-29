// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkDX11Context.cpp â€” Production Ready
// Patches : device lost (DXGI_ERROR_DEVICE_REMOVED), OnResize 0x0,
//           destructor auto-shutdown, compute via ID3D11ComputeShader
// =============================================================================
#include "NKPlatform/NkPlatformDetect.h"
#include "NKLogger/NkLog.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKCanvas/Core/NkGpuPolicy.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)

#include "NkDXContext.h"
#include <cstdio>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

#define NK_DX11_LOG(...) logger.Infof("[NkDX11] " __VA_ARGS__)
#define NK_DX11_ERR(...) logger.Errorf("[NkDX11] " __VA_ARGS__)
#define NK_DX11_CHECK(hr, msg)                                                                                         \
	do {                                                                                                               \
		if (FAILED(hr)) {                                                                                              \
			NK_DX11_ERR(msg " hr=0x%08X\n", (unsigned)(hr));                                                           \
			return false;                                                                                              \
		}                                                                                                              \
	} while (0)

namespace nkentseu {
	namespace {

		static DXGI_GPU_PREFERENCE ToDxgiPreference(NkGpuPreference preference) {
			switch (preference) {
				case NkGpuPreference::NK_GpuPreference_Low_Power:
					return DXGI_GPU_PREFERENCE_MINIMUM_POWER;
				case NkGpuPreference::NK_GpuPreference_High_Performance:
					return DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE;
				case NkGpuPreference::NK_GpuPreference_Default:
				default:
					return DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE;
			}
		}

		static bool PickDx11Adapter(IDXGIFactory6 *factory, const NkContextDesc &contextDesc,
									const NkDirectX11Desc &dx11Desc, ComPtr<IDXGIAdapter1> &outAdapter,
									DXGI_ADAPTER_DESC1 &outDesc, uint32 &outIndex) {
			outAdapter.Reset();
			outDesc = {};
			outIndex = UINT32_MAX;
			if (!factory)
				return false;

			const uint32 explicitIndex = (contextDesc.gpu.adapterIndex >= 0)
											 ? static_cast<uint32>(contextDesc.gpu.adapterIndex)
											 : dx11Desc.preferredAdapter;

			const bool allowSoftware = contextDesc.gpu.allowSoftwareAdapter;
			const NkGpuVendor vendorPref = contextDesc.gpu.vendorPreference;

			auto tryPick = [&](IDXGIAdapter1 *a1, uint32 index) -> bool {
				if (!a1)
					return false;
				DXGI_ADAPTER_DESC1 d1{};
				if (FAILED(a1->GetDesc1(&d1)))
					return false;
				if (!allowSoftware && (d1.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
					return false;
				if (!NkGpuPolicy::MatchesVendorPciId(d1.VendorId, vendorPref))
					return false;
				outAdapter = a1;
				outDesc = d1;
				outIndex = index;
				return true;
			};

			if (explicitIndex != UINT32_MAX) {
				ComPtr<IDXGIAdapter1> byIndex;
				if (factory->EnumAdapters1(explicitIndex, &byIndex) == DXGI_ERROR_NOT_FOUND) {
					NK_DX11_LOG("Requested adapter #%u not found; fallback to policy\n", explicitIndex);
				} else if (tryPick(byIndex.Get(), explicitIndex)) {
					return true;
				} else {
					NK_DX11_LOG("Requested adapter #%u rejected by filters; fallback to policy\n", explicitIndex);
				}
			}

			const DXGI_GPU_PREFERENCE pref = ToDxgiPreference(contextDesc.gpu.preference);
			ComPtr<IDXGIAdapter1> byPref;
			for (UINT i = 0;
				 factory->EnumAdapterByGpuPreference(i, pref, IID_PPV_ARGS(&byPref)) != DXGI_ERROR_NOT_FOUND; ++i) {
				if (tryPick(byPref.Get(), i))
					return true;
				byPref.Reset();
			}

			ComPtr<IDXGIAdapter1> byEnum;
			for (UINT i = 0; factory->EnumAdapters1(i, &byEnum) != DXGI_ERROR_NOT_FOUND; ++i) {
				if (tryPick(byEnum.Get(), i))
					return true;
				byEnum.Reset();
			}

			if (vendorPref != NkGpuVendor::NK_GpuVendor_Any) {
				NK_DX11_LOG("No adapter matched vendor=%s; retrying without vendor filter\n",
							NkGpuPolicy::VendorName(vendorPref));
				NkContextDesc fallbackDesc = contextDesc;
				fallbackDesc.gpu.vendorPreference = NkGpuVendor::NK_GpuVendor_Any;
				return PickDx11Adapter(factory, fallbackDesc, dx11Desc, outAdapter, outDesc, outIndex);
			}
			return false;
		}

	} // namespace

	// =============================================================================
	NkDX11Context::~NkDX11Context() {
		if (mIsValid)
			Shutdown();
	}

	bool NkDX11Context::Initialize(const NkWindow &window, const NkContextDesc &desc) {
		if (mIsValid) {
			NK_DX11_ERR("Already initialized\n");
			return false;
		}
		mDesc = desc;
		const NkSurfaceDesc surf = window.GetSurfaceDesc();
		if (!surf.IsValid()) {
			NK_DX11_ERR("Invalid NkSurfaceDesc\n");
			return false;
		}

		mData.hwnd = static_cast<HWND>(surf.hwnd);
		mData.width = surf.width;
		mData.height = surf.height;
		mVSync = desc.dx11.vsync;

		if (!CreateDeviceAndSwapchain(desc, mData.hwnd))
			return false;
		if (!CreateRenderTargets())
			return false;

		mIsValid = true;
		NK_DX11_LOG("Ready â€” %s | VRAM %u MB\n", mData.renderer, mData.vramMB);
		return true;
	}

	// =============================================================================
	bool NkDX11Context::CreateDeviceAndSwapchain(const NkContextDesc &d, HWND hwnd) {
		const NkDirectX11Desc &dx11 = d.dx11;

		UINT flags = 0;
		if (dx11.debugDevice)
			flags |= D3D11_CREATE_DEVICE_DEBUG;

		// ── Cascade de feature levels (haut → bas). Fix 2026-05-30 :
		// D3D11CreateDevice retournait DXGI_ERROR_UNSUPPORTED (hr=0x887A002D) sur
		// un GPU qui ne supporte pas 11_1 + 11_0 + 10_1 ensemble dans la même
		// requête (la spec autorise un fallback, mais certains drivers le rejette
		// si la première level demandee est trop haute pour la combo). On retry
		// explicitement avec des combos plus modestes avant de tomber sur WARP.
		D3D_FEATURE_LEVEL levelsFull[] = {
			D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1,
			D3D_FEATURE_LEVEL_10_0, D3D_FEATURE_LEVEL_9_3,
		};
		D3D_FEATURE_LEVEL levelsMid[] = {
			D3D_FEATURE_LEVEL_11_0,
			D3D_FEATURE_LEVEL_10_1,
			D3D_FEATURE_LEVEL_10_0,
		};
		D3D_FEATURE_LEVEL levelsLow[] = {
			D3D_FEATURE_LEVEL_10_0,
			D3D_FEATURE_LEVEL_9_3,
		};

		struct LevelSet {
				D3D_FEATURE_LEVEL *arr;
				uint32 count;
				const char *label;
		};

		LevelSet attempts[] = {
			{levelsFull, ARRAYSIZE(levelsFull), "11_1+"},
			{levelsMid, ARRAYSIZE(levelsMid), "11_0+"},
			{levelsLow, ARRAYSIZE(levelsLow), "10_0+"},
		};
		D3D_FEATURE_LEVEL chosenLevel = D3D_FEATURE_LEVEL_11_0;

		ComPtr<ID3D11Device> dev;
		ComPtr<ID3D11DeviceContext> ctx;

		// (23/12/2026) LE LEVIER NK_DX11_WARP, meme regle que NKRHI (NkDirectX11Device.cpp).
		// Avec NK_DX11_WARP=1 (exactement), le peripherique est cree DIRECTEMENT en WARP (le
		// rasteriseur logiciel de Windows, sur le processeur) : aucun adaptateur materiel n'est enumere ni ouvert. Sert
		// a peindre une fenetre NKCanvas quand la carte est prise (Ilyana). Sans la variable (ou toute autre valeur) :
		// le chemin d'avant, inchange (WARP n'y reste qu'un repli). Le nom de l'adaptateur est journalise plus bas.
		// GetEnvironmentVariableA rend 1 pour « 1 » ; pour une valeur plus longue que le tampon, la taille demandee (>
		// 1).
		char warpBuffer[4] = {};
		const DWORD warpLength = GetEnvironmentVariableA("NK_DX11_WARP", warpBuffer, sizeof(warpBuffer));
		const bool forceWarp = (warpLength == 1 && warpBuffer[0] == '1');

		ComPtr<IDXGIFactory6> pickFactory;
		ComPtr<IDXGIAdapter1> selectedAdapter;
		DXGI_ADAPTER_DESC1 selectedDesc{};
		uint32 selectedIndex = UINT32_MAX;
		// Avant le levier, sans condition (sous le levier, ni fabrique d'enumeration ni choix d'adaptateur) :
		// CreateDXGIFactory2(dx11.debugDevice ? DXGI_CREATE_FACTORY_DEBUG : 0, IID_PPV_ARGS(&pickFactory));
		// PickDx11Adapter(pickFactory.Get(), d, dx11, selectedAdapter, selectedDesc, selectedIndex);
		if (!forceWarp) {
			CreateDXGIFactory2(dx11.debugDevice ? DXGI_CREATE_FACTORY_DEBUG : 0, IID_PPV_ARGS(&pickFactory));
			PickDx11Adapter(pickFactory.Get(), d, dx11, selectedAdapter, selectedDesc, selectedIndex);
		}

		// Type driver : sous le levier -> WARP ; si on a un adapter explicite -> UNKNOWN, sinon HARDWARE.
		// Avant le levier : selectedAdapter ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE;
		const D3D_DRIVER_TYPE drvType =
			forceWarp ? D3D_DRIVER_TYPE_WARP : (selectedAdapter ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE);

		HRESULT hr = E_FAIL;
		for (uint32 i = 0; i < ARRAYSIZE(attempts); ++i) {
			hr = D3D11CreateDevice(selectedAdapter.Get(), drvType, nullptr, flags, attempts[i].arr, attempts[i].count,
								   D3D11_SDK_VERSION, &dev, &chosenLevel, &ctx);
			if (SUCCEEDED(hr)) {
				NK_DX11_LOG("D3D11CreateDevice OK with %s (chosen FL=0x%04X)\n", attempts[i].label,
							(unsigned)chosenLevel);
				break;
			}
			NK_DX11_LOG("D3D11CreateDevice failed with %s (hr=0x%08X) — retrying lower\n", attempts[i].label,
						(unsigned)hr);
		}

		if (FAILED(hr) && d.gpu.allowSoftwareAdapter) {
			// Fallback WARP (software). Re-essaie aussi la cascade complete.
			NK_DX11_LOG("Hardware device failed, trying WARP\n");
			for (uint32 i = 0; i < ARRAYSIZE(attempts); ++i) {
				hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, attempts[i].arr,
									   attempts[i].count, D3D11_SDK_VERSION, &dev, &chosenLevel, &ctx);
				if (SUCCEEDED(hr)) {
					NK_DX11_LOG("WARP D3D11CreateDevice OK with %s\n", attempts[i].label);
					break;
				}
			}
		}
		NK_DX11_CHECK(hr, "D3D11CreateDevice");

		NK_DX11_CHECK(dev.As(&mData.device), "QueryInterface Device1");
		NK_DX11_CHECK(ctx.As(&mData.context), "QueryInterface Context1");

		// VRAM via DXGI adapter
		ComPtr<IDXGIDevice> dxgiDev;
		ComPtr<IDXGIAdapter> dxgiAdp;
		mData.device.As(&dxgiDev);
		dxgiDev->GetAdapter(&dxgiAdp);
		DXGI_ADAPTER_DESC adpDesc = {};
		dxgiAdp->GetDesc(&adpDesc);
		mData.vramMB = (uint32)(adpDesc.DedicatedVideoMemory / (1024 * 1024));
		// Le nom de l'adaptateur REELLEMENT retenu par le peripherique (« Microsoft Basic Render
		// Driver », VendorId 0x1414, sous WARP) : la preuve du levier NK_DX11_WARP au journal, dans les deux cas, au
		// meme format que NKRHI. Lecture seule, aucun effet sur le rendu.
		{
			char adapterName[128] = {};
			for (uint32 c = 0; c + 1 < sizeof(adapterName) && adpDesc.Description[c] != 0; ++c) {
				const WCHAR w = adpDesc.Description[c];
				adapterName[c] = (w >= 0x20 && w < 0x7F) ? static_cast<char>(w) : '?';
			}
			NK_DX11_LOG("Adaptateur : %s (VendorId 0x%04X ; levier NK_DX11_WARP %s)\n", adapterName,
						(unsigned)adpDesc.VendorId, forceWarp ? "1" : "absent");
		}
		if (selectedAdapter) {
			// (27/11/2026) Le NOM de la carte retenue, en clair : une mesure de budget doit dire sur quelle carte
			// elle tourne (l'integree ou la dediee) ; vendor 0x8086 = Intel, 0x10DE = NVIDIA, 0x1002 = AMD.
			char name[128] = {};
			for (uint32 c = 0; c + 1 < sizeof(name) && selectedDesc.Description[c] != 0; ++c) {
				const WCHAR w = selectedDesc.Description[c];
				name[c] = (w >= 0x20 && w < 0x7F) ? static_cast<char>(w) : '?';
			}
			NK_DX11_LOG("Using adapter #%u \"%s\" vendor=0x%04X device=0x%04X\n", selectedIndex, name,
						(unsigned)selectedDesc.VendorId, (unsigned)selectedDesc.DeviceId);
		}

		// Swapchain
		ComPtr<IDXGIFactory2> factory;
		dxgiAdp->GetParent(IID_PPV_ARGS(&factory));

		DXGI_SWAP_CHAIN_DESC1 scDesc = {};
		scDesc.Width = mData.width;
		scDesc.Height = mData.height;
		scDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		// FLIP_DISCARD IMPOSE un swapchain NON multi-échantillon : le MSAA se fait sur une
		// cible séparée (msaaTex) puis ResolveSubresource -> backbuffer (cf. CreateRenderTargets/Present).
		scDesc.SampleDesc.Count = 1;
		scDesc.SampleDesc.Quality = 0;
		scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		scDesc.BufferCount = dx11.swapchainBuffers;
		scDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		scDesc.Flags = dx11.allowTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;

		NK_DX11_CHECK(
			factory->CreateSwapChainForHwnd(mData.device.Get(), hwnd, &scDesc, nullptr, nullptr, &mData.swapchain),
			"CreateSwapChainForHwnd");

		// DÃ©sactiver Alt+Enter fullscreen automatique
		factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);

		NK_DX11_LOG("Device+Swapchain OK (feature level %04X, VRAM %u MB)\n", (unsigned)chosenLevel, mData.vramMB);
		return true;
	}

	// (03/12/2026) Le lissage change en cours de route : la cible multi-echantillonnee est refaite au
	// nouveau nombre (CreateRenderTargets le borne a ce que la carte offre), le tampon de la chaine reste le meme.
	int32 NkDX11Context::ChangeSamples(uint32 samples) {
		if (!mIsValid)
			return -1;
		const uint32 desired = samples < 1u ? 1u : samples;
		if (desired == mDesc.dx11.msaaSamples && mData.msaaCount >= 1u)
			return static_cast<int32>(mData.msaaCount);
		mDesc.dx11.msaaSamples = desired;
		mData.context->ClearState();
		DestroyRenderTargets();
		if (!CreateRenderTargets())
			return -1;
		return static_cast<int32>(mData.msaaCount);
	}

	bool NkDX11Context::CreateRenderTargets() {
		// Backbuffer du swapchain (toujours 1 échantillon en flip-model) : conservé pour le resolve.
		NK_DX11_CHECK(mData.swapchain->GetBuffer(0, IID_PPV_ARGS(&mData.backTex)), "GetBuffer");

		// MSAA : nb d'échantillons demandé, borné à ce que le device supporte pour RGBA8.
		uint32 want = mDesc.dx11.msaaSamples;
		if (want < 1)
			want = 1;
		uint32 samples = 1;
		if (want > 1) {
			for (uint32 s = want; s >= 2; s >>= 1) { // 4 -> 2 -> (1)
				UINT q = 0;
				if (SUCCEEDED(mData.device->CheckMultisampleQualityLevels(DXGI_FORMAT_R8G8B8A8_UNORM, s, &q)) &&
					q > 0) {
					samples = s;
					break;
				}
			}
		}
		mData.msaaCount = samples;

		if (samples > 1) {
			// Cible couleur MULTI-ÉCHANTILLON -> c'est ELLE que le rendu vise (mData.rtv).
			D3D11_TEXTURE2D_DESC cd = {};
			cd.Width = mData.width;
			cd.Height = mData.height;
			cd.MipLevels = 1;
			cd.ArraySize = 1;
			cd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			cd.SampleDesc.Count = samples;
			cd.SampleDesc.Quality = 0;
			cd.Usage = D3D11_USAGE_DEFAULT;
			cd.BindFlags = D3D11_BIND_RENDER_TARGET;
			NK_DX11_CHECK(mData.device->CreateTexture2D(&cd, nullptr, &mData.msaaTex), "CreateMSAAColor");
			NK_DX11_CHECK(mData.device->CreateRenderTargetView(mData.msaaTex.Get(), nullptr, &mData.rtv),
						  "CreateMSAARTV");
		} else {
			// Pas de MSAA : on rend directement dans le backbuffer.
			mData.msaaTex.Reset();
			NK_DX11_CHECK(mData.device->CreateRenderTargetView(mData.backTex.Get(), nullptr, &mData.rtv), "CreateRTV");
		}

		// DSV — même nb d'échantillons que la cible couleur.
		D3D11_TEXTURE2D_DESC depthDesc = {};
		depthDesc.Width = mData.width;
		depthDesc.Height = mData.height;
		depthDesc.MipLevels = 1;
		depthDesc.ArraySize = 1;
		depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		depthDesc.SampleDesc.Count = samples;
		depthDesc.SampleDesc.Quality = 0;
		depthDesc.Usage = D3D11_USAGE_DEFAULT;
		depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

		NK_DX11_CHECK(mData.device->CreateTexture2D(&depthDesc, nullptr, &mData.depthTex), "CreateDepthTex");
		NK_DX11_CHECK(mData.device->CreateDepthStencilView(mData.depthTex.Get(), nullptr, &mData.dsv), "CreateDSV");
		return true;
	}

	void NkDX11Context::DestroyRenderTargets() {
		if (mData.context)
			mData.context->OMSetRenderTargets(0, nullptr, nullptr);
		mData.rtv.Reset();
		mData.dsv.Reset();
		mData.depthTex.Reset();
		mData.msaaTex.Reset();
		mData.backTex.Reset();
	}

	namespace {
		/// (28/11/2026) Le nom d'une raison de GetDeviceRemovedReason (les codes DXGI courants).
		const char *LossReasonName(HRESULT hr) {
			switch (static_cast<unsigned>(hr)) {
				case 0x00000000u:
					return "S_OK (peripherique non retire : perte simulee ou deja reprise)";
				case 0x887A0005u:
					return "DXGI_ERROR_DEVICE_REMOVED (retire : pilote mis a jour ou carte retiree)";
				case 0x887A0006u:
					return "DXGI_ERROR_DEVICE_HUNG (commandes mal formees ou trop longues : la carte a ete "
						   "reinitialisee)";
				case 0x887A0007u:
					return "DXGI_ERROR_DEVICE_RESET (commande mal formee : la carte a ete reinitialisee)";
				case 0x887A0020u:
					return "DXGI_ERROR_DRIVER_INTERNAL_ERROR (erreur interne du pilote)";
				case 0x887A0001u:
					return "DXGI_ERROR_INVALID_CALL (appel invalide)";
				default:
					return "raison inconnue";
			}
		}

		/// NK_SIMULER_PERTE_PERIPHERIQUE=N : a la N-ieme presentation du processus, la perte est
		/// SIMULEE (HandleDeviceLost, comme un vrai DXGI_ERROR_DEVICE_REMOVED) : le chemin de reprise se met au banc
		/// sans toucher au pilote (on libere notre propre peripherique, comme a la fermeture). Une seule fois par
		/// processus.
		int32 gPresentations = 0;

		int32 SimulatedLossPresentation() {
			static int32 n = -1;
			if (n < 0) {
				char buffer[32] = {};
				const DWORD l = GetEnvironmentVariableA("NK_SIMULER_PERTE_PERIPHERIQUE", buffer, sizeof(buffer));
				n = 0;
				for (DWORD i = 0; l > 0 && l < sizeof(buffer) && i < l && buffer[i] >= '0' && buffer[i] <= '9'; ++i) {
					n = n * 10 + (buffer[i] - '0');
				}
			}
			return n;
		}
	} // namespace

	void NkDX11Context::HandleDeviceLost() {
		// (28/11/2026) LA RAISON, avant de lacher le peripherique : sans elle, « Device lost » ne dit
		// ni qui ni pourquoi (journal de Rodolf du 28/11, 17:30:40). Ce contexte ne reprend rien lui-meme : il se
		// marque invalide ; c'est NkCanvasApp qui voit IsValid() faux et recree la cible UNE fois (puis les textures).
		// Avant : NK_DX11_ERR("Device lost -- attempting recovery\n") (rien n'etait tente).
		const HRESULT reason = mData.device ? mData.device->GetDeviceRemovedReason() : S_OK;
		NK_DX11_ERR("Peripherique perdu : GetDeviceRemovedReason = 0x%08X, %s ; contexte marque invalide (reprise par "
					"l'application)\n",
					static_cast<unsigned>(reason), LossReasonName(reason));
		DestroyRenderTargets();
		mData.swapchain.Reset();
		mData.context.Reset();
		mData.device.Reset();
		// RecrÃ©er â€” en pratique on notifie l'application qui dÃ©cide de rÃ©initialiser
		// Pour l'instant on marque comme invalide
		mIsValid = false;
	}

	void NkDX11Context::Shutdown() {
		if (!mIsValid)
			return;
		if (mData.context)
			mData.context->ClearState();
		DestroyRenderTargets();
		mData.swapchain.Reset();
		mData.context.Reset();
		mData.device.Reset();
		mIsValid = false;
		NK_DX11_LOG("Shutdown OK\n");
	}

	// =============================================================================
	bool NkDX11Context::BeginFrame() {
		if (!mIsValid)
			return false;
		ID3D11RenderTargetView *rtvs[] = {mData.rtv.Get()};
		mData.context->OMSetRenderTargets(1, rtvs, mData.dsv.Get());
		float clearColor[] = {0.1f, 0.1f, 0.1f, 1.0f};
		mData.context->ClearRenderTargetView(mData.rtv.Get(), clearColor);
		mData.context->ClearDepthStencilView(mData.dsv.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
		D3D11_VIEWPORT vp{};
		vp.Width = (float)mData.width;
		vp.Height = (float)mData.height;
		vp.MinDepth = 0.0f;
		vp.MaxDepth = 1.0f;
		mData.context->RSSetViewports(1, &vp);
		return true;
	}

	void NkDX11Context::EndFrame() { /* flush optionnel */
	}

	void NkDX11Context::Present() {
		if (!mIsValid)
			return;
		// MSAA : résout la cible multi-échantillon vers le backbuffer avant de présenter.
		if (mData.msaaTex && mData.backTex && mData.context) {
			mData.context->OMSetRenderTargets(0, nullptr, nullptr); // délie la RTV MSAA
			mData.context->ResolveSubresource(mData.backTex.Get(), 0, mData.msaaTex.Get(), 0,
											  DXGI_FORMAT_R8G8B8A8_UNORM);
		}
		bool allowTearing = mDesc.dx11.allowTearing;
		UINT flags = (!mVSync && allowTearing) ? DXGI_PRESENT_ALLOW_TEARING : 0;
		HRESULT hr = mData.swapchain->Present(mVSync ? 1 : 0, flags);
		++gPresentations;
		if (SimulatedLossPresentation() > 0 && gPresentations == SimulatedLossPresentation()) {
			NK_DX11_ERR("NK_SIMULER_PERTE_PERIPHERIQUE=%d : perte SIMULEE a cette presentation\n",
						static_cast<int>(gPresentations));
			HandleDeviceLost();
			return;
		}
		if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
			HandleDeviceLost();
		else if (FAILED(hr))
			NK_DX11_ERR("Present failed 0x%08X\n", (unsigned)hr);
	}

	bool NkDX11Context::OnResize(uint32 w, uint32 h) {
		if (!mIsValid)
			return false;
		if (w == 0 || h == 0)
			return true; // MinimisÃ©e â€” skip
		mData.width = w;
		mData.height = h;
		mData.context->ClearState();
		DestroyRenderTargets();
		HRESULT hr = mData.swapchain->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN,
													mDesc.dx11.allowTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0);
		if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) {
			HandleDeviceLost();
			return false;
		}
		NK_DX11_CHECK(hr, "ResizeBuffers");
		return CreateRenderTargets();
	}

	void NkDX11Context::SetVSync(bool e) {
		mVSync = e;
	}

	bool NkDX11Context::GetVSync() const {
		return mVSync;
	}

	bool NkDX11Context::IsValid() const {
		return mIsValid;
	}

	NkGraphicsApi NkDX11Context::GetApi() const {
		return NkGraphicsApi::NK_GraphicsApi_DX11;
	}

	NkContextDesc NkDX11Context::GetDesc() const {
		return mDesc;
	}

	void *NkDX11Context::GetNativeContextData() {
		return &mData;
	}

	bool NkDX11Context::SupportsCompute() const {
		return true;
	} // CS_5_0 dispo sur DX11+

	NkContextInfo NkDX11Context::GetInfo() const {
		NkContextInfo i;
		i.api = NkGraphicsApi::NK_GraphicsApi_DX11;
		i.renderer = mData.renderer;
		i.vendor = mData.vendor;
		i.version = "DirectX 11.1";
		i.vramMB = mData.vramMB;
		i.computeSupported = true;
		i.windowWidth = mData.width;
		i.windowHeight = mData.height;
		return i;
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_WINDOWS
