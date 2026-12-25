// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkBancLiaisons.cpp — (02/12/2026, trr23) le banc des liaisons orphelines (voir l'en-tete). Aucune fenetre : les
// dispositifs sont crees sans surface ; la seule suite de commandes soumise ouvre une passe de 64 x 64 et lie un jeu.
// =============================================================================
#include "NKRHI/Tools/NkBancLiaisons.h"
#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkLiaisonsOrphelines.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKCore/Text/NkOutput.h"
#include "NKPlatform/NkPlatformDetect.h"

#ifdef NK_RHI_DX11_ENABLED
#include "NKRHI/DirectX11/NkDirectX11Device.h"
#endif
#ifdef NK_RHI_DX12_ENABLED
#include "NKRHI/DirectX12/NkDirectX12Device.h"
#endif
#if defined(NK_RHI_VK_ENABLED) && !defined(NKENTSEU_PLATFORM_IOS) && !defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include "NKRHI/Vulkan/NkVulkanDevice.h"
#define NK_BANC_LIAISONS_VK 1
#endif

namespace nkentseu {

	namespace {

		struct NkBancLiaisonsObjets {
				NkTextureHandle tex;
				NkTextureHandle cible;
				NkBufferHandle ubo;
				NkSamplerHandle ech;
				NkDescSetHandle disposition;
				NkDescSetHandle jeu;
				NkFramebufferHandle fb;
		};

		const char *NomApi(NkGraphicsApi api) {
			switch (api) {
				case NkGraphicsApi::NK_GFX_API_DX11:
					return "DX11";
				case NkGraphicsApi::NK_GFX_API_DX12:
					return "DX12";
				case NkGraphicsApi::NK_GFX_API_VULKAN:
					return "Vulkan";
				default:
					return "?";
			}
		}

		// Le compte des liaisons orphelines du dispositif (0 pour un dorsal que ce banc ne connait pas).
		uint64 Orphelines(NkIDevice *dev, NkGraphicsApi api) {
#ifdef NK_RHI_DX11_ENABLED
			if (api == NkGraphicsApi::NK_GFX_API_DX11)
				return static_cast<NkDirectX11Device *>(dev)->LiaisonsOrphelines();
#endif
#ifdef NK_RHI_DX12_ENABLED
			if (api == NkGraphicsApi::NK_GFX_API_DX12)
				return static_cast<NkDirectX12Device *>(dev)->LiaisonsOrphelines();
#endif
#ifdef NK_BANC_LIAISONS_VK
			if (api == NkGraphicsApi::NK_GFX_API_VULKAN)
				return static_cast<NkVulkanDevice *>(dev)->LiaisonsOrphelines();
#endif
			(void)dev;
			(void)api;
			return 0;
		}

		// Ce que le dorsal dit du jeu et du framebuffer, PAR LA MEME FONCTION que celle que ses liaisons appellent :
		// vrai = sain (rien de detruit n'y est lie). texMorte, uboMort : les identifiants d'avant la destruction (DX12).
		// ancienneVue : le pointeur de la vue DX11 d'avant (compare, jamais dereference).
		bool JeuSain(NkIDevice *dev, NkGraphicsApi api, const NkBancLiaisonsObjets &o, uint64 texMorte, uint64 uboMort,
					 uintptr ancienneVue) {
#ifdef NK_RHI_DX11_ENABLED
			if (api == NkGraphicsApi::NK_GFX_API_DX11) {
				auto *d = static_cast<NkDirectX11Device *>(dev);
				const NkDX11DescSet *js = d->GetDescSet(o.jeu.id); // verifie le jeu (la meme porte que BindDescriptorSet)
				if (!js)
					return false;
				for (uint32 i = 0; i < js->count; ++i) {
					const auto &s = js->slots[i];
					if (s.slot == 1 && ancienneVue != 0 && reinterpret_cast<uintptr>(s.srv) == ancienneVue)
						return false; // l'ancien pointeur est encore la : il serait relu
					if (s.slot == 1 && ancienneVue != 0 && s.srv != nullptr)
						return false;
					if (s.slot == 0 && uboMort != 0 && s.buf != nullptr)
						return false;
				}
				return true;
			}
#endif
#ifdef NK_RHI_DX12_ENABLED
			if (api == NkGraphicsApi::NK_GFX_API_DX12) {
				auto *d = static_cast<NkDirectX12Device *>(dev);
				if (texMorte == 0)
					return d->SrvTextureLiee(o.tex.id) != UINT_MAX;
				// detruits : l'indice doit etre celui du descripteur nul, jamais « rien » (le bloc garderait l'ancien)
				return d->SrvTextureLiee(texMorte) != UINT_MAX && d->CbvBufferLie(uboMort) != UINT_MAX;
			}
#endif
#ifdef NK_BANC_LIAISONS_VK
			if (api == NkGraphicsApi::NK_GFX_API_VULKAN)
				return static_cast<NkVulkanDevice *>(dev)->JeuUtilisable(o.jeu.id);
#endif
			(void)dev;
			(void)api;
			(void)o;
			(void)texMorte;
			(void)uboMort;
			(void)ancienneVue;
			return false;
		}

		bool FramebufferSain(NkIDevice *dev, NkGraphicsApi api, const NkBancLiaisonsObjets &o) {
#ifdef NK_RHI_DX11_ENABLED
			if (api == NkGraphicsApi::NK_GFX_API_DX11) {
				const NkDX11Framebuffer *f = static_cast<NkDirectX11Device *>(dev)->GetFBO(o.fb.id);
				return f && f->rtvCount == 1 && f->rtvs[0] != nullptr;
			}
#endif
#ifdef NK_RHI_DX12_ENABLED
			if (api == NkGraphicsApi::NK_GFX_API_DX12)
				return static_cast<NkDirectX12Device *>(dev)->FramebufferUtilisable(o.fb.id);
#endif
#ifdef NK_BANC_LIAISONS_VK
			if (api == NkGraphicsApi::NK_GFX_API_VULKAN)
				return static_cast<NkVulkanDevice *>(dev)->FramebufferUtilisable(o.fb.id);
#endif
			(void)dev;
			(void)api;
			(void)o;
			return false;
		}

		// La vraie suite de commandes : ouvrir la passe, lier le jeu (si demande), fermer, soumettre, attendre.
		// Rend ce que BeginRenderPass a rendu.
		bool Passe(NkIDevice *dev, const NkBancLiaisonsObjets &o, bool lierJeu) {
			NkICommandBuffer *cb = dev->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Graphics);
			if (!cb)
				return false;
			cb->Begin();
			NkRect2D zone;
			zone.x = 0;
			zone.y = 0;
			zone.width = 64;
			zone.height = 64;
			const bool ouverte = cb->BeginRenderPass(NkRenderPassHandle{}, o.fb, zone);
			if (lierJeu)
				cb->BindDescriptorSet(o.jeu, 0);
			cb->EndRenderPass();
			cb->End();
			dev->Submit(&cb, 1);
			dev->WaitIdle();
			dev->DestroyCommandBuffer(cb);
			return ouverte;
		}

	} // namespace

	uint64 NkRhiObjetsVivants(NkIDevice *dev) {
		if (!dev)
			return 0;
		const NkGraphicsApi api = dev->GetApi();
#ifdef NK_RHI_DX11_ENABLED
		if (api == NkGraphicsApi::NK_GFX_API_DX11)
			return static_cast<NkDirectX11Device *>(dev)->ObjetsVivants();
#endif
#ifdef NK_RHI_DX12_ENABLED
		if (api == NkGraphicsApi::NK_GFX_API_DX12)
			return static_cast<NkDirectX12Device *>(dev)->ObjetsVivants();
#endif
#ifdef NK_BANC_LIAISONS_VK
		if (api == NkGraphicsApi::NK_GFX_API_VULKAN)
			return static_cast<NkVulkanDevice *>(dev)->ObjetsVivants();
#endif
		(void)api;
		return 0;
	}

	int32 NkRhiBancErreurs() {
		int32 echecs = 0;
		const bool mutation = NkRhiSoumissionMutation();
		NkPrintfOutput("[erreurs-banc] contre-epreuve NK_RHI_SOUMISSION_MUTATION : %s\n",
					   mutation ? "POSEE (le retour est ignore : le banc doit rougir)" : "absente");
		const NkGraphicsApi apis[3] = {NkGraphicsApi::NK_GFX_API_DX11, NkGraphicsApi::NK_GFX_API_DX12,
									   NkGraphicsApi::NK_GFX_API_VULKAN};
		for (uint32 a = 0; a < 3; ++a) {
			const NkGraphicsApi api = apis[a];
			const char *nom = NomApi(api);
			auto verdict = [&](bool ok, const char *quoi, float64 mesure, float64 attendu) {
				NkPrintfOutput("[erreurs-banc] %-6s %-62s mesure %.6g attendu %.6g : %s\n", nom, quoi, mesure, attendu,
							   ok ? "VERT" : "ROUGE");
				if (!ok)
					++echecs;
			};
			NkDeviceInitInfo init;
			init.api = api;
			init.context.api = api;
			init.width = 64;
			init.height = 64;
			NkIDevice *dev = NkDeviceFactory::CreateForApi(api, init);
			if (!dev || !dev->IsValid()) {
				verdict(false, "dispositif sans fenetre : creation", 0.0, 1.0);
				if (dev)
					NkDeviceFactory::Destroy(dev);
				continue;
			}
			// (1) les limites du Dispatch
			const NkDeviceCaps &caps = dev->GetCaps();
			NkPrintfOutput("[erreurs-banc] %-6s maxComputeWorkGroupCount = %u x %u x %u\n", nom,
						   (unsigned)caps.maxComputeWorkGroupCountX, (unsigned)caps.maxComputeWorkGroupCountY,
						   (unsigned)caps.maxComputeWorkGroupCountZ);
			const bool limites = caps.maxComputeWorkGroupCountX >= 65535 && caps.maxComputeWorkGroupCountY >= 65535 &&
								 caps.maxComputeWorkGroupCountZ >= 65535;
			verdict(limites, "maxComputeWorkGroupCount >= 65535 par axe", (float64)caps.maxComputeWorkGroupCountX,
					65535.0);
			// (2) neuf, puis une vraie soumission vide : aucune erreur
			verdict(dev->GetErreurPeripherique() == NkIDevice::NkErreurPeripherique::NK_ErreurPeripherique_Aucune, "neuf : aucune erreur",
					(float64)(uint32)dev->GetErreurPeripherique(), 0.0);
			NkICommandBuffer *cb = dev->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Graphics);
			if (cb) {
				cb->Begin();
				cb->End();
				dev->Submit(&cb, 1);
				dev->WaitIdle();
				dev->DestroyCommandBuffer(cb);
			}
			verdict(dev->GetErreurPeripherique() == NkIDevice::NkErreurPeripherique::NK_ErreurPeripherique_Aucune,
					"soumission vide reelle : aucune erreur (pas de fausse alarme)",
					(float64)(uint32)dev->GetErreurPeripherique(), 0.0);
#ifdef NK_BANC_LIAISONS_VK
			// (02/12/2026, trr24) LES ENVOIS INTERNES de Vulkan : chacun passe son retour par VerifierResultat (le releve
			// NK_RHI_RETOURS_LUS=1, pose par bancs23.sh pour ce banc ; sans lui, ces lignes ne sont pas ecrites). Une
			// ecriture de tampon de sommets (EndOneShot), une barriere attendue (WaitFence, IsFenceSignaled), WaitIdle.
			if (api == NkGraphicsApi::NK_GFX_API_VULKAN && NkRhiRetoursLus()) {
				auto *vk = static_cast<NkVulkanDevice *>(dev);
				NkBufferHandle tampon = dev->CreateBuffer(NkBufferDesc::Vertex(256));
				uint8 octets[256] = {};
				for (uint32 i = 0; i < 256u; ++i)
					octets[i] = (uint8)i;
				const bool ecrit = tampon.IsValid() && dev->WriteBuffer(tampon, octets, 256u, 0u);
				NkFenceHandle barriere = dev->CreateFence(true);
				const bool attendue = barriere.IsValid() && dev->WaitFence(barriere, 1000000000ull);
				const bool signalee = barriere.IsValid() && dev->IsFenceSignaled(barriere);
				dev->WaitIdle();
				if (barriere.IsValid())
					dev->DestroyFence(barriere);
				if (tampon.IsValid())
					dev->DestroyBuffer(tampon);
				verdict(ecrit && attendue && signalee, "envois internes faits (tampon, barriere)",
						(ecrit && attendue && signalee) ? 1.0 : 0.0, 1.0);
				const char *const appels[6] = {"vkQueueSubmit (Submit)",		"vkQueueSubmit (EndOneShot)",
											   "vkQueueWaitIdle (EndOneShot)",	"vkWaitForFences (WaitFence)",
											   "vkGetFenceStatus (IsFenceSignaled)", "vkDeviceWaitIdle (WaitIdle)"};
				char quoi[96];
				for (uint32 k = 0; k < 6u; ++k) {
					// « retour lu : <appel> », sans la bibliotheque du C
					uint32 n = 0;
					for (const char *s = "retour lu : "; *s && n + 1 < sizeof(quoi); ++s)
						quoi[n++] = *s;
					for (const char *s = appels[k]; *s && n + 1 < sizeof(quoi); ++s)
						quoi[n++] = *s;
					quoi[n] = 0;
					const bool lu = vk->RetourLu(appels[k]);
					verdict(lu, quoi, lu ? 1.0 : 0.0, 1.0);
				}
				verdict(dev->GetErreurPeripherique() == NkIDevice::NkErreurPeripherique::NK_ErreurPeripherique_Aucune,
						"envois internes reels : aucune erreur (pas de fausse alarme)",
						(float64)(uint32)dev->GetErreurPeripherique(), 0.0);
			}
#endif
			// (3) un retour d'echec par le meme chemin que la soumission
			bool simule = false;
#ifdef NK_RHI_DX11_ENABLED
			if (api == NkGraphicsApi::NK_GFX_API_DX11) {
				static_cast<NkDirectX11Device *>(dev)->BancSimulerRetour("Present (banc)", DXGI_ERROR_DEVICE_REMOVED);
				static_cast<NkDirectX11Device *>(dev)->BancSimulerRetour("second (banc)", E_OUTOFMEMORY);
				simule = true;
			}
#endif
#ifdef NK_RHI_DX12_ENABLED
			if (api == NkGraphicsApi::NK_GFX_API_DX12) {
				static_cast<NkDirectX12Device *>(dev)->BancSimulerRetour("Present (banc)", DXGI_ERROR_DEVICE_REMOVED);
				static_cast<NkDirectX12Device *>(dev)->BancSimulerRetour("second (banc)", E_OUTOFMEMORY);
				simule = true;
			}
#endif
#ifdef NK_BANC_LIAISONS_VK
			if (api == NkGraphicsApi::NK_GFX_API_VULKAN) {
				static_cast<NkVulkanDevice *>(dev)->BancSimulerRetour("vkQueueSubmit (banc)", VK_ERROR_DEVICE_LOST);
				static_cast<NkVulkanDevice *>(dev)->BancSimulerRetour("second (banc)", VK_ERROR_OUT_OF_DEVICE_MEMORY);
				simule = true;
			}
#endif
			if (simule) {
				const char *t = dev->GetErreurPeripheriqueTexte();
				NkPrintfOutput("[erreurs-banc] %-6s texte : « %s »\n", nom, t);
				verdict(dev->GetErreurPeripherique() == NkIDevice::NkErreurPeripherique::NK_ErreurPeripherique_Peripherique_Perdu,
						"retour d'echec : « peripherique perdu », la premiere gardee",
						(float64)(uint32)dev->GetErreurPeripherique(), 1.0);
				// le texte nomme l'appel (« (banc) ») et l'erreur
				bool appel = false;
				for (const char *p = t; p && *p && !appel; ++p)
					appel = p[0] == '(' && p[1] == 'b' && p[2] == 'a' && p[3] == 'n' && p[4] == 'c';
				verdict(t && t[0] == 'p' && appel, "le texte nomme l'erreur et l'appel", (t && t[0] == 'p' && appel) ? 1.0 : 0.0,
						1.0);
			}
			dev->WaitIdle();
			NkDeviceFactory::Destroy(dev);
		}
		NkPrintfOutput("[erreurs-banc] FIN : %d echec(s)\n", (int)echecs);
		return echecs;
	}

	int32 NkRhiBancLiaisons() {
		int32 echecs = 0;
		const bool mutation = NkRhiLiaisonsMutation();
		NkPrintfOutput("[liaisons-banc] contre-epreuve NK_RHI_LIAISONS_MUTATION : %s\n",
					   mutation ? "POSEE (la verification des dorsaux est coupee : le banc doit rougir)" : "absente");
		const NkGraphicsApi apis[3] = {NkGraphicsApi::NK_GFX_API_DX11, NkGraphicsApi::NK_GFX_API_DX12,
									   NkGraphicsApi::NK_GFX_API_VULKAN};
		for (uint32 a = 0; a < 3; ++a) {
			const NkGraphicsApi api = apis[a];
			const char *nom = NomApi(api);
			auto verdict = [&](bool ok, const char *quoi, float64 mesure, float64 attendu) {
				NkPrintfOutput("[liaisons-banc] %-6s %-62s mesure %.6g attendu %.6g : %s\n", nom, quoi, mesure, attendu,
							   ok ? "VERT" : "ROUGE");
				if (!ok)
					++echecs;
			};

			NkDeviceInitInfo init;
			init.api = api;
			init.context.api = api;
			init.width = 64;
			init.height = 64;
			NkIDevice *dev = NkDeviceFactory::CreateForApi(api, init);
			if (!dev || !dev->IsValid()) {
				verdict(false, "dispositif sans fenetre : creation", 0.0, 1.0);
				if (dev)
					NkDeviceFactory::Destroy(dev);
				continue;
			}

			// Les objets : une texture et un tampon dans le jeu, une cible dans le framebuffer.
			NkBancLiaisonsObjets o;
			o.tex = dev->CreateTexture(NkTextureDesc::Tex2D(4, 4, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm));
			o.cible = dev->CreateTexture(NkTextureDesc::RenderTarget(64, 64, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm));
			o.ubo = dev->CreateBuffer(NkBufferDesc::Uniform(256));
			o.ech = dev->CreateSampler(NkSamplerDesc{});
			NkDescriptorSetLayoutDesc ld;
			ld.Add(0, NkDescriptorType::NK_DescriptorType_Uniform_Buffer).Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler);
			o.disposition = dev->CreateDescriptorSetLayout(ld);
			o.jeu = dev->AllocateDescriptorSet(o.disposition);
			NkDescriptorWrite ecr[2];
			ecr[0].set = o.jeu;
			ecr[0].binding = 0;
			ecr[0].type = NkDescriptorType::NK_DescriptorType_Uniform_Buffer;
			ecr[0].buffer = o.ubo;
			ecr[0].bufferRange = 256;
			ecr[1].set = o.jeu;
			ecr[1].binding = 1;
			ecr[1].type = NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler;
			ecr[1].texture = o.tex;
			ecr[1].sampler = o.ech;
			dev->UpdateDescriptorSets(ecr, 2);
			NkFramebufferDesc fd;
			fd.colorAttachments.PushBack(o.cible);
			fd.width = 64;
			fd.height = 64;
			o.fb = dev->CreateFramebuffer(fd);
			const bool objets = o.tex.IsValid() && o.cible.IsValid() && o.ubo.IsValid() && o.ech.IsValid() &&
								o.disposition.IsValid() && o.jeu.IsValid() && o.fb.IsValid();
			verdict(objets, "objets crees (texture, cible, tampon, echantillonneur, jeu, fb)", objets ? 1.0 : 0.0, 1.0);

			if (objets) {
				// 1. Le temoin : tout vivant. Vulkan ne lie pas le jeu ici (aucun pipeline : la liaison d'un jeu sain
				//    demande une disposition de pipeline) ; DX11 le lie (sa liaison n'en demande pas).
				const uint64 depart = Orphelines(dev, api);
				const bool jeuT = JeuSain(dev, api, o, 0, 0, 0);
				const bool fbT = FramebufferSain(dev, api, o);
				verdict(jeuT && fbT, "temoin, tout vivant : jeu et framebuffer sains", (jeuT && fbT) ? 1.0 : 0.0, 1.0);
				const bool passeT = Passe(dev, o, api == NkGraphicsApi::NK_GFX_API_DX11);
				verdict(passeT, "temoin : la passe s'ouvre", passeT ? 1.0 : 0.0, 1.0);
				verdict(Orphelines(dev, api) == depart, "temoin : aucune liaison orpheline comptee",
						(float64)(Orphelines(dev, api) - depart), 0.0);

				// 2. On DETRUIT la texture, le tampon et la cible, encore lies.
				uintptr ancienneVue = 1; // DX11 : le pointeur de la vue d'avant (1 = « a verifier » ailleurs)
#ifdef NK_RHI_DX11_ENABLED
				if (api == NkGraphicsApi::NK_GFX_API_DX11) {
					const NkDX11DescSet *js = static_cast<NkDirectX11Device *>(dev)->GetDescSet(o.jeu.id);
					for (uint32 i = 0; js && i < js->count; ++i)
						if (js->slots[i].slot == 1)
							ancienneVue = reinterpret_cast<uintptr>(js->slots[i].srv);
				}
#endif
				const uint64 texMorte = o.tex.id;
				const uint64 uboMort = o.ubo.id;
				dev->DestroyTexture(o.tex);
				dev->DestroyBuffer(o.ubo);
				dev->DestroyTexture(o.cible);

				// 3. Le dorsal doit le voir AVANT toute liaison.
				//    DX11 et DX12 : « sain » = la liaison est nettoyee (vue retiree, descripteur nul) ; Vulkan : « sain » =
				//    le jeu serait lie, donc il doit etre REFUSE.
				const bool jeuVu = (api == NkGraphicsApi::NK_GFX_API_VULKAN)
									   ? !JeuSain(dev, api, o, texMorte, uboMort, 0)
									   : JeuSain(dev, api, o, texMorte, uboMort, ancienneVue);
				const bool fbVu = !FramebufferSain(dev, api, o);
				verdict(jeuVu, "detruits encore lies : le jeu ne relit plus l'ancienne vue", jeuVu ? 1.0 : 0.0, 1.0);
				verdict(fbVu, "detruits encore lies : le framebuffer ne relit plus la cible", fbVu ? 1.0 : 0.0, 1.0);
				const uint64 apres = Orphelines(dev, api) - depart;
				verdict(apres >= 2, "les liaisons orphelines sont comptees (jeu et framebuffer)", (float64)apres, 2.0);

				// 4. Seulement si le dorsal l'a vu : la vraie suite de commandes. DX11 ouvre la passe sans la cible
				//    (vue retiree) et lie le jeu sans la texture ; DX12 et Vulkan refusent la passe, Vulkan refuse le jeu.
				if (jeuVu && fbVu) {
					const bool passeA = Passe(dev, o, api != NkGraphicsApi::NK_GFX_API_DX12);
					const bool attendu = (api == NkGraphicsApi::NK_GFX_API_DX11);
					verdict(passeA == attendu, "apres : la passe (DX11 ouverte sans la cible, sinon refusee)",
							passeA ? 1.0 : 0.0, attendu ? 1.0 : 0.0);
					verdict(true, "apres : la suite de commandes soumise et attendue sans plantage", 1.0, 1.0);
				} else {
					NkPrintfOutput("[liaisons-banc] %-6s verification ABSENTE : ARRET avant toute liaison (jamais de lecture "
								   "d'une vue liberee)\n",
								   nom);
				}
			}

			if (o.jeu.IsValid())
				dev->FreeDescriptorSet(o.jeu);
			if (o.disposition.IsValid())
				dev->DestroyDescriptorSetLayout(o.disposition);
			if (o.fb.IsValid())
				dev->DestroyFramebuffer(o.fb);
			if (o.ech.IsValid())
				dev->DestroySampler(o.ech);
			if (o.tex.IsValid())
				dev->DestroyTexture(o.tex);
			if (o.cible.IsValid())
				dev->DestroyTexture(o.cible);
			if (o.ubo.IsValid())
				dev->DestroyBuffer(o.ubo);
			dev->WaitIdle();
			NkDeviceFactory::Destroy(dev);
		}
		NkPrintfOutput("[liaisons-banc] FIN : %d echec(s)\n", (int)echecs);
		return echecs;
	}

	// (02/12/2026, trr25) le banc de l'effacement des tampons : voir NkBancLiaisons.h
	int32 NkRhiBancEffacement() {
		int32 echecs = 0;
		NkPrintfOutput("[effacement-banc] contre-epreuve NK_RHI_EFFACEMENT_MUTATION : %s\n",
					   NkRhiEffacementMutation() ? "POSEE (DX11 et DX12 n'effacent rien : le banc doit rougir)" : "absente");
		const NkGraphicsApi apis[3] = {NkGraphicsApi::NK_GFX_API_DX11, NkGraphicsApi::NK_GFX_API_DX12,
									   NkGraphicsApi::NK_GFX_API_VULKAN};
		for (uint32 a = 0; a < 3; ++a) {
			const NkGraphicsApi api = apis[a];
			const char *nom = NomApi(api);
			// (trr26) DX11 compte aussi : il a sa surcharge (ClearUnorderedAccessViewUint). Avant (trr25) : rapporte seulement.
			// const bool compte = api != NkGraphicsApi::NK_GFX_API_DX11;
			const bool compte = true;
			auto verdict = [&](bool ok, const char *quoi, float64 mesure, float64 attendu) {
				NkPrintfOutput("[effacement-banc] %-6s %-58s mesure %.6g attendu %.6g : %s\n", nom, quoi, mesure, attendu,
							   ok ? "VERT" : (compte ? "ROUGE" : "NON PRIS EN CHARGE (rapporte)"));
				if (!ok && compte)
					++echecs;
			};
			NkDeviceInitInfo init;
			init.api = api;
			init.context.api = api;
			init.width = 64;
			init.height = 64;
			NkIDevice *dev = NkDeviceFactory::CreateForApi(api, init);
			if (!dev || !dev->IsValid()) {
				verdict(false, "dispositif sans fenetre : creation", 0.0, 1.0);
				if (dev)
					NkDeviceFactory::Destroy(dev);
				continue;
			}
			const uint32 n = 64u;
			uint32 motif[64], relu[64];
			for (uint32 i = 0; i < n; ++i)
				motif[i] = 0xDEADBEEFu;
			NkBufferHandle tampon = dev->CreateBuffer(NkBufferDesc::Storage(n * 4u));
			// une passe : ecrire le motif, enregistrer l'effacement, soumettre, attendre, relire (ReadBuffer : la copie par
			// un tampon de relecture est celle du dorsal ; une relecture DX12 ne peut pas avoir de vue UAV)
			auto passe = [&](uint32 valeur, uint64 off, uint64 taille) -> bool {
				for (uint32 i = 0; i < n; ++i)
					relu[i] = 0x0BADF00Du;
				if (!dev->WriteBuffer(tampon, motif, n * 4u))
					return false;
				NkICommandBuffer *cb = dev->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Graphics);
				if (!cb)
					return false;
				cb->Begin();
				cb->ClearBuffer(tampon, valeur, off, taille);
				cb->End();
				dev->Submit(&cb, 1);
				dev->WaitIdle();
				dev->DestroyCommandBuffer(cb);
				return dev->ReadBuffer(tampon, relu, n * 4u);
			};
			bool ok = tampon.IsValid();
			verdict(ok, "tampons de stockage crees", ok ? 1 : 0, 1);
			if (ok) {
				// (1) le tout, a zero
				const bool p1 = passe(0u, 0u, UINT64_MAX);
				uint32 zeros = 0;
				for (uint32 i = 0; i < n; ++i)
					zeros += relu[i] == 0u ? 1u : 0u;
				verdict(p1 && zeros == n, "efface en entier : 64 mots a zero", (float64)zeros, (float64)n);
				// (2) une plage du milieu : les mots 4 a 11 a 0x12345678, les autres gardent le motif
				const bool p2 = passe(0x12345678u, 16u, 32u);
				uint32 justes = 0;
				for (uint32 i = 0; i < n; ++i)
					justes += relu[i] == ((i >= 4u && i < 12u) ? 0x12345678u : 0xDEADBEEFu) ? 1u : 0u;
				verdict(p2 && justes == n, "plage [16, 48) a 0x12345678, le reste intact", (float64)justes, (float64)n);
				// (3) un refus (offset non multiple de 4) : rien ne change
				const bool p3 = passe(0u, 2u, 8u);
				uint32 intacts = 0;
				for (uint32 i = 0; i < n; ++i)
					intacts += relu[i] == 0xDEADBEEFu ? 1u : 0u;
				verdict(p3 && intacts == n, "offset 2 (refuse) : le tampon intact", (float64)intacts, (float64)n);
				// (4) aucune erreur du peripherique apres tout cela
				verdict(dev->GetErreurPeripherique() == NkIDevice::NkErreurPeripherique::NK_ErreurPeripherique_Aucune, "aucune erreur du peripherique",
						(float64)(uint32)dev->GetErreurPeripherique(), 0.0);
			}
			if (tampon.IsValid())
				dev->DestroyBuffer(tampon);
			NkDeviceFactory::Destroy(dev);
		}
		NkPrintfOutput("[effacement-banc] FIN : %d echec(s)\n", (int)echecs);
		return echecs;
	}

} // namespace nkentseu
