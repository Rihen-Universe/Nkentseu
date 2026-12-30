// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkDeviceFactory.cpp
// =============================================================================
#include "NkDeviceFactory.h"
#include "NKLogger/NkLog.h"
#include "NKMemory/NkAllocator.h"
#include "NKPlatform/NkPlatformDetect.h"
#include "NKRHI/Software/NkSoftwareDevice.h"
#include <cstdlib>
#include <cstring>

// iOS = Metal uniquement. Le device OpenGL desktop (GLAD/Mesa) et Vulkan ne sont
// ni compilables ni utilisables sur iOS : on les exclut du build (voir NKRHI.jenga
// excludefiles) et de la factory pour eviter des symboles non definis au link.
#if !defined(NKENTSEU_PLATFORM_IOS)
#include "NKRHI/Opengl/NkOpenglDevice.h"
#endif

// Vulkan reellement compile+linke : NK_RHI_VK_ENABLED vient du define GLOBAL
// WANT_VULKAN (detection sur la machine HOTE, independante de la plateforme
// ciblee) -> sur iOS et le Web (Emscripten), les sources NKRHI/Vulkan/** sont
// exclues du build (NKRHI.jenga) meme si l'hote a un SDK Vulkan installe. Ce
// macro capture la condition reelle, a utiliser PARTOUT dans ce fichier au
// lieu de tester NK_RHI_VK_ENABLED seul (sinon : symboles Vulkan non definis
// au link sur ces 2 plateformes).
#if defined(NK_RHI_VK_ENABLED) && !defined(NKENTSEU_PLATFORM_IOS) && !defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#define NK_RHI_VULKAN_COMPILED 1
#include "NKRHI/Vulkan/NkVulkanDevice.h"
#endif
#ifdef NK_RHI_DX11_ENABLED
#include "NKRHI/DirectX11/NkDirectX11Device.h"
#endif
#ifdef NK_RHI_DX12_ENABLED
#include "NKRHI/DirectX12/NkDirectX12Device.h"
#endif
#ifdef NK_RHI_METAL_ENABLED
#include "NKRHI/Metal/NkMetalDevice.h"
#endif

namespace nkentseu {

	NkIDevice *NkDeviceFactory::Create(const NkDeviceInitInfo &init) {
		const NkGraphicsApi api = NkDeviceInitApi(init);
		if (api == NkGraphicsApi::NK_GraphicsApi_None) {
			logger_src.Infof("[NkDeviceFactory] API non specifiee (init.api/context.api == NK_GraphicsApi_None)\n");
			return nullptr;
		}
		NkDeviceInitInfo effectiveInit = init;
		effectiveInit.api = api;
		if (effectiveInit.context.api == NkGraphicsApi::NK_GraphicsApi_None) {
			effectiveInit.context.api = api;
		}
		return CreateForApi(api, effectiveInit);
	}

	NkIDevice *NkDeviceFactory::CreateMetalFromLayer(void *caMetalLayer, void *preferredDevice) {
#if defined(NK_RHI_METAL_ENABLED)
		NkDeviceInitInfo init;
		init.context = NkContextDesc::MakeMetal();
		init.context.metal.metalLayer = caMetalLayer;
		init.context.metal.preferredDevice = preferredDevice;
		return CreateForApi(NkGraphicsApi::NK_GraphicsApi_Metal, init);
#else
		(void)caMetalLayer;
		(void)preferredDevice;
		logger_src.Infof("[NkDeviceFactory] Metal non compile (NK_RHI_METAL_ENABLED)\n");
		return nullptr;
#endif
	}

	NkIDevice *NkDeviceFactory::CreateForApi(NkGraphicsApi api, const NkDeviceInitInfo &init) {
		NkIDevice *dev = nullptr;

		switch (api) {
			case NkGraphicsApi::NK_GraphicsApi_OpenGL:
#if !defined(NKENTSEU_PLATFORM_IOS)
				dev = nkentseu::memory::NkGetDefaultAllocator().New<NkOpenGLDevice>();
#else
				logger_src.Infof("[NkDeviceFactory] OpenGL non disponible sur iOS (Metal uniquement)\n");
#endif
				break;

			case NkGraphicsApi::NK_GraphicsApi_Vulkan:
#if defined(NK_RHI_VULKAN_COMPILED)
				dev = nkentseu::memory::NkGetDefaultAllocator().New<NkVulkanDevice>();
#else
				logger_src.Infof("[NkDeviceFactory] Vulkan non disponible (NK_RHI_VK_ENABLED non defini / iOS)\n");
#endif
				break;

			case NkGraphicsApi::NK_GraphicsApi_DX11:
#ifdef NK_RHI_DX11_ENABLED
				dev = nkentseu::memory::NkGetDefaultAllocator().New<NkDirectX11Device>();
#elif defined(NKENTSEU_PLATFORM_WINDOWS)
				logger_src.Infof("[NkDeviceFactory] DX11 non active (definir NK_RHI_DX11_ENABLED)\n");
#endif
				break;

			case NkGraphicsApi::NK_GraphicsApi_DX12:
#ifdef NK_RHI_DX12_ENABLED
				dev = nkentseu::memory::NkGetDefaultAllocator().New<NkDirectX12Device>();
#elif defined(NKENTSEU_PLATFORM_WINDOWS)
				logger_src.Infof("[NkDeviceFactory] DX12 non active (definir NK_RHI_DX12_ENABLED)\n");
#endif
				break;

			case NkGraphicsApi::NK_GraphicsApi_Metal:
#ifdef NK_RHI_METAL_ENABLED
				dev = nkentseu::memory::NkGetDefaultAllocator().New<NkMetalDevice>();
#else
				logger_src.Infof("[NkDeviceFactory] Metal non active (definir NK_RHI_METAL_ENABLED)\n");
#endif
				break;

			case NkGraphicsApi::NK_GraphicsApi_Software:
				dev = nkentseu::memory::NkGetDefaultAllocator().New<NkSoftwareDevice>();
				break;

			default:
				logger_src.Infof("[NkDeviceFactory] API non supportee par le RHI: %s\n", NkGraphicsApiName(api));
				break;
		}

		if (!dev)
			return nullptr;

		if (!dev->Initialize(init)) {
			logger_src.Infof("[NkDeviceFactory] Initialize() failed pour API: %s\n", NkGraphicsApiName(api));
			nkentseu::memory::NkGetDefaultAllocator().Delete(dev);
			return nullptr;
		}

		logger_src.Infof("[NkDeviceFactory] Device RHI cree: %s | %s\n", NkGraphicsApiName(api),
						 dev->GetCaps().vramBytes ? "OK" : "caps non disponibles");
		return dev;
	}

	NkIDevice *NkDeviceFactory::CreateWithFallback(const NkDeviceInitInfo &init,
												   std::initializer_list<NkGraphicsApi> order) {
		for (auto api : order) {
			if (!IsApiSupported(api))
				continue;
			NkDeviceInitInfo effectiveInit = init;
			effectiveInit.api = api;
			if (effectiveInit.context.api == NkGraphicsApi::NK_GraphicsApi_None) {
				effectiveInit.context.api = api;
			}
			NkIDevice *dev = CreateForApi(api, effectiveInit);
			if (dev && dev->IsValid())
				return dev;
			if (dev) {
				dev->Shutdown();
				nkentseu::memory::NkGetDefaultAllocator().Delete(dev);
			}
		}
		logger_src.Infof("[NkDeviceFactory] Aucune API disponible dans la liste de fallback\n");
		return nullptr;
	}

	bool NkDeviceFactory::IsApiSupported(NkGraphicsApi api) {
		switch (api) {
#if !defined(NKENTSEU_PLATFORM_IOS)
			case NkGraphicsApi::NK_GraphicsApi_OpenGL:
				return true;
#endif
			case NkGraphicsApi::NK_GraphicsApi_Software:
				return true;
#if defined(NK_RHI_VULKAN_COMPILED)
			case NkGraphicsApi::NK_GraphicsApi_Vulkan:
				return true;
#endif
#ifdef NK_RHI_DX11_ENABLED
			case NkGraphicsApi::NK_GraphicsApi_DX11:
				return true;
#endif
#ifdef NK_RHI_DX12_ENABLED
			case NkGraphicsApi::NK_GraphicsApi_DX12:
				return true;
#endif
#ifdef NK_RHI_METAL_ENABLED
			case NkGraphicsApi::NK_GraphicsApi_Metal:
				return true;
#endif
			default:
				return false;
		}
	}

	void NkDeviceFactory::Destroy(NkIDevice *&device) {
		if (!device)
			return;
		device->Shutdown();
		nkentseu::memory::NkGetDefaultAllocator().Delete(device);
		device = nullptr;
	}

	// =============================================================================
	// Ordre de priorité par plateforme (file-scope, non exporté)
	// =============================================================================
	static NkVector<NkGraphicsApi> GetPlatformPriorityOrder() {
		NkVector<NkGraphicsApi> order;

#if defined(NKENTSEU_PLATFORM_IOS)
		// iOS = Metal uniquement (pas de device OpenGL/Vulkan).
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_Metal);

#elif defined(NKENTSEU_PLATFORM_MACOS)
		// METAL D'ABORD (2026-09-30). Les trois points qui l'avaient fait passer
		// derriere le rendu logiciel sont tenus : CompileVF donne enfin du MSL
		// (mslSource), le device retrouve l'entree de chaque etage, et un cube
		// n'a plus arrayLength = 6. Le MSL suit la convention de liaison du device
		// (NKSL/ShaderConvert/NkMslConventions.h).
		// Repli : OpenGL, puis le rendu logiciel (ajoute a la fin pour tous).
		// Depuis le 2026-10-01, l'OpenGL de NKRHI demarre sur macOS en 4.1 core
		// (contexte NSOpenGL, doublures 4.2-4.5 de NkOpenglCompat41.cpp, refus
		// nommes pour le calcul et les SSBO) : c'est le vrai repli d'un Metal en
		// echec ; le rendu logiciel ne vient qu'apres.
		// ORDRE (decision de Rihen, 2026-10-01, le meme que NkCanvasApp) :
		// Vulkan s'il est disponible -- compile (SDK Vulkan / MoltenVK au build)
		// ET un pilote a l'execution --, puis Metal, OpenGL, logiciel.
#if defined(NK_RHI_VULKAN_COMPILED)
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_Vulkan);
#endif
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_Metal);
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_OpenGL);

#elif defined(NKENTSEU_PLATFORM_WINDOWS)
		// Vulkan offre les meilleures perfs et la meilleure portabilité multi-GPU.
		// DX12 ensuite (contrôle bas-niveau natif Windows).
		// DX11 comme fallback legacy.
		// OpenGL pour les machines sans DX ou Vulkan.
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_Vulkan);
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_DX12);
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_DX11);
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_OpenGL);

#elif defined(NKENTSEU_PLATFORM_ANDROID)
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_Vulkan);
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_OpenGL);

#else
		// Linux, Emscripten, inconnu : Vulkan puis OpenGL
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_Vulkan);
		order.PushBack(NkGraphicsApi::NK_GraphicsApi_OpenGL);
#endif

		order.PushBack(NkGraphicsApi::NK_GraphicsApi_Software);
		return order;
	}

	// =============================================================================

	NkVector<NkGraphicsApi> NkDeviceFactory::GetSupportedApis() {
		NkVector<NkGraphicsApi> apis;
		apis.PushBack(NkGraphicsApi::NK_GraphicsApi_OpenGL);
#if defined(NK_RHI_VULKAN_COMPILED)
		apis.PushBack(NkGraphicsApi::NK_GraphicsApi_Vulkan);
#endif
#ifdef NK_RHI_DX11_ENABLED
		apis.PushBack(NkGraphicsApi::NK_GraphicsApi_DX11);
#endif
#ifdef NK_RHI_DX12_ENABLED
		apis.PushBack(NkGraphicsApi::NK_GraphicsApi_DX12);
#endif
#ifdef NK_RHI_METAL_ENABLED
		apis.PushBack(NkGraphicsApi::NK_GraphicsApi_Metal);
#endif
		apis.PushBack(NkGraphicsApi::NK_GraphicsApi_Software);
		return apis;
	}

	// NK_GFX_BACKEND=<metal|opengl|vulkan|dx11|dx12|software> : l'API essayee EN
	// PREMIER par CreateAutoDetect, l'ordre de la plateforme servant de repli.
	// Meme variable que NkCanvasApp et NKCraft. Sert a la CI (le meme tutoriel
	// capture en Metal et en logiciel) et a qui teste un Mac a la main.
	static NkGraphicsApi NkApiFromEnvironment() {
		const char *v = getenv("NK_GFX_BACKEND");
		if (!v || !*v)
			return NkGraphicsApi::NK_GraphicsApi_None;
		char n[16] = {0};
		for (uint32 i = 0; i < 15 && v[i]; ++i)
			n[i] = (char)((v[i] >= 'A' && v[i] <= 'Z') ? v[i] + 32 : v[i]);
		if (!strcmp(n, "metal") || !strcmp(n, "mtl"))
			return NkGraphicsApi::NK_GraphicsApi_Metal;
		if (!strcmp(n, "opengl") || !strcmp(n, "gl"))
			return NkGraphicsApi::NK_GraphicsApi_OpenGL;
		if (!strcmp(n, "vulkan") || !strcmp(n, "vk"))
			return NkGraphicsApi::NK_GraphicsApi_Vulkan;
		if (!strcmp(n, "dx11") || !strcmp(n, "d3d11"))
			return NkGraphicsApi::NK_GraphicsApi_DX11;
		if (!strcmp(n, "dx12") || !strcmp(n, "d3d12"))
			return NkGraphicsApi::NK_GraphicsApi_DX12;
		if (!strcmp(n, "software") || !strcmp(n, "sw") || !strcmp(n, "logiciel"))
			return NkGraphicsApi::NK_GraphicsApi_Software;
		logger_src.Infof("[NkDeviceFactory] NK_GFX_BACKEND=%s inconnu : ordre de la plateforme\n", v);
		return NkGraphicsApi::NK_GraphicsApi_None;
	}

	// (11/12/2026) NK_GPU=<nvidia|amd|intel|dediee|integree|N> : la CARTE, porte de
	// secours a cote de NK_GFX_BACKEND (l'API). Sur un portable a deux cartes (Optimus : Intel + NVIDIA), un
	// apprenant dont la fenetre restait noire n'avait aucun moyen d'essayer l'autre carte sans recompiler.
	// MEME NOM et memes valeurs que NkCanvasApp (ChoisirLaCarte, NKCanvas), qui la lisait deja pour ses
	// applications : une seule variable pour l'apprenant, qu'il passe par NKCanvas ou par NKRenderer.
	//   nvidia, amd, intel : le constructeur (la carte des autres constructeurs est ecartee) ;
	//   dediee (ou performance) : la carte la plus puissante ; integree (ou economie) : la plus econome ;
	//   un nombre N : la N-ieme carte (0 = la premiere), dans l'ordre du pilote.
	// La variable l'emporte sur le choix du programme, et le journal le dit. Lue par CreateAutoDetect.
	static void NkAdapterFromEnvironment(NkDeviceInitInfo &init) {
		const char *v = getenv("NK_GPU");
		if (!v || !*v)
			return;
		char n[16] = {0};
		for (uint32 i = 0; i < 15 && v[i]; ++i)
			n[i] = (char)((v[i] >= 'A' && v[i] <= 'Z') ? v[i] + 32 : v[i]);
		NkGpuSelectionDesc &gpu = init.context.gpu;
		if (!strcmp(n, "nvidia")) {
			gpu.vendorPreference = NkGpuVendor::NK_GpuVendor_Nvidia;
		} else if (!strcmp(n, "amd")) {
			gpu.vendorPreference = NkGpuVendor::NK_GpuVendor_Amd;
		} else if (!strcmp(n, "intel")) {
			gpu.vendorPreference = NkGpuVendor::NK_GpuVendor_Intel;
		} else if (!strcmp(n, "dediee") || !strcmp(n, "performance") || !strcmp(n, "discrete")) {
			gpu.preference = NkGpuPreference::NK_GpuPreference_High_Performance;
		} else if (!strcmp(n, "integree") || !strcmp(n, "economie") || !strcmp(n, "integrated")) {
			gpu.preference = NkGpuPreference::NK_GpuPreference_Low_Power;
		} else if (n[0] >= '0' && n[0] <= '9') {
			int32 index = 0;
			for (uint32 i = 0; n[i] >= '0' && n[i] <= '9' && i < 6; ++i)
				index = index * 10 + (int32)(n[i] - '0');
			gpu.adapterIndex = index;
		} else {
			logger_src.Infof("[NkDeviceFactory] NK_GPU=%s inconnu (nvidia, amd, intel, dediee, integree ou un "
							 "numero) : choix automatique\n",
							 v);
			return;
		}
		logger_src.Infof("[NkDeviceFactory] NK_GPU=%s : carte demandee par l'environnement\n", v);
	}

	NkIDevice *NkDeviceFactory::CreateAutoDetect(NkDeviceInitInfo &init) {
		NkAdapterFromEnvironment(init);
		NkVector<NkGraphicsApi> order = GetPlatformPriorityOrder();
		const NkGraphicsApi wanted = NkApiFromEnvironment();
		if (wanted != NkGraphicsApi::NK_GraphicsApi_None) {
			NkVector<NkGraphicsApi> wantsWith;
			wantsWith.PushBack(wanted);
			for (uint32 i = 0; i < (uint32)order.Size(); ++i)
				if (order[i] != wanted)
					wantsWith.PushBack(order[i]);
			order = wantsWith;
			logger_src.Infof("[NkDeviceFactory] NK_GFX_BACKEND : %s essaye en premier\n", NkGraphicsApiName(wanted));
		}

#if defined(NKENTSEU_PLATFORM_MACOS)
		// macOS : le journal dit l'ordre, et pourquoi chaque dorsal est ecarte.
		logger_src.Infof("[NkDeviceFactory] ordre macOS : Vulkan -> Metal -> OpenGL -> logiciel\n");
#if !defined(NK_RHI_VULKAN_COMPILED)
		logger_src.Infof("[NkDeviceFactory] Vulkan ecarte : non compile (pas de SDK Vulkan / MoltenVK au build)\n");
#endif
#endif
		for (uint32 i = 0; i < (uint32)order.Size(); ++i) {
			NkGraphicsApi api = order[i];
			if (!IsApiSupported(api))
				continue;

			NkDeviceInitInfo effectiveInit = init;
			effectiveInit.api = api;
			if (effectiveInit.context.api == NkGraphicsApi::NK_GraphicsApi_None)
				effectiveInit.context.api = api;

			NkIDevice *dev = CreateForApi(api, effectiveInit);
			if (dev && dev->IsValid()) {
				// Mise à jour de l'init appelant pour refléter l'API choisie
				init.api = api;
				if (init.context.api == NkGraphicsApi::NK_GraphicsApi_None)
					init.context.api = api;
				logger_src.Infof("[NkDeviceFactory] CreateAutoDetect: API selectionnee = %s\n", NkGraphicsApiName(api));
				return dev;
			}
			// Ce device n'a pas fonctionné — on le détruit proprement avant d'essayer le suivant
#if defined(NKENTSEU_PLATFORM_MACOS)
			logger_src.Infof("[NkDeviceFactory] %s ecarte : initialisation refusee (pas de pilote utilisable)\n",
							 NkGraphicsApiName(api));
#endif
			if (dev) {
				dev->Shutdown();
				nkentseu::memory::NkGetDefaultAllocator().Delete(dev);
				dev = nullptr;
			}
		}

		logger_src.Infof("[NkDeviceFactory] CreateAutoDetect: aucune API fonctionnelle sur ce materiel\n");
		return nullptr;
	}

} // namespace nkentseu
